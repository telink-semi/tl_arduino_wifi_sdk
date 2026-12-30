# MQTT Examples

| Example | Focus |
| --- | --- |
| `mqtt_tcp` | MQTT over TCP |
| `mqtt_websocket` | MQTT over WebSocket |
| `mqtt_websocket_audio` | MQTT audio streaming |

### mqtt_tcp

`sdk/libraries/MQTT/examples/mqtt_tcp/mqtt_tcp.ino`

**Purpose:** publish and subscribe over MQTT/TCP.

**Key APIs:** `MQTTClient::connect(host, port)`, `subscribe()`, `publish()`,
`SoftwareKey`.

**Setup:** set `SERVER_IP_ADDR`/`SERVER_PORT` to a broker, and configure Wi-Fi
through the provisioning class.

**Behavior:** subscribes to `root/light` and reacts to `on`/`off`; pressing the
button (GPIO4) toggles the LED and publishes the new state every 3 seconds.

### mqtt_websocket

`sdk/libraries/MQTT/examples/mqtt_websocket/mqtt_websocket.ino`

**Purpose:** same as `mqtt_tcp`, but the MQTT transport is WebSocket.

**Key APIs:** `MQTTClient::connect(host, port, "/mqtt")`.

**Setup:** use a WebSocket-capable broker (the light experiment provides a
Node.js one) and match the path.

**Behavior:** identical LED control over the WebSocket path.

### mqtt_websocket_audio

`sdk/libraries/MQTT/examples/mqtt_websocket_audio/mqtt_websocket_audio.ino`

**Purpose:** receive PCM audio over MQTT and play it.

**Key APIs:** `MQTTClient::setBufferSize()`, two subscriptions
(`root/audio/play`, `root/audio/data`), `RingBuffer`, `Audio.begin(ms)`,
`Audio.playSync()`.

**Behavior:** the size message starts playback (`Audio.startPlay(length)`);
data messages are pushed into an `audioCache` ring and drained to
`Audio.playSync()` in 30 ms frames.

**Notes:** increase the MQTT buffer to cover the largest audio packet; the
example uses `PCM_DATA_MAX_LEN + TITLE_MAX_LEN`.

## MQTT Light Control Experiment

**Overview**
This experiment aims to implement light control functionality through MQTT. To
facilitate control from a web interface, the MQTT transport layer uses
WebSocket protocol. This experiment serves as a demonstration and does not
include security-related authentication mechanisms.

### Control Protocol Introduction
**Turn On Command**: `/root/light on`  
**Turn Off Command**: `/root/light off`

### Setting Up the MQTT Broker Server
For this experiment, we use Node.js to implement the broker server. The
developer needs to first install the [Node.js](https://nodejs.org/) environment.
The setup process for the broker server is as follows:
Step1. Download the [MQTT Broker Source Code](../assets/code/example_mqtt_light/mqtt_broker_ws.js) to your local machine.
Step2. Use npm to install necessary packages.
Step3. Start the broker server with `node ./mqtt_broker_ws.js`.

### Compiling & Downloading
Step1. Connect the Telink Arduino development board to your PC, open the Arduino IDE, and select the appropriate board and serial port.  
Step2. Click on `File->Examples->MQTT->mqtt_websocket`.  
Step3. Configure `SERVER_IP_ADDR` with the IP address of the broker server, and configure `WIFI_SSID` and `WIFI_PASSWORD`.  
Step4. Click the toolbar's `upload` to compile and download.

### Web-based Control
Step1. Click on the [Web-based Control Panel](../assets/code/example_mqtt_light/mqtt_light.html).  
Step2. Enter the IP address of the broker server and click `Connect`.  
Step3. Once connected, use `Turn On/Off` to test switching lights.  
**Note**: Switching lights via buttons on the development board can also be synchronized with the web control interface.

## MQTT Voice Announcer Experiment

**Overview**
This experiment aims to achieve the function of playing voice through MQTT. To
facilitate control from a web page, the MQTT transport layer uses the Websocket
protocol. This experiment is merely for demonstration purposes and does not
include any security-related authentication mechanisms.

### Control Protocol Introduction
**Play Command:** `/root/audio/play [Decimal data length]`  
**Audio Data Transmission:** `/root/audio/data [PCM byte data]`

### Setting Up the Server
This experiment uses Node.js to implement servers. The developer needs to first
install the [Node.js](https://nodejs.org/) environment.

#### MQTT Broker Server
The setup process for the MQTT broker server is as follows:  
Step 1. Download the [MQTT broker source code](../assets/code/example_mqtt_light/mqtt_broker_ws.js) to your local machine.  
Step 2. Use npm to install necessary software packages.  
Step 3. Start the proxy server using `node ./mqtt_broker_ws.js`.

#### TTS Server
The setup process for the TTS server is as follows:  
Step 1. Download the [TTS server source code](../assets/code/example_mqtt_voice_announcer/tts_server.js) to your local machine.  
Step 2. Use npm to install necessary software packages.  
Step 3. The TTS server uses [Baidu TTS](https://console.bce.baidu.com/ai-engine/speech/overview/index). You need to first register a Baidu Cloud account and create an application, which comes with considerable free quota.  
Step 4. After completing Step 3, you will receive the `API key` and `Secret key`. Register these keys in your system environment variables as `BAIDU_API_KEY` and `BAIDU_SECRET_KEY`, respectively. **You need to restart the command line window after configuration is complete**.  
Step 5. Start the TTS server using `node ./tts_server.js`.

### Compilation & Download
Step 1. Connect the Telink Arduino development board to your PC, open Arduino IDE, and select the corresponding development board and serial port.  
Step 2. Click `File->Examples->Audio->mqtt_websocket_audio`.  
Step 3. Configure `SERVER_IP_ADDR` with the IP address of the proxy server.  
Step 4. Click the toolbar button `upload` to compile and download the code.  
**Note:** The first startup may require configuring WiFi information, please refer to [WiFi Configuration](webserver.md#wifi-configuration-experiment).

### Web Page Control
Step 1. Access the [Web page control panel](../assets/code/example_mqtt_voice_announcer/mqtt_voice_announcer.html).  
Step 2. Enter the IP address of the proxy server and click `Connect`.  
Step 3. After a successful connection, input text information in the corresponding text box for voice-to-text.  
Step 4. Click the `Convert to Speech` button to play the audio.

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [HTTP, MQTT and WebSocket API](../api_reference/http_mqtt_ws.md)
