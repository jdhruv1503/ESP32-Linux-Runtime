#!/bin/bash

# Test script to verify Linux runtime mappings work correctly
# This script builds and tests the ESP32C3 Linux runtime

set -e

echo "=== ESP32C3 Linux Runtime Test ==="
echo "Testing Linux mappings and interactive shell"
echo ""

# Check if ESP-IDF is available
if ! command -v idf.py &> /dev/null; then
    echo "Error: ESP-IDF not found. Please source the ESP-IDF environment:"
    echo "  source \$HOME/esp/esp-idf/export.sh"
    exit 1
fi

echo "✓ ESP-IDF environment found"

# Build the project
echo "Building Linux runtime..."
idf.py build

if [ $? -eq 0 ]; then
    echo "✓ Build successful"
else
    echo "✗ Build failed"
    exit 1
fi

echo ""
echo "=== Build Summary ==="
echo "Binary size: $(ls -lh build/linux_runtime.bin | awk '{print $5}')"
echo "ELF size: $(ls -lh build/linux_runtime.elf | awk '{print $5}')"

echo ""
echo "=== Test Instructions ==="
echo "1. Connect ESP32C3 to USB port"
echo "2. Flash the firmware:"
echo "   idf.py -p /dev/ttyUSB0 flash"
echo ""
echo "3. Monitor the output:"
echo "   idf.py -p /dev/ttyUSB0 monitor"
echo ""
echo "4. Test interactive shell commands:"
echo "   - Type 'help' to see available commands"
echo "   - Type 'hello' to test Linux app mappings"
echo "   - Type 'ls' to list files"
echo "   - Type 'touch test.txt' to create a file"
echo "   - Type 'write test.txt Hello World' to write content"
echo "   - Type 'cat test.txt' to read the file"
echo "   - Type 'meminfo' to see memory usage"
echo "   - Type 'exit' to quit"
echo ""
echo "=== Expected Behavior ==="
echo "✓ Interactive shell with prompt: linux@esp32c3:~$"
echo "✓ Commands respond immediately"
echo "✓ File operations work (create, read, write)"
echo "✓ Memory management works"
echo "✓ Linux app 'hello' demonstrates system calls"
echo "✓ LED blinks to show system is running"
echo ""
echo "=== Linux Mappings Test ==="
echo "The 'hello' command will test:"
echo "  - POSIX-like system calls (open, read, write, close)"
echo "  - Memory allocation (malloc/free)"
echo "  - String operations (strlen, strcpy)"
echo "  - File system operations"
echo "  - Argument passing (argc/argv)"
echo ""
echo "Ready to test! Flash and monitor to begin interactive testing."
