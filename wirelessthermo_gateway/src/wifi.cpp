#include "wifi.h"
#include "log.h"
#include "config.h"
#include "display.h"
#include "boiler.h"

// Configuration constants
const char* AP_SSID = "wirelessthermo";       // Access point name when in AP mode
const char* AP_PASSWORD = "wirelessthermo"; // Access point password
const int CONNECTION_TIMEOUT = 10000;   // WiFi connection timeout in milliseconds

bool connectToWiFi() {
    Config config = getCurrentConfig();
    
    LOG_INFO_F("Connecting to WiFi: %s", config.wifiSsid.c_str());
    
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    WiFi.begin(config.wifiSsid, config.wifiPassword);
    
    // Try to connect with timeout
    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < CONNECTION_TIMEOUT) {
      // Keep OpenTherm traffic going while we wait
      unsigned long waitStart = millis();
      while (millis() - waitStart < 500) {
        handleBoilerLoop();
        delay(5);
      }
      LOG_PRINT(".");
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      LOG_INFO_F("Connected! IP address: %s", WiFi.localIP().toString().c_str());
      return true;
    } else {
      LOG_WARNING("Connection failed");
      return false;
    }
}

void setupAccessPoint() {
    // Set up access point
    WiFi.mode(WIFI_AP);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    
    LOG_INFO_F("Access Point started with SSID: %s", AP_SSID);
    LOG_INFO_F("IP address: %s", WiFi.softAPIP().toString().c_str());
}

void initWiFi() {

    if (connectToWiFi()) {
        updateDisplayState(DisplayState{
            .wifiConnected = true,
            .apMode = false,
            .mqttConnected = false,
            .bleConnected = false,
            .ipAddress = WiFi.localIP().toString()
        });
                
        return;
    }

    setupAccessPoint();

    updateDisplayState(DisplayState{
        .wifiConnected = false,
        .apMode = true,
        .mqttConnected = false,
        .bleConnected = false,
        .ipAddress = WiFi.softAPIP().toString()
    });
}
