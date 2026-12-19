#include "health.h"
#include "webserver.h"
#include "config.h"
#include "log.h"
#include "mqtt.h"
#include "boiler.h"
#include "ble.h"
#include "ha.h"
#include "ota.h"
#include "wifi.h"
#include <WiFi.h>

extern const uint8_t index_html_data[] asm("_binary_www_dist_embed_html_start");
extern const uint8_t index_html_data_end[] asm("_binary_www_dist_embed_html_end");

WebServer server(80);

WebServer& getWebServer() {
  return server;
}

void handleConfigGet() {
    Config config = getCurrentConfig();

    StaticJsonDocument<1024> doc;
    
    doc["wifiSsid"] = config.wifiSsid;
    doc["wifiPassword"] = config.wifiPassword;
    doc["mqttHost"] = config.mqttServer;  // Keeping mqttHost for backward compatibility with frontend
    doc["mqttPort"] = config.mqttPort;
    doc["mqttUsername"] = config.mqttUsername;
    doc["mqttPassword"] = config.mqttPassword;
    doc["mqttTopicPrefix"] = config.mqttTopicPrefix;
    doc["mqttEnabled"] = config.mqttEnabled;
    doc["otInPin"] = config.otInPin;
    doc["otOutPin"] = config.otOutPin;
    doc["chMaxSetpoint"] = config.chMaxSetpoint;
    doc["failsafeTimeoutMin"] = config.failsafeTimeoutMin;
    doc["failsafeSetpoint"] = config.failsafeSetpoint;
    doc["bleEnabled"] = config.bleEnabled;
    doc["controlSource"] = config.controlSource;
    doc["bleFlowMin"] = config.bleFlowMin;
    doc["bleFlowMax"] = config.bleFlowMax;
    doc["bleFlowGain"] = config.bleFlowGain;
    doc["flowFromCurve"] = config.flowFromCurve;
    doc["curveSlope"] = config.curveSlope;
    doc["curveShift"] = config.curveShift;
    doc["updatePasswordSet"] = hasUpdatePassword();  // the password itself is never sent
    
    String response;
    serializeJson(doc, response);
    
    server.send(200, "application/json", response);
}

