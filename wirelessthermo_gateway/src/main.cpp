#include <Arduino.h>
#include <WiFi.h>

#include "webserver.h"
#include "config.h"
#include "log.h"
#include "wifi.h"
#include "display.h"
#include "health.h"
#include "mqtt.h"
#include "ble.h"
#include "boiler.h"
#include "ha.h"
#include "ota.h"
#include <esp_bt.h>

// MQTT publish interval for thermostat data
static unsigned long lastMQTTPublish = 0;
const unsigned long MQTT_PUBLISH_INTERVAL = 5000;  // Publish every 5 seconds

// Track BLE connection state for logging
static bool lastBLEState = false;

// BLE link to the thermostat (Settings -> Bluetooth thermostat), read once at boot
static bool bleEnabled = false;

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
    .controllerControl = b.controllerControl,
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
  initHealth();
  
  initDisplay();
  
  initConfig();

  bleEnabled = getCurrentConfig().bleEnabled;
  if (!bleEnabled) {
    // Bluetooth is never used: give its reserved memory back to the heap
    // (only possible before it is started; a config change reboots anyway)
    uint32_t before = ESP.getFreeHeap();
    esp_err_t err = esp_bt_mem_release(ESP_BT_MODE_BTDM);
    LOG_INFO_F("BLE disabled in settings: released Bluetooth memory (%s, heap %u -> %u B)",
               esp_err_to_name(err), before, ESP.getFreeHeap());
  }

  // Start the OpenTherm master early: the boiler expects regular traffic
  initBoiler();

  initWiFi();

  // The C3 has one radio: keep BLE off in setup (AP) mode so the access
  // point stays usable. It starts once the gateway is on the home WiFi.
  if (!bleEnabled) {
    // nothing to do
  } else if (!isWiFiSetupMode()) {
    initBLE();
  } else {
    LOG_INFO("Setup mode: BLE stays off until WiFi is configured");
  }
  
  initMQTT();
  
  setupRoutes();
  initMDNS();

  initOta();
}

void loop() {
  handleHealthLoop();
  handleOtaLoop();
  handleBoilerLoop();
  handleClient();
  handleMQTTLoop();
  handleWiFiLoop();
  if (bleEnabled) {
    if (!isBLEInitialized() && !isWiFiSetupMode()) {
      initBLE();
    }
    handleBLELoop();
  }
  handleHALoop();

  bool bleConnected = isBLEConnected();
  if (bleConnected != lastBLEState) {
    lastBLEState = bleConnected;
    LOG_INFO_F("BLE connection state changed: %s", bleConnected ? "connected" : "disconnected");
  }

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
        if (!isnan(data.currentTemp)) {
          snprintf(payload, sizeof(payload), "%.1f", data.currentTemp);
          publishMessage("temperature", payload);
        }

        // Publish humidity (a BMP280 has none)
        if (!isnan(data.currentHumidity)) {
          snprintf(payload, sizeof(payload), "%.0f", data.currentHumidity);
          publishMessage("humidity", payload);
        }

        // Publish target temperature
        if (!isnan(data.targetTemp)) {
          snprintf(payload, sizeof(payload), "%.1f", data.targetTemp);
          publishMessage("target", payload);
        }

        // Publish mode
        const char* modeStr = data.mode == 1 ? "heating" : data.mode == 2 ? "cooling" : "off";
        publishMessage("mode", modeStr);

        // Publish relay state
        publishMessage("relay", data.relayActive ? "on" : "off");
      }
    }
  }
}
