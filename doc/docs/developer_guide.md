# Developer Guide

This guide explains how to **use** the Telink Arduino WiFi SDK. It assumes that
the toolchain, the Arduino platform package and the board are already working.

Use this guide when you want to:

- understand how the Arduino WiFi layer is built on top of the Telink WiFi SDK,
- structure a sketch that uses Wi-Fi, TCP, HTTP, MQTT, WebSocket or WebServer,
- add audio, Opus, voice wake-up or a small stream protocol,
- build and flash a sketch,
- diagnose memory, task, buffer and provisioning problems.

## 1. Package layout

```
sdk/cores/arduino                 Arduino core (Arduino.h, Print/Stream, String,
                                  IPAddress, MacAddress, Serial, RingBuffer, ...)
sdk/cores/arduino/ports           Port layer + Telink WiFi SDK and FreeRTOS
sdk/libraries                     WiFi, Network, HttpClient, MQTT, WebServer,
                                  WebSocket, FS, Audio, Opus, VoiceWakeup,
                                  InoAssistant, Wire
sdk/variants/w91                  AIOT_DK2 pin map
sdk/boards.txt, sdk/platform.txt  Arduino platform definition
doc/docs                          This documentation
```

The Arduino core runs on top of **FreeRTOS**. `port_main.c` creates:

- an `arduino_task` that calls `setup()` once and then `loop()` forever,
- a `background_task` that runs the SDK background handlers,
- additional tasks created with `Task.createTask(...)`.

This is different from a bare-metal Arduino core: Wi-Fi, TCP and audio work in
their own SDK tasks, and the sketch task must use the FreeRTOS-friendly APIs
described below.

## 2. Programming model

### Tasks and the main loop

`setup()` and `loop()` run in the Arduino task. Keep `loop()` short and let
the SDK tasks run:

```cpp
void setup() {
  WiFi.begin("ssid", "password");
  if (WiFi.waitForConnectResult(5000) != WL_CONNECTED) {
    log_e("WiFi connect failed");
  }
}

void loop() {
  // Do periodic work here; delay()/yield() let other tasks run.
  delay(10);
}
```

Rules:

- A long `while` loop inside `loop()` does not stop the SDK tasks, but it does
  stop the rest of your application. Prefer a timer/state machine.
- `delay()` calls `yield()` in this port, so it lets the Wi-Fi and audio tasks
  run. It is still a blocking wait and should be short in normal operation.
- Use `millis()` deltas for periodic work; the counter is 32 bit.
- A blocking SDK call (`WiFi.waitForConnectResult`, `Audio.playSync`, MQTT
  connect with a timeout, ...) is bounded by its timeout. Call it from
  `setup()` or from a dedicated task, not from a time-critical loop.

### Creating tasks

```cpp
Task.createTask([](void *para) {
  for (;;) {
    // background work
    delay(10);
  }
}, NULL, true, 4096);
```

`newTask = false` registers a background handler that runs on every Arduino
loop pass; `newTask = true` creates a real FreeRTOS task with its own stack.
Use a task for work that must not be delayed by a blocking sketch operation.
Protect shared data with `Task.createMutex()` and the lock/unlock helpers.

### Logging

```cpp
logSystemInit(115200, LOG_LEVEL_INFO);   // UART log backend
log_i("heap %u", (unsigned)System.heapSize());
log_e("connect failed");
```

`log_print()` is not filtered by level; `log_e/w/i/d` are. In examples that
own the console for a protocol, lower the level with `utilSetLogLevel()`.

## 3. Wi-Fi lifecycle

### Station (STA)

```cpp
WiFi.begin(ssid, passphrase);
if (WiFi.waitForConnectResult(5000) != WL_CONNECTED) {
  // retry or enter provisioning
}
```

`begin()` starts the STA interface and returns a `wl_status_t`; the connection
is usually still in progress, so wait with `waitForConnectResult(timeout_ms)`.
Useful status values:

| Status | Meaning |
| --- | --- |
| `WL_IDLE_STATUS` | Interface started, not connected |
| `WL_NO_SSID_AVAIL` | SSID not found |
| `WL_CONNECTED` | Connected and IP acquired |
| `WL_CONNECT_FAILED` | Authentication/connection failed |
| `WL_CONNECTION_LOST` | Link lost after connecting |
| `WL_DISCONNECTED` | Disconnected/stopped |

Other STA helpers: `config()` for a static IP/gateway/subnet/DNS,
`setDNS()`, `reconnect()`, `disconnect(wifioff, eraseap, timeout)`,
`setAutoReconnect()`, `RSSI()`, `localIP()`, `SSID()`, `BSSIDstr()`,
`macAddress()`, `subnetMask()`, `gatewayIP()` and `dnsIP()`.

### SoftAP

```cpp
WiFi.softAPConfig("192.168.3.1", "192.168.3.1", "255.255.255.0");
WiFi.softAP("Arduino-WiFi", "12345678");
```

