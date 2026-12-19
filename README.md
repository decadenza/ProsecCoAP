# ProsecCoAP 🥂 - CoAP client/server library for Arduino

<a href="http://coap.space/" target=_blank>Constrained Application Protocol (CoAP)</a> server/client library for Arduino.

[![Build with Arduino CLI](https://github.com/decadenza/ProsecCoAP/actions/workflows/build-arduino.yml/badge.svg)](https://github.com/decadenza/ProsecCoAP/actions/workflows/build-arduino.yml)
[![Build with PlatformIO](https://github.com/decadenza/ProsecCoAP/actions/workflows/build-platformio.yml/badge.svg)](https://github.com/decadenza/ProsecCoAP/actions/workflows/build-platformio.yml)
[![Unit tests](https://github.com/decadenza/ProsecCoAP/actions/workflows/unit-tests.yml/badge.svg)](https://github.com/decadenza/ProsecCoAP/actions/workflows/unit-tests.yml)
[![Documentation build and deploy](https://github.com/decadenza/ProsecCoAP/actions/workflows/document.yml/badge.svg)](https://github.com/decadenza/ProsecCoAP/actions/workflows/document.yml)

### Documentation is available at [https://decadenza.github.io/ProsecCoAP/](https://decadenza.github.io/ProsecCoAP/)
Published documentation points to latest `main`.

## Details
This library is an implementation of CoAP protocol for any Arduino-compatible boards like Uno, Due, Giga, ESP32, ESP8266, Raspberry Pi Pico, etc.
It aims to provide all the compulsory protocol functionalities, maintaining the execution lightweight and clearly documenting its API.

ProsecCoAP is published both as an [Arduino Library](https://docs.arduino.cc/libraries/proseccoap/) and in the [PlatformIO registry](https://registry.platformio.org/libraries/decadenza/ProsecCoAP).

Please contribute by reporting bugs and requesting missing functionalities on the [GitHub repository](https://github.com/decadenza/ProsecCoAP).

### Reference RFCs
- CoAP [RFC 7252](https://www.rfc-editor.org/info/rfc7252/)
- CoAP Observe Option [RFC 7641](https://www.rfc-editor.org/info/rfc7641/)
- Block-Wise Transfers [RFC 7959](https://www.rfc-editor.org/info/rfc7959/)
- Constrained RESTful Environments (CoRE) Link Format [RFC 6690](https://www.rfc-editor.org/info/rfc6690/)
- "Too Many Requests" Response Code for CoAP [RFC 8516](https://www.rfc-editor.org/info/rfc8516/)

## How to install
### Install from Arduino IDE Library Manager
1. Open the *Sketch* menu in the IDE.
2. Navigate to *Include Library > Manage Libraries*.
3. Search for "ProsecCoAP" and install.

### Install from PlatformIO CLI
```
pio pkg install --library ProsecCoAP
```

### Manual install
1. Download this source code branch as a zip file.
2. In the Arduino IDE, navigate to *Sketch > Include Library > Add .ZIP Library*. At the top of the drop down list, select the option to "Add .ZIP Library".

## Getting started
A simple server can be started in a few lines of code:
```cpp
#include <Ethernet.h>
#include <EthernetUdp.h>
#include <ProsecCoAP.h>

// Initialise a node.
EthernetUDP Udp;
Coap::Node coapNode(Udp);

byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xDE, 0xAD};
IPAddress deviceIp(192, 168, 0, 99);

// Your custom callback declaration.
void myCallback(Coap::Message &message, IPAddress ip, uint16_t port);

void setup()
{
  Ethernet.begin(mac, deviceIp);
  coapNode.serve("my-endpoint", myCallback);
  coapNode.start();
}

void loop() {
  coapNode.loop();
}


// Send "42" as a response to a GET request.
void myCallback(Coap::Message &message, IPAddress ip, uint16_t port)
{
  if (message.getCode() == Coap::MessageCode::GET)
  {
    Coap::Message response;
    response.intoResponse(message, Coap::MessageCode::CONTENT);
    response.addPayload((const uint8_t *)("42"), 2, Coap::ContentFormat::TEXT_PLAIN);
    coapNode.send(response, ip, port);
  }
}
```
Navigate to *File > Examples > ProsecCoAP* in Arduino IDE or check the [examples folder](./examples/) for more examples.

### Run the examples
For the examples to compile and work correctly, please ensure to have all the necessary boards installed.
The examples need standard libraries, like:
- `Ethernet` by Arduino
- `WiFi` by Arduino

Refer to the comments in each example for details.

### How to test
#### Run unit tests
```
make test
```

#### Verify compile errors and warnings for multiple boards
To quickly verify a successful build process for multiple boards: 
1. Install [Arduino CLI](https://docs.arduino.cc/arduino-cli/installation/).
2. Ensure the core for the supported boards are installed:
```
arduino-cli core install arduino:avr
arduino-cli core install esp32:esp32
arduino-cli core install esp8266:esp8266 --additional-urls http://arduino.esp8266.com/stable/package_esp8266com_index.json
```
3. Run `make`.

#### Functional tests through the examples
The [examples](https://github.com/decadenza/ProsecCoAP/tree/main/examples) need another CoAP node to be executed. You can, alternatively:
- Use one device and a [CoAP tool](https://coap.space/tools.html) running a computer.
  I suggest [libcoap](https://github.com/obgm/libcoap), either by compiling it yourself or use the binaries available as Debian package [libcoap3-bin](https://packages.debian.org/stable/libs/libcoap3-bin). In this case, you can test with `coap-client-notls` and `coap-server-notls`.
- Use two devices and check serial monitor of each.

## Documentation
Documentation is available at: [https://decadenza.github.io/ProsecCoAP/](https://decadenza.github.io/ProsecCoAP/).
Published documentation points to latest `main`.

### Building the documentation locally
To manually build documentation in your current working directory, run:
```
make doc
```
The documentation will be accessible from `./html/index.html`.
You may also run `make doc-open` to open it in your browser.

## Credits
This library was inspired by [CoAP-simple-library](https://github.com/hirotakaster/CoAP-simple-library). Credits for the original code go to the original contributors.
This project maintains the original MIT License and continues the spirit of open-source IoT development.
