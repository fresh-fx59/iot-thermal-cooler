#include <Arduino.h>
#include <control.h>
#include <ota.h>
#include <sensors.h>
#include <tacho.h>

// Version (must match git commit tag)
const char* VERSION = "v0.1.12";

// Pin definitions
const int FAN_PWM_PIN = 14;    // D5 - PWM speed control
const int FAN_ENABLE_PIN = 0;  // D3 - MOSFET gate control (main power switch)
const int BUTTON_PIN = 12;     // D6
const int MOTOR2_PWM_PIN = 5;  // D1 - Pump PWM control
const int FAN_TACHO_PIN = 2;   // D4 - Fan tachometer
const int DS18B20_PIN = 13;    // D7 - Temperature sensors (OneWire)
const int OPTO_ANODE_PIN = 15; // D8 - Optocoupler Anode Power
const int PWM_FREQUENCY = 25000;

// System state enum
enum SystemState {
  ALL_OFF = 0,          // Pump off, fan off
  PUMP_MAX = 1,         // Pump max, fan off
  PUMP_MAX_FAN_LOW = 2, // Pump max, fan low
  PUMP_MAX_FAN_MAX = 3  // Pump max, fan max
};

// Global variables
SystemState currentState = ALL_OFF; // Initial state: all off
unsigned long lastButtonPressTime = 0;
const unsigned long debounceDelay = 100; // Increased for better noise rejection
int lastButtonReading = HIGH;

// --- Motor Speed Control Variables ---
const int PUMP_MAX_SPEED = 255;
const int FAN_LOW_SPEED = 85; // Low speed ~33% PWM
const int FAN_MAX_SPEED = 255;

// Variables used for serial command control
int fanPwmValue = 180;  // Default speed for Fan 1 (70%)
int pumpPwmValue = 255; // Pump runs at full speed only (not PWM controllable)

// --- Dashboard Control State Variables ---
bool pumpEnabled = false;
bool fanEnabled = false;

// --- Component Instances ---
TemperatureSensors *tempSensors = nullptr;
TachoMonitor *tachoMonitor = nullptr;
AutoController *autoController = nullptr;

// Control mode enum
enum ControlMode {
  MODE_BUTTON, // Original state machine via button
  MODE_MANUAL, // Web dashboard manual control
  MODE_AUTO    // Automatic temperature-based control
};

ControlMode controlMode = MODE_BUTTON;

void advanceSystemState();
void applySystemState();
void checkSerialCommands();
void setFanOperation(int speed);

