# WebServer Examples

| Example | Focus |
| --- | --- |
| `WebServer` | HTTP server with GET/POST routes |
| `wifi_configuration` | AP provisioning server |
| `car` | Browser-controlled WiFi car |

### WebServer

`sdk/libraries/WebServer/examples/WebServer/WebServer.ino`

**Purpose:** serve a small HTTP API from the board.

**Key APIs:** `WebServer::get()`, `WebServer::post()`, `start(80)`,
`WebServer::send()`, `sendRedirect()`, `recvAll()`.

**Behavior:** starts a SoftAP at `192.168.200.1`, redirects `/` to
`/index.html`, returns `hello world` and echoes the body of `POST /echo`.

**Try next:** add `getRequestHeader()`/`getRequsetQueryInURL()` to build a JSON
API, or serve files from LittleFS.

### wifi_configuration

`sdk/libraries/WebServer/examples/wifi_configuration/wifi_configuration.ino`

**Purpose:** run the ready-made AP provisioning workflow.

**Key APIs:** `WiFiConfigureClass(ssid, passwd)`, `run(manualKey)`.

**Behavior:** connects to the saved network if `/config.json` is valid;
otherwise starts the AP `Arduino-WiFi` and serves the configuration page at
`http://192.168.200.1/`. The manual key (GPIO4 in the example) forces
provisioning when held during reset.

### car

`sdk/libraries/WebServer/examples/car/car.ino`

**Purpose:** control a four-wheel car from a phone browser.

**Key APIs:** `WebServer`, `digitalWrite()`, `millis()`.

**Setup:** connect four motor control lines to GPIO2–GPIO5, set `WIFI_SSID` and
`WIFI_PASSWORD`, and open the board IP in a browser.

**Behavior:** the page posts `forward`/`back`/`left`/`right`/`stop` every
150 ms while a button is held. The sketch stops the motors if no command
arrives for 600 ms. A single-pin driver cannot reverse, so `back` is treated as
stop and turns drive one side only.

## WiFi Configuration Experiment

**Overview**
This experiment aims to help developers understand the network configuration
process for the WiFi series, which includes `Basic Principles`, `Firmware
Flashing`, `Compilation & Download`, and `Configuration Steps`.

### Basic Principles
The system uses an AP (Access Point) configuration mode to initialize device
networking. In this mode, Arduino acts as a SoftAP (Soft Access Point), creating
a local network. External configuration terminals (such as smartphones or PCs)
act as STA (Station) and connect to the network, forming a point-to-point
communication link.

#### Network Topology Construction
After starting up, the Arduino initializes the WiFi module and switches to AP
mode, broadcasting a specified SSID (Service Set Identifier). At this point, the
Arduino serves as both a wireless hotspot and gateway. The external
configuration device scans for and connects to the hotspot, forming an
independent local network environment.

#### Communication Protocol Interaction
Once the link is established, the Arduino includes an embedded web server that
listens for HTTP requests on port 80. The configuration device acts as a Web
client, accessing the gateway IP address of the Arduino through a browser. Both
devices communicate at the application layer using the HTTP protocol: the
client sends a POST request containing the target network credentials (SSID and
password), while the server parses the request data.

#### Configuration Persistence and Service Switching
Upon receiving configuration instructions, the Arduino first writes the network
credentials to the local file system (LittleFS) for persistence, ensuring that
the configuration is not lost even after a power failure. It then restarts the
WiFi service and switches to STA mode, attempting to connect to the target
router using the saved credentials, thereby transitioning from "Configuration
Mode" to "Operational Mode."

### Firmware Flashing
The flashing process for configuration-related firmware is as follows:  
Step1. Download [the Configuration Firmware File](../assets/binary/littlefs.bin), which includes files required for the configuration process.  
Step2. Use a burning tool for flashing, please refer to the [File System](fs.md#file-system-experiment) section for the flashing process of the image files.

### Compilation & Download
To test using an Arduino example:  
Step1. Connect the Telink Arduino development board to your PC and open the Arduino IDE.  
Step2. Select the corresponding development board and serial port.  
Step3. Click `File->Examples->WebServer->wifi_configuration`.  
Step4. Configure `WIFI_SSID` and `WIFI_PASSWORD`, these are the SSID and key for the AP access point.  
Step5. Click the upload button on the toolbar to compile and download.

**Note:** `KEY_CONTRL_PIN` is a manual configuration control key. Press it during hardware reset to immediately enter configuration mode.

### Configuration Steps
The configuration steps are as follows:  
Step1. Open the WiFi settings on your PC or other terminal device, find the corresponding AP access point, and input the corresponding key to connect.  
Step2. Open a browser and enter the URL `http://192.168.200.1/`.  
Step3. Configure the WiFi through the webpage. Refer to the figure below for specific operations; after configuration is complete, the device will automatically restart.

**Note:** If the configured WiFi access information is incorrect, the device will enter configuration mode after multiple failed attempts.

![Web Configuration Steps](../assets/img/wifi_network_configuration.png)

## See also

- [Examples index](README.md)
- [Developer Guide](../developer_guide.md)
- [WebServer and WiFiConfigure API](../api_reference/webserver.md)
