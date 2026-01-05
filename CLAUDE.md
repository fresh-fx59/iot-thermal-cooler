# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an IoT thermal cooler fan controller built on ESP8266 (NodeMCU v2). The firmware controls two fans via PWM with button toggling and serial command interface. Motor 2 includes tachometer feedback for RPM monitoring.

## Build System

PlatformIO-based project targeting ESP8266 with Arduino framework.

### Build Commands

```bash
# Build firmware
platformio run

# Upload to NodeMCU v2
platformio run --target upload

# Monitor serial output (9600 baud, UTF-8)
platformio device monitor

# Build + upload + monitor in one command
platformio run --target upload && platformio device monitor
```

## Hardware Configuration

- **Platform**: ESP8266 (NodeMCU v2)
- **PWM Frequency**: 25kHz
- **PWM Range**: 0-255 (8-bit)

### Pin Mappings

- **FAN_PWM_PIN**: GPIO 14 (D5) - Fan 1 speed control
- **MOTOR2_PWM_PIN**: GPIO 5 (D1) - Fan 2 speed control
- **MOTOR2_TACHO_PIN**: GPIO 4 (D2) - Fan 2 tachometer input (interrupt-driven)
- **BUTTON_PIN**: GPIO 12 (D6) - Toggle button with internal pullup

## Architecture

### Main Components

**Control Flow** (src/main.cpp):
- Main loop polls serial commands and button state
- Button uses edge detection with 100ms debounce
- Both fans toggle together via `toggleFan()`
- Independent PWM speed control per fan

**RPM Monitoring**:
- Motor 2 tacho uses falling-edge interrupt (`tachoIsr()`)
- Pulse counting with `volatile` counter for ISR safety
- RPM calculated every 1 second: `(pulses * 60) / pulsesPerRevolution`
- Interrupt temporarily detached during multi-byte read to prevent race conditions
- Default: 2 pulses per revolution (adjust `pulsesPerRevolution` for your motor)

**Serial Command Interface**:
- Commands: `s1 <0-255>` (Fan 1 speed), `s2 <0-255>` (Fan 2 speed)
- Speed changes apply immediately if fans are on, otherwise stored for next power-on
- Static buffer (32 bytes) with overflow protection
- Input validated with `constrain()`

### State Management

- `fanState`: Boolean, both fans on/off together
- `fanPwmValue`: Fan 1 default speed 180 (~70%)
- `motor2PwmValue`: Fan 2 default speed 128 (~50%)
- Speed settings persist across on/off toggles

## Development Notes

### ISR Considerations

The tacho ISR (`tachoIsr()`) is marked `IRAM_ATTR` to place it in RAM for ESP8266 interrupt handling. When reading `tachoPulseCount`, always detach/reattach the interrupt or use `noInterrupts()`/`interrupts()` critical sections to prevent data corruption.

### Serial Monitor

Monitor encoding is UTF-8. Baud rate is 9600. RPM readings print every second when Motor 2 is running.

### Debouncing

Button debounce is 100ms. If experiencing false triggers, increase `debounceDelay`. The current implementation uses edge detection (not state-based debouncing).