void setup() {
  Serial.begin(9600);
  Serial.println("ESP8266 Thermal Cooler Controller");
  Serial.println("----------------------------------");
  Serial.println("Button: Cycle through system states");
  Serial.println("Manual Override Commands:");
  Serial.println("  s1 <0-255> - Set Fan Speed (bypasses state machine)");
  Serial.println("  s2 <0-255> - Set Pump Speed (bypasses state machine)");
  Serial.println("----------------------------------");

  pinMode(FAN_PWM_PIN, OUTPUT);
  pinMode(FAN_ENABLE_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(MOTOR2_PWM_PIN, OUTPUT);
  // Power up optocouplers (D8) - Initially OFF
  pinMode(OPTO_ANODE_PIN, OUTPUT);
  digitalWrite(OPTO_ANODE_PIN, LOW);
  pinMode(FAN_TACHO_PIN, INPUT_PULLUP);

  analogWriteFreq(PWM_FREQUENCY);
  analogWriteRange(255);

  // Ensure fans are OFF initially
  digitalWrite(FAN_ENABLE_PIN,
               LOW); // MOSFET off (fans completely disconnected)
  analogWrite(FAN_PWM_PIN, 0);
  analogWrite(MOTOR2_PWM_PIN, 0);

  // Initialize temperature sensors
  Serial.println();
  Serial.println("Initializing temperature sensors...");
  tempSensors = new TemperatureSensors(DS18B20_PIN);
  tempSensors->begin();

  // Initialize tachometer monitoring
  Serial.println("Initializing tachometer monitoring...");
  tachoMonitor = new TachoMonitor(FAN_TACHO_PIN);
  tachoMonitor->begin();

  // Initialize automatic controller
  Serial.println("Initializing automatic controller...");
  autoController = new AutoController();

  Serial.println("System initialized in ALL OFF state.");
  Serial.println("Press button to cycle: ALL OFF -> PUMP MAX -> PUMP MAX + FAN "
                 "LOW -> PUMP MAX + FAN MAX -> ALL OFF");

  // Connect to WiFi
  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, SSID_PASSWORD);

  int wifi_retry = 0;
  while (WiFi.status() != WL_CONNECTED && wifi_retry < 30) {
    delay(500);
    Serial.print(".");
    wifi_retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("✓ WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    // Setup OTA updates
    setupOta();
  } else {
    Serial.println();
    Serial.println("✗ WiFi connection failed!");
    Serial.println("Running in offline mode (no OTA updates available)");
  }
}

void loop() {
  // Handle OTA updates
  if (WiFi.status() == WL_CONNECTED) {
    loopOta();
  }

  // Update sensors
  tempSensors->update();

  // Update tachometers
  tachoMonitor->update();

  checkSerialCommands();

  // --- Button Handling ---
  int currentButtonReading = digitalRead(BUTTON_PIN);

  // Check for a falling edge (press)
  if (lastButtonReading == HIGH && currentButtonReading == LOW) {
    // Check if enough time has passed since the last valid press to ignore
    // noise
    if ((millis() - lastButtonPressTime) > debounceDelay) {
      controlMode = MODE_BUTTON; // Switch to button mode
      advanceSystemState();
      lastButtonPressTime = millis(); // Update the time of the valid press
    }
  }

  lastButtonReading = currentButtonReading;

  // --- Automatic Control Logic ---
  if (controlMode == MODE_AUTO && autoController->isEnabled()) {
    auto output =
        autoController->update(tempSensors->temp1, tempSensors->temp2);

    // Apply pump control
    if (output.pumpPwm > 0) {
      analogWrite(MOTOR2_PWM_PIN, output.pumpPwm);
      pumpEnabled = true;
      pumpPwmValue = output.pumpPwm;
    } else {
      analogWrite(MOTOR2_PWM_PIN, 0);
      pumpEnabled = false;
    }

    // Apply fan control
    if (output.fanEnable && output.fanPwm > 0) {
      setFanOperation(output.fanPwm);
      fanEnabled = true;
      fanPwmValue = output.fanPwm;
    } else {
      setFanOperation(0);
      fanEnabled = false;
    }
  }

  // --- Print sensor data and RPM every second ---
  static unsigned long lastPrintTime = 0;
  if (millis() - lastPrintTime >= 1000) {
    Serial.print("Temp1: ");
    Serial.print(tempSensors->temp1);
    Serial.print("°C, Temp2: ");
    Serial.print(tempSensors->temp2);
    Serial.print("°C | Fan RPM: ");
    Serial.println(tachoMonitor->fanRpm);
    lastPrintTime = millis();
  }
}

// Helper to safely sequence Fan and Optocoupler power
void setFanOperation(int speed) {
  speed = constrain(speed, 0, 255);

  // Invert PWM for optocoupler (optocoupler inverts the signal)
  int invertedSpeed = (speed > 0) ? (255 - speed) : 255;

  if (speed > 0) {
    // Turning ON (or changing speed)
    // If Optos are currently OFF, we perform the startup sequence
    if (digitalRead(OPTO_ANODE_PIN) == LOW) {
      digitalWrite(FAN_ENABLE_PIN, HIGH);
      analogWrite(FAN_PWM_PIN, invertedSpeed);
      delay(200); // Startup delay for optocouplers
      digitalWrite(OPTO_ANODE_PIN, HIGH);
    } else {
      // Already active, just update speed and ensure allowed
      digitalWrite(FAN_ENABLE_PIN, HIGH);
      analogWrite(FAN_PWM_PIN, invertedSpeed);
      digitalWrite(OPTO_ANODE_PIN, HIGH);
    }
  } else {
    // Turning OFF
    // Shutdown sequence: Optos OFF first, then Fan
    if (digitalRead(OPTO_ANODE_PIN) == HIGH) {
      digitalWrite(OPTO_ANODE_PIN, LOW);
      delay(200); // Shutdown delay
    }
    analogWrite(FAN_PWM_PIN, 255);
    digitalWrite(FAN_ENABLE_PIN, LOW);
  }
}

// Advance to the next system state (called by button press or thermal sensors)
void advanceSystemState() {
  // Cycle through states: 0 -> 1 -> 2 -> 3 -> 0
  currentState = static_cast<SystemState>((currentState + 1) % 4);
  applySystemState();
}

// Apply the current system state to hardware (sets PWM values)
void applySystemState() {
  switch (currentState) {
  case ALL_OFF:
    Serial.println("State: ALL OFF");
    setFanOperation(0);             // Fan off sequenced
    analogWrite(MOTOR2_PWM_PIN, 0); // Pump off
    break;

  case PUMP_MAX:
    Serial.println("State: PUMP MAX");
    setFanOperation(0);                          // Fan off sequenced
    analogWrite(MOTOR2_PWM_PIN, PUMP_MAX_SPEED); // Pump max
    break;

  case PUMP_MAX_FAN_LOW:
    Serial.println("State: PUMP MAX + FAN LOW");
    analogWrite(MOTOR2_PWM_PIN, PUMP_MAX_SPEED); // Pump max
    setFanOperation(FAN_LOW_SPEED);              // Fan low sequenced
    break;

  case PUMP_MAX_FAN_MAX:
    Serial.println("State: PUMP MAX + FAN MAX");
    analogWrite(MOTOR2_PWM_PIN, PUMP_MAX_SPEED); // Pump max
    setFanOperation(FAN_MAX_SPEED);              // Fan max sequenced
    break;
  }
}

void checkSerialCommands() {
  static char command[32];
  static uint8_t command_index = 0;

  while (Serial.available() > 0) {
    char c = Serial.read();

    // Process command when a newline or carriage return is received
    if (c == '\n' || c == '\r') {
      if (command_index > 0) {         // Make sure command is not empty
        command[command_index] = '\0'; // Null-terminate the string

        // Parse command
        char motor_id[3];
        int pwm_value;
        if (sscanf(command, "%s %d", motor_id, &pwm_value) == 2) {
          if (strcmp(motor_id, "s1") == 0) {
            fanPwmValue = constrain(pwm_value, 0, 255);
            Serial.print("Manual override: Setting Fan speed to ");
            Serial.println(fanPwmValue);
            // Use sequenced helper
            setFanOperation(fanPwmValue);
          } else if (strcmp(motor_id, "s2") == 0) {
            pumpPwmValue = constrain(pwm_value, 0, 255);
            Serial.print("Manual override: Setting Pump speed to ");
            Serial.println(pumpPwmValue);
            // Enable MOSFET if setting non-zero speed
            if (pumpPwmValue > 0) {
              digitalWrite(FAN_ENABLE_PIN, HIGH);
            }
            analogWrite(MOTOR2_PWM_PIN, pumpPwmValue);
          } else {
            Serial.println("Unknown command. Use s1 or s2.");
          }
        } else {
          Serial.println(
              "Invalid command format. Use: s1 <0-255> or s2 <0-255>");
        }
      }
      // Reset for the next command
      command_index = 0;
    }
    // Add printable characters to the buffer
    else if (isPrintable(c) && command_index < sizeof(command) - 1) {
      command[command_index++] = c;
    }
  }
}