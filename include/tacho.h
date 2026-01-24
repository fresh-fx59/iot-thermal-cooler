#ifndef TACHO_H
#define TACHO_H

#include <Arduino.h>

// Fan tachometer
volatile unsigned long fanTachoPulseCount = 0;
void IRAM_ATTR fanTachoIsr() {
  fanTachoPulseCount++;
}

class TachoMonitor {
private:
  int fanTachoPin;
  int pulsesPerRevolution;
  unsigned long lastUpdateTime;

public:
  int fanRpm = 0;

  TachoMonitor(int fanPin, int ppr = 2)
    : fanTachoPin(fanPin),
      pulsesPerRevolution(ppr), lastUpdateTime(0) {}

  void begin() {
    pinMode(fanTachoPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(fanTachoPin), fanTachoIsr, FALLING);
  }

  void update() {
    if (millis() - lastUpdateTime >= 1000) {
      // Safely read pulse counts
      noInterrupts();
      unsigned long fanPulses = fanTachoPulseCount;
      fanTachoPulseCount = 0;
      interrupts();

      // Calculate RPM
      fanRpm = (fanPulses * 60) / pulsesPerRevolution;

      lastUpdateTime = millis();
    }
  }
};

#endif // TACHO_H
