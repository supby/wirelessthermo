#include <Arduino.h>
#include <WiFi.h>

#include "webserver.h"
#include "config.h"
#include "log.h"
#include "wifi.h"
#include "display.h"
#include "mqtt.h"
#include "ble.h"
#include "boiler.h"
#include "ha.h"

// MQTT publish interval for thermostat data
static unsigned long lastMQTTPublish = 0;
const unsigned long MQTT_PUBLISH_INTERVAL = 5000;  // Publish every 5 seconds

// Track BLE connection state for logging
static bool lastBLEState = false;

// OLED refresh
static unsigned long lastDisplayUpdate = 0;
const unsigned long DISPLAY_INTERVAL = 2000;

static void refreshDisplay() {
  BoilerState b = getBoilerState();
  DisplayState displayState = {
    .init = false,
    .wifiConnected = WiFi.status() == WL_CONNECTED,
    .apMode = isWiFiSetupMode(),
    .mqttConnected = isConnected(),
    .bleConnected = isBLEConnected(),
    .ipAddress = isWiFiSetupMode() ? WiFi.softAPIP().toString() : WiFi.localIP().toString(),
    .boilerShown = true,
    .otOnline = b.otOnline,
    .chEnabled = b.chEnabled,
    .flame = b.flame,
    .fault = b.fault,
    .failsafe = b.failsafeActive,
    .controlSetpoint = b.controlSetpoint,
    .flowTemp = b.flowTemp,
    .returnTemp = b.returnTemp,
    .modulation = b.modulation
  };
  updateDisplayState(displayState);
}

void setup() {  
  LOG_INIT(115200);
  LOG_PRINTLN_F("Logging system initialized");
  LOG_INFO_F("%s, firmware %s", GATEWAY_MODEL, FIRMWARE_VERSION);
  
  initDisplay();
  
  initConfig();

  // Start the OpenTherm master early: the boiler expects regular traffic
  initBoiler();

  initWiFi();

  // The C3 has one radio: keep BLE off in setup (AP) mode so the access
  // point stays usable. It starts once the gateway is on the home WiFi.
  if (!isWiFiSetupMode()) {
    initBLE();
  } else {
    LOG_INFO("Setup mode: BLE stays off until WiFi is configured");
  }
  
  initMQTT();
  
  setupRoutes();
}

void loop() {
  handleBoilerLoop();
  handleClient();
  handleMQTTLoop();
  handleWiFiLoop();
  if (!isBLEInitialized() && !isWiFiSetupMode()) {
    initBLE();
  }
  handleBLELoop();
  handleHALoop();

  bool bleConnected = isBLEConnected();
  if (bleConnected != lastBLEState) {
    lastBLEState = bleConnected;
    LOG_INFO_F("BLE connection state changed: %s", bleConnected ? "connected" : "disconnected");
  }

  handleDisplayLoop();
  unsigned long nowMs = millis();
  if (nowMs - lastDisplayUpdate >= DISPLAY_INTERVAL) {
    lastDisplayUpdate = nowMs;
    refreshDisplay();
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
