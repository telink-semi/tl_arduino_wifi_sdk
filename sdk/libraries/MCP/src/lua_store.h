/********************************************************************************************************
 * @file    lua_store.h
 *
 * @brief   Persistent storage of the Lua scripts run by the MCP demo.
 *
 *          Scripts live in the SPIFFS partition mounted on "/" by the SDK VFS
 *          as "/lua_<name>.lua". Names are limited to [A-Za-z0-9_-] so the
 *          MCP tool arguments cannot escape the prefix.
 *
 *          The script started at power on is not fixed: its name is selected
 *          with lua.autostart and kept in "/lua_autostart".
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
#ifndef LUA_STORE_H
#define LUA_STORE_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Longest accepted script name and source, in bytes. */
#define LUA_STORE_MAX_NAME      24
#define LUA_STORE_MAX_SCRIPT    (4 * 1024)

/* True when name is 1..LUA_STORE_MAX_NAME characters of [A-Za-z0-9_-]. */
bool lua_store_valid_name(const char *name);

/**
 * @brief  Create or replace a stored script.
 *
 * @return true when the whole source was written and flushed
 */
bool lua_store_write(const char *name, const char *code, size_t length);

/**
 * @brief  Read a stored script into a NUL terminated buffer.
 *
 * @return bytes read, or -1 when the script does not exist or cannot be read
 */
int lua_store_read(const char *name, char *buffer, size_t buffer_size);

bool lua_store_remove(const char *name);

/**
 * @brief  Select the stored script that runs at power on.
 *
 * The name is kept in "/lua_autostart"; the caller has to make sure the script
 * exists. lua_store_get_autostart() reports the selection at boot.
 *
 * @return true when the setting was written to flash
 */
bool lua_store_set_autostart(const char *name);

/**
 * @brief  Remove the autostart selection, no script runs at power on then.
 *
 * @return true when no selection is stored after the call
 */
bool lua_store_clear_autostart(void);

/**
 * @brief  Read the selected autostart script name.
 *
 * @param  name  receives a NUL terminated script name
 * @return 0 when a valid name is stored, -1 when there is none
 */
int lua_store_get_autostart(char *name, size_t name_size);

/**
 * @brief  Format the stored scripts as one "name<TAB>size bytes" line each.
 *
 * @return number of scripts listed
 */
int lua_store_list(char *out, size_t out_size);

#ifdef __cplusplus
}
#endif

#endif  // LUA_STORE_H
