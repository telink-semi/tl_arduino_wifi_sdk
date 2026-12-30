# tl_arduino_wifi_sdk Release Note

## V1.0.1

### Version

* SDK Version: tl_arduino_wifi_sdk V1.0.1
* Chip Version
  - TLSR9118(W91)
* Hardware EVK Version
  - AIOT_DK2(ML9118A): C1T301A34_V3.3
* Toolchain Version
  - TLSR9118(W91): nds32le-elf-mculib-v5

<hr style="border-bottom:2.5px solid rgb(146, 240, 161)">


### Features
* **libraries**
  * Lua: sandboxed Lua 5.4 engine with a hard 80 KB memory quota, an instruction budget, a sliced coroutine runner and a whitelisted `_ENV`
  * MCP: Model Context Protocol server (JSON-RPC 2.0 over TCP and Streamable HTTP) with Lua script tools
  * MCP: LittleFS script storage, GPIO / PWM / script bindings and the `mcp_lua_demo` example
* **InoAssistant**
  * Opus uplink and downlink packets, replacing the raw PCM stream
  * software volume control, the new `<VOL` command and the `Audio.setVolume/getVolume/pcmVolume` APIs
  * volume up and volume down keys on GPIO0 / GPIO1
  * WebSocket receive/parse moved to a dedicated task so playback no longer blocks the audio loop
* **D25**
  * the coprocessor is driven through the WiFi SDK `tlsr_d25_*` APIs instead of the old IPC layer; Opus runs on D25 while VAD is implemented locally

### Bug Fixes
* fixed hardware PWM of `analogWrite()` / `tone()`: the PWM pin map now uses timer0 ch2/ch3 for GPIO2/GPIO3, matching the board pin map
* fixed the board pin map: GPIO15 is `atci2c.0 scl`, GPIO23 is the amplifier `es8311 ctrl`, the PWM mux of GPIO4/5 is removed (GPIO4 is the user key)
* InoAssistant: recording sent only one frame per loop, queued frames were dropped
* InoAssistant: the Opus VBR frame could exceed the 40-byte average-size buffer
* fixed `WiFi.printDiag()` reporting `Channel: 0` before the station is associated

### Refactoring
* removed the legacy `ipc`, `ipc_based_driver`, `ipc_based_opus` and `ipc_based_tflm` sources from the core
* the D25 log dump implemented in `core.c` is replaced by the `tlsr_d25` log callback forwarded to `utilPrint`
* linker script: EXTRAM1/EXTRAM2 were re-partitioned for the D25 ILM/DLM, a `.d25_buffer` section holds the D25 buffers and `heap_ext2` is derived from the remaining region
* the demo that streamed PCM data directly is removed, the Opus encode/decode demo (`ino_assistant`) is kept

### BREAKING CHANGES
* InoAssistant uplink/downlink switched from PCM to Opus packets, the server side must be updated accordingly

### Performance Improvements
* VAD runs locally instead of a D25 IPC round trip
* audio playback and WebSocket reception are decoupled into separate tasks

### Known Issues
* only GPIO2/GPIO3 have a timer0 PWM channel (ch2/ch3); `analogWrite()` on GPIO4/5 falls back to the blocking software PWM and `tone()` is silent there
* the D25 buffers are reserved when the module is linked: `tlsr_d25_tflm_init` takes 30 KB and `tlsr_d25_opus_init` 20 KB from EXTRAM2, they are not allocated on demand


## V1.0.1

### 版本

* SDK 版本: tl_arduino_wifi_sdk V1.0.1
* 芯片版本
  - TLSR9118(W91)
* 开发板版本
  - AIOT_DK2(ML9118A): C1T301A34_V3.3
* 工具链版本
  - TLSR9118(W91): nds32le-elf-mculib-v5

<hr style="border-bottom:2.5px solid rgba(36, 190, 62, 1)">

### Features
* **libraries**
  * Lua：沙箱化 Lua 5.4 引擎，支持 80 KB 硬性内存配额、指令预算、切片协程与白名单 `_ENV`
  * MCP：Model Context Protocol 服务器（TCP 上的 JSON-RPC 2.0 与 Streamable HTTP），提供 Lua 脚本工具
  * MCP：LittleFS 脚本存储、GPIO / PWM / 脚本绑定，以及 `mcp_lua_demo` 示例
* **InoAssistant**
  * 上下行改为 Opus 封包，替代原来的裸 PCM 流
  * 新增软件音量、`<VOL` 音量指令，以及 `Audio.setVolume/getVolume/pcmVolume` 接口
  * GPIO0 / GPIO1 按键分别加/减音量
  * WebSocket 接收与解析移到独立任务，播放不再阻塞音频循环
* **D25**
  * 协处理器改由 WiFi SDK 的 `tlsr_d25_*` 接口驱动，替换旧的 IPC 实现；Opus 在 D25 上运行，VAD 改为本地实现

