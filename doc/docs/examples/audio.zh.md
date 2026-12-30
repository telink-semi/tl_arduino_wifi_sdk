> [English](audio.md) | 中文

# 音频示例

| 示例 | 重点 |
| --- | --- |
| `audio_play` | 播放 PCM 缓冲 |
| `audio_record_play` | 录音并回放 |
| `opus_test` | Opus 编解码回环 |

### audio_play

`sdk/libraries/Audio/examples/audio_play/audio_play.ino`

**用途：** 播放 Flash 中的 PCM 缓冲。

**关键接口：** `Audio.begin()`、`Audio.play(data, len, timeout_ms)`。

**现象：** 每 4 秒播放一次 `test_pcm_data`（包含 PCM 样本的头文件），并打印
`hello world`。

**说明：** `play()` 启动播放、带超时地流式写入并停止。连续流式播放应使用
`startPlay()` + `playAsync()` + `stopPlay()`。

### audio_record_play

`sdk/libraries/Audio/examples/audio_record_play/audio_record_play.ino`

**用途：** 按住按键录音，松开后回放。

**关键接口：** `Audio.begin(20)`、`startRecord(AUDIO_MAX_LEN)`、
`stopRecord()`、`readRecordAsync()`、`startPlay()`、`playAsync()`、
`SoftwareKey`。

**现象：** 按住 `D0` 按键录音到 40 KB 缓冲，松开停止；每 4 秒通过异步播放
路径回放一次。

**说明：** 用 `recordAvailable()` 查询可用 PCM 长度，读取不要超过缓冲区。

### opus_test

`sdk/libraries/Opus/examples/opus_test/opus_test.ino`

**用途：** 把 PCM 测试向量编码为 Opus，再解码回放。

**关键接口：** `System.d25Start()`、`Opus.getVersion()`、`encodeInit()`、
`encode()`、`decodeInit()`、`decode()`、`Audio.dualTomono()` /
`Audio.monoTodual()`。

**现象：** 把测试 PCM 按 20 ms 帧编码并保存 Opus 包，然后每 2 秒解码并播放。

**说明：** 编解码双方必须一致：16 kHz、单声道、每帧 320 样本。示例使用
`OPUS_APPLICATION_VOIP` 和 16 kbps 目标码率。

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [音频与语音 API](../api_reference/audio_voice.zh.md)
