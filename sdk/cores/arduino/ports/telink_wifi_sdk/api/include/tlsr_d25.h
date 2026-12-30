/*******************************************************************************************************
 *
 * @file    tlsr_d25.h
 *
 * @brief   This is the source file for TLSR9118
 *
 * @author  
 * @par     Copyright 2018 Espressif Systems (Shanghai) PTE LTD
 *
 * @author  
 * @par     Copyright 2023-2025 Senscomm Semiconductor Co., Ltd.
 * 
 * @author  Telink WIFI GROUP
 * @par     Copyright (c) 2023, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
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
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "wits_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TLSR_D25_LOG_LEVEL_NONE = 0,
    TLSR_D25_LOG_LEVEL_ERROR = 1,
    TLSR_D25_LOG_LEVEL_WARN = 2,
    TLSR_D25_LOG_LEVEL_INFO = 3,
    TLSR_D25_LOG_LEVEL_DEBUG = 4,
}tlsr_d25_log_level_t;

typedef struct {
    int (*write_func)(uint8_t *buf, size_t count);
} tlsr_d25_init_param_t;

typedef enum {
    OPUS_APPLICATION_AUDIO,
    OPUS_APPLICATION_VOIP,
    OPUS_APPLICATION_RESTRICTED_LOWDELAY,
} opus_application_t;


int tlsr_d25_init(tlsr_d25_init_param_t *param);
int tlsr_d25_deinit(void);
int tlsr_d25_reset(void);
int tlsr_d25_stall(void);
int tlsr_d25_wfi(void);
int tlsr_d25_wfi_resume(void);
int tlsr_d25_get_stack_low_level(uint32_t *level);
int tlsr_d25_lock(void);
int tlsr_d25_unlock(void);

//log related
int tlsr_d25_set_log_level(tlsr_d25_log_level_t level);

//algorithm related
int tlsr_d25_alg_prepare_vad(uint16_t frame_size);
int tlsr_d25_alg_do_vad(uint8_t *data, uint32_t len, bool rms_enable, bool zcr_enable,
                        uint16_t rms_threshold, uint16_t zcr_threshold_min, uint16_t zcr_threshold_max,
                        bool *is_speech);
// note: The buffer must be defined by D25_BUFFER macro.
int tlsr_d25_alg_vad_init(void *buffer, size_t size, uint32_t fs, short pwr_diffthd_linear, int pwr_shortterm_thd, uint32_t *frame_samples);
int tlsr_d25_alg_vad_process(void *data, size_t len, bool *voice_active);
int tlsr_d25_alg_aec_init(void *buffer, size_t size, uint32_t mic_num, uint32_t frame_size, uint32_t sample_rate, uint16_t en_aec_post);
int tlsr_d25_alg_aec_process(size_t len, void *mic_data, void *ref_data, void *out_data);

//opus related
// note: The buffer must be defined by D25_BUFFER macro.
int tlsr_d25_opus_init(void *buffer, size_t size);
int tlsr_d25_opus_get_version(int *version);
int tlsr_d25_opus_prepare_encoder(uint8_t channels, uint16_t sample_rate, uint16_t samples_per_frame, uint8_t application,
							uint32_t bit_rate, uint8_t complexity, bool use_vbr);
int tlsr_d25_opus_prepare_decoder(uint8_t channels, uint16_t sample_rate, uint16_t samples_per_frame);
int tlsr_d25_opus_encode(void *input, size_t input_len, void *output, size_t max_output_len, size_t *output_len);
int tlsr_d25_opus_decode(void *input, size_t input_len, void *output, size_t max_output_len, size_t *output_len);


//mp3 related
// note: The buffer must be defined by D25_BUFFER macro.
int tlsr_d25_mp3_init(void *buffer, size_t size);
int tlsr_d25_mp3_reset(void);
int tlsr_d25_mp3_input(void *data, size_t data_len, size_t *input_len, bool *data_invalid, bool *out_available);
int tlsr_d25_mp3_output(void *buffer, size_t size, size_t *output_len, bool *data_invalid, bool *out_available, uint8_t *channels, uint32_t *sample_rate);


//tflm related
// note: The buffer must be defined by D25_BUFFER macro.
int tlsr_d25_tflm_init(void *buffer, size_t size);
int tlsr_d25_tflm_reset(const char **category_labels, int category_labels_count, const unsigned char *model_data);
int tlsr_d25_tflm_init_feature(void);
int tlsr_d25_tflm_cal_feature(uint8_t *data, uint32_t len);
int tlsr_d25_tflm_detect(int expected_label_index, bool *is_match);


#define D25_BUFFER(name, size)         __attribute__((section(".d25_buffer"), aligned(4))) uint8_t name[size]
#define OPUS_BUFFER_SIZE_MIN           (20*1024)
#define TFLM_BUFFER_SIZE_MIN           (30*1024)
#define MP3_BUFFER_SIZE_MIN            (32*1024)
#define ALG_VAD_BUFFER_SIZE_MIN        (1*1024)
#define ALG_AEC_BUFFER_SIZE_MIN        (14*1024)

#ifdef __cplusplus
}
#endif

