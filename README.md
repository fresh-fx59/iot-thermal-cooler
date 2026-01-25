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

Summary
This circuit is designed to control a id-cooling WF-14025-XT-BLACK PWM fan and an OC-300T pump using a NodeMCU microcontroller. The circuit includes various components such as resistors, MOSFETs, diodes, and capacitors to manage power distribution and signal control. The NodeMCU is programmed to handle inputs from a pushbutton and temperature sensors (DS18B20) to regulate the fan and pump operation.
Component List
NodeMCU
Description: A microcontroller based on the ESP8266, used for controlling the circuit.
Pins: A0, RSV, SD3, SD2, SD1, CMD, SD0, CLK, GND, 3V3, EN, RST, Vin, D0, D1, D2, D3, D4, D5, D6, D7, D8, RX, TX
MOSFET
Description: Used for switching and amplifying electronic signals.
Pins: Gate, Drain, Source
Diode
Description: Allows current to flow in one direction only, used for protection.
Pins: Cathode, Anode
Resistors
Description: Used to limit current flow and divide voltages.
Values: 220 Ohms, 10 Ohms, 330 Ohms, 5000 Ohms, 10000 Ohms
Pins: pin1, pin2
DC-DC 12V-5V Converter
Description: Converts 12V input to 5V output for powering the NodeMCU.
Pins: Vout-, Vout+, Vin-, Vin+
12V Power Supply
Description: Provides 12V power to the circuit.
Pins: +, -
Electrolytic Capacitor
Description: Stores electrical energy temporarily.
Capacitance: 0.000025 Farads
Pins: -, +
OC-300T PUMP 12V 0.5A
Description: A 12V pump used for fluid movement.
Pins: GND, +12V, TACHO
Pushbutton
Description: A simple switch mechanism for controlling the circuit.
Pins: Pin 3 (out), Pin 4 (out), Pin 1 (in), Pin 2 (in)
Noctua PWM FAN
Description: A fan with PWM control for speed regulation.
Pins: GND, +12V, SENSE, PWM
DS18B20 Temperature Sensors
Description: Digital temperature sensors for monitoring temperature.
Pins: VDD, DQ, GND
PC817 Optotransistor
Description: Used for isolating different sections of the circuit.
Pins: Anode, Cathode, Collector, Emitter
Mosfet IRF4905
Description: P-channel MOSFET used for switching.
Pins: G, D, S

## Circuit Architecture & Safety Features

### Fan Control (High-Side P-Channel MOSFET Switching)
The fan uses **high-side switching** with a P-channel MOSFET (IRF4905) controlled via PC817 optocoupler isolation:
- **Boot Safety**: During ESP8266 boot, GPIO15 (D8) is LOW → optocoupler OFF → P-channel MOSFET OFF → fan has ZERO power
- **No Backfeed Risk**: Fan ground is permanently connected to system ground (not switched)
- **Galvanic Isolation**: PC817 optocoupler provides complete isolation between 3.3V and 12V domains
- **Fail-Safe Default**: 10kΩ pull-up resistor ensures MOSFET defaults to OFF state when optocoupler is inactive

### Pump Control (Low-Side N-Channel MOSFET Switching)
The pump uses **low-side switching** with an N-channel MOSFET:
- Controlled by NodeMCU D1
- Switches the ground path of the pump

### Common Ground Architecture
All grounds are connected to a common ground point (12V Power Supply -):
- NodeMCU GND
- Fan GND (permanently connected - NOT switched)
- Pump MOSFET Source
- DC-DC Converter Vin-
- PC817 Cathode and Emitter

This ensures stable voltage references and prevents floating voltages that could damage the ESP8266.

Wiring Details
NodeMCU
GND connected to Vout- of the DC-DC 12V-5V Converter and common ground (12V Power Supply -).
Vin connected to Vout+ of the DC-DC 12V-5V Converter.
D1 connected to pin1 of a 220 Ohm Resistor, pin2 connected to Gate of the N-Channel MOSFET (pump control with gate current limiting).
D5 connected to pin1 of a 220 Ohm Resistor (fan PWM control signal).
D8 connected to pin1 of a 220 Ohm Resistor (PC817 optocoupler for fan power control).
D2 connected to pin2 of a 330 Ohm Resistor (fan TACHO/SENSE input) - **Moved from D4 for Boot Safety**.
D6 connected to Pin 2 (in) of the Pushbutton.
D7 connected to DQ of both DS18B20 sensors.
3V3 connected to VDD of both DS18B20 sensors and pin2 of a 5000 Ohm Resistor.

N-Channel MOSFET (Pump Control - Low-Side Switching)
**Component:** IRLZ44N (Logic Level MOSFET)
Gate connected to NodeMCU D1 via 220 Ohm resistor (gate current limiting, reduces ringing).
Drain connected to Pump Negative (GND return).
Source connected to Common Ground (12V Power Supply -).

Pump Flyback Protection (Diode + Resistor Snubber)
To protect the MOSFET from inductive spikes:
**Diode:** Generic Rectifier (e.g., 1N4007)
**Resistor:** 10 Ohm
**Connection:**
- Diode Cathode (Striped end) -> +12V (Pump Positive)
- Diode Anode -> 10 Ohm Resistor -> MOSFET Drain
*(This creates a path for inductive current to recirculate when the pump turns off)*

DC-DC 12V-5V Converter
Vin+ connected to + of the 12V Power Supply, +12V of the OC-300T PUMP, and + of the Electrolytic Capacitor.
Vin- connected to Source of the MOSFET and - of the 12V Power Supply.

OC-300T PUMP
GND connected to MOSFET Drain.
+12V connected to +12V Power Supply.

Pushbutton
Pin 4 (out) connected to GND.
Pin 2 (in) connected to D6 of the NodeMCU.

ID-COOLING WF-14025-XT-BLACK PWM FAN (High-Side Switching)
GND (Pin 1) connected to common ground (12V Power Supply - / NodeMCU GND) - PERMANENT CONNECTION.
+12V (Pin 2) connected to D of the Mosfet IRF4905 (switched power).
SENSE/TACHO (Pin 3) connected to pin1 of a 330 Ohm Resistor, pin2 connected to **NodeMCU D2** (GPIO4).
PWM (Pin 4) connected to pin1 of a 220 Ohm Resistor, pin2 connected to NodeMCU D5.

PC817 Optocoupler (Fan Power Control Isolation)
Anode connected to pin2 of a 220 Ohm Resistor (from NodeMCU D8).
Cathode connected to common ground (NodeMCU GND).
Emitter connected to common ground (NodeMCU GND).
Collector connected to pin2 of a 10000 Ohm Resistor and G of the Mosfet IRF4905.

Mosfet IRF4905 (P-Channel Fan Power Control)
G (Gate) connected to PC817 Collector and 10000 Ohm pull-up resistor.
D (Drain) connected to Fan +12V (Pin 2).
S (Source) connected to +12V Power Supply.