void handleConfigPost() {
    if (!server.hasArg("plain")) {
      server.send(400, "text/plain", "Missing body");
      return;
    }
    
    String body = server.arg("plain");
    
    // Parse JSON
    StaticJsonDocument<1024> doc;
    DeserializationError error = deserializeJson(doc, body);
    
    if (error) {
      server.send(400, "text/plain", "Invalid JSON: " + String(error.c_str()));
      return;
    }

    Config config = getCurrentConfig();
    
    // Update config
    if (doc.containsKey("wifiSsid")) {
      config.wifiSsid = doc["wifiSsid"].as<String>();
    }
    
    if (doc.containsKey("wifiPassword")) {
      config.wifiPassword = doc["wifiPassword"].as<String>();
    }
    
    if (doc.containsKey("mqttHost")) {
      config.mqttServer = doc["mqttHost"].as<String>();  // Using mqttHost from frontend
    }
  
    // Update config
    if (doc.containsKey("mqttPort")) {
      config.mqttPort = doc["mqttPort"].as<int>();
    }
    
    if (doc.containsKey("mqttUsername")) {
      config.mqttUsername = doc["mqttUsername"].as<String>();
    }
    
    if (doc.containsKey("mqttPassword")) {
      config.mqttPassword = doc["mqttPassword"].as<String>();
    }
    
    if (doc.containsKey("mqttTopicPrefix")) {
      config.mqttTopicPrefix = doc["mqttTopicPrefix"].as<String>();
    } else {
      config.mqttTopicPrefix = "wirelessthermo";  // Default value if not provided
    }
    
    if (doc.containsKey("otInPin")) {
      config.otInPin = doc["otInPin"].as<int>();
    }
    if (doc.containsKey("otOutPin")) {
      config.otOutPin = doc["otOutPin"].as<int>();
    }
    if (doc.containsKey("chMaxSetpoint")) {
      config.chMaxSetpoint = doc["chMaxSetpoint"].as<float>();
    }
    if (doc.containsKey("failsafeTimeoutMin")) {
      config.failsafeTimeoutMin = doc["failsafeTimeoutMin"].as<int>();
    }
    if (doc.containsKey("failsafeSetpoint")) {
      config.failsafeSetpoint = doc["failsafeSetpoint"].as<float>();
    }
    if (doc.containsKey("bleEnabled")) {
      config.bleEnabled = doc["bleEnabled"].as<bool>();
    }
    if (doc.containsKey("controlSource")) {
      String src = doc["controlSource"].as<String>();
      if (src != "ha" && src != "ble") {
        server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"controlSource must be ha or ble\"}");
        return;
      }
      config.controlSource = src;
    }
    if (doc.containsKey("bleFlowMin")) config.bleFlowMin = doc["bleFlowMin"].as<float>();
    if (doc.containsKey("bleFlowMax")) config.bleFlowMax = doc["bleFlowMax"].as<float>();
    if (doc.containsKey("bleFlowGain")) config.bleFlowGain = doc["bleFlowGain"].as<float>();
    if (isnan(config.bleFlowMin) || isnan(config.bleFlowMax) || config.bleFlowMin < 20.0f ||
        config.bleFlowMax > 90.0f || config.bleFlowMin > config.bleFlowMax) {
      server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Controller flow range must be 20-90 C, minimum not above maximum\"}");
      return;
    }
    if (isnan(config.bleFlowGain) || config.bleFlowGain < 0.0f || config.bleFlowGain > 50.0f) {
      server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Flow per degree must be 0-50\"}");
      return;
    }
    if (doc.containsKey("flowFromCurve")) config.flowFromCurve = doc["flowFromCurve"].as<bool>();
    if (doc.containsKey("curveSlope")) config.curveSlope = doc["curveSlope"].as<float>();
    if (doc.containsKey("curveShift")) config.curveShift = doc["curveShift"].as<float>();
    if (isnan(config.curveSlope) || config.curveSlope < 0.1f || config.curveSlope > 5.0f ||
        isnan(config.curveShift) || config.curveShift < -20.0f || config.curveShift > 20.0f) {
      server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Heating curve: slope 0.1-5, shift -20 to 20 C\"}");
      return;
    }
    // The controller can only be in control over BLE
    if (config.controlSource == "ble") {
      config.bleEnabled = true;
    }

    // Firmware-update password: setting it the first time is open, changing
    // it needs the current one
    String newUpdatePassword = doc["updatePassword"] | "";
    if (!newUpdatePassword.isEmpty()) {
      if (newUpdatePassword.length() < 6) {
        server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"The update password must have at least 6 characters\"}");
        return;
      }
      if (hasUpdatePassword() && !checkUpdatePassword(doc["currentUpdatePassword"] | "")) {
        LOG_WARNING("Update password change rejected: wrong current password");
        server.send(403, "application/json", "{\"status\":\"error\",\"message\":\"Current update password is wrong\"}");
        return;
      }
      config.updatePasswordHash = hashPassword(newUpdatePassword);
      LOG_INFO("Update password changed");
    }

    // Enable MQTT if we have a server configured
    config.mqttEnabled = !config.mqttServer.isEmpty();
    
    // Save to flash
    if (saveConfiguration(config)) {
      // Send success response
      server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Configuration saved. Device will restart.\"}");
      
      // Schedule restart after the response is sent
      LOG_INFO("Configuration changed. Scheduling device restart...");
      delay(500); // Short delay to ensure the response is sent
      ESP.restart();
    } else {
      server.send(500, "application/json", "{\"status\":\"error\",\"message\":\"Failed to save configuration\"}");
    }
}

void setupRoutes() {
  LOG_INFO("Starting Web Server...");

  // Set up web server routes
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", (const char*)index_html_data, (size_t)(index_html_data_end - index_html_data));
  });

  // API endpoints for configuration
  server.on("/api/config", HTTP_GET, handleConfigGet);
  server.on("/api/config", HTTP_POST, handleConfigPost);
  
  // Status endpoint
  server.on("/api/status", HTTP_GET, handleStatusGet);

  // Firmware update (upload from the web UI)
  setupOtaRoutes();
  const char* headers[] = {"X-Update-Password"};
  server.collectHeaders(headers, 1);
  
  // Start the server
  server.begin();

  LOG_INFO("HTTP server started");
}



