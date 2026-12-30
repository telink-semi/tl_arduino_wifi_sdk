/********************************************************************************************************
 * @file    mcp_server.c
 *
 * @brief   Minimal MCP server (JSON-RPC 2.0 over TCP and Streamable HTTP) with
 *          the Lua script tools of the demo.
 *
 *          Framing: one JSON-RPC message per '\n' terminated line, the same
 *          boundary the BLE reference uses. Several messages may arrive in one
 *          TCP segment and one message may be split over segments; the line
 *          assembler handles both.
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
#include "mcp_server.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>

#include "FreeRTOS.h"
#include "cmsis_os.h"
#include "task.h"

#include "cjson/cJSON.h"
/*
 * port_interface.h pulls the freebsd/lwip headers, they define likely/unlikely
 * unconditionally, so it has to come before tlsr_http_server.h which includes
 * esp_compiler.h with the same macros.
 */
#include "port_interface.h"
#include "tlsr_http_server.h"

#include "lua_service.h"
#include "lua_store.h"

#define MCP_SERVER_STACK_SIZE   (16 * 1024)
/* Largest JSON-RPC body accepted on POST /mcp: a 4096-byte script can double in
 * size once the JSON string is escaped, plus the JSON-RPC envelope. */
#define MCP_HTTP_BODY_MAX       (2 * 4096 + 8192)
/* Total time allowed to read one request body before answering 408. */
#define MCP_HTTP_BODY_TIMEOUT_MS (2000)
/* Size of the text block returned by lua.run. */
#define MCP_LUA_OUTPUT_SIZE     (2048)
/* Idle time after which a TCP client is dropped: the transport serves one
 * client at a time, a half open connection must not hold it forever. */
#define MCP_TCP_RECV_TIMEOUT_S  120

#define MCP_LOG(fmt, ...)       log_i("[mcp] " fmt, ##__VA_ARGS__)

typedef struct {
    uint16_t port;
    uint32_t requests;
    int listen_fd;
    bool started;
} mcp_server_t;

/* Reply sink: a TCP client fd, an HTTP request, or neither for a notification
 * that produces no output. */
typedef struct {
    int fd;
    httpd_req_t *req;
} mcp_reply_t;

static mcp_server_t g_server;
static httpd_handle_t g_http_server;

static uint32_t now_ms(void)
{
    return port_millis();
}

static bool send_all(int fd, const char *data, size_t len)
{
    size_t sent = 0;

    while(sent < len) {
        int written = (int)send(fd, data + sent, len - sent, 0);
        if(written <= 0) {
            return false;
        }
        sent += (size_t)written;
    }

    return true;
}

/* Serialize one document and push it to the peer: one newline terminated line
 * on TCP, a plain JSON body on HTTP. Takes ownership of the document. */
static void send_document(mcp_reply_t *out, cJSON *document)
{
    char *text;
    size_t length;

    if(document == NULL) {
        return;
    }

    text = cJSON_PrintUnformatted(document);
    cJSON_Delete(document);
    if(text == NULL) {
        MCP_LOG("reply out of memory");
        return;
    }
    length = strlen(text);

    if(out->req != NULL) {
        httpd_resp_set_type(out->req, "application/json");
        httpd_resp_set_hdr(out->req, "Cache-Control", "no-store");
        httpd_resp_send(out->req, text, (ssize_t)length);
    } else if(out->fd >= 0) {
        if(!send_all(out->fd, text, length) || !send_all(out->fd, "\n", 1)) {
            MCP_LOG("send failed: %d", errno);
        }
    }

    cJSON_free(text);
}

/* id is consumed: it is either the echoed request id or a JSON null when the
 * request could not be parsed. */
static void send_result(mcp_reply_t *out, cJSON *id, cJSON *result)
{
    cJSON *response = cJSON_CreateObject();

    cJSON_AddStringToObject(response, "jsonrpc", "2.0");
    cJSON_AddItemToObject(response, "id", (id != NULL) ? id : cJSON_CreateNull());
    cJSON_AddItemToObject(response, "result", result);
    send_document(out, response);
}

static void send_error(mcp_reply_t *out, cJSON *id, int code, const char *message)
{
    cJSON *error = cJSON_CreateObject();
    cJSON *response = cJSON_CreateObject();

    cJSON_AddNumberToObject(error, "code", code);
    cJSON_AddStringToObject(error, "message", message);

    cJSON_AddStringToObject(response, "jsonrpc", "2.0");
    cJSON_AddItemToObject(response, "id", (id != NULL) ? id : cJSON_CreateNull());
    cJSON_AddItemToObject(response, "error", error);
    send_document(out, response);
}

/* tools/call result: a single text content block plus the isError flag. */
static cJSON *make_text_result(const char *text, bool is_error)
{
    cJSON *result = cJSON_CreateObject();
    cJSON *content = cJSON_AddArrayToObject(result, "content");
    cJSON *item = cJSON_CreateObject();

    cJSON_AddStringToObject(item, "type", "text");
    cJSON_AddStringToObject(item, "text", text);
    cJSON_AddItemToArray(content, item);
    cJSON_AddBoolToObject(result, "isError", is_error);

    return result;
}

static void reply_text(mcp_reply_t *out, cJSON *id, const char *text, bool is_error)
{
    send_result(out, id, make_text_result(text, is_error));
}

static cJSON *make_empty_schema(void)
{
    cJSON *schema = cJSON_CreateObject();

    cJSON_AddStringToObject(schema, "type", "object");
    cJSON_AddItemToObject(schema, "properties", cJSON_CreateObject());
    cJSON_AddBoolToObject(schema, "additionalProperties", 0);

    return schema;
}

