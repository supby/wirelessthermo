#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>


void handleClient();
WebServer& getWebServer();
void setupRoutes();
void handleStatusGet();

