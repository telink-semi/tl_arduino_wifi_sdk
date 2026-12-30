/********************************************************************************************************
 * @file    gpio_service.h
 *
 * @brief   GPIO operations shared by the Lua binding and the MCP tools.
 *
 *          Both the Lua "gpio" table and the MCP "gpio.*" tools call these
 *          helpers, so the pin/mode/value parsing and the error messages stay
 *          identical for scripts and for agents.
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
#ifndef GPIO_SERVICE_H
#define GPIO_SERVICE_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief  Configure a pin.
 *
 * @param  mode  "input", "output", "up"/"input_pullup"/"pullup",
 *               "down"/"input_pulldown"/"pulldown"
 * @return false on an invalid mode or a driver error, reason in error
 */
bool gpio_service_mode(int pin, const char *mode, char *error, size_t error_size);

/**
 * @brief  Drive an output pin, value 0 or 1.
 */
bool gpio_service_write(int pin, int value, char *error, size_t error_size);

/**
 * @brief  Read a pin into value (0 or 1).
 */
bool gpio_service_read(int pin, int *value, char *error, size_t error_size);

#endif  // GPIO_SERVICE_H
