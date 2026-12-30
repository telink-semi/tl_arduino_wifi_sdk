# Wire Examples

| Example | Focus |
| --- | --- |
| `wire_master` | I2C master transfer |
| `wire_slave` | I2C slave with callbacks |
| `wire_scan` | I2C bus scan |

### wire_master

`sdk/libraries/Wire/examples/wire_master/wire_master.ino`

**Purpose:** write to and read from an I2C slave.

**Key APIs:** `Wire.begin()`, `beginTransmission()`, `printf()`,
`endTransmission(true)`, `requestFrom()`, `readBytes()`.

**Behavior:** every 5 seconds the board writes `Hello World! N` to address 0x68
and reads 16 bytes back, printing the transfer results.

### wire_slave

`sdk/libraries/Wire/examples/wire_slave/wire_slave.ino`

**Purpose:** act as an I2C slave at address 0x55.

**Key APIs:** `Wire.onReceive()`, `Wire.onRequest()`,
`Wire.begin((uint8_t)0x55)`.

**Behavior:** received bytes are printed; when the master requests data the
sketch returns `<N> Packets.`.

### wire_scan

`sdk/libraries/Wire/examples/wire_scan/wire_scan.ino`

**Purpose:** scan the I2C bus for devices.

**Key APIs:** `Wire.beginTransmission(address)`, `Wire.endTransmission()`.

**Behavior:** every 5 seconds the sketch probes addresses 0x01–0x7E and prints
found devices and non-ACK errors.

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [File System and I2C API](../api_reference/fs_wire.md)
