# Examples

Every Arduino library in `sdk/libraries` ships at least one example. Each page
below groups the examples of one library: purpose, hardware, key APIs and
expected behavior. Hands-on experiments with service code or image files are
included in the matching page:

- [File System Experiment](fs.md#file-system-experiment)
- [WiFi Configuration Experiment](webserver.md#wifi-configuration-experiment)
- [MQTT Light Control Experiment](mqtt.md#mqtt-light-control-experiment)
- [MQTT Voice Announcer Experiment](mqtt.md#mqtt-voice-announcer-experiment)

## Running an example

1. Select the board **AIOT_DK2** and the correct serial port.
2. Open **File > Examples > &lt;Library&gt; > &lt;example&gt;**.
3. Fill in the `WIFI_SSID`, `WIFI_PASSWORD`, `SERVER_IP_ADDR` and similar
   macros at the top of the sketch.
4. Click **Upload**. Logs go to UART0 at 115200 8N1 unless the sketch says
   otherwise.
5. For network examples, run the matching server/broker on the PC first.

## Index

| Library | Example | Focus |
| --- | --- | --- |
| WiFi | [wifi_sta](wifi.md#wifi_sta) | Connect to an access point |
| WiFi | [wifi_softap](wifi.md#wifi_softap) | Start a SoftAP |
| WiFi | [wifi_scan](wifi.md#wifi_scan) | Scan nearby networks |
| HttpClient | [http_client](http_client.md#http_client) | HTTP GET/POST |
| WebServer | [WebServer](webserver.md#webserver) | HTTP server with GET/POST routes |
| WebServer | [wifi_configuration](webserver.md#wifi_configuration) | AP provisioning server |
| WebServer | [car](webserver.md#car) | Browser-controlled WiFi car |
| MQTT | [mqtt_tcp](mqtt.md#mqtt_tcp) | MQTT over TCP |
| MQTT | [mqtt_websocket](mqtt.md#mqtt_websocket) | MQTT over WebSocket |
| MQTT | [mqtt_websocket_audio](mqtt.md#mqtt_websocket_audio) | MQTT audio streaming |
| WebSocket | [websocket](websocket.md#websocket) | WebSocket client |
| Audio | [audio_play](audio.md#audio_play) | Play a PCM buffer |
| Audio | [audio_record_play](audio.md#audio_record_play) | Record and play back |
| Opus | [opus_test](audio.md#opus_test) | Opus encode/decode round trip |
| VoiceWakeup | [voice_wakeup](voice.md#voice_wakeup) | Wake-word state machine |
| VoiceWakeup | [voice_collection](voice.md#voice_collection) | Upload recorded voice |
| InoAssistant | [ino_assistant](voice.md#ino_assistant) | Opus-compressed assistant protocol |
| FS | [fs](fs.md#fs) | LittleFS read/seek |
| Wire | [wire_master](wire.md#wire_master) | I2C master transfer |
| Wire | [wire_slave](wire.md#wire_slave) | I2C slave with callbacks |
| Wire | [wire_scan](wire.md#wire_scan) | I2C bus scan |

## See also

- [README](../README.md)
- [Developer Guide](../developer_guide.md)
- [API Reference](../api_reference/README.md)
