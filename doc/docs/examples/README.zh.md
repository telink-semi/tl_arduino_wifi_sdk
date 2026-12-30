> [English](README.md) | 中文

# 示例

`sdk/libraries` 下的每个 Arduino 库都至少提供一个示例。下列每个页面按库分组
介绍示例：用途、硬件、关键接口和预期现象。带服务端代码或镜像文件的实战教程
归入对应页面：

- [文件系统实验](fs.zh.md#文件系统实验)
- [WiFi 配网实验](webserver.zh.md#wifi-配网实验)
- [MQTT 点灯实验](mqtt.zh.md#mqtt-点灯实验)
- [MQTT 语音播报器实验](mqtt.zh.md#mqtt-语音播报器实验)

## 运行示例

1. 选择开发板 **AIOT_DK2** 和对应串口。
2. 打开 **File > Examples > &lt;Library&gt; > &lt;example&gt;**。
3. 按需填写 sketch 顶部的 `WIFI_SSID`、`WIFI_PASSWORD`、
   `SERVER_IP_ADDR` 等宏。
4. 点击 **Upload**。除特别说明外，日志走 UART0，115200 8N1。
5. 网络类示例需要先在 PC 上启动对应的服务器/broker。

## 索引

| 库 | 示例 | 重点 |
| --- | --- | --- |
| WiFi | [wifi_sta](wifi.zh.md#wifi_sta) | 连接 AP |
| WiFi | [wifi_softap](wifi.zh.md#wifi_softap) | 启动 SoftAP |
| WiFi | [wifi_scan](wifi.zh.md#wifi_scan) | 扫描周围网络 |
| HttpClient | [http_client](http_client.zh.md#http_client) | HTTP GET/POST |
| WebServer | [WebServer](webserver.zh.md#webserver) | GET/POST 路由 |
| WebServer | [wifi_configuration](webserver.zh.md#wifi_configuration) | AP 配网服务器 |
| WebServer | [car](webserver.zh.md#car) | 浏览器控制小车 |
| MQTT | [mqtt_tcp](mqtt.zh.md#mqtt_tcp) | MQTT over TCP |
| MQTT | [mqtt_websocket](mqtt.zh.md#mqtt_websocket) | MQTT over WebSocket |
| MQTT | [mqtt_websocket_audio](mqtt.zh.md#mqtt_websocket_audio) | MQTT 音频流 |
| WebSocket | [websocket](websocket.zh.md#websocket) | WebSocket 客户端 |
| Audio | [audio_play](audio.zh.md#audio_play) | 播放 PCM 缓冲 |
| Audio | [audio_record_play](audio.zh.md#audio_record_play) | 录音并回放 |
| Opus | [opus_test](audio.zh.md#opus_test) | Opus 编解码回环 |
| VoiceWakeup | [voice_wakeup](voice.zh.md#voice_wakeup) | 唤醒词状态机 |
| VoiceWakeup | [voice_collection](voice.zh.md#voice_collection) | 上传录音 |
| InoAssistant | [ino_assistant](voice.zh.md#ino_assistant) | Opus 版本助手协议 |
| FS | [fs](fs.zh.md#fs) | LittleFS 读取/定位 |
| Wire | [wire_master](wire.zh.md#wire_master) | I2C 主机传输 |
| Wire | [wire_slave](wire.zh.md#wire_slave) | I2C 从机回调 |
| Wire | [wire_scan](wire.zh.md#wire_scan) | I2C 总线扫描 |

## 另见

- [README](../README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [API 参考](../api_reference/README.zh.md)
