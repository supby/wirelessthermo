#ifndef ROOM_SENSOR_H
#define ROOM_SENSOR_H

#include <Wire.h>

// Room temperature/humidity from a Bosch BME280 (temp + humidity + pressure)
// or BMP280 (temp + pressure only) on the I2C port (SDA GPIO 2, SCL GPIO 1,
// shared with the FT6236 touch controller).
//
// The chip is detected by its ID at address 0x76 or 0x77, so either module
// variant works. If no sensor answers, detection is retried every few
// seconds, so a sensor plugged in later is picked up.

enum RoomSensorType {
    ROOM_SENSOR_NONE,
    ROOM_SENSOR_BME280,
    ROOM_SENSOR_BMP280,
};

// Call once after the I2C bus is started (Wire.begin(SDA, SCL))
void roomSensorBegin(TwoWire &wire);

// Call from loop(): takes a new reading every few seconds
void roomSensorLoop();

RoomSensorType roomSensorType();

// Temperature in tenths of °C (214 = 21.4 °C), humidity in whole %RH.
// UI_VALUE_NONE (see ui_adapter.h) when there is no reading; humidity is
// always UI_VALUE_NONE with a BMP280.
int roomSensorTemperatureTenths();
int roomSensorHumidity();

#endif
