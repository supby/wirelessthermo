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
    StaticJsonDocument<512> doc;
    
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
    
    LOG_INFO("Configuration loaded successfully");
    
    LOG_INFO("Loaded configuration: ");

    LOG_PRINTF("wifiSsid: %s", config.wifiSsid);
    LOG_PRINTF("wifiPassword: %s", config.wifiPassword);
    LOG_PRINTF("mqttServer: %s", config.mqttServer);
    LOG_PRINTF("mqttPort: %d", config.mqttPort);
    LOG_PRINTF("mqttUsername: %s", config.mqttUsername);
    LOG_PRINTF("mqttPassword: %s", config.mqttPassword);
    LOG_PRINTF("mqttTopicPrefix: %s", config.mqttTopicPrefix);
    LOG_PRINTF("mqttEnabled: %s", config.mqttEnabled ? "true" : "false");
    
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
    StaticJsonDocument<512> doc;
    
    // Set values
    doc["wifiSsid"] = newConfig.wifiSsid;
    doc["wifiPassword"] = newConfig.wifiPassword;
    doc["mqttServer"] = newConfig.mqttServer;
    doc["mqttPort"] = newConfig.mqttPort;
    doc["mqttUsername"] = newConfig.mqttUsername;
    doc["mqttPassword"] = newConfig.mqttPassword;
    doc["mqttTopicPrefix"] = newConfig.mqttTopicPrefix;
    doc["mqttEnabled"] = newConfig.mqttEnabled;
    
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
