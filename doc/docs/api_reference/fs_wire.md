# File System and I2C API

Headers: `FS.h`, `Wire.h`

## FS and File

`extern fs::FS littleFS;` mounts the 256 KB LittleFS image at flash
`0x80180000`. Paths are absolute; modes are `FILE_READ` (`"r"`), `FILE_WRITE`
(`"w"`) and `FILE_APPEND` (`"a"`).

### File

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `File()` | None | Invalid handle | Test with `if (file)`. |
| `bool isOpen()` / `operator bool()` | None | `true` when open | - |
| `size_t write(uint8_t)` / `write(const uint8_t *buf, size_t size)` | Byte or block | Bytes written; 0 on failure | - |
| `int available()` / `int read()` / `int peek()` | None | Bytes left / byte 0..255 / byte; -1 at end | - |
| `size_t read(uint8_t *buf, size_t size)` / `readBytes(char *, size_t)` | Buffer and capacity | Bytes read | - |
| `bool seek(uint32_t pos, SeekMode mode)` | Offset; `SeekSet`/`SeekCur`/`SeekEnd` | `true` on success | - |
| `bool seek(uint32_t pos)` | Absolute offset | `true` on success | - |
| `size_t position()` | None | Current offset; `(size_t)-1` on error | - |
| `size_t size()` | None | File size | - |
| `bool setBufferSize(size_t)` | Requested size | Always `false` | No stdio buffer layer. |
| `void flush()` | None | None | Flushes pending data. |
| `void close()` | None | None | Closes the handle. |
| `time_t getLastWrite()` | None | Seconds since epoch; 0 on error | - |
| `const char *path()` / `const char *name()` | None | Full path / file name | - |
| `bool isDirectory()` | None | `true` for a folder | - |
| `bool seekDir(long position)` | Iterator position | `true` on success | - |
| `File openNextFile(const char *mode = FILE_READ)` | Open mode | Next handle; invalid at the end | - |
| `String getNextFileName()` | None | Next path; empty at the end | - |
| `String getNextFileName(bool *isDir)` | Output type flag | Next path | - |
| `void rewindDirectory()` | None | None | Restarts the iterator. |

### FS

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `File open(const char *path, const char *mode = FILE_READ, bool create = false)` | Path; mode; create flag | File handle; invalid on failure | `String` overload exists. |
| `bool exists(const char *path)` | Path | `true` when it exists | File or folder. |
| `bool remove(const char *path)` | Path | `true` on success | - |
| `bool rename(const char *from, const char *to)` | Old/new path | `true` on success | - |
| `bool mkdir(const char *path)` | Path | `true` on success | - |
| `bool rmdir(const char *path)` | Path | `true` on success | Folder must be empty. |
| `const char *mountpoint()` | None | `"/"` | - |

## TwoWire (Wire)

`extern TwoWire Wire;` supports both master and slave mode. `begin()` starts a
master; `begin(address)` starts a slave at the given 7-bit address.

| Method | Parameters | Returns | Notes |
| --- | --- | --- | --- |
| `TwoWire(uint8_t index = 0)` | I2C instance index | None | - |
| `void begin()` | None | None | Master mode. |
| `void begin(uint8_t address)` / `begin(int address)` | 7-bit slave address | None | Slave mode. |
| `void end()` | None | None | Stops the bus. |
| `void setClock(uint32_t hz)` | Bus clock in Hz | None | 100 kHz/400 kHz typical. |
| `void setWireTimeout(uint32_t timeout = 25000, bool reset_with_timeout = false)` | Timeout in microseconds; reset flag | None | Timeout handling. |
| `bool getWireTimeoutFlag()` | None | `true` when the last transfer timed out | - |
| `void clearWireTimeoutFlag()` | None | None | Clears the flag. |
| `void beginTransmission(uint8_t address)` / `beginTransmission(int)` | 7-bit address | None | Starts a master write. |
| `uint8_t endTransmission(void)` / `endTransmission(uint8_t sendStop)` | Stop flag | 0 success, 1 start failure, 2 NACK, 3 partial, 4 other | `sendStop` is currently ignored by the port. |
| `uint8_t requestFrom(uint8_t address, uint8_t quantity)` | Address; byte count | Bytes read; 0 on failure | Master read. |
| `uint8_t requestFrom(uint8_t address, uint8_t quantity, uint8_t sendStop)` | Plus stop flag | Bytes read | - |
| `uint8_t requestFrom(uint8_t address, uint8_t quantity, uint32_t iaddress, uint8_t isize, uint8_t sendStop)` | Internal address mode | Bytes read | Register-style read. |
| `uint8_t requestFrom(int address, int quantity)` / `(int, int, int)` | Integer overloads | Bytes read | - |
| `size_t write(uint8_t)` / `write(const uint8_t *, size_t)` | Data | Bytes queued | Also used in slave request callbacks. |
| `int available()` / `int read()` / `int peek()` | None | Bytes/byte; -1 when empty | - |
| `void flush()` | None | None | Drops pending TX data. |
| `void onReceive(onReceiveCallBackFunc)` | `void (*)(int len)` | None | Slave receive callback. |
| `void onRequest(onRequestCallBackFunc)` | `void (*)(void)` | None | Slave request callback; write the response with `Wire.write()`. |

### Master example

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

### Slave example

```cpp
void onRequest() { Wire.print("ok"); }
void onReceive(int len) { while (Wire.available()) Serial.write(Wire.read()); }

void setup() {
  Wire.onReceive(onReceive);
  Wire.onRequest(onRequest);
  Wire.begin((uint8_t)0x55);
}
```

## Related examples

[fs](../examples/fs.md#fs),
[wire_master](../examples/wire.md#wire_master),
[wire_slave](../examples/wire.md#wire_slave),
[wire_scan](../examples/wire.md#wire_scan),
[File System Experiment](../examples/fs.md#file-system-experiment).
