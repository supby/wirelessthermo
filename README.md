# WirelessThermo

A wireless thermostat for a gas boiler, built from two ESP32 devices:

- **Controller** (`wirelessthermo_controller/`): the wall thermostat. It has a touchscreen, measures the room temperature and humidity, and lets you set the target and the mode.
- **Gateway** (`wirelessthermo_gateway/`): drives the boiler over **OpenTherm**, links to **Home Assistant** over WiFi/MQTT, and has a web UI. It talks to the controller over **Bluetooth Low Energy (BLE)**.

![Controller screen: heating, idle, off](wirelessthermo_controller/docs/screens-overview.png)

*The wall controller's screen: heating (room below target), idle (target reached), off (no sensor reading yet).*

## System overview

```
┌──────────────────────────┐        BLE         ┌──────────────────────────┐  OpenTherm  ┌────────────┐
│ wirelessthermo_controller│ ◄────────────────► │  wirelessthermo_gateway  │ ◄─────────► │ Gas boiler │
│                          │  room temp/hum,    │                          │   adapter   └────────────┘
│ ESP32-S3 CrowPanel 3.5"  │  target, mode      │ ESP32 (WROOM-32U) or     │
│ 480×320 touchscreen      │ ──────────────►    │ ESP32-C3 (Lolin C3 Mini) │
│ LVGL UI (EEZ Studio)     │                    │ SSD1306 OLED (optional)  │
│ BME280 / BMP280 (I2C)    │                    │ Web UI + REST API        │
└──────────────────────────┘                    └────────────┬─────────────┘
                                                             │ WiFi / MQTT
                                                ┌────────────▼─────────────┐
                                                │ Home Assistant           │
                                                │ (MQTT Discovery)         │
                                                └──────────────────────────┘
```

## Who controls the heating

The gateway setting **Heating control** (`controlSource`) picks who decides whether the boiler heats:

| Setting | Decides | How |
|---|---|---|
| **Home Assistant** (default) | Home Assistant | HA sends *Central heating* on/off and the *Flow setpoint* over MQTT. |
| **Bluetooth controller** | the wall controller | The gateway heats from the controller's room temperature and target: on at 0.2 °C below the target, off at 0.2 °C above it. The flow temperature rises with how far the room is below the target (35 °C at the target, +10 °C per °C below it, at most 60 °C). |

Either way there is a fail-safe: if the control source goes silent for 15 minutes, the gateway falls back to a low fixed flow setpoint. See the [gateway README](wirelessthermo_gateway/README.md) for the details, the MQTT topics and the Home Assistant entities.

## BLE link

| | Controller | Gateway |
|---|---|---|
| Role | Peripheral / GATT server, advertises as `WirelessThermo` | Central / client (NimBLE): scans for the service, connects, subscribes |
| Enabled | always | **off by default** (`bleEnabled`); selecting *Bluetooth controller* turns it on |

| Field | Value |
|-------|-------|
| Service UUID | `4fafc201-1fb5-459e-8fcc-c5c9c331914b` |
| Characteristic UUID | `beb5483e-36e1-4688-b7f5-ea07361b26a8` |
| Properties | Read, Write, Notify |

**Controller → gateway** (notify, every 2 s, only while the controller has a sensor reading):

```json
{"temp":21.4,"hum":45,"target":22,"mode":1,"relay":1}
```

| Key | Meaning |
|---|---|
| `temp` | room temperature, °C, one decimal |
| `hum` | relative humidity, %. Left out when there is none (e.g. a BMP280) |
| `target` | target temperature, °C, whole degrees |
| `mode` | 0 = off, 1 = heating, 2 = cooling |
| `relay` | 1 while the controller calls for heat (same 0.2 °C margin as the gateway) |

**Gateway → controller** (write): the controller accepts `{"target":N}` and/or `{"mode":N}`. The gateway has functions for this (`sendBLETargetTemp`, `sendBLEMode`), but nothing calls them yet, so the target and mode are set only on the controller.

## Subprojects

| Directory | Description |
|-----------|-------------|
| [`wirelessthermo_controller/`](wirelessthermo_controller/) | Touchscreen thermostat: room sensor, LVGL UI, BLE server |
| [`wirelessthermo_gateway/`](wirelessthermo_gateway/) | Boiler gateway: OpenTherm master, WiFi, MQTT + Home Assistant discovery, web UI, BLE client, firmware update over WiFi |

## Technology stack

| | Controller | Gateway |
|-------|--------|--------|
| MCU | ESP32-S3 (Elecrow CrowPanel ESP32 Terminal 3.5") | ESP32-WROOM-32U dev board (recommended) or ESP32-C3 Lolin C3 Mini |
| Framework | Arduino (PlatformIO) | Arduino (PlatformIO) |
| Display | 3.5" ILI9488 SPI TFT, FT6236 touch, LVGL 8 (UI designed in EEZ Studio) | 128×64 SSD1306 OLED (optional) |
| Sensor / I/O | BME280 or BMP280 on I2C | OpenTherm adapter |
| Communication | BLE server | BLE client (NimBLE), WiFi, MQTT |
| Storage | none | NVS (settings) |
| Web | none | Embedded React SPA, REST API |

## Getting started

### Prerequisites

- [PlatformIO](https://platformio.org/) (CLI or IDE plugin)
- USB cables for both boards
- Node.js, only to change the gateway's web UI (`wirelessthermo_gateway/www/`)

### 1. Flash the controller

```bash
cd wirelessthermo_controller
pio run -e esp32-s3-devkitc-1 -t upload
```

If the upload says *No serial data received*, put the board in download mode: hold **BOOT**, tap **RST**, release **BOOT**, then upload again. The first attempt after that sometimes fails too; retry once.

Wire the room sensor to the board's I2C port (5 V, with a level shifter on the board). Use a BME280 module with its own regulator and level shifters. See the [controller README](wirelessthermo_controller/README.md).

### 2. Build and flash the gateway

```bash
cd wirelessthermo_gateway/www
npm install && npm run build:embed
cd ..
pio run -e esp32dev -t upload     # or: -e lolin_c3_mini
```

Later updates can go over WiFi from the web UI (**Settings → Firmware update**).

### 3. Set up the gateway

1. Connect to the `wirelessthermo` access point (password `wirelessthermo`), open http://192.168.4.1, and enter your WiFi and MQTT settings.
2. Home Assistant finds the gateway through MQTT Discovery as a device named **Boiler**.
3. To let the wall controller run the heating, set **Heating control** to **Bluetooth controller** in the gateway's settings. That also turns BLE on, and the gateway then finds and connects to the controller by itself.

## Project structure

```
wirelessthermo/
├── wirelessthermo_controller/   # Wall thermostat (ESP32-S3 CrowPanel)
├── wirelessthermo_gateway/      # Boiler gateway (ESP32 / ESP32-C3)
├── README.md                    # This file
└── LICENSE
```

## License

See [LICENSE](LICENSE) for details. A few board support files in the controller come from Elecrow's CrowPanel example code: see [Credits](wirelessthermo_controller/README.md#credits).
