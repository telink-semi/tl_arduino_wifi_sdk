/********************************************************************************************************
 * @file    gpio_service.c
 *
 * @brief   GPIO operations shared by the Lua binding and the MCP tools.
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
#include "gpio_service.h"

#include <stdio.h>
#include <string.h>

#include "tlsr_gpio.h"

/* Highest GPIO of this board, see GPIO0..GPIO24 in pins_arduino.h. The pin
 * comes from a Lua script, so it has to be range checked before it reaches the
 * driver. */
#define GPIO_SERVICE_PIN_MAX    24

static bool pin_valid(int pin)
{
    return pin >= 0 && pin <= GPIO_SERVICE_PIN_MAX;
}

static bool set_error(char *error, size_t error_size, const char *text)
{
    if(error != NULL && error_size > 0) {
        snprintf(error, error_size, "%s", text);
    }

    return false;
}

bool gpio_service_mode(int pin, const char *mode, char *error, size_t error_size)
{
    enum tlsr_gpio_property property;
    int ret;

    if(!pin_valid(pin)) {
        return set_error(error, error_size, "invalid gpio pin, use 0..24");
    }
    if(mode == NULL) {
        return set_error(error, error_size, "missing gpio mode");
    }

    if(strcmp(mode, "output") == 0) {
        property = TLSR_GPIO_PROP_OUTPUT;
    } else if(strcmp(mode, "input") == 0) {
        property = TLSR_GPIO_PROP_INPUT;
    } else if(strcmp(mode, "up") == 0 || strcmp(mode, "input_pullup") == 0 ||
              strcmp(mode, "pullup") == 0) {
        property = TLSR_GPIO_PROP_INPUT_PULL_UP;
    } else if(strcmp(mode, "down") == 0 || strcmp(mode, "input_pulldown") == 0 ||
              strcmp(mode, "pulldown") == 0) {
        property = TLSR_GPIO_PROP_INPUT_PULL_DOWN;
    } else {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "invalid gpio mode: %s", mode);
        }
        return false;
    }

    ret = tlsr_gpio_configure((uint32_t)pin, property);
    if(ret != 0) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "gpio.mode(%d) failed: %d", pin, ret);
        }
        return false;
    }

    return true;
}

bool gpio_service_write(int pin, int value, char *error, size_t error_size)
{
    int ret;

    if(!pin_valid(pin)) {
        return set_error(error, error_size, "invalid gpio pin, use 0..24");
    }

    ret = tlsr_gpio_write((uint32_t)pin, (uint8_t)((value != 0) ? 1 : 0));
    if(ret != 0) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "gpio.write(%d) failed: %d", pin, ret);
        }
        return false;
    }

    return true;
}

bool gpio_service_read(int pin, int *value, char *error, size_t error_size)
{
    uint8_t level = 0;
    int ret;

    if(!pin_valid(pin) || value == NULL) {
        return set_error(error, error_size, "invalid gpio pin, use 0..24");
    }

    ret = tlsr_gpio_read((uint32_t)pin, &level);
    if(ret != 0) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "gpio.read(%d) failed: %d", pin, ret);
        }
        return false;
    }

    *value = (int)level;
    return true;
}