static cJSON *make_echo_schema(void)
{
    cJSON *schema = make_empty_schema();
    cJSON *properties = cJSON_GetObjectItemCaseSensitive(schema, "properties");
    cJSON *text = cJSON_CreateObject();
    cJSON *required = cJSON_AddArrayToObject(schema, "required");

    cJSON_AddStringToObject(text, "type", "string");
    cJSON_AddStringToObject(text, "description", "Text to echo back");
    cJSON_AddItemToObject(properties, "text", text);
    cJSON_AddItemToArray(required, cJSON_CreateString("text"));

    return schema;
}

static cJSON *make_name_schema(void)
{
    cJSON *schema = make_empty_schema();
    cJSON *properties = cJSON_GetObjectItemCaseSensitive(schema, "properties");
    cJSON *name = cJSON_CreateObject();
    cJSON *required = cJSON_AddArrayToObject(schema, "required");

    cJSON_AddStringToObject(name, "type", "string");
    cJSON_AddStringToObject(name, "description",
                            "Script name, [A-Za-z0-9_-] up to 24 characters");
    cJSON_AddStringToObject(name, "pattern", "^[A-Za-z0-9_-]{1,24}$");
    cJSON_AddItemToObject(properties, "name", name);
    cJSON_AddItemToArray(required, cJSON_CreateString("name"));

    return schema;
}

static cJSON *make_update_schema(void)
{
    cJSON *schema = make_name_schema();
    cJSON *properties = cJSON_GetObjectItemCaseSensitive(schema, "properties");
    cJSON *code = cJSON_CreateObject();
    cJSON *required = cJSON_GetObjectItemCaseSensitive(schema, "required");

    cJSON_AddStringToObject(code, "type", "string");
    cJSON_AddStringToObject(code, "description",
                            "Lua source, compiled before it is stored");
    cJSON_AddNumberToObject(code, "maxLength", LUA_STORE_MAX_SCRIPT);
    cJSON_AddItemToObject(properties, "code", code);
    cJSON_AddItemToArray(required, cJSON_CreateString("code"));

    return schema;
}

static cJSON *make_run_schema(void)
{
    cJSON *schema = make_empty_schema();
    cJSON *properties = cJSON_GetObjectItemCaseSensitive(schema, "properties");
    cJSON *name = cJSON_CreateObject();
    cJSON *code = cJSON_CreateObject();

    cJSON_AddStringToObject(name, "type", "string");
    cJSON_AddStringToObject(name, "description", "Stored script name, see lua.list");
    cJSON_AddStringToObject(name, "pattern", "^[A-Za-z0-9_-]{1,24}$");
    cJSON_AddStringToObject(code, "type", "string");
    cJSON_AddStringToObject(code, "description",
                            "Inline Lua source, used when name is absent; "
                            "call lua.help or lua.api for the available functions");
    cJSON_AddItemToObject(properties, "name", name);
    cJSON_AddItemToObject(properties, "code", code);

    return schema;
}

static cJSON *make_autostart_schema(void)
{
    cJSON *schema = make_empty_schema();
    cJSON *properties = cJSON_GetObjectItemCaseSensitive(schema, "properties");
    cJSON *name = cJSON_CreateObject();

    cJSON_AddStringToObject(name, "type", "string");
    cJSON_AddStringToObject(name, "description",
                            "Stored script to run at power on; omit to query, "
                            "empty string to disable");
    cJSON_AddStringToObject(name, "pattern", "^([A-Za-z0-9_-]{1,24})?$");
    cJSON_AddItemToObject(properties, "name", name);

    return schema;
}

static void add_tool(cJSON *tools, const char *name, const char *description, cJSON *schema)
{
    cJSON *tool = cJSON_CreateObject();

    cJSON_AddStringToObject(tool, "name", name);
    cJSON_AddStringToObject(tool, "description", description);
    cJSON_AddItemToObject(tool, "inputSchema", schema);
    cJSON_AddItemToArray(tools, tool);
}

static const char *argument_string(cJSON *params, const char *key)
{
    cJSON *arguments = cJSON_GetObjectItemCaseSensitive(params, "arguments");
    cJSON *item = (arguments != NULL) ?
                  cJSON_GetObjectItemCaseSensitive(arguments, key) : NULL;

    return (cJSON_IsString(item) && item->valuestring != NULL) ? item->valuestring : NULL;
}

static void device_ip(char *ip, size_t size)
{
    ip_addr_t addr;

    ip[0] = '\0';
    port_wifi_sta_get_ip_addr(&addr);
    if(!ip_addr_isany(&addr)) {
        snprintf(ip, size, "%s", ipaddr_ntoa(&addr));
    }
}

