#include <Arduino.h>
#include <lvgl.h>
#include <stdbool.h>
#include "FT6236.h"
#include "room_sensor.h"
#include "LGFX_Config.h"
#include "ble.h"
#include "ui_adapter.h"

int led;
const int i2c_touch_addr = TOUCH_I2C_ADD;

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
  // Room sensor (BME280/BMP280) shares the I2C bus started by touch_init()
  roomSensorBegin(Wire);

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
  
  ui_adapter_init();

  // Initialize BLE Server
  initBLE();
}

// BLE update interval
static unsigned long lastBLEUpdate = 0;
const unsigned long BLE_UPDATE_INTERVAL = 2000;  // Send BLE data every 2 seconds

// Thermostat demand with hysteresis, in tenths of °C (2 = 0.2 °C)
const int ROOM_HYSTERESIS_TENTHS = 2;
static bool demandActive = false;
static int lastThermostatMode = -1;

// Track BLE connection state for UI updates
static bool lastBLEConnected = false;

void loop()
{
  roomSensorLoop();
  int current_temp_tenths = roomSensorTemperatureTenths();  // 214 = 21.4 °C
  int current_humidity = roomSensorHumidity();  // none with a BMP280
  bool sensorValid = current_temp_tenths != UI_VALUE_NONE;
  
  // Handle incoming BLE commands from gateway
  if (hasBLECommand()) {
    ThermostatCommand cmd = getBLECommand();
    if (cmd.hasNewTarget) {
      ui_adapter_set_target_temp_value(cmd.newTargetTemp);
    }
    if (cmd.hasNewMode) {
      ui_adapter_set_mode(cmd.newMode);
    }
  }

  // Update Bluetooth status icon in UI
  bool bleConnected = isBLEConnected();
  if (bleConnected != lastBLEConnected) {
    ui_adapter_set_bluetooth_status(bleConnected);
    lastBLEConnected = bleConnected;
  }

  // Update thermostat screen
  ui_adapter_set_current_temp_tenths(current_temp_tenths);
  ui_adapter_set_humidity(current_humidity);

  // Thermostat control logic
  int target_temperature = ui_adapter_get_target_temp();
  int thermostat_mode = ui_adapter_get_mode();
  // Same margin as the gateway (ROOM_HYSTERESIS in wirelessthermo_gateway/
  // src/boiler.cpp): heat from target-0.2 °C until target+0.2 °C, keep the
  // previous state in between. Keeps the screen in step with the boiler and
  // stops the relay flipping on every reading around the target.
  if (!sensorValid || thermostat_mode != lastThermostatMode) {
    demandActive = false;  // no reading, or mode changed: start from off
  }
  lastThermostatMode = thermostat_mode;

  if (sensorValid) {
    int target_tenths = target_temperature * 10;
    if (thermostat_mode == 1) {         // Heating
      if (current_temp_tenths <= target_tenths - ROOM_HYSTERESIS_TENTHS) demandActive = true;
      else if (current_temp_tenths >= target_tenths + ROOM_HYSTERESIS_TENTHS) demandActive = false;
    } else if (thermostat_mode == 2) {  // Cooling (mirror image)
      if (current_temp_tenths >= target_tenths + ROOM_HYSTERESIS_TENTHS) demandActive = true;
      else if (current_temp_tenths <= target_tenths - ROOM_HYSTERESIS_TENTHS) demandActive = false;
    } else {                            // Off
      demandActive = false;
    }
  }

  bool relayActive = demandActive;
  digitalWrite(11, relayActive ? HIGH : LOW);
  if (relayActive) {
    led = 1;
  }

  if (thermostat_mode == 0) {
    ui_adapter_set_status(UI_STATUS_OFF);
  } else if (!relayActive) {
    ui_adapter_set_status(UI_STATUS_IDLE);
  } else {
    ui_adapter_set_status(thermostat_mode == 1 ? UI_STATUS_HEATING : UI_STATUS_COOLING);
  }

  // Send data over BLE at regular intervals
  unsigned long now = millis();
  // Only send real readings: the gateway forwards them to Home Assistant
  if (sensorValid && now - lastBLEUpdate >= BLE_UPDATE_INTERVAL) {
    lastBLEUpdate = now;
    ThermostatData data = {
      .currentTempTenths = current_temp_tenths,
      .currentHumidity = current_humidity,
      .targetTemp = target_temperature,
      .mode = thermostat_mode,
      .relayActive = relayActive
    };
    updateBLEData(data);
  }

  ui_adapter_tick();
  delay( 5 );
}
