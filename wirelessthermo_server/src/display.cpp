#include "display.h"
#include "log.h"


DisplayState currentDisplayState;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setWiFiState(bool connected) {
    int16_t iconX = SCREEN_WIDTH - 10;
    int16_t iconY = 4;
  
    uint16_t color = connected ? SSD1306_WHITE : SSD1306_BLACK;
    
    display.drawCircle(iconX, iconY, 6, color);
    display.drawCircle(iconX, iconY, 4, color);
    display.drawPixel(iconX, iconY, color);
}


void setAPState(bool showAPText) {
    int16_t cursorX = SCREEN_WIDTH - 20;
    int16_t cursorY = 0;

    display.setTextColor(showAPText ? SSD1306_WHITE : SSD1306_BLACK);

    display.setCursor(cursorX, cursorY);
    display.print(F("AP"));
}

void setMQTTConnected(bool connected) {
}

void setIPAddress(String ipAddress) {
    if (ipAddress.length() == 0) {
        return;
    }
    
    display.setTextSize(TEXT_SIZE);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 20);
    display.printf("IP: %s\n", ipAddress.c_str());
}

void setInitState(bool init) {
    display.setTextSize(TEXT_SIZE);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 20);
    display.println("Initializing...");
}

void updateDisplayState(DisplayState newState) {

    currentDisplayState = newState;
    

    display.clearDisplay();

    display.setTextSize(TEXT_SIZE);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);

    setInitState(currentDisplayState.init);

    setWiFiState(currentDisplayState.wifiConnected); 
    
    setAPState(currentDisplayState.apMode);
    
    setMQTTConnected(currentDisplayState.mqttConnected);
    
    setIPAddress(currentDisplayState.ipAddress);
    
    display.display();

}

void initDisplay() {

  LOG_INFO("Initializing display...");
  
    // Initialize I2C
  Wire.begin(SDA_PIN, SLC_PIN);

  // Initialize display
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    LOG_ERROR_F("SSD1306 allocation failed");
    // for(;;); // Don't proceed, loop forever
  }

  // set default empty state
  updateDisplayState(DisplayState{
    .init = true,
    .wifiConnected = false,
    .apMode = false,
    .mqttConnected = false,
    .ipAddress = ""
  });

  LOG_INFO("Display initialized");
}





