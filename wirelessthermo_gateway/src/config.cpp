#include "config.h"
#include "log.h"

const char* CONFIG_FILE = "/config.json";

Config config;

bool loadConfiguration() {
    if (!FLASH_FS.exists(CONFIG_FILE)) {
      LOG_WARNING("Config file doesn't exist. Using defaults.");
      return false;
    }
    
    File configFile = FLASH_FS.open(CONFIG_FILE, "r");
    if (!configFile) {
      LOG_WARNING("Failed to open config file for reading. Using defaults.");
      return false;
    }
  
    // Allocate a JsonDocument
    StaticJsonDocument<1024> doc;
    
    // Parse JSON
    DeserializationError error = deserializeJson(doc, configFile);
    configFile.close();
    
    if (error) {
      LOG_WARNING("Failed to parse config file: ");
      LOG_PRINTLN(error.c_str());
      return false;
    }
  
    // Get the values from the JSON document
    config.wifiSsid = doc["wifiSsid"].as<String>();
    config.wifiPassword = doc["wifiPassword"].as<String>();
    config.mqttServer = doc["mqttServer"].as<String>();
    config.mqttPort = doc["mqttPort"] | 1883;
    config.mqttUsername = doc["mqttUsername"].as<String>();
    config.mqttPassword = doc["mqttPassword"].as<String>();
    config.mqttTopicPrefix = doc["mqttTopicPrefix"] | "wirelessthermo";
    config.mqttEnabled = doc["mqttEnabled"] | false;
    config.otInPin = doc["otInPin"] | 8;
    config.otOutPin = doc["otOutPin"] | 10;
    config.chMaxSetpoint = doc["chMaxSetpoint"] | 75.0f;
    config.failsafeTimeoutMin = doc["failsafeTimeoutMin"] | 15;
    config.failsafeSetpoint = doc["failsafeSetpoint"] | 40.0f;

    LOG_INFO("Configuration loaded successfully");
    LOG_INFO_F("wifiSsid: %s", config.wifiSsid.c_str());
    LOG_INFO_F("mqttServer: %s:%d (enabled: %s)", config.mqttServer.c_str(), config.mqttPort,
               config.mqttEnabled ? "true" : "false");
    LOG_INFO_F("mqttUsername: %s", config.mqttUsername.c_str());
    LOG_INFO_F("mqttTopicPrefix: %s", config.mqttTopicPrefix.c_str());
    LOG_INFO_F("OpenTherm pins: in=%d out=%d", config.otInPin, config.otOutPin);
    LOG_INFO_F("chMaxSetpoint: %.1f, failsafe: %d min -> %.1f C", config.chMaxSetpoint,
               config.failsafeTimeoutMin, config.failsafeSetpoint);

    return true;
  }

  bool saveConfiguration(const Config &newConfig) {
    // Open file for writing
    File configFile = FLASH_FS.open(CONFIG_FILE, "w");
    if (!configFile) {
      LOG_WARNING("Failed to open config file for writing");
      return false;
    }
  
    // Allocate a JsonDocument
    StaticJsonDocument<1024> doc;
    
    // Set values
    doc["wifiSsid"] = newConfig.wifiSsid;
    doc["wifiPassword"] = newConfig.wifiPassword;
    doc["mqttServer"] = newConfig.mqttServer;
    doc["mqttPort"] = newConfig.mqttPort;
    doc["mqttUsername"] = newConfig.mqttUsername;
    doc["mqttPassword"] = newConfig.mqttPassword;
    doc["mqttTopicPrefix"] = newConfig.mqttTopicPrefix;
    doc["mqttEnabled"] = newConfig.mqttEnabled;
    doc["otInPin"] = newConfig.otInPin;
    doc["otOutPin"] = newConfig.otOutPin;
    doc["chMaxSetpoint"] = newConfig.chMaxSetpoint;
    doc["failsafeTimeoutMin"] = newConfig.failsafeTimeoutMin;
    doc["failsafeSetpoint"] = newConfig.failsafeSetpoint;
    
    // Serialize JSON to file
    if (serializeJson(doc, configFile) == 0) {
      LOG_WARNING("Failed to write to config file");
      configFile.close();
      return false;
    }
    
    configFile.close();
    LOG_INFO("Configuration saved successfully");
    return true;
  }

  Config getCurrentConfig() {
    return config;
  }

  void initConfig() {
    // Initialize filesystem
    if (!FLASH_FS.begin(true)) {
      LOG_ERROR("Failed to mount file system");
    } else {
      LOG_INFO("File system mounted successfully");
      // Load saved configuration
      loadConfiguration();
    }
  }
