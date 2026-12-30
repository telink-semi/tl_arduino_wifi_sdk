# Audio and Voice API

Headers: `HardwareAudio.h`, `OpusCommon.h`, `VoiceWakeup.h`, `StreamController.h`

## HardwareAudio

Global object: `extern HardwareAudio Audio;`

Default format: 16 kHz, 16-bit stereo (`sample_number = 800`, i.e. 50 ms).

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `HardwareAudio()` / `~HardwareAudio()` | None | None | Creates/destroys the audio context. |
| `bool begin(uint32_t sample_number, uint32_t sample_rate, float volume = 0)` | Samples per block; sample rate in Hz; volume (currently unused) | `true` on success | Explicit block size. |
| `bool begin(uint32_t period_ms)` | Block period in ms | `true` on success | Converts the period to samples at the default rate. |
| `bool begin(void)` | None | `true` on success | Uses the default 16 kHz / 50 ms settings. |
| `bool stop(void)` | None | `true` on success | Stops playback/record and frees the rings. |
| `bool opened(void)` | None | `true` when initialized | - |
| `void flush(void)` | None | None | Clears the playback ring. |
| `void clear(void)` | None | None | Clears the record ring (see `clearRecord()`). |
| `bool startRecord(uint32_t len = AUDIO_MAX_LEN)` | Samples to record, or unlimited | `true` on success | Clears the record ring and arms capture. |
| `bool stopRecord(void)` | None | `true` on success | Stops capture. |
| `bool startPlay(uint32_t len = AUDIO_MAX_LEN)` | Samples to play, or unlimited | `true` on success | Clears the play ring and starts the DAC path. |
| `bool stopPlay(void)` | None | `true` on success | Stops playback. |
| `uint32_t record(void *data, uint32_t len, uint32_t timeout_ms)` | Buffer; bytes; timeout (0 = wait forever) | Bytes recorded | Blocking convenience wrapper. |
| `uint32_t play(void *data, uint32_t len, uint32_t timeout_ms)` | Buffer; bytes; timeout | Bytes played | Blocking convenience wrapper. |
| `uint32_t playAsync(void *data, uint32_t len)` | Buffer; bytes | Bytes queued | Never waits. |
| `uint32_t playSync(void *data, uint32_t len, uint32_t timeout_ms)` | Buffer; bytes; timeout | Bytes queued | Retries until the timeout. |
| `uint32_t readRecordAsync(void *data, uint32_t len)` | Buffer; capacity | Bytes read | Never waits. |
| `uint32_t readRecordSync(void *data, uint32_t len, uint32_t timeout_ms)` | Buffer; capacity; timeout | Bytes read | Retries until the timeout. |
| `bool isPlayBusy(void)` / `bool isRecordBusy(void)` | None | Busy state | - |
| `uint32_t getDataSize(uint32_t period_ms)` | Period in ms | Buffer size in bytes | - |
| `uint32_t getFrameSize(void)` | None | Frame size in bytes | - |
| `uint32_t recordAvailable(void)` | None | Captured bytes available | - |
| `uint32_t playFreeSize(void)` | None | Free playback bytes | - |
| `bool clearRecord(void)` | None | `true` on success | Drops captured data. |
| `static size_t dualTomono(uint8_t *pcm, size_t byte_len)` | Interleaved stereo PCM | Mono byte count | Converts in place; returns the new length. |
| `static size_t monoTodual(uint8_t *pcm, size_t byte_len, size_t max_byte_len)` | Mono PCM; input size; capacity | Stereo byte count | Expands in place; returns the new length. |

`AUDIO_MAX_LEN` means "until stopped". Async APIs are preferred in `loop()`;
the sync wrappers are for setup or dedicated tasks.

## OpusClass

Global object: `extern OpusClass Opus;`

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `int getVersion(void)` | None | Opus version word | Diagnostics. |
| `bool encodeInit(uint8_t channels, uint16_t sampleRate, uint32_t samplesPerFrame, opus_application_t application, uint32_t bitRate = 8000, uint8_t complexity = 4, bool useVbr = true)` | Channels; rate; frame samples; application; bitrate; complexity 0..10; VBR flag | `true` on success | Call once before encoding. |
| `bool decodeInit(uint8_t channels, uint16_t sampleRate, uint32_t samplesPerFrame)` | Channels; rate; frame samples | `true` on success | Must match the encoder. |
| `bool encode(void *input, size_t input_len, void *output, size_t max_output_len, size_t *output_len)` | PCM input; length; output; capacity; output length | `true` on success | One frame per call. |
| `bool decode(void *input, size_t input_len, void *output, size_t max_output_len, size_t *output_len)` | Opus packet; length; PCM output; capacity; output length | `true` on success | One packet per call. |

