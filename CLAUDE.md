# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an IoT thermal cooler controller built on ESP8266 (NodeMCU v2). The system controls a water pump and PWM fan with multiple control modes: button cycling, manual web dashboard, and automatic temperature-based operation. Includes OTA firmware updates, real-time sensor monitoring via web interface, and RPM feedback.

## Development Workflow

### Automatic Commits and Versioning

**IMPORTANT**: When completing any bug fix, feature implementation, or code change requested by the user, AUTOMATICALLY create a git commit with version increment. Do NOT ask for permission - just do it.

**Versioning Scheme**:
- Use semantic versioning: `v[MAJOR].[MINOR].[PATCH]`
- Current version can be found from the most recent git commit message
- For bug fixes and minor changes: increment PATCH version (e.g., v0.1.5 → v0.1.6)
- For new features: increment MINOR version (e.g., v0.1.5 → v0.2.0)
- For breaking changes: increment MAJOR version (e.g., v0.1.5 → v1.0.0)

**Commit Message Format**:
```
v[VERSION]: [concise description in lowercase]
```

**Workflow Steps** (execute automatically after completing changes):
1. Determine the next version number by checking latest commit
2. Update the VERSION constant in `src/main.cpp` to match the new version
3. Stage only the files you modified: `git add <specific-files>`
4. Create commit with format: `git commit -m "v[VERSION]: [description]"`
5. Include co-authored-by line in commit message
6. Inform user that changes are committed with version number
7. **CRITICAL: DO NOT push to remote unless user explicitly requests it**

**Examples**:
- Bug fix: `v0.1.6: fix fan speed control in web api using setFanOperation`
- Feature: `v0.2.0: add mqtt integration for remote monitoring`
- Breaking: `v1.0.0: migrate from esp8266 to esp32 platform`

**Version Display**:
- Version is defined in `src/main.cpp` as `const char* VERSION = "v0.1.8";`
- Displayed on home page (root endpoint) below the title
- Available via `/status` API endpoint in JSON response
- CRITICAL: Always update VERSION constant in main.cpp when incrementing version

## Build System

PlatformIO-based project targeting ESP8266 with Arduino framework.

### Build Commands

```bash
# Build firmware
platformio run

# Upload to NodeMCU v2 (first time - via USB)
platformio run --target upload

# Monitor serial output (9600 baud, UTF-8)
platformio device monitor

# Build + upload + monitor in one command
platformio run --target upload && platformio device monitor

# Upload via OTA (after first upload - wireless)
platformio run --target upload --upload-port esp8266-thermal-cooler.local

# Upload filesystem (dashboard HTML)
platformio run --target uploadfs
```

## Hardware Configuration

- **Platform**: ESP8266 (NodeMCU v2)
- **PWM Frequency**: 25kHz
- **PWM Range**: 0-255 (8-bit)

### Pin Mappings

- **FAN_PWM_PIN**: GPIO 14 (D5) - Fan speed control via PWM
- **FAN_ENABLE_PIN**: GPIO 0 (D3) - MOSFET gate (main power switch)
- **MOTOR2_PWM_PIN**: GPIO 5 (D1) - Pump PWM control
- **FAN_TACHO_PIN**: GPIO 4 (D2) - Fan tachometer input (interrupt-driven)
- **BUTTON_PIN**: GPIO 12 (D6) - Toggle button with internal pullup
- **DS18B20_PIN**: GPIO 13 (D7) - Temperature sensors (OneWire bus)
- **OPTO_ANODE_PIN**: GPIO 15 (D8) - Optocoupler power control

### Important Hardware Notes

- Pump has no tachometer (removed in v0.1.3 due to +12V vulnerability on D2 pin)
- Fan requires startup sequence: Enable MOSFET → Set PWM → Delay 200ms → Power optocouplers
- Shutdown sequence: Disable optocouplers → Delay 200ms → Disable MOSFET → Zero PWM

## Architecture

### Control Modes (main.cpp:50-54)

Three independent control modes:

1. **MODE_BUTTON**: State machine cycling via physical button (ALL_OFF → PUMP_MAX → PUMP_MAX_FAN_LOW → PUMP_MAX_FAN_MAX)
2. **MODE_MANUAL**: Direct control via web dashboard REST API
3. **MODE_AUTO**: Temperature-based automatic control with hysteresis

