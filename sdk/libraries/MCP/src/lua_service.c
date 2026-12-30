/********************************************************************************************************
 * @file    lua_service.c
 *
 * @brief   Lua worker task, sandbox setup and output capture for the MCP demo.
 *
 * @author  Telink WIFI GROUP
 * @date    2026
 *
 * @par     Copyright (c) 2026, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
 *
 *          Licensed under the Apache License, Version 2.0 (the "License");
 *          you may not use this file except in compliance with the License.
 *          You may obtain a copy of the License at
 *
 *              http://www.apache.org/licenses/LICENSE-2.0
 *
 *          Unless required by applicable law or agreed to in writing, software
 *          distributed under the License is distributed on an "AS IS" BASIS,
 *          WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *          See the License for the specific language governing permissions and
 *          limitations under the License.
 *
 *******************************************************************************************************/
#include "lua_service.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "FreeRTOS.h"
#include "cmsis_os.h"
#include "task.h"

#include "lauxlib.h"
#include "gpio_service.h"
#include "lua_engine.h"
#include "lua_store.h"
#include "port_interface.h"
#include "pwm_service.h"

/* Length of one execution slice and the idle gap between two polls. */
#define LUA_SERVICE_SLICE_MS        20
#define LUA_SERVICE_POLL_DELAY_MS   1
/* A background script runs in slices too, the gap keeps the MCP server and the
 * other tasks responsive while it is looping. */
#define LUA_SERVICE_BG_SLICE_MS     10
#define LUA_SERVICE_BG_GAP_MS       5
#define LUA_SERVICE_BG_OUTPUT_SIZE  512
/* script.run() may re-enter, the limit turns runaway recursion into an error
 * instead of exhausting the worker stack. */
#define LUA_SCRIPT_MAX_DEPTH        8

typedef enum {
    LUA_JOB_CHECK = 1,
    LUA_JOB_RUN,
    LUA_JOB_START,
} lua_job_mode_t;

static lua_engine_t s_engine;
static osSemaphoreId_t s_job_ready;
static osSemaphoreId_t s_job_done;
static osMutexId_t s_submit_mutex;

/* One job at a time; the submit mutex serializes the MCP callers. */
static lua_job_mode_t s_job_mode;
static const char *s_job_code;
static uint32_t s_job_budget_ms;
static char *s_job_output;
static size_t s_job_output_size;
static char *s_job_error;
static size_t s_job_error_size;
static volatile bool s_job_ok;

/* Background script: no time budget, stopped by lua_service_stop(). Its print
 * output is kept so lua.status can return the tail. Only the worker task writes
 * s_bg_output (inside lua_engine_poll); after every slice it copies the buffer
 * into s_bg_output_snapshot under s_output_mutex, which is what the MCP tasks
 * read, so they never see a half written line. */
static volatile bool s_bg_running;
static volatile bool s_bg_stop_requested;
static char s_bg_output[LUA_SERVICE_BG_OUTPUT_SIZE];
static char s_bg_output_snapshot[LUA_SERVICE_BG_OUTPUT_SIZE];
static osMutexId_t s_output_mutex;

/* Current script.run() nesting, see LUA_SCRIPT_MAX_DEPTH. */
static int s_script_depth;

static uint32_t now_ms(void)
{
    return port_millis();
}

static int sys_millis(lua_State *L)
{
    lua_pushinteger(L, (lua_Integer)now_ms());
    return 1;
}

static int sys_heap(lua_State *L)
{
    lua_pushinteger(L, (lua_Integer)port_system_get_free_heap_size());
    return 1;
}

/* sys.delay(ms): sleep in short chunks so a background stop request is seen
 * quickly and the worker task yields the CPU to the MCP transports. */
static int sys_delay(lua_State *L)
{
    lua_Integer ms = luaL_checkinteger(L, 1);

    if(ms < 0 || ms > 60000) {
        return luaL_error(L, "sys.delay expects 0..60000 ms");
    }

    while(ms > 0) {
        lua_Integer chunk = (ms > 20) ? 20 : ms;

        osDelay((uint32_t)chunk);
        ms -= chunk;

        /* The VM count hook cannot run while this C loop sleeps, so the
         * foreground time budget and the background stop request are checked
         * here as well; otherwise a script could stall the worker for 60 s. */
        if(s_engine.total_budget_ms != 0 &&
           (uint32_t)(now_ms() - s_engine.run_start_ms) >= s_engine.total_budget_ms) {
            return luaL_error(L, "time budget exceeded");
        }
        if(s_engine.cancel || s_bg_stop_requested) {
            return luaL_error(L, "aborted");
        }
    }

    return 0;
}

