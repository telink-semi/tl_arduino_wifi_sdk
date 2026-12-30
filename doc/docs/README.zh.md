> [English](README.md) | 中文

# tl_arduino_wifi_sdk 文档

这是 Telink `tl_arduino_wifi_sdk` Arduino 平台包的文档。该包面向 AIOT-DK2 开发板：

| 开发板 | 芯片 | Arduino 板子 ID |
| --- | --- | --- |
| AIOT-DK2 | W91 / TLSR9118 | `AIOT_DK2` |

SDK 是一个常规的 Arduino 平台包：它以 `telink_wifi` 的名字安装到 Arduino IDE / `arduino-cli` 中，示例使用标准的 `setup()` / `loop()` 模型，并配合本文介绍的各个库。

## 文档地图

| 文档 | 内容 |
| --- | --- |
| [开发者指南](developer_guide.zh.md) | SDK 的组织方式与使用方法：包结构、编程模型、Wi-Fi 生命周期、网络客户端、MQTT/WebSocket/WebServer、音频与语音、文件系统、内存与 Flash 布局、构建与上传、故障排查。 |
| [示例](examples/README.zh.md) | 逐一讲解 `sdk/libraries/*/examples` 中随包提供的每个示例，按库分组。 |
| [API 参考](api_reference/README.zh.md) | 公开的 Arduino 层接口：核心函数、Wi-Fi、音频与语音、文件系统与 I2C、HTTP/MQTT/WebSocket 与 WebServer。 |

## 代码位置

```
sdk/cores/arduino                 Arduino 核心（Arduino.h、Print、Stream、WString、Serial 等）
sdk/cores/arduino/ports           端口层（port_*）、Telink WiFi SDK 与 FreeRTOS
sdk/libraries                     WiFi、Network、HttpClient、MQTT、WebServer、WebSocket、FS、Audio、Opus、VoiceWakeup、InoAssistant、Wire、MCP、Lua
sdk/variants/w91                  AIOT-DK2 引脚映射
doc/docs                          本文档
doc/release_note                  发布说明
```

## 相关文档

- 仓库根目录的 `README.md`：SDK 仓库自身的 CI/CD 用法与许可证。
- `test/README.md`：使用本地 Makefile 而非 Arduino IDE 进行构建。
- `doc/release_note/tl_arduino_wifi_sdk_Release_Note.md`：每个版本的功能与变更。
