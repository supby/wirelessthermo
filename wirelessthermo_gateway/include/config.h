#ifndef CONFIG_H
#define CONFIG_H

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

    // OpenTherm adapter pins: Ihor Melnyk / DIYLESS D1-mini hat on a Lolin C3 Mini
    // (OLED uses GPIO 6/5)
    int otInPin = 8;               // hat D2: adapter output -> ESP input (from boiler)
    int otOutPin = 10;             // hat D1: ESP output -> adapter input (to boiler)

    // Boiler control
    float chMaxSetpoint = 75.0;    // upper limit for the flow setpoint, °C
    int failsafeTimeoutMin = 15;   // minutes without HA command/heartbeat before fail-safe
    float failsafeSetpoint = 40.0; // fail-safe flow setpoint, °C (0 = CH off)
};


bool saveConfiguration(const Config &config);
void initConfig();
Config getCurrentConfig();

#endif
