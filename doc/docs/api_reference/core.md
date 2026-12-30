# Core and Wi-Fi API

Headers: `Arduino.h`, `IPAddress.h`, `MacAddress.h`, `WiFiCommon.h`,
`WiFiSTA.h`, `WiFiAP.h`, `WiFiScan.h`, `NetworkClient.h`, `WiFiClient.h`

This page covers the Arduino core surface used by Wi-Fi sketches and the Wi-Fi
station/AP/scan APIs. Every entry lists parameters and return values.

## Arduino core support

| Area | Supported | Notes |
| --- | --- | --- |
| Digital I/O | `pinMode`, `digitalRead`, `digitalWrite` | Logical pins from the w91 variant |
| Analog I/O | `analogRead`, `analogWrite` | `analogReadResolution`/`analogReference` are not implemented |
| Time | `millis`, `micros`, `delay`, `delayMicroseconds` | `delay()` yields to other FreeRTOS tasks |
| Math | `abs`, `min`, `max`, `map`, `constrain`, `sq`, bits/bytes | Same as standard Arduino |
| Print/Stream | `Print`, `Stream`, `String`, `Serial` | UART0 |
| Interrupts | `interrupts`, `noInterrupts` | `attachInterrupt` is not supported |
| Network | `IPAddress`, `MacAddress`, `WiFiClient` | See below |
| Not supported | `tone`/`noTone` are available, `SPI` is not exposed by this package | Check the port capability table |

## IPAddress

`IPAddress` is the standard Arduino IPv4/IPv6 address class.

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `IPAddress()` / `IPAddress(a,b,c,d)` / `IPAddress(uint32_t)` | Four bytes or a 32-bit address | None | Constructors. |
| `bool fromString(const char *address)` | Dotted string | `true` on success | - |
| `String toString() const` | None | Dotted string | - |
| `operator uint32_t() const` | None | Address as 32-bit value | - |
| `uint8_t operator[](int index) const` | Byte index 0..3 | Byte value | - |
| `bool operator==(const IPAddress &) const` | Address | `true` when equal | Also supports `const uint8_t *`. |

`INADDR_NONE` represents "no address".

## MacAddress

`MacAddress` is a 6-byte MAC container used by `WiFi.macAddress()`.

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `MacAddress()` / `MacAddress(const uint8_t *mac)` | Six bytes | None | Constructors. |
| `uint8_t *bytes()` | None | Pointer to the 6 bytes | - |
| `String toString() const` | None | `AA:BB:CC:DD:EE:FF` string | - |
| `bool operator==(const MacAddress &) const` | Address | `true` when equal | - |

## WiFiClass

`extern WiFiClass WiFi;` combines the station, AP and scan APIs. It also
provides `printDiag(Print &dest)`, `enableProv(bool)` and `isProvEnabled()`.

