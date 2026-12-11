# WirelessThermo Controller

Touchscreen thermostat controller running on an ESP32-S3 with a 3.5" capacitive display. Reads temperature and humidity from a BME280 sensor (or temperature only from a BMP280), displays a full thermostat UI built with LVGL, and controls a heating/cooling output based on user-defined target temperature.

## Hardware

| Component | Details |
|-----------|---------|
| MCU | ESP32-S3 (CrowPanel Terminal 3.5" board) |
| Display | 3.5" ILI9488 SPI TFT, 480×320 pixels |
| Touch | FT6236 capacitive controller (I2C) |
| Sensor | BME280 (temperature + humidity) or BMP280 (temperature only) on the I2C port, address 0x76 or 0x77, detected automatically |
| Output | GPIO 11 — heating/cooling relay or LED |
| Backlight | GPIO 46 |

### Pin Map

| Function | GPIO |
|----------|------|
| SPI MOSI | 13 |
| SPI MISO | 14 |
| SPI SCK | 12 |
| LCD CS | 3 |
| LCD DC | 42 |
| LCD BL | 46 |
| Touch SDA | 2 |
| Touch SCL | 1 |
| Sensor I2C (shared with touch) | SDA 2, SCL 1 |
| Relay/LED | 11 |

## Architecture

```
┌─────────────────────────────────────────────────┐
│                   main.cpp                       │
│  setup(): HW init → LVGL init → UI init         │
│  loop():  read BME280 → update UI → control     │
│           relay → lv_timer_handler()             │
└────────────┬────────────────────────┬────────────┘
             │                        │
     ┌───────▼───────┐       ┌───────▼────────┐
     │  LVGL + UI    │       │  LovyanGFX     │
     │  (ui_*.c)     │       │  (LGFX_Config) │
     └───────┬───────┘       └────────────────┘
             │
     ┌───────▼───────┐
     │  FT6236       │
     │  Touch Driver │
     └───────────────┘
```

### Room sensor

The sensor plugs into the board's I2C port (HY2.0-4P). The port runs at 5 V, with a level shifter to the ESP32's 3.3 V. Use a module with its own regulator and level shifters, e.g. the GY-BME280 5V board. Order from the GND side: GND, VCC, SDA, SCL. SDA and SCL cannot be told apart with a meter (both are pulled up to 5 V): if the screen shows `--°C`, swap them; a swap does no harm. The firmware looks for the sensor again every 10 s.

### Thermostat Modes

| Mode | Behavior |
|------|----------|
| Heating (1) | Activates relay when current temp < target |
| Cooling (2) | Activates relay when current temp > target |
| Off (0) | No automatic control |

Target temperature range: 10°C – 30°C, adjustable via on-screen buttons.

## UI

The interface was designed with SquareLine Studio (LVGL 8.3) and consists of:

- **Top Bar** — Bluetooth status icon, date/time display
- **Thermostat Screen** — Current temperature, target temperature with +/- controls, humidity reading, mode status indicator

Color-coded status: orange = heating, blue = cooling, green = idle, gray = off.

## Desktop Simulator

A native SDL2 simulator lets you develop and test the UI without hardware. It uses the same LVGL UI source files but replaces hardware I/O with SDL2 rendering and simulated sensor data.

```bash
# Install SDL2 (Ubuntu/Debian)
sudo apt install libsdl2-dev

# Build and run
pio run -e simulator
./.pio/build/simulator/program
```

Mouse clicks simulate touch input. See `SIMULATOR_README.md` for full details.

## Build

Requires [PlatformIO](https://platformio.org/).

```bash
# Build for hardware
pio run -e esp32-s3-devkitc-1

# Upload to device
pio run -e esp32-s3-devkitc-1 -t upload

# Monitor serial output
pio device monitor -b 115200
```

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| LVGL | ^8.3.6 | Graphics and UI framework |
| LovyanGFX | ^1.1.8 | Display driver (ILI9488 SPI) |
| Adafruit BME280 Library | ^2.2.4 | BME280 temperature/humidity sensor |
| Adafruit BMP280 Library | ^2.6.8 | BMP280 temperature sensor |

## Project Structure

```
wirelessthermo_controller/
├── include/
│   ├── FT6236.h          # Touch controller driver
│   ├── LGFX_Config.h     # Display SPI/panel configuration
│   ├── ui.h              # UI declarations and globals
│   ├── ui_comp*.h        # LVGL component headers
│   ├── ui_events.h       # UI event declarations
│   └── ui_helpers.h      # UI utility functions
├── src/
│   ├── main.cpp          # Hardware entry point (ESP32)
│   ├── main_simulator.cpp # Desktop simulator entry point
│   ├── FT6236.cpp        # Touch driver implementation
│   ├── ui.c              # UI initialization and events
│   ├── ui_ThermostatScreen.c  # Thermostat screen layout
│   ├── ui_comp*.c        # LVGL custom components
│   ├── ui_helpers.c      # UI utility implementations
│   └── ui_img_*.c        # Embedded image assets
├── platformio.ini        # Build configuration (hw + simulator)
├── lv_conf.h             # LVGL library settings
├── esp32-s3-devkitc-1-myboard.json  # Custom board definition
├── THERMOSTAT_UI_README.md   # Detailed UI documentation
├── SIMULATOR_README.md       # Simulator setup guide
└── TOP_BAR_README.md         # Top bar component docs
```
