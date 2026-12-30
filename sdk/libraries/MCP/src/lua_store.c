/********************************************************************************************************
 * @file    lua_store.c
 *
 * @brief   LittleFS backed storage of the Lua scripts used by the MCP demo.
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
#include "lua_store.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "port_interface.h"

/* The file system is flat, the prefix and suffix keep the scripts recognisable
 * in a directory listing. */
#define LUA_STORE_PREFIX    "/lua_"
#define LUA_STORE_SUFFIX    ".lua"
/* Name of the script to run at power on; no script suffix, so it is not listed
 * by lua_store_list(). */
#define LUA_STORE_AUTOSTART "/lua_autostart"

static bool build_path(const char *name, char *path, size_t path_size)
{
    int written = snprintf(path, path_size, LUA_STORE_PREFIX "%s" LUA_STORE_SUFFIX, name);

    return written > 0 && (size_t)written < path_size;
}

bool lua_store_valid_name(const char *name)
{
    size_t length;
    size_t i;

    if(name == NULL) {
        return false;
    }

    length = strlen(name);
    if(length == 0 || length > LUA_STORE_MAX_NAME) {
        return false;
    }

    for(i = 0; i < length; i++) {
        unsigned char c = (unsigned char)name[i];

        if(!isalnum(c) && c != '_' && c != '-') {
            return false;
        }
    }

    return true;
}

bool lua_store_write(const char *name, const char *code, size_t length)
{
    char path[LUA_STORE_MAX_NAME + 16];
    char tmp[LUA_STORE_MAX_NAME + 20];
    size_t written = 0;
    fs_file_t file;

    if(!lua_store_valid_name(name) || code == NULL || length == 0 ||
       length > LUA_STORE_MAX_SCRIPT) {
        return false;
    }

    if(!build_path(name, path, sizeof(path))) {
        return false;
    }
    if(snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp)) {
        return false;
    }

    /* Write the new script next to the old one and swap it in only after the
     * whole file is on flash: a power cut or a full partition must not leave a
     * half written script that lua.autostart would run at the next boot. */
    file = port_fs_file_open(tmp, "w", true);
    if(!file) {
        log_e("lua_store: open %s for write failed", tmp);
        return false;
    }

    while(written < length) {
        size_t result = port_fs_file_write(file, (uint8_t *)code + written, length - written);

        if(result == 0) {
            log_e("lua_store: write %s failed", tmp);
            port_fs_file_close(file);
            port_fs_remove(tmp);
            return false;
        }
        written += result;
    }

    /* close() flushes the file cache, a failure here loses the script. */
    if(port_fs_file_flush(file) < 0) {
        log_e("lua_store: flush %s failed", tmp);
        port_fs_file_close(file);
        port_fs_remove(tmp);
        return false;
    }
    if(!port_fs_file_close(file)) {
        log_e("lua_store: close %s failed", tmp);
        port_fs_remove(tmp);
        return false;
    }

    /* Replace the old script only after the complete new content is stored.
     * littlefs renames over an existing target atomically, so the old script
     * stays intact until the swap succeeds. */
    if(!port_fs_rename(tmp, path)) {
        log_e("lua_store: rename %s failed", tmp);
        port_fs_remove(tmp);
        return false;
    }

    return true;
}

int lua_store_read(const char *name, char *buffer, size_t buffer_size)
{
    char path[LUA_STORE_MAX_NAME + 16];
    size_t total = 0;
    fs_file_t file;

    if(!lua_store_valid_name(name) || buffer == NULL || buffer_size < 2) {
        return -1;
    }

    if(!build_path(name, path, sizeof(path))) {
        return -1;
    }

    file = port_fs_file_open(path, "r", false);
    if(!file) {
        return -1;
    }

    while(total < buffer_size - 1) {
        size_t result = port_fs_file_read(file, (uint8_t *)buffer + total, buffer_size - 1 - total);

        if(result == 0) {
            break;
        }
        total += result;
    }

    /* A file longer than the caller's buffer would be compiled truncated, so
     * report it as an error instead of running something the user never wrote. */
    if(total == buffer_size - 1) {
        uint8_t extra;

        if(port_fs_file_read(file, &extra, 1) > 0) {
            port_fs_file_close(file);
            return -1;
        }
    }

    port_fs_file_close(file);
    buffer[total] = '\0';
    return (int)total;
}

bool lua_store_remove(const char *name)
{
    char path[LUA_STORE_MAX_NAME + 16];

    if(!lua_store_valid_name(name) || !build_path(name, path, sizeof(path))) {
        return false;
    }

    return port_fs_remove(path);
}

