#!/bin/bash

# LVGL Thermostat Simulator Runner
# This script builds and runs the LVGL thermostat simulator

echo "Building LVGL Thermostat Simulator..."
pio run -e simulator

if [ $? -eq 0 ]; then
    echo ""
    echo "Build successful! Starting simulator..."
    echo "Controls:"
    echo "  - Mouse: Click to interact with UI elements"
    echo "  - ESC key: Exit simulator"
    echo "  - Close window: Exit simulator"
    echo ""
    
    # Run the simulator
    pio run -e simulator -t exec
else
    echo "Build failed! Please check the error messages above."
    exit 1
fi
