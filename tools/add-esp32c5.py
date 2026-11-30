#!/usr/bin/env python3
"""
Add ESP32-C5 support to all platformio.ini files
"""

import os
import re
from pathlib import Path

def add_esp32c5_to_ini(filepath):
    """Add ESP32-C5 environment to platformio.ini file"""
    
    try:
        with open(filepath, 'r') as f:
            content = f.read()
        
        # Skip if already has esp32c5
        if '[env:esp32c5]' in content:
            return 'skip'
        
        # Find esp32s3 section
        esp32s3_match = re.search(r'\[env:esp32s3\](.*?)(?=\n\[|$)', content, re.DOTALL)
        
        if not esp32s3_match:
            return 'no_s3'
        
        # Extract esp32s3 configuration
        s3_config = esp32s3_match.group(1)
        
        # Create esp32c5 config based on esp32s3
        c5_config = "\n[env:esp32c5]\n"
        c5_config += "platform = espressif32\n"
        c5_config += "board = esp32-c5-devkitm-1\n"
        c5_config += "framework = arduino\n"
        
        # Copy build_flags if present
        if 'build_flags' in s3_config:
            c5_config += "build_flags = -DARDUINO_USB_CDC_ON_BOOT=1\n"
        
        # Copy lib_deps if present
        if 'lib_deps' in s3_config:
            lib_deps_match = re.search(r'lib_deps\s*=\s*(.*?)(?=\n\S|\n\[|$)', s3_config, re.DOTALL)
            if lib_deps_match:
                c5_config += "lib_deps = " + lib_deps_match.group(1)
        
        # Insert after esp32s3 section
        esp8266_pos = content.find('[env:esp8266]')
        if esp8266_pos > 0:
            # Insert before esp8266
            new_content = content[:esp8266_pos] + c5_config + "\n" + content[esp8266_pos:]
        else:
            # Append at end
            new_content = content + c5_config
        
        with open(filepath, 'w') as f:
            f.write(new_content)
        
        return 'updated'
        
    except Exception as e:
        print(f"Error processing {filepath}: {e}")
        return 'error'

def main():
    print("🔧 Adding ESP32-C5 support to all projects...")
    print("=" * 50)
    
    root_dir = Path('.')
    ini_files = list(root_dir.rglob('platformio.ini'))
    
    stats = {'updated': 0, 'skip': 0, 'no_s3': 0, 'error': 0}
    
    for ini_file in sorted(ini_files):
        result = add_esp32c5_to_ini(ini_file)
        stats[result] += 1
        
        if result == 'updated':
            print(f"✅ Updated: {ini_file}")
        elif result == 'skip':
            print(f"✓  Already has ESP32-C5: {ini_file}")
        elif result == 'no_s3':
            print(f"⚠️  No esp32s3 section: {ini_file}")
        elif result == 'error':
            print(f"❌ Error: {ini_file}")
    
    print("\n" + "=" * 50)
    print("📊 Summary:")
    print(f"   Total files: {len(ini_files)}")
    print(f"   Updated: {stats['updated']}")
    print(f"   Already had ESP32-C5: {stats['skip']}")
    print(f"   No esp32s3 reference: {stats['no_s3']}")
    print(f"   Errors: {stats['error']}")
    print("\n✅ ESP32-C5 support ready!")
    print("\nBuild for ESP32-C5:")
    print("  pio run -e esp32c5")

if __name__ == '__main__':
    main()
