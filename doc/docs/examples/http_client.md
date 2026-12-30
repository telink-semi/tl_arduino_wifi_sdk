# HTTP Client Examples

| Example | Focus |
| --- | --- |
| `http_client` | HTTP GET/POST |

### http_client

`sdk/libraries/HttpClient/examples/http_client/http_client.ino`

**Purpose:** perform HTTP GET and POST requests after provisioning.

**Key APIs:** `WiFiConfigureClass::run()`, `HttpHeaders`, `http_response_t`,
`HttpClient::get()`, `HttpClient::post()`.

**Setup:** set `HTTP_SERVER_IP`/`HTTP_SERVER_PORT` to a PC running an HTTP
server with `/get` and `/post` endpoints.

**Behavior:** after Wi-Fi is configured, the sketch prints the response headers
and body for both requests, then logs heap usage every 20 seconds.

**Notes:** `http_response_t` is a `std::vector<uint8_t>`; append `'\0'` before
printing it as a string. `headers.reserve(n)` and `response.reserve(n)` reduce
allocations.

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [HTTP, MQTT and WebSocket API](../api_reference/http_mqtt_ws.md)