static const char *const s_lua_help =
    "Lua 5.4 sandbox for this board.\n"
    "Limits: 80 KB state quota, script <= 4096 bytes, name = [A-Za-z0-9_-]{1,24}.\n"
    "lua.run returns at most 2047 bytes of output and stops after 5 s.\n"
    "lua.start has no time limit and runs until it returns or lua.stop.\n"
    "Globals: base, string, table, math, utf8, coroutine plus the host tables sys/gpio/pwm.\n"
    "Blocked: os, io, package, debug, load, loadfile, dofile, require.\n"
    "Host functions:\n"
    "  sys.millis()                  milliseconds since boot\n"
    "  sys.delay(ms)                 sleep 0..60000 ms, yields the CPU, use it in loops\n"
    "                                (counts toward the 5 s lua.run budget, the\n"
    "                                background script is not limited)\n"
    "  sys.heap()                    free heap in bytes\n"
    "  sys.version                   Lua version number\n"
    "  gpio.mode(pin, mode)          mode: input | output | up | down\n"
    "  gpio.write(pin, value)        value: 1/0, true/false, high/low, on/off\n"
    "  gpio.read(pin)                returns 0 or 1\n"
    "  pwm.start(pin, freq_hz, duty) pin 2..3, freq 306..500000, duty 0..100 %\n"
    "  pwm.stop(pin)                 stop, the pin keeps the park level\n"
    "  script.run(name, ...)         run a stored script in the same sandbox,\n"
    "                                passes the arguments and returns its results\n"
    "PWM notes: each phase is limited to 1638 us, so a duty of 1..99 may need a\n"
    "higher frequency; duty 0 and 100 hold the pin low/high.\n"
    "Stored scripts can call each other with script.run(name, ...): the callee\n"
    "sees the globals of the caller, nesting is limited to 8 levels, and a\n"
    "missing or uncompilable script raises a Lua error that lua.run reports.\n"
    "Script tools:\n"
    "  lua.update {name, code}       compile and store in flash, does NOT run it\n"
    "  lua.autostart {name}          select the stored script started at power on\n"
    "  lua.list                      list stored scripts and sizes\n"
    "  lua.read {name}               read a stored script back\n"
    "  lua.remove {name}             delete a stored script\n"
    "  lua.run {name}|{code}         run to completion (5 s), returns print output\n"
    "  lua.start {name}|{code}       run in the background (no budget) until lua.stop\n"
    "  lua.stop                      abort the background script\n"
    "  lua.status                    background state and last 511 bytes of output\n"
    "  lua.help / lua.api            this text / the same interfaces as JSON\n"
    "  system.restart                reboot the board, applies autostart changes\n"
    "Autostart script:\n"
    "  lua.autostart {name} selects any stored script to start in the\n"
    "  background at power on, before WiFi; it runs like lua.start and has no\n"
    "  time limit. lua.autostart without a name reports the selection and\n"
    "  {name:''} disables it. The script has to be stored first; call lua.stop\n"
    "  before lua.update when it is running, then call system.restart or\n"
    "  power-cycle the board.\n"
    "  GPIO is driven from Lua only, there is no direct gpio.* MCP tool.\n"
    "Blink example: gpio.mode(15,'output') while true do gpio.write(15,1)\n"
    "  sys.delay(300) gpio.write(15,0) sys.delay(300) end\n"
    "Script call example: store 'helper' with lua.update, then run\n"
    "  script.run('helper', 15) from another script or from lua.run.";

static void handle_lua_update(mcp_reply_t *out, cJSON *id, cJSON *params)
{
    const char *name = argument_string(params, "name");
    const char *code = argument_string(params, "code");
    char error[192];
    char text[96];

    if(name == NULL || !lua_store_valid_name(name)) {
        reply_text(out, id, "invalid name, use [A-Za-z0-9_-] up to 24 characters", true);
        return;
    }
    if(code == NULL || code[0] == '\0') {
        reply_text(out, id, "missing arguments.code", true);
        return;
    }
    if(strlen(code) > LUA_STORE_MAX_SCRIPT) {
        reply_text(out, id, "script too large, the limit is 4096 bytes", true);
        return;
    }

    if(!lua_service_check(code, error, sizeof(error))) {
        snprintf(text, sizeof(text), "compile error: %s", error);
        reply_text(out, id, text, true);
        return;
    }

    if(!lua_store_write(name, code, strlen(code))) {
        reply_text(out, id, "cannot write the script to flash", true);
        return;
    }

    snprintf(text, sizeof(text), "stored lua_%s.lua (%lu bytes)",
             name, (unsigned long)strlen(code));
    reply_text(out, id, text, false);
}

/* lua.autostart: select, query (no name) or clear (empty name) the script that
 * runs in the background at power on. */
static void handle_lua_autostart(mcp_reply_t *out, cJSON *id, cJSON *params)
{
    const char *name = argument_string(params, "name");
    char current[LUA_STORE_MAX_NAME + 1];
    char text[128];
    char probe[2];

    if(name == NULL) {
        if(lua_store_get_autostart(current, sizeof(current)) < 0) {
            reply_text(out, id, "autostart: none", false);
        } else {
            snprintf(text, sizeof(text), "autostart: %s", current);
            reply_text(out, id, text, false);
        }
        return;
    }

    if(name[0] == '\0') {
        lua_store_clear_autostart();
        reply_text(out, id, "autostart disabled", false);
        return;
    }

    if(!lua_store_valid_name(name)) {
        reply_text(out, id, "invalid name, use [A-Za-z0-9_-] up to 24 characters", true);
        return;
    }
    if(lua_store_read(name, probe, sizeof(probe)) < 0) {
        reply_text(out, id, "script not found, store it with lua.update first", true);
        return;
    }
    if(!lua_store_set_autostart(name)) {
        reply_text(out, id, "cannot write the autostart setting to flash", true);
        return;
    }

    snprintf(text, sizeof(text), "autostart set to %s, power-cycle the board to run it", name);
    reply_text(out, id, text, false);
}

static void handle_lua_read(mcp_reply_t *out, cJSON *id, cJSON *params)
{
    const char *name = argument_string(params, "name");
    char *source;
    int length;

    if(name == NULL || !lua_store_valid_name(name)) {
        reply_text(out, id, "invalid name, use [A-Za-z0-9_-] up to 24 characters", true);
        return;
    }

    source = malloc(LUA_STORE_MAX_SCRIPT + 1);
    if(source == NULL) {
        reply_text(out, id, "out of memory", true);
        return;
    }

    length = lua_store_read(name, source, LUA_STORE_MAX_SCRIPT + 1);
    if(length < 0) {
        free(source);
        reply_text(out, id, "script not found", true);
        return;
    }

    reply_text(out, id, source, false);
    free(source);
}

