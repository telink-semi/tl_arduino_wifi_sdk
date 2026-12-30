> [English](core.md) | 中文

# 核心与 Wi-Fi API

头文件：`Arduino.h`、`IPAddress.h`、`MacAddress.h`、`WiFiCommon.h`、
`WiFiSTA.h`、`WiFiAP.h`、`WiFiScan.h`、`NetworkClient.h`、`WiFiClient.h`

本页介绍 Wi-Fi sketch 使用的 Arduino core 接口，以及 Wi-Fi STA/AP/扫描接口。
每个条目都列出参数和返回值。

## Arduino core 支持情况

| 类别 | 支持 | 说明 |
| --- | --- | --- |
| 数字 I/O | `pinMode`、`digitalRead`、`digitalWrite` | 使用 w91 variant 的逻辑引脚 |
| 模拟 I/O | `analogRead`、`analogWrite` | 未实现 `analogReadResolution`/`analogReference` |
| 时间 | `millis`、`micros`、`delay`、`delayMicroseconds` | `delay()` 会让出给其他 FreeRTOS 任务 |
| 数学 | `abs`、`min`、`max`、`map`、`constrain`、`sq`、位/字节操作 | 与标准 Arduino 一致 |
| Print/Stream | `Print`、`Stream`、`String`、`Serial` | UART0 |
| 中断 | `interrupts`、`noInterrupts` | 不支持 `attachInterrupt` |
| 网络 | `IPAddress`、`MacAddress`、`WiFiClient` | 见下文 |
| 未支持 | `SPI` 未在本包中提供 | 以端口能力表为准 |

## IPAddress

`IPAddress` 是标准 Arduino IPv4/IPv6 地址类。

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `IPAddress()` / `IPAddress(a,b,c,d)` / `IPAddress(uint32_t)` | 四字节或 32 位地址 | 无 | 构造函数。 |
| `bool fromString(const char *address)` | 点分字符串 | 成功 `true` | - |
| `String toString() const` | 无 | 点分字符串 | - |
| `operator uint32_t() const` | 无 | 32 位地址值 | - |
| `uint8_t operator[](int index) const` | 字节下标 0..3 | 字节值 | - |
| `bool operator==(const IPAddress &) const` | 地址 | 相等返回 `true` | 也支持 `const uint8_t *`。 |

`INADDR_NONE` 表示“无地址”。

## MacAddress

`MacAddress` 是 `WiFi.macAddress()` 使用的 6 字节 MAC 容器。

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `MacAddress()` / `MacAddress(const uint8_t *mac)` | 六字节 | 无 | 构造函数。 |
| `uint8_t *bytes()` | 无 | 6 字节指针 | - |
| `String toString() const` | 无 | `AA:BB:CC:DD:EE:FF` 字符串 | - |
| `bool operator==(const MacAddress &) const` | 地址 | 相等返回 `true` | - |

## WiFiClass

`extern WiFiClass WiFi;` 组合了 STA、AP 和扫描接口，另外提供
`printDiag(Print &dest)`、`enableProv(bool)`、`isProvEnabled()`。

