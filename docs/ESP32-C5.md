# ESP32-C5 Board Support

The ESP32-C5 is included as a build target across all projects in this collection.

## ESP32-C5 Features

- **WiFi 6 (802.11ax)** - 2.4 GHz band
- **Bluetooth 5.3** - LE Audio support  
- **RISC-V Single-Core** - Up to 240 MHz
- **Flash** - Up to 4 MB
- **RAM** - 400 KB SRAM
- **Lower Power** - Improved efficiency vs ESP32
- **USB-Serial/JTAG** - Built-in debugging
- **Peripherals** - SPI, I2C, UART, ADC, PWM, GPIO

## Building for ESP32-C5

All projects include ESP32-C5 environment configuration:

```ini
[env:esp32c5]
platform = espressif32
board = esp32-c5-devkitm-1
framework = arduino
```

### Build Commands

```bash
# Build for ESP32-C5
pio run -e esp32c5

# Upload to ESP32-C5
pio run -e esp32c5 -t upload

# Monitor serial
pio device monitor
```

## Pin Compatibility

Most projects work identically on ESP32-C5 with standard GPIO pins. Key differences:

- **ADC**: Supports 12-bit resolution
- **Touch**: Not available on C5
- **DAC**: Not available on C5  
- **WiFi**: Improved range and speed with WiFi 6
- **BLE**: Enhanced with Bluetooth 5.3 features

## WiFi 6 Benefits

- **Higher throughput** - Up to 1200 Mbps
- **Better efficiency** - Target Wake Time (TWT)
- **Improved range** - Better penetration
- **Lower latency** - For real-time applications
- **More devices** - OFDMA for crowded networks

## Use Cases for ESP32-C5

Perfect for projects requiring:

- WiFi 6 connectivity
- BLE 5.3 features (LE Audio, direction finding)
- Lower power consumption
- Cost-effective IoT devices
- Modern wireless standards

## Example: Selecting Board

To build all projects for ESP32-C5:

```bash
# From project root
find . -name "platformio.ini" -exec grep -l "esp32c5" {} \;

# Build specific project
cd 03-advanced/tft-touchscreen
pio run -e esp32c5
```

## Notes

- ESP32-C5 is newer - ensure PlatformIO is updated
- Some C5 boards may have different pin layouts
- Check your specific board's pinout diagram
- WiFi 6 requires compatible router for full benefits
- LE Audio requires BLE 5.3 compatible devices

## Resources

- [ESP32-C5 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-c5_datasheet_en.pdf)
- [ESP32-C5 Technical Reference](https://www.espressif.com/sites/default/files/documentation/esp32-c5_technical_reference_manual_en.pdf)
- [PlatformIO ESP32 Platform](https://docs.platformio.org/en/latest/platforms/espressif32.html)