void handleStatusGet() {
  StaticJsonDocument<2048> doc;
  
  // Device information
  doc["deviceName"] = "WirelessThermo-01"; // TODO: Make configurable
  doc["ipAddress"] = WiFi.localIP().toString();
  doc["hostname"] = GATEWAY_HOSTNAME ".local";
  
  // Format uptime in a readable format
  HealthInfo health = getHealth();
  unsigned long uptime = health.uptimeSeconds;
  unsigned long days = uptime / (24 * 3600);
  uptime %= (24 * 3600);
  unsigned long hours = uptime / 3600;
  uptime %= 3600;
  unsigned long minutes = uptime / 60;
  
  String uptimeStr;
  if (days > 0) {
    uptimeStr = String(days) + " days, " + String(hours) + " hours";
  } else if (hours > 0) {
    uptimeStr = String(hours) + " hours, " + String(minutes) + " min";
  } else {
    uptimeStr = String(minutes) + " minutes";
  }
  doc["uptime"] = uptimeStr;
  doc["uptimeSeconds"] = health.uptimeSeconds;
  doc["resetReason"] = health.resetReason;
  JsonObject heap = doc.createNestedObject("heap");
  heap["free"] = health.freeHeap;
  heap["minFree"] = health.minFreeHeap;
  heap["largestBlock"] = health.largestBlock;
  
  // Room readings from the controller (BLE)
  ThermostatData room = getBLEData();
  doc["bleEnabled"] = getCurrentConfig().bleEnabled;
  doc["controlSource"] = getCurrentConfig().controlSource;
  doc["bleConnected"] = isBLEConnected();
  if (room.valid) {
    // missing values (NAN) become null: NaN is not valid JSON
    // as double: a float like 23.4f would print as 23.39999962
    if (isnan(room.currentTemp)) doc["temperature"] = nullptr; else doc["temperature"] = round(room.currentTemp * 10.0) / 10.0;
    if (isnan(room.currentHumidity)) doc["humidity"] = nullptr; else doc["humidity"] = round((double)room.currentHumidity);
    if (isnan(room.targetTemp)) doc["roomTarget"] = nullptr; else doc["roomTarget"] = round(room.targetTemp * 10.0) / 10.0;
    doc["roomMode"] = room.mode == 1 ? "heating" : room.mode == 2 ? "cooling" : "off";
  } else {
    doc["roomTarget"] = nullptr;
    doc["roomMode"] = nullptr;
    doc["temperature"] = nullptr;
    doc["humidity"] = nullptr;
  }
  
  // WiFi information
  doc["wifiConnected"] = WiFi.isConnected();
  doc["wifiStrength"] = WiFi.RSSI() > -60 ? "Good" : (WiFi.RSSI() > -80 ? "Fair" : "Poor");
  doc["apModeEnabled"] = WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA;
  
  // MQTT status
  doc["mqttConnected"] = isConnected();
  doc["mqttEnabled"] = getCurrentConfig().mqttEnabled;
  
  // Boiler (OpenTherm)
  BoilerState b = getBoilerState();
  JsonObject boiler = doc.createNestedObject("boiler");
  auto setF = [](JsonObject o, const char* k, float v) {
    if (isnan(v)) o[k] = nullptr; else o[k] = round(v * 10.0) / 10.0;
  };
  boiler["otOnline"] = b.otOnline;
  boiler["chRequested"] = b.chRequested;
  boiler["dhwRequested"] = b.dhwRequested;
  setF(boiler, "setpointRequested", b.setpointRequested);
  boiler["chEnabled"] = b.chEnabled;
  boiler["dhwEnabled"] = b.dhwEnabled;
  setF(boiler, "controlSetpoint", b.controlSetpoint);
  boiler["failsafe"] = b.failsafeActive;
  boiler["controlSource"] = b.controllerControl ? "ble" : "ha";
  setF(boiler, "outdoorTemp", b.outdoorTemp);
  boiler["curveActive"] = b.curveActive;
  boiler["secondsSinceCommand"] = b.secondsSinceCommand;
  setF(boiler, "flowTemp", b.flowTemp);
  setF(boiler, "returnTemp", b.returnTemp);
  setF(boiler, "dhwTemp", b.dhwTemp);
  setF(boiler, "modulation", b.modulation);
  boiler["flame"] = b.flame;
  boiler["chActive"] = b.chActive;
  boiler["dhwActive"] = b.dhwActive;
  boiler["fault"] = b.fault;
  if (b.oemFaultCode >= 0) boiler["oemFaultCode"] = b.oemFaultCode; else boiler["oemFaultCode"] = nullptr;
  boiler["frames"] = b.frames;
  boiler["errors"] = b.errors;
  
  // Firmware version
  doc["firmwareVersion"] = FIRMWARE_VERSION;
  OtaInfo ota = getOtaInfo();
  JsonObject otaObj = doc.createNestedObject("ota");
  otaObj["partition"] = ota.runningPartition;
  otaObj["pendingVerify"] = ota.pendingVerify;
  otaObj["updatePasswordSet"] = ota.updatePasswordSet;
  doc["model"] = GATEWAY_MODEL;
  
  String response;
  serializeJson(doc, response);
  
  server.send(200, "application/json", response);
}

void handleClient() {
  server.handleClient();
}