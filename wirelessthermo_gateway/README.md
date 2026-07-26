# WirelessThermo Gateway

IoT gateway running on an ESP32-C3 (Lolin C3 Mini) that bridges the wireless thermostat system to your network. Provides WiFi connectivity, an MQTT client for home automation integration, an embedded web interface for configuration and monitoring, and a small OLED status display.

## Hardware

| Component | Details |
|-----------|---------|
| MCU | ESP32-C3 (Lolin C3 Mini) |
| Display | SSD1306 OLED, 128×64 pixels (I2C) |
| Flash Storage | SPIFFS for persistent configuration |

### Pin Map

| Function | GPIO |
|----------|------|
| I2C SDA (OLED) | 6 |
| I2C SCL (OLED) | 8 |

## Architecture

```
┌───────────────────────────────────────────────────────┐
│                     main.cpp                           │
│  setup(): display → config → WiFi → MQTT → webserver  │
│  loop():  handleClient() + handleMQTTLoop()            │
└──────┬──────────┬──────────┬──────────┬───────────────┘
       │          │          │          │
┌──────▼──┐ ┌────▼────┐ ┌───▼───┐ ┌───▼────┐
│  WiFi   │ │  MQTT   │ │ Web   │ │Display │
│  Module │ │  Client │ │Server │ │ Module │
└─────────┘ └─────────┘ └───┬───┘ └────────┘
                             │
                    ┌────────▼────────┐
                    │  Embedded React │
                    │  SPA (www/)     │
                    └─────────────────┘
```

### Module Responsibilities

| Module | File(s) | Role |
|--------|---------|------|
| WiFi | wifi.cpp/h | Connects to configured AP; falls back to its own Access Point |
| MQTT | mqtt.cpp/h | Pub/sub client with auto-reconnect; subscribes to command topic |
| Web Server | webserver.cpp/h | HTTP server on port 80; serves React SPA and REST API |
| Config | config.cpp/h | SPIFFS-backed JSON configuration (WiFi creds, MQTT settings) |
| Display | display.cpp/h | OLED status showing WiFi/AP state, MQTT status, IP address |

## WiFi Behavior

1. Attempts to connect to the configured SSID (10 s timeout)
2. On success: operates in STA mode, displays IP
3. On failure: creates AP named `wirelessthermo` (password: `wirelessthermo`) for initial setup

## MQTT

- Subscribes to `<prefix>/command` for incoming commands
- Publishes to `<prefix>/<topic>` for sensor data and status
- Auto-reconnects every 5 seconds when disconnected
- Client ID generated from ESP32 chip MAC address

Default topic prefix: `wirelessthermo`

## Web Interface

A React single-page application embedded directly in firmware flash. Built with webpack and bundled into a single HTML file that gets compiled into the binary.

### Pages

| Route | Description |
|-------|-------------|
| `/` or `/status` | Device status — uptime, sensor readings, WiFi strength, MQTT state |
| `/settings` | Configuration form — WiFi credentials, MQTT broker settings |

### REST API

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/config` | GET | Retrieve current configuration |
| `/api/config` | POST | Save new configuration (triggers device restart) |
| `/api/status` | GET | Device status, sensor readings, connectivity info |

### Developing the Web UI

```bash
cd www

# Install dependencies
npm install

# Run dev server with mock API
npm start

# Build for embedding in firmware
npm run build:embed
```

The dev environment includes a mock Express server that simulates the device API.

## OLED Display

Shows at-a-glance device status:
- WiFi icon (connected) or "AP" text (access point mode)
- "MQTT" indicator when broker is connected
- Current IP address

## Build

Requires [PlatformIO](https://platformio.org/).

```bash
# Build web UI first (only needed when www/ changes)
cd www && npm run build:embed && cd ..

# Build firmware
pio run -e lolin_c3_mini

# Upload to device
pio run -e lolin_c3_mini -t upload

# Monitor serial output
pio device monitor -b 115200
```

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| ArduinoJson | ^6.21.3 | JSON serialization for config and API |
| Adafruit SSD1306 | ^2.5.13 | OLED display driver |
| PubSubClient | ^2.8 | MQTT client |

### Web UI (www/)

| Package | Purpose |
|---------|---------|
| React 18 | UI framework |
| react-router-dom 7 | Client-side routing |
| Webpack 5 | Bundler (produces single embedded HTML) |

## Project Structure

```
wirelessthermo_gateway/
├── include/
│   ├── config.h      # Configuration struct and SPIFFS interface
│   ├── display.h     # OLED display state and functions
│   ├── log.h         # Logging macros
│   ├── mqtt.h        # MQTT config struct and functions
│   ├── webserver.h   # HTTP route setup and handlers
│   └── wifi.h        # WiFi connection management
├── src/
│   ├── main.cpp      # Entry point — init sequence and main loop
│   ├── config.cpp    # SPIFFS config load/save (JSON)
│   ├── display.cpp   # SSD1306 OLED rendering
│   ├── mqtt.cpp      # MQTT connect/publish/subscribe logic
│   ├── webserver.cpp # HTTP routes and REST API handlers
│   └── wifi.cpp      # WiFi STA connection + AP fallback
├── www/              # React web interface
│   ├── src/
│   │   ├── App.jsx          # Main app with routing
│   │   ├── components/      # React components (header, footer, settings, status)
│   │   └── hooks/           # Custom React hooks
│   ├── public/              # Static assets
│   ├── scripts/             # Build helpers (create-embed.js)
│   ├── mock-server.js       # Dev mock API server
│   ├── webpack.config.js    # Webpack bundler config
│   └── package.json         # npm dependencies
├── platformio.ini    # PlatformIO build configuration
└── README.md         # This file
```

## Configuration Flow

1. First boot → no config → WiFi AP mode → user connects to `wirelessthermo` AP
2. User opens `http://192.168.4.1` in browser → settings page
3. User enters WiFi + MQTT credentials → saves → device restarts
4. Device connects to configured WiFi and MQTT broker
5. Subsequent configuration changes via the web UI trigger a restart
