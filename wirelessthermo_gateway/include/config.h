#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>

#define FLASH_FS SPIFFS

#ifndef OT_IN_PIN_DEFAULT
#define OT_IN_PIN_DEFAULT 8
#endif
#ifndef OT_OUT_PIN_DEFAULT
#define OT_OUT_PIN_DEFAULT 10
#endif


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

    // OpenTherm adapter pins: per-board defaults from platformio.ini
    int otInPin = OT_IN_PIN_DEFAULT;    // adapter output -> ESP input (from boiler)
    int otOutPin = OT_OUT_PIN_DEFAULT;  // ESP output -> adapter input (to boiler)

    // Boiler control
    float chMaxSetpoint = 75.0;    // upper limit for the flow setpoint, °C
    int failsafeTimeoutMin = 15;   // minutes without HA command/heartbeat before fail-safe
    float failsafeSetpoint = 40.0; // fail-safe flow setpoint, °C (0 = CH off)

    // BLE link to the wireless thermostat controller. Off by default: when
    // off, the Bluetooth stack is never started and its memory is freed.
    bool bleEnabled = false;
};


bool saveConfiguration(const Config &config);
void initConfig();
Config getCurrentConfig();

#endif
