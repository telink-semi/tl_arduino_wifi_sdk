> [English](fs_wire.md) | 中文

# 文件系统与 I2C API

头文件：`FS.h`、`Wire.h`

## FS 与 File

`extern fs::FS littleFS;` 挂载 Flash `0x80180000` 处的 256 KB LittleFS 镜像。
路径为绝对路径；模式为 `FILE_READ`（`"r"`）、`FILE_WRITE`（`"w"`）、
`FILE_APPEND`（`"a"`）。

### File

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `File()` | 无 | 无效句柄 | 用 `if (file)` 判断。 |
| `bool isOpen()` / `operator bool()` | 无 | 打开返回 `true` | - |
| `size_t write(uint8_t)` / `write(const uint8_t *buf, size_t size)` | 字节或数据块 | 写入字节数；失败 0 | - |
| `int available()` / `int read()` / `int peek()` | 无 | 剩余字节/字节 0..255/字节；结束 -1 | - |
| `size_t read(uint8_t *buf, size_t size)` / `readBytes(char *, size_t)` | 缓冲和容量 | 读取字节数 | - |
| `bool seek(uint32_t pos, SeekMode mode)` | 偏移；`SeekSet`/`SeekCur`/`SeekEnd` | 成功 `true` | - |
| `bool seek(uint32_t pos)` | 绝对偏移 | 成功 `true` | - |
| `size_t position()` | 无 | 当前偏移；错误 `(size_t)-1` | - |
| `size_t size()` | 无 | 文件大小 | - |
| `bool setBufferSize(size_t)` | 请求大小 | 始终 `false` | 没有 stdio 缓冲层。 |
| `void flush()` | 无 | 无 | 刷出待写数据。 |
| `void close()` | 无 | 无 | 关闭句柄。 |
| `time_t getLastWrite()` | 无 | 秒级时间戳；错误 0 | - |
| `const char *path()` / `const char *name()` | 无 | 完整路径/文件名 | - |
| `bool isDirectory()` | 无 | 目录返回 `true` | - |
| `bool seekDir(long position)` | 迭代位置 | 成功 `true` | - |
| `File openNextFile(const char *mode = FILE_READ)` | 打开模式 | 下一个句柄；结束时无效 | - |
| `String getNextFileName()` | 无 | 下一个路径；结束时为空 | - |
| `String getNextFileName(bool *isDir)` | 输出类型标志 | 下一个路径 | - |
| `void rewindDirectory()` | 无 | 无 | 重置目录迭代器。 |

### FS

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `File open(const char *path, const char *mode = FILE_READ, bool create = false)` | 路径；模式；创建标志 | 文件句柄；失败无效 | 有 `String` 重载。 |
| `bool exists(const char *path)` | 路径 | 存在返回 `true` | 文件或目录。 |
| `bool remove(const char *path)` | 路径 | 成功 `true` | - |
| `bool rename(const char *from, const char *to)` | 旧/新路径 | 成功 `true` | - |
| `bool mkdir(const char *path)` | 路径 | 成功 `true` | - |
| `bool rmdir(const char *path)` | 路径 | 成功 `true` | 目录必须为空。 |
| `const char *mountpoint()` | 无 | `"/"` | - |

## TwoWire（Wire）

`extern TwoWire Wire;` 支持主机和从机模式。`begin()` 启动主机；
`begin(address)` 以指定 7 位地址启动从机。

| 方法 | 参数 | 返回值 | 说明 |
| --- | --- | --- | --- |
| `TwoWire(uint8_t index = 0)` | I2C 实例下标 | 无 | - |
| `void begin()` | 无 | 无 | 主机模式。 |
| `void begin(uint8_t address)` / `begin(int address)` | 7 位从机地址 | 无 | 从机模式。 |
| `void end()` | 无 | 无 | 停止总线。 |
| `void setClock(uint32_t hz)` | 总线时钟 Hz | 无 | 常用 100 kHz/400 kHz。 |
| `void setWireTimeout(uint32_t timeout = 25000, bool reset_with_timeout = false)` | 超时微秒；复位标志 | 无 | 超时处理。 |
| `bool getWireTimeoutFlag()` | 无 | 上次传输超时返回 `true` | - |
| `void clearWireTimeoutFlag()` | 无 | 无 | 清除标志。 |
| `void beginTransmission(uint8_t address)` / `beginTransmission(int)` | 7 位地址 | 无 | 启动主机写。 |
| `uint8_t endTransmission(void)` / `endTransmission(uint8_t sendStop)` | 停止标志 | 0 成功、1 启动失败、2 NACK、3 部分发送、4 其他 | 当前端口忽略 `sendStop`。 |
| `uint8_t requestFrom(uint8_t address, uint8_t quantity)` | 地址；字节数 | 读取字节数；失败 0 | 主机读。 |
| `uint8_t requestFrom(uint8_t address, uint8_t quantity, uint8_t sendStop)` | 加停止标志 | 读取字节数 | - |
| `uint8_t requestFrom(uint8_t address, uint8_t quantity, uint32_t iaddress, uint8_t isize, uint8_t sendStop)` | 内部地址模式 | 读取字节数 | 寄存器式读取。 |
| `uint8_t requestFrom(int address, int quantity)` / `(int, int, int)` | 整数重载 | 读取字节数 | - |
| `size_t write(uint8_t)` / `write(const uint8_t *, size_t)` | 数据 | 入队字节数 | 从机请求回调中也使用。 |
| `int available()` / `int read()` / `int peek()` | 无 | 字节数/字节；空 -1 | - |
| `void flush()` | 无 | 无 | 丢弃待发 TX 数据。 |
| `void onReceive(onReceiveCallBackFunc)` | `void (*)(int len)` | 无 | 从机接收回调。 |
| `void onRequest(onRequestCallBackFunc)` | `void (*)(void)` | 无 | 从机请求回调；用 `Wire.write()` 写响应。 |

### 主机示例

```cpp
Wire.begin();
Wire.beginTransmission(0x68);
Wire.write(0x0F);
if (Wire.endTransmission(false) == 0) {
  if (Wire.requestFrom(0x68, (uint8_t)1) == 1) {
    uint8_t id = Wire.read();
  }
}
```

### 从机示例

```cpp
void onRequest() { Wire.print("ok"); }
void onReceive(int len) { while (Wire.available()) Serial.write(Wire.read()); }

void setup() {
  Wire.onReceive(onReceive);
  Wire.onRequest(onRequest);
  Wire.begin((uint8_t)0x55);
}
```

## 相关示例

[fs](../examples/fs.zh.md#fs)、
[wire_master](../examples/wire.zh.md#wire_master)、
[wire_slave](../examples/wire.zh.md#wire_slave)、
[wire_scan](../examples/wire.zh.md#wire_scan)、
[文件系统实验](../examples/fs.zh.md#文件系统实验)。