/* Resolve the chunk of lua.run / lua.start: inline code or the stored script.
 * *owned is set when the returned buffer has to be freed by the caller. */
static const char *resolve_script(cJSON *params, char **owned, const char **reason)
{
    const char *code = argument_string(params, "code");
    const char *name = argument_string(params, "name");

    *owned = NULL;
    *reason = NULL;

    if(code == NULL && name != NULL) {
        char *buffer = malloc(LUA_STORE_MAX_SCRIPT + 1);

        if(buffer == NULL) {
            *reason = "out of memory";
            return NULL;
        }
        if(lua_store_read(name, buffer, LUA_STORE_MAX_SCRIPT + 1) < 0) {
            free(buffer);
            *reason = "script not found";
            return NULL;
        }
        *owned = buffer;
        code = buffer;
    }

    if(code == NULL) {
        *reason = "give arguments.name or arguments.code";
    }

    return code;
}

static void handle_lua_run(mcp_reply_t *out, cJSON *id, cJSON *params)
{
    char *owned;
    const char *reason;
    const char *code = resolve_script(params, &owned, &reason);
    char *output;
    char error[192];
    bool ok;

    if(code == NULL) {
        reply_text(out, id, reason, true);
        return;
    }

    output = malloc(MCP_LUA_OUTPUT_SIZE);
    if(output == NULL) {
        free(owned);
        reply_text(out, id, "out of memory", true);
        return;
    }

    ok = lua_service_run(code, LUA_SERVICE_BUDGET_MS,
                         output, MCP_LUA_OUTPUT_SIZE, error, sizeof(error));
    if(ok) {
        reply_text(out, id, (output[0] != '\0') ? output : "ok", false);
    } else {
        reply_text(out, id, error, true);
    }

    free(output);
    free(owned);
}

static void handle_lua_start(mcp_reply_t *out, cJSON *id, cJSON *params)
{
    char *owned;
    const char *reason;
    const char *code = resolve_script(params, &owned, &reason);
    char error[192];

    if(code == NULL) {
        reply_text(out, id, reason, true);
        return;
    }

    if(lua_service_start(code, error, sizeof(error))) {
        reply_text(out, id, "background script started, use lua.status or lua.stop", false);
    } else {
        reply_text(out, id, (error[0] != '\0') ? error : "start failed", true);
    }

    free(owned);
}

static void handle_lua_status(mcp_reply_t *out, cJSON *id)
{
    char last[512];
    bool running = lua_service_background_running(last, sizeof(last));
    char *text = malloc(sizeof(last) + 96);

    if(text == NULL) {
        reply_text(out, id, "out of memory", true);
        return;
    }

    if(running) {
        snprintf(text, sizeof(last) + 96, "background script running\noutput:\n%s", last);
    } else if(last[0] != '\0') {
        snprintf(text, sizeof(last) + 96, "no background script running\nlast output:\n%s", last);
    } else {
        snprintf(text, sizeof(last) + 96, "no background script running");
    }

    reply_text(out, id, text, false);
    free(text);
}

/* --- lua.api: machine readable interface list ---------------------------- */

static cJSON *add_api_function(cJSON *functions, const char *name, const char *returns)
{
    cJSON *function = cJSON_CreateObject();

    cJSON_AddStringToObject(function, "name", name);
    cJSON_AddItemToObject(function, "params", cJSON_CreateArray());
    cJSON_AddStringToObject(function, "returns", returns);
    cJSON_AddItemToArray(functions, function);

    return function;
}

static void add_api_param(cJSON *function, const char *name, const char *type,
                          const char *detail)
{
    cJSON *params = cJSON_GetObjectItemCaseSensitive(function, "params");
    cJSON *param = cJSON_CreateObject();

    cJSON_AddStringToObject(param, "name", name);
    cJSON_AddStringToObject(param, "type", type);
    if(detail != NULL) {
        cJSON_AddStringToObject(param, "detail", detail);
    }
    cJSON_AddItemToArray(params, param);
}