/* gpio.mode(pin, mode): mode is "input", "output", "up" or "down". */
static int gpio_mode(lua_State *L)
{
    lua_Integer pin = luaL_checkinteger(L, 1);
    const char *mode = luaL_checkstring(L, 2);
    char error[96];

    if(!gpio_service_mode((int)pin, mode, error, sizeof(error))) {
        return luaL_error(L, "%s", error);
    }

    lua_pushboolean(L, 1);
    return 1;
}

/* gpio.write(pin, value), value is 0/1, true/false, "high"/"low", "on"/"off". */
static int gpio_write(lua_State *L)
{
    lua_Integer pin = luaL_checkinteger(L, 1);
    int type = lua_type(L, 2);
    int value;
    char error[96];

    if(type == LUA_TBOOLEAN) {
        value = lua_toboolean(L, 2) ? 1 : 0;
    } else if(type == LUA_TNUMBER) {
        value = (lua_tointeger(L, 2) != 0) ? 1 : 0;
    } else if(type == LUA_TSTRING) {
        const char *text = lua_tostring(L, 2);

        if(strcmp(text, "high") == 0 || strcmp(text, "on") == 0 ||
           strcmp(text, "1") == 0) {
            value = 1;
        } else if(strcmp(text, "low") == 0 || strcmp(text, "off") == 0 ||
                  strcmp(text, "0") == 0) {
            value = 0;
        } else {
            return luaL_error(L, "invalid gpio value: %s", text);
        }
    } else {
        return luaL_error(L, "gpio.write expects a number, boolean or string");
    }

    if(!gpio_service_write((int)pin, value, error, sizeof(error))) {
        return luaL_error(L, "%s", error);
    }

    lua_pushboolean(L, 1);
    return 1;
}

/* gpio.read(pin) returns 0 or 1. */
static int gpio_read(lua_State *L)
{
    lua_Integer pin = luaL_checkinteger(L, 1);
    int value = 0;
    char error[96];

    if(!gpio_service_read((int)pin, &value, error, sizeof(error))) {
        return luaL_error(L, "%s", error);
    }

    lua_pushinteger(L, (lua_Integer)value);
    return 1;
}

/* pwm.start(pin, freq_hz, duty_percent): pin 15..18, duty 0..100. */
static int pwm_start(lua_State *L)
{
    lua_Integer pin = luaL_checkinteger(L, 1);
    lua_Integer freq_hz = luaL_checkinteger(L, 2);
    lua_Integer duty = luaL_checkinteger(L, 3);
    char error[128];

    if(!pwm_service_start((int)pin, (int)freq_hz, (int)duty, error, sizeof(error))) {
        return luaL_error(L, "%s", error);
    }

    lua_pushboolean(L, 1);
    return 1;
}

/* pwm.stop(pin): stop the timer, the output keeps the park level. */
static int pwm_stop(lua_State *L)
{
    lua_Integer pin = luaL_checkinteger(L, 1);
    char error[96];

    if(!pwm_service_stop((int)pin, error, sizeof(error))) {
        return luaL_error(L, "%s", error);
    }

    lua_pushboolean(L, 1);
    return 1;
}

/* Continuation of script.run(). It is also reached when the callee yielded in
 * a slice, which is why the nested call uses lua_pcallk: a plain lua_pcall
 * cannot resume a script that calls gpio.read() or sys.delay(). */
static int script_run_finish(lua_State *L, int status, lua_KContext ctx)
{
    (void)ctx;

    s_script_depth--;

    if(status != LUA_OK && status != LUA_YIELD) {
        return lua_error(L);
    }

    return lua_gettop(L);
}

/* script.run(name, ...): load a stored script and run it in the current
 * sandbox. The callee shares the globals of the caller, receives the optional
 * arguments and its return values are passed back. */
static int script_run(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    char *source;
    int status;

    if(!lua_store_valid_name(name)) {
        return luaL_error(L, "invalid script name, use [A-Za-z0-9_-] up to 24 characters");
    }
    if(s_script_depth >= LUA_SCRIPT_MAX_DEPTH) {
        return luaL_error(L, "script nesting is limited to %d levels", LUA_SCRIPT_MAX_DEPTH);
    }

    source = (char *)malloc(LUA_STORE_MAX_SCRIPT + 1);
    if(source == NULL) {
        return luaL_error(L, "out of memory while loading '%s'", name);
    }
    if(lua_store_read(name, source, LUA_STORE_MAX_SCRIPT + 1) < 0) {
        free(source);
        return luaL_error(L, "no stored script named '%s'", name);
    }

    status = luaL_loadbufferx(L, source, strlen(source), name, "t");
    free(source);
    if(status != LUA_OK) {
        return luaL_error(L, "cannot load '%s': %s", name, lua_tostring(L, -1));
    }

    /* The loaded chunk must run with the sandbox globals of the caller. */
    lua_getfield(L, LUA_REGISTRYINDEX, LUA_ENGINE_SANDBOX_ENV);
    if(lua_setupvalue(L, -2, 1) == NULL) {
        lua_pop(L, 1);
    }

    /* Drop the name, then move the chunk below the remaining arguments:
     * lua_pcallk expects the function first and the arguments after it. */
    lua_remove(L, 1);
    lua_insert(L, 1);

    s_script_depth++;
    status = lua_pcallk(L, lua_gettop(L) - 1, LUA_MULTRET, 0, 0, script_run_finish);

    /* When the callee does not yield, pcallk returns here and the same
     * continuation finishes the call; after a yield it is called by the VM. */
    return script_run_finish(L, status, 0);
}

static bool ensure_engine(void)
{
    if(lua_engine_is_ready(&s_engine)) {
        return true;
    }

    if(!lua_engine_begin(&s_engine, LUA_SERVICE_QUOTA_BYTES, true)) {
        return false;
    }

    lua_engine_register_table_function(&s_engine, "sys", "millis", sys_millis);
    lua_engine_register_table_function(&s_engine, "sys", "heap", sys_heap);
    lua_engine_register_table_function(&s_engine, "sys", "delay", sys_delay);
    lua_engine_register_table_number(&s_engine, "sys", "version", LUA_VERSION_NUM);
    lua_engine_allow_global(&s_engine, "sys");

    lua_engine_register_table_function(&s_engine, "gpio", "mode", gpio_mode);
    lua_engine_register_table_function(&s_engine, "gpio", "write", gpio_write);
    lua_engine_register_table_function(&s_engine, "gpio", "read", gpio_read);
    lua_engine_allow_global(&s_engine, "gpio");

    lua_engine_register_table_function(&s_engine, "pwm", "start", pwm_start);
    lua_engine_register_table_function(&s_engine, "pwm", "stop", pwm_stop);
    lua_engine_allow_global(&s_engine, "pwm");

    lua_engine_register_table_function(&s_engine, "script", "run", script_run);
    lua_engine_allow_global(&s_engine, "script");

    return true;
}

static void set_job_error(const char *text)
{
    if(s_job_error != NULL && s_job_error_size > 0) {
        snprintf(s_job_error, s_job_error_size, "%s",
                 (text != NULL) ? text : "lua error");
    }
}

/* Append the values returned by the chunk, 'print' output is already in the
 * capture buffer. */
static void append_results(lua_State *L)
{
    int count = lua_engine_result_count(&s_engine);
    int i;

    for(i = 0; i < count; i++) {
        int index = -count + i;
        char number[32];
        const char *text;

        if(lua_type(L, index) == LUA_TNUMBER) {
            snprintf(number, sizeof(number), "%ld", (long)lua_tointeger(L, index));
            text = number;
        } else if(lua_type(L, index) == LUA_TBOOLEAN) {
            text = lua_toboolean(L, index) ? "true" : "false";
        } else {
            text = lua_tostring(L, index);
            if(text == NULL) {
                text = lua_typename(L, lua_type(L, index));
            }
        }

        lua_port_write((i == 0) ? "\nreturn: " : ", ", (i == 0) ? 9 : 2);
        lua_port_write(text, strlen(text));
    }
}

static void job_check(void)
{
    lua_State *L;
    int rc;

    s_job_ok = false;
    if(!ensure_engine()) {
        set_job_error(lua_engine_error(&s_engine));
        return;
    }

    L = lua_engine_state(&s_engine);
    lua_settop(L, 0);
    rc = luaL_loadbufferx(L, s_job_code, strlen(s_job_code), "=script", "t");
    if(rc != LUA_OK) {
        set_job_error(lua_tostring(L, -1));
        lua_pop(L, 1);
        return;
    }

    lua_pop(L, 1);
    s_job_ok = true;
}

static void job_run(void)
{
    lua_engine_status_t status;
    lua_State *L;

    s_job_ok = false;
    if(!ensure_engine()) {
        set_job_error(lua_engine_error(&s_engine));
        return;
    }

    L = lua_engine_state(&s_engine);
    lua_settop(L, 0);

    lua_port_set_capture(s_job_output, s_job_output_size);

    if(!lua_engine_start(&s_engine, s_job_code, s_job_budget_ms, true)) {
        set_job_error(lua_engine_error(&s_engine));
    } else {
        do {
            status = lua_engine_poll(&s_engine, LUA_SERVICE_SLICE_MS);
            if(status == LUA_ENGINE_RUNNING) {
                osDelay(LUA_SERVICE_POLL_DELAY_MS);
            }
        } while(status == LUA_ENGINE_RUNNING);

        if(status == LUA_ENGINE_DONE) {
            append_results(L);
            s_job_ok = true;
        } else {
            set_job_error(lua_engine_error(&s_engine));
        }
    }

    lua_port_clear_capture();
    lua_settop(L, 0);
}

static void job_start(void)
{
    lua_State *L;

    s_job_ok = false;
    if(!ensure_engine()) {
        set_job_error(lua_engine_error(&s_engine));
        return;
    }

    L = lua_engine_state(&s_engine);
    lua_settop(L, 0);

    s_bg_output[0] = '\0';
    lua_port_set_capture(s_bg_output, sizeof(s_bg_output));

    /* Budget 0: a background script runs until it returns or is stopped. */
    if(!lua_engine_start(&s_engine, s_job_code, 0, true)) {
        set_job_error(lua_engine_error(&s_engine));
        lua_port_clear_capture();
        return;
    }

    s_bg_stop_requested = false;
    s_bg_running = true;
    s_job_ok = true;
}

/* Publish the capture buffer to the snapshot the MCP tasks read. Called from the
 * worker task only, so the copy cannot race with the Lua output writer. */
static void publish_bg_output(void)
{
    if(s_output_mutex == NULL) {
        return;
    }

    osMutexAcquire(s_output_mutex, osWaitForever);
    memcpy(s_bg_output_snapshot, s_bg_output, sizeof(s_bg_output_snapshot));
    osMutexRelease(s_output_mutex);
}

static void lua_service_task(void *argument)
{    (void)argument;

    while(1) {
        if(s_bg_running) {
            lua_engine_status_t status;

            if(s_bg_stop_requested) {
                lua_engine_abort(&s_engine);
            }

            status = lua_engine_poll(&s_engine, LUA_SERVICE_BG_SLICE_MS);
            publish_bg_output();
            if(status == LUA_ENGINE_RUNNING) {
                /* Sleep between slices so the MCP transports keep running. */
                osDelay(LUA_SERVICE_BG_GAP_MS);
                continue;
            }

            /* Finished or stopped, release the state for the next job. */
            publish_bg_output();
            lua_port_clear_capture();
            lua_settop(lua_engine_state(&s_engine), 0);
            s_bg_running = false;
            s_bg_stop_requested = false;
            continue;
        }

        osSemaphoreAcquire(s_job_ready, osWaitForever);

        if(s_job_mode == LUA_JOB_CHECK) {
            job_check();
        } else if(s_job_mode == LUA_JOB_START) {
            job_start();
        } else {
            job_run();
        }

        osSemaphoreRelease(s_job_done);
    }
}

