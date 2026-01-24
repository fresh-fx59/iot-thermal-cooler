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

https://docs.google.com/document/d/1ATt4wnyA4s2Cg-ykC7qcixa3RvMnrjiJkKSMndhx9D0/edit?tab=t.0

Component List
NodeMCU
Description: A microcontroller based on the ESP8266, used for controlling the circuit.
Pins: A0, RSV, SD3, SD2, SD1, CMD, SD0, CLK, GND, 3V3, EN, RST, Vin, D0, D1, D2, D3, D4, D5, D6, D7, D8, RX, TX
MOSFET
Description: Used for switching and amplifying electronic signals.
Pins: Gate, Drain, Source
Diode
Description: Allows current to flow in one direction, used for protection.
Pins: Cathode, Anode
Resistor (220 Ohms)
Description: Limits current flow and divides voltages.
Pins: Pin1, Pin2
DC-DC 12V-5V Converter
Description: Steps down voltage from 12V to 5V.
Pins: Vout-, Vout+, Vin-, Vin+
Resistor (330 Ohms)
Description: Limits current flow and divides voltages.
Pins: Pin1, Pin2
12V Power Supply
Description: Provides 12V power to the circuit.
Pins: +, -
Electrolytic Capacitor (25µF)
Description: Stores electrical energy temporarily.
Pins: -, +
Resistor (10 Ohms)
Description: Limits current flow and divides voltages.
Pins: Pin1, Pin2
OC-300T PUMP 12V 0.5A
Description: A 12V pump used for fluid movement.
Pins: GND, +12V, TACHO
Pushbutton
Description: Used for user input to control the circuit.
Pins: Pin 3 (out), Pin 4 (out), Pin 1 (in), Pin 2 (in)
Noctua PWM FAN
Description: A fan with PWM control for speed regulation.
Pins: GND, +12V, SENSE, PWM
DS18B20 Temperature Sensor
Description: Digital temperature sensor for monitoring.
Pins: VDD, DQ, GND
PC817 Optotransistor
Description: Used for isolating different sections of the circuit.
Pins: Anode, Cathode, Collector, Emitter
Wiring Details
NodeMCU
GND connected to DC-DC 12V-5V Vout-
Vin connected to DC-DC 12V-5V Vout+
D1 connected to Resistor (220 Ohms) Pin1
D3 connected to Resistor (330 Ohms) Pin1
D4 connected to PC817 Optotransistor Emitter
D5 connected to PC817 Optotransistor Collector
D6 connected to Pushbutton Pin 2 (in)
D7 connected to DS18B20 DQ and Resistor (5000 Ohms) Pin1
D8 connected to PC817 Optotransistor Anode
3V3 connected to DS18B20 VDD and Resistor (5000 Ohms) Pin2
MOSFET
Gate connected to Resistor (220 Ohms) Pin2
Drain connected to Resistor (10 Ohms) Pin2
Source connected to 12V Power Supply -
Diode
Cathode connected to Noctua PWM FAN +12V, Electrolytic Capacitor +, 12V Power Supply +, OC-300T PUMP 12V 0.5A +12V, and DC-DC 12V-5V Vin+
Anode connected to Resistor (10 Ohms) Pin1 and Electrolytic Capacitor -
Resistor (220 Ohms)
Pin1 connected to NodeMCU D1
Pin2 connected to MOSFET Gate
DC-DC 12V-5V Converter
Vin+ connected to Diode Cathode
Vin- connected to MOSFET Source
Vout+ connected to NodeMCU Vin
Vout- connected to NodeMCU GND
Resistor (330 Ohms)
Pin1 connected to Noctua PWM FAN PWM
Pin2 connected to OC-300T PUMP 12V 0.5A TACHO
12V Power Supply
+ connected to Diode Cathode
- connected to MOSFET Source
Electrolytic Capacitor
+ connected to Diode Cathode
- connected to Diode Anode
OC-300T PUMP 12V 0.5A
GND connected to Resistor (10 Ohms) Pin1
+12V connected to Diode Cathode
TACHO connected to Resistor (330 Ohms) Pin2
Pushbutton
Pin 1 (in) not connected
Pin 2 (in) connected to NodeMCU D6
Pin 3 (out) connected to MOSFET Source
Pin 4 (out) connected to DS18B20 GND and NodeMCU GND
Noctua PWM FAN
GND connected to MOSFET Drain
+12V connected to Diode Cathode
SENSE connected to Resistor (330 Ohms) Pin1
PWM connected to Resistor (330 Ohms) Pin1
DS18B20 Temperature Sensor
VDD connected to NodeMCU 3V3
DQ connected to NodeMCU D7 and Resistor (5000 Ohms) Pin1
GND connected to Pushbutton Pin 4 (out) and NodeMCU GND
PC817 Optotransistor
Anode connected to NodeMCU D8
Cathode connected to NodeMCU GND
Collector connected to Resistor (330 Ohms) Pin2 and NodeMCU D5
Emitter connected to NodeMCU D4