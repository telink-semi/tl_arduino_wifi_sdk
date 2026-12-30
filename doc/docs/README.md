# tl_arduino_wifi_sdk Documentation

Documentation for the Telink `tl_arduino_wifi_sdk` Arduino platform package.
The package targets the AIOT-DK2 board:

| Board | Chip | Arduino board ID |
| --- | --- | --- |
| AIOT-DK2 | W91 / TLSR9118 | `AIOT_DK2` |

The SDK is a normal Arduino platform package: it is installed into the Arduino
IDE / `arduino-cli` as `telink_wifi`, and sketches use the standard
`setup()` / `loop()` model plus the libraries described here.

## Documentation map

| Document | What it covers |
| --- | --- |
| [Developer Guide](developer_guide.md) | How the SDK is organized and how to use it: package layout, programming model, Wi-Fi lifecycle, network clients, MQTT/WebSocket/WebServer, audio and voice, file system, memory and flash layout, build and upload, troubleshooting. |
| [Examples](examples/README.md) | Walkthrough of every example shipped in `sdk/libraries/*/examples`, grouped by library. |
| [API Reference](api_reference/README.md) | Public Arduino-layer interfaces: core functions, Wi-Fi, audio and voice, file system and I2C, HTTP/MQTT/WebSocket and WebServer. |

## Where the code lives

```
sdk/cores/arduino                 Arduino core (Arduino.h, Print, Stream, WString, Serial, ...)
sdk/cores/arduino/ports           Port layer (port_*), Telink WiFi SDK and FreeRTOS
sdk/libraries                     WiFi, Network, HttpClient, MQTT, WebServer, WebSocket, FS, Audio, Opus, VoiceWakeup, InoAssistant, Wire, MCP, Lua
sdk/variants/w91                  AIOT-DK2 pin map
doc/docs                          This documentation
doc/release_note                  Release notes
```

## Related documents

- `README.md` at the repository root: CI/CD usage and license of the SDK
  repository itself.
- `test/README.md`: building with the local Makefile instead of the Arduino IDE.
- `doc/release_note/tl_arduino_wifi_sdk_Release_Note.md`: features and changes
  per release.
