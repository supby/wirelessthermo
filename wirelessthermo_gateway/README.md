# WirelessThermo Gateway

IoT gateway running on an ESP32 (ESP32-WROOM-32U dev board, recommended) or an ESP32-C3 (Lolin C3 Mini) that bridges the wireless thermostat system to your network. Provides WiFi connectivity, an MQTT client for home automation integration, an embedded web interface for configuration and monitoring, and a small OLED status display.

It is also an **OpenTherm master**: through an OpenTherm adapter it controls the gas boiler (De Dietrich MCR3 Plus, `On/off OT` terminals) on behalf of Home Assistant, which finds it via MQTT Discovery.

## Hardware

| Component | Details |
|-----------|---------|
| MCU | ESP32 dev board with ESP32-WROOM-32U (external antenna, **recommended**), or ESP32-C3 (Lolin C3 Mini) |
| Display | SSD1306 OLED, 128×64 pixels (I2C, 3.3 V), optional |
| Flash | 4 MB: two 1.875 MB app slots (firmware update over WiFi with rollback), settings in NVS |
| OpenTherm adapter | Ihor Melnyk / DIYLESS style master adapter (opto-isolated) |

### Boards

The board is chosen at build time with the PlatformIO environment. Pins, WiFi TX power and the model name (shown in Home Assistant, on the status page and in the boot log) come from that environment's `build_flags` in `platformio.ini`; the OpenTherm pins can still be changed later in the web UI.

| | `esp32dev` (recommended) | `lolin_c3_mini` |
|---|---|---|
| Board | ESP32 dev board, ESP32-WROOM-32U | Lolin C3 Mini |
| Antenna | external, u.FL. **Never power it without the antenna** | weak PCB antenna |
| WiFi TX power | 19.5 dBm | 5 dBm (see below) |
| OpenTherm IN (adapter → ESP) | GPIO 19 | GPIO 8 (hat D2) |
| OpenTherm OUT (ESP → adapter) | GPIO 18 | GPIO 10 (hat D1) |
| OLED SDA / SCL | GPIO 27 / 14 | GPIO 6 / 5 |
| Serial log | `/dev/ttyUSB0` (CP2102) | `/dev/ttyACM0` (native USB) |
| Model name (`GATEWAY_MODEL`) | ESP32 (WROOM-32U) OpenTherm gateway | ESP32-C3 (Lolin C3 Mini) OpenTherm gateway |

Power the adapter's logic side and the OLED from **3V3**, not 5V/VIN: their pull-ups would put 5 V on the ESP's data pins. On the ESP32, avoid GPIO 6–11 (internal flash), 0/2/5/12/15 (strapping) and 34–39 (input only, no pull-ups).

Measured with the ESP32-WROOM-32U and its antenna: the setup access point was seen by a laptop at 77–94 % at every TX power from 5 to 19.5 dBm, and at 100 % at full power at about 1 m.

#### Lolin C3 Mini notes

The OpenTherm adapter here is an Ihor Melnyk / DIYLESS master shield in D1-mini format. On the C3 Mini the D1-mini header positions are D1 = GPIO 10, D2 = GPIO 8, D3 = GPIO 7 (onboard RGB LED), D4 = GPIO 6. The shield uses D2 for IN and D1 for OUT, so the OLED is wired to SDA 6 / SCL 5. Don't put anything else on GPIO 8 or 10.

**Don't stack the hat directly on the C3 Mini.** The board's antenna is weak, and with the hat on top of it the gateway's WiFi was not visible at all; without the hat it was seen at 70–85 % from about a metre away. Mount the hat beside the C3, or lift it well clear of the antenna end, and wire IN (GPIO 8), OUT (GPIO 10), power and GND. The firmware keeps the WiFi TX power at 5 dBm: with the hat stacked on, 8.5 dBm (the usual fix for this board) could not join the home WiFi, while 5 dBm could.

### Boiler wiring

