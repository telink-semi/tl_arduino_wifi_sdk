> [English](mqtt.md) | 中文

# MQTT 示例

| 示例 | 重点 |
| --- | --- |
| `mqtt_tcp` | MQTT over TCP |
| `mqtt_websocket` | MQTT over WebSocket |
| `mqtt_websocket_audio` | MQTT 音频流 |

### mqtt_tcp

`sdk/libraries/MQTT/examples/mqtt_tcp/mqtt_tcp.ino`

**用途：** 通过 MQTT/TCP 发布和订阅。

**关键接口：** `MQTTClient::connect(host, port)`、`subscribe()`、
`publish()`、`SoftwareKey`。

**准备：** 设置 `SERVER_IP_ADDR`/`SERVER_PORT`，并通过配网类完成 Wi-Fi。

**现象：** 订阅 `root/light` 并响应 `on`/`off`；按下按键（GPIO4）翻转 LED，
并每 3 秒发布一次状态。

### mqtt_websocket

`sdk/libraries/MQTT/examples/mqtt_websocket/mqtt_websocket.ino`

**用途：** 与 `mqtt_tcp` 相同，但 MQTT 传输层使用 WebSocket。

**关键接口：** `MQTTClient::connect(host, port, "/mqtt")`。

**准备：** 使用支持 WebSocket 的 broker（灯光实验提供了 Node.js 版本），
并匹配路径。

**现象：** 通过 WebSocket 路径完成同样的 LED 控制。

### mqtt_websocket_audio

`sdk/libraries/MQTT/examples/mqtt_websocket_audio/mqtt_websocket_audio.ino`

**用途：** 通过 MQTT 接收 PCM 音频并播放。

**关键接口：** `MQTTClient::setBufferSize()`、两个订阅
（`root/audio/play`、`root/audio/data`）、`RingBuffer`、`Audio.begin(ms)`、
`Audio.playSync()`。

**现象：** 长度消息启动播放（`Audio.startPlay(length)`）；数据消息压入
`audioCache` 环形缓冲，在循环中以 30 ms 帧送入 `Audio.playSync()`。

**说明：** 增大 MQTT 缓冲以容纳最大音频包；示例使用
`PCM_DATA_MAX_LEN + TITLE_MAX_LEN`。

## MQTT 点灯实验

**概述**
本次实验主要实现通过 MQTT 进行灯光控制的功能，为了便于网页端的控制，MQTT 传输层使用 Websocket 协议。该实验仅作为演示示例，并未添加安全相关的认证机制。

### 控制协议介绍
**开灯指令**：`/root/light on`  
**关灯指令**：`/root/light off`

### 搭建 MQTT 代理服务器
本次实验使用 node.js 来实现代理服务器，开发者需要先安装 [node.js](https://nodejs.org/) 环境。代理服务器搭建流程如下：  
Step1. 下载[MQTT 代理服务器源码](../assets/code/example_mqtt_light/mqtt_broker_ws.js)到本地。  
Step2. 使用 npm 安装必要的软件包。  
Step3. 使用`node ./mqtt_broker_ws.js`来启动代理服务器。

### 编译 & 下载
Step1. 接入 Telink Arduino 开发板到 PC，打开 Arduino IDE，选择对应的开发板和串口。  
Step2. 点击`File->Examples->MQTT->mqtt_websocket`。  
Step3. 配置`SERVER_IP_ADDR`为代理服务器的 IP 地址，配置`WIFI_SSID`和`WIFI_PASSWORD`。  
Step4. 点击工具栏`upload`进行编译和下载。

### 网页控制
Step1. 点击进入[网页控制面板](../assets/code/example_mqtt_light/mqtt_light.html)。  
Step2. 输入代理服务器的 IP 地址，并点击`Connect`。  
Step3. 在连接成功之后，通过`Turn On/Off`进行开关灯测试。  
**注**：通过开发板上的按键控制开关灯也可以同步到网页控制界面。

## MQTT 语音播报器实验

**概述**
本次实验主要实现通过 MQTT 播报语音的功能，为了便于网页端的控制，MQTT 传输层使用 Websocket 协议。该实验仅作为演示示例，并未添加安全相关的认证机制。

### 控制协议介绍
**播放指令**：`/root/audio/play [十进制数据长度]`  
**音频数据传输**：`/root/audio/data [PCM字节数据]`

### 搭建服务器
本次实验使用 node.js 来实现服务器，开发者需要先安装 [node.js](https://nodejs.org/) 环境。

#### MQTT 代理服务器
MQTT 代理服务器搭建流程如下：  
Step1. 下载[MQTT 代理服务器源码](../assets/code/example_mqtt_light/mqtt_broker_ws.js)到本地。  
Step2. 使用 npm 安装必要的软件包。  
Step3. 使用`node ./mqtt_broker_ws.js`来启动代理服务器。

#### TTS 服务器
TTS 服务器的搭建流程如下：  
Step1. 下载[TTS 服务器源码](../assets/code/example_mqtt_voice_announcer/tts_server.js)到本地。  
Step2. 使用 npm 安装必要的软件包。  
Step3. TTS 服务器使用的是[百度 TTS](https://console.bce.baidu.com/ai-engine/speech/overview/index)，需要先注册百度云账号并创建应用，有较多的免费额度。  
Step4. Step3 完成后会得到`API key`和`Secret key`，将这两个 key 注册到系统环境变量中，分别命名为`BAIDU_API_KEY`和`BAIDU_SECRET_KEY`。**配置完成后需要重启命令行窗口**。  
Step5. 使用`node ./tts_server.js`来启动 TTS 服务器。

### 编译 & 下载
Step1. 接入 Telink Arduino 开发板到 PC，打开 Arduino IDE，选择对应的开发板和串口。  
Step2. 点击`File->Examples->Audio->mqtt_websocket_audio`。  
Step3. 配置`SERVER_IP_ADDR`为代理服务器的 IP 地址。  
Step4. 点击工具栏`upload`进行编译和下载。  
**注意**：第一次启动可能需要配置 WiFi 信息，请参考 [WiFi 配置](webserver.zh.md#wifi-配网实验)。

### 网页控制
Step1. 点击进入[网页控制面板](../assets/code/example_mqtt_voice_announcer/mqtt_voice_announcer.html)。  
Step2. 输入代理服务器的 IP 地址，并点击`Connect`。  
Step3. 在连接成功之后，在语音转文字对应的文本框中输入文字信息。  
Step4. 点击`Convert to Speech`按钮进行语音播放。

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [HTTP、MQTT 与 WebSocket API](../api_reference/http_mqtt_ws.zh.md)