### Station (WiFiSTAClass)

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `wl_status_t begin(const char *ssid, const char *passphrase = NULL, int32_t channel = 0, const uint8_t *bssid = NULL, bool connect = true)` | SSID; passphrase; channel (0 = any); optional BSSID; `connect = false` only configures | `WL_CONNECTED`/`WL_IDLE_STATUS` when started, `WL_CONNECT_FAILED` on error | Starts STA and optionally begins the connection. |
| `wl_status_t begin(const String &ssid, ...)` | Same, `String` arguments | Same | Overload. |
| `wl_status_t begin()` | None | Status | Reconnects using stored credentials. |
| `bool config(IPAddress local_ip, IPAddress gateway, IPAddress subnet, IPAddress dns1 = 0, IPAddress dns2 = 0)` | Static IP, gateway, subnet, DNS servers | `true` on success | Also accepts the Arduino order (`ip, dns, gw, mask`) and remaps it. |
| `bool config(IPAddress local_ip, IPAddress dns = 0)` | IP and optional DNS | `true` on success | Uses the stored gateway/subnet. |
| `bool setDNS(IPAddress dns1, IPAddress dns2 = 0)` | DNS servers | `true` on success | Applies to all interfaces. |
| `bool bandwidth(wifi_bandwidth_t bandwidth)` | Bandwidth enum | `true` on success | HT20/HT40 selection. |
| `bool reconnect()` | None | `true` when a reconnect starts | Forces disconnect then connect. |
| `bool disconnect(bool wifioff = false, bool eraseap = false, unsigned long timeoutLength = 100)` | `wifioff`: stop the radio; `eraseap`: erase stored AP; `timeoutLength`: wait ms | `true` on success | - |
| `bool disconnectAsync(bool wifioff, bool eraseap)` | Same flags | `true` on success | No wait for the disconnect. |
| `bool eraseAP(void)` | None | `true` on success | Erases the stored credential. |
| `bool isConnected()` | None | `true` when connected | - |
| `bool setAutoReconnect(bool autoReconnect)` | Enable flag | `true` on success | - |
| `bool getAutoReconnect()` | None | Current flag | - |
| `uint8_t waitForConnectResult(unsigned long timeoutLength = 60000)` | Timeout in ms | `wl_status_t` value | Blocks up to the timeout. |
| `void setMinSecurity(wifi_auth_mode_t minSecurity)` | Minimum auth mode | None | Call before `begin()`. |
| `wl_status_t status()` | None | `WL_CONNECTED` or `WL_DISCONNECTED` | - |
| `String SSID() const` | None | Current SSID | - |
| `String psk() const` | None | Current passphrase | - |
| `uint8_t *BSSID(uint8_t *bssid = NULL)` | Optional 6-byte buffer | BSSID pointer | - |
| `String BSSIDstr()` | None | BSSID string | - |
| `int8_t RSSI()` | None | Signal strength in dBm | - |
| `IPAddress localIP()` | None | Station IP | - |
| `uint8_t *macAddress(uint8_t *mac)` / `String macAddress()` | 6-byte buffer or none | MAC pointer or string | - |
| `IPAddress subnetMask()` / `gatewayIP()` | None | Netmask / gateway | - |
| `IPAddress dnsIP(uint8_t dns_no = 0)` | DNS index | DNS server address | - |
| `IPAddress broadcastIP()` / `networkID()` | None | Broadcast / network address | - |
| `uint8_t subnetCIDR()` | None | CIDR prefix length | - |

`wl_status_t`: `WL_NO_SHIELD`, `WL_STOPPED`, `WL_IDLE_STATUS`,
`WL_NO_SSID_AVAIL`, `WL_SCAN_COMPLETED`, `WL_CONNECTED`,
`WL_CONNECT_FAILED`, `WL_CONNECTION_LOST`, `WL_DISCONNECTED`.

### SoftAP (WiFiAPClass)

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `bool softAP(const char *ssid, const char *passphrase = NULL, int channel = 1, int ssid_hidden = 0, int max_connection = 4, bool ftm_responder = false, wifi_auth_mode_t auth_mode = WIFI_AP_DEFAULT_AUTH_MODE, wifi_cipher_type_t cipher = WIFI_AP_DEFAULT_CIPHER)` | AP settings | `true` on success | Default WPA2-PSK + CCMP. |
| `bool softAP(const String &ssid, ...)` | Same, `String` arguments | `true` on success | Overload. |
| `bool softAPConfig(IPAddress local_ip, IPAddress gateway, IPAddress subnet, IPAddress dhcp_lease_start = 0, IPAddress dns = 0)` | AP IP plan | `true` on success | Call before `softAP()` for a fixed plan. |
| `bool softAPdisconnect(bool wifioff = false)` | Stop the radio | `true` on success | - |
| `bool softAPbandwidth(wifi_bandwidth_t bandwidth)` | Bandwidth | `true` on success | - |
| `uint8_t softAPgetStationNum()` | None | Connected station count | - |
| `String softAPSSID(void) const` | None | AP SSID | - |
| `IPAddress softAPIP()` / `softAPBroadcastIP()` / `softAPNetworkID()` / `softAPSubnetMask()` | None | AP addresses | - |
| `uint8_t softAPSubnetCIDR()` | None | CIDR prefix | - |
| `const char *softAPgetHostname()` / `bool softAPsetHostname(const char *hostname)` | Hostname | Current name / success | - |
| `uint8_t *softAPmacAddress(uint8_t *mac)` / `String softAPmacAddress(void)` | Buffer or none | MAC pointer / string | - |

