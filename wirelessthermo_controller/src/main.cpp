#include<Arduino.h>
#include <lvgl.h>
#include <stdbool.h>
#include <Adafruit_Sensor.h>
#include "FT6236.h"
#include "ui.h"
#include "DHT.h"
#include "LGFX_Config.h"
#include "ble.h"

int led;
const int i2c_touch_addr = TOUCH_I2C_ADD;

#define DHTPIN 40     // Digital pin connected to the DHT sensor
#define DHTTYPE DHT22   // DHT 22  (AM2302), AM2321

// Initialize DHT20 sensor
DHT dht(DHTPIN, DHTTYPE);

#define SDA_FT6236 2
#define SCL_FT6236 1

LGFX tft;
/*Change to your screen resolution*/
static const uint16_t screenWidth  = 480;
static const uint16_t screenHeight = 320;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[ screenWidth * screenHeight / 5 ];


/* Display flushing */
void my_disp_flush( lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p )
{
  uint32_t w = ( area->x2 - area->x1 + 1 );
  uint32_t h = ( area->y2 - area->y1 + 1 );

  tft.startWrite();
  tft.setAddrWindow( area->x1, area->y1, w, h );
  tft.writePixels((lgfx::rgb565_t *)&color_p->full, w * h);
  tft.endWrite();

  lv_disp_flush_ready( disp );
}

void my_touchpad_read( lv_indev_drv_t * indev_driver, lv_indev_data_t * data )
{
  int pos[2] = {0, 0};
  ft6236_pos(pos);
  if (pos[0] > 0 && pos[1] > 0)
  {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = tft.width()-pos[1];
    data->point.y = pos[0];
    Serial.printf("x:%d,y:%d\n", data->point.x, data->point.y);
  }
  else {
    data->state = LV_INDEV_STATE_REL;
  }
}

void touch_init()
{
  // I2C init
  Wire.begin(SDA_FT6236, SCL_FT6236);
  byte error, address;

  Wire.beginTransmission(i2c_touch_addr);
  error = Wire.endTransmission();

  if (error == 0)
  {
    Serial.print("I2C device found at address 0x");
    Serial.print(i2c_touch_addr, HEX);
    Serial.println("  !");
  }
  else if (error == 4)
  {
    Serial.print("Unknown error at address 0x");
    Serial.println(i2c_touch_addr, HEX);
  }
}


void setup()
{
  Serial.begin( 115200 ); /* prepare for possible serial debug */
  
  dht.begin();

  //IO口引脚
  pinMode(11, OUTPUT);
  digitalWrite(11, LOW);

  tft.begin();          /* TFT init */
  tft.setRotation( 3 ); /* Landscape orientation, flipped */
  tft.fillScreen(TFT_BLACK);
  delay(500);
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);
  touch_init();

  lv_init();
  lv_disp_draw_buf_init( &draw_buf, buf, NULL, screenWidth * screenHeight / 5 );

  /*Initialize the display*/
  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init( &disp_drv );
  /*Change the following line to your display resolution*/
  disp_drv.hor_res = screenWidth;
  disp_drv.ver_res = screenHeight;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register( &disp_drv );

  /*Initialize the (dummy) input device driver*/
  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init( &indev_drv );
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register( &indev_drv );
  
  ui_init();

  // Initialize BLE Server
  initBLE();
}

// BLE update interval
static unsigned long lastBLEUpdate = 0;
const unsigned long BLE_UPDATE_INTERVAL = 2000;  // Send BLE data every 2 seconds

// Track BLE connection state for UI updates
static bool lastBLEConnected = false;

void loop()
{
  char DHT_buffer[16];
  int current_temp = (int)dht.readTemperature();
  int current_humidity = (int)dht.readHumidity();
  
  // Handle incoming BLE commands from gateway
  if (hasBLECommand()) {
    ThermostatCommand cmd = getBLECommand();
    if (cmd.hasNewTarget) {
      target_temperature = cmd.newTargetTemp;
      snprintf(DHT_buffer, sizeof(DHT_buffer), "%d°C", target_temperature);
      if (ui_TargetTempValue != NULL) {
        lv_label_set_text(ui_TargetTempValue, DHT_buffer);
      }
    }
    if (cmd.hasNewMode) {
      thermostat_mode = cmd.newMode;
    }
  }

  // Update Bluetooth status icon in UI
  bool bleConnected = isBLEConnected();
  if (bleConnected != lastBLEConnected) {
    ui_update_bluetooth_status(bleConnected);
    lastBLEConnected = bleConnected;
  }

  // Update thermostat screen
  if(ui_CurrentTempValue != NULL) {
    snprintf(DHT_buffer, sizeof(DHT_buffer), "%d°C", current_temp);
    lv_label_set_text(ui_CurrentTempValue, DHT_buffer);
  }
  
  if(ui_HumidityLabel != NULL) {
    snprintf(DHT_buffer, sizeof(DHT_buffer), "Humidity: %d%%", current_humidity);
    lv_label_set_text(ui_HumidityLabel, DHT_buffer);
  }

  // Thermostat control logic
  bool relayActive = false;
  if(thermostat_mode == 1) { // Heating mode
    if(current_temp < target_temperature) {
      // Turn on heating (LED represents heating element)
      digitalWrite(11, HIGH);
      led = 1;
      relayActive = true;
      if(ui_ThermostatStatus != NULL) {
        lv_label_set_text(ui_ThermostatStatus, "HEATING");
        lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0xFF6600), LV_PART_MAIN | LV_STATE_DEFAULT);
      }
    } else {
      // Turn off heating
      digitalWrite(11, LOW);
      if(ui_ThermostatStatus != NULL) {
        lv_label_set_text(ui_ThermostatStatus, "IDLE");
        lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x00AA00), LV_PART_MAIN | LV_STATE_DEFAULT);
      }
    }
  } else if(thermostat_mode == 2) { // Cooling mode
    if(current_temp > target_temperature) {
      // Turn on cooling
      digitalWrite(11, HIGH);
      led = 1;
      relayActive = true;
      if(ui_ThermostatStatus != NULL) {
        lv_label_set_text(ui_ThermostatStatus, "COOLING");
        lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x0066FF), LV_PART_MAIN | LV_STATE_DEFAULT);
      }
    } else {
      // Turn off cooling
      digitalWrite(11, LOW);
      if(ui_ThermostatStatus != NULL) {
        lv_label_set_text(ui_ThermostatStatus, "IDLE");
        lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x00AA00), LV_PART_MAIN | LV_STATE_DEFAULT);
      }
    }
  } else { // Off mode
    digitalWrite(11, LOW);
    if(ui_ThermostatStatus != NULL) {
      lv_label_set_text(ui_ThermostatStatus, "OFF");
      lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x888888), LV_PART_MAIN | LV_STATE_DEFAULT);
    }
  }

  // Send data over BLE at regular intervals
  unsigned long now = millis();
  if (now - lastBLEUpdate >= BLE_UPDATE_INTERVAL) {
    lastBLEUpdate = now;
    ThermostatData data = {
      .currentTemp = current_temp,
      .currentHumidity = current_humidity,
      .targetTemp = target_temperature,
      .mode = thermostat_mode,
      .relayActive = relayActive
    };
    updateBLEData(data);
  }

  lv_timer_handler(); /* let the GUI do its work */
  delay( 5 );
}
