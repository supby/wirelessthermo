#ifndef DISPLAY_H
#define DISPLAY_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128  // OLED display width, in pixels
#define SCREEN_HEIGHT 64  // OLED display height, in pixels
#define OLED_RESET    -1  // Reset pin # (or -1 if not used)
#define SCREEN_ADDRESS 0x3C // Common I2C address for most OLED displays

#define SDA_PIN 6
#define SLC_PIN 5   // GPIO 8/10 are taken by the OpenTherm hat (D2/D1)

#define TEXT_SIZE 1

struct DisplayState {
    bool init;
    bool wifiConnected;
    bool apMode;
    bool mqttConnected;
    bool bleConnected;
    String ipAddress;

    // Boiler (OpenTherm) - shown when boilerShown is true
    bool boilerShown;
    bool otOnline;
    bool chEnabled;
    bool flame;
    bool fault;
    bool failsafe;
    float controlSetpoint;
    float flowTemp;
    float returnTemp;
    float modulation;
};


void initDisplay();
// true if an OLED answered on I2C at boot (the display is optional)
bool isDisplayPresent();
void updateDisplayState(DisplayState newState);
void setWiFiState(bool connected, bool apMode);
void setMQTTConnected(bool connected);
void setBLEConnected(bool connected);

#endif
