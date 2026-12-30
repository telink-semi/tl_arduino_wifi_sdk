/********************************************************************************************************
 * @file    lua_engine.c
 *
 * @brief   Lua 5.4 state wrapper for the W91 (C port of the Arduino LuaEngine).
 *
 * @author  Platform Group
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
#include "lua_engine.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "FreeRTOS.h"
#include "cmsis_os.h"
#include "task.h"

#include "lauxlib.h"
#include "lualib.h"

#include "port_interface.h"

/* ---------------------------------------------------------------------------
 * Console and time hooks used by luaconf.h and by the modified lstrlib.c /
 * lmathlib.c. Lua emits one write per fragment ("\t", value, "\n"), so the
 * fragments are buffered into one line and pushed with a single printf.
 * ------------------------------------------------------------------------ */
#define LUA_OUTPUT_BUFFER_SIZE 160

static char s_output_buffer[LUA_OUTPUT_BUFFER_SIZE];
static size_t s_output_length;

/* Optional capture buffer, set by the MCP layer for one script run. */
static char *s_capture_buffer;
static size_t s_capture_size;
static size_t s_capture_length;

static void capture_append(const char *text, size_t len)
{
    size_t room;
    size_t take;

    if(s_capture_buffer == NULL || s_capture_size == 0) {
        return;
    }

    room = s_capture_size - 1 - s_capture_length;
    take = (len < room) ? len : room;
    memcpy(s_capture_buffer + s_capture_length, text, take);
    s_capture_length += take;
    s_capture_buffer[s_capture_length] = '\0';
}

void lua_port_set_capture(char *buffer, size_t size)
{
    s_capture_buffer = buffer;
    s_capture_size = size;
    s_capture_length = 0;
    if(buffer != NULL && size > 0) {
        buffer[0] = '\0';
    }
}

void lua_port_clear_capture(void)
{
    s_capture_buffer = NULL;
    s_capture_size = 0;
    s_capture_length = 0;
}

size_t lua_port_capture_length(void)
{
    return s_capture_length;
}

static void output_flush(void)
{
    if(s_output_length > 0) {
        char line[LUA_OUTPUT_BUFFER_SIZE + 1];

        /* The SDK console does not have to support "%.*s", so the line is
         * terminated and printed with a plain %s. */
        memcpy(line, s_output_buffer, s_output_length);
        line[s_output_length] = '\0';
        log_i("%s", line);
        s_output_length = 0;
    }
}

static void output_append(const char *text, size_t len)
{
    while(len > 0) {
        size_t room = LUA_OUTPUT_BUFFER_SIZE - s_output_length;
        size_t take = (len < room) ? len : room;

        memcpy(s_output_buffer + s_output_length, text, take);
        s_output_length += take;
        text += take;
        len -= take;

        if(s_output_length == LUA_OUTPUT_BUFFER_SIZE) {
            output_flush();
        }
    }
}

void lua_port_write(const char *s, size_t len)
{
    if(s == NULL || len == 0) {
        return;
    }

    if(s_capture_buffer != NULL) {
        capture_append(s, len);
        return;
    }

    output_append(s, len);
    if(s[len - 1] == '\n') {
        output_flush();
    }
}

void lua_port_write_error(const char *fmt, ...)
{
    char buffer[160];
    va_list args;
    int length;

    va_start(args, fmt);
    length = vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    if(length > 0) {
        if(length >= (int)sizeof(buffer)) {
            length = (int)sizeof(buffer) - 1;
        }
        if(s_capture_buffer != NULL) {
            capture_append(buffer, (size_t)length);
            capture_append("\n", 1);
            return;
        }
        output_append(buffer, (size_t)length);
        output_flush();
    }
}

uint32_t lua_port_millis(void)
{
    return port_millis();
}

unsigned int lua_port_seed(void)
{
    static uint32_t mix;
    uint32_t now = lua_port_millis();

    mix ^= now * 2654435761u;
    mix += 1;
    return (unsigned int)mix;
}

/* Called from long running C library loops (lstrlib pattern matching), where
 * the VM count hook never fires. The engine pointer sits in the state extra
 * space, which begin() and start_loaded() fill for the main state and the
 * coroutine. */
