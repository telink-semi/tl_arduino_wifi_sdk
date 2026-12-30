/********************************************************************************************************
 * @file    lua_engine.h
 *
 * @brief   Lua 5.4 state wrapper for the W91: hard memory quota, console
 *          redirection, an instruction budget and a sliced coroutine runner.
 *
 *          This is the C port of tl_arduino_ble_src/sdk/libraries/Lua
 *          (LuaEngine). The script loading from LittleFS (LuaFs) and the plugin
 *          manager (LuaPlugin) are not part of the demo; scripts are passed as
 *          C strings, and the same start/poll slicing keeps the caller's loop
 *          responsive while a long chunk runs.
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
#ifndef LUA_ENGINE_H
#define LUA_ENGINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lua.h"

/* Number of extra globals the sandbox may expose (register the API table with
 * lua_engine_register_* and add its name with lua_engine_allow_global). */
#define LUA_ENGINE_MAX_EXTRA_GLOBALS 5

/* Registry key of the sandbox _ENV table, so a stored script loaded at run
 * time (script.run) executes with the same globals as its caller. */
#define LUA_ENGINE_SANDBOX_ENV       "w91.lua.sandbox_env"

/* Instruction count between two hook calls; also the overrun granularity. */
#define LUA_ENGINE_HOOK_STEP         1000

typedef enum {
    LUA_ENGINE_IDLE = 0,
    LUA_ENGINE_RUNNING,
    LUA_ENGINE_DONE,
    LUA_ENGINE_ERROR
} lua_engine_status_t;

typedef struct {
    lua_State *L;
    size_t quota;
    size_t used;
    size_t peak;
    uint32_t budget;
    char error[192];

    lua_State *co;
    int thread_ref;
    lua_engine_status_t status;
    int result_base;
    int result_count;
    uint32_t slice_ms;
    uint32_t slice_start_ms;
    uint32_t run_start_ms;
    uint32_t total_budget_ms;
    bool cancel;
    char extra_globals[LUA_ENGINE_MAX_EXTRA_GLOBALS][16];
    size_t extra_global_count;
} lua_engine_t;

/**
 * @brief  Create a state whose allocator refuses to grow past quota_bytes.
 *
 * The standard libraries are opened inside a protected call, so an undersized
 * quota is reported through lua_engine_error() instead of hitting the panic
 * function. Pass open_libraries = false to split state creation from the
 * library setup.
 */
bool lua_engine_begin(lua_engine_t *engine, size_t quota_bytes, bool open_libraries);
bool lua_engine_open_libraries(lua_engine_t *engine);
void lua_engine_end(lua_engine_t *engine);

/**
 * @brief  Load and run one text chunk to completion.
 *
 * When instruction_budget is not zero a count hook raises "instruction budget
 * exceeded" once that many Lua VM instructions have been executed. For long
 * running scripts use the sliced runner below instead.
 */
bool lua_engine_run(lua_engine_t *engine, const char *code,
                    uint32_t instruction_budget, int nresults);

/**
 * @brief  Sliced runner: the chunk runs inside a coroutine and a count hook
 *         yields when the slice runs out, so the caller keeps running.
 *
 * lua_engine_poll() must be called repeatedly until it returns something other
 * than LUA_ENGINE_RUNNING. total_budget_ms (0 = unlimited) aborts a script that
 * never finishes. sandbox = true gives the chunk its own _ENV with a whitelist
 * of safe globals (no os/io/debug/package/load/require).
 */
bool lua_engine_start(lua_engine_t *engine, const char *code,
                      uint32_t total_budget_ms, bool sandbox);
lua_engine_status_t lua_engine_poll(lua_engine_t *engine, uint32_t slice_ms);
void lua_engine_abort(lua_engine_t *engine);

bool lua_engine_is_ready(const lua_engine_t *engine);
bool lua_engine_is_running(const lua_engine_t *engine);
lua_engine_status_t lua_engine_status(const lua_engine_t *engine);
const char *lua_engine_error(const lua_engine_t *engine);
int lua_engine_result_count(const lua_engine_t *engine);
lua_State *lua_engine_state(lua_engine_t *engine);

size_t lua_engine_used_bytes(const lua_engine_t *engine);
size_t lua_engine_peak_bytes(const lua_engine_t *engine);
size_t lua_engine_quota_bytes(const lua_engine_t *engine);

/* True when abort() was called or the total time budget is used up. Read by
 * lua_port_interrupt() from long running C loops (pattern matching), which the
 * VM count hook cannot reach. */
bool lua_engine_interrupt_requested(const lua_engine_t *engine);

/* Register a C function as a global, or inside a global table that is created
 * on first use: sys = {}; sys.millis = function() ... end */
bool lua_engine_register_function(lua_engine_t *engine, const char *name, lua_CFunction fn);
bool lua_engine_register_table_function(lua_engine_t *engine, const char *table,
                                        const char *name, lua_CFunction fn);
bool lua_engine_register_table_number(lua_engine_t *engine, const char *table,
                                      const char *name, lua_Number value);

/* Add a global name to the sandbox environment. Register the host API before
 * calling lua_engine_start(..., sandbox = true). */
bool lua_engine_allow_global(lua_engine_t *engine, const char *name);

void lua_engine_collect(lua_engine_t *engine);

/* Script output capture. While a buffer is set, lua_port_write appends the
 * script output there instead of the console, which lets the MCP layer return
 * 'print' output to the caller. */
void lua_port_set_capture(char *buffer, size_t size);
void lua_port_clear_capture(void);
size_t lua_port_capture_length(void);

#endif  // LUA_ENGINE_H