- The adapter's boiler side goes to the boiler's 2-wire **`On/off OT`** terminals (polarity-independent). It **replaces** the existing on/off room thermostat receiver there: only one device may be on those terminals, a contact in parallel shorts the OpenTherm bus.
- Per the boiler manual: wiring by a qualified installer with the power off; keep low-voltage cables at least 10 cm from 230 V cables.
- The controller's relay (`wirelessthermo_controller`) is no longer needed for the boiler. It stays optional.

## Architecture

```
┌───────────────────────────────────────────────────────┐
│                     main.cpp                           │
│  setup(): display → config → boiler → BLE → WiFi →     │
│           MQTT → webserver                             │
│  loop():  boiler, web, MQTT, BLE, HA, display          │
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
| WiFi | wifi.cpp/h | Connects to configured AP; falls back to its own Access Point; mDNS (`wirelessthermo.local`) |
| MQTT | mqtt.cpp/h | Pub/sub client with auto-reconnect; subscribes to command topic |
| Web Server | webserver.cpp/h | HTTP server on port 80; serves React SPA and REST API |
| Config | config.cpp/h | Settings in NVS (WiFi creds, MQTT, OpenTherm, update password hash); one-time import of the old SPIFFS `/config.json` |
| OTA | ota.cpp/h | Firmware upload from the web UI, trial run and automatic rollback |
| Display | display.cpp/h | OLED status showing WiFi/AP state, MQTT status, IP address, boiler |
| Boiler | boiler.cpp/h | OpenTherm master (ihormelnyk/OpenTherm), fail-safe |
| Home Assistant | ha.cpp/h | MQTT Discovery, boiler state publishing, command handling |
| BLE | ble.cpp/h | BLE client to the wirelessthermo controller (room temp/humidity) |

## WiFi Behavior

1. No SSID saved: starts the setup access point `wirelessthermo` (password `wirelessthermo`) right away, at http://192.168.4.1
2. SSID saved: tries to connect (10 s). On success it runs in STA mode.
3. On failure: starts the setup access point, and keeps retrying the saved network every 60 s while no one is connected to the access point. Once the network is back (for example after the router has finished booting after a power cut), it leaves setup mode on its own.
4. BLE (link to the controller) stays off in setup mode, because the C3 has a single radio. It starts once the gateway is on the home WiFi.

### Finding the gateway: mDNS

The gateway announces itself as **`wirelessthermo.local`** over mDNS, so the web UI is at **http://wirelessthermo.local/** whatever IP address DHCP gives it. It also advertises an `_http._tcp` service named "WirelessThermo Gateway" (TXT: `path=/`, `model`, `version`), so service browsers and Home Assistant's zeroconf can see it. `wirelessthermo` is also its DHCP host name, which many routers show in their client list.

- Works on macOS, iOS, Windows 10+ and Linux with Avahi/systemd-resolved. Android resolves `.local` names only from Android 12 on.
- The name is fixed at build time (`GATEWAY_HOSTNAME` in `include/wifi.h`, or `-D GATEWAY_HOSTNAME=\"name\"`). Two gateways on one network would need different names.
- In setup mode the name works on the access point too, but http://192.168.4.1 is the reliable address there.
- `/api/status` reports it as `hostname`, and the Status page links to it.

## Boiler control (OpenTherm)

The setting **Heating control** (`controlSource`) chooses who decides **whether** to heat:

