# Thermostat UI Implementation

This document describes the thermostat UI that has been added to the CrowPanel Terminal 3.5" SPI Capacitive display project.

## Overview

A complete thermostat interface has been implemented using LVGL (Light and Versatile Graphics Library) that integrates with the existing DHT22 temperature and humidity sensor. The thermostat provides automatic temperature control with visual feedback and user interaction.

## Features

### Main Screen (ui_Screen1)
- **Temperature Display**: Shows current temperature from DHT22 sensor
- **Humidity Display**: Shows current humidity from DHT22 sensor  
- **LED Control Buttons**: Original ON/OFF buttons for manual LED control
- **Thermostat Button**: New blue button to navigate to the thermostat screen

### Thermostat Screen (ui_ThermostatScreen)
- **Current Temperature**: Real-time display of sensor readings
- **Target Temperature**: User-settable target temperature (10°C - 30°C range)
- **Temperature Controls**: 
  - Green "+" button to increase target temperature
  - Red "-" button to decrease target temperature
- **Status Display**: Shows current thermostat mode (HEATING/COOLING/IDLE/OFF)
- **Humidity Display**: Real-time humidity readings
- **Back Button**: Returns to main screen

## Thermostat Logic

The thermostat operates in heating mode by default (`thermostat_mode = 1`):

### Heating Mode
- When current temperature < target temperature: Activates heating (LED ON)
- When current temperature >= target temperature: Turns off heating (LED OFF)
- Status shows "HEATING" (orange) when active, "IDLE" (green) when not needed

### Cooling Mode (configurable)
- When current temperature > target temperature: Activates cooling (LED ON)
- When current temperature <= target temperature: Turns off cooling (LED OFF)
- Status shows "COOLING" (blue) when active, "IDLE" (green) when not needed

### Off Mode
- No automatic control
- Status shows "OFF" (gray)

## Hardware Integration

### Sensors
- **DHT22**: Connected to pin 40 for temperature and humidity readings
- **Touch Screen**: FT6236 capacitive touch controller on I2C pins 1 (SCL) and 2 (SDA)

### Output Control
- **GPIO Pin 11**: Controls heating/cooling element (represented by LED in demo)
- **Display**: 3.5" ILI9488 SPI display with 480x320 resolution

### Display Configuration
- **SPI Pins**: MOSI(13), MISO(14), SCK(12), CS(3), DC(42), BL(46)
- **Color Depth**: 16-bit RGB565
- **Orientation**: Landscape (rotation 3)

## File Structure

### Core UI Files
- `src/ui.c` - Main UI initialization and event handlers
- `src/ui_Screen1.c` - Main screen layout and controls
- `src/ui_ThermostatScreen.c` - Thermostat screen layout and controls
- `include/ui.h` - UI declarations and function prototypes

### Main Application
- `src/main.cpp` - Main application with sensor reading and thermostat logic
- `src/FT6236.cpp` - Touch screen driver implementation
- `include/FT6236.h` - Touch screen driver header

### Configuration
- `lv_conf.h` - LVGL library configuration
- `platformio.ini` - Project dependencies and build configuration

## User Interface Colors

### Color Scheme
- **Background**: Dark gray (#1E1E1E) for modern appearance
- **Current Temperature**: Blue (#00AAFF) for cool/current readings
- **Target Temperature**: Orange (#FF6600) for warm/target settings
- **Increase Button**: Green (#4CAF50) for positive actions
- **Decrease Button**: Red (#F44336) for negative actions
- **Status Colors**:
  - Heating: Orange (#FF6600)
  - Cooling: Blue (#0066FF)  
  - Idle: Green (#00AA00)
  - Off: Gray (#888888)

## Usage Instructions

1. **Power On**: Device starts on main screen showing current temperature and humidity
2. **Navigate to Thermostat**: Touch the blue "THERMOSTAT" button
3. **Set Target Temperature**: Use "+" and "-" buttons to adjust desired temperature
4. **Monitor Status**: Watch the status indicator to see thermostat activity
5. **Return to Main**: Touch "BACK" button to return to main screen

## Technical Specifications

### Memory Usage
- **RAM**: 40.4% (132,544 bytes of 327,680 bytes)
- **Flash**: 32.3% (1,078,185 bytes of 3,342,336 bytes)

### Libraries Used
- **LVGL**: v8.4.0 - Graphics library
- **LovyanGFX**: v1.2.7 - Display driver
- **DHT sensor library**: v1.4.6 - Temperature/humidity sensor
- **Adafruit Unified Sensor**: v1.1.15 - Sensor abstraction

### Performance
- **Display Refresh**: 30ms intervals
- **Touch Input**: 30ms polling rate
- **Sensor Reading**: 5ms loop cycle
- **Temperature Range**: 10°C to 30°C (adjustable in code)

## Customization Options

### Temperature Range
Modify the range limits in `ui_event_TempUp()` and `ui_event_TempDown()` functions:
```c
if(target_temperature < 30)  // Maximum temperature
if(target_temperature > 10)  // Minimum temperature
```

### Thermostat Mode
Change the default mode in `src/ui.c`:
```c
int thermostat_mode = 1; // 0=off, 1=heating, 2=cooling
```

### Colors and Styling
Modify color values in `src/ui_ThermostatScreen.c` using `lv_color_hex()` function calls.

### Sensor Pin Configuration
Update pin definitions in `src/main.cpp`:
```c
#define DHTPIN 40     // DHT22 sensor pin
#define DHTTYPE DHT22 // Sensor type
```

This thermostat UI provides a complete, professional-grade interface for temperature control applications using the ESP32-S3 microcontroller and LVGL graphics library.
