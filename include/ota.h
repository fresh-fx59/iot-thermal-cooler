#ifndef OTA_H
#define OTA_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <secret.h>
#include <sensors.h>
#include <tacho.h>
#include <control.h>
#include <dashboard_html.h>

// Forward declarations for accessing main.cpp variables
extern const char* VERSION;
extern TemperatureSensors* tempSensors;
extern TachoMonitor* tachoMonitor;
extern AutoController* autoController;
extern bool pumpEnabled;
extern int pumpPwmValue;
extern bool fanEnabled;
extern int fanPwmValue;
extern const int FAN_ENABLE_PIN;
extern const int FAN_PWM_PIN;
extern const int MOTOR2_PWM_PIN;
extern void setFanOperation(int speed); // Forward declaration for fan control helper

// OTA configuration
const char* OTA_HOSTNAME = "esp8266-thermal-cooler";
const char* update_path = "/firmware";
const char* update_username = OTA_USER;
const char* update_password = OTA_PASSWORD;

// Web server instance
ESP8266WebServer httpServer(80);
ESP8266HTTPUpdateServer httpUpdater;

// HTML page for firmware update success
const char* updateSuccessPage =
R"(<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <title>Update Success</title>
  <meta http-equiv="refresh" content="10;url=/">
  <style>
    body { font-family: Arial, sans-serif; margin: 40px; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); text-align: center; min-height: 100vh; display: flex; align-items: center; justify-content: center; }
    .container { background: white; padding: 40px; border-radius: 12px; box-shadow: 0 20px 60px rgba(0,0,0,0.3); max-width: 500px; }
    .success { color: #4CAF50; font-size: 48px; }
  </style>
</head>
<body>
<div class="container">
  <div class="success">✓</div>
  <h1>Update Successful!</h1>
  <p>Device is rebooting...</p>
  <p>This page will redirect in 10 seconds.</p>
</div>
</body>
</html>)";

