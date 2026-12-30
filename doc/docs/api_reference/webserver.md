# WebServer and WiFiConfigure API

Headers: `WebServer.h`, `WiFiConfigure.h`

## WebServer

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `WebServer()` / `~WebServer()` | None | None | Creates/destroys the server context. |
| `bool start(uint16_t port)` | Listen port (for example 80) | `true` on success; `false` on failure | Register routes before starting. |
| `bool get(const char *url, http_server_handler_func handler)` | Path and handler | `true` when registered | Handler signature `int handler(void *ctx)`. |
| `bool post(const char *url, http_server_handler_func handler)` | Path and handler | `true` when registered | - |
| `bool stop(void)` | None | `true` on success | Stops listening. |

### Request helpers

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `static String getRequestHeader(void *ctx, const char *key)` | Request context; header name | Header value, empty when absent | `String` overload exists. |
| `static String getRequsetQueryInURL(void *ctx, const char *key)` | Context; query key | Query value, empty when absent | Name keeps the SDK spelling. |
| `static size_t getRequestContentSize(void *ctx)` | Context | Body size in bytes | - |
| `static int recv(void *ctx, void *buf, size_t buf_size)` | Context; destination; capacity | Bytes received; negative on error/timeout | - |
| `static String recvAll(void *ctx, uint32_t timeout_ms = 3000)` | Context; timeout in ms | Full body, empty on error | Blocks up to the timeout. |

### Response helpers

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `static bool setResponseHeader(void *ctx, const char *key, const char *value)` | Context; name; value | `true` on success | Must be called before `send()`. |
| `static bool send(void *ctx, void *data, size_t data_size)` | Context; data; length | `true` on success | Also accepts `const char *`/`String`. |
| `static bool sendChunk(void *ctx, void *data, size_t data_size)` | Context; chunk; length | `true` on success | Chunked transfer. |
| `static bool sendError(void *ctx, http_error_code_t error, const char *msg)` | Context; error code; message | `true` on success | - |
| `static bool sendRedirect(void *ctx, const char *path)` | Context; target path | `true` on success | 302-style redirect. |

### HTTP error codes

`http_error_code_t`: `HTTP_ERR_500_INTERNAL_SERVER_ERROR`,
`HTTP_ERR_501_METHOD_NOT_IMPLEMENTED`, `HTTP_ERR_505_VERSION_NOT_SUPPORTED`,
`HTTP_ERR_400_BAD_REQUEST`, `HTTP_ERR_401_UNAUTHORIZED`,
`HTTP_ERR_403_FORBIDDEN`, `HTTP_ERR_404_NOT_FOUND`,
`HTTP_ERR_405_METHOD_NOT_ALLOWED`, `HTTP_ERR_408_REQ_TIMEOUT`,
`HTTP_ERR_411_LENGTH_REQUIRED`, `HTTP_ERR_414_URI_TOO_LONG`,
`HTTP_ERR_431_REQ_HDR_FIELDS_TOO_LARGE`.

### Handler example

```cpp
WebServer ws;

int root_handler(void *ctx) {
  WebServer::sendRedirect(ctx, "/index.html");
  return 0;
}

int echo_handler(void *ctx) {
  String body = WebServer::recvAll(ctx, 5000);
  WebServer::send(ctx, body);
  return 0;
}

void setup() {
  WiFi.softAPConfig("192.168.200.1", "192.168.200.1", "255.255.255.0");
  WiFi.softAP("Arduino-WiFi", "12345678");
  ws.get("/", root_handler);
  ws.post("/echo", echo_handler);
  ws.start(80);
}
```

The handler return value is reserved; return 0.

## WiFiConfigureClass

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `WiFiConfigureClass(const char *ssid = "Arduino-WiFi", const char *passwd = "12345678", IPAddress ip = "192.168.200.1", uint16_t port = 80)` | AP SSID/password, AP IP, HTTP port | None | Creates the provisioning server. |
| `void run(uint8_t manualKey = 0xff)` | Manual key GPIO, or `0xff` for automatic only | None | If a saved configuration exists and the key is not pressed, connects as STA; otherwise starts AP provisioning, saves `/config.json`, restarts and connects. |
| `static int root_handler(void *ctx)` | Context | 0 | Redirects to `/index.html`. |
| `static int index_handler(void *ctx)` | Context | 0 | Serves the embedded configuration page. |
| `static int scan_handler(void *ctx)` | Context | 0 | Returns the scanned network list. |
| `static int save_handler(void *ctx)` | Context | 0 | Saves the submitted credentials to LittleFS. |

The class depends on `WebServer` and `FS`; flash a LittleFS image containing
`index.html` (see the FS experiment) or the page cannot be served.

## Related examples

[WebServer](../examples/webserver.md#webserver),
[wifi_configuration](../examples/webserver.md#wifi_configuration),
[car](../examples/webserver.md#car),
[WiFi Configuration Experiment](../examples/webserver.md#wifi-configuration-experiment).
