#include "wifi.h"
#include "log.h"
#include "config.h"
#include "display.h"

// Configuration constants
const char* AP_SSID = "wirelessthermo";       // Access point name when in AP mode
const char* AP_PASSWORD = "wirelessthermo"; // Access point password
const int EEPROM_SIZE = 512;            // EEPROM size in bytes
const int SSID_MAX_LENGTH = 32;         // Maximum SSID length
const int PASSWORD_MAX_LENGTH = 64;     // Maximum password length
const int CONFIG_START_ADDRESS = 0;     // Start address for configuration in EEPROM
const int CONNECTION_TIMEOUT = 10000;   // WiFi connection timeout in milliseconds

bool connectToWiFi() {
    Config config = getCurrentConfig();
    
    LOG_INFO_F("Connecting to WiFi: %s", config.wifiSsid);
    
    WiFi.mode(WIFI_STA);
    WiFi.begin(config.wifiSsid, config.wifiPassword);
    
    // Try to connect with timeout
    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < CONNECTION_TIMEOUT) {
      delay(500);
      LOG_PRINT(".");
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      LOG_INFO_F("Connected! IP address: %s", WiFi.localIP());
      return true;
    } else {
      LOG_WARNING("Connection failed");
      return false;
    }
}

void setupAccessPoint() {
    // Set up access point
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    
    LOG_INFO_F("Access Point started with SSID: %s", AP_SSID);
    LOG_INFO_F("IP address: %s", WiFi.softAPIP());
}

void initWiFi() {

    if (connectToWiFi()) {
        updateDisplayState(DisplayState{
            .wifiConnected = true,
            .apMode = false,
            .mqttConnected = false,
            .ipAddress = WiFi.localIP().toString()
        });
                
        return;
    }

    setupAccessPoint();

    updateDisplayState(DisplayState{
        .wifiConnected = false,
        .apMode = true,
        .mqttConnected = false,
        .ipAddress = WiFi.softAPIP().toString()
    });
}
