# API Reference

This is the entry point of the WiFi SDK API reference. Each page documents the
public Arduino-layer classes, with a **Parameters** and **Returns** column for
every interface.

| Page | Headers | Contents |
| --- | --- | --- |
| [Core and Wi-Fi](core.md) | `Arduino.h`, `IPAddress.h`, `MacAddress.h`, `WiFiCommon.h`, `NetworkClient.h` | Arduino core support, IP/MAC address, WiFi STA/AP/Scan, TCP client |
| [HTTP, MQTT and WebSocket](http_mqtt_ws.md) | `HttpClient.h`, `MQTTClient.h`, `WebSocketClient.h` | HTTP client, MQTT (TCP/WebSocket), WebSocket client |
| [WebServer and WiFiConfigure](webserver.md) | `WebServer.h`, `WiFiConfigure.h` | HTTP server routes/helpers and AP provisioning |
| [Audio and Voice](audio_voice.md) | `HardwareAudio.h`, `OpusCommon.h`, `VoiceWakeup.h`, `StreamController.h` | PCM playback/record, Opus, wake-word FSM, tagged stream parser |
| [File System and I2C](fs_wire.md) | `FS.h`, `Wire.h` | LittleFS files/directories, I2C master and slave |

## Library matrix

| Library | Main class / object | Page |
| --- | --- | --- |
| WiFi | `WiFi`, `WiFiClient` | [Core and Wi-Fi](core.md) |
| Network | `NetworkClient` | [Core and Wi-Fi](core.md) |
| HttpClient | `HttpClient`, `HttpHeaders` | [HTTP/MQTT/WebSocket](http_mqtt_ws.md) |
| MQTT | `MQTTClient` | [HTTP/MQTT/WebSocket](http_mqtt_ws.md) |
| WebSocket | `WebSocketClient` | [HTTP/MQTT/WebSocket](http_mqtt_ws.md) |
| WebServer | `WebServer`, `WiFiConfigureClass` | [WebServer](webserver.md) |
| Audio | `HardwareAudio` (`Audio`) | [Audio and Voice](audio_voice.md) |
| Opus | `OpusClass` (`Opus`) | [Audio and Voice](audio_voice.md) |
| VoiceWakeup | `VoiceWakeupClass` (`VoiceWakeup`) | [Audio and Voice](audio_voice.md) |
| InoAssistant | `StreamController` | [Audio and Voice](audio_voice.md) |
| FS | `fs::FS` (`littleFS`), `fs::File` | [File System and I2C](fs_wire.md) |
| Wire | `TwoWire` (`Wire`) | [File System and I2C](fs_wire.md) |

## Arduino core coverage

| Area | Supported |
| --- | --- |
| Digital I/O | `pinMode`, `digitalRead`, `digitalWrite` |
| Analog I/O | `analogRead`, `analogWrite` |
| Time | `millis`, `micros`, `delay`, `delayMicroseconds` |
| Math / bits | Standard Arduino macros and functions |
| Print / Stream / String | Yes |
| Interrupts | `interrupts`, `noInterrupts` (no `attachInterrupt`) |
| Network | `IPAddress`, `MacAddress`, `WiFiClient` |
| Not available | `SPI`, `analogReadResolution`, `analogReference`, `attachInterrupt` |

## Conventions

- Each table lists **Parameters** (meaning, unit and valid range) and
  **Returns** (success, failure, busy, not ready, ...) for every entry,
  matching the Doxygen comments in the header.
- `bool` returns: `true` on success, `false` on failure or "not ready".
- `int connect()` returns: 1 success, 0 already open/failure depending on the
  class, -1 transport failure. Each page states the exact behavior.
- Byte-moving APIs return the number of bytes actually moved; they do not wait
  unless the description says so.
- Periodic work belongs in `loop()` or a `Task.createTask()` task. Long
  blocking calls are bounded by their timeout. See the
  [Developer Guide](../developer_guide.md).

## See also

- [Developer Guide](../developer_guide.md)
- [Examples](../examples/README.md)
- [README](../README.md)