### Station（WiFiSTAClass）

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `wl_status_t begin(const char *ssid, const char *passphrase = NULL, int32_t channel = 0, const uint8_t *bssid = NULL, bool connect = true)` | SSID；密码；信道（0 = 任意）；可选 BSSID；`connect=false` 只配置不连接 | 启动成功返回 `WL_CONNECTED`/`WL_IDLE_STATUS`，失败返回 `WL_CONNECT_FAILED` | 启动 STA，可选择开始连接。 |
| `wl_status_t begin(const String &ssid, ...)` | 同上，String 参数 | 同上 | 重载。 |
| `wl_status_t begin()` | 无 | 状态 | 使用已保存凭据重连。 |
| `bool config(IPAddress local_ip, IPAddress gateway, IPAddress subnet, IPAddress dns1 = 0, IPAddress dns2 = 0)` | 静态 IP、网关、子网、DNS | 成功 `true` | 也兼容 Arduino 参数顺序（ip、dns、gw、mask）并自动重排。 |
| `bool config(IPAddress local_ip, IPAddress dns = 0)` | IP 和可选 DNS | 成功 `true` | 网关/子网使用已保存值。 |
| `bool setDNS(IPAddress dns1, IPAddress dns2 = 0)` | DNS 服务器 | 成功 `true` | 作用于所有接口。 |
| `bool bandwidth(wifi_bandwidth_t bandwidth)` | 带宽枚举 | 成功 `true` | HT20/HT40 选择。 |
| `bool reconnect()` | 无 | 开始重连返回 `true` | 先断开再连接。 |
| `bool disconnect(bool wifioff = false, bool eraseap = false, unsigned long timeoutLength = 100)` | `wifioff`：关闭射频；`eraseap`：擦除保存的 AP；`timeoutLength`：等待毫秒 | 成功 `true` | - |
| `bool disconnectAsync(bool wifioff, bool eraseap)` | 同上 | 成功 `true` | 不等待断开完成。 |
| `bool eraseAP(void)` | 无 | 成功 `true` | 擦除保存的凭据。 |
| `bool isConnected()` | 无 | 已连接返回 `true` | - |
| `bool setAutoReconnect(bool autoReconnect)` | 使能标志 | 成功 `true` | - |
| `bool getAutoReconnect()` | 无 | 当前标志 | - |
| `uint8_t waitForConnectResult(unsigned long timeoutLength = 60000)` | 超时毫秒 | `wl_status_t` 值 | 最多阻塞到超时。 |
| `void setMinSecurity(wifi_auth_mode_t minSecurity)` | 最低认证方式 | 无 | 在 `begin()` 前调用。 |
| `wl_status_t status()` | 无 | `WL_CONNECTED` 或 `WL_DISCONNECTED` | - |
| `String SSID() const` | 无 | 当前 SSID | - |
| `String psk() const` | 无 | 当前密码 | - |
| `uint8_t *BSSID(uint8_t *bssid = NULL)` | 可选 6 字节缓冲 | BSSID 指针 | - |
| `String BSSIDstr()` | 无 | BSSID 字符串 | - |
| `int8_t RSSI()` | 无 | 信号强度 dBm | - |
| `IPAddress localIP()` | 无 | STA IP | - |
| `uint8_t *macAddress(uint8_t *mac)` / `String macAddress()` | 6 字节缓冲或无 | MAC 指针或字符串 | - |
| `IPAddress subnetMask()` / `gatewayIP()` | 无 | 子网掩码/网关 | - |
| `IPAddress dnsIP(uint8_t dns_no = 0)` | DNS 下标 | DNS 地址 | - |
| `IPAddress broadcastIP()` / `networkID()` | 无 | 广播/网络地址 | - |
| `uint8_t subnetCIDR()` | 无 | CIDR 前缀长度 | - |

`wl_status_t`：`WL_NO_SHIELD`、`WL_STOPPED`、`WL_IDLE_STATUS`、
`WL_NO_SSID_AVAIL`、`WL_SCAN_COMPLETED`、`WL_CONNECTED`、
`WL_CONNECT_FAILED`、`WL_CONNECTION_LOST`、`WL_DISCONNECTED`。

### SoftAP（WiFiAPClass）

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `bool softAP(const char *ssid, const char *passphrase = NULL, int channel = 1, int ssid_hidden = 0, int max_connection = 4, bool ftm_responder = false, wifi_auth_mode_t auth_mode = WIFI_AP_DEFAULT_AUTH_MODE, wifi_cipher_type_t cipher = WIFI_AP_DEFAULT_CIPHER)` | AP 参数 | 成功 `true` | 默认 WPA2-PSK + CCMP。 |
| `bool softAP(const String &ssid, ...)` | 同上，String 参数 | 成功 `true` | 重载。 |
| `bool softAPConfig(IPAddress local_ip, IPAddress gateway, IPAddress subnet, IPAddress dhcp_lease_start = 0, IPAddress dns = 0)` | AP IP 规划 | 成功 `true` | 固定 IP 时在 `softAP()` 前调用。 |
| `bool softAPdisconnect(bool wifioff = false)` | 是否关闭射频 | 成功 `true` | - |
| `bool softAPbandwidth(wifi_bandwidth_t bandwidth)` | 带宽 | 成功 `true` | - |
| `uint8_t softAPgetStationNum()` | 无 | 已连接客户端数 | - |
| `String softAPSSID(void) const` | 无 | AP SSID | - |
| `IPAddress softAPIP()` / `softAPBroadcastIP()` / `softAPNetworkID()` / `softAPSubnetMask()` | 无 | AP 地址 | - |
| `uint8_t softAPSubnetCIDR()` | 无 | CIDR 前缀 | - |
| `const char *softAPgetHostname()` / `bool softAPsetHostname(const char *hostname)` | 主机名 | 当前名称/成功 | - |
| `uint8_t *softAPmacAddress(uint8_t *mac)` / `String softAPmacAddress(void)` | 缓冲或无 | MAC 指针/字符串 | - |