int lua_port_interrupt(lua_State *L)
{
    lua_engine_t *engine = *(lua_engine_t **)lua_getextraspace(L);

    return (engine != NULL && lua_engine_interrupt_requested(engine)) ? 1 : 0;
}

/* ---------------------------------------------------------------------------
 * Engine
 * ------------------------------------------------------------------------ */

static void set_error(lua_engine_t *engine, const char *text)
{
    if(text == NULL) {
        text = "";
    }

    snprintf(engine->error, sizeof(engine->error), "%s", text);
}

static void capture_error_from(lua_engine_t *engine, lua_State *L)
{
    const char *message = lua_tostring(L, -1);

    set_error(engine, (message != NULL) ? message : "(non-string error)");
}

static void release_thread(lua_engine_t *engine)
{
    if(engine->L != NULL && engine->thread_ref != LUA_NOREF) {
        luaL_unref(engine->L, LUA_REGISTRYINDEX, engine->thread_ref);
    }
    engine->thread_ref = LUA_NOREF;
    engine->co = NULL;
}

static void finish_run(lua_engine_t *engine)
{
    release_thread(engine);
    engine->status = LUA_ENGINE_IDLE;
    engine->result_count = 0;
    engine->cancel = false;
}

static void *engine_allocate(void *ud, void *ptr, size_t osize, size_t nsize)
{
    lua_engine_t *engine = (lua_engine_t *)ud;

    if(nsize == 0) {
        if(ptr != NULL) {
            free(ptr);
            engine->used -= osize;
        }
        return NULL;
    }

    /* When ptr is NULL, osize carries the object tag, not a real size. */
    size_t previous = (ptr != NULL) ? osize : 0;
    size_t next = engine->used - previous + nsize;

    if(next > engine->quota) {
        return NULL;
    }

    void *block = realloc(ptr, nsize);
    if(block == NULL) {
        return NULL;
    }

    engine->used = next;
    if(next > engine->peak) {
        engine->peak = next;
    }

    return block;
}

static void count_hook(lua_State *L, lua_Debug *ar)
{
    lua_engine_t *engine = *(lua_engine_t **)lua_getextraspace(L);

    (void)ar;
    if(engine == NULL || engine->budget == 0) {
        return;
    }

    if(engine->budget <= LUA_ENGINE_HOOK_STEP) {
        engine->budget = 0;
        luaL_error(L, "instruction budget exceeded");
    }

    engine->budget -= LUA_ENGINE_HOOK_STEP;
}

static void slice_hook(lua_State *L, lua_Debug *ar)
{
    lua_engine_t *engine = *(lua_engine_t **)lua_getextraspace(L);
    uint32_t now;

    (void)ar;
    if(engine == NULL) {
        return;
    }

    if(engine->cancel) {
        luaL_error(L, "aborted");
    }

    now = lua_port_millis();
    if(engine->total_budget_ms != 0 &&
       (uint32_t)(now - engine->run_start_ms) >= engine->total_budget_ms) {
        luaL_error(L, "time budget exceeded");
    }

    if(engine->slice_ms != 0 &&
       (uint32_t)(now - engine->slice_start_ms) >= engine->slice_ms) {
        /* The hook runs on a coroutine, so yielding here suspends the script
         * and lua_resume returns on the next poll(). */
        lua_yield(L, 0);
    }
}

static int open_standard_libraries(lua_State *L)
{
    luaL_openlibs(L);
    return 0;
}

bool lua_engine_begin(lua_engine_t *engine, size_t quota_bytes, bool open_libraries)
{
    if(engine == NULL) {
        return false;
    }

    memset(engine, 0, sizeof(*engine));
    engine->thread_ref = LUA_NOREF;
    engine->quota = quota_bytes;

    engine->L = lua_newstate(engine_allocate, engine);
    if(engine->L == NULL) {
        set_error(engine, "cannot create state");
        return false;
    }

    *(lua_engine_t **)lua_getextraspace(engine->L) = engine;

    if(open_libraries && !lua_engine_open_libraries(engine)) {
        lua_close(engine->L);
        engine->L = NULL;
        return false;
    }

    return true;
}

