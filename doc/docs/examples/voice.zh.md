> [English](voice.md) | 中文

# 语音示例

| 示例 | 重点 |
| --- | --- |
| `voice_wakeup` | 唤醒词状态机 |
| `voice_collection` | 上传录音 |
| `ino_assistant` | Opus 版本助手协议 |

### voice_wakeup

`sdk/libraries/VoiceWakeup/examples/voice_wakeup/voice_wakeup.ino`

**用途：** 使用 D25 协处理器运行唤醒词状态机。

**关键接口：** `System.d25Start()`、
`VoiceWakeup.begin(labels, count, target, model)`、
`registerOnStartSpeak()`、`registerOnProcSpeak()`、
`registerOnStopSpeak()`、`playInterrupt()`。

**现象：** 以 `silence/unknown/yes/no` 分类启动语音状态机，打印状态切换，
按键（GPIO4）可打断提示音。

**说明：** `modelData` 传 `NULL` 使用内置模型；否则传入固件期望的模型数据。

### voice_collection

`sdk/libraries/VoiceWakeup/examples/voice_collection/voice_collection.ino`

**用途：** 通过 WebSocket 把录音流上传到服务器做语料采集。

**关键接口：** `Audio.begin(samples, rate)`、`Audio.startRecord()`、
`readRecordAsync()`、`Audio.dualTomono()`、`WebSocketClient::addHeader()`、
`StreamController`。

**现象：** 按住按键录音，发送 `<RST><PCM` 标签并流式发送单声道 PCM，松开时
追加 `<END`。服务器需接受 `/voice-collection` 路径和 `user`/`apiKey`
请求头。

### ino_assistant

`sdk/libraries/InoAssistant/examples/ino_assistant/ino_assistant.ino`

**用途：** 把麦克风音频发给助手服务器并播放回复，上下行都使用 Opus 压缩。

**关键接口：** `Opus.encodeInit()`、`Opus.encode()`、`Opus.decodeInit()`、
`Opus.decode()`、标签 `<OPS`/`<TXT`/`<PLY`/`<STP`、`StreamController`、
`RingBuffer`。

**现象：** 录制 16 kHz 单声道帧，按 20 ms 帧编码为 Opus，每帧封装为
`0xAA | len | opus | sum | 0x55` 后发送；下行 `<OPS` 按同样的封包格式解析
（以 `0xAA` 重同步，尾字节或校验不符则前移丢弃），解码后送入音频环形缓冲
播放，`<TXT` 文本打印，`<PLY` 开始播放、`<STP` 停止播放。

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [音频与语音 API](../api_reference/audio_voice.zh.md)
