#include "webserver.h"
#include "config.h"
#include "log.h"

extern const uint8_t index_html_data[] asm("_binary_www_dist_embed_html_start");
extern const uint8_t index_html_data_end[] asm("_binary_www_dist_embed_html_end");

WebServer server(80);

void handleConfigGet() {
    Config config = getCurrentConfig();

    StaticJsonDocument<512> doc;
    
    doc["wifiSsid"] = config.wifiSsid;
    doc["wifiPassword"] = config.wifiPassword;
    doc["mqttHost"] = config.mqttHost;
    doc["mqttPort"] = config.mqttPort;
    doc["mqttUsername"] = config.mqttUsername;
    doc["mqttPassword"] = config.wifiPassword;
    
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
    StaticJsonDocument<512> doc;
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
      config.mqttHost = doc["mqttHost"].as<String>();
    }
  
    // Update config
    if (doc.containsKey("mqttPort")) {
      config.mqttPort = doc["mqttPort"].as<String>();
    }
    
    if (doc.containsKey("mqttUsername")) {
      config.mqttUsername = doc["mqttUsername"].as<String>();
    }
    
    if (doc.containsKey("mqttPassword")) {
      config.mqttPassword = doc["mqttPassword"].as<String>();
    }
    
    // Save to flash
    if (saveConfiguration(config)) {
      server.send(200, "application/json", "{\"status\":\"success\"}");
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
  
  // Start the server
  server.begin();

  LOG_INFO("HTTP server started");
}



void handleClient() {
  server.handleClient();
}