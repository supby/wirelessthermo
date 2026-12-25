#ifndef DISPLAY_H
#define DISPLAY_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128  // OLED display width, in pixels
#define SCREEN_HEIGHT 64  // OLED display height, in pixels
#define OLED_RESET    -1  // Reset pin # (or -1 if not used)
#define SCREEN_ADDRESS 0x3C // Common I2C address for most OLED displays

// Per board, from platformio.ini build_flags
#ifndef OLED_SDA_PIN
#define OLED_SDA_PIN 6
#endif
#ifndef OLED_SCL_PIN
#define OLED_SCL_PIN 5
#endif
#define SDA_PIN OLED_SDA_PIN
#define SLC_PIN OLED_SCL_PIN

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
    bool controllerControl;  // true: BLE controller in charge, false: Home Assistant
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


// Starts the display task: it finds the (optional) OLED, keeps looking for it
// if it is missing or drops out, and draws the latest state. Nothing here
// blocks the caller on I2C.
void initDisplay();
// true while an OLED answers on I2C
bool isDisplayPresent();
// Hands the latest state to the display task (non-blocking)
void updateDisplayState(DisplayState newState);
void setWiFiState(bool connected, bool apMode);
void setMQTTConnected(bool connected);
void setBLEConnected(bool connected);
void setControlSource(bool controller);

#endif