- **Home Assistant** (`ha`, default): HA decides whether to heat and **what flow-water setpoint** to use (e.g. from the radiator valves' `pi_heating_demand`) and sends it over MQTT.
- **Bluetooth controller** (`ble`): the gateway heats from the wireless thermostat's room temperature and target (sent over BLE, whole degrees or tenths). **Hot water is always on.** HA's *Central heating*, *Hot water* and *Flow setpoint* commands are ignored (and logged). Choosing this turns BLE on.
  - **When:** while the controller is in heating mode, heating starts at 0.2 °C below the target and stops at 0.2 °C above it. In between, the last decision holds. The gateway makes this decision itself and doesn't use the controller's `relay` flag. The controller uses the same 0.2 °C margin, so its screen shows HEATING or IDLE in step with the boiler.
  - **Flow temperature:** `bleFlowMin + bleFlowGain × (target − room)`, at most `bleFlowMax`, rounded to 0.5 °C. With the defaults (35 °C, 10 °C per °C, 60 °C): 35 °C at the target, 45 °C at 1 °C below, 55 °C at 2 °C below, 60 °C from 2.5 °C below. Near the target the boiler runs cool and at low power instead of switching on and off.
  - Controller off or in cooling mode: no heating. A reading without temperature or target counts as no data (fail-safe).

`sensor.boiler_control_source` shows which one is in charge. Either way the gateway only executes the decision:

- Every 1 s: status frame (ID 0) with the CH enable and DHW enable flags, then the control setpoint (ID 1, `TSet`), then two read frames in rotation:
  flow temp (ID 25), modulation (ID 17), return temp (ID 28), fault flags + OEM fault code (ID 5), DHW temp (ID 26), max CH setpoint (ID 57), OEM diagnostic code (ID 115).
- IDs the boiler answers with `UNKNOWN_DATA_ID` three times are no longer polled (the sensor stays `unknown`).
- While CH is disabled, `TSet` is sent as 10 °C.
- The flow setpoint is clamped to 20 °C … `chMaxSetpoint` (default 75 °C). If the boiler reports a lower max CH setpoint, that one is used.
- "OpenTherm connected" means a valid frame within the last 10 s.

### Heating curve (Home Assistant mode)

In Home Assistant mode, HA still decides **when** to heat, but the gateway can set the **flow temperature** from the outdoor temperature (weather compensation) instead of HA's *Flow setpoint*. Turn on **Set the flow temperature from the outdoor temperature** under Settings → Heating control.

- **Formula:** `flow = 20 + curveShift + curveSlope × (20 − outdoor)`, in 0.5 °C steps, between 20 °C and `chMaxSetpoint`. With slope 1.0 and shift 0: 30 °C at +10 °C outside, 40 °C at 0 °C, 50 °C at −10 °C.
  - **Slope:** the main setting. Underfloor heating typically needs 0.3–0.5, radiators 1.0–1.5. If rooms get too cold when it's cold outside, raise the slope.
  - **Shift:** moves the whole curve up or down. Raise it if rooms are slightly cold at all outdoor temperatures.
- **Outdoor temperature:** comes only from Home Assistant: the *Outdoor temperature* number entity on the Boiler device (MQTT `<prefix>/outdoor/set`). An HA automation copies the outside sensor to it, on every change and every 10 minutes.
- **Fallback:** a value older than 1 hour is not used. The gateway then uses HA's flow setpoint again until a new value arrives.
- **Controller mode** ignores the outdoor temperature completely: it uses only the controller's room temperature (see above).
- `binary_sensor.boiler_heating_curve` shows whether the flow currently comes from the curve. `sensor.boiler_control_setpoint` shows the result.

### Fail-safe

If nothing arrives from the control source for `failsafeTimeoutMin` minutes (from Home Assistant: a command or heartbeat; from the controller: a BLE notification, normally every 2 s) (default **15**), the gateway ignores the last HA values and runs on **`failsafeSetpoint`** (default **40 °C**, CH on). Set `failsafeSetpoint` to `0` to turn CH off instead. DHW keeps its last setting (always on in controller mode). The same fail-safe is active right after boot until the first command arrives (normally within seconds, because the HA command topics are retained; with the controller, once BLE has connected).

Any message on a command topic counts as a heartbeat. **The HA automation must re-send its setpoint (or publish to `<prefix>/boiler/heartbeat`) at least every few minutes**, e.g. on a 1-minute time pattern. If the HA side stops, the boiler falls back to the low fixed setpoint and never stays at a high one.

Note: after a gateway reboot while HA is down, the retained command values apply for one timeout period before the fail-safe takes over.

## MQTT

- Publishes to `<prefix>/<topic>` for sensor data and status
- Auto-reconnects every 5 seconds when disconnected
- Client ID generated from ESP32 chip MAC address
- Buffer size 1536 bytes (for discovery payloads)

Default topic prefix: `wirelessthermo`

### Topics

| Topic | Dir | Payload |
|-------|-----|---------|
| `<prefix>/status` | out, retained | `online` / `offline` (last will) |
| `<prefix>/boiler/ot` | out, retained | `online` / `offline`: OpenTherm link |
| `<prefix>/boiler/state` | out | JSON, every 10 s and on change (see below) |
| `<prefix>/boiler/ch/set` | in | `ON` / `OFF` (also `1`/`0`, `true`/`false`) |
| `<prefix>/boiler/dhw/set` | in | `ON` / `OFF` |
| `<prefix>/boiler/setpoint/set` | in | flow setpoint in °C, e.g. `52.5` |
| `<prefix>/boiler/heartbeat` | in | anything: keeps the fail-safe away |
| `<prefix>/outdoor/set` | in | outdoor temperature in °C, e.g. `6.6`, for the heating curve (not a heartbeat) |
| `<prefix>/command` | in | JSON, any subset of `{"ch":true,"dhw":true,"setpoint":52.5,"heartbeat":1}` |
| `homeassistant/status` | in | HA birth message: `online` re-publishes discovery |
| `<prefix>/temperature`, `humidity`, `target`, `mode`, `relay` | out | controller data over BLE, every 5 s (unchanged) |

`<prefix>/boiler/state` example:

```json
{"ot_online":true,"ch_requested":true,"dhw_requested":true,"setpoint_requested":52.5,
 "ch_enabled":true,"dhw_enabled":true,"control_setpoint":52.5,"failsafe":false,
 "seconds_since_command":34,"flow_temp":48.2,"return_temp":39.5,"dhw_temp":51.0,
 "modulation":37.0,"max_ch_setpoint":80.0,"ch_active":true,"dhw_active":false,
 "flame":true,"fault":false,"fault_flags":0,"oem_fault_code":0,"oem_diagnostic_code":null,
 "control_source":"home_assistant","outdoor_temp":6.6,"curve_active":true,"room_temp":21,"room_target":22}
```

`*_requested` is what the control source asked for (HA, or the gateway's own decision and flow temperature from the controller's readings). `room_temp` / `room_target` are the controller's readings over BLE (`null` without BLE data); `seconds_since_command` counts from the last HA command, or the last controller update in controller mode. `ch_enabled` / `control_setpoint` is what is actually sent to the boiler, after the fail-safe and clamping. Unknown values are `null`.

## Home Assistant entities

Discovery configs are retained under `homeassistant/<component>/wt_<mac>/<key>/config`. Unique IDs are `wt_<mac>_<key>` (`<mac>` = WiFi MAC, lowercase, no colons). Every entity belongs to one device named **Boiler**. Entities marked "OT" also need the OpenTherm link (`<prefix>/boiler/ot`), so they go `unavailable` when the boiler doesn't answer. All entities need the gateway to be online.

| Entity ID | Name | Notes |
|-----------|------|-------|
| `switch.boiler_central_heating` | Central heating | CH enable (command retained) |
| `switch.boiler_hot_water` | Hot water | DHW enable (command retained) |
| `number.boiler_flow_setpoint` | Flow setpoint | 20–`chMaxSetpoint` °C, step 0.5 (command retained) |
| `sensor.boiler_control_setpoint` | Control setpoint | setpoint actually sent (10 when CH off) |
| `sensor.boiler_flow_temperature` | Flow temperature | OT, °C |
| `sensor.boiler_return_temperature` | Return temperature | OT, °C |
| `sensor.boiler_hot_water_temperature` | Hot water temperature | OT, °C (unknown if not supported) |
| `sensor.boiler_modulation` | Modulation | OT, % |
| `binary_sensor.boiler_flame` | Flame | OT |
| `binary_sensor.boiler_ch_active` | Central heating active | OT |
| `binary_sensor.boiler_dhw_active` | Hot water active | OT |
| `binary_sensor.boiler_fault` | Fault | OT, device class problem |
| `binary_sensor.boiler_failsafe` | Fail-safe active | problem: the control source has gone silent |
| `sensor.boiler_control_source` | Control source | `home_assistant` or `controller` |
| `number.boiler_outdoor_temperature` | Outdoor temperature | set by an HA automation from the outside sensor; unknown when none in the last hour |
| `binary_sensor.boiler_heating_curve` | Flow from heating curve | diagnostic: on while the flow comes from the curve |
| `sensor.boiler_room_temperature` | Room temperature (controller) | °C over BLE, unknown without BLE data |
| `sensor.boiler_room_target` | Room target (controller) | °C over BLE |
| `binary_sensor.boiler_opentherm` | OpenTherm connected | diagnostic |
| `sensor.boiler_max_ch_setpoint` | Max CH setpoint | OT, diagnostic |
| `sensor.boiler_fault_flags` | Fault flags | OT, diagnostic (ID 5 high byte) |
| `sensor.boiler_oem_fault_code` | OEM fault code | OT, diagnostic (ID 5 low byte) |
| `sensor.boiler_oem_diagnostic_code` | OEM diagnostic code | OT, diagnostic (ID 115) |
| `sensor.boiler_last_command_age` | Last command age | diagnostic, seconds since the last HA command (controller mode: last controller update) |
| `sensor.boiler_free_memory` | Free memory | diagnostic, kB of free heap |
| `sensor.boiler_largest_free_block` | Largest free memory block | diagnostic, kB |
| `sensor.boiler_uptime` | Uptime | diagnostic, seconds since boot |
| `sensor.boiler_last_reset` | Last reset reason | diagnostic: power-on, software restart, crash (panic), watchdog, brownout, ... |

Entity IDs come from `default_entity_id` and only apply when HA first creates an entity. If an ID is already taken, HA adds a suffix.

## Web Interface

A React single-page application embedded directly in firmware flash. Built with webpack and bundled into a single HTML file that gets compiled into the binary.

### Pages

| Route | Description |
|-------|-------------|
| `/` or `/status` | Device status: boiler (OpenTherm link, CH, flow/setpoint, return, modulation, DHW, fail-safe), room readings, WiFi, MQTT, Bluetooth |
| `/settings` | Configuration form: WiFi credentials, MQTT broker, heating control (HA or Bluetooth controller), OpenTherm pins, max setpoint, fail-safe, Bluetooth thermostat, firmware update |

### REST API

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/config` | GET | Retrieve current configuration |
| `/api/config` | POST | Save new configuration (triggers device restart) |
| `/api/status` | GET | Device status, room readings, connectivity info, `boiler` object, `heap` (`free`, `minFree`, `largestBlock`), `uptimeSeconds`, `resetReason`, `controlSource`, `ota` (`partition`, `pendingVerify`, `updatePasswordSet`) |
| `/api/update` | POST | Firmware upload (multipart, `X-Update-Password` header). See [Firmware update](#firmware-update-ota) |

### Configuration keys (NVS, namespace `wtcfg`)

Names below are the JSON fields of `/api/config`; the NVS keys are shortened to 15 characters.

| Key | Default | Meaning |
|-----|---------|---------|
| `wifiSsid`, `wifiPassword` | | WiFi credentials |
| `mqttServer`, `mqttPort`, `mqttUsername`, `mqttPassword`, `mqttTopicPrefix`, `mqttEnabled` | `1883`, `wirelessthermo` | MQTT broker |
| `otInPin` / `otOutPin` | `19` / `18` (ESP32), `8` / `10` (C3) | OpenTherm adapter GPIOs |
| `chMaxSetpoint` | `75` | Max flow setpoint, °C |
| `failsafeTimeoutMin` | `15` | Minutes without a command from the control source before the fail-safe (1–1440) |
| `controlSource` | `ha` | Who controls central heating: `ha` (Home Assistant) or `ble` (Bluetooth controller; forces `bleEnabled`) |
| `bleFlowMin` | `35` | Controller mode: flow temperature at the target, °C (20–90) |
| `bleFlowGain` | `10` | Controller mode: °C of flow per °C the room is below target (0–50) |
| `flowFromCurve` | `false` | HA mode: flow temperature from the outdoor temperature (heating curve) instead of HA's setpoint |
| `curveSlope` | `1.0` | Heating curve slope, °C of flow per °C colder outside (0.1–5) |
| `curveShift` | `0` | Heating curve parallel shift, °C (−20–20) |
| `bleFlowMax` | `60` | Controller mode: highest flow temperature, °C (≥ `bleFlowMin`, ≤ 90; `chMaxSetpoint` still applies) |
| `failsafeSetpoint` | `40` | Fail-safe flow setpoint, °C; `0` = CH off |
| `bleEnabled` | `false` | BLE link to the wireless thermostat. When off, Bluetooth is never started and its memory is released (free heap ~191 kB; with BLE on ~130 kB). BLE uses the NimBLE stack: the Arduino core's Bluedroid library it replaced leaked ~4 kB/h while scanning |
| `updatePassword` | not set | Firmware update password (at least 6 characters). Write-only: stored as a SHA-256 hash, `/api/config` returns only `updatePasswordSet`. Changing it needs `currentUpdatePassword` |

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

## Health

The gateway is meant to run for weeks, so it watches its own memory:

- At boot it logs the reason for the last reset (power-on, software restart, crash, watchdog, brownout).
- The heap is checked every 10 s and logged every 10 minutes. If free memory stays critically low (under 20 kB free, or no block of 8 kB) for a minute, the gateway restarts itself cleanly rather than run on with MQTT and the web server failing.
- Free memory, the largest free block, uptime and the last reset reason are in `/api/status` and in HA as diagnostic sensors. A steadily falling free-memory graph means a leak; a `crash (panic)` or `watchdog` reset reason means a firmware fault.

## OLED Display

The display is optional and runs in its own background task, so a missing, slow or faulty display never blocks the gateway: the web server, MQTT and OpenTherm work the same with or without it. The task probes I2C address `0x3C` on the board's SDA/SCL pins (see Boards) at boot. If nothing answers, it keeps checking (every 3 s for 5 minutes, then every minute), so an OLED connected later is picked up without a reboot. If the display stops responding while running, it is re-detected and re-initialized.

If the display only shows up after a while, or drops out, check the jumper contacts first, especially VCC and GND: a module that is only partly powered can hold SCL low.

Shows at-a-glance device status (refreshed every 2 s):
- "BLE" when the controller is connected, WiFi icon (connected) or "AP" text (access point mode)
- "MQTT" indicator when broker is connected
- Current IP address
- Boiler: `OT ok`/`OT --`, `CH on/off`, `FS` (fail-safe) or `FAULT`
- `Set <control setpoint> Flow <flow temp>`
- `Ret <return temp> Mod <modulation>%`, plus a flame marker

## Build

Requires [PlatformIO](https://platformio.org/).

```bash
# Build web UI first (only needed when www/ changes)
cd www && npm run build:embed && cd ..

# Build firmware
pio run -e esp32dev          # or: pio run -e lolin_c3_mini

# Upload to device
pio run -e esp32dev -t upload          # or -e lolin_c3_mini

# Monitor serial output
pio device monitor -b 115200   # ESP32: /dev/ttyUSB0, C3: /dev/ttyACM0
```

## Firmware update (OTA)

New firmware is uploaded from the web UI: **Settings → Firmware update**.

1. Set a **firmware update password** in Settings and save (once). Without it, uploads are refused.
2. Build: `pio run -e esp32dev` (or `-e lolin_c3_mini`), giving `.pio/build/<board>/firmware.bin`.
3. In Settings → Firmware update, choose the `.bin`, type the update password, click **Upload and install**.

The gateway checks the image (ESP32 image header, right chip), writes it to the spare flash slot and restarts into it. Boiler control pauses for about 30 s. The page follows the restart and the trial below.

**Trial and rollback.** The new firmware starts on trial. It is kept once it has run 2 minutes with the home WiFi connected (MQTT is not required, the fallback AP does not count). If it crashes or hangs (watchdog) before that, or has no WiFi after 3 minutes, the bootloader goes back to the previous firmware by itself. While a trial is running, new uploads are refused.

From the command line:

```bash
curl -H "Expect:" -H "X-Update-Password: <password>" -F "firmware=@.pio/build/esp32dev/firmware.bin" http://<gateway-ip>/api/update
```

(`-H "Expect:"` is needed: the ESP32 web server does not answer curl's `Expect: 100-continue`.)

**Flash layout change (from firmware 1.2 and older).** Older firmware used a single 3 MB app partition (`huge_app.csv`) and kept settings in SPIFFS. Firmware 1.3 uses two app slots (`min_spiffs.csv`) and NVS, so the first update must be over USB, in two steps to keep the settings:

1. Flash the new firmware once with the old layout (`board_build.partitions = huge_app.csv`): it imports `/config.json` into NVS on boot.
2. Flash again with the default `min_spiffs.csv`. NVS sits at the same address in both layouts, so the settings stay.

If you skip step 1, the gateway starts with defaults: set it up again through its AP.

**Test builds.** `FIRMWARE_VERSION` can be overridden to tell builds apart, and `OTA_TEST_CRASH_AFTER_MS` makes the firmware abort after that time, to try the rollback:

```bash
PLATFORMIO_BUILD_FLAGS='-DFIRMWARE_VERSION=\"1.3.1-test\" -DOTA_TEST_CRASH_AFTER_MS=20000' pio run -e esp32dev
```

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| ArduinoJson | ^6.21.3 | JSON serialization for config and API |
| Adafruit SSD1306 | ^2.5.13 | OLED display driver |
| PubSubClient | ^2.8 | MQTT client |
| OpenTherm Library (ihormelnyk) | ^1.1.5 | OpenTherm master protocol |
| NimBLE-Arduino | ~1.4.3 | BLE client to the thermostat controller (1.4.x matches arduino-esp32 2.0.x) |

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
│   ├── ble.h         # BLE client to the controller
│   ├── boiler.h      # OpenTherm boiler state and commands
│   ├── config.h      # Configuration struct and NVS interface
│   ├── display.h     # OLED display state and functions
│   ├── ha.h          # Home Assistant MQTT discovery/topics
│   ├── health.h      # Heap/uptime/reset-reason monitoring
│   ├── log.h         # Logging macros
│   ├── mqtt.h        # MQTT config struct and functions
│   ├── ota.h         # Firmware update over WiFi
│   ├── webserver.h   # HTTP route setup and handlers
│   └── wifi.h        # WiFi connection management
├── src/
│   ├── main.cpp      # Entry point — init sequence and main loop
│   ├── ble.cpp       # BLE client (controller data)
│   ├── boiler.cpp    # OpenTherm master loop + fail-safe
│   ├── config.cpp    # NVS settings load/save, SPIFFS import, password hash
│   ├── display.cpp   # SSD1306 OLED rendering
│   ├── ha.cpp        # HA discovery, boiler state, MQTT commands
│   ├── health.cpp    # Heap checks, low-memory restart
│   ├── mqtt.cpp      # MQTT connect/publish/subscribe logic
│   ├── ota.cpp       # /api/update, trial run, rollback
│   ├── webserver.cpp # HTTP routes and REST API handlers
│   └── wifi.cpp      # WiFi STA connection + AP fallback, mDNS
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