static cJSON *make_lua_api_document(void)
{
    static const char *const libraries[] = {
        "base", "coroutine", "math", "string", "table", "utf8", "sys", "gpio", "pwm"
    };
    static const char *const blocked[] = {
        "os", "io", "package", "debug", "load", "loadfile", "dofile", "require"
    };
    static const char *const mcp_tools[] = {
        "lua.help", "lua.api", "lua.list", "lua.read", "lua.update",
        "lua.autostart", "lua.remove", "lua.run", "lua.start", "lua.stop",
        "lua.status", "system.restart"
    };
    cJSON *root = cJSON_CreateObject();
    cJSON *sandbox = cJSON_AddObjectToObject(root, "sandbox");
    cJSON *libs;
    cJSON *denied;
    cJSON *functions;
    cJSON *examples;
    cJSON *tools;
    cJSON *function;
    size_t i;

    cJSON_AddNumberToObject(sandbox, "quota_bytes", LUA_SERVICE_QUOTA_BYTES);
    cJSON_AddNumberToObject(sandbox, "script_max_bytes", LUA_STORE_MAX_SCRIPT);
    cJSON_AddNumberToObject(sandbox, "run_output_max_bytes", MCP_LUA_OUTPUT_SIZE - 1);
    cJSON_AddNumberToObject(sandbox, "status_output_max_bytes", 511);
    cJSON_AddNumberToObject(sandbox, "foreground_budget_ms", LUA_SERVICE_BUDGET_MS);
    cJSON_AddStringToObject(sandbox, "background",
                            "runs until it returns or lua.stop is called");
    cJSON_AddStringToObject(sandbox, "script_name_pattern", "^[A-Za-z0-9_-]{1,24}$");
    cJSON_AddStringToObject(sandbox, "script_storage", "flash, /lua_<name>.lua");
    cJSON_AddStringToObject(sandbox, "autostart_script",
                            "lua.autostart selects any stored script to start in the "
                            "background at power on, before WiFi; omit name to query, "
                            "empty name disables it, system.restart or a power cycle applies it");
    cJSON_AddStringToObject(sandbox, "note",
                            "lua.update only stores a script, lua.run/lua.start execute it");

    libs = cJSON_AddArrayToObject(sandbox, "libraries");
    for(i = 0; i < sizeof(libraries) / sizeof(libraries[0]); i++) {
        cJSON_AddItemToArray(libs, cJSON_CreateString(libraries[i]));
    }

    denied = cJSON_AddArrayToObject(sandbox, "blocked");
    for(i = 0; i < sizeof(blocked) / sizeof(blocked[0]); i++) {
        cJSON_AddItemToArray(denied, cJSON_CreateString(blocked[i]));
    }

    functions = cJSON_AddArrayToObject(root, "functions");

    function = add_api_function(functions, "sys.millis", "integer, milliseconds since boot");
    (void)function;

    function = add_api_function(functions, "sys.delay", "nil, yields the CPU");
    add_api_param(function, "ms", "integer", "0..60000, sleeps in 20 ms chunks");

    (void)add_api_function(functions, "sys.heap", "integer, free heap bytes");
    (void)add_api_function(functions, "sys.version", "integer, Lua version number");

    function = add_api_function(functions, "gpio.mode", "true");
    add_api_param(function, "pin", "integer", "GPIO pin number");
    add_api_param(function, "mode", "string", "input | output | up | down");

    function = add_api_function(functions, "gpio.write", "true");
    add_api_param(function, "pin", "integer", "GPIO pin number");
    add_api_param(function, "value", "boolean|number|string",
                  "1/0, true/false, high/low, on/off");

    function = add_api_function(functions, "gpio.read", "integer 0 or 1");
    add_api_param(function, "pin", "integer", "GPIO pin number");

    function = add_api_function(functions, "pwm.start", "true");
    add_api_param(function, "pin", "integer", "GPIO pin 2..3 (timer0 pwm2/pwm3)");
    add_api_param(function, "freq_hz", "integer", "306..500000 Hz");
    add_api_param(function, "duty_percent", "integer",
                  "0..100 %, each phase must be <= 1638 us");

    function = add_api_function(functions, "pwm.stop", "true");
    add_api_param(function, "pin", "integer", "GPIO pin 2..3");

    function = add_api_function(functions, "script.run",
                                "values returned by the stored script");
    add_api_param(function, "name", "string", "stored script name");
    add_api_param(function, "args", "any",
                  "optional, passed to the script as its arguments");

    examples = cJSON_AddObjectToObject(root, "examples");
    cJSON_AddStringToObject(examples, "led_on",
                            "gpio.mode(15,'output') gpio.write(15,1)");
    cJSON_AddStringToObject(examples, "blink",
                            "gpio.mode(15,'output') while true do "
                            "gpio.write(15,1) sys.delay(300) "
                            "gpio.write(15,0) sys.delay(300) end");
    cJSON_AddStringToObject(examples, "read", "return gpio.read(15)");
    cJSON_AddStringToObject(examples, "pwm",
                            "pwm.start(2,1000,50) sys.delay(2000) pwm.stop(2)");
    cJSON_AddStringToObject(examples, "script_call",
                            "local r = script.run('helper', 15) print(r)");
    cJSON_AddStringToObject(examples, "autostart_blink",
                            "lua.update {name:'blink',code:...}, lua.autostart "
                            "{name:'blink'}, then system.restart: "
                            "gpio.mode(15,'output') while true do "
                            "gpio.write(15,1) sys.delay(300) "
                            "gpio.write(15,0) sys.delay(300) end");

    cJSON_AddStringToObject(root, "errors",
                            "invalid arguments or driver failures raise a Lua error, "
                            "the tool result has isError=true");

    tools = cJSON_AddArrayToObject(root, "mcp_tools");
    for(i = 0; i < sizeof(mcp_tools) / sizeof(mcp_tools[0]); i++) {
        cJSON_AddItemToArray(tools, cJSON_CreateString(mcp_tools[i]));
    }

    return root;
}

static void handle_lua_api(mcp_reply_t *out, cJSON *id)
{
    cJSON *document = make_lua_api_document();
    char *text;

    if(document == NULL) {
        reply_text(out, id, "out of memory", true);
        return;
    }

    text = cJSON_PrintUnformatted(document);
    cJSON_Delete(document);
    if(text == NULL) {
        reply_text(out, id, "out of memory", true);
        return;
    }

    reply_text(out, id, text, false);
    cJSON_free(text);
}

