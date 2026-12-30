> [English](http_mqtt_ws.md) | 中文

# HTTP、MQTT 与 WebSocket API

头文件：`HttpClient.h`、`MQTTClient.h`、`WebSocketClient.h`

## HttpHeaders

用于请求头和响应头的小型键值列表，键和值都通过 `new[]` 复制。

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `HttpHeaders()` | 无 | 无 | 预留 5 个条目的空间。 |
| `void add(const char *key, const char *value)` | 头名称和值 | 无 | 复制两个字符串。 |
| `void clear()` | 无 | 无 | 释放所有条目。 |
| `void reserve(size_t size)` | 预计条目数 | 无 | 避免反复扩容。 |
| `size_t size() const` | 无 | 头数量 | - |
| `std::pair<char*,char*>& operator[](size_t index)` / `at(size_t)` | 下标 | 键值对 | 不做越界检查。 |

`http_response_t` 和 `http_content_t` 是 `std::vector<uint8_t>` 的别名。

## HttpClient

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `HttpClient()` / `~HttpClient()` | 无 | 无 | 创建/销毁客户端上下文。 |
| `void setUserAgent(const char *userAgent)` | User-Agent 字符串 | 无 | 后续请求使用。 |
| `void setHttpTimeout(uint32_t timeout)` | 超时毫秒 | 无 | 作用于请求/响应。 |
| `bool get(const char *url, HttpHeaders &headers, http_response_t &response)` | 完整 URL；输出头；输出体 | 成功 `true`，失败 `false` | GET 请求。 |
| `bool post(const char *url, HttpHeaders &headers, http_content_t &content, http_response_t &response)` | URL；头；二进制体；输出体 | 成功 `true` | 字节向量 POST。 |
| `bool post(const char *url, HttpHeaders &headers, const char *content, http_response_t &response)` | URL；头；C 字符串体；输出体 | 成功 `true` | 文本/JSON POST。 |

响应体是原始字节；按字符串打印前先追加 `'\0'`。

## MQTTClient

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `MQTTClient()` / `~MQTTClient()` | 无 | 无 | 创建/销毁客户端。 |
| `void setTimeout(uint32_t timeout_ms)` | 超时毫秒 | 无 | 默认 10000 ms。 |
| `void setBufferSize(uint16_t size)` | 固定缓冲字节数 | 无 | 必须容纳最大 MQTT 报文，默认 1024。 |
| `void setPublishMaxCount(uint16_t publish_max_count)` | 最大在途发布数 | 无 | 默认 30。 |
| `void setSubscribeMaxCount(uint16_t subscribe_max_count)` | 最大订阅数 | 无 | 默认 30。 |
| `void setName(const char *name)` | MQTT 客户端 ID | 无 | 默认 `"Telink Arduino"`。 |
| `bool connect(IPAddress ip, uint16_t port, const char *path)` | Broker IP、端口、WebSocket 路径 | 成功 `true` | WebSocket 传输。 |
| `bool connect(IPAddress ip, uint16_t port, const char *path, uint32_t timeout_ms)` | 同上加超时 | 成功 `true` | - |
| `bool connect(const char *host, uint16_t port, const char *path)` | 主机、端口、路径 | 成功 `true` | WebSocket 传输。 |
| `bool connect(IPAddress ip, uint16_t port)` | Broker IP/端口 | 成功 `true` | TCP 传输。 |
| `bool connect(IPAddress ip, uint16_t port, uint32_t timeout_ms)` | 加超时 | 成功 `true` | - |
| `bool connect(const char *host, uint16_t port)` | 主机/端口 | 成功 `true` | TCP 传输。 |
| `bool connected()` | 无 | MQTT 会话建立返回 `true` | - |
| `bool stop()` | 无 | 成功 `true` | 关闭传输。 |
| `bool publish(const char *topic, uint8_t *payload, size_t payload_len, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | 主题；二进制负载；长度；QoS | 入队成功 `true` | - |
| `bool publish(const char *topic, const char *payload, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | 主题；C 字符串；QoS | 入队成功 `true` | - |
| `bool publish(const char *topic, String payload, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | 主题；String；QoS | 入队成功 `true` | - |
| `bool subscribe(const char *topic, mqtt_subscribe_callback_func callback, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | 主题；回调 `(uint8_t *payload, size_t len)`；QoS | 成功 `true` | 回调在 SDK 接收路径中执行。 |
| `bool unsubscribe(const char *topic, arduino_mqtt_qos_t qos = ARDUINO_MQTT_QOS0)` | 主题；QoS | 成功 `true` | - |

`arduino_mqtt_qos_t`：`ARDUINO_MQTT_QOS0`、`ARDUINO_MQTT_QOS1`、
`ARDUINO_MQTT_QOS2`。

## WebSocketClient

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `WebSocketClient()` / `~WebSocketClient()` | 无 | 无 | 创建/销毁客户端。 |
| `void setBufferSize(uint32_t r_buffer_size = 1024, uint32_t w_buffer_size = 1024)` | RX/TX 环形缓冲大小 | 无 | 在 `connect()` 前调用。 |
| `void setConnectionTimeout(uint32_t milliseconds)` | 连接超时 | 无 | - |
| `void setReconnectTime(uint32_t seconds)` | 重连间隔（秒） | 无 | SDK 自动重连设置。 |
| `void addHeader(String key, String value)` | 额外 HTTP 头 | 无 | 随升级请求发送。 |
| `int connect(IPAddress ip, uint16_t port)` | 服务器 IP/端口，路径 `/` | 成功 1，失败 0 | 默认路径/超时。 |
| `int connect(IPAddress ip, uint16_t port, const char *path, int32_t timeout_ms)` | IP、端口、路径、超时 | 成功 1，失败 0 | - |
| `int connect(const char *host, uint16_t port)` / `connect(const char *host, uint16_t port, const char *path)` | 主机、端口、可选路径 | 成功 1，失败 0 | 会解析主机名。 |
| `size_t write(uint8_t)` / `write(const uint8_t *buf, size_t size)` / `write_P(PGM_P, size_t)` / `write(Stream &)` | 数据 | 入队字节数 | TX 缓冲满时自动 flush。 |
| `void flush()` | 无 | 无 | 推送已入队帧。 |
| `int available()` | 无 | RX 缓冲可读字节数 | - |
| `int availableForWrite()` | 无 | TX 空闲字节数 | - |
| `int read()` / `int read(uint8_t *buf, size_t size)` / `size_t readBytes(...)` | 可选缓冲/长度 | 读到的字节 | - |
| `int peek()` | 无 | 下一字节；空时 -1 | - |
| `void clear()` | 无 | 无 | 丢弃未读 RX 数据。 |
| `void stop()` | 无 | 无 | 关闭连接并释放缓冲。 |
| `uint8_t connected()` | 无 | 连接返回 1 | - |
| `operator bool()` / `operator==` / `operator!=` | - | 连接状态/比较 | - |

## 相关示例

[mqtt_tcp](../examples/mqtt.zh.md#mqtt_tcp)、
[mqtt_websocket](../examples/mqtt.zh.md#mqtt_websocket)、
[mqtt_websocket_audio](../examples/mqtt.zh.md#mqtt_websocket_audio)、
[websocket](../examples/websocket.zh.md#websocket)、
[http_client](../examples/http_client.zh.md#http_client)。