### Bug Fixes
* 修复 `analogWrite()` / `tone()` 硬件 PWM 不可用：PWM 引脚表改用 timer0 ch2/ch3 对应 GPIO2/GPIO3，与板级 pinmap 一致
* 修复板级 pinmap：GPIO15 作为 `atci2c.0 scl`、GPIO23 作为功放 `es8311 ctrl`，移除 GPIO4/5 的 PWM 复用（GPIO4 为按键）
* InoAssistant：录音每轮只发送 1 帧，积压帧被丢弃
* InoAssistant：Opus VBR 瞬时帧可能超出按平均码率计算的 40 字节缓冲
* 修复 `WiFi.printDiag()` 在未关联时输出 `Channel: 0`

### Refactoring
* 移除 cores 中旧的 `ipc`、`ipc_based_driver`、`ipc_based_opus`、`ipc_based_tflm` 源码
* `core.c` 中的 D25 日志 dump 实现改为 `tlsr_d25` 日志回调转发到 `utilPrint`
* 链接脚本：为 D25 的 ILM/DLM 重新划分 EXTRAM1/EXTRAM2，新增 `.d25_buffer` 段存放 D25 缓冲，`heap_ext2` 取自剩余区域
* 删除直接传输 PCM 数据的 demo，保留使用 Opus 编解码传输的 demo（`ino_assistant`）

### BREAKING CHANGES
* InoAssistant 上下行由 PCM 改为 Opus 封包，服务端需同步升级

### Performance Improvements
* VAD 改为本地计算，省去 D25 IPC 往返
* 音频播放与 WebSocket 接收拆分为独立任务

### 已知问题
* 仅 GPIO2/GPIO3 有 timer0 PWM 通道（ch2/ch3）；GPIO4/5 的 `analogWrite()` 会回退到阻塞式软件 PWM，`tone()` 无输出
* D25 缓冲随模块链接固定预留：`tlsr_d25_tflm_init` 占 30 KB、`tlsr_d25_opus_init` 占 20 KB EXTRAM2，不做按需分配


## V1.0.0

### Version

* SDK Version: tl_arduino_wifi_sdk V1.0.0
* Chip Version
  - TLSR9118(W91)
* Hardware EVK Version
  - AIOT_DK2(ML9118A): C1T301A34_V3.3
* Toolchain Version
  - TLSR9118(W91): nds32le-elf-mculib-v5

<hr style="border-bottom:2.5px solid rgb(146, 240, 161)">


### Features
* **wifi**
  * support wifi 2.4G
  * support STA and SoftAP modes
* **arduino API**
  * support official Arduino core API, including digital/analog IO, PWM, tone, UART Serial, I2C Wire, Time (delay/millis), Math, etc.
* **libraries**
  * WiFi: STA / SoftAP / Scan
  * WebServer: HTTP server and AP mode WiFi configuration (SoftAP + web page provisioning)
  * HttpClient: HTTP client
  * MQTT: MQTT over TCP / WebSocket
  * WebSocket: WebSocket client
  * Audio: audio playback / record & play
  * Opus: Opus audio codec
  * VoiceWakeup: keyword spotting and voice collection
  * InoAssistant: voice assistant
  * FS: LittleFS file system
  * Network: TCP client

### Bug Fixes
* N/A
### Refactoring
* N/A
### BREAKING CHANGES
* N/A
### Performance Improvements
* N/A


## V1.0.0

### 版本

* SDK 版本: tl_arduino_wifi_sdk V1.0.0
* 芯片版本
  - TLSR9118(W91)
* 开发板版本
  - AIOT_DK2(ML9118A): C1T301A34_V3.3

* 工具链版本
  - TLSR9118(W91): nds32le-elf-mculib-v5

<hr style="border-bottom:2.5px solid rgba(36, 190, 62, 1)">

### Features
* **wifi**
  * 支持 2.4G WiFi
  * 支持 STA 和 SoftAP 模式
* **arduino API**
  * 支持官方 Arduino 核心 API，包括数字/模拟 IO、PWM、tone、UART 串口、I2C Wire、时间（delay/millis）、Math 等
* **libraries**
  * WiFi：STA / SoftAP / Scan
  * WebServer：HTTP 服务器及 AP 模式配网（SoftAP + 网页配网）
  * HttpClient：HTTP 客户端
  * MQTT：MQTT over TCP / WebSocket
  * WebSocket：WebSocket 客户端
  * Audio：音频播放 / 录音播放
  * Opus：Opus 音频编解码
  * VoiceWakeup：语音唤醒及语音采集
  * InoAssistant：语音助手
  * FS：LittleFS 文件系统
  * Network：TCP 客户端

### Bug Fixes
* N/A
### Refactoring
* N/A
### BREAKING CHANGES
* N/A
### Performance Improvements
* N/A