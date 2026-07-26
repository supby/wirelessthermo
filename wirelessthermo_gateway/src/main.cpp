#include <Arduino.h>
#include <WiFi.h>

#include "webserver.h"
#include "config.h"
#include "log.h"
#include "wifi.h"
#include "display.h"
#include "mqtt.h"
#include "ble.h"

// MQTT publish interval for thermostat data
static unsigned long lastMQTTPublish = 0;
const unsigned long MQTT_PUBLISH_INTERVAL = 5000;  // Publish every 5 seconds

// Track BLE connection state for display updates
static bool lastBLEState = false;

void setup() {  
  LOG_INIT(115200);
  LOG_PRINTLN_F("Logging system initialized");
  
  initDisplay();
  
  initConfig();

  // Initialize BLE first (doesn't need WiFi)
  initBLE();

  initWiFi();
  
  initMQTT();
  
  setupRoutes();
}

void loop() {
  handleClient();
  handleMQTTLoop();
  handleBLELoop();

  // Update display when BLE connection state changes
  bool bleConnected = isBLEConnected();
  if (bleConnected != lastBLEState) {
    lastBLEState = bleConnected;
    DisplayState displayState = {
      .init = false,
      .wifiConnected = WiFi.status() == WL_CONNECTED,
      .apMode = WiFi.getMode() == WIFI_AP,
      .mqttConnected = isConnected(),
      .bleConnected = bleConnected,
      .ipAddress = WiFi.localIP().toString()
    };
    updateDisplayState(displayState);
    LOG_INFO_F("BLE connection state changed: %s", bleConnected ? "connected" : "disconnected");
  }

  // Forward thermostat data to MQTT at regular intervals
  if (bleConnected && isConnected()) {
    unsigned long now = millis();
    if (now - lastMQTTPublish >= MQTT_PUBLISH_INTERVAL) {
      lastMQTTPublish = now;
      ThermostatData data = getBLEData();
      if (data.valid) {
        // Publish temperature
        char payload[16];
        snprintf(payload, sizeof(payload), "%d", data.currentTemp);
        publishMessage("temperature", payload);

        // Publish humidity
        snprintf(payload, sizeof(payload), "%d", data.currentHumidity);
        publishMessage("humidity", payload);

        // Publish target temperature
        snprintf(payload, sizeof(payload), "%d", data.targetTemp);
        publishMessage("target", payload);

        // Publish mode
        const char* modeStr = data.mode == 1 ? "heating" : data.mode == 2 ? "cooling" : "off";
        publishMessage("mode", modeStr);

        // Publish relay state
        publishMessage("relay", data.relayActive ? "on" : "off");
      }
    }
  }
}
