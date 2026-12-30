/********************************************************************************************************
 * @file    core.c
 *
 * @brief   This is the source file for Arduino SDK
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
#include "port_config.h"
#if BASED_ON_TELINK_WIFI_SDK

#include "port_interface.h"
#include "core.h"
#include "sdk_common.h"
#if PORT_CONFIG_USE_D25
#include "tlsr_d25.h"
#endif

static void *flash_hw_lock_mutex = NULL;

static inline void flash_hw_lock_init(void) {
    flash_hw_lock_mutex = create_mutex();
}

#define HEADER_STR  "#   "
#define REAR_STR    "   #"
#define PIN_STR     "Pin        "
#define FUNC_STR    "Function              "
#define ID_STR      "ID         "
#if 0
#define STATUS_STR  "Status   "
#else
#define STATUS_STR  ""
#endif
#define TITLE_STR   HEADER_STR PIN_STR FUNC_STR ID_STR STATUS_STR REAR_STR

#define PIN_LEN     strlen(PIN_STR)
#define FUNC_LEN    strlen(FUNC_STR)
#define ID_LEN      strlen(ID_STR)
#define STATUS_LEN  strlen(STATUS_STR)
#define BORDER_LEN  (PIN_LEN + FUNC_LEN + ID_LEN + STATUS_LEN + strlen(HEADER_STR) + strlen(REAR_STR))

static void show_device_info(void) {
    struct pinctrl_platform_pinmap *pinmap = pinctrl_get_platform_pinmap();
    char buffer[256];
    char *cur, *start;
    if(pinmap) {
        cur = buffer;
        while(cur - buffer < BORDER_LEN) {
            *cur++ = '#';
        }
        *cur = '\0';
        log("%s\n", buffer);

        log(TITLE_STR "\n");
        for(int i = 0; i < pinmap->nr_map; i++) {
            cur = buffer;

            start = cur;
            cur += sprintf(cur, "%d", pinmap->map[i].pin);
            while(cur - start < PIN_LEN) {
                *cur++ = ' ';
            }

            start = cur;
            cur += sprintf(cur, "%s", pinmap->map[i].func);
            while(cur - start < FUNC_LEN) {
                *cur++ = ' ';
            }

            start = cur;
            cur += sprintf(cur, "%s", pinmap->map[i].id);
            while(cur - start < ID_LEN) {
                *cur++ = ' ';
            }
        #if 0
            start = cur;
            cur += sprintf(cur, "%d", pinmap->map[i].status);
            while(cur - start < STATUS_LEN) {
                *cur++ = ' ';
            }
        #endif
            *cur++ = '\0';

            log(HEADER_STR "%s" REAR_STR "\n", buffer);
        }
        
        cur = buffer;
        while(cur - buffer < BORDER_LEN) {
            *cur++ = '#';
        }
        *cur = '\0';
        log("%s\n", buffer);
    }
}

void initVariant(void) {
    flash_hw_lock_init();
    if(1)
        show_device_info();
}

void flash_hw_lock(void) {
    lock_mutex(flash_hw_lock_mutex);
#if PORT_CONFIG_USE_D25
    if(port_system_d25_is_started()) {
        tlsr_d25_wfi();
    }
#endif
}

void flash_hw_unlock(void) {
#if PORT_CONFIG_USE_D25
    if(port_system_d25_is_started()) {
        tlsr_d25_wfi_resume();
    }
#endif
    unlock_mutex(flash_hw_lock_mutex);
}

#endif
