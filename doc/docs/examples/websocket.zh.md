> [English](websocket.md) | 中文

# WebSocket 示例

| 示例 | 重点 |
| --- | --- |
| `websocket` | WebSocket 客户端 |

### websocket

`sdk/libraries/WebSocket/examples/websocket/websocket.ino`

**用途：** 连接 WebSocket 回显服务器并交换文本。

**关键接口：** `WiFi.begin()`、`WebSocketClient::connect(host, port)`、
`client.println()`、`client.flush()`、`client.readString()`。

**准备：** 把 `SERVER_IP_ADDR`/`SERVER_PORT` 指向支持文本回显的 WebSocket
服务器。

**现象：** Wi-Fi 连接后发送 100 行 `hello worldN`，flush 后打印回显数据并
关闭客户端。

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [HTTP、MQTT 与 WebSocket API](../api_reference/http_mqtt_ws.zh.md)