// Home page
void handleRoot() {
  String html = R"(<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <title>Thermal Cooler Controller</title>
  <style>
    body { font-family: Arial, sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; display: flex; align-items: center; justify-content: center; }
    .container { background: white; padding: 40px; border-radius: 12px; box-shadow: 0 20px 60px rgba(0,0,0,0.3); max-width: 500px; width: 100%; }
    h1 { color: #333; margin-bottom: 10px; }
    .version { text-align: center; color: #999; font-size: 12px; margin-bottom: 20px; }
    .info { background: #e3f2fd; padding: 15px; border-radius: 4px; margin: 20px 0; border-left: 4px solid #2196F3; color: #1565c0; font-size: 14px; }
    a { display: inline-block; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; padding: 12px 30px; border-radius: 4px; text-decoration: none; font-weight: bold; margin: 10px 5px; }
    a:hover { opacity: 0.9; }
  </style>
</head>
<body>
  <div class="container">
    <h1>🌡️ Thermal Cooler Controller</h1>
    <div class="version">)" + String(VERSION) + R"(</div>
    <div class="info">
      <strong>Device:</strong> ESP8266 Thermal Cooler<br>
      <strong>Platform:</strong> NodeMCU v2<br>
      <strong>IP:</strong> )" + WiFi.localIP().toString() + R"(<br>
      <strong>WiFi:</strong> )" + String(WiFi.RSSI()) + R"( dBm
    </div>
    <div style="text-align: center;">
      <a href="/dashboard">📊 Dashboard</a>
      <a href="/firmware">🔧 Firmware Update</a>
      <a href="/status">📈 Status</a>
    </div>
  </div>
</body>
</html>)";

  httpServer.send(200, "text/html", html);
}

// Status endpoint
void handleStatus() {
  String json = "{";
  json += "\"version\":\"" + String(VERSION) + "\",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"chip_id\":\"" + String(ESP.getChipId(), HEX) + "\",";
  json += "\"cpu_freq\":" + String(ESP.getCpuFreqMHz()) + ",";
  json += "\"wifi_rssi\":" + String(WiFi.RSSI());
  json += "}";
  httpServer.send(200, "application/json", json);
}

// Dashboard page - serve from LittleFS with PROGMEM fallback
void handleDashboard() {
  // Try to serve from LittleFS first
  if (LittleFS.exists("/dashboard.html")) {
    File file = LittleFS.open("/dashboard.html", "r");
    if (file) {
      httpServer.streamFile(file, "text/html");
      file.close();
      return;
    }
  }

  // Fallback to PROGMEM if file not found
  Serial.println("Dashboard not found in LittleFS, using PROGMEM fallback");
  httpServer.setContentLength(CONTENT_LENGTH_UNKNOWN);
  httpServer.send(200, "text/html", "");
  httpServer.sendContent_P(DASHBOARD_HTML_PART1);
  httpServer.sendContent_P(DASHBOARD_HTML_PART2);
  httpServer.sendContent_P(DASHBOARD_HTML_PART3);
  httpServer.sendContent_P(DASHBOARD_JS);
  httpServer.sendContent("");
}

// API: GET /api/sensors - Return sensor data
void handleApiSensors() {
  StaticJsonDocument<256> doc;
  doc["temp1"] = tempSensors->temp1;
  doc["temp2"] = tempSensors->temp2;
  doc["fanRpm"] = tachoMonitor->fanRpm;
  // pumpRpm removed: pump has no tacho input (removed in v0.1.3 due to +12v vulnerability)
  doc["timestamp"] = millis();

  String response;
  serializeJson(doc, response);
  httpServer.send(200, "application/json", response);
}

// API: GET /api/state - Return system state
void handleApiState() {
  StaticJsonDocument<512> doc;
  doc["pumpEnabled"] = pumpEnabled;
  doc["pumpPwm"] = pumpPwmValue;
  doc["fanEnabled"] = fanEnabled;
  doc["fanPwm"] = fanPwmValue;
  doc["autoMode"] = autoController->isEnabled();

  JsonObject autoConfig = doc.createNestedObject("autoConfig");
  auto config = autoController->getConfig();
  autoConfig["temp1_low"] = config.temp1_threshold_low;
  autoConfig["temp1_high"] = config.temp1_threshold_high;
  autoConfig["temp2_low"] = config.temp2_threshold_low;
  autoConfig["temp2_high"] = config.temp2_threshold_high;
  autoConfig["hysteresis"] = config.hysteresis;

  String response;
  serializeJson(doc, response);
  httpServer.send(200, "application/json", response);
}

// API: POST /api/pump - Control pump
void handleApiPump() {
  if (httpServer.method() != HTTP_POST) {
    httpServer.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, httpServer.arg("plain"));

  if (error) {
    httpServer.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  pumpEnabled = doc["enabled"] | pumpEnabled;
  pumpPwmValue = doc["pwm"] | pumpPwmValue;
  pumpPwmValue = constrain(pumpPwmValue, 0, 255);

  if (pumpEnabled && pumpPwmValue > 0) {
    analogWrite(MOTOR2_PWM_PIN, pumpPwmValue);
  } else {
    analogWrite(MOTOR2_PWM_PIN, 0);
    pumpEnabled = false;
  }

  httpServer.send(200, "application/json", "{\"success\":true,\"message\":\"Pump updated\"}");
}

// API: POST /api/fan - Control fan
void handleApiFan() {
  if (httpServer.method() != HTTP_POST) {
    httpServer.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, httpServer.arg("plain"));

  if (error) {
    httpServer.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  if (doc.containsKey("enabled")) {
    fanEnabled = doc["enabled"];
  }
  if (doc.containsKey("pwm")) {
    fanPwmValue = doc["pwm"];
    fanPwmValue = constrain(fanPwmValue, 0, 255);
  }

  // Use setFanOperation() for proper optocoupler sequencing
  if (fanEnabled && fanPwmValue > 0) {
    setFanOperation(fanPwmValue);
  } else {
    setFanOperation(0);
    fanEnabled = false;
  }

  httpServer.send(200, "application/json", "{\"success\":true,\"message\":\"Fan updated\"}");
}

// API: POST /api/fan/adjust - Adjust fan speed
void handleApiFanAdjust() {
  if (httpServer.method() != HTTP_POST) {
    httpServer.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, httpServer.arg("plain"));

  if (error) {
    httpServer.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  String direction = doc["direction"] | "up";

  if (direction == "up") {
    fanPwmValue = constrain(fanPwmValue + 10, 0, 255);
  } else if (direction == "down") {
    fanPwmValue = constrain(fanPwmValue - 10, 0, 255);
  }

  // Use setFanOperation() for proper optocoupler sequencing
  if (fanEnabled && fanPwmValue > 0) {
    setFanOperation(fanPwmValue);
  } else if (fanPwmValue == 0) {
    setFanOperation(0);
  }

  String response = "{\"success\":true,\"newPwm\":" + String(fanPwmValue) + "}";
  httpServer.send(200, "application/json", response);
}

// API: POST /api/auto - Toggle automatic mode
void handleApiAuto() {
  if (httpServer.method() != HTTP_POST) {
    httpServer.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
    return;
  }

  StaticJsonDocument<128> doc;
  DeserializationError error = deserializeJson(doc, httpServer.arg("plain"));

  if (error) {
    httpServer.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  bool enabled = doc["enabled"] | false;
  autoController->setEnabled(enabled);

  String response = "{\"success\":true,\"autoMode\":" + String(enabled ? "true" : "false") + "}";
  httpServer.send(200, "application/json", response);
}

// API: POST /api/config - Update temperature thresholds
void handleApiConfig() {
  if (httpServer.method() != HTTP_POST) {
    httpServer.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
    return;
  }

  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, httpServer.arg("plain"));

  if (error) {
    httpServer.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  AutoControlConfig config = autoController->getConfig();

  if (doc.containsKey("temp1_low")) config.temp1_threshold_low = doc["temp1_low"];
  if (doc.containsKey("temp1_high")) config.temp1_threshold_high = doc["temp1_high"];
  if (doc.containsKey("temp2_low")) config.temp2_threshold_low = doc["temp2_low"];
  if (doc.containsKey("temp2_high")) config.temp2_threshold_high = doc["temp2_high"];

  autoController->setConfig(config);

  httpServer.send(200, "application/json", "{\"success\":true}");
}

void setupOta() {
  Serial.println();
  Serial.println("=================================");
  Serial.println("Setting up OTA Web Server...");
  Serial.println("=================================");

  // Initialize LittleFS
  Serial.print("Mounting LittleFS... ");
  if (LittleFS.begin()) {
    Serial.println("OK");

    // Get filesystem info
    FSInfo fs_info;
    LittleFS.info(fs_info);
    Serial.print("LittleFS total: ");
    Serial.print(fs_info.totalBytes);
    Serial.print(" bytes, used: ");
    Serial.print(fs_info.usedBytes);
    Serial.println(" bytes");

    // Check if dashboard exists
    if (LittleFS.exists("/dashboard.html")) {
      Serial.println("✓ Dashboard found in LittleFS");
    } else {
      Serial.println("⚠ Dashboard not in LittleFS, will use PROGMEM fallback");
    }
  } else {
    Serial.println("FAILED");
    Serial.println("⚠ LittleFS mount failed, will use PROGMEM fallback");
  }

  // Start mDNS
  if (MDNS.begin(OTA_HOSTNAME)) {
    Serial.println("✓ mDNS responder started");
  } else {
    Serial.println("ERROR: mDNS responder failed!");
  }

  // Setup HTTP Update Server with authentication
  httpUpdater.setup(&httpServer, update_path, update_username, update_password);

  // Serve home page
  httpServer.on("/", HTTP_GET, handleRoot);

  // Status endpoint
  httpServer.on("/status", HTTP_GET, handleStatus);

  // Dashboard
  httpServer.on("/dashboard", HTTP_GET, handleDashboard);

  // API endpoints
  httpServer.on("/api/sensors", HTTP_GET, handleApiSensors);
  httpServer.on("/api/state", HTTP_GET, handleApiState);
  httpServer.on("/api/pump", HTTP_POST, handleApiPump);
  httpServer.on("/api/fan", HTTP_POST, handleApiFan);
  httpServer.on("/api/fan/adjust", HTTP_POST, handleApiFanAdjust);
  httpServer.on("/api/auto", HTTP_POST, handleApiAuto);
  httpServer.on("/api/config", HTTP_POST, handleApiConfig);

  // Handle 404
  httpServer.onNotFound([]() {
    httpServer.send(404, "text/plain", "Not Found");
  });

  httpServer.begin();
  MDNS.addService("http", "tcp", 80);

  Serial.println("=================================");
  Serial.println("Web Control Server Ready!");
  Serial.printf("Control Panel: http://%s.local\n", OTA_HOSTNAME);
  Serial.print("Or: http://");
  Serial.print(WiFi.localIP());
  Serial.println();
  Serial.printf("Firmware Update: http://%s.local/firmware\n", OTA_HOSTNAME);
  Serial.printf("Username: %s\n", update_username);
  Serial.printf("Password: %s\n", update_password);
  Serial.println("=================================");
}

void loopOta() {
  httpServer.handleClient();
  MDNS.update();
}

#endif // OTA_H
