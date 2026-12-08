#include <Arduino.h>
#include <lvgl.h>
#include <stdbool.h>
#include <Adafruit_Sensor.h>
#include "FT6236.h"
#include "DHT.h"
#include "LGFX_Config.h"
#include "ble.h"
#include "ui_adapter.h"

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
  
  ui_adapter_init();

  // Initialize BLE Server
  initBLE();
}

// BLE update interval
static unsigned long lastBLEUpdate = 0;
const unsigned long BLE_UPDATE_INTERVAL = 2000;  // Send BLE data every 2 seconds

// Track BLE connection state for UI updates
static bool lastBLEConnected = false;

// DHT22 needs >= 2 s between reads; keep the last good reading in between
static unsigned long lastSensorRead = 0;
const unsigned long SENSOR_READ_INTERVAL = 2500;
static int current_temp = UI_VALUE_NONE;
static int current_humidity = UI_VALUE_NONE;
static uint8_t sensorFailures = 0;
const uint8_t SENSOR_MAX_FAILURES = 5;  // ~12 s of failed reads -> show "--"

static void readSensor()
{
  unsigned long now = millis();
  if (lastSensorRead != 0 && now - lastSensorRead < SENSOR_READ_INTERVAL) {
    return;
  }
  lastSensorRead = now;

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  // A failed read returns NaN; (int)NaN is garbage (about -2^31)
  if (isnan(t) || isnan(h)) {
    Serial.println("[DHT] read failed");
    if (sensorFailures < SENSOR_MAX_FAILURES && ++sensorFailures == SENSOR_MAX_FAILURES) {
      current_temp = UI_VALUE_NONE;
      current_humidity = UI_VALUE_NONE;
    }
    return;
  }
  sensorFailures = 0;
  current_temp = (int)lroundf(t);
  current_humidity = (int)lroundf(h);
}

void loop()
{
  readSensor();
  bool sensorValid = current_temp != UI_VALUE_NONE;
  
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
  ui_adapter_set_current_temp(current_temp);
  ui_adapter_set_humidity(current_humidity);

  // Thermostat control logic
  int target_temperature = ui_adapter_get_target_temp();
  int thermostat_mode = ui_adapter_get_mode();
  bool relayActive = false;

  if(!sensorValid) { // No reading: never drive the relay blind
    digitalWrite(11, LOW);
    ui_adapter_set_status(thermostat_mode == 0 ? UI_STATUS_OFF : UI_STATUS_IDLE);
  } else if(thermostat_mode == 1) { // Heating mode
    if(current_temp < target_temperature) {
      digitalWrite(11, HIGH);
      led = 1;
      relayActive = true;
      ui_adapter_set_status(UI_STATUS_HEATING);
    } else {
      digitalWrite(11, LOW);
      ui_adapter_set_status(UI_STATUS_IDLE);
    }
  } else if(thermostat_mode == 2) { // Cooling mode
    if(current_temp > target_temperature) {
      digitalWrite(11, HIGH);
      led = 1;
      relayActive = true;
      ui_adapter_set_status(UI_STATUS_COOLING);
    } else {
      digitalWrite(11, LOW);
      ui_adapter_set_status(UI_STATUS_IDLE);
    }
  } else { // Off mode
    digitalWrite(11, LOW);
    ui_adapter_set_status(UI_STATUS_OFF);
  }

  // Send data over BLE at regular intervals
  unsigned long now = millis();
  // Only send real readings: the gateway forwards them to Home Assistant
  if (sensorValid && now - lastBLEUpdate >= BLE_UPDATE_INTERVAL) {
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

  ui_adapter_tick();
  delay( 5 );
}