static void call_tool(mcp_server_t *server, mcp_reply_t *out, cJSON *id, cJSON *params)
{
    cJSON *name_item = cJSON_GetObjectItemCaseSensitive(params, "name");
    const char *name;

    if(!cJSON_IsString(name_item) || name_item->valuestring == NULL) {
        send_error(out, id, -32602, "missing tool name");
        return;
    }

    name = name_item->valuestring;
    MCP_LOG("tools/call %s", name);

    if(strcmp(name, "device.info") == 0) {
        char text[384];
        char ip[32];
        bool lua_busy = lua_service_background_running(NULL, 0);

        device_ip(ip, sizeof(ip));
        snprintf(text, sizeof(text),
                 "name=%s version=%s uptime_ms=%lu heap_free=%lu "
                 "heap_min_free=%lu requests=%lu ip=%s lua_background=%s",
                 MCP_SERVER_NAME, MCP_SERVER_VERSION, (unsigned long)now_ms(),
                 (unsigned long)port_system_get_free_heap_size(),
                 (unsigned long)xPortGetMinimumEverFreeHeapSize(),
                 (unsigned long)__atomic_load_n(&server->requests, __ATOMIC_RELAXED), ip,
                 lua_busy ? "running" : "idle");
        reply_text(out, id, text, false);
    } else if(strcmp(name, "device.echo") == 0) {
        const char *text = argument_string(params, "text");

        if(text == NULL) {
            reply_text(out, id, "missing arguments.text", true);
            return;
        }
        reply_text(out, id, text, false);
    } else if(strcmp(name, "system.restart") == 0) {
        reply_text(out, id, "restarting", false);
        /* let the transport push the reply before the board resets */
        osDelay(200);
        port_system_restart();
    } else if(strcmp(name, "lua.help") == 0) {
        reply_text(out, id, s_lua_help, false);
    } else if(strcmp(name, "lua.api") == 0) {
        handle_lua_api(out, id);
    } else if(strcmp(name, "lua.list") == 0) {
        char list[512];

        lua_store_list(list, sizeof(list));
        reply_text(out, id, list, false);
    } else if(strcmp(name, "lua.read") == 0) {
        handle_lua_read(out, id, params);
    } else if(strcmp(name, "lua.update") == 0) {
        handle_lua_update(out, id, params);
    } else if(strcmp(name, "lua.autostart") == 0) {
        handle_lua_autostart(out, id, params);
    } else if(strcmp(name, "lua.remove") == 0) {
        const char *script = argument_string(params, "name");
        char autostart[LUA_STORE_MAX_NAME + 1];
        char text[96];
        bool was_autostart;

        if(script == NULL || !lua_store_valid_name(script)) {
            reply_text(out, id, "invalid name, use [A-Za-z0-9_-] up to 24 characters", true);
            return;
        }
        if(!lua_store_remove(script)) {
            reply_text(out, id, "script not found", true);
            return;
        }

        /* Removing the selected script must not leave a dangling selection. */
        was_autostart = lua_store_get_autostart(autostart, sizeof(autostart)) == 0 &&
                        strcmp(autostart, script) == 0;
        if(was_autostart) {
            lua_store_clear_autostart();
        }

        snprintf(text, sizeof(text), "removed %s%s", script,
                 was_autostart ? " (autostart cleared)" : "");
        reply_text(out, id, text, false);
    } else if(strcmp(name, "lua.run") == 0) {
        handle_lua_run(out, id, params);
    } else if(strcmp(name, "lua.start") == 0) {
        handle_lua_start(out, id, params);
    } else if(strcmp(name, "lua.stop") == 0) {
        if(lua_service_stop()) {
            reply_text(out, id, "background script stopped", false);
        } else if(lua_service_background_running(NULL, 0)) {
            /* The stop request timed out: report the failure instead of
             * pretending that nothing was running. */
            reply_text(out, id, "background script did not stop in 3 s", true);
        } else {
            reply_text(out, id, "no background script running", false);
        }
    } else if(strcmp(name, "lua.status") == 0) {
        handle_lua_status(out, id);
    } else {
        char text[96];

        snprintf(text, sizeof(text), "unknown tool: %s", name);
        reply_text(out, id, text, true);
    }
}

static void handle_initialize(mcp_reply_t *out, cJSON *id, cJSON *params)
{
    cJSON *requested = cJSON_GetObjectItemCaseSensitive(params, "protocolVersion");
    const char *version = MCP_SERVER_PROTOCOL_VERSION;
    cJSON *capabilities = cJSON_CreateObject();
    cJSON *server_info = cJSON_CreateObject();
    cJSON *result = cJSON_CreateObject();

    /* MCP version negotiation: answer with the version the client asked for
     * when it is a string, the client disconnects on a version it cannot use. */
    if(cJSON_IsString(requested) && requested->valuestring != NULL) {
        version = requested->valuestring;
    }

    cJSON_AddItemToObject(capabilities, "tools", cJSON_CreateObject());
    cJSON_AddStringToObject(server_info, "name", MCP_SERVER_NAME);
    cJSON_AddStringToObject(server_info, "version", MCP_SERVER_VERSION);

    cJSON_AddStringToObject(result, "protocolVersion", version);
    cJSON_AddItemToObject(result, "capabilities", capabilities);
    cJSON_AddItemToObject(result, "serverInfo", server_info);

    send_result(out, id, result);
}

static void handle_tools_list(mcp_reply_t *out, cJSON *id)
{
    cJSON *tools = cJSON_CreateArray();
    cJSON *result = cJSON_CreateObject();

    add_tool(tools, "device.info", "Report name, version, uptime, free heap, IP and Lua background state", make_empty_schema());
    add_tool(tools, "device.echo", "Echo the text argument back", make_echo_schema());
    add_tool(tools, "system.restart", "Reboot the board, applies autostart changes", make_empty_schema());
    add_tool(tools, "lua.help", "Lua usage guide: sys/gpio functions, limits and script tools", make_empty_schema());
    add_tool(tools, "lua.api", "Lua interface list as JSON: functions, parameters, limits, examples", make_empty_schema());
    add_tool(tools, "lua.list", "List the Lua scripts stored in flash with their sizes", make_empty_schema());
    add_tool(tools, "lua.read", "Read a stored Lua script by name", make_name_schema());
    add_tool(tools, "lua.update", "Compile and store a Lua script (<= 4096 bytes); does not run it", make_update_schema());
    add_tool(tools, "lua.autostart", "Select, query or clear the stored script started at power on", make_autostart_schema());
    add_tool(tools, "lua.remove", "Delete a stored Lua script by name", make_name_schema());
    add_tool(tools, "lua.run", "Run a stored script or inline code to completion, 5 s limit, returns print output", make_run_schema());
    add_tool(tools, "lua.start", "Run a stored script or inline code in the background until lua.stop", make_run_schema());
    add_tool(tools, "lua.stop", "Stop the background script", make_empty_schema());
    add_tool(tools, "lua.status", "Report the background state and the last 511 bytes of output", make_empty_schema());

    cJSON_AddItemToObject(result, "tools", tools);
    send_result(out, id, result);
}