`opus_application_t`: `OPUS_APPLICATION_AUDIO`, `OPUS_APPLICATION_VOIP`,
`OPUS_APPLICATION_RESTRICTED_LOWDELAY`.

## VoiceWakeupClass

Global object: `extern VoiceWakeupClass VoiceWakeup;`  
Base class: `VoiceWakeupFSMClass` (FSM state and callbacks).

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `bool begin(const char *kCategoryLabels[], size_t categoryLabelsCount, int targetCategoryIndex, const unsigned char *modelData)` | Label array; label count; target label index; optional model blob (`NULL` = built-in) | `true` on success | Starts the D25 voice path and the FSM task. |
| `bool end(void)` | None | `true` on success | Stops the engine. |
| `static bool prepareVad(uint16_t frame_size)` | Frame size in samples | `true` on success | Prepares the voice activity detector. |
| `static bool doVad(uint8_t *data, uint32_t len, bool rms_enable = true, bool zcr_enable = true, uint16_t rms_threshold = 500, uint16_t zcr_threshold_min = 50, uint16_t zcr_threshold_max = 200)` | PCM block; length; RMS/ZCR enables; thresholds | `true` when voice is detected | - |
| `VoiceWakeupState_t getCurrentState(void)` | None | Current FSM state | `IDLE`, `DETECT`, `PLAY`, `WAKEUP`, `SPEAK`. |
| `VoiceWakeupEvent_t getCurrentEvent(void)` | None | Current event | See below. |
| `void setState(VoiceWakeupState_t)` / `void setEvent(VoiceWakeupEvent_t)` | State/event | None | Mutex-protected. |
| `void playInterrupt(void)` | None | None | Interrupts the prompt while in `PLAY`. |
| `void registerOnStartSpeak(OnStartSpeakFunc_t)` | `void (*)(void)` | None | Called when the answer starts. |
| `void registerOnProcSpeak(OnProcSpeakFunc_t)` | `void (*)(uint8_t *data, uint32_t len)` | None | Called with answer PCM. |
| `void registerOnStopSpeak(OnStopSpeakFunc_t)` | `void (*)(void)` | None | Called when the answer ends. |
| `void handleLoop(void)` | None | None | FSM tick; the library task calls it. |

FSM events: `VOICE_EVENT_IDLE_VAD_DETECTED`, `VOICE_EVENT_KWS_DETECTED`,
`VOICE_EVENT_KWS_NOT_DETECTED`, `VOICE_EVENT_PLAY_FINISHED`,
`VOICE_EVENT_PLAY_INTERRUPTED`, `VOICE_EVENT_WAKEUP_VAD_DETECTED`,
`VOICE_EVENT_WAKEUP_VAD_TIMEOUT`, `VOICE_EVENT_SPEAK_FINISHED`.

`System.d25Start()` must run before `VoiceWakeup.begin()` when the D25
coprocessor firmware is used for audio/voice processing.

## StreamController

Tagged stream parser used by the assistant examples.

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `StreamController(size_t buffer_size = 1024, uint16_t tag_num = 8)` | Internal ring size; max tags | None | - |
| `size_t input(void *data, size_t len)` | Bytes to feed | Bytes accepted | Buffers input until a tag is found. |
| `bool registerProcess(const char *tag, sc_state_func onBegin, sc_proc_func onRecv, sc_state_func onEnd)` | 4-character tag; begin/recv/end callbacks | `true` when registered | `onRecv` returns bytes consumed. |
| `void handleLoop(void)` | None | None | Parses buffered data and fires callbacks. |
| `size_t freeSize(void)` | None | Free bytes in the internal ring | Backpressure check. |

`sc_state_func` is `void (*)(void)`; `sc_proc_func` is
`size_t (*)(void *data, size_t len)`.

## Related examples

[audio_play](../examples/audio.md#audio_play),
[audio_record_play](../examples/audio.md#audio_record_play),
[opus_test](../examples/audio.md#opus_test),
[voice_wakeup](../examples/voice.md#voice_wakeup),
[voice_collection](../examples/voice.md#voice_collection),
[ino_assistant](../examples/voice.md#ino_assistant).
