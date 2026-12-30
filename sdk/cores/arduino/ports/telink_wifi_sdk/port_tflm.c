/********************************************************************************************************
 * @file    port_tflm.c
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

D25_BUFFER(_tflm_buffer, TFLM_BUFFER_SIZE_MIN);

static bool tflm_init_done = false;

static void tflm_init(void) {
    if(tflm_init_done || !port_system_d25_is_started()) {
        return;
    }

    tflm_init_done = true;
    tlsr_d25_tflm_init(_tflm_buffer, sizeof(_tflm_buffer));
}

bool port_tflm_reset(const char ** catergroy_labels, int category_labels_count, const unsigned char * model_data) {
    tflm_init();

    return tlsr_d25_tflm_reset(catergroy_labels, category_labels_count, model_data) == WITS_OK;
}

bool port_tflm_init_feature(void) {
    return tlsr_d25_tflm_init_feature() == WITS_OK;
}

bool port_tflm_cal_feature(uint8_t * data, uint32_t len) {
    return tlsr_d25_tflm_cal_feature(data, len) == WITS_OK;
}

bool port_tflm_detect(int expected_label_index) {
    bool is_match = false;

    if(tlsr_d25_tflm_detect(expected_label_index, &is_match) != WITS_OK) {
        return false;
    }

    return is_match;
}

#endif
#endif
