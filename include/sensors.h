#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

class TemperatureSensors {
private:
  OneWire* oneWire;
  DallasTemperature* sensors;
  DeviceAddress sensor1Address, sensor2Address;
  bool sensor1Found = false;
  bool sensor2Found = false;
  unsigned long lastReadTime = 0;
  const unsigned long readInterval = 1000; // 1 second

public:
  float temp1 = 0.0;
  float temp2 = 0.0;

  TemperatureSensors(int pin) {
    oneWire = new OneWire(pin);
    sensors = new DallasTemperature(oneWire);
  }

  void begin() {
    sensors->begin();

    int deviceCount = sensors->getDeviceCount();
    Serial.print("Found ");
    Serial.print(deviceCount);
    Serial.println(" DS18B20 sensors");

    if (deviceCount >= 1) {
      sensors->getAddress(sensor1Address, 0);
      sensor1Found = true;
      Serial.print("Sensor 1 address: ");
      printAddress(sensor1Address);
    }

    if (deviceCount >= 2) {
      sensors->getAddress(sensor2Address, 1);
      sensor2Found = true;
      Serial.print("Sensor 2 address: ");
      printAddress(sensor2Address);
    }

    // 9-bit resolution = 0.5°C, faster conversion (93.75ms)
    sensors->setResolution(9);
    sensors->setWaitForConversion(false); // Async mode
  }

  void update() {
    if (millis() - lastReadTime >= readInterval) {
      sensors->requestTemperatures();
      delay(100); // Wait for conversion (9-bit = 93.75ms max)

      if (sensor1Found) {
        float t = sensors->getTempC(sensor1Address);
        if (t != DEVICE_DISCONNECTED_C) {
          temp1 = t;
        }
      }

      if (sensor2Found) {
        float t = sensors->getTempC(sensor2Address);
        if (t != DEVICE_DISCONNECTED_C) {
          temp2 = t;
        }
      }

      lastReadTime = millis();
    }
  }

  bool areSensorsWorking() const {
    return sensor1Found || sensor2Found;
  }

private:
  void printAddress(DeviceAddress deviceAddress) {
    for (uint8_t i = 0; i < 8; i++) {
      if (deviceAddress[i] < 16) Serial.print("0");
      Serial.print(deviceAddress[i], HEX);
    }
    Serial.println();
  }
};

#endif // SENSORS_H