`softAP()` returns false when the AP cannot start. The AP SSID, station count,
IP and MAC are available through `softAPSSID()`, `softAPgetStationNum()`,
`softAPIP()` and `softAPmacAddress()`. The default authentication is WPA2-PSK
with CCMP; change it with the `auth_mode`/`cipher` arguments if needed.

### Scanning

`WiFi.scanNetworks()` returns the number of networks. Read each entry with
`SSID(i)`, `encryptionType(i)`, `RSSI(i)`, `BSSIDstr(i)` and `channel(i)`, then
call `scanDelete()` when done. `scanNetworks(async = true)` starts a background
scan; poll `scanComplete()` for the result. `setScanTimeout()` and
`setScanActiveMinTime()` tune the scan timing.

### Provisioning

`WiFiConfigureClass` implements the AP provisioning workflow used by the
examples: it starts a SoftAP and a web server, serves a configuration page,
writes the received credentials to LittleFS (`/config.json`), restarts the
device and connects as STA. `run(manualKey)` enters provisioning when no valid
configuration exists or when the manual key is pressed during reset. See
[WiFi Configuration Experiment](examples/webserver.md#wifi-configuration-experiment).

## 4. Network clients

`WiFiClient` is an alias of `NetworkClient`, a buffered TCP client.

```cpp
WiFiClient client;
client.setBufferSize(1024, 1024);
if (client.connect("example.com", 80, 5000) == 1) {
  client.print("GET / HTTP/1.1\r\nHost: example.com\r\n\r\n");
  client.flush();
  while (client.connected() || client.available()) {
    if (client.available()) {
      Serial.write(client.read());
    }
  }
  client.stop();
}
```

- `connect()` returns 1 on success, 0 when already open, -1 on failure.
- `write()` queues into the TX ring and calls `flush()` when needed; it returns
  the number of bytes accepted.
- `available()`/`read()` read from the RX ring; `clear()` drops unread data.
- Set both rings with `setBufferSize(rx, tx)` before connecting when a larger
  transfer is expected.

`HttpClient` builds on the same network stack for HTTP GET/POST. It returns
headers in `HttpHeaders` and the body in `http_response_t` (a
`std::vector<uint8_t>`). See [HTTP, MQTT and WebSocket API](api_reference/http_mqtt_ws.md).

## 5. MQTT, WebSocket and WebServer

### MQTT

```cpp
MQTTClient client;
client.setBufferSize(2048);
client.connect("broker.example.com", 1883);
client.subscribe("root/light", on_message, ARDUINO_MQTT_QOS1);
client.publish("root/light", "on", ARDUINO_MQTT_QOS1);
```

- TCP uses `connect(host, port)`; WebSocket uses
  `connect(host, port, "/mqtt")`.
- The receive path is driven by the SDK; the subscribe callback is invoked
  when a message arrives.
- `setBufferSize()` must cover the largest MQTT packet (topic + payload +
  fixed header). Increase it for audio/Opus payloads.
- Call `stop()` before reconnecting and check `connected()` in periodic work.

### WebSocket

`WebSocketClient` extends `Client` and supports text/binary streaming with
optional custom headers:

```cpp
WebSocketClient ws;
ws.addHeader("apiKey", "token");
ws.setBufferSize(2048, 2048);
if (ws.connect("server", 4567, "/voice-collection") == 1) {
  ws.write((uint8_t *)"hello", 5);
  ws.flush();
}
```

The demo server uses 4-byte tags (`<PCM`, `<TXT`, `<PLY`, ...) to separate
streams; `StreamController` parses those tags on the device.

### WebServer

```cpp
WebServer server;
server.get("/", root_handler);
server.post("/save", save_handler);
server.start(80);
```

Handlers receive an opaque `ctx` and use the static helpers
`WebServer::recvAll()`, `getRequestHeader()`, `getRequsetQueryInURL()`,
`send()`, `sendChunk()`, `sendRedirect()` and `sendError()`. Register routes
before `start()`. `WiFiConfigureClass` is a ready-made provisioning server on
top of this class.

## 6. Audio and voice

### HardwareAudio

`HardwareAudio` (global `Audio`) uses 16 kHz, 16-bit stereo by default and two
DMA rings:

- **record**: SDK captures PCM into the record ring; read it with
  `readRecordAsync()`/`readRecordSync()` or `record()`.
- **play**: write PCM with `playAsync()`/`playSync()` or `play()`; the SDK
  drains it to the codec.

`begin(period_ms)` sets the block size from a time period; `begin(samples,
rate, volume)` sets it explicitly. `record()`/`play()` are convenience
blocking calls with a timeout; the async variants return immediately and are
preferred in `loop()`.

The hardware runs stereo; `dualTomono()` and `monoTodual()` convert between
stereo interleaved PCM and mono, which is what the voice/Opus examples send
over the network.

### Opus

`Opus` wraps an Opus encoder/decoder:

```cpp
Opus.encodeInit(1, 16000, 320, OPUS_APPLICATION_VOIP, 16000, 4, true);
Opus.encode(pcm, pcm_len, out, sizeof(out), &out_len);
Opus.decodeInit(1, 16000, 320);
Opus.decode(in, in_len, pcm, sizeof(pcm), &pcm_len);
```

`Opus.getVersion()` is useful for diagnostics. Initialize the encoder and
decoder once, then encode/decode one 20 ms frame at a time.

### VoiceWakeup

`VoiceWakeup` implements a small voice state machine: idle → detect → play
prompt → wake-up detect → speak. It uses the D25 audio/voice coprocessor, so
call `System.d25Start()` before `VoiceWakeup.begin()` if the example does.

```cpp
VoiceWakeup.begin(kCategoryLabels, categoryCount, targetIndex, modelData);
VoiceWakeup.registerOnStartSpeak(on_start);
VoiceWakeup.registerOnProcSpeak(on_pcm);
VoiceWakeup.registerOnStopSpeak(on_stop);
```

`playInterrupt()` interrupts the prompt, `prepareVad()`/`doVad()` expose the
voice activity detector, and `handleLoop()` must be called from the SDK's
voice task/loop (the library starts its own task in `begin()`).

### StreamController

`StreamController` is a tagged byte-stream parser used by the assistant demos.
Register a 4-character tag with `registerProcess(tag, onBegin, onRecv, onEnd)`,
feed bytes with `input()`, and call `handleLoop()` periodically. `onRecv`
returns the number of bytes consumed; returning less than `len` leaves the
rest buffered.

## 7. File system

LittleFS owns a **256 KB** partition at flash offset `0x80180000`
(4096-byte blocks, 64 blocks). The API is the standard `fs::FS`/`fs::File`
surface: `open`, `read`, `write`, `seek`, `remove`, `rename`, `mkdir`,
`rmdir`, `exists`. A default `File` is invalid; test it with `if (file)`.

The partition is not reentrant; use it from one task/loop. To build and flash
an image, see [File System Experiment](examples/fs.md#file-system-experiment).

## 8. Memory and flash layout

| Region | Address | Size / limit |
| --- | --- | --- |
| Application | `0x80080000` | up to 2 MB |
| LittleFS image | `0x80180000` | 256 KB |
| D25 coprocessor firmware | `0x80200000` | separate image |
| RAM (data) | - | 256 KB (`maximum_data_size`) |

Practical rules:

- Check `System.heapSize()` (free) and `System.heapSizeLowLevel()` (total)
  before allocating large buffers.
- Wi-Fi/TCP/WebSocket objects allocate rings; set their sizes once and reuse
  the objects instead of creating them in `loop()`.
- Audio and MQTT buffers dominate RAM in voice demos; keep frames small
  (20 ms at 16 kHz is 640 bytes stereo) and stream rather than buffering a
  whole recording.
- `System.d25StackFreeSizeLowLevel()` reports the D25 stack watermark.

## 9. Build and upload

- Board: `AIOT_DK2` (variant `w91`, chip TLSR9118/W91).
- Platform: `w91` (`sdk/platform.txt`), toolchain V5.1.1.
- Application address: `0x80080000`, image name `*.signed.bin`.
- The local Makefile flow is in `test/README.md`: build, flash the bootloader
  at `0x80000000`, flash the application, and flash `d25_coprocessor.bin` at
  `0x80200000` when audio/voice features are used.
- LittleFS images are flashed at `0x80180000` with `sctool` (see the FS
  experiment).

## 10. Troubleshooting

| Symptom | Likely cause / action |
| --- | --- |
| `WL_CONNECT_FAILED` | Wrong SSID/password, wrong band, or AP not reachable. Check the log and scan first. |
| Device stuck in provisioning | No valid `/config.json`, or the manual key is held at reset. Complete the web form or erase the config. |
| MQTT connect fails but Wi-Fi is up | Wrong host/port/path, broker not reachable, or buffer too small. Check `setBufferSize()` and the broker log. |
| WebSocket handshake fails | Server path/headers wrong, or TLS not supported by the demo server. Check `addHeader()` and the server URL. |
| HTML page loads but config does not save | LittleFS image missing/not flashed, or `/config.json` cannot be written. Flash `littlefs.bin`. |
| Audio is noisy/choppy | Buffer/period too small, or `playSync`/`recordSync` timeout too short. Use `Audio.begin(period_ms)` with 20–50 ms. |
| Opus decode produces garbage | Encoder/decoder sample rate, channels or frame size mismatch. Both sides must use 16 kHz, mono, 20 ms. |
| Voice wake-up never triggers | D25 firmware missing (`0x80200000`), or wrong category labels/model. Call `System.d25Start()` and check `d25StackFreeSizeLowLevel()`. |
| Out of memory | Reduce ring sizes, MQTT buffer and audio frames; check `System.heapSize()`. |

## 11. Conventions

- Public API comments use Doxygen (`@brief`, `@param[in]`, `@param[out]`,
  `@return`), and the API reference lists every parameter and return value.
- Keep long work out of `loop()`; use a task or a state machine.
- Prefer the Arduino-layer classes in this SDK over direct calls to the Telink
  WiFi SDK.
- When adding a library, add an example under
  `sdk/libraries/<Name>/examples/<name>/` and a section in
  [Examples](examples/README.md) and [API Reference](api_reference/core.md).
