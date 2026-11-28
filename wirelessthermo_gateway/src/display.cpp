#include "display.h"
#include "log.h"


DisplayState currentDisplayState;

// The OLED is optional: false if nothing answered on I2C at boot
static bool displayPresent = false;

bool isDisplayPresent() {
    return displayPresent;
}

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setWiFiState(bool connected, bool apMode) {
    if (apMode) {
        // Display "AP" in the top right corner
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(SCREEN_WIDTH - 12, 0);
        display.print(F("AP"));
    } else if (connected) {
        // Draw WiFi icon when connected to regular WiFi
        int16_t iconX = SCREEN_WIDTH - 8;
        int16_t iconY = 4;
        
        // Draw WiFi symbol
        display.drawCircle(iconX, iconY, 4, SSD1306_WHITE); // Outer circle
        display.drawCircle(iconX, iconY, 2, SSD1306_WHITE); // Inner circle
        display.drawPixel(iconX, iconY, SSD1306_WHITE);     // Center dot
    }
}

void setMQTTConnected(bool connected) {
    if (connected) {
        // Display "MQTT" after the WiFi/AP indicator
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(SCREEN_WIDTH - 42, 0);
        display.print(F("MQTT"));
    }
}

void setBLEConnected(bool connected) {
    if (connected) {
        // Display "BLE" indicator
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.print(F("BLE"));
    }
}

void setIPAddress(String ipAddress) {
    if (ipAddress.length() == 0) {
        return;
    }
    
    display.setTextSize(TEXT_SIZE);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 16);
    display.printf("IP: %s\n", ipAddress.c_str());
}

static void printTemp(float v) {
    if (isnan(v)) display.print(F("--.-"));
    else display.printf("%4.1f", v);
}

// Three lines of boiler status:
//   OT ok  CH on   FS
//   Set 45.0 Flow 43.2
//   Ret 38.1 Mod 34% *
void setBoilerState(const DisplayState& s) {
    if (!s.boilerShown) {
        return;
    }
    display.setTextSize(TEXT_SIZE);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 30);
    display.print(s.otOnline ? F("OT ok") : F("OT --"));
    display.setCursor(36, 30);
    display.print(s.chEnabled ? F("CH on") : F("CH off"));
    if (s.fault) {
        display.setCursor(80, 30);
        display.print(F("FAULT"));
    } else if (s.failsafe) {
        display.setCursor(80, 30);
        display.print(F("FS"));
    }

    display.setCursor(0, 42);
    display.print(F("Set "));
    printTemp(s.controlSetpoint);
    display.print(F(" Flow "));
    printTemp(s.flowTemp);

    display.setCursor(0, 54);
    display.print(F("Ret "));
    printTemp(s.returnTemp);
    display.print(F(" Mod "));
    if (isnan(s.modulation)) display.print(F("--"));
    else display.printf("%d%%", (int)roundf(s.modulation));
    if (s.flame) {
        // small flame marker in the bottom right corner
        display.fillTriangle(120, 63, 127, 63, 124, 55, SSD1306_WHITE);
    }
}

void setInitState(bool init) {
    if (!init) {
        return;
    }
    display.setTextSize(TEXT_SIZE);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 20);
    display.println("Initializing...");
}

void updateDisplayState(DisplayState newState) {

    currentDisplayState = newState;

    if (!displayPresent) {
        return;
    }
    

    display.clearDisplay();

    display.setTextSize(TEXT_SIZE);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);

    setInitState(currentDisplayState.init);

    // Show WiFi state (either WiFi icon or AP text)
    setWiFiState(currentDisplayState.wifiConnected, currentDisplayState.apMode);
    
    // Show MQTT connection state
    setMQTTConnected(currentDisplayState.mqttConnected);

    // Show BLE connection state
    setBLEConnected(currentDisplayState.bleConnected);
    
    setIPAddress(currentDisplayState.ipAddress);

    setBoilerState(currentDisplayState);
    
    display.display();

}

void initDisplay() {

  LOG_INFO("Initializing display...");

  // Initialize I2C with a short timeout so a missing display can't stall the loop
  Wire.begin(SDA_PIN, SLC_PIN);
  Wire.setTimeOut(20);

  // Probe for the OLED before using it
  Wire.beginTransmission(SCREEN_ADDRESS);
  if (Wire.endTransmission() != 0) {
    LOG_WARNING_F("No OLED found at 0x%02X (SDA %d, SCL %d), running without display",
                  SCREEN_ADDRESS, SDA_PIN, SLC_PIN);
    displayPresent = false;
    return;
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    LOG_ERROR("SSD1306 init failed, running without display");
    displayPresent = false;
    return;
  }
  displayPresent = true;

  // set default empty state
  updateDisplayState(DisplayState{
    .init = true,
    .wifiConnected = false,
    .apMode = false,
    .mqttConnected = false,
    .bleConnected = false,
    .ipAddress = ""
  });

  LOG_INFO("Display initialized");
}





