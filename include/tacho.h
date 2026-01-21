#ifndef TACHO_H
#define TACHO_H

#include <Arduino.h>

// Pump tachometer
volatile unsigned long pumpTachoPulseCount = 0;
void IRAM_ATTR pumpTachoIsr() {
  pumpTachoPulseCount++;
}

// Fan tachometer
volatile unsigned long fanTachoPulseCount = 0;
void IRAM_ATTR fanTachoIsr() {
  fanTachoPulseCount++;
}

class TachoMonitor {
private:
  int pumpTachoPin;
  int fanTachoPin;
  int pulsesPerRevolution;
  unsigned long lastUpdateTime;

public:
  int pumpRpm = 0;
  int fanRpm = 0;

  TachoMonitor(int pumpPin, int fanPin, int ppr = 2)
    : pumpTachoPin(pumpPin), fanTachoPin(fanPin),
      pulsesPerRevolution(ppr), lastUpdateTime(0) {}

  void begin() {
    pinMode(pumpTachoPin, INPUT_PULLUP);
    pinMode(fanTachoPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(pumpTachoPin), pumpTachoIsr, FALLING);
    attachInterrupt(digitalPinToInterrupt(fanTachoPin), fanTachoIsr, FALLING);
  }

  void update() {
    if (millis() - lastUpdateTime >= 1000) {
      // Safely read pulse counts
      noInterrupts();
      unsigned long pumpPulses = pumpTachoPulseCount;
      unsigned long fanPulses = fanTachoPulseCount;
      pumpTachoPulseCount = 0;
      fanTachoPulseCount = 0;
      interrupts();

      // Calculate RPM
      pumpRpm = (pumpPulses * 60) / pulsesPerRevolution;
      fanRpm = (fanPulses * 60) / pulsesPerRevolution;

      lastUpdateTime = millis();
    }
  }
};

#endif // TACHO_H
