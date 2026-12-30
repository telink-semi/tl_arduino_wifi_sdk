# Wi-Fi Examples

| Example | Focus |
| --- | --- |
| `wifi_sta` | Connect to an access point |
| `wifi_softap` | Start a SoftAP |
| `wifi_scan` | Scan nearby networks |

### wifi_sta

`sdk/libraries/WiFi/examples/wifi_sta/wifi_sta.ino`

**Purpose:** join an access point and verify the connection.

**Key APIs:** `WiFi.begin(ssid, passphrase)`, `WiFi.waitForConnectResult(ms)`,
`wl_status_t`.

**Behavior:** after a successful join the sketch prints `Hello World!` every
second. On failure it logs an error and stays in a retry loop; replace the
`while (true)` with your own retry/provisioning logic in a real product.

**Try next:** call `WiFi.config()` with a static IP before `begin()`, or print
`WiFi.localIP()` and `WiFi.RSSI()` in the loop.

### wifi_softap

`sdk/libraries/WiFi/examples/wifi_softap/wifi_softap.ino`

**Purpose:** start a SoftAP with a fixed IP plan.

**Key APIs:** `WiFi.softAPConfig(ip, gateway, subnet)`,
`WiFi.softAP(ssid, passphrase)`.

**Behavior:** the board broadcasts `Arduino-WiFi` (password `12345678`) at
`192.168.3.1/24` and logs `hello world` once per second.

**Try next:** read `WiFi.softAPgetStationNum()` to see how many clients are
connected, or combine this example with `WebServer`.

### wifi_scan

`sdk/libraries/WiFi/examples/wifi_scan/wifi_scan.ino`

**Purpose:** list nearby access points.

**Key APIs:** `WiFi.scanNetworks()`, `WiFi.SSID(i)`,
`WiFi.encryptionType(i)`, `WiFi.RSSI(i)`, `WiFi.BSSIDstr(i)`,
`WiFi.channel(i)`.

**Behavior:** every 10 seconds the sketch logs SSID, BSSID, auth mode, RSSI and
channel for each network. For large scans use the asynchronous form
(`scanNetworks(true)` plus `scanComplete()`).

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [Core and Wi-Fi API](../api_reference/core.md)
