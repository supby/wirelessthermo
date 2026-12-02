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
    
    unsigned long t0 = millis();
    display.display();
    unsigned long took = millis() - t0;

    // A full frame takes ~25 ms. If it was much slower or the display stopped
    // answering, drop it and let handleDisplayLoop() find and re-init it.
    Wire.beginTransmission(SCREEN_ADDRESS);
    uint8_t err = Wire.endTransmission();
    if (err != 0 || took > 500) {
        LOG_WARNING_F("OLED stopped responding (I2C error %u, frame took %lu ms), will re-check",
                      err, took);
        displayPresent = false;
    }

}

// One probe for the OLED. Frees a stuck bus first (a slave holding SDA low).
static bool probeDisplay(bool logFailure) {
  Wire.end();
  // Line levels with the ESP32 not driving them (internal pull-ups on, as
  // the I2C driver uses them): both should be high
  pinMode(SDA_PIN, INPUT_PULLUP);
  pinMode(SLC_PIN, INPUT_PULLUP);
  delayMicroseconds(50);
  int idleSda = digitalRead(SDA_PIN), idleScl = digitalRead(SLC_PIN);
  if (digitalRead(SDA_PIN) == LOW) {
    digitalWrite(SLC_PIN, HIGH);
    pinMode(SLC_PIN, OUTPUT_OPEN_DRAIN);
    for (int i = 0; i < 9 && digitalRead(SDA_PIN) == LOW; i++) {
      digitalWrite(SLC_PIN, LOW);
      delayMicroseconds(5);
      digitalWrite(SLC_PIN, HIGH);
      delayMicroseconds(5);
    }
  }

  // Short timeout so a missing display can't stall the loop
  Wire.begin(SDA_PIN, SLC_PIN);
  Wire.setTimeOut(20);
  Wire.beginTransmission(SCREEN_ADDRESS);
  uint8_t err = Wire.endTransmission();
  if (err != 0 && logFailure) {
    LOG_DEBUG_F("OLED probe: I2C error %u, idle lines SDA=%d SCL=%d", err, idleSda, idleScl);
  }
  return err == 0;
}

static bool startDisplay() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    LOG_ERROR("SSD1306 init failed, running without display");
    return false;
  }
  displayPresent = true;
  LOG_INFO_F("Display initialized (SDA %d, SCL %d)", SDA_PIN, SLC_PIN);
  // Redraw whatever state we already have
  updateDisplayState(currentDisplayState);
  return true;
}

void initDisplay() {

  LOG_INFO("Initializing display...");

  currentDisplayState = DisplayState{
    .init = true,
    .wifiConnected = false,
    .apMode = false,
    .mqttConnected = false,
    .bleConnected = false,
    .ipAddress = ""
  };

  if (probeDisplay(true)) {
    startDisplay();
    return;
  }
  // The bus can be busy for a while after a reset (SCL seen held low on the
  // ESP32), so don't give up: handleDisplayLoop() keeps probing.
  LOG_WARNING_F("No OLED found at 0x%02X (SDA %d, SCL %d) yet, will keep checking",
                SCREEN_ADDRESS, SDA_PIN, SLC_PIN);
}

void handleDisplayLoop() {
  static unsigned long lastProbe = 0;
  static uint16_t probes = 0;
  if (displayPresent) return;
  // Every 3 s for the first 5 minutes, then every minute
  unsigned long interval = probes < 100 ? 3000 : 60000;
  if (millis() - lastProbe < interval) return;
  lastProbe = millis();
  probes++;
  if (probeDisplay(probes <= 3 || probes % 10 == 0)) {
    LOG_INFO_F("OLED found after %u retries", probes);
    startDisplay();
  }
}





