> [English](developer_guide.md) | 中文

# 开发者指南

本文介绍**如何使用** Telink Arduino WiFi SDK，并假定工具链、开发板包和开发板
都已就绪。

本文适合以下场景：

- 理解 Arduino WiFi 层如何构建在 Telink WiFi SDK 之上；
- 组织使用 Wi-Fi、TCP、HTTP、MQTT、WebSocket 或 WebServer 的 sketch；
- 接入音频、Opus、语音唤醒或自定义标签流协议；
- 编译并烧录 sketch；
- 排查内存、任务、缓冲区和配网问题。

## 1. 包目录结构

```
sdk/cores/arduino                 Arduino core（Arduino.h、Print/Stream、String、
                                  IPAddress、MacAddress、Serial、RingBuffer 等）
sdk/cores/arduino/ports           端口层 + Telink WiFi SDK 与 FreeRTOS
sdk/libraries                     WiFi、Network、HttpClient、MQTT、WebServer、
                                  WebSocket、FS、Audio、Opus、VoiceWakeup、
                                  InoAssistant、Wire
sdk/variants/w91                  AIOT_DK2 引脚映射
sdk/boards.txt, sdk/platform.txt  Arduino 平台定义
doc/docs                          本文档
```

Arduino core 运行在 **FreeRTOS** 之上。`port_main.c` 会创建：

- `arduino_task`：调用一次 `setup()`，之后循环调用 `loop()`；
- `background_task`：运行 SDK 的后台处理；
- 通过 `Task.createTask(...)` 创建的额外任务。

这一点与裸机 Arduino core 不同：Wi-Fi、TCP 和音频在各自的 SDK 任务中运行，
sketch 任务需要遵循下面介绍的 FreeRTOS 使用方式。

## 2. 编程模型

### 任务与主循环

`setup()` 和 `loop()` 运行在 Arduino 任务中。请保持 `loop()` 简短，让 SDK
任务有机会运行：

```cpp
void setup() {
  WiFi.begin("ssid", "password");
  if (WiFi.waitForConnectResult(5000) != WL_CONNECTED) {
    log_e("WiFi connect failed");
  }
}

void loop() {
  // 在这里做周期任务；delay()/yield() 会让其他任务运行。
  delay(10);
}
```

规则：

- `loop()` 中的长时间 `while` 不会停止 SDK 任务，但会阻塞你自己的应用逻辑。
  优先使用定时器或状态机。
- 本端口的 `delay()` 内部会调用 `yield()`，因此 Wi-Fi 和音频任务仍可运行；
  但它仍然是阻塞等待，正常运行时不宜过长。
- 周期任务使用 `millis()` 差值；计数器为 32 位。
- 阻塞式 SDK 调用（`WiFi.waitForConnectResult`、`Audio.playSync`、带超时的
  MQTT 连接等）都有超时上限。请放在 `setup()` 或独立任务中，不要放在对时序
  敏感的循环里。

### 创建任务

```cpp
Task.createTask([](void *para) {
  for (;;) {
    // 后台工作
    delay(10);
  }
}, NULL, true, 4096);
```

`newTask = false` 注册后台处理函数，在每次 Arduino 循环中执行；
`newTask = true` 创建带独立栈的 FreeRTOS 任务。对于不能被阻塞调用拖慢的工作，
使用独立任务。共享数据用 `Task.createMutex()` 和 lock/unlock 接口保护。

### 日志

```cpp
logSystemInit(115200, LOG_LEVEL_INFO);   // UART 日志后端
log_i("heap %u", (unsigned)System.heapSize());
log_e("connect failed");
```

`log_print()` 不受等级过滤，`log_e/w/i/d` 受等级过滤。协议占用控制台时，
可用 `utilSetLogLevel()` 降低日志等级。

## 3. Wi-Fi 生命周期

### Station（STA）

```cpp
WiFi.begin(ssid, passphrase);
if (WiFi.waitForConnectResult(5000) != WL_CONNECTED) {
  // 重试或进入配网
}
```

`begin()` 启动 STA 并返回 `wl_status_t`，此时连接通常尚未完成，需要用
`waitForConnectResult(timeout_ms)` 等待。常用状态：

