# Project Overview

This is an IoT project for a thermal cooler, specifically a fan controller. It is built using the PlatformIO ecosystem.

The hardware is based on an ESP8266 microcontroller (NodeMCU v2 board). The firmware, written in C++ with the Arduino framework, controls a fan using Pulse Width Modulation (PWM). A physical button is used to toggle the fan on and off.

The project is structured as a standard PlatformIO project:
- `src/main.cpp`: The main application firmware.
- `platformio.ini`: The project configuration file for PlatformIO.
- `lib/`: For project-specific libraries.
- `include/`: For project-specific header files.
- `test/`: For unit tests.

# Building and Running

This project uses PlatformIO for building and uploading the firmware.

## Build

To build the firmware:

```bash
platformio run
```

## Upload

To upload the firmware to the NodeMCU v2 board:

```bash
platformio run --target upload
```

## Monitor

To monitor the serial output from the device:

```bash
platformio device monitor
```

# Development Conventions

- The code is written in C++ using the Arduino framework.
- All source code should be placed in the `src` directory.
- Project-specific libraries should be placed in the `lib` directory.
- Header files can be placed in the `include` directory.
