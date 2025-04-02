#include <Arduino.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>

#define FLASH_FS SPIFFS


// Default configuration
struct Config {
    String wifiSsid = "";
    String wifiPassword = "";
    String mqttServer = "";
    int mqttPort = 1883;
    String mqttUsername = "";
    String mqttPassword = "";
    String mqttTopicPrefix = "wirelessthermo";
    bool mqttEnabled = false;
};


bool saveConfiguration(const Config &config);
void initConfig();
Config getCurrentConfig();