bool lua_engine_open_libraries(lua_engine_t *engine)
{
    int rc;

    if(engine == NULL || engine->L == NULL) {
        if(engine != NULL) {
            set_error(engine, "state not ready");
        }
        return false;
    }

    /* Opening a library allocates; run it protected so a tight quota turns into
     * an error instead of a panic. */
    lua_pushcfunction(engine->L, open_standard_libraries);
    rc = lua_pcall(engine->L, 0, 0, 0);
    if(rc != LUA_OK) {
        capture_error_from(engine, engine->L);
        return false;
    }

    return true;
}

void lua_engine_end(lua_engine_t *engine)
{
    if(engine == NULL) {
        return;
    }

    finish_run(engine);
    if(engine->L != NULL) {
        lua_close(engine->L);
        engine->L = NULL;
    }
}

bool lua_engine_run(lua_engine_t *engine, const char *code,
                    uint32_t instruction_budget, int nresults)
{
    int base;
    int rc;

    if(engine == NULL || engine->L == NULL) {
        if(engine != NULL) {
            set_error(engine, "state not ready");
        }
        return false;
    }
    if(code == NULL) {
        set_error(engine, "null chunk");
        return false;
    }

    finish_run(engine);
    engine->error[0] = '\0';

    base = lua_gettop(engine->L);
    rc = luaL_loadbufferx(engine->L, code, strlen(code), "=chunk", "t");

    if(rc == LUA_OK) {
        if(instruction_budget > 0) {
            engine->budget = instruction_budget;
            lua_sethook(engine->L, count_hook, LUA_MASKCOUNT, LUA_ENGINE_HOOK_STEP);
        }

        rc = lua_pcall(engine->L, 0, LUA_MULTRET, 0);

        lua_sethook(engine->L, NULL, 0, 0);
        engine->budget = 0;
    }

    if(rc != LUA_OK) {
        capture_error_from(engine, engine->L);
        lua_settop(engine->L, base);
        return false;
    }

    /* Keep exactly the requested number of results; missing ones become nil. */
    lua_settop(engine->L, base + nresults);
    return true;
}

static bool apply_sandbox(lua_engine_t *engine)
{
    static const char *const allowed[] = {
        "assert", "error", "ipairs", "next", "pairs", "pcall", "xpcall",
        "select", "tonumber", "tostring", "type", "print", "rawequal",
        "rawget", "rawlen", "rawset", "setmetatable", "getmetatable",
        "string", "table", "math", "utf8", "coroutine", "_VERSION"
    };
    lua_State *L = engine->L;
    size_t i;

    if(L == NULL || !lua_isfunction(L, -1)) {
        return false;
    }

    /* Build a private environment with only the safe globals. Dangerous
     * entries (os, io, package, debug, load, loadfile, dofile, require,
     * collectgarbage, _G) are deliberately absent. */
    lua_newtable(L);  /* env */
    for(i = 0; i < sizeof(allowed) / sizeof(allowed[0]); i++) {
        lua_getglobal(L, allowed[i]);
        lua_setfield(L, -2, allowed[i]);
    }

    for(i = 0; i < engine->extra_global_count; i++) {
        lua_getglobal(L, engine->extra_globals[i]);
        lua_setfield(L, -2, engine->extra_globals[i]);
    }

    /* Keep the environment reachable while the chunk runs: script.run loads
     * stored scripts later and has to give them the same globals. */
    lua_pushvalue(L, -1);
    lua_setfield(L, LUA_REGISTRYINDEX, LUA_ENGINE_SANDBOX_ENV);

    if(lua_setupvalue(L, -2, 1) == NULL) {
        /* A chunk without an _ENV upvalue cannot reach any global anyway. */
        lua_pop(L, 1);
    }

    return true;
}

static bool start_loaded(lua_engine_t *engine, uint32_t total_budget_ms)
{
    lua_State *co;

    /* The loaded chunk is on top of the main stack. Keep the coroutine alive
     * through the registry; the raw pointer is only valid while that reference
     * exists. */
    co = lua_newthread(engine->L);
    engine->thread_ref = luaL_ref(engine->L, LUA_REGISTRYINDEX);
    engine->co = co;
    *(lua_engine_t **)lua_getextraspace(co) = engine;

    lua_pushvalue(engine->L, -1);
    lua_xmove(engine->L, co, 1);
    lua_pop(engine->L, 1);

    lua_sethook(co, slice_hook, LUA_MASKCOUNT, LUA_ENGINE_HOOK_STEP);

    engine->cancel = false;
    engine->total_budget_ms = total_budget_ms;
    engine->run_start_ms = lua_port_millis();
    engine->slice_start_ms = engine->run_start_ms;
    engine->slice_ms = 0;
    engine->result_count = 0;
    engine->status = LUA_ENGINE_RUNNING;

    return true;
}

