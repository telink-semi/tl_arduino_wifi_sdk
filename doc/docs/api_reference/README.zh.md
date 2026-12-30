> [English](README.md) | 中文

# API 参考

这是 WiFi SDK API 参考的入口。每个页面按 Arduino 层公共类说明接口，并为每个
接口列出**参数**和**返回值**。

| 页面 | 头文件 | 内容 |
| --- | --- | --- |
| [核心与 Wi-Fi](core.zh.md) | `Arduino.h`、`IPAddress.h`、`MacAddress.h`、`WiFiCommon.h`、`NetworkClient.h` | Arduino core 支持、IP/MAC 地址、WiFi STA/AP/扫描、TCP 客户端 |
| [HTTP、MQTT 与 WebSocket](http_mqtt_ws.zh.md) | `HttpClient.h`、`MQTTClient.h`、`WebSocketClient.h` | HTTP 客户端、MQTT（TCP/WebSocket）、WebSocket 客户端 |
| [WebServer 与 WiFiConfigure](webserver.zh.md) | `WebServer.h`、`WiFiConfigure.h` | HTTP 服务器路由/辅助接口、AP 配网 |
| [音频与语音](audio_voice.zh.md) | `HardwareAudio.h`、`OpusCommon.h`、`VoiceWakeup.h`、`StreamController.h` | PCM 播放/录音、Opus、唤醒词状态机、标签流解析 |
| [文件系统与 I2C](fs_wire.zh.md) | `FS.h`、`Wire.h` | LittleFS 文件/目录、I2C 主机与从机 |

## 库与页面矩阵

| 库 | 主要类/对象 | 页面 |
| --- | --- | --- |
| WiFi | `WiFi`、`WiFiClient` | [核心与 Wi-Fi](core.zh.md) |
| Network | `NetworkClient` | [核心与 Wi-Fi](core.zh.md) |
| HttpClient | `HttpClient`、`HttpHeaders` | [HTTP/MQTT/WebSocket](http_mqtt_ws.zh.md) |
| MQTT | `MQTTClient` | [HTTP/MQTT/WebSocket](http_mqtt_ws.zh.md) |
| WebSocket | `WebSocketClient` | [HTTP/MQTT/WebSocket](http_mqtt_ws.zh.md) |
| WebServer | `WebServer`、`WiFiConfigureClass` | [WebServer](webserver.zh.md) |
| Audio | `HardwareAudio`（`Audio`） | [音频与语音](audio_voice.zh.md) |
| Opus | `OpusClass`（`Opus`） | [音频与语音](audio_voice.zh.md) |
| VoiceWakeup | `VoiceWakeupClass`（`VoiceWakeup`） | [音频与语音](audio_voice.zh.md) |
| InoAssistant | `StreamController` | [音频与语音](audio_voice.zh.md) |
| FS | `fs::FS`（`littleFS`）、`fs::File` | [文件系统与 I2C](fs_wire.zh.md) |
| Wire | `TwoWire`（`Wire`） | [文件系统与 I2C](fs_wire.zh.md) |

## Arduino core 覆盖情况

| 类别 | 支持 |
| --- | --- |
| 数字 I/O | `pinMode`、`digitalRead`、`digitalWrite` |
| 模拟 I/O | `analogRead`、`analogWrite` |
| 时间 | `millis`、`micros`、`delay`、`delayMicroseconds` |
| 数学/位操作 | 标准 Arduino 宏和函数 |
| Print / Stream / String | 支持 |
| 中断 | `interrupts`、`noInterrupts`（不支持 `attachInterrupt`） |
| 网络 | `IPAddress`、`MacAddress`、`WiFiClient` |
| 不可用 | `SPI`、`analogReadResolution`、`analogReference`、`attachInterrupt` |

## 约定

- 每个表都列出每个条目的**参数**（含义、单位与有效范围）和**返回值**（成功、
  失败、忙、未就绪等），与头文件中的 Doxygen 注释一致。
- `bool` 返回值：成功 `true`，失败或“未就绪” `false`。
- `int connect()` 返回值：1 成功；0 已打开或失败（按类说明）；-1 传输失败。
  各页面给出准确含义。
- 数据搬运接口返回实际搬运的字节数；除非说明，否则不等待。
- 周期任务放在 `loop()` 或 `Task.createTask()` 任务中；长阻塞调用都有超时上限。
  参见[开发者指南](../developer_guide.zh.md)。

## 另见

- [开发者指南](../developer_guide.zh.md)
- [示例](../examples/README.zh.md)
- [README](../README.zh.md)
