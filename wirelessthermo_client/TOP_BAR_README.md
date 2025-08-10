# Top Bar Implementation for Thermostat Screen

This document describes the top bar functionality added to the thermostat screen, which displays Bluetooth connectivity status and current datetime.

## Features

### Top Bar Components
- **Bluetooth Icon**: Shows Bluetooth connectivity status
  - Blue color (0x00AAFF): Connected
  - Gray color (0x666666): Disconnected
- **DateTime Display**: Shows current date and time in DD/MM HH:MM format

## Implementation Details

### UI Components Added
- `ui_TopBar`: Container for the top bar (40px height, full width)
- `ui_BluetoothIcon`: Bluetooth symbol icon on the left
- `ui_DateTimeLabel`: Date/time text on the right

### Functions Added
- `ui_update_bluetooth_status(bool connected)`: Updates Bluetooth icon color
- `ui_update_datetime(const char* datetime_str)`: Updates datetime display

### Visual Design
- Top bar background: Dark gray (0x2A2A2A)
- Bluetooth icon: Blue when connected, gray when disconnected
- DateTime text: White (0xFFFFFF)
- Height: 40 pixels
- Positioned at the top of the screen

## Usage Example

```c
// Update Bluetooth status
ui_update_bluetooth_status(true);  // Connected (blue)
ui_update_bluetooth_status(false); // Disconnected (gray)

// Update datetime
ui_update_datetime("10/08 20:52");
```

## Integration with ESP32

For ESP32 implementation, you would typically:

1. **Bluetooth Status**: Monitor Bluetooth connection state and call `ui_update_bluetooth_status()` when status changes
2. **DateTime**: Use RTC or NTP to get current time and periodically call `ui_update_datetime()`

Example integration:
```c
// In your main loop or timer callback
void update_ui_status() {
    // Check Bluetooth status
    bool bt_connected = check_bluetooth_connection();
    ui_update_bluetooth_status(bt_connected);
    
    // Update time every minute
    static uint32_t last_time_update = 0;
    if (millis() - last_time_update > 60000) {
        last_time_update = millis();
        
        char time_str[16];
        format_current_time(time_str, sizeof(time_str));
        ui_update_datetime(time_str);
    }
}
```

## Simulator Demonstration

The simulator includes demonstration code that:
- Updates datetime every 30 seconds with real system time
- Toggles Bluetooth status every 10 seconds for demonstration purposes

## Files Modified

- `include/ui.h`: Added UI object declarations and function prototypes
- `src/ui.c`: Added UI object variables and helper functions
- `src/ui_ThermostatScreen.c`: Added top bar UI creation code
- `src/main_simulator.cpp`: Added demonstration code for updating top bar

## Layout Adjustments

The thermostat title was moved down by 30 pixels (from y=-140 to y=-110) to accommodate the new top bar without overlapping.