Control modes are mutually exclusive. Button press always switches to MODE_BUTTON.

### System States (main.cpp:18-23)

```cpp
ALL_OFF = 0          // Pump off, fan off
PUMP_MAX = 1         // Pump max (255), fan off
PUMP_MAX_FAN_LOW = 2 // Pump max (255), fan low (85 PWM ≈ 33%)
PUMP_MAX_FAN_MAX = 3 // Pump max (255), fan max (255)
```

### Core Components

**main.cpp**: Main control loop
- Button debouncing (100ms) with falling-edge detection
- Serial command parser for manual override (`s1 <0-255>` for fan, `s2 <0-255>` for pump)
- Component initialization and mode orchestration
- Sensor data logging every 1 second

**sensors.h**: Temperature monitoring (TemperatureSensors class)
- Manages two DS18B20 sensors on OneWire bus
- 9-bit resolution (0.5°C, 93.75ms conversion)
- Asynchronous reading with 1-second interval
- Auto-discovery with address printing

**tacho.h**: RPM monitoring (TachoMonitor class)
- Interrupt-driven pulse counting (`IRAM_ATTR` for ESP8266)
- Default 2 pulses per revolution (configurable)
- Thread-safe read using `noInterrupts()`/`interrupts()`
- RPM calculation: `(pulses * 60) / pulsesPerRevolution`

**control.h**: Automatic temperature controller (AutoController class)
- Dual-threshold control (low = pump activation, high = fan activation)
- Hysteresis to prevent oscillation (default 2°C)
- Progressive fan speed based on temperature excess
- Returns `{pumpPwm, fanPwm, fanEnable}` structure

**ota.h**: WiFi, OTA updates, and web dashboard
- mDNS hostname: `esp8266-thermal-cooler.local`
- HTTP server with REST API for remote control
- LittleFS filesystem with PROGMEM fallback for dashboard
- Authenticated firmware upload endpoint
- Credentials stored in `include/secret.h` (gitignored)

### Web Dashboard API Endpoints

- **GET** `/api/sensors` - Temperature and RPM readings
- **GET** `/api/state` - System state (pump/fan status, auto mode config)
- **POST** `/api/pump` - Control pump (JSON: `{enabled, pwm}`)
- **POST** `/api/fan` - Control fan (JSON: `{enabled, pwm}`)
- **POST** `/api/fan/adjust` - Adjust fan speed (JSON: `{direction: "up"|"down"}`)
- **POST** `/api/auto` - Toggle automatic mode (JSON: `{enabled}`)
- **POST** `/api/config` - Update temperature thresholds (JSON: `{temp1_low, temp1_high, temp2_low, temp2_high}`)

### Critical Implementation Details

**ISR Safety (tacho.h)**:
- Tachometer ISR must use `IRAM_ATTR` to place code in RAM (ESP8266 requirement)
- Pulse count is `volatile` for ISR-main loop communication
- Always use critical sections when reading/resetting pulse count

**Fan Sequencing (main.cpp:209-236)**:
- `setFanOperation()` enforces startup/shutdown delays for optocouplers
- Prevents voltage spikes that could damage components
- Never manually control FAN_ENABLE_PIN outside this function

**WiFi Offline Mode**:
- Device continues full operation if WiFi fails during boot
- All local controls (button, serial) work without network
- OTA and web dashboard unavailable in offline mode

## Serial Command Interface

Commands: `s1 <0-255>` (Fan speed), `s2 <0-255>` (Pump speed)
- Commands are manual overrides that bypass state machine
- Input validated with `constrain()`
- 32-byte static buffer with overflow protection
- Commands recognized on newline or carriage return

## Configuration Files

**include/secret.h**: WiFi and OTA credentials (gitignored)
- `SSID`: WiFi network name
- `SSID_PASSWORD`: WiFi password
- `OTA_USER`: OTA update username
- `OTA_PASSWORD`: OTA update password

Template should define these constants for compilation.

## Version History Notes

- **v0.1.5**: Removed obsolete pumpRpm from API endpoint
- **v0.1.4**: Fixed fan low speed from 0 to 85 PWM for proper operation
- **v0.1.3**: Removed D2 pump tacho pin due to +12V vulnerability
- **v0.1.2**: Added optocoupler for fan PWM
- **v0.1.1**: Updated code to match schematic
