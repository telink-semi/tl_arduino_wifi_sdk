/********************************************************************************************************
 * @file    mcp_server.h
 *
 * @brief   Minimal Model Context Protocol server for the W91 MCP + Lua demo.
 *
 *          Two transports are provided because this application does not
 *          enable the BLE stack:
 *
 *            TCP   newline terminated JSON-RPC lines on MCP_SERVER_PORT,
 *                  used by nc / scripts (one client at a time).
 *            HTTP  Streamable HTTP: POST /mcp carries one JSON-RPC message,
 *                  a request is answered with a JSON body and a notification
 *                  with 202 Accepted. This is what TRAE and other MCP clients
 *                  connect to with url = http://<board-ip>/mcp.
 *
 *          Supported requests: initialize, ping, tools/list, tools/call and the
 *          notifications/initialized notification.
 *
 *          Tools:
 *            device.info      name, version, uptime, free/min-free heap, IP, Lua state
 *            device.echo      { "text": "..." } returns the text
 *            system.restart   reboots the board and applies autostart changes
 *            lua.help         Lua functions, limits and script tool usage
 *            lua.api          the same interface list as a JSON document
 *            lua.list         stored scripts and their sizes
 *            lua.read         { "name": "..." } returns the stored source
 *            lua.update       { "name", "code" } compiles and stores a script, does not run it
 *            lua.autostart    { "name" } selects the script started at power on and reports it
 *            lua.remove       { "name": "..." } deletes a stored script
 *            lua.run          { "name" } or { "code" } runs it, 5 s limit, returns output
 *            lua.start        runs it in the background until lua.stop
 *            lua.stop         aborts the background script
 *            lua.status       background state and the last 511 bytes of output
 *
 *          The script selected with lua.autostart is started in the background
 *          at power on, before WiFi, and follows the same lifecycle as
 *          lua.start. It is stored with lua.update, selected with lua.autostart
 *          and applied with system.restart or a power cycle. GPIO is exposed to
 *          Lua only, there is no direct gpio.* MCP tool. Lua can also drive
 *          GPIO15..18 as PWM through pwm.start/pwm.stop and call another stored
 *          script with script.run(name, ...).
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
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Protocol version and server identity reported by initialize. */
#define MCP_SERVER_PROTOCOL_VERSION "2024-11-05"
#define MCP_SERVER_NAME             "w91-mcp-lua"
#define MCP_SERVER_VERSION          "1.12.0"

/* Longest accepted request line: a 4096-byte script can double in size once the
 * JSON string is escaped, plus the JSON-RPC envelope. */
#define MCP_SERVER_LINE_SIZE        (2 * 4096 + 1024)

/**
 * @brief  Start the TCP transport: bind the port and serve one client at a
 *         time in a dedicated task.
 *
 * The WiFi station has to be connected before the call, the listen socket is
 * bound to INADDR_ANY so the port is reachable on the station address.
 *
 * @param  port  TCP port, 0 is rejected
 * @return true when the task was created
 */
bool mcp_server_start(uint16_t port);

/**
 * @brief  Start the HTTP transport (Streamable HTTP MCP endpoint).
 *
 * Serves POST /mcp (JSON-RPC request in, JSON response out, 202 for
 * notifications) and answers GET /mcp with 405 because this server never
 * pushes messages. Usually port 80, so TRAE can use
 * url = http://<board-ip>/mcp.
 *
 * @param  port  HTTP port, 0 is rejected
 * @return true when the HTTP server is running and /mcp is registered
 */
bool mcp_http_start(uint16_t port);

#ifdef __cplusplus
}
#endif
