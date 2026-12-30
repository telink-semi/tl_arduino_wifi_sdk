> [English](webserver.md) | 中文

# WebServer 与 WiFiConfigure API

头文件：`WebServer.h`、`WiFiConfigure.h`

## WebServer

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `WebServer()` / `~WebServer()` | 无 | 无 | 创建/销毁服务器上下文。 |
| `bool start(uint16_t port)` | 监听端口（如 80） | 成功 `true`，失败 `false` | 启动前注册路由。 |
| `bool get(const char *url, http_server_handler_func handler)` | 路径和处理函数 | 注册成功 `true` | 处理函数签名 `int handler(void *ctx)`。 |
| `bool post(const char *url, http_server_handler_func handler)` | 路径和处理函数 | 注册成功 `true` | - |
| `bool stop(void)` | 无 | 成功 `true` | 停止监听。 |

### 请求接口

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `static String getRequestHeader(void *ctx, const char *key)` | 请求上下文；头名称 | 头值，不存在时为空 | 有 `String` 重载。 |
| `static String getRequsetQueryInURL(void *ctx, const char *key)` | 上下文；查询键 | 查询值，不存在时为空 | 名称保留 SDK 拼写。 |
| `static size_t getRequestContentSize(void *ctx)` | 上下文 | 请求体字节数 | - |
| `static int recv(void *ctx, void *buf, size_t buf_size)` | 上下文；目标缓冲；容量 | 收到的字节数；错误/超时为负 | - |
| `static String recvAll(void *ctx, uint32_t timeout_ms = 3000)` | 上下文；超时毫秒 | 完整请求体，错误时为空 | 最多阻塞到超时。 |

### 响应接口

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `static bool setResponseHeader(void *ctx, const char *key, const char *value)` | 上下文；名称；值 | 成功 `true` | 必须在 `send()` 前调用。 |
| `static bool send(void *ctx, void *data, size_t data_size)` | 上下文；数据；长度 | 成功 `true` | 也支持 `const char *`/`String`。 |
| `static bool sendChunk(void *ctx, void *data, size_t data_size)` | 上下文；分块；长度 | 成功 `true` | 分块传输。 |
| `static bool sendError(void *ctx, http_error_code_t error, const char *msg)` | 上下文；错误码；消息 | 成功 `true` | - |
| `static bool sendRedirect(void *ctx, const char *path)` | 上下文；目标路径 | 成功 `true` | 302 风格重定向。 |

### HTTP 错误码

`http_error_code_t`：`HTTP_ERR_500_INTERNAL_SERVER_ERROR`、
`HTTP_ERR_501_METHOD_NOT_IMPLEMENTED`、`HTTP_ERR_505_VERSION_NOT_SUPPORTED`、
`HTTP_ERR_400_BAD_REQUEST`、`HTTP_ERR_401_UNAUTHORIZED`、
`HTTP_ERR_403_FORBIDDEN`、`HTTP_ERR_404_NOT_FOUND`、
`HTTP_ERR_405_METHOD_NOT_ALLOWED`、`HTTP_ERR_408_REQ_TIMEOUT`、
`HTTP_ERR_411_LENGTH_REQUIRED`、`HTTP_ERR_414_URI_TOO_LONG`、
`HTTP_ERR_431_REQ_HDR_FIELDS_TOO_LARGE`。

### 处理函数示例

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

处理函数的返回值保留，返回 0。

## WiFiConfigureClass

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `WiFiConfigureClass(const char *ssid = "Arduino-WiFi", const char *passwd = "12345678", IPAddress ip = "192.168.200.1", uint16_t port = 80)` | AP SSID/密码、AP IP、HTTP 端口 | 无 | 创建配网服务器。 |
| `void run(uint8_t manualKey = 0xff)` | 手动按键 GPIO，`0xff` 表示仅自动 | 无 | 有有效配置且按键未按下时以 STA 连接；否则启动 AP 配网，保存 `/config.json`，重启后连接。 |
| `static int root_handler(void *ctx)` | 上下文 | 0 | 重定向到 `/index.html`。 |
| `static int index_handler(void *ctx)` | 上下文 | 0 | 返回内置配置页面。 |
| `static int scan_handler(void *ctx)` | 上下文 | 0 | 返回扫描到的网络列表。 |
| `static int save_handler(void *ctx)` | 上下文 | 0 | 把提交的凭据保存到 LittleFS。 |

该类依赖 `WebServer` 和 `FS`；需要烧录包含 `index.html` 的 LittleFS 镜像，
否则页面无法打开（见文件系统实验）。

## 相关示例

[WebServer](../examples/webserver.zh.md#webserver)、
[wifi_configuration](../examples/webserver.zh.md#wifi_configuration)、
[car](../examples/webserver.zh.md#car)、
[WiFi 配网实验](../examples/webserver.zh.md#wifi-配网实验)。
