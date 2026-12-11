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
     │  ui_adapter   │       │  LovyanGFX     │
     │  + src/ui/    │       │  (LGFX_Config) │
     │  (EEZ, LVGL)  │       └────────────────┘
     └───────┬───────┘
             │
     ┌───────▼───────┐
     │  FT6236       │
     │  Touch Driver │
     └───────────────┘
```

### Room sensor

The sensor plugs into the board's I2C port (HY2.0-4P). The port runs at 5 V, with a level shifter to the ESP32's 3.3 V. Use a module with its own regulator and level shifters, e.g. the GY-BME280 5V board. Order from the GND side: GND, VCC, SDA, SCL. SDA and SCL cannot be told apart with a meter (both are pulled up to 5 V): if the screen shows `--°C`, swap them; a swap does no harm. The firmware looks for the sensor again every 10 s.

### Thermostat modes

The room temperature is kept in tenths of a degree; the target is set in whole degrees (10–30 °C). Control uses the same 0.2 °C margin as the gateway, so the screen's status matches what the boiler does when the gateway runs the heating:

| Mode | Behaviour |
|------|----------|
| Heat (1) | HEATING (relay on) from target − 0.2 °C, IDLE (relay off) from target + 0.2 °C; in between the last state holds |
| Cool (2) | The mirror image. Only settable over BLE; the screen offers OFF and HEAT |
| Off (0) | Relay off |

With no sensor reading, the relay stays off and nothing is sent over BLE. Changing the mode starts from off.

## UI

| Heating | Idle | Off |
|---|---|---|
| ![Heating](docs/screen-heating.png) | ![Idle](docs/screen-idle.png) | ![Off, no sensor](docs/screen-off.png) |
| Room 21.4 °C, below the 22 °C target minus the margin: the arc is orange, the boiler heats. | Room 22.3 °C, above the target plus the margin: blue arc, IDLE. | Mode OFF, no sensor reading yet (`--`), gateway not connected (grey Bluetooth icon). |

The screen is designed in [EEZ Studio](https://www.envox.eu/studio/) (`eez_ui.eez-project`, LVGL 8.4). Its generated code is in `src/ui/`. `src/ui_adapter.cpp` connects it to the application: it fills in the values and handles the buttons. `main.cpp` only calls the adapter.

- **Top bar:** Bluetooth icon (blue while the gateway is connected), humidity.
- **Arc:** room temperature (one decimal) and target. Drag the arc to change the target. The arc's colour shows the status: orange heating, blue idle, grey off. The status text sits under the arc.
- **MODE:** OFF / HEAT selector. The highlighted button is the current mode.
- **TARGET:** − / + change the target by 1 °C.

After changing the design in EEZ Studio, use *Build* to regenerate `src/ui/`. Widget names must stay as `ui_adapter.cpp` uses them (`objects.<name>`).

## BLE

The controller is a BLE peripheral advertising as `WirelessThermo`. Every 2 s it notifies `{"temp":21.4,"hum":45,"target":22,"mode":1,"relay":1}`. It accepts writes of `{"target":N}` / `{"mode":N}`. UUIDs and details are in the [root README](../README.md#ble-link).

## Desktop Simulator

> **Currently broken:** `pio run -e simulator` doesn't build. `lv_conf.h` takes the tick from Arduino's `millis()`, and `main_simulator.cpp` still uses the old SquareLine widget names.

The SDL2 simulator in `src/main_simulator.cpp` (see `SIMULATOR_README.md`) was meant to run the UI on the desktop with mouse input.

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

If the upload says *No serial data received*, put the board in download mode: hold **BOOT**, tap **RST**, release **BOOT**, then upload again. The first attempt after that sometimes fails too; retry once.

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| LVGL | ^8.4.0 | Graphics and UI framework |
| LovyanGFX | ^1.1.8 | Display driver (ILI9488 SPI) |
| Adafruit BME280 Library | ^2.2.4 | BME280 temperature/humidity sensor |
| Adafruit BMP280 Library | ^2.6.8 | BMP280 temperature sensor |
| ArduinoJson | ^6.21.3 | BLE JSON messages |

## Project Structure

```
wirelessthermo_controller/
├── include/
│   ├── ble.h              # BLE server: UUIDs, data/command structs
│   ├── FT6236.h           # Touch controller driver
│   ├── LGFX_Config.h      # Display SPI/panel configuration
│   ├── room_sensor.h      # BME280/BMP280 detection and reading
│   └── ui_adapter.h       # Interface between main.cpp and the UI
├── src/
│   ├── main.cpp           # Hardware entry point: sensor, control, BLE
│   ├── ble.cpp            # BLE server
│   ├── room_sensor.cpp    # BME280/BMP280 on I2C
│   ├── ui_adapter.cpp     # Fills the EEZ widgets, handles UI actions
│   ├── FT6236.cpp         # Touch driver
│   ├── main_simulator.cpp # Desktop simulator (broken, see above)
│   └── ui/                # Generated by EEZ Studio: screens.c/h, actions.h, ...
├── docs/                # Screenshots of the main screen (rendered from the real UI code)
├── eez_ui.eez-project     # EEZ Studio UI project
├── platformio.ini         # Build configuration (hw + simulator)
├── lv_conf.h              # LVGL library settings
├── THERMOSTAT_UI_README.md, TOP_BAR_README.md  # Outdated: old SquareLine UI
└── SIMULATOR_README.md    # Simulator setup guide
```

## Credits

These board support files come from Elecrow's example project for the CrowPanel Terminal 3.5" board. They are not original work of this project and are not covered by its MIT license:

| File | Purpose |
|------|---------|
| `src/FT6236.cpp`, `include/FT6236.h` | FT6236 touch controller driver |
| `include/LGFX_Config.h` | LovyanGFX display configuration |
| `esp32-s3-devkitc-1-myboard.json` | PlatformIO board definition |
| `lv_conf.h` | LVGL configuration (two settings changed) |