bool lua_engine_start(lua_engine_t *engine, const char *code,
                      uint32_t total_budget_ms, bool sandbox)
{
    int rc;

    if(engine == NULL || engine->L == NULL) {
        if(engine != NULL) {
            set_error(engine, "state not ready");
        }
        return false;
    }
    if(code == NULL) {
        set_error(engine, "null chunk");
        return false;
    }

    finish_run(engine);
    engine->error[0] = '\0';

    engine->result_base = lua_gettop(engine->L);
    rc = luaL_loadbufferx(engine->L, code, strlen(code), "=chunk", "t");
    if(rc != LUA_OK) {
        capture_error_from(engine, engine->L);
        lua_settop(engine->L, engine->result_base);
        return false;
    }

    if(sandbox && !apply_sandbox(engine)) {
        /* Never let a chunk run on the default globals: they contain the
         * libraries the sandbox exists to hide. */
        set_error(engine, "sandbox setup failed");
        lua_settop(engine->L, engine->result_base);
        return false;
    }

    return start_loaded(engine, total_budget_ms);
}

lua_engine_status_t lua_engine_poll(lua_engine_t *engine, uint32_t slice_ms)
{
    int nresults = 0;
    int rc;

    if(engine == NULL) {
        return LUA_ENGINE_ERROR;
    }
    if(engine->status != LUA_ENGINE_RUNNING || engine->co == NULL) {
        return engine->status;
    }

    engine->slice_ms = slice_ms;
    engine->slice_start_ms = lua_port_millis();

    rc = lua_resume(engine->co, engine->L, 0, &nresults);

    if(rc == LUA_YIELD) {
        return LUA_ENGINE_RUNNING;
    }

    lua_sethook(engine->co, NULL, 0, 0);

    if(rc == LUA_OK) {
        bool timed_out = (engine->total_budget_ms != 0) &&
                         ((uint32_t)(lua_port_millis() - engine->run_start_ms) >=
                          engine->total_budget_ms);

        /* A script can wrap its body in pcall and swallow the abort / budget
         * error, so check the flags again once it returns. */
        if(engine->cancel) {
            set_error(engine, "aborted");
            lua_settop(engine->L, engine->result_base);
            engine->status = LUA_ENGINE_ERROR;
        } else if(timed_out) {
            set_error(engine, "time budget exceeded");
            lua_settop(engine->L, engine->result_base);
            engine->status = LUA_ENGINE_ERROR;
        } else {
            int count = lua_gettop(engine->co);

            /* lua_xmove does not grow the destination stack, a script that
             * returns a lot of values would write past the main thread stack. */
            if(count > 0 && !lua_checkstack(engine->L, count + 1)) {
                set_error(engine, "too many results");
                lua_settop(engine->L, engine->result_base);
                engine->status = LUA_ENGINE_ERROR;
            } else {
                int i;

                for(i = 1; i <= count; i++) {
                    lua_pushvalue(engine->co, i);
                    lua_xmove(engine->co, engine->L, 1);
                }
                engine->result_count = count;
                lua_settop(engine->L, engine->result_base + count);
                engine->status = LUA_ENGINE_DONE;
            }
        }
    } else {
        bool timed_out;

        capture_error_from(engine, engine->co);
        timed_out = (engine->total_budget_ms != 0) &&
                    ((uint32_t)(lua_port_millis() - engine->run_start_ms) >=
                     engine->total_budget_ms);
        /* lua_port_interrupt raises a plain "interrupted" error from C loops;
         * report the reason the caller actually gave. */
        if(engine->cancel) {
            set_error(engine, "aborted");
        } else if(timed_out) {
            set_error(engine, "time budget exceeded");
        }

        lua_settop(engine->L, engine->result_base);
        engine->status = LUA_ENGINE_ERROR;
    }

    release_thread(engine);
    return engine->status;
}