| 状态 | 含义 |
| --- | --- |
| `WL_IDLE_STATUS` | 接口已启动，尚未连接 |
| `WL_NO_SSID_AVAIL` | 未找到 SSID |
| `WL_CONNECTED` | 已连接并获取 IP |
| `WL_CONNECT_FAILED` | 认证或连接失败 |
| `WL_CONNECTION_LOST` | 连接后链路丢失 |
| `WL_DISCONNECTED` | 已断开或已停止 |

其他 STA 接口：`config()`（静态 IP/网关/子网/DNS）、`setDNS()`、
`reconnect()`、`disconnect(wifioff, eraseap, timeout)`、
`setAutoReconnect()`、`RSSI()`、`localIP()`、`SSID()`、`BSSIDstr()`、
`macAddress()`、`subnetMask()`、`gatewayIP()`、`dnsIP()`。

### SoftAP

```cpp
WiFi.softAPConfig("192.168.3.1", "192.168.3.1", "255.255.255.0");
WiFi.softAP("Arduino-WiFi", "12345678");
```

`softAP()` 启动失败时返回 false。AP 的 SSID、连接数、IP 和 MAC 可分别通过
`softAPSSID()`、`softAPgetStationNum()`、`softAPIP()`、`softAPmacAddress()`
读取。默认认证方式为 WPA2-PSK + CCMP，可通过 `auth_mode`/`cipher` 参数修改。

### 扫描

`WiFi.scanNetworks()` 返回网络数量。用 `SSID(i)`、`encryptionType(i)`、
`RSSI(i)`、`BSSIDstr(i)`、`channel(i)` 读取每个条目，结束后调用
`scanDelete()`。`scanNetworks(async = true)` 启动后台扫描，用
`scanComplete()` 轮询结果。`setScanTimeout()` 和 `setScanActiveMinTime()`
用于调整扫描时序。

### 配网

