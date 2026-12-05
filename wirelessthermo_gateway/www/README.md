# WirelessThermo Web UI

React single-page application that serves as the configuration and monitoring interface for the WirelessThermo gateway. The built output is embedded directly into the ESP32-C3 firmware flash and served over HTTP on port 80.

## Pages

| Route | Component | Purpose |
|-------|-----------|---------|
| `/` or `/status` | Status | Live device dashboard — connection indicators, boiler temperature gauge, room sensor readings, device info |
| `/settings` | Settings | WiFi and MQTT configuration form with save-and-restart behavior |

## Architecture

```
src/
├── index.jsx              # React DOM entry point
├── App.jsx                # Router + layout (header, main, footer)
├── styles.css             # Global styles + CSS variables + dark mode
├── components/
│   ├── header/            # Navigation bar with dark mode toggle
│   ├── footer/            # Page footer
│   ├── status/            # Status dashboard (polls /api/status every 10s)
│   └── settings/          # Config form (fetches/posts to /api/config)
└── hooks/
    └── useLocalStorage.js # Persistent state hook (used for dark mode preference)
```

### Key Design Decisions

- **Client-side routing** via react-router-dom — the ESP32 serves the same `embed.html` for all routes, and React handles navigation.
- **Dark mode** persisted in localStorage, toggled from the header.
- **No state management library** — local component state + fetch calls suffice for this scope.
- **Polling** — the Status page fetches `/api/status` every 10 seconds for live updates.
- **Restart handling** — after saving settings, the UI shows a countdown and polls the device until it comes back online.

## REST API (served by ESP32)

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/status` | GET | Device status: connectivity, sensor readings, boiler temps, uptime, firmware version |
| `/api/config` | GET | Current configuration (WiFi SSID/password, MQTT settings) |
| `/api/config` | POST | Save new configuration — device restarts after saving |

## Development

### Prerequisites

- Node.js (16+)
- npm

### Running Locally

```bash
npm install
npm start
```

This starts two processes concurrently:
1. **Webpack dev server** on `http://localhost:8080` — serves the React app with hot reload
2. **Mock API server** on `http://localhost:3100` (override with `MOCK_PORT`) — simulates ESP32 API responses

The dev server proxies all `/api/*` requests to the mock server, so the app behaves as if connected to a real device.

### Available Scripts

| Script | Command | Description |
|--------|---------|-------------|
| `npm start` | `concurrently mock-server + dev` | Full local dev environment |
| `npm run dev` | `webpack serve --mode development` | Dev server only (needs separate API) |
| `npm run mock-server` | `node mock-server.js` | Mock API server only |
| `npm run build` | `webpack --mode production` | Production build to `dist/` |
| `npm run build:embed` | `webpack + create-embed.js` | Build + generate single-file `embed.html` for firmware |
| `npm run analyze` | `webpack --mode production --analyze` | Bundle size analysis |

### Mock Server

`mock-server.js` provides realistic simulated data:
- Random temperature/humidity variations on each status poll
- Connection state toggles (WiFi, MQTT, AP mode)
- Config save with simulated device restart (503 responses during restart window)

## Build for Firmware

The production build creates a self-contained HTML file that gets compiled into the ESP32 binary:

```bash
npm run build:embed
```

This runs two steps:
1. **Webpack production build** — minifies JS (with console stripping), extracts and minifies CSS, generates `dist/bundle.[hash].js` and `dist/styles.[hash].css`
2. **create-embed.js** — inlines the JS and CSS into a single `dist/embed.html` file

The `embed.html` is then referenced in `platformio.ini` via `board_build.embed_txtfiles` and compiled into the firmware binary using the linker's `_binary_*` symbols.

### Build Pipeline

```
src/ → Webpack (Babel + CSS) → dist/bundle.js + dist/styles.css
                                        ↓
                               scripts/create-embed.js
                                        ↓
                               dist/embed.html (single file, all inlined)
                                        ↓
                               PlatformIO embed_txtfiles
                                        ↓
                               ESP32 firmware flash
```

## Dependencies

### Runtime

| Package | Version | Purpose |
|---------|---------|---------|
| react | ^18.2.0 | UI framework |
| react-dom | ^18.2.0 | DOM renderer |
| react-router-dom | ^7.4.1 | Client-side routing |

### Development

| Package | Purpose |
|---------|---------|
| webpack 5 | Bundler |
| babel | JSX/ES6+ transpilation |
| terser-webpack-plugin | JS minification (drops console) |
| mini-css-extract-plugin | CSS extraction |
| css-minimizer-webpack-plugin | CSS minification |
| html-webpack-plugin | HTML template processing |
| express | Mock API server |
| concurrently | Run dev + mock server together |

## Styling

- CSS custom properties (variables) for theming
- Light/dark mode via `.dark-mode` class on root `<div>`
- Responsive grid layout (`grid-template-columns: repeat(auto-fill, minmax(300px, 1fr))`)
- Mobile-first: single column below 768px
- System font stack for minimal bundle size

## Component Details

### Status

- Fetches `/api/status` on mount and every 10 seconds
- Displays connection indicators (WiFi, AP Mode, MQTT) with color-coded badges
- Boiler temperature gauge with visual fill bar and color transition (orange → green when target reached)
- Grid of device info: name, IP, room temp, humidity, uptime, firmware version

### Settings

- Fetches current config on mount from `/api/config`
- Two form sections: WiFi (SSID + password) and MQTT (host, port, topic prefix, credentials, enable toggle)
- MQTT fields disabled when MQTT is unchecked
- On save: POSTs JSON, shows restart countdown, polls `/api/status` until device responds, then auto-refreshes
