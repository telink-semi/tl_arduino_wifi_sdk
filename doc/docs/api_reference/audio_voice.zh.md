> [English](audio_voice.md) | 中文

# 音频与语音 API

头文件：`HardwareAudio.h`、`OpusCommon.h`、`VoiceWakeup.h`、`StreamController.h`

## HardwareAudio

全局对象：`extern HardwareAudio Audio;`

默认格式：16 kHz、16 bit、立体声（`sample_number = 800`，即 50 ms）。

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `HardwareAudio()` / `~HardwareAudio()` | 无 | 无 | 创建/销毁音频上下文。 |
| `bool begin(uint32_t sample_number, uint32_t sample_rate, float volume = 0)` | 每块样本数；采样率 Hz；音量（当前未使用） | 成功 `true` | 显式设置块大小。 |
| `bool begin(uint32_t period_ms)` | 块周期毫秒 | 成功 `true` | 按默认采样率换算样本数。 |
| `bool begin(void)` | 无 | 成功 `true` | 使用默认 16 kHz / 50 ms。 |
| `bool stop(void)` | 无 | 成功 `true` | 停止播放/录音并释放环形缓冲。 |
| `bool opened(void)` | 无 | 已初始化返回 `true` | - |
| `void flush(void)` | 无 | 无 | 清空播放缓冲。 |
| `void clear(void)` | 无 | 无 | 清空录音缓冲（同 `clearRecord()`）。 |
| `bool startRecord(uint32_t len = AUDIO_MAX_LEN)` | 要录制的样本数，或无限 | 成功 `true` | 清空录音缓冲并启动采集。 |
| `bool stopRecord(void)` | 无 | 成功 `true` | 停止采集。 |
| `bool startPlay(uint32_t len = AUDIO_MAX_LEN)` | 要播放的样本数，或无限 | 成功 `true` | 清空播放缓冲并启动 DAC 通路。 |
| `bool stopPlay(void)` | 无 | 成功 `true` | 停止播放。 |
| `uint32_t record(void *data, uint32_t len, uint32_t timeout_ms)` | 缓冲；字节数；超时（0=一直等） | 录到的字节数 | 阻塞式便捷接口。 |
| `uint32_t play(void *data, uint32_t len, uint32_t timeout_ms)` | 缓冲；字节数；超时 | 播放的字节数 | 阻塞式便捷接口。 |
| `uint32_t playAsync(void *data, uint32_t len)` | 缓冲；字节数 | 入队字节数 | 不等待。 |
| `uint32_t playSync(void *data, uint32_t len, uint32_t timeout_ms)` | 缓冲；字节数；超时 | 入队字节数 | 超时前重试。 |
| `uint32_t readRecordAsync(void *data, uint32_t len)` | 缓冲；容量 | 读到的字节数 | 不等待。 |
| `uint32_t readRecordSync(void *data, uint32_t len, uint32_t timeout_ms)` | 缓冲；容量；超时 | 读到的字节数 | 超时前重试。 |
| `bool isPlayBusy(void)` / `bool isRecordBusy(void)` | 无 | 忙状态 | - |
| `uint32_t getDataSize(uint32_t period_ms)` | 周期毫秒 | 缓冲字节数 | - |
| `uint32_t getFrameSize(void)` | 无 | 帧字节数 | - |
| `uint32_t recordAvailable(void)` | 无 | 可读录音字节数 | - |
| `uint32_t playFreeSize(void)` | 无 | 播放空闲字节数 | - |
| `bool clearRecord(void)` | 无 | 成功 `true` | 丢弃录音数据。 |
| `static size_t dualTomono(uint8_t *pcm, size_t byte_len)` | 交错立体声 PCM | 单声道字节数 | 原地转换并返回新长度。 |
| `static size_t monoTodual(uint8_t *pcm, size_t byte_len, size_t max_byte_len)` | 单声道 PCM；输入长度；容量 | 立体声字节数 | 原地扩展并返回新长度。 |

`AUDIO_MAX_LEN` 表示“直到停止”。`loop()` 中优先使用异步接口；同步接口
适合初始化或独立任务。

## OpusClass

全局对象：`extern OpusClass Opus;`

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `int getVersion(void)` | 无 | Opus 版本字 | 诊断用。 |
| `bool encodeInit(uint8_t channels, uint16_t sampleRate, uint32_t samplesPerFrame, opus_application_t application, uint32_t bitRate = 8000, uint8_t complexity = 4, bool useVbr = true)` | 声道；采样率；每帧样本；应用类型；码率；复杂度 0..10；VBR | 成功 `true` | 编码前调用一次。 |
| `bool decodeInit(uint8_t channels, uint16_t sampleRate, uint32_t samplesPerFrame)` | 声道；采样率；每帧样本 | 成功 `true` | 必须与编码端一致。 |
| `bool encode(void *input, size_t input_len, void *output, size_t max_output_len, size_t *output_len)` | PCM 输入；长度；输出；容量；输出长度 | 成功 `true` | 每次一帧。 |
| `bool decode(void *input, size_t input_len, void *output, size_t max_output_len, size_t *output_len)` | Opus 包；长度；PCM 输出；容量；输出长度 | 成功 `true` | 每次一包。 |

