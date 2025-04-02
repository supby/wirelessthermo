#include <Arduino.h>
#include <WiFi.h>

#include "webserver.h"
#include "config.h"
#include "log.h"
#include "wifi.h"
#include "display.h"
#include "mqtt.h"

void setup() {  
  LOG_INIT(115200);
  LOG_PRINTLN_F("Logging system initialized");
  
  initDisplay();
  
  initConfig();

  initWiFi();
  
  initMQTT();
  
  setupRoutes();
}

void loop() {
  handleClient();
  handleMQTTLoop();
}
