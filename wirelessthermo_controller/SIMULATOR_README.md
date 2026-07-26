# LVGL Thermostat Simulator

This document explains how to set up and run the LVGL thermostat UI in an SDL2-based simulator on your development machine.

## Overview

The simulator allows you to:
- Test the thermostat UI without ESP32 hardware
- Debug UI interactions and logic
- Develop and iterate faster on the user interface
- Simulate temperature sensor readings and thermostat behavior

## Prerequisites

### Linux (Ubuntu/Debian)
```bash
sudo apt update
sudo apt install libsdl2-dev libsdl2-2.0-0 pkg-config
```

### Linux (Fedora/CentOS/RHEL)
```bash
sudo dnf install SDL2-devel pkg-config
# or for older versions:
sudo yum install SDL2-devel pkg-config
```

### macOS
```bash
# Using Homebrew
brew install sdl2

# Using MacPorts
sudo port install libsdl2
```

### Windows
1. **Option 1: MSYS2 (Recommended)**
   ```bash
   # Install MSYS2 from https://www.msys2.org/
   # Then in MSYS2 terminal:
   pacman -S mingw-w64-x86_64-SDL2
   ```

2. **Option 2: vcpkg**
   ```bash
   vcpkg install sdl2
   ```

3. **Option 3: Manual Installation**
   - Download SDL2 development libraries from https://www.libsdl.org/
   - Extract to `C:\SDL2`

## Configuration

### Automatic Configuration
Run the SDL2 path detection script:
```bash
python3 support/sdl2_paths.py
```

This will detect your SDL2 installation and provide the correct build flags for your system.

### Manual Configuration
If automatic detection doesn't work, manually update the `[env:simulator]` section in `platformio.ini`:

```ini
[env:simulator]
platform = native
build_flags = 
    -D LV_CONF_INCLUDE_SIMPLE
    -D LV_USE_LOG=1
    -D LV_LOG_LEVEL=LV_LOG_LEVEL_INFO
    -D LV_LOG_PRINTF=1
    -I src
    -I include
    -I/usr/include/SDL2          ; Add your SDL2 include path
    -L/usr/lib/x86_64-linux-gnu  ; Add your SDL2 library path
    -lSDL2
    -lSDL2main
    -lm
    -lpthread
lib_deps = 
    lvgl/lvgl@^8.3.6
lib_compat_mode = off
src_filter = 
    +<*>
    -<main.cpp>
    -<FT6236.cpp>
```

## Building and Running

### Build the Simulator
```bash
pio run -e simulator
```

### Run the Simulator
```bash
pio run -e simulator -t exec
```

Or run the executable directly:
```bash
# Linux/macOS
./.pio/build/simulator/program

# Windows
.\.pio\build\simulator\program.exe
```

## Using the Simulator

### Controls
- **Mouse**: Click to interact with UI elements (simulates touch)
- **ESC Key**: Exit the simulator
- **Close Window**: Exit the simulator

### Features
- **Temperature Simulation**: The simulator automatically simulates temperature changes based on thermostat mode
- **Sensor Readings**: Displays simulated temperature and humidity values
- **Thermostat Logic**: Full thermostat control logic with heating/cooling modes
- **Real-time Updates**: Temperature and humidity values update every 2 seconds
- **Status Display**: Shows current thermostat status (HEATING, COOLING, IDLE, OFF)

### Simulated Behavior
- **Heating Mode**: When target temperature > current temperature, shows "HEATING" status
- **Cooling Mode**: When target temperature < current temperature, shows "COOLING" status
- **Temperature Changes**: Simulated temperature gradually changes based on thermostat operation
- **Humidity**: Random humidity variations between 30-70%

## Project Structure

```
├── src/
│   ├── main.cpp              # ESP32 main file (excluded from simulator)
│   ├── main_simulator.cpp    # Simulator main file
│   ├── ui_*.c               # UI source files (shared)
│   └── FT6236.cpp           # Touch driver (excluded from simulator)
├── include/
│   ├── ui.h                 # UI header (shared)
│   └── *.h                  # Other headers
├── support/
│   └── sdl2_paths.py        # SDL2 configuration helper
├── platformio.ini           # PlatformIO configuration
├── lv_conf.h               # LVGL configuration (shared)
└── SIMULATOR_README.md      # This file
```

## Troubleshooting

### SDL2 Not Found
1. Ensure SDL2 is installed using your system's package manager
2. Run `python3 support/sdl2_paths.py` to detect correct paths
3. Update `platformio.ini` with the correct include and library paths

### Build Errors
1. Check that all required dependencies are installed
2. Verify SDL2 development headers are installed (not just runtime libraries)
3. On Linux, ensure `pkg-config` is installed

### Runtime Errors
1. **"SDL could not initialize"**: Check that you have a display/X11 session
2. **Library not found**: Ensure SDL2 runtime libraries are installed
3. **Permission denied**: Check executable permissions on the built program

### Common Issues

#### Linux: Missing Display
If running on a headless server or in SSH:
```bash
# Install virtual display
sudo apt install xvfb

# Run with virtual display
xvfb-run -a ./.pio/build/simulator/program
```

#### macOS: Homebrew Path Issues
If using Homebrew on Apple Silicon Mac:
```bash
# Add to your shell profile
export PKG_CONFIG_PATH="/opt/homebrew/lib/pkgconfig:$PKG_CONFIG_PATH"
```

#### Windows: MSYS2 Path Issues
Ensure you're using the correct MSYS2 environment:
- Use MINGW64 terminal (not MSYS2 terminal)
- Add MINGW64 to your PATH

## Development Workflow

1. **Design UI**: Use SquareLine Studio or code UI manually
2. **Test in Simulator**: Quick iteration without hardware
3. **Debug Logic**: Use printf debugging in simulator
4. **Deploy to Hardware**: Flash to ESP32 when ready

## Configuration Options

### Display Settings
In `src/main_simulator.cpp`:
```cpp
#define WINDOW_WIDTH  480   // Simulator window width
#define WINDOW_HEIGHT 320   // Simulator window height
```

### Simulation Parameters
```cpp
// Update interval for sensor simulation
if(now - last_update > 2000) // 2 seconds

// Temperature change rate
current_temp++;  // 1 degree per update
```

### LVGL Configuration
The simulator uses the same `lv_conf.h` as the ESP32 build, ensuring consistency between simulator and hardware.

## Advanced Usage

### Custom Sensor Simulation
Modify the `simulate_sensors()` function in `main_simulator.cpp` to implement custom sensor behavior:

```cpp
static void simulate_sensors(void)
{
    // Add your custom sensor simulation logic here
    // Example: Read from file, network, or mathematical model
}
```

### Multiple Environments
You can create additional simulator environments in `platformio.ini`:

```ini
[env:simulator_debug]
extends = env:simulator
build_flags = 
    ${env:simulator.build_flags}
    -D LV_USE_PERF_MONITOR=1
    -D LV_USE_MEM_MONITOR=1
    -g
    -O0

[env:simulator_release]
extends = env:simulator
build_flags = 
    ${env:simulator.build_flags}
    -O2
    -DNDEBUG
```

## Contributing

When adding new UI features:
1. Test in simulator first
2. Ensure compatibility with both simulator and ESP32 builds
3. Update this README if adding new simulator features
4. Test on multiple platforms if possible

## License

This simulator setup is part of the wireless thermostat project and follows the same license terms.
