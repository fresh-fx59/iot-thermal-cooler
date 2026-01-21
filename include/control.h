#ifndef CONTROL_H
#define CONTROL_H

#include <Arduino.h>

// Configuration structure
struct AutoControlConfig {
  bool enabled = false;
  float temp1_threshold_low = 30.0;    // °C - pump activates
  float temp1_threshold_high = 40.0;   // °C - fan activates
  float temp2_threshold_low = 35.0;    // °C
  float temp2_threshold_high = 45.0;   // °C
  float hysteresis = 2.0;              // °C - prevent rapid toggling
};

class AutoController {
private:
  AutoControlConfig config;
  bool pumpActive = false;
  bool fanActive = false;

public:
  void setConfig(const AutoControlConfig& newConfig) {
    config = newConfig;
  }

  AutoControlConfig getConfig() const {
    return config;
  }

  // Returns: {pumpPwm, fanPwm, fanEnable}
  struct ControlOutput {
    int pumpPwm;
    int fanPwm;
    bool fanEnable;
  };

  ControlOutput update(float temp1, float temp2) {
    if (!config.enabled) {
      return {0, 0, false}; // Manual mode
    }

    ControlOutput output = {0, 0, false};

    // Check if either sensor exceeds pump threshold
    if (temp1 >= config.temp1_threshold_low || temp2 >= config.temp2_threshold_low) {
      if (!pumpActive || temp1 >= (config.temp1_threshold_low - config.hysteresis)) {
        pumpActive = true;
        output.pumpPwm = 255; // Full speed
      }
    } else if (temp1 < (config.temp1_threshold_low - config.hysteresis) &&
               temp2 < (config.temp2_threshold_low - config.hysteresis)) {
      pumpActive = false;
    }

    // Check if either sensor exceeds fan threshold
    if (temp1 >= config.temp1_threshold_high || temp2 >= config.temp2_threshold_high) {
      if (!fanActive || temp1 >= (config.temp1_threshold_high - config.hysteresis)) {
        fanActive = true;
        output.fanEnable = true;

        // Progressive fan speed based on temperature
        float maxExcess = max(
          temp1 - config.temp1_threshold_high,
          temp2 - config.temp2_threshold_high
        );
        output.fanPwm = constrain(128 + (int)(maxExcess * 20), 128, 255);
      }
    } else if (temp1 < (config.temp1_threshold_high - config.hysteresis) &&
               temp2 < (config.temp2_threshold_high - config.hysteresis)) {
      fanActive = false;
    }

    if (pumpActive) output.pumpPwm = 255;
    if (fanActive) {
      output.fanEnable = true;
      if (output.fanPwm == 0) output.fanPwm = 128; // Minimum when active
    }

    return output;
  }

  bool isEnabled() const {
    return config.enabled;
  }

  void setEnabled(bool enabled) {
    config.enabled = enabled;
    if (!enabled) {
      pumpActive = false;
      fanActive = false;
    }
  }
};

#endif // CONTROL_H
