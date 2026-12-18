ESP8266 IoT thermal cooler: pump+fan PWM, 3 modes (button/manual/auto), OTA, web API, temp sensors, RPM monitor

AUTO-COMMIT: Commit when feature is implemented or fix is done (not on every file change). Steps: (1)get ver from latest commit (2)update VERSION in src/main.cpp (3)git add files (4)commit "v[VER]: desc" +coauthor (5)NO PUSH. SemVer: PATCH=bugfix, MINOR=feature, MAJOR=breaking. Ver location: src/main.cpp `const char* VERSION = "v0.1.x";` shown on homepage+/status

BUILD: platformio run|--target upload|device monitor|--target uploadfs|--upload-port esp8266-thermal-cooler.local

WIRING: Complete circuit diagram and component wiring details in README.md (includes schematic, component list, safety features)

HW: ESP8266 NodeMCU v2, PWM 25kHz 0-255. PINS: FAN_PWM=D5/GPIO14(to fan via 220Ω), FAN_POWER=D8/GPIO15(P-MOSFET IRF4905 via PC817), MOTOR2_PWM=D1/GPIO5(to pump N-MOSFET IRLZ44N gate via 220Ω), FAN_TACHO=D2/GPIO4(from fan via 330Ω, moved from D4 for boot safety), BUTTON=D6/GPIO12(pullup), DS18B20=D7/GPIO13(OneWire), RX/GPIO3(HARDWIRED TO 3.3V - defective pin workaround, serial RX disabled). HIGH-SIDE SWITCHING: PC817 optocoupler isolates 3.3V ESP8266 from 12V P-channel MOSFET gate. Fan GND permanently connected to system GND. D8→220Ω→PC817 LED controls IRF4905 gate via 10kΩ pull-up. Boot safe: D8 LOW→opto OFF→MOSFET OFF→fan has zero power. Pump: low-side N-MOSFET with flyback diode+10Ω snubber. NO pump tacho(v0.1.3 +12V vuln). Fan seq: analogWrite(D5,speed)→200ms→D8 HIGH(power on); off: D8 LOW(power off)→200ms→analogWrite(D5,0)

MODES(main.cpp enum ControlMode): MODE_BUTTON(button cycles states), MODE_MANUAL(web API), MODE_AUTO(temp+hysteresis). Mutex, button overrides. STATES(main.cpp enum SystemState): ALL_OFF=0, PUMP_MAX=1(255,0), PUMP_MAX_FAN_LOW=2(255,85), PUMP_MAX_FAN_MAX=3(255,255)

FILES: main.cpp(loop,button 100ms debounce,serial s1/s2 0-255,1s log). sensors.h(TemperatureSensors,2×DS18B20,9bit 0.5°C 93.75ms,async 1s). tacho.h(TachoMonitor,ISR IRAM_ATTR,2ppr,noInterrupts,RPM=(p*60)/ppr). control.h(AutoController,dual thresh,hysteresis 2°C,returns{pumpPwm,fanPwm,fanEnable}). ota.h(WiFi,mDNS esp8266-thermal-cooler.local,HTTP API,LittleFS+PROGMEM,auth upload,include/secret.h)

API: GET /api/sensors(temp,RPM), GET /api/state, POST /api/pump{enabled,pwm}, POST /api/fan{enabled,pwm}, POST /api/fan/adjust{direction:"up"|"down"}, POST /api/auto{enabled}, POST /api/config{temp1_low,temp1_high,temp2_low,temp2_high}

CRITICAL: HIGH-SIDE P-MOSFET PROTECTION - Fan uses P-channel MOSFET (IRF4905) controlled via PC817 optocoupler. Fan GND permanently connected to system GND (NOT switched). D8 controls fan +12V power via optocoupler→gate. BOOT SAFETY: D8 LOW during boot→optocoupler OFF→10kΩ pull-up keeps P-MOSFET gate HIGH→MOSFET OFF→fan has ZERO power→no +12V backfeed risk. setFanOperation() enforces safe seq: turn on=analogWrite(D5,speed)→200ms→D8 HIGH; turn off=D8 LOW→200ms→analogWrite(D5,0). Tacho on D2/GPIO4 (boot-safe pin, moved from D4/GPIO2). Tacho ISR=IRAM_ATTR,volatile,critical sections. WiFi offline OK(local button/serial work,no OTA/web). DO NOT invert PWM values - fan is 4-pin PWM controlled, NOT voltage-controlled

SERIAL: s1/s2 0-255(manual override,constrain,32B buf,\n|\r; NOT usable on a board with the RX workaround, since RX is hardwired to 3.3V). secret.h(gitignore): SSID,SSID_PASSWORD,OTA_USER,OTA_PASSWORD

HIST: v0.1.22(RX pin defect workaround - hardwired to 3.3V, incidents to README), v0.1.17(move tacho D4→D2 boot safety, rm D3 FAN_ENABLE), v0.1.16(README circuit docs), v0.1.15(incident report), v0.1.14(opto protection docs), v0.1.13(revert PWM inversion), v0.1.12(PWM invert FATAL), v0.1.5(rm pumpRpm API), v0.1.4(fan low 0→85), v0.1.3(rm pump tacho), v0.1.2(+P-MOSFET high-side), v0.1.1(schematic match)