`WiFiConfigureClass` 实现了示例使用的 AP 配网流程：启动 SoftAP 和 Web
服务器，提供配置页面，把收到的凭据写入 LittleFS（`/config.json`），重启后
以 STA 连接。`run(manualKey)` 在没有有效配置，或复位时按住手动按键的情况下
进入配网。参考 [WiFi 配网实验](examples/webserver.zh.md#wifi-配网实验)。

## 4. 网络客户端

`WiFiClient` 是 `NetworkClient` 的别名，即带缓冲的 TCP 客户端。

```cpp
WiFiClient client;
client.setBufferSize(1024, 1024);
if (client.connect("example.com", 80, 5000) == 1) {
  client.print("GET / HTTP/1.1\r\nHost: example.com\r\n\r\n");
  client.flush();
  while (client.connected() || client.available()) {
    if (client.available()) {
      Serial.write(client.read());
    }
  }
  client.stop();
}
```

- `connect()` 成功返回 1，已打开返回 0，失败返回 -1。
- `write()` 写入 TX 环形缓冲，必要时自动调用 `flush()`，返回接受的字节数。
- `available()`/`read()` 从 RX 环形缓冲读取；`clear()` 丢弃未读数据。
- 预期有较大传输时，在连接前用 `setBufferSize(rx, tx)` 设置两个缓冲区大小。

`HttpClient` 基于同一网络栈实现 HTTP GET/POST：响应头放入 `HttpHeaders`，
响应体放入 `http_response_t`（`std::vector<uint8_t>`）。参考
[HTTP、MQTT 与 WebSocket API](api_reference/http_mqtt_ws.zh.md)。

## 5. MQTT、WebSocket 与 WebServer

### MQTT

```cpp
MQTTClient client;
client.setBufferSize(2048);
client.connect("broker.example.com", 1883);
client.subscribe("root/light", on_message, ARDUINO_MQTT_QOS1);
client.publish("root/light", "on", ARDUINO_MQTT_QOS1);
```

- TCP 使用 `connect(host, port)`；WebSocket 使用
  `connect(host, port, "/mqtt")`。
- 接收由 SDK 驱动，收到消息时调用订阅回调。
- `setBufferSize()` 必须能容纳最大的 MQTT 报文（主题 + 负载 + 固定头）。
  音频/Opus 负载需要调大。
- 重连前先调用 `stop()`，并在周期任务中检查 `connected()`。

### WebSocket

`WebSocketClient` 继承 `Client`，支持文本/二进制流和自定义请求头：

```cpp
WebSocketClient ws;
ws.addHeader("apiKey", "token");
ws.setBufferSize(2048, 2048);
if (ws.connect("server", 4567, "/voice-collection") == 1) {
  ws.write((uint8_t *)"hello", 5);
  ws.flush();
}
```

示例服务器使用 4 字节标签（`<PCM`、`<TXT`、`<PLY` 等）区分不同数据流，
设备侧用 `StreamController` 解析这些标签。

### WebServer

```cpp
WebServer server;
server.get("/", root_handler);
server.post("/save", save_handler);
server.start(80);
```

处理函数收到不透明的 `ctx`，并使用静态接口
`WebServer::recvAll()`、`getRequestHeader()`、`getRequsetQueryInURL()`、
`send()`、`sendChunk()`、`sendRedirect()`、`sendError()`。路由需要在
`start()` 之前注册。`WiFiConfigureClass` 就是基于该类实现的配网服务器。

## 6. 音频与语音

### HardwareAudio

`HardwareAudio`（全局对象 `Audio`）默认使用 16 kHz、16 bit、立体声，并维护
两个 DMA 环形缓冲：

- **录音**：SDK 把 PCM 写入录音缓冲，用 `readRecordAsync()`/
  `readRecordSync()` 或 `record()` 读取。
- **播放**：用 `playAsync()`/`playSync()` 或 `play()` 写入 PCM，SDK 负责送到
  codec。

`begin(period_ms)` 按时间周期设置块大小；`begin(samples, rate, volume)`
显式设置。`record()`/`play()` 是带超时的阻塞便捷接口；异步版本立即返回，
更适合在 `loop()` 中使用。

硬件通路是立体声，`dualTomono()` 和 `monoTodual()` 用于立体声交错 PCM 与
单声道之间的转换，语音/Opus 示例通过网络发送的就是单声道数据。

### Opus

`Opus` 封装 Opus 编码器和解码器：

```cpp
Opus.encodeInit(1, 16000, 320, OPUS_APPLICATION_VOIP, 16000, 4, true);
Opus.encode(pcm, pcm_len, out, sizeof(out), &out_len);
Opus.decodeInit(1, 16000, 320);
Opus.decode(in, in_len, pcm, sizeof(pcm), &pcm_len);
```

`Opus.getVersion()` 可用于诊断。编码器和解码器各初始化一次，然后按 20 ms
一帧进行编码/解码。

### VoiceWakeup

`VoiceWakeup` 实现一个小型语音状态机：idle → detect → 播放提示音 →
唤醒检测 → 对话。它使用 D25 音频/语音协处理器，因此示例在
`VoiceWakeup.begin()` 之前调用 `System.d25Start()`。

```cpp
VoiceWakeup.begin(kCategoryLabels, categoryCount, targetIndex, modelData);
VoiceWakeup.registerOnStartSpeak(on_start);
VoiceWakeup.registerOnProcSpeak(on_pcm);
VoiceWakeup.registerOnStopSpeak(on_stop);
```

`playInterrupt()` 打断提示音，`prepareVad()`/`doVad()` 提供语音活动检测，
`handleLoop()` 由库内部任务调用。

### StreamController

`StreamController` 是助手示例使用的带标签字节流解析器。用
`registerProcess(tag, onBegin, onRecv, onEnd)` 注册 4 字符标签，用 `input()`
送入数据，并周期调用 `handleLoop()`。`onRecv` 返回已消费的字节数；返回值
小于 `len` 时，剩余数据保留在缓冲中。

## 7. 文件系统

LittleFS 占用 Flash 偏移 `0x80180000` 处的 **256 KB** 分区（4096 字节块，
共 64 块）。API 是标准的 `fs::FS`/`fs::File`：`open`、`read`、`write`、
`seek`、`remove`、`rename`、`mkdir`、`rmdir`、`exists`。默认构造的 `File`
无效，使用前用 `if (file)` 判断。

该分区不可重入，请只在单一任务/循环中使用。镜像的制作和烧录见
[文件系统实验](examples/fs.zh.md#文件系统实验)。

## 8. 内存与 Flash 布局

| 区域 | 地址 | 大小/限制 |
| --- | --- | --- |
| 应用程序 | `0x80080000` | 最大 2 MB |
| LittleFS 镜像 | `0x80180000` | 256 KB |
| D25 协处理器固件 | `0x80200000` | 独立镜像 |
| RAM（数据） | - | 256 KB（`maximum_data_size`） |

实践建议：

- 分配大缓冲前先查看 `System.heapSize()`（空闲）和
  `System.heapSizeLowLevel()`（总量）。
- Wi-Fi/TCP/WebSocket 对象会分配环形缓冲；尺寸设置一次并复用对象，不要在
  `loop()` 中反复创建。
- 语音示例中音频和 MQTT 缓冲占用最多 RAM；保持小帧（16 kHz、20 ms 立体声
  为 640 字节）并流式处理，不要缓存整段录音。
- `System.d25StackFreeSizeLowLevel()` 返回 D25 栈的水位。

## 9. 编译与烧录

- 开发板：`AIOT_DK2`（variant `w91`，TLSR9118/W91）。
- 平台：`w91`（`sdk/platform.txt`），工具链 V5.1.1。
- 应用程序地址：`0x80080000`，镜像名为 `*.signed.bin`。
- 本地 Makefile 流程见 `test/README.md`：编译、在 `0x80000000` 烧录
  bootloader、烧录应用程序；使用音频/语音功能时还需要把
  `d25_coprocessor.bin` 烧录到 `0x80200000`。
- LittleFS 镜像使用 `sctool` 烧录到 `0x80180000`（见文件系统实验）。

## 10. 排障

| 现象 | 可能原因/处理 |
| --- | --- |
| `WL_CONNECT_FAILED` | SSID/密码错误、频段不支持或 AP 不可达。先看日志并扫描网络。 |
| 一直停留在配网模式 | 没有有效的 `/config.json`，或复位时按住了手动按键。完成网页配置或清除配置。 |
| Wi-Fi 已连接但 MQTT 失败 | host/port/path 错误、broker 不可达或缓冲区太小。检查 `setBufferSize()` 和 broker 日志。 |
| WebSocket 握手失败 | 服务器路径/请求头错误，或示例服务器不支持 TLS。检查 `addHeader()` 和服务端 URL。 |
| 网页能打开但配置保存失败 | LittleFS 镜像缺失/未烧录，或 `/config.json` 写入失败。重新烧录 `littlefs.bin`。 |
| 音频有噪声/卡顿 | 缓冲区或周期太小，或 `playSync`/`recordSync` 超时太短。使用 20–50 ms 的 `Audio.begin(period_ms)`。 |
| Opus 解码异常 | 编解码双方的采样率、声道数或帧长不一致。双方必须使用 16 kHz、单声道、20 ms。 |
| 语音唤醒不触发 | D25 固件缺失（`0x80200000`），或分类标签/模型错误。调用 `System.d25Start()` 并检查 `d25StackFreeSizeLowLevel()`。 |
| 内存不足 | 减小环形缓冲、MQTT 缓冲和音频帧；检查 `System.heapSize()`。 |

## 11. 约定

- 公共 API 注释使用 Doxygen（`@brief`、`@param[in]`、`@param[out]`、
  `@return`），API Reference 逐项列出参数和返回值。
- 不要在 `loop()` 中做长时间工作；使用任务或状态机。
- 优先使用本 SDK 的 Arduino 层类，而不是直接调用 Telink WiFi SDK。
- 新增库时，在 `sdk/libraries/<Name>/examples/<name>/` 下添加示例，并在
  [示例](examples/README.zh.md) 和 [API Reference](api_reference/core.zh.md)
  中补充章节。
