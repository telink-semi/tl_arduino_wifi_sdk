/********************************************************************************************************
 * @file    mcp_lua_demo.ino
 *
 * @brief   MCP + Lua demo: join WiFi, expose the MCP JSON-RPC endpoint on a TCP
 *          port and on POST /mcp, and run Lua scripts through the MCP tools.
 *
 *          The MCP server and the script tools are documented by the
 *          "lua.help" tool and by the tools/list response:
 *
 *            system.restart           reboot the board, applies autostart changes
 *            lua.help / lua.api       Lua usage guide / the same list as JSON
 *            lua.update {name, code}  store a script in flash
 *            lua.autostart {name}     select the script started at power on
 *            lua.list / lua.read      inspect the stored scripts
 *            lua.remove {name}        delete a script
 *            lua.run {name}|{code}    run a script in the sandbox
 *            lua.start {name}|{code}  keep it running in the background
 *            lua.stop / lua.status    control and inspect the background script
 *
 *          The script selected with lua.autostart is started in the background
 *          at power on, before WiFi, so it can drive GPIO without a network.
 *          Store it with lua.update, select it with lua.autostart and call
 *          system.restart (or power-cycle the board) to apply it. GPIO is
 *          driven from Lua only, the MCP tool list has no direct gpio.* entry.
 *
 *          WiFi credentials come from /config.json, written by the WebServer
 *          configuration page; hold the key on MCP_CONFIG_KEY_PIN while the
 *          board boots to enter that page again.
 *
 *          Test from a PC on the same network:
 *            POST /mcp (Streamable HTTP, used by TRAE):
 *              url = http://<board-ip>/mcp
 *            or raw TCP lines with nc:
 *              nc <board-ip> 8899
 *              {"jsonrpc":"2.0","id":1,"method":"initialize","params":{}}
 *              {"jsonrpc":"2.0","id":2,"method":"tools/list"}
 *              {"jsonrpc":"2.0","id":3,"method":"tools/call","params":
 *                {"name":"lua.help","arguments":{}}}
 *
 * @author  Telink WIFI GROUP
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
#include <port_interface.h>
#include <WiFiCommon.h>

#include "WiFiConfigure.h"
#include "lua_service.h"
#include "lua_store.h"
#include "mcp_server.h"

/* Hold this key low at reset to start the WiFi configuration page. */
#define MCP_CONFIG_KEY_PIN  GPIO4

/* 8899 is not a registered service, the host bridge connects to it directly. */
#define MCP_SERVER_PORT     (8899)
/* Streamable HTTP endpoint used by TRAE: http://<board-ip>/mcp */
#define MCP_HTTP_PORT       (80)
#define MCP_HEARTBEAT_MS    (30000)

static bool s_server_started;
static uint32_t s_heartbeat_ms;

static void startService(void) {
  bool tcp_ok;
  bool http_ok;

  if(s_server_started) {
    return;
  }

  log_i("station ip: %s", WiFi.localIP().toString().c_str());

  tcp_ok = mcp_server_start(MCP_SERVER_PORT);
  if(tcp_ok) {
    log_i("mcp tcp transport ready on port %d", MCP_SERVER_PORT);
  } else {
    log_e("mcp_server_start failed");
  }

  http_ok = mcp_http_start(MCP_HTTP_PORT);
  if(http_ok) {
    log_i("mcp http transport ready: http://%s:%d/mcp",
          WiFi.localIP().toString().c_str(), MCP_HTTP_PORT);
  } else {
    log_e("mcp_http_start failed");
  }

  s_server_started = tcp_ok || http_ok;
}

/* Start the script selected with lua.autostart in the background. It runs
 * before WiFi is up so a network-free script (GPIO, timers) still works after a
 * power cycle. */
static void startAutostartScript(void) {
  char name[LUA_STORE_MAX_NAME + 1];
  char *source;
  char error[192];

  if(lua_store_get_autostart(name, sizeof(name)) < 0) {
    log_i("no autostart script selected");
    return;
  }

  source = (char *)malloc(LUA_STORE_MAX_SCRIPT + 1);
  if(source == NULL) {
    log_e("autostart script: out of memory");
    return;
  }

  if(lua_store_read(name, source, LUA_STORE_MAX_SCRIPT + 1) < 0) {
    log_e("autostart script %s not found", name);
    free(source);
    return;
  }

  if(lua_service_start(source, error, sizeof(error))) {
    log_i("autostart script %s started", name);
  } else {
    log_e("autostart script %s failed: %s", name, error);
  }

  free(source);
}

void setup() {
  logSystemInit(115200, LOG_LEVEL_INFO);

  if(!port_fs_init()) {
    log_e("littlefs mount failed, scripts cannot be stored");
  }

  if(!lua_service_init()) {
    log_e("lua_service_init failed");
  }

  startAutostartScript();

  WiFiConfigureClass wifiConfigure;
  wifiConfigure.run(MCP_CONFIG_KEY_PIN);

  startService();

  s_heartbeat_ms = millis();
}

void loop() {
  /* A missing AP must not keep the MCP endpoint down if WiFi recovers later. */
  if(!s_server_started) {
    startService();
  }

  if(millis() - s_heartbeat_ms >= MCP_HEARTBEAT_MS) {
    s_heartbeat_ms = millis();
    log_i("mcp lua demo alive, heap free: %d", System.heapSize());
  }

  delay(50);
}
