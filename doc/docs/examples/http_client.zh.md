> [English](http_client.md) | 中文

# HTTP 客户端示例

| 示例 | 重点 |
| --- | --- |
| `http_client` | HTTP GET/POST |

### http_client

`sdk/libraries/HttpClient/examples/http_client/http_client.ino`

**用途：** 配网后执行 HTTP GET 和 POST。

**关键接口：** `WiFiConfigureClass::run()`、`HttpHeaders`、
`http_response_t`、`HttpClient::get()`、`HttpClient::post()`。

**准备：** 把 `HTTP_SERVER_IP`/`HTTP_SERVER_PORT` 指向 PC 上提供 `/get` 和
`/post` 的 HTTP 服务。

**现象：** Wi-Fi 配置完成后打印两次请求的响应头和响应体，之后每 20 秒
打印堆使用情况。

**说明：** `http_response_t` 是 `std::vector<uint8_t>`，按字符串打印前先追加
`'\0'`。用 `headers.reserve(n)`、`response.reserve(n)` 减少分配。

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [HTTP、MQTT 与 WebSocket API](../api_reference/http_mqtt_ws.zh.md)