### 扫描（WiFiScanClass）

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `void setScanTimeout(uint32_t ms)` | 超时毫秒 | 无 | 整个扫描的时间预算。 |
| `void setScanActiveMinTime(uint32_t ms)` | 每信道最小活动时间 | 无 | - |
| `int16_t scanNetworks(bool async = false, bool show_hidden = false, bool passive = false, uint32_t max_ms_per_chan = 300, uint8_t channel = 0, const char *ssid = nullptr, const uint8_t *bssid = nullptr)` | 扫描选项 | 网络数量，负数为错误 | `async=true` 时非阻塞。 |
| `int16_t scanComplete()` | 无 | 异步扫描剩余时间/数量 | - |
| `void scanDelete()` | 无 | 无 | 释放扫描结果。 |
| `bool getNetworkInfo(uint8_t networkItem, String &ssid, uint8_t &encryptionType, int32_t &RSSI, uint8_t *&BSSID, int32_t &channel)` | 下标和输出引用 | 条目存在返回 `true` | - |
| `String SSID(uint8_t networkItem)` | 下标 | SSID | - |
| `wifi_auth_mode_t encryptionType(uint8_t networkItem)` | 下标 | 认证方式 | - |
| `int32_t RSSI(uint8_t networkItem)` | 下标 | RSSI dBm | - |
| `uint8_t *BSSID(uint8_t networkItem, uint8_t *bssid = NULL)` / `String BSSIDstr(uint8_t networkItem)` | 下标（和缓冲） | BSSID 指针/字符串 | - |
| `int32_t channel(uint8_t networkItem)` | 下标 | 信道 | - |

## NetworkClient / WiFiClient

`typedef NetworkClient WiFiClient;`

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `NetworkClient()` | 无 | 无 | 创建客户端；连接前先调用 `setBufferSize()`。 |
| `void setBufferSize(uint32_t rx = 1024, uint32_t tx = 1024)` | RX/TX 环形缓冲大小 | 无 | 在 `connect()` 时分配。 |
| `void setConnectionTimeout(uint32_t ms)` | 连接超时 | 无 | 两参数 `connect()` 使用该值。 |
| `int connect(IPAddress ip, uint16_t port)` / `connect(IPAddress ip, uint16_t port, int32_t timeout_ms)` | 服务器地址、端口、超时 | 1=成功，0=已打开，-1=失败 | - |
| `int connect(const char *host, uint16_t port)` / `connect(const char *host, uint16_t port, int32_t timeout_ms)` | 主机名、端口、超时 | 同上 | 通过 SDK DNS 解析。 |
| `size_t write(uint8_t)` / `write(const uint8_t *buf, size_t size)` / `write_P(PGM_P, size_t)` / `write(Stream &)` | 数据 | 接受的字节数 | TX 缓冲满时自动 flush。 |
| `void flush()` | 无 | 无 | 把缓冲推送到 TCP。 |
| `int available()` | 无 | RX 缓冲可读字节数 | - |
| `int read()` / `int read(uint8_t *buf, size_t size)` / `size_t readBytes(...)` | 可选缓冲/长度 | 读到的字节 | - |
| `int peek()` | 无 | 下一字节；空时 -1 | - |
| `void clear()` | 无 | 无 | 丢弃未读 RX 数据。 |
| `void stop()` | 无 | 无 | 关闭 TCP 并释放缓冲。 |
| `uint8_t connected()` | 无 | 连接打开返回 1 | - |
| `IPAddress remoteIP() const` / `uint16_t remotePort() const` | 无 | 对端地址/端口 | - |
| `IPAddress localIP() const` / `uint16_t localPort() const` | 无 | 本地地址/端口 | - |
| `operator bool()` / `operator==` / `operator!=` | - | 连接状态/比较 | - |

## 另见

- [HTTP、MQTT 与 WebSocket API](http_mqtt_ws.zh.md)
- [WebServer 与 WiFiConfigure API](webserver.zh.md)
- [开发者指南](../developer_guide.zh.md)