void lua_engine_abort(lua_engine_t *engine)
{
    /* The next hook call raises an error. C code that never returns to the VM
     * (pattern matching) is reached through lua_port_interrupt() instead, and
     * other blocking C calls report the C-call boundary error. */
    if(engine != NULL && engine->status == LUA_ENGINE_RUNNING) {
        engine->cancel = true;
    }
}

bool lua_engine_interrupt_requested(const lua_engine_t *engine)
{
    if(engine->cancel) {
        return true;
    }

    return (engine->total_budget_ms != 0) &&
           ((uint32_t)(lua_port_millis() - engine->run_start_ms) >= engine->total_budget_ms);
}

bool lua_engine_is_ready(const lua_engine_t *engine)
{
    return engine != NULL && engine->L != NULL;
}

bool lua_engine_is_running(const lua_engine_t *engine)
{
    return engine != NULL && engine->status == LUA_ENGINE_RUNNING;
}

lua_engine_status_t lua_engine_status(const lua_engine_t *engine)
{
    return (engine != NULL) ? engine->status : LUA_ENGINE_ERROR;
}

const char *lua_engine_error(const lua_engine_t *engine)
{
    return (engine != NULL) ? engine->error : "no engine";
}

int lua_engine_result_count(const lua_engine_t *engine)
{
    return (engine != NULL) ? engine->result_count : 0;
}

lua_State *lua_engine_state(lua_engine_t *engine)
{
    return (engine != NULL) ? engine->L : NULL;
}

size_t lua_engine_used_bytes(const lua_engine_t *engine)
{
    return (engine != NULL) ? engine->used : 0;
}

size_t lua_engine_peak_bytes(const lua_engine_t *engine)
{
    return (engine != NULL) ? engine->peak : 0;
}

size_t lua_engine_quota_bytes(const lua_engine_t *engine)
{
    return (engine != NULL) ? engine->quota : 0;
}

bool lua_engine_register_function(lua_engine_t *engine, const char *name, lua_CFunction fn)
{
    if(engine == NULL || engine->L == NULL || name == NULL || fn == NULL) {
        return false;
    }

    lua_pushcfunction(engine->L, fn);
    lua_setglobal(engine->L, name);
    return true;
}

/* Push the global table named 'table', creating it when it does not exist. */
static void push_or_create_table(lua_engine_t *engine, const char *table)
{
    lua_State *L = engine->L;

    lua_getglobal(L, table);
    if(!lua_istable(L, -1)) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setglobal(L, table);
    }
}

bool lua_engine_register_table_function(lua_engine_t *engine, const char *table,
                                        const char *name, lua_CFunction fn)
{
    if(engine == NULL || engine->L == NULL || table == NULL || name == NULL || fn == NULL) {
        return false;
    }

    push_or_create_table(engine, table);
    lua_pushcfunction(engine->L, fn);
    lua_setfield(engine->L, -2, name);
    lua_pop(engine->L, 1);
    return true;
}

bool lua_engine_register_table_number(lua_engine_t *engine, const char *table,
                                      const char *name, lua_Number value)
{
    if(engine == NULL || engine->L == NULL || table == NULL || name == NULL) {
        return false;
    }

    push_or_create_table(engine, table);
    lua_pushnumber(engine->L, value);
    lua_setfield(engine->L, -2, name);
    lua_pop(engine->L, 1);
    return true;
}

bool lua_engine_allow_global(lua_engine_t *engine, const char *name)
{
    size_t i;

    if(engine == NULL || name == NULL || name[0] == '\0') {
        return false;
    }

    for(i = 0; i < engine->extra_global_count; i++) {
        if(strcmp(engine->extra_globals[i], name) == 0) {
            return true;
        }
    }

    if(engine->extra_global_count >= LUA_ENGINE_MAX_EXTRA_GLOBALS) {
        return false;
    }

    snprintf(engine->extra_globals[engine->extra_global_count],
             sizeof(engine->extra_globals[0]), "%s", name);
    engine->extra_global_count++;
    return true;
}

void lua_engine_collect(lua_engine_t *engine)
{
    if(engine != NULL && engine->L != NULL) {
        lua_gc(engine->L, LUA_GCCOLLECT, 0);
    }
}