`opus_application_t`：`OPUS_APPLICATION_AUDIO`、`OPUS_APPLICATION_VOIP`、
`OPUS_APPLICATION_RESTRICTED_LOWDELAY`。

## VoiceWakeupClass

全局对象：`extern VoiceWakeupClass VoiceWakeup;`  
基类：`VoiceWakeupFSMClass`（状态机与回调）。

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `bool begin(const char *kCategoryLabels[], size_t categoryLabelsCount, int targetCategoryIndex, const unsigned char *modelData)` | 标签数组；标签数；目标标签下标；可选模型（`NULL`=内置） | 成功 `true` | 启动 D25 语音通路和状态机任务。 |
| `bool end(void)` | 无 | 成功 `true` | 停止引擎。 |
| `static bool prepareVad(uint16_t frame_size)` | 每帧样本数 | 成功 `true` | 准备语音活动检测。 |
| `static bool doVad(uint8_t *data, uint32_t len, bool rms_enable = true, bool zcr_enable = true, uint16_t rms_threshold = 500, uint16_t zcr_threshold_min = 50, uint16_t zcr_threshold_max = 200)` | PCM 块；长度；RMS/ZCR 使能；阈值 | 检测到语音返回 `true` | - |
| `VoiceWakeupState_t getCurrentState(void)` | 无 | 当前状态 | `IDLE`、`DETECT`、`PLAY`、`WAKEUP`、`SPEAK`。 |
| `VoiceWakeupEvent_t getCurrentEvent(void)` | 无 | 当前事件 | 见下文。 |
| `void setState(VoiceWakeupState_t)` / `void setEvent(VoiceWakeupEvent_t)` | 状态/事件 | 无 | 互斥保护。 |
| `void playInterrupt(void)` | 无 | 无 | 在 `PLAY` 状态打断提示音。 |
| `void registerOnStartSpeak(OnStartSpeakFunc_t)` | `void (*)(void)` | 无 | 回答开始时调用。 |
| `void registerOnProcSpeak(OnProcSpeakFunc_t)` | `void (*)(uint8_t *data, uint32_t len)` | 无 | 收到回答 PCM 时调用。 |
| `void registerOnStopSpeak(OnStopSpeakFunc_t)` | `void (*)(void)` | 无 | 回答结束时调用。 |
| `void handleLoop(void)` | 无 | 无 | 状态机节拍；库任务会调用。 |

状态机事件：`VOICE_EVENT_IDLE_VAD_DETECTED`、`VOICE_EVENT_KWS_DETECTED`、
`VOICE_EVENT_KWS_NOT_DETECTED`、`VOICE_EVENT_PLAY_FINISHED`、
`VOICE_EVENT_PLAY_INTERRUPTED`、`VOICE_EVENT_WAKEUP_VAD_DETECTED`、
`VOICE_EVENT_WAKEUP_VAD_TIMEOUT`、`VOICE_EVENT_SPEAK_FINISHED`。

使用 D25 协处理器做音频/语音处理时，必须在 `VoiceWakeup.begin()` 前调用
`System.d25Start()`。

## StreamController

助手示例使用的带标签流解析器。

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `StreamController(size_t buffer_size = 1024, uint16_t tag_num = 8)` | 内部环形缓冲大小；最大标签数 | 无 | - |
| `size_t input(void *data, size_t len)` | 输入字节 | 接受的字节数 | 缓冲输入直到发现标签。 |
| `bool registerProcess(const char *tag, sc_state_func onBegin, sc_proc_func onRecv, sc_state_func onEnd)` | 4 字符标签；begin/recv/end 回调 | 注册成功 `true` | `onRecv` 返回已消费字节数。 |
| `void handleLoop(void)` | 无 | 无 | 解析缓冲并触发回调。 |
| `size_t freeSize(void)` | 无 | 内部环形缓冲空闲字节 | 背压检查。 |

`sc_state_func` 为 `void (*)(void)`；`sc_proc_func` 为
`size_t (*)(void *data, size_t len)`。

## 相关示例

[audio_play](../examples/audio.zh.md#audio_play)、
[audio_record_play](../examples/audio.zh.md#audio_record_play)、
[opus_test](../examples/audio.zh.md#opus_test)、
[voice_wakeup](../examples/voice.zh.md#voice_wakeup)、
[voice_collection](../examples/voice.zh.md#voice_collection)、
[ino_assistant](../examples/voice.zh.md#ino_assistant)。
