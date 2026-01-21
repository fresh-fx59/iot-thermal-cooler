# Description

This project is intended to cool down Macbook Pro. It consists of 
- ESP8266 controller
- 3 pin water pump with TACHO output
- 12V AC-DC power adapter
- 12V-5V DC-DC power adapter

# Wiring diagram

![](attachments/S34d091e42cfc40e0ab8dd263f4514232I.png_640x640.jpg)

https://app.cirkitdesigner.com/project/457f0e31-e912-496d-9aa6-2862e1b0191f

# WiFi and OTA Updates

The firmware includes Over-The-Air (OTA) update capabilities for wireless firmware updates.

## WiFi Configuration

WiFi credentials are stored in `include/secret.h`:
- `SSID`: WiFi network name
- `SSID_PASSWORD`: WiFi password
- `OTA_USER`: Username for OTA updates
- `OTA_PASSWORD`: Password for OTA updates

**Security Note**: `include/secret.h` is included in `.gitignore` to prevent committing sensitive credentials to version control. The OTA password is automatically extracted from this file during upload using `extract_ota_password.py`.

## OTA Access

Once connected to WiFi, the device hosts a web interface:

- **Web Interface**: `http://esp8266-thermal-cooler.local` or `http://<device-ip>`
- **Firmware Update**: `http://esp8266-thermal-cooler.local/firmware`
- **Status Endpoint**: `http://esp8266-thermal-cooler.local/status`

Authentication required for firmware updates using credentials from `secret.h`.

## Upload Process

### First Upload (via Serial/USB)

The initial firmware upload **must** be done via serial connection:

```bash
# Build and upload via USB
platformio run --target upload

# Monitor serial output
platformio device monitor
```

After successful upload, note the device's IP address from the serial output.

### Subsequent Uploads (via OTA)

After the first serial upload, you can update wirelessly using the dedicated OTA environment:

```bash
# Upload via OTA (wireless)
# Password is automatically loaded from secret.h
platformio run -e nodemcuv2-ota --target upload
```

The OTA password is automatically extracted from `include/secret.h` using the `extract_ota_password.py` script.

### Web-Based Firmware Update

You can also upload firmware through the web interface:

1. Build the firmware: `platformio run`
2. Navigate to `http://esp8266-thermal-cooler.local/firmware`
3. Login with credentials from `secret.h`
4. Upload the `.bin` file from `.pio/build/nodemcuv2/firmware.bin`

## Offline Mode

If WiFi connection fails during boot, the device continues to operate normally in offline mode with all fan control features working via serial commands and button.

# Useful links

[wokwi](https://wokwi.com/projects/401145764650656769) building surkits

# auto generated product description via cirkit designer

https://docs.google.com/document/d/1_UTg4RnRIBmbQ7lnubtcmCbuX3BIFgnG0BNJWf1NoQM/edit?tab=t.0

Circuit Documentation
Summary
This circuit is designed to control a 12V pump and a PWM fan using a NodeMCU microcontroller. The circuit includes various components such as MOSFETs for switching, resistors for current limiting, a DC-DC converter for voltage regulation, and sensors for temperature monitoring. The NodeMCU is programmed to manage these components, providing control and feedback through the connected sensors and actuators.
Component List
NodeMCU
Description: A microcontroller based on the ESP8266, used for controlling the circuit.
Pins: A0, RSV, SD3, SD2, SD1, CMD, SD0, CLK, GND, 3V3, EN, RST, Vin, D0, D1, D2, D3, D4, D5, D6, D7, D8, RX, TX
MOSFET
Description: Used for switching high current loads.
Pins: Gate, Drain, Source
Diode
Description: Provides protection against reverse voltage.
Pins: Cathode, Anode
Resistor (220 Ohms)
Description: Used for current limiting.
Pins: Pin1, Pin2
DC-DC 12V-5V Converter
Description: Converts 12V input to 5V output for powering the NodeMCU.
Pins: Vout-, Vout+, Vin-, Vin+
Resistor (330 Ohms)
Description: Used for current limiting.
Pins: Pin1, Pin2
12V Power Supply
Description: Provides 12V power to the circuit.
Pins: +, -
Electrolytic Capacitor (25µF)
Description: Used for smoothing voltage fluctuations.
Pins: -, +
Resistor (10 Ohms)
Description: Used for current limiting.
Pins: Pin1, Pin2
OC-300T PUMP 12V 0.5A
Description: A 12V pump used for fluid movement.
Pins: GND, +12V, TACHO
Pushbutton
Description: Used for user input.
Pins: Pin 3 (out), Pin 4 (out), Pin 1 (in), Pin 2 (in)
Noctua PWM FAN
Description: A PWM-controlled fan for cooling.
Pins: GND, +12V, SENSE, PWM
DS18B20
Description: A digital temperature sensor.
Pins: VDD, DQ, GND
Wiring Details
NodeMCU
Vin connected to Vin+ of the DC-DC 12V-5V Converter.
GND connected to Vin- of the DC-DC 12V-5V Converter.
D1 connected to Pin1 of a 220 Ohm Resistor.
D2 connected to Pin1 of a 330 Ohm Resistor.
D3 connected to Pin1 of a 220 Ohm Resistor.
D4 connected to Pin1 of a 330 Ohm Resistor.
D5 connected to Pin1 of a 220 Ohm Resistor.
D6 connected to Pin 2 (in) of the Pushbutton.
D7 connected to Pin1 of a 5000 Ohm Resistor.
3V3 connected to VDD of both DS18B20 sensors.
MOSFET
Source connected to - of the 12V Power Supply and Vout- of the DC-DC 12V-5V Converter.
Gate connected to Pin2 of a 220 Ohm Resistor.
Drain connected to Pin2 of a 10 Ohm Resistor.
Diode
Cathode connected to +12V of the Noctua PWM FAN and + of the Electrolytic Capacitor.
Anode connected to Pin1 of a 10 Ohm Resistor.
Resistors
220 Ohm Resistor: Pin1 connected to D1 of NodeMCU, Pin2 connected to Gate of MOSFET.
330 Ohm Resistor: Pin1 connected to D2 of NodeMCU, Pin2 connected to TACHO of the OC-300T PUMP.
10 Ohm Resistor: Pin1 connected to Anode of Diode, Pin2 connected to Drain of MOSFET.
5000 Ohm Resistor: Pin1 connected to DQ of DS18B20, Pin2 connected to 3V3 of NodeMCU.
DC-DC 12V-5V Converter
Vin+ connected to Vin of NodeMCU.
Vin- connected to GND of NodeMCU.
Vout+ connected to + of the 12V Power Supply.
Vout- connected to Source of MOSFET.
12V Power Supply
+ connected to +12V of the Noctua PWM FAN and + of the Electrolytic Capacitor.
- connected to Source of MOSFET.
Electrolytic Capacitor
+ connected to +12V of the Noctua PWM FAN.
- connected to Anode of Diode.
OC-300T PUMP
+12V connected to + of the 12V Power Supply.
GND connected to - of the Electrolytic Capacitor.
TACHO connected to Pin2 of a 330 Ohm Resistor.
Pushbutton
Pin 2 (in) connected to D6 of NodeMCU.
Pin 4 (out) connected to GND of NodeMCU.
Noctua PWM FAN
+12V connected to + of the 12V Power Supply.
GND connected to Drain of MOSFET.
PWM connected to Pin2 of a 220 Ohm Resistor.
SENSE connected to Pin2 of a 330 Ohm Resistor.
DS18B20
VDD connected to 3V3 of NodeMCU.
DQ connected to Pin1 of a 5000 Ohm Resistor.
GND connected to GND of NodeMCU.
