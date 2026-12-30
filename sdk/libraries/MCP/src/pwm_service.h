/********************************************************************************************************
 * @file    pwm_service.h
 *
 * @brief   PWM operations of the Lua sandbox.
 *
 *          The W91 board muxes timer0 channels 0..3 to GPIO15..18, so PWM is
 *          available on those four pins. The timer hardware expresses a period
 *          as a high and a low phase, each 1..1638 us, which limits the usable
 *          frequency range for a given duty cycle.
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
#ifndef PWM_SERVICE_H
#define PWM_SERVICE_H

#include <stdbool.h>
#include <stddef.h>

/* Only timer0 ch2/ch3 are routed on this board: GPIO2 and GPIO3 are the
 * pwm2/pwm3 pins of the board pin_map. GPIO4/5 are not muxed and GPIO15..18
 * are taken by I2C0 and I2S, so the Lua binding exposes just these two pins. */
#define PWM_SERVICE_PIN_FIRST   2
#define PWM_SERVICE_PIN_LAST    3

/**
 * @brief  Start PWM on a pin.
 *
 * frequency = freq_hz, duty = duty_percent. duty 0 keeps the pin low and duty
 * 100 keeps it high (the timer is configured with the park level and stopped).
 * A duty between 1 and 99 needs both phases to fit 1..1638 us, so too low a
 * frequency raises an error instead of silently changing the frequency.
 *
 * @return true when the timer was configured and started
 */
bool pwm_service_start(int pin, int freq_hz, int duty_percent,
                       char *error, size_t error_size);

/**
 * @brief  Stop the PWM on a pin, the output keeps the configured park level.
 *
 * @return true when the timer was stopped
 */
bool pwm_service_stop(int pin, char *error, size_t error_size);

#endif  // PWM_SERVICE_H