/* Drop the synchronization objects of a failed init, so a later retry starts
 * from a clean slate instead of mixing new and NULL handles. */
static void release_sync_objects(void)
{
    if(s_job_ready != NULL) {
        osSemaphoreDelete(s_job_ready);
        s_job_ready = NULL;
    }
    if(s_job_done != NULL) {
        osSemaphoreDelete(s_job_done);
        s_job_done = NULL;
    }
    if(s_submit_mutex != NULL) {
        osMutexDelete(s_submit_mutex);
        s_submit_mutex = NULL;
    }
    if(s_output_mutex != NULL) {
        osMutexDelete(s_output_mutex);
        s_output_mutex = NULL;
    }
}

bool lua_service_init(void)
{
    static const osThreadAttr_t attr = {
        .name = "lua_service",
        .stack_size = LUA_SERVICE_TASK_STACK,
        .priority = osPriorityNormal,
    };

    if(s_job_ready != NULL) {
        return true;
    }

    s_job_ready = osSemaphoreNew(1, 0, NULL);
    s_job_done = osSemaphoreNew(1, 0, NULL);
    s_submit_mutex = osMutexNew(NULL);
    s_output_mutex = osMutexNew(NULL);

    if(s_job_ready == NULL || s_job_done == NULL || s_submit_mutex == NULL ||
       s_output_mutex == NULL) {
        log_e("[lua] synchronization object create failed");
        release_sync_objects();
        return false;
    }

    if(osThreadNew(lua_service_task, NULL, &attr) == NULL) {
        log_e("[lua] worker task create failed");
        release_sync_objects();
        return false;
    }

    return true;
}

static bool submit_job(lua_job_mode_t mode, const char *code, uint32_t budget_ms,
                       char *output, size_t output_size,
                       char *error, size_t error_size)
{
    bool ok;

    if(output != NULL && output_size > 0) {
        output[0] = '\0';
    }
    if(error != NULL && error_size > 0) {
        error[0] = '\0';
    }

    if(s_job_ready == NULL || code == NULL) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "lua service not started");
        }
        return false;
    }

    osMutexAcquire(s_submit_mutex, osWaitForever);

    if(s_bg_running) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "a background script is running, call lua.stop first");
        }
        osMutexRelease(s_submit_mutex);
        return false;
    }

    s_job_mode = mode;
    s_job_code = code;
    s_job_budget_ms = (budget_ms != 0) ? budget_ms : LUA_SERVICE_BUDGET_MS;
    s_job_output = output;
    s_job_output_size = output_size;
    s_job_error = error;
    s_job_error_size = error_size;
    s_job_ok = false;

    osSemaphoreRelease(s_job_ready);
    osSemaphoreAcquire(s_job_done, osWaitForever);

    ok = s_job_ok;
    osMutexRelease(s_submit_mutex);

    return ok;
}

bool lua_service_check(const char *code, char *error, size_t error_size)
{
    return submit_job(LUA_JOB_CHECK, code, 0, NULL, 0, error, error_size);
}

bool lua_service_run(const char *code, uint32_t budget_ms,
                     char *output, size_t output_size,
                     char *error, size_t error_size)
{
    return submit_job(LUA_JOB_RUN, code, budget_ms, output, output_size, error, error_size);
}

bool lua_service_start(const char *code, char *error, size_t error_size)
{
    return submit_job(LUA_JOB_START, code, 0, NULL, 0, error, error_size);
}

bool lua_service_stop(void)
{
    uint32_t start;

    if(!s_bg_running) {
        return false;
    }

    s_bg_stop_requested = true;
    start = now_ms();
    while(s_bg_running && (uint32_t)(now_ms() - start) < 3000) {
        osDelay(10);
    }

    return !s_bg_running;
}

bool lua_service_background_running(char *last_output, size_t output_size)
{
    bool running = s_bg_running;

    if(last_output != NULL && output_size > 0) {
        if(s_output_mutex != NULL) {
            osMutexAcquire(s_output_mutex, osWaitForever);
            snprintf(last_output, output_size, "%s", s_bg_output_snapshot);
            osMutexRelease(s_output_mutex);
        } else {
            last_output[0] = '\0';
        }
    }

    return running;
}
