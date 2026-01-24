ESP8266 IoT thermal cooler: pump+fan PWM, 3 modes (button/manual/auto), OTA, web API, temp sensors, RPM monitor

AUTO-COMMIT: After ANY change: (1)get ver from latest commit (2)update VERSION in src/main.cpp (3)git add files (4)commit "v[VER]: desc" +coauthor (5)NO PUSH. SemVer: PATCH=bugfix, MINOR=feature, MAJOR=breaking. Ver location: src/main.cpp `const char* VERSION = "v0.1.8";` shown on homepage+/status

BUILD: platformio run|--target upload|device monitor|--target uploadfs|--upload-port esp8266-thermal-cooler.local

HW: ESP8266 NodeMCU v2, PWM 25kHz 0-255. PINS: FAN_PWM=D5/GPIO14, FAN_ENABLE=D3/GPIO0(MOSFET), MOTOR2_PWM=D1/GPIO5, FAN_TACHO=D2/GPIO4(ISR), BUTTON=D6/GPIO12(pullup), DS18B20=D7/GPIO13(OneWire), OPTO_ANODE=D8/GPIO15. Pump NO tacho(v0.1.3 +12V vuln). Fan seq: MOSFET on→PWM→200ms→opto on; off: opto off→200ms→MOSFET off→PWM=0

MODES(main.cpp:50-54): MODE_BUTTON(button cycles states), MODE_MANUAL(web API), MODE_AUTO(temp+hysteresis). Mutex, button overrides. STATES(18-23): ALL_OFF=0, PUMP_MAX=1(255,0), PUMP_MAX_FAN_LOW=2(255,85), PUMP_MAX_FAN_MAX=3(255,255)

FILES: main.cpp(loop,button 100ms debounce,serial s1/s2 0-255,1s log). sensors.h(TemperatureSensors,2×DS18B20,9bit 0.5°C 93.75ms,async 1s). tacho.h(TachoMonitor,ISR IRAM_ATTR,2ppr,noInterrupts,RPM=(p*60)/ppr). control.h(AutoController,dual thresh,hysteresis 2°C,returns{pumpPwm,fanPwm,fanEnable}). ota.h(WiFi,mDNS esp8266-thermal-cooler.local,HTTP API,LittleFS+PROGMEM,auth upload,include/secret.h)

API: GET /api/sensors(temp,RPM), GET /api/state, POST /api/pump{enabled,pwm}, POST /api/fan{enabled,pwm}, POST /api/fan/adjust{direction:"up"|"down"}, POST /api/auto{enabled}, POST /api/config{temp1_low,temp1_high,temp2_low,temp2_high}

CRITICAL: tacho ISR=IRAM_ATTR,volatile,critical sections. setFanOperation() ONLY for FAN_ENABLE(209-236),200ms delays prevent spikes. WiFi offline OK(local button/serial work,no OTA/web)

SERIAL: s1/s2 0-255(manual override,constrain,32B buf,\n|\r). secret.h(gitignore): SSID,SSID_PASSWORD,OTA_USER,OTA_PASSWORD

HIST: v0.1.5(rm pumpRpm API), v0.1.4(fan low 0→85), v0.1.3(rm D2 tacho), v0.1.2(+opto), v0.1.1(schematic match)
