> [English](wifi.md) | 中文

# Wi-Fi 示例

| 示例 | 重点 |
| --- | --- |
| `wifi_sta` | 连接 AP |
| `wifi_softap` | 启动 SoftAP |
| `wifi_scan` | 扫描周围网络 |

### wifi_sta

`sdk/libraries/WiFi/examples/wifi_sta/wifi_sta.ino`

**用途：** 连接 AP 并验证连接状态。

**关键接口：** `WiFi.begin(ssid, passphrase)`、
`WiFi.waitForConnectResult(ms)`、`wl_status_t`。

**现象：** 连接成功后每秒打印 `Hello World!`；失败时打印错误并停留在重试
循环。产品代码应把 `while (true)` 换成自己的重试/配网逻辑。

**可继续尝试：** 在 `begin()` 前用 `WiFi.config()` 设置静态 IP，或在循环中
打印 `WiFi.localIP()` 和 `WiFi.RSSI()`。

### wifi_softap

`sdk/libraries/WiFi/examples/wifi_softap/wifi_softap.ino`

**用途：** 以固定 IP 规划启动 SoftAP。

**关键接口：** `WiFi.softAPConfig(ip, gateway, subnet)`、
`WiFi.softAP(ssid, passphrase)`。

**现象：** 板子以 `Arduino-WiFi`（密码 `12345678`）在 `192.168.3.1/24`
广播，每秒打印 `hello world`。

**可继续尝试：** 用 `WiFi.softAPgetStationNum()` 查看客户端数量，或与
`WebServer` 示例组合。

### wifi_scan

`sdk/libraries/WiFi/examples/wifi_scan/wifi_scan.ino`

**用途：** 列出周围 AP。

**关键接口：** `WiFi.scanNetworks()`、`WiFi.SSID(i)`、
`WiFi.encryptionType(i)`、`WiFi.RSSI(i)`、`WiFi.BSSIDstr(i)`、
`WiFi.channel(i)`。

**现象：** 每 10 秒打印每个网络的 SSID、BSSID、认证方式、RSSI 和信道。
网络较多时可使用异步形式（`scanNetworks(true)` + `scanComplete()`）。

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [核心与 Wi-Fi API](../api_reference/core.zh.md)
