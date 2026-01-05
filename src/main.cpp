#include <Arduino.h>

// Pin definitions
const int FAN_PWM_PIN = 14;     // D5 - PWM speed control
const int BUTTON_PIN = 12;      // D6
const int MOTOR2_PWM_PIN = 5;   // D1
const int MOTOR2_TACHO_PIN = 4; // D2
const int PWM_FREQUENCY = 1000;  // Changed from 25000Hz to 1000Hz for pump compatibility

// Global variables
bool fanState = false;
unsigned long lastButtonPressTime = 0;
const unsigned long debounceDelay = 100; // Increased for better noise rejection
int lastButtonReading = HIGH;

// --- Motor Speed Control Variables ---
int fanPwmValue = 180;    // Default speed for Fan 1 (70%)
int motor2PwmValue = 255; // Pump runs at full speed only (not PWM controllable)

// --- Motor 2 Tacho Variables ---
// This stores the number of pulses from the motor's tacho output.
// It's 'volatile' because it is modified by an Interrupt Service Routine (ISR).
volatile unsigned long tachoPulseCount = 0;
unsigned long lastRpmCheckTime = 0;
// IMPORTANT: Adjust this value to match your motor's specification (pulses per single revolution).
const int pulsesPerRevolution = 2; 
int motorRpm = 0;


void toggleFan();
void checkSerialCommands();

// --- Interrupt Service Routine for Tacho ---
// This function is called automatically every time the tacho pin detects a falling edge.
// IRAM_ATTR is used to place the function in RAM for faster execution on ESP8266.
void IRAM_ATTR tachoIsr() {
  tachoPulseCount++;
}


void setup() {
  Serial.begin(9600);
  Serial.println("ESP8266 + MOSFET Fan Controller");
  Serial.println("---------------------------------");
  Serial.println("Commands:");
  Serial.println("  s1 <0-255> - Set Fan 1 Speed");
  Serial.println("  s2 <0-255> - Set Fan 2 Speed");
  Serial.println("---------------------------------");
  
  pinMode(FAN_PWM_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(MOTOR2_PWM_PIN, OUTPUT);
  pinMode(MOTOR2_TACHO_PIN, INPUT_PULLUP);
  
  analogWriteFreq(PWM_FREQUENCY);
  analogWriteRange(255);
  
  // Ensure fans are OFF initially
  analogWrite(FAN_PWM_PIN, 0);
  analogWrite(MOTOR2_PWM_PIN, 0);
  
  // Attach interrupt to the tacho pin
  attachInterrupt(digitalPinToInterrupt(MOTOR2_TACHO_PIN), tachoIsr, FALLING);
  
  Serial.println("Press button to toggle fan.");
}

void loop() {
  checkSerialCommands();
  
  // --- Button Handling ---
  int currentButtonReading = digitalRead(BUTTON_PIN);

  // Check for a falling edge (press)
  if (lastButtonReading == HIGH && currentButtonReading == LOW) {
    // Check if enough time has passed since the last valid press to ignore noise
    if ((millis() - lastButtonPressTime) > debounceDelay) {
      toggleFan();
      lastButtonPressTime = millis(); // Update the time of the valid press
    }
  }

  lastButtonReading = currentButtonReading;
  
  // --- RPM Calculation for Motor 2 ---
  // Calculate and print the RPM every second
  if (millis() - lastRpmCheckTime >= 1000) {
    // Temporarily detach the interrupt to safely read the multi-byte tachoPulseCount variable
    detachInterrupt(digitalPinToInterrupt(MOTOR2_TACHO_PIN));
    
    // Calculate RPM: (pulses / pulses_per_revolution) * 60 seconds
    motorRpm = (tachoPulseCount * 60) / pulsesPerRevolution;
    
    // Reset pulse count for the next interval
    tachoPulseCount = 0;
    
    // Re-attach the interrupt
    attachInterrupt(digitalPinToInterrupt(MOTOR2_TACHO_PIN), tachoIsr, FALLING);
    
    lastRpmCheckTime = millis();
    
    Serial.print("Motor 2 Speed: ");
    Serial.print(motorRpm);
    Serial.println(" RPM");
  }
}

void toggleFan() {
  fanState = !fanState;
  
  if (fanState) {
    Serial.println("Fans ON");
    analogWrite(FAN_PWM_PIN, fanPwmValue);
    analogWrite(MOTOR2_PWM_PIN, motor2PwmValue);
  } else {
    Serial.println("Fans OFF");
    analogWrite(FAN_PWM_PIN, 0);
    analogWrite(MOTOR2_PWM_PIN, 0);
  }
}

void checkSerialCommands() {
  static char command[32];
  static uint8_t command_index = 0;

  while (Serial.available() > 0) {
    char c = Serial.read();

    // Process command when a newline or carriage return is received
    if (c == '\n' || c == '\r') {
      if (command_index > 0) { // Make sure command is not empty
        command[command_index] = '\0'; // Null-terminate the string

        // Parse command
        char motor_id[3];
        int pwm_value;
        if (sscanf(command, "%s %d", motor_id, &pwm_value) == 2) {
          if (strcmp(motor_id, "s1") == 0) {
            fanPwmValue = constrain(pwm_value, 0, 255);
            Serial.print("Setting Fan 1 speed to ");
            Serial.println(fanPwmValue);
            if (fanState) {
              analogWrite(FAN_PWM_PIN, fanPwmValue);
            }
          } else if (strcmp(motor_id, "s2") == 0) {
            // Pump only works at full speed or off (0)
            if (pwm_value > 0 && pwm_value < 200) {
              Serial.println("Warning: Pump requires PWM >= 200 to run. Setting to 255 (full speed).");
              motor2PwmValue = 255;
            } else {
              motor2PwmValue = constrain(pwm_value, 0, 255);
            }
            Serial.print("Setting Pump speed to ");
            Serial.println(motor2PwmValue);
            if (fanState) {
              analogWrite(MOTOR2_PWM_PIN, motor2PwmValue);
            }
          } else {
            Serial.println("Unknown command. Use s1 or s2.");
          }
        } else {
          Serial.println("Invalid command format. Use: s1 <0-255> or s2 <0-255>");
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