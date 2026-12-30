/********************************************************************************************************
 * @file    pwm_service.c
 *
 * @brief   PWM operations of the Lua sandbox, backed by the timer0 channels of
 *          the W91 board (GPIO15..18).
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
#include "pwm_service.h"

#include <stdio.h>

#include "tlsr_timer.h"

/* The timer reload field holds one phase, 1..1638 us at the 1 MHz time base. */
#define PWM_SERVICE_PHASE_MAX_US    1638u
#define PWM_SERVICE_PERIOD_MIN_US   2u
#define PWM_SERVICE_PERIOD_MAX_US   (PWM_SERVICE_PHASE_MAX_US * 2u)

static bool set_error(char *error, size_t error_size, const char *text)
{
    if(error != NULL && error_size > 0) {
        snprintf(error, error_size, "%s", text);
    }

    return false;
}

/* timer0 channel of a pin: the board pin_map routes timer.0 "pwm2"/"pwm3" to
 * GPIO2/GPIO3, so the channel number equals the pin number here. */
static bool pin_to_channel(int pin, enum tlsr_timer_ch *ch)
{
    if(pin < PWM_SERVICE_PIN_FIRST || pin > PWM_SERVICE_PIN_LAST) {
        return false;
    }

    *ch = (enum tlsr_timer_ch)pin;
    return true;
}

bool pwm_service_start(int pin, int freq_hz, int duty_percent,
                       char *error, size_t error_size)
{
    struct tlsr_timer_cfg cfg = {0};
    enum tlsr_timer_ch ch;
    uint32_t period_us;
    uint32_t high_us;
    uint32_t low_us;
    int ret;

    if(!pin_to_channel(pin, &ch)) {
        char text[64];

        snprintf(text, sizeof(text), "pwm supports pins %d..%d",
                 PWM_SERVICE_PIN_FIRST, PWM_SERVICE_PIN_LAST);
        return set_error(error, error_size, text);
    }
    if(freq_hz < 306 || freq_hz > 500000) {
        return set_error(error, error_size, "freq must be 306..500000 Hz");
    }
    if(duty_percent < 0 || duty_percent > 100) {
        return set_error(error, error_size, "duty must be 0..100 percent");
    }

    period_us = 1000000u / (uint32_t)freq_hz;
    if(period_us < PWM_SERVICE_PERIOD_MIN_US) {
        period_us = PWM_SERVICE_PERIOD_MIN_US;
    }
    if(period_us > PWM_SERVICE_PERIOD_MAX_US) {
        period_us = PWM_SERVICE_PERIOD_MAX_US;
    }

    cfg.mode = TLSR_TIMER_MODE_PWM;

    /* 0 % and 100 % cannot be expressed as a high/low pair: configure the park
     * level and keep the timer stopped, the pin then holds that level. */
    if(duty_percent <= 0 || duty_percent >= 100) {
        cfg.data.pwm.high = 1;
        cfg.data.pwm.low = 1;
        cfg.data.pwm.park = (duty_percent >= 100) ? 1 : 0;

        ret = tlsr_timer_configure(TLSR_TIMER_IDX_0, ch, &cfg, NULL, NULL);
        if(ret != 0) {
            if(error != NULL && error_size > 0) {
                snprintf(error, error_size, "pwm configure(%d) failed: %d", pin, ret);
            }
            return false;
        }

        ret = tlsr_timer_stop(TLSR_TIMER_IDX_0, ch);
        if(ret != 0) {
            if(error != NULL && error_size > 0) {
                snprintf(error, error_size, "pwm stop(%d) failed: %d", pin, ret);
            }
            return false;
        }

        return true;
    }

    high_us = (period_us * (uint32_t)duty_percent + 50u) / 100u;
    low_us = period_us - high_us;
    if(high_us < 1) {
        high_us = 1;
    }
    if(low_us < 1) {
        low_us = 1;
    }

    /* Each phase has to fit the 16 bit reload, reject instead of changing the
     * requested frequency. */
    if(high_us > PWM_SERVICE_PHASE_MAX_US || low_us > PWM_SERVICE_PHASE_MAX_US) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size,
                     "freq %d Hz too low for duty %d%%; raise freq or move duty toward 50%%",
                     freq_hz, duty_percent);
        }
        return false;
    }

    cfg.data.pwm.high = (uint16_t)high_us;
    cfg.data.pwm.low = (uint16_t)low_us;
    cfg.data.pwm.park = 0;

    ret = tlsr_timer_configure(TLSR_TIMER_IDX_0, ch, &cfg, NULL, NULL);
    if(ret != 0) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "pwm configure(%d) failed: %d", pin, ret);
        }
        return false;
    }

    ret = tlsr_timer_start(TLSR_TIMER_IDX_0, ch);
    if(ret != 0) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "pwm start(%d) failed: %d", pin, ret);
        }
        return false;
    }

    return true;
}

bool pwm_service_stop(int pin, char *error, size_t error_size)
{
    enum tlsr_timer_ch ch;
    int ret;

    if(!pin_to_channel(pin, &ch)) {
        char text[64];

        snprintf(text, sizeof(text), "pwm supports pins %d..%d",
                 PWM_SERVICE_PIN_FIRST, PWM_SERVICE_PIN_LAST);
        return set_error(error, error_size, text);
    }

    ret = tlsr_timer_stop(TLSR_TIMER_IDX_0, ch);
    if(ret != 0) {
        if(error != NULL && error_size > 0) {
            snprintf(error, error_size, "pwm stop(%d) failed: %d", pin, ret);
        }
        return false;
    }

    return true;
}
