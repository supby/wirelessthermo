#include "room_sensor.h"
#include "ui_adapter.h"
#include <Arduino.h>
#include <Adafruit_BME280.h>
#include <Adafruit_BMP280.h>
#include <math.h>

static const uint8_t ADDRESSES[] = {0x76, 0x77};
static const uint8_t REG_CHIP_ID = 0xD0;
static const uint8_t CHIP_ID_BME280 = 0x60;
// 0x58 is the production BMP280; 0x56/0x57 are early samples
static bool isBmp280Id(uint8_t id) { return id == 0x56 || id == 0x57 || id == 0x58; }

// Forced mode every few seconds keeps self-heating negligible
static const unsigned long READ_INTERVAL_MS = 2500;
static const unsigned long DETECT_INTERVAL_MS = 10000;
static const uint8_t MAX_FAILURES = 5;  // ~12 s of failed reads -> no reading

static TwoWire *bus = nullptr;
static Adafruit_BME280 bme;
static Adafruit_BMP280 *bmp = nullptr;  // needs the bus in its constructor
static RoomSensorType type = ROOM_SENSOR_NONE;
static unsigned long lastRead = 0;
static unsigned long lastDetect = 0;
static bool detectedOnce = false;
static uint8_t failures = 0;
static int temperatureTenths = UI_VALUE_NONE;
static int humidity = UI_VALUE_NONE;

static int readChipId(uint8_t addr)
{
    bus->beginTransmission(addr);
    bus->write(REG_CHIP_ID);
    if (bus->endTransmission(false) != 0) {
        return -1;  // nothing at this address
    }
    if (bus->requestFrom(addr, (uint8_t)1) != 1) {
        return -1;
    }
    return bus->read();
}

static void detect()
{
    lastDetect = millis();
    detectedOnce = true;
    for (uint8_t addr : ADDRESSES) {
        int id = readChipId(addr);
        if (id < 0) {
            continue;
        }
        if (id == CHIP_ID_BME280) {
            if (bme.begin(addr, bus)) {
                bme.setSampling(Adafruit_BME280::MODE_FORCED,
                                Adafruit_BME280::SAMPLING_X1,   // temperature
                                Adafruit_BME280::SAMPLING_X1,   // pressure
                                Adafruit_BME280::SAMPLING_X1,   // humidity
                                Adafruit_BME280::FILTER_OFF);
                type = ROOM_SENSOR_BME280;
                Serial.printf("[SENSOR] BME280 at 0x%02X\n", addr);
                return;
            }
        } else if (isBmp280Id(id)) {
            if (bmp->begin(addr, id)) {
                bmp->setSampling(Adafruit_BMP280::MODE_FORCED,
                                 Adafruit_BMP280::SAMPLING_X1,  // temperature
                                 Adafruit_BMP280::SAMPLING_X1,  // pressure
                                 Adafruit_BMP280::FILTER_OFF,
                                 Adafruit_BMP280::STANDBY_MS_1);
                type = ROOM_SENSOR_BMP280;
                Serial.printf("[SENSOR] BMP280 at 0x%02X (no humidity)\n", addr);
                return;
            }
        } else {
            Serial.printf("[SENSOR] unknown chip id 0x%02X at 0x%02X\n", id, addr);
        }
    }
    Serial.println("[SENSOR] no BME280/BMP280 found on I2C (0x76/0x77)");
}

static void lose()
{
    Serial.println("[SENSOR] sensor lost, will look for it again");
    type = ROOM_SENSOR_NONE;
    temperatureTenths = UI_VALUE_NONE;
    humidity = UI_VALUE_NONE;
    failures = 0;
}

void roomSensorBegin(TwoWire &wire)
{
    bus = &wire;
    if (!bmp) {
        bmp = new Adafruit_BMP280(bus);
    }
    detect();
}

void roomSensorLoop()
{
    if (!bus) {
        return;
    }
    unsigned long now = millis();

    if (type == ROOM_SENSOR_NONE) {
        if (!detectedOnce || now - lastDetect >= DETECT_INTERVAL_MS) {
            detect();
        }
        return;
    }

    if (lastRead != 0 && now - lastRead < READ_INTERVAL_MS) {
        return;
    }
    lastRead = now;

    float t = NAN;
    float h = NAN;
    bool ok;
    if (type == ROOM_SENSOR_BME280) {
        ok = bme.takeForcedMeasurement();
        if (ok) {
            t = bme.readTemperature();
            h = bme.readHumidity();
        }
    } else {
        ok = bmp->takeForcedMeasurement();
        if (ok) {
            t = bmp->readTemperature();
        }
    }

    // Sanity range: a disconnected bus reads as garbage, not as an error
    if (!ok || isnan(t) || t < -40.0f || t > 85.0f ||
        (type == ROOM_SENSOR_BME280 && (isnan(h) || h < 0.0f || h > 100.0f))) {
        Serial.println("[SENSOR] read failed");
        if (++failures >= MAX_FAILURES) {
            lose();
        }
        return;
    }

    failures = 0;
    temperatureTenths = (int)lroundf(t * 10.0f);
    humidity = type == ROOM_SENSOR_BME280 ? (int)lroundf(h) : UI_VALUE_NONE;
}

RoomSensorType roomSensorType()
{
    return type;
}

int roomSensorTemperatureTenths()
{
    return temperatureTenths;
}

int roomSensorHumidity()
{
    return humidity;
}
