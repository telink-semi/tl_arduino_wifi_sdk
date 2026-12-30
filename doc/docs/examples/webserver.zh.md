> [English](webserver.md) | 中文

# WebServer 示例

| 示例 | 重点 |
| --- | --- |
| `WebServer` | GET/POST 路由 |
| `wifi_configuration` | AP 配网服务器 |
| `car` | 浏览器控制小车 |

### WebServer

`sdk/libraries/WebServer/examples/WebServer/WebServer.ino`

**用途：** 在板端提供小型 HTTP 接口。

**关键接口：** `WebServer::get()`、`WebServer::post()`、`start(80)`、
`WebServer::send()`、`sendRedirect()`、`recvAll()`。

**现象：** 在 `192.168.200.1` 启动 SoftAP，`/` 重定向到 `/index.html`，
返回 `hello world`，`POST /echo` 回显请求体。

**可继续尝试：** 用 `getRequestHeader()`/`getRequsetQueryInURL()` 构建 JSON
接口，或从 LittleFS 提供文件。

### wifi_configuration

`sdk/libraries/WebServer/examples/wifi_configuration/wifi_configuration.ino`

**用途：** 运行现成的 AP 配网流程。

**关键接口：** `WiFiConfigureClass(ssid, passwd)`、`run(manualKey)`。

**现象：** `/config.json` 有效时直接连接已保存网络；否则启动
`Arduino-WiFi`，在 `http://192.168.200.1/` 提供配置页面。复位时按住手动
按键（示例为 GPIO4）可强制进入配网。

### car

`sdk/libraries/WebServer/examples/car/car.ino`

**用途：** 用手机浏览器控制四轮小车。

**关键接口：** `WebServer`、`digitalWrite()`、`millis()`。

**准备：** 四个电机控制脚接 GPIO2–GPIO5，填写 `WIFI_SSID` 和
`WIFI_PASSWORD`，浏览器打开板子 IP。

**现象：** 按住按钮时网页每 150 ms 发送
`forward`/`back`/`left`/`right`/`stop`；600 ms 收不到命令则自动停车。
单引脚驱动无法反转，因此 `back` 按停车处理，转向只驱动一侧轮子。

## WiFi 配网实验

**概述**
本次实验旨在帮助开发者了解 WiFi 系列的网络配置流程，主要包括`基本原理`、`镜像文件烧录`、`编译&下载`以及`配网步骤`。

### 基本原理
本系统采用 AP（Access Point，接入点）配网模式实现设备的网络初始化。在此模式下，Arduino 作为 SoftAP（软接入点）构建局域网络，外部配置终端（如智能手机或 PC）作为 STA（Station，站点）接入该网络，从而建立点对点的通信链路。

#### 网络拓扑构建
Arduino 设备启动后，初始化 WiFi 模块并切换至 AP 模式，广播指定的 SSID（服务集标识符）。此时，Arduino 充当无线热点及网关角色。外部配置设备通过扫描并连接该热点，与 Arduino 建立物理链路，形成一个独立的局域网环境。

#### 通信协议交互
在链路建立的基础上，Arduino 内置嵌入式 Web 服务器，监听 HTTP 请求（80 端口）。配置设备作为 Web 客户端，通过浏览器访问 Arduino 的网关 IP 地址。双方基于 HTTP 协议进行应用层通信：客户端发送包含目标网络凭证（SSID 及密码）的 POST 请求，服务器端解析请求数据。

#### 配置持久化与服务切换
Arduino 接收到配置指令后，首先将网络凭证写入本地文件系统（LittleFS）进行持久化存储，确保掉电后配置不丢失。随后，设备重启 WiFi 服务并切换至 STA 模式，读取保存的凭证尝试连接目标路由器，从而完成从“配网模式”到“工作模式”的状态迁移。

### 镜像文件烧录
配网相关镜像文件的烧录流程如下：  
Step1. 下载[配网镜像文件](../assets/binary/littlefs.bin)，包含配网流程所需的文件。  
Step2. 使用烧录工具烧录，请参考[文件系统](fs.zh.md#文件系统实验)中的镜像烧录流程。

### 编译&下载
使用 Arduino 示例进行测试，步骤如下：  
Step1. 接入 Telink Arduino 开发板到 PC，打开 Arduino IDE，选择对应的开发板和串口。  
Step2. 点击`File->Examples->WebServer->wifi_configuration`。  
Step3. 配置`WIFI_SSID`和`WIFI_PASSWORD`，这两项为 AP 接入点的 SSID 和密钥。  
Step4. 点击工具栏`upload`进行编译和下载。

**注**：`KEY_CONTRL_PIN`是手动配网控制按键，在硬件复位时长按即可立即进入配网模式。

### 配网步骤
配网步骤如下：  
Step1. 打开 PC 或其他终端设备的 WiFi 设置，找到对应的 AP 接入点并输入对应的密钥进行连接。  
Step2. 打开浏览器，输入网址`http://192.168.200.1/`。  
Step3. 在网页中进行 WiFi 配置，具体操作参考下图，配置完成之后设备会自动重启。

**注**：若配置的 WiFi 入网信息不对，设备在多次尝试失败之后会进入配网模式。

![网页配网步骤](../assets/img/wifi_network_configuration.png)

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [WebServer 与 WiFiConfigure API](../api_reference/webserver.zh.md)
