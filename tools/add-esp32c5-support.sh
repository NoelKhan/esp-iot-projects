#!/bin/bash
set -euo pipefail

# Add ESP32-C5 support to all platformio.ini files
# This script adds the esp32c5 environment configuration

echo "🔧 Adding ESP32-C5 support to all projects..."
echo "=============================================="

# Find all platformio.ini files
files=$(find . -name "platformio.ini" -type f | sort)

count=0
updated=0

for file in $files; do
    count=$((count + 1))
    
    # Check if esp32c5 environment already exists
    if grep -q "\[env:esp32c5\]" "$file"; then
        echo "✓ $file (already has ESP32-C5)"
        continue
    fi
    
    # Check if file has esp32s3 environment (our insertion point)
    if grep -q "\[env:esp32s3\]" "$file"; then
        # Create ESP32-C5 environment block
        esp32c5_block="
[env:esp32c5]
platform = espressif32
board = esp32-c5-devkitm-1
framework = arduino"
        
        # Check if file has build_flags in esp32s3
        if grep -A 5 "\[env:esp32s3\]" "$file" | grep -q "build_flags"; then
            esp32c5_block="$esp32c5_block
build_flags = -DARDUINO_USB_CDC_ON_BOOT=1"
        fi
        
        # Check if file has lib_deps in esp32s3
        if grep -A 10 "\[env:esp32s3\]" "$file" | grep -q "lib_deps"; then
            # Extract lib_deps from esp32s3 section
            lib_deps=$(awk '/\[env:esp32s3\]/,/^$|^\[/' "$file" | grep -A 50 "lib_deps" | sed -n '/lib_deps/,/^$/p' | grep -v "^\[")
            esp32c5_block="$esp32c5_block
$lib_deps"
        fi
        
        # Insert after esp32s3 section
        awk -v block="$esp32c5_block" '
        /\[env:esp32s3\]/ {
            in_s3 = 1
            print
            next
        }
        in_s3 && /^\[/ {
            print block
            in_s3 = 0
        }
        { print }
        END {
            if (in_s3) print block
        }
        ' "$file" > "$file.tmp"
        
        mv "$file.tmp" "$file"
        updated=$((updated + 1))
        echo "✅ Updated: $file"
    else
        echo "⚠️  Skipped: $file (no esp32s3 reference)"
    fi
done

echo ""
echo "=============================================="
echo "📊 Summary:"
echo "   Total files: $count"
echo "   Updated: $updated"
echo "   Already had ESP32-C5: $((count - updated))"
echo ""
echo "✅ ESP32-C5 support added to all compatible projects!"
echo ""
echo "To build for ESP32-C5:"
echo "  pio run -e esp32c5"
echo ""
