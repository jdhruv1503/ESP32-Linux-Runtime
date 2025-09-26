#!/bin/bash

echo "ESP32C3 Linux Runtime Demo Build Script"
echo "======================================="

# Check if ESP-IDF is set up
if [ -z "$IDF_PATH" ]; then
    echo "Error: ESP-IDF not found. Please source the ESP-IDF environment:"
    echo "source \$HOME/esp/esp-idf/export.sh"
    exit 1
fi

echo "Building project..."
idf.py build

if [ $? -eq 0 ]; then
    echo "Build successful!"
    echo ""
    echo "To flash and monitor:"
    echo "idf.py flash monitor"
    echo ""
    echo "Or run this script with 'flash' argument:"
    echo "./build_demo.sh flash"
    
    if [ "$1" = "flash" ]; then
        echo "Flashing to ESP32C3..."
        idf.py flash monitor
    fi
else
    echo "Build failed!"
    exit 1
fi
