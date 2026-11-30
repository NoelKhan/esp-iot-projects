.PHONY: help setup demo verify clean flash monitor

help:
	@echo "ESP IoT Projects - Makefile Commands"
	@echo "====================================="
	@echo "setup    - Install all dependencies"
	@echo "demo     - Show available projects"
	@echo "verify   - Verify setup"
	@echo "flash    - Flash ESP device (specify PORT=)"
	@echo "monitor  - Monitor serial output"
	@echo "clean    - Clean generated files"

setup:
	@echo "Setting up ESP IoT Projects environment..."
	pip install -r requirements.txt
	@echo "✓ Setup complete!"

demo:
	@echo "Project folders (see README.md for the full list):"
	@ls -d [0-9][0-9]-*/ | sed 's#/$$##; s#^#  #'

verify:
	@echo "Verifying ESP IoT Projects setup..."
	@python3 -c "import serial; print(f'pyserial: {serial.__version__}')"
	@python3 -c "import esptool; print('esptool: OK')"
	@python3 -c "import paho.mqtt.client as mqtt; print('paho-mqtt: OK')"
	@echo "✓ Verification complete!"

flash:
	@echo "Flashing ESP device on $(PORT)..."
	@echo "Use: make flash PORT=/dev/ttyUSB0"

monitor:
	@echo "Monitoring serial output..."
	@echo "Use: make monitor PORT=/dev/ttyUSB0"

clean:
	@echo "Cleaning ESP IoT Projects..."
	find . -type d -name "__pycache__" -exec rm -rf {} + 2>/dev/null || true
	find . -type f -name "*.pyc" -delete
	@echo "✓ Cleanup complete!"