bool lua_store_set_autostart(const char *name)
{
    size_t length;
    size_t written = 0;
    fs_file_t file;

    if(!lua_store_valid_name(name)) {
        return false;
    }

    length = strlen(name);
    file = port_fs_file_open(LUA_STORE_AUTOSTART, "w", true);
    if(!file) {
        log_e("lua_store: open %s for write failed", LUA_STORE_AUTOSTART);
        return false;
    }

    while(written < length) {
        size_t result = port_fs_file_write(file, (uint8_t *)name + written, length - written);

        if(result == 0) {
            log_e("lua_store: write %s failed", LUA_STORE_AUTOSTART);
            port_fs_file_close(file);
            port_fs_remove(LUA_STORE_AUTOSTART);
            return false;
        }
        written += result;
    }

    port_fs_file_flush(file);
    port_fs_file_close(file);
    return true;
}

bool lua_store_clear_autostart(void)
{
    /* A missing file is the desired state too, the result is not checked. */
    port_fs_remove(LUA_STORE_AUTOSTART);
    return true;
}

int lua_store_get_autostart(char *name, size_t name_size)
{
    char buffer[LUA_STORE_MAX_NAME + 8];
    size_t total = 0;
    size_t length;
    fs_file_t file;

    if(name == NULL || name_size < 2) {
        return -1;
    }

    file = port_fs_file_open(LUA_STORE_AUTOSTART, "r", false);
    if(!file) {
        return -1;
    }

    while(total < sizeof(buffer) - 1) {
        size_t result = port_fs_file_read(file, (uint8_t *)buffer + total, sizeof(buffer) - 1 - total);

        if(result == 0) {
            break;
        }
        total += result;
    }

    port_fs_file_close(file);
    buffer[total] = '\0';

    length = strlen(buffer);
    while(length > 0 && isspace((unsigned char)buffer[length - 1])) {
        buffer[--length] = '\0';
    }

    if(length == 0 || length >= name_size || !lua_store_valid_name(buffer)) {
        return -1;
    }

    memcpy(name, buffer, length + 1);
    return 0;
}

/* Copy the script name out of a file system entry, NULL when the entry is not
 * one of ours. The leading '/' is optional in the returned directory entry. */
static const char *script_name_from_entry(const char *entry)
{
    size_t name_len;
    size_t prefix_len = strlen(LUA_STORE_PREFIX) - 1;
    size_t suffix_len = strlen(LUA_STORE_SUFFIX);

    if(entry[0] == '/') {
        entry++;
    }
    if(strncmp(entry, LUA_STORE_PREFIX + 1, prefix_len) != 0) {
        return NULL;
    }

    name_len = strlen(entry);
    if(name_len <= prefix_len + suffix_len) {
        return NULL;
    }
    if(strcmp(entry + name_len - suffix_len, LUA_STORE_SUFFIX) != 0) {
        return NULL;
    }

    return entry;
}

int lua_store_list(char *out, size_t out_size)
{
    const char *path;
    bool is_dir = false;
    size_t used = 0;
    int count = 0;

    if(out == NULL || out_size == 0) {
        return 0;
    }
    out[0] = '\0';

    if(!port_fs_dir_open("/")) {
        snprintf(out, out_size, "cannot list the script partition\n");
        return 0;
    }

    while((path = port_fs_get_next_path(&is_dir)) != NULL) {
        const char *entry_name = script_name_from_entry(path);
        char name[LUA_STORE_MAX_NAME + 1];
        size_t name_len;
        int size = 0;
        int written;

        if(is_dir || entry_name == NULL) {
            continue;
        }

        name_len = strlen(entry_name) - strlen(LUA_STORE_PREFIX + 1) - strlen(LUA_STORE_SUFFIX);
        if(name_len > LUA_STORE_MAX_NAME) {
            continue;
        }
        memcpy(name, entry_name + strlen(LUA_STORE_PREFIX + 1), name_len);
        name[name_len] = '\0';

        if(port_fs_exists(path)) {
            fs_file_t file = port_fs_file_open(path, "r", false);

            if(file) {
                size = port_fs_file_size(file);
                port_fs_file_close(file);
            }
        }

        written = snprintf(out + used, out_size - used, "%s\t%d bytes\n", name, size);
        if(written <= 0 || (size_t)written >= out_size - used) {
            break;
        }
        used += (size_t)written;
        count++;
    }

    port_fs_dir_close();

    if(count == 0) {
        snprintf(out, out_size, "no scripts stored\n");
    }

    return count;
}
