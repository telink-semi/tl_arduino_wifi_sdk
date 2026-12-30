/********************************************************************************************************
 * @file    port_opus.c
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
#if PORT_CONFIG_USE_D25

#include "port_interface.h"
#include "tlsr_d25.h"

D25_BUFFER(_opus_buffer, OPUS_BUFFER_SIZE_MIN);

static bool opus_init_done = false;

static bool opus_init(void) {
    if(opus_init_done) {
        return true;
    }

    /* The codec runs on the d25, its IPC has to be up before the buffer is
     * registered. Report the failure instead of calling into a dead link. */
    if(!port_system_d25_is_started()) {
        return false;
    }

    if(tlsr_d25_opus_init(_opus_buffer, sizeof(_opus_buffer)) != WITS_OK) {
        return false;
    }

    opus_init_done = true;
    return true;
}

int port_opus_get_version(void) {
    int version = -1;

    if(!opus_init()) {
        return -1;
    }

    if(tlsr_d25_opus_get_version(&version) != WITS_OK) {
        return -1;
    }

    return version;
}

bool port_opus_prepare_encoder(uint8_t channels, uint16_t sample_rate, uint16_t samples_per_frame, uint8_t application,
                          uint32_t bit_rate, uint8_t complexity, bool use_vbr) {
    if(!opus_init()) {
        return false;
    }

    return tlsr_d25_opus_prepare_encoder(channels, sample_rate, samples_per_frame, application, bit_rate, complexity, use_vbr) == WITS_OK;
}

bool port_opus_prepare_decoder(uint8_t channels, uint16_t sample_rate, uint16_t samples_per_frame) {
    if(!opus_init()) {
        return false;
    }

    return tlsr_d25_opus_prepare_decoder(channels, sample_rate, samples_per_frame) == WITS_OK;
}

bool port_opus_encode(void *input, size_t input_len, void *output, size_t max_output_len, size_t *output_len) {
    if(!opus_init()) {
        return false;
    }

    return tlsr_d25_opus_encode(input, input_len, output, max_output_len, output_len) == WITS_OK;
}

bool port_opus_decode(void *input, size_t input_len, void *output, size_t max_output_len, size_t *output_len) {
    if(!opus_init()) {
        return false;
    }

    return tlsr_d25_opus_decode(input, input_len, output, max_output_len, output_len) == WITS_OK;
}

#endif
#endif
