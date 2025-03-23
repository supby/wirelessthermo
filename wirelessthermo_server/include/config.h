#include <Arduino.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>

#define FLASH_FS SPIFFS


// Default configuration
struct Config {
    String wifiSsid = "";
    String wifiPassword = "";
    String mqttHost = "";
    String mqttPort = "1863";
    String mqttUsername = "";
    String mqttPassword = "";
};


bool saveConfiguration(const Config &config);
void initConfig();
Config getCurrentConfig();