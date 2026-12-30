> [English](wire.md) | 中文

# Wire 示例

| 示例 | 重点 |
| --- | --- |
| `wire_master` | I2C 主机传输 |
| `wire_slave` | I2C 从机回调 |
| `wire_scan` | I2C 总线扫描 |

### wire_master

`sdk/libraries/Wire/examples/wire_master/wire_master.ino`

**用途：** 向 I2C 从机写入并读取。

**关键接口：** `Wire.begin()`、`beginTransmission()`、`printf()`、
`endTransmission(true)`、`requestFrom()`、`readBytes()`。

**现象：** 每 5 秒向地址 0x68 写入 `Hello World! N`，再读回 16 字节并打印
传输结果。

### wire_slave

`sdk/libraries/Wire/examples/wire_slave/wire_slave.ino`

**用途：** 作为地址 0x55 的 I2C 从机。

**关键接口：** `Wire.onReceive()`、`Wire.onRequest()`、
`Wire.begin((uint8_t)0x55)`。

**现象：** 打印收到的字节；主机请求数据时返回 `<N> Packets.`。

### wire_scan

`sdk/libraries/Wire/examples/wire_scan/wire_scan.ino`

**用途：** 扫描 I2C 总线上的设备。

**关键接口：** `Wire.beginTransmission(address)`、`Wire.endTransmission()`。

**现象：** 每 5 秒探测 0x01–0x7E，打印找到的设备和非 ACK 错误。

## 另见

- [示例索引](README.zh.md)
- [开发者指南](../developer_guide.zh.md)
- [文件系统与 I2C API](../api_reference/fs_wire.zh.md)
