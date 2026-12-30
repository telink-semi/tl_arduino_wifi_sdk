# HTTP, MQTT and WebSocket API

Headers: `HttpClient.h`, `MQTTClient.h`, `WebSocketClient.h`

## HttpHeaders

A small owned key/value list used for request headers and response headers.
Keys and values are copied with `new[]`.

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `HttpHeaders()` | None | None | Reserves space for five headers. |
| `void add(const char *key, const char *value)` | Header name and value | None | Copies both strings. |
| `void clear()` | None | None | Frees all entries. |
| `void reserve(size_t size)` | Expected entry count | None | Avoids reallocations. |
| `size_t size() const` | None | Number of headers | - |
| `std::pair<char*,char*>& operator[](size_t index)` / `at(size_t)` | Index | Key/value pair | No bounds checking. |

`http_response_t` and `http_content_t` are `std::vector<uint8_t>` aliases.

## HttpClient

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `HttpClient()` / `~HttpClient()` | None | None | Creates/destroys the client context. |
| `void setUserAgent(const char *userAgent)` | User-Agent string | None | Sent with later requests. |
| `void setHttpTimeout(uint32_t timeout)` | Timeout in milliseconds | None | Applies to request/response. |
| `bool get(const char *url, HttpHeaders &headers, http_response_t &response)` | Absolute URL; output headers; output body | `true` on success, `false` on failure | GET request. |
| `bool post(const char *url, HttpHeaders &headers, http_content_t &content, http_response_t &response)` | URL; headers; binary body; output body | `true` on success | POST with a byte vector. |
| `bool post(const char *url, HttpHeaders &headers, const char *content, http_response_t &response)` | URL; headers; C-string body; output body | `true` on success | POST with text/JSON. |

The response body is raw bytes; append `'\0'` before printing it as a string.

## MQTTClient

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `MQTTClient()` / `~MQTTClient()` | None | None | Creates/destroys the client. |
| `void setTimeout(uint32_t timeout_ms)` | Timeout in ms | None | Default 10000 ms. |
| `void setBufferSize(uint16_t size)` | Fixed buffer size in bytes | None | Must fit the largest MQTT packet. Default 1024. |
| `void setPublishMaxCount(uint16_t publish_max_count)` | Max in-flight publishes | None | Default 30. |
| `void setSubscribeMaxCount(uint16_t subscribe_max_count)` | Max subscriptions | None | Default 30. |
| `void setName(const char *name)` | MQTT client ID | None | Default `"Telink Arduino"`. |
| `bool connect(IPAddress ip, uint16_t port, const char *path)` | Broker IP, port, WebSocket path | `true` on success | WebSocket transport. |
| `bool connect(IPAddress ip, uint16_t port, const char *path, uint32_t timeout_ms)` | Same plus timeout | `true` on success | - |
| `bool connect(const char *host, uint16_t port, const char *path)` | Host, port, path | `true` on success | WebSocket transport. |
| `bool connect(IPAddress ip, uint16_t port)` | Broker IP/port | `true` on success | TCP transport. |
| `bool connect(IPAddress ip, uint16_t port, uint32_t timeout_ms)` | Plus timeout | `true` on success | - |
| `bool connect(const char *host, uint16_t port)` | Host/port | `true` on success | TCP transport. |
| `bool connected()` | None | `true` when the MQTT session is up | - |
| `bool stop()` | None | `true` on success | Closes the transport. |
| `bool publish(const char *topic, uint8_t *payload, size_t payload_len, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | Topic; binary payload; length; QoS | `true` when queued | - |
| `bool publish(const char *topic, const char *payload, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | Topic; C string; QoS | `true` when queued | - |
| `bool publish(const char *topic, String payload, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | Topic; String; QoS | `true` when queued | - |
| `bool subscribe(const char *topic, mqtt_subscribe_callback_func callback, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | Topic; callback `(uint8_t *payload, size_t len)`; QoS | `true` on success | Callback runs from the SDK receive path. |
| `bool unsubscribe(const char *topic, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | Topic; QoS | `true` on success | - |

`arduino_mqtt_qos_t`: `ARDUINO_MQTT_QOS0`, `ARDUINO_MQTT_QOS1`,
`ARDUINO_MQTT_QOS2`.

## WebSocketClient

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `WebSocketClient()` / `~WebSocketClient()` | None | None | Creates/destroys the client. |
| `void setBufferSize(uint32_t r_buffer_size = 1024, uint32_t w_buffer_size = 1024)` | RX/TX ring sizes | None | Call before `connect()`. |
| `void setConnectionTimeout(uint32_t milliseconds)` | Connect timeout | None | - |
| `void setReconnectTime(uint32_t seconds)` | Reconnect interval in seconds | None | SDK auto-reconnect setting. |
| `void addHeader(String key, String value)` | Extra HTTP header | None | Sent in the upgrade request. |
| `int connect(IPAddress ip, uint16_t port)` | Server IP/port, path `/` | 1 on success, 0 on failure | Default path/timeout. |
| `int connect(IPAddress ip, uint16_t port, const char *path, int32_t timeout_ms)` | IP, port, path, timeout | 1 on success, 0 on failure | - |
| `int connect(const char *host, uint16_t port)` / `connect(const char *host, uint16_t port, const char *path)` | Host, port, optional path | 1 on success, 0 on failure | Resolves the host. |
| `size_t write(uint8_t)` / `write(const uint8_t *buf, size_t size)` / `write_P(PGM_P, size_t)` / `write(Stream &)` | Data | Bytes queued | Flushes when the TX ring is full. |
| `void flush()` | None | None | Pushes queued frames. |
| `int available()` | None | Bytes in the RX ring | - |
| `int availableForWrite()` | None | Free TX bytes | - |
| `int read()` / `int read(uint8_t *buf, size_t size)` / `size_t readBytes(...)` | Optional buffer/length | Byte or bytes read | - |
| `int peek()` | None | Next byte; -1 when empty | - |
| `void clear()` | None | None | Drops unread RX data. |
| `void stop()` | None | None | Closes the connection and frees rings. |
| `uint8_t connected()` | None | 1 when connected | - |
| `operator bool()` / `operator==` / `operator!=` | - | Connection state/comparison | - |

## Related examples

[mqtt_tcp](../examples/mqtt.md#mqtt_tcp),
[mqtt_websocket](../examples/mqtt.md#mqtt_websocket),
[mqtt_websocket_audio](../examples/mqtt.md#mqtt_websocket_audio),
[websocket](../examples/websocket.md#websocket),
[http_client](../examples/http_client.md#http_client).
