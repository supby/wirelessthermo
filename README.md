# WirelessThermo

A wireless thermostat system built with two ESP32 devices that communicate over Bluetooth Low Energy (BLE). One device handles the user interface and local temperature control, while the other provides network connectivity and remote management.

## System Overview

```
┌─────────────────────────┐          BLE          ┌─────────────────────────┐
│ wirelessthermo_controller│ ◄─────────────────────► │  wirelessthermo_gateway  │
│                         │                         │                         │
│  ESP32-S3               │  Service UUID:          │  ESP32-C3 (Lolin C3)    │
│  3.5" Touchscreen       │  4fafc201-...914b       │  SSD1306 OLED           │
│  DHT22 Sensor           │                         │  WiFi + MQTT            │
│  Heating/Cooling Relay  │  Characteristic UUID:   │  Web UI (React)         │
│  LVGL UI                │  beb5483e-...1b26a8     │  REST API               │
└─────────────────────────┘                         └────────────┬────────────┘
                                                                 │
                                                          WiFi / MQTT
                                                                 │
                                                    ┌────────────▼────────────┐
                                                    │   Home Network /        │
                                                    │   Home Automation       │
                                                    │   (Home Assistant, etc) │
                                                    └─────────────────────────┘
```

## How Controller and Gateway Communicate

The two devices use **Bluetooth Low Energy (BLE)** as their communication link:

| Role | Device | BLE Function |
|------|--------|--------------|
| BLE Server (Peripheral) | wirelessthermo_controller (ESP32-S3) | Advertises a GATT service, exposes a read/write/notify characteristic with sensor data |
| BLE Client (Central) | wirelessthermo_gateway (ESP32-C3) | Scans for the service UUID, connects, reads values, and subscribes to notifications |

### Data Flow

1. **Controller → Gateway (BLE notify):** The controller reads the DHT22 sensor and pushes temperature/humidity values to the BLE characteristic. The gateway receives these via BLE notifications.
2. **Gateway → Network (MQTT publish):** The gateway forwards sensor readings and thermostat state to an MQTT broker under a configurable topic prefix (default: `wirelessthermo/`).
3. **Network → Gateway → Controller (commands):** Remote commands received via MQTT (`wirelessthermo/command`) or the web API can be relayed back to the controller through BLE characteristic writes.

### BLE Service Definition

| Field | Value |
|-------|-------|
| Service UUID | `4fafc201-1fb5-459e-8fcc-c5c9c331914b` |
| Characteristic UUID | `beb5483e-36e1-4688-b7f5-ea07361b26a8` |
| Properties | Read, Write, Notify |

The characteristic supports bidirectional communication — the gateway reads/subscribes for sensor data, and writes commands back to the controller.

## Subprojects

| Directory | Description |
|-----------|-------------|
| [`wirelessthermo_controller/`](wirelessthermo_controller/) | Touchscreen thermostat unit — sensor reading, LVGL UI, local heating/cooling control |
| [`wirelessthermo_gateway/`](wirelessthermo_gateway/) | Network gateway — WiFi, MQTT, embedded web interface, device configuration |
| [`support/`](support/) | Reference implementations and prototypes (BLE controller/gateway examples, original CrowPanel code) |

## Technology Stack

| Layer | Controller | Gateway |
|-------|--------|--------|
| MCU | ESP32-S3 | ESP32-C3 |
| Framework | Arduino (PlatformIO) | Arduino (PlatformIO) |
| Communication | BLE Server | BLE Client + WiFi + MQTT |
| Display | 3.5" ILI9488 TFT (LVGL) | 128×64 SSD1306 OLED |
| Sensor | DHT22 (temp + humidity) | — (receives from controller) |
| Storage | — | SPIFFS (JSON config) |
| Web | — | Embedded React SPA |
| Build Tool | PlatformIO | PlatformIO + Webpack (www/) |

## Network Integration

The gateway connects the thermostat to your home network and automation:

- **MQTT** — Publishes sensor data and subscribes to commands. Compatible with Home Assistant, Node-RED, and other MQTT-based systems.
- **Web UI** — Browser-based interface for monitoring status and configuring WiFi/MQTT settings. Served directly from the ESP32-C3 on port 80.
- **REST API** — Programmatic access to device configuration (`/api/config`) and status (`/api/status`).

## Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/) (CLI or IDE plugin)
- USB cables for flashing both devices
- Node.js (only if modifying the web UI in `wirelessthermo_gateway/www/`)

### First-Time Setup

1. **Flash the controller:**
   ```bash
   cd wirelessthermo_controller
   pio run -e esp32-s3-devkitc-1 -t upload
   ```

2. **Build and flash the gateway:**
   ```bash
   cd wirelessthermo_gateway/www
   npm install && npm run build:embed
   cd ..
   pio run -e lolin_c3_mini -t upload
   ```

3. **Configure WiFi:** Connect to the `wirelessthermo` AP from your phone/laptop, open `http://192.168.4.1`, and enter your WiFi and MQTT credentials.

4. **Pair devices:** Once both are powered on, the gateway automatically scans for and connects to the controller's BLE service.

## Project Structure

```
wirelessthermo/
├── wirelessthermo_controller/    # Thermostat display unit (ESP32-S3)
├── wirelessthermo_gateway/    # Network gateway (ESP32-C3)
├── support/                  # Reference code and prototypes
│   ├── esp32-s3-ble-gateway/  # BLE server example (ESP32-S3)
│   ├── esp32-c3-ble-controller/  # BLE client example (ESP32-C3)
│   └── CrowPanel_Terminal_3.5inch_SPI_Capacitive/  # Original display demo
├── README.md                 # This file
└── LICENSE
```

## License

See [LICENSE](LICENSE) for details.