/* Deepest JSON nesting accepted before cJSON starts recursing. cJSON allows up
 * to CJSON_NESTING_LIMIT (1000) levels, far more stack than the 16 KB TCP task
 * and the 12 KB httpd task have, so a few KB of '[' from the network would
 * smash the stack. */
#define MCP_JSON_MAX_DEPTH 32

static bool json_depth_ok(const char *text)
{
    int depth = 0;
    bool in_string = false;
    bool escaped = false;
    const char *p;

    for(p = text; *p != '\0'; p++) {
        char c = *p;

        if(in_string) {
            if(escaped) {
                escaped = false;
            } else if(c == '\\') {
                escaped = true;
            } else if(c == '"') {
                in_string = false;
            }
            continue;
        }

        if(c == '"') {
            in_string = true;
        } else if(c == '[' || c == '{') {
            if(++depth > MCP_JSON_MAX_DEPTH) {
                return false;
            }
        } else if((c == ']' || c == '}') && depth > 0) {
            depth--;
        }
    }

    return true;
}

/* Returns true when a reply was produced; a notification leaves it false so the
 * HTTP handler can answer 202 with no body. */
static bool dispatch(mcp_server_t *server, mcp_reply_t *out, const char *line)
{
    cJSON *request;
    cJSON *method_item;
    cJSON *id_item;
    cJSON *id;
    cJSON *params;
    const char *method;
    bool replied = true;

    if(!json_depth_ok(line)) {
        send_error(out, NULL, -32700, "parse error: nesting too deep");
        return true;
    }

    request = cJSON_Parse(line);
    if(request == NULL) {
        send_error(out, NULL, -32700, "parse error");
        return true;
    }

    method_item = cJSON_GetObjectItemCaseSensitive(request, "method");
    if(!cJSON_IsString(method_item) || method_item->valuestring == NULL) {
        cJSON_Delete(request);
        send_error(out, NULL, -32700, "parse error");
        return true;
    }
    method = method_item->valuestring;

    /* Echo the id exactly as received (number, string or null); a missing id
     * makes this a notification, which never gets a reply. */
    id_item = cJSON_GetObjectItemCaseSensitive(request, "id");
    id = (id_item != NULL) ? cJSON_Duplicate(id_item, 1) : NULL;
    params = cJSON_GetObjectItemCaseSensitive(request, "params");
    /* The TCP task and the httpd task both count requests here. */
    __atomic_fetch_add(&server->requests, 1, __ATOMIC_RELAXED);

    MCP_LOG("%s", method);

    if(strcmp(method, "initialize") == 0) {
        handle_initialize(out, id, params);
        id = NULL;
    } else if(strcmp(method, "ping") == 0) {
        send_result(out, id, cJSON_CreateObject());
        id = NULL;
    } else if(strcmp(method, "tools/list") == 0) {
        handle_tools_list(out, id);
        id = NULL;
    } else if(strcmp(method, "tools/call") == 0) {
        call_tool(server, out, id, params);
        id = NULL;
    } else if(strcmp(method, "notifications/initialized") == 0) {
        /* Notification: no reply. */
        replied = false;
    } else if(id != NULL) {
        send_error(out, id, -32601, "method not found");
        id = NULL;
    } else {
        replied = false;
    }

    /* Only a notification can leave the id here. */
    cJSON_Delete(id);
    cJSON_Delete(request);
    return replied;
}

static void serve_client(mcp_server_t *server, int fd)
{
    /* One client at a time on the single mcp task, so the line buffer lives in
     * .bss instead of taking 9 KB off the 16 KB task stack. */
    static char line[MCP_SERVER_LINE_SIZE];
    size_t line_len = 0;
    bool overflow = false;
    bool overflow_reported = false;
    char chunk[256];
    mcp_reply_t out;
    struct timeval timeout = {
        .tv_sec = MCP_TCP_RECV_TIMEOUT_S,
        .tv_usec = 0,
    };

    /* recv() fails with EAGAIN after the timeout, which ends the session
     * instead of blocking the only client slot forever. */
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    out.fd = fd;
    out.req = NULL;

    while(1) {
        int received = (int)recv(fd, chunk, sizeof(chunk), 0);

        if(received <= 0) {
            return;
        }

        for(int i = 0; i < received; i++) {
            char c = chunk[i];

            if(overflow) {
                if(c == '\n') {
                    overflow = false;
                    overflow_reported = false;
                    line_len = 0;
                }
                continue;
            }

            if(c == '\r') {
                continue;
            }

            if(c == '\n') {
                if(line_len > 0) {
                    line[line_len] = '\0';
                    dispatch(server, &out, line);
                    line_len = 0;
                }
                continue;
            }

            if(line_len < sizeof(line) - 1) {
                line[line_len++] = c;
            } else {
                /* Too long for the buffer: drop the line but answer once so the
                 * client gets an error instead of a silent timeout. */
                MCP_LOG("request too long, dropped");
                overflow = true;
                line_len = 0;
                if(!overflow_reported) {
                    send_error(&out, NULL, -32600, "request too long");
                    overflow_reported = true;
                }
            }
        }
    }
}

