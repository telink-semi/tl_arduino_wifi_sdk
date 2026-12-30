# WebSocket Examples

| Example | Focus |
| --- | --- |
| `websocket` | WebSocket client |

### websocket

`sdk/libraries/WebSocket/examples/websocket/websocket.ino`

**Purpose:** connect to a WebSocket echo server and exchange text.

**Key APIs:** `WiFi.begin()`, `WebSocketClient::connect(host, port)`,
`client.println()`, `client.flush()`, `client.readString()`.

**Setup:** set `SERVER_IP_ADDR`/`SERVER_PORT` to a WebSocket server that echoes
text.

**Behavior:** after Wi-Fi connects, the sketch sends 100 `hello worldN` lines,
flushes, prints the echoed data and stops the client.

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [HTTP, MQTT and WebSocket API](../api_reference/http_mqtt_ws.md)
