/********************************************************************************************************
 * @file    lua_service.h
 *
 * @brief   Lua execution service of the MCP demo.
 *
 *          Lua parsing and execution need more stack than the MCP transport
 *          tasks own, so all chunks are compiled and run on a dedicated worker
 *          task. The MCP layer submits a chunk and blocks until the worker
 *          reports the result.
 *
 *          Every chunk runs in the sandbox: a private _ENV with the standard
 *          safe libraries plus the host tables "sys" (millis, delay, heap,
 *          version), "gpio" (mode, write, read), "pwm" (start, stop on
 *          GPIO2..3) and "script" (run a stored script inline), no
 *          os/io/debug/package. A time budget stops a runaway foreground
 *          script.
 *
 *          script.run(name, ...) loads "/lua_<name>.lua" and runs it in the
 *          caller's sandbox environment, so the callee sees the same globals
 *          and its arguments/return values are passed through. Nesting is
 *          limited to LUA_SCRIPT_MAX_DEPTH to keep recursion bounded.
 *
 *          lua_service_run() runs a chunk to completion (bounded), while
 *          lua_service_start() keeps a chunk running in the background until it
 *          returns or lua_service_stop() aborts it. Both use slices, so the MCP
 *          transports stay responsive; a background script should call
 *          sys.delay() in its loop to yield the CPU.
 *
 *          main() starts the script selected with lua.autostart in the
 *          background at power on, so a script persisted with lua.update runs
 *          again after a reset without a network connection.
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
#ifndef LUA_SERVICE_H
#define LUA_SERVICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Memory quota of the Lua state and stack of the worker task. The quota has to
 * hold the caller plus a stored script loaded by script.run(), so a full 4 KB
 * game script fits with its tables. The board keeps 120 KB or more of heap
 * free, so 80 KB leaves enough headroom for WiFi and the other tasks. */
#define LUA_SERVICE_QUOTA_BYTES         (80 * 1024)
#define LUA_SERVICE_TASK_STACK          (16 * 1024)
/* Default wall clock budget of one script run. */
#define LUA_SERVICE_BUDGET_MS           (5000)

/**
 * @brief  Start the Lua worker task.
 *
 * @return true when the task and the synchronization objects were created
 */
bool lua_service_init(void);

/**
 * @brief  Compile a chunk without running it, used before a script is stored.
 *
 * @param  error      receives the compiler message on failure
 * @return true when the chunk compiles
 */
bool lua_service_check(const char *code, char *error, size_t error_size);

/**
 * @brief  Run a chunk in the sandbox and capture its output.
 *
 * 'print' output plus the values returned by the chunk are written into
 * output. The call blocks until the script finished, its budget expired or it
 * was stopped.
 *
 * @param  budget_ms  0 uses LUA_SERVICE_BUDGET_MS
 * @param  output     receives the captured output, always NUL terminated
 * @param  error      receives the runtime error on failure
 * @return true when the chunk completed without an error
 */
bool lua_service_run(const char *code, uint32_t budget_ms,
                     char *output, size_t output_size,
                     char *error, size_t error_size);

/**
 * @brief  Start a chunk in the background.
 *
 * The call returns once the chunk compiled and started; the script then runs
 * without a time budget until it returns or lua_service_stop() aborts it. Only
 * one background script can run at a time and it excludes lua_service_run()
 * and lua_service_check() until it finished.
 *
 * @return false when the chunk does not compile or a background script is
 *         already running, with the reason in error
 */
bool lua_service_start(const char *code, char *error, size_t error_size);

/**
 * @brief  Stop the background script and wait (at most 3 s) for the worker.
 *
 * @return true when no background script is running after the call
 */
bool lua_service_stop(void);

/**
 * @brief  Query the background script.
 *
 * @param  last_output  receives the tail of the print output, may be NULL
 * @return true while a background script is running
 */
bool lua_service_background_running(char *last_output, size_t output_size);

#ifdef __cplusplus
}
#endif

#endif  // LUA_SERVICE_H