static int open_listener(uint16_t port)
{
    struct sockaddr_in address;
    int fd;
    int opt = 1;

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if(fd < 0) {
        MCP_LOG("socket failed: %d", errno);
        return -1;
    }

    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);

    if(bind(fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        MCP_LOG("bind port %u failed: %d", (unsigned)port, errno);
        close(fd);
        return -1;
    }

    if(listen(fd, 1) < 0) {
        MCP_LOG("listen failed: %d", errno);
        close(fd);
        return -1;
    }

    return fd;
}

static void mcp_server_task(void *param)
{
    mcp_server_t *server = (mcp_server_t *)param;

    while(1) {
        int listen_fd = open_listener(server->port);

        if(listen_fd < 0) {
            osDelay(2000);
            continue;
        }

        server->listen_fd = listen_fd;
        MCP_LOG("listening on tcp port %u", (unsigned)server->port);

        while(1) {
            struct sockaddr_in peer;
            socklen_t peer_len = sizeof(peer);
            int fd = accept(listen_fd, (struct sockaddr *)&peer, &peer_len);

            if(fd < 0) {
                MCP_LOG("accept failed: %d", errno);
                osDelay(1000);
                continue;
            }

            MCP_LOG("client %s:%u connected", inet_ntoa(peer.sin_addr),
                    (unsigned)ntohs(peer.sin_port));
            serve_client(server, fd);
            close(fd);
            MCP_LOG("client disconnected");
        }
    }
}

bool mcp_server_start(uint16_t port)
{
    static const osThreadAttr_t attr = {
        .name = "mcp_server",
        .stack_size = MCP_SERVER_STACK_SIZE,
        .priority = osPriorityNormal,
    };

    if(port == 0) {
        MCP_LOG("invalid port");
        return false;
    }

    if(g_server.started) {
        MCP_LOG("server already started");
        return true;
    }

    memset(&g_server, 0, sizeof(g_server));
    g_server.port = port;
    g_server.listen_fd = -1;

    if(osThreadNew(mcp_server_task, &g_server, &attr) == NULL) {
        MCP_LOG("task create failed");
        return false;
    }

    g_server.started = true;
    return true;
}

/* --- Streamable HTTP transport --------------------------------------------
 * POST /mcp carries one JSON-RPC message in the body. A request is answered
 * with a JSON body, a notification with 202 Accepted, which is what TRAE's
 * Streamable HTTP client expects. The server never pushes messages, so the
 * GET event stream of the spec is not offered (405).
 * ------------------------------------------------------------------------ */

static esp_err_t mcp_http_post_handler(httpd_req_t *req)
{
    size_t content_len = req->content_len;
    size_t received = 0;
    uint32_t deadline;
    char *body;
    mcp_reply_t out;
    bool replied;

    if(content_len == 0 || content_len > MCP_HTTP_BODY_MAX) {
        httpd_resp_set_status(req, "413 Payload Too Large");
        httpd_resp_send(req, NULL, 0);
        return ESP_OK;
    }

    body = malloc(content_len + 1);
    if(body == NULL) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_send(req, NULL, 0);
        return ESP_OK;
    }

    deadline = now_ms() + MCP_HTTP_BODY_TIMEOUT_MS;

    while(received < content_len) {
        int ret = httpd_req_recv(req, body + received, content_len - received);

        /* A recv timeout is normal on a slow link, keep waiting until the total
         * budget is gone instead of answering 400 with the body still queued. */
        if(ret == HTTPD_SOCK_ERR_TIMEOUT &&
           (int32_t)(deadline - now_ms()) > 0) {
            osDelay(10);
            continue;
        }
        if(ret <= 0) {
            free(body);
            MCP_LOG("http body receive failed: %d", ret);
            httpd_resp_set_status(req, "408 Request Timeout");
            httpd_resp_send(req, NULL, 0);
            return ESP_OK;
        }
        received += (size_t)ret;
    }
    body[received] = '\0';

    out.fd = -1;
    out.req = req;
    replied = dispatch(&g_server, &out, body);
    free(body);

    if(!replied) {
        httpd_resp_set_status(req, "202 Accepted");
        httpd_resp_send(req, NULL, 0);
    }

    return ESP_OK;
}

static esp_err_t mcp_http_get_handler(httpd_req_t *req)
{
    httpd_resp_set_status(req, "405 Method Not Allowed");
    httpd_resp_set_hdr(req, "Allow", "POST");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, "{\"error\":\"use POST /mcp\"}", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

bool mcp_http_start(uint16_t port)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_uri_t post_uri = {
        .uri = "/mcp",
        .method = HTTP_POST,
        .handler = mcp_http_post_handler,
        .user_ctx = NULL,
    };
    httpd_uri_t get_uri = {
        .uri = "/mcp",
        .method = HTTP_GET,
        .handler = mcp_http_get_handler,
        .user_ctx = NULL,
    };

    if(port == 0) {
        MCP_LOG("invalid http port");
        return false;
    }

    if(g_http_server != NULL) {
        MCP_LOG("http server already started");
        return true;
    }

    config.server_port = port;
    config.stack_size = 12 * 1024;
    config.max_uri_handlers = 2;
    config.lru_purge_enable = true;

    if(httpd_start(&g_http_server, &config) != ESP_OK) {
        MCP_LOG("http server start failed");
        g_http_server = NULL;
        return false;
    }

    if(httpd_register_uri_handler(g_http_server, &post_uri) != ESP_OK ||
       httpd_register_uri_handler(g_http_server, &get_uri) != ESP_OK) {
        MCP_LOG("http handler registration failed");
        httpd_stop(g_http_server);
        g_http_server = NULL;
        return false;
    }

    MCP_LOG("http endpoint ready: POST /mcp on port %u", (unsigned)port);
    return true;
}