### Scan (WiFiScanClass)

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `void setScanTimeout(uint32_t ms)` | Timeout in ms | None | Overall scan budget. |
| `void setScanActiveMinTime(uint32_t ms)` | Minimum active time per channel | None | - |
| `int16_t scanNetworks(bool async = false, bool show_hidden = false, bool passive = false, uint32_t max_ms_per_chan = 300, uint8_t channel = 0, const char *ssid = nullptr, const uint8_t *bssid = nullptr)` | Scan options | Number of networks, or a negative error | Blocking unless `async = true`. |
| `int16_t scanComplete()` | None | Remaining time/count for an async scan | - |
| `void scanDelete()` | None | None | Frees the scan result. |
| `bool getNetworkInfo(uint8_t networkItem, String &ssid, uint8_t &encryptionType, int32_t &RSSI, uint8_t *&BSSID, int32_t &channel)` | Index and output references | `true` when the item exists | - |
| `String SSID(uint8_t networkItem)` | Index | SSID | - |
| `wifi_auth_mode_t encryptionType(uint8_t networkItem)` | Index | Auth mode | - |
| `int32_t RSSI(uint8_t networkItem)` | Index | RSSI in dBm | - |
| `uint8_t *BSSID(uint8_t networkItem, uint8_t *bssid = NULL)` / `String BSSIDstr(uint8_t networkItem)` | Index (and buffer) | BSSID pointer / string | - |
| `int32_t channel(uint8_t networkItem)` | Index | Channel | - |

## NetworkClient / WiFiClient

`typedef NetworkClient WiFiClient;`

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `NetworkClient()` | None | None | Creates a client; call `setBufferSize()` before `connect()`. |
| `void setBufferSize(uint32_t rx = 1024, uint32_t tx = 1024)` | RX/TX ring sizes | None | Allocated on `connect()`. |
| `void setConnectionTimeout(uint32_t ms)` | Connect timeout | None | Default used by the two-argument `connect()`. |
| `int connect(IPAddress ip, uint16_t port)` / `connect(IPAddress ip, uint16_t port, int32_t timeout_ms)` | Server address, port, timeout | 1 = success, 0 = already open, -1 = failure | - |
| `int connect(const char *host, uint16_t port)` / `connect(const char *host, uint16_t port, int32_t timeout_ms)` | Host name, port, timeout | Same | Resolves the host through the SDK DNS. |
| `size_t write(uint8_t)` / `write(const uint8_t *buf, size_t size)` / `write_P(PGM_P, size_t)` / `write(Stream &)` | Data | Bytes queued | Flushes automatically when the TX ring is full. |
| `void flush()` | None | None | Pushes queued bytes to TCP. |
| `int available()` | None | Bytes in the RX ring | - |
| `int read()` / `int read(uint8_t *buf, size_t size)` / `size_t readBytes(...)` | Optional buffer/length | Byte or bytes read | - |
| `int peek()` | None | Next byte; -1 when empty | - |
| `void clear()` | None | None | Drops unread RX data. |
| `void stop()` | None | None | Closes TCP and frees the rings. |
| `uint8_t connected()` | None | 1 when the connection is open | - |
| `IPAddress remoteIP() const` / `uint16_t remotePort() const` | None | Peer address/port | - |
| `IPAddress localIP() const` / `uint16_t localPort() const` | None | Local address/port | - |
| `operator bool()` / `operator==` / `operator!=` | - | Connection state/comparison | - |

## Related

- [HTTP, MQTT and WebSocket API](http_mqtt_ws.md)
- [WebServer and WiFiConfigure API](webserver.md)
- [Developer Guide](../developer_guide.md)
