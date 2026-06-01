#!/usr/bin/env bash
set -euo pipefail

# Local MQTT Broker Setup with Docker
# For testing IoT projects locally

#!/bin/bash

echo "🦟 Setting up local Mosquitto MQTT Broker"
echo "=========================================="

# Check if Docker is installed
if ! command -v docker &> /dev/null; then
    echo "❌ Docker is not installed!"
    echo "   Install Docker Desktop from: https://www.docker.com/products/docker-desktop"
    exit 1
fi

# Create config directory
mkdir -p mqtt-broker/config
mkdir -p mqtt-broker/data
mkdir -p mqtt-broker/log

# Create Mosquitto config
cat > mqtt-broker/config/mosquitto.conf << 'EOF'
# Mosquitto Configuration
persistence true
persistence_location /mosquitto/data/

log_dest file /mosquitto/log/mosquitto.log
log_dest stdout

# Allow anonymous connections (for testing only!)
allow_anonymous true

# Listen on all interfaces
listener 1883

# WebSocket support (for browser clients)
listener 9001
protocol websockets
EOF

echo "📝 Configuration created"

# Create docker-compose file
cat > mqtt-broker/docker-compose.yml << 'EOF'
version: '3.8'
services:
  mosquitto:
    image: eclipse-mosquitto:2
    container_name: esp-mqtt-broker
    ports:
      - "1883:1883"    # MQTT
      - "9001:9001"    # WebSocket
    volumes:
      - ./config:/mosquitto/config
      - ./data:/mosquitto/data
      - ./log:/mosquitto/log
    restart: unless-stopped
EOF

echo "🐳 Docker Compose file created"

# Start the broker
cd mqtt-broker
echo ""
echo "🚀 Starting MQTT Broker..."
docker-compose up -d

echo ""
echo "✅ MQTT Broker is running!"
echo ""
echo "📡 Connection Details:"
echo "   Host:      localhost (or your computer's IP)"
echo "   MQTT Port: 1883"
echo "   WS Port:   9001"
echo ""
echo "🧪 Test Commands:"
echo "   Subscribe: mosquitto_sub -h localhost -t '#' -v"
echo "   Publish:   mosquitto_pub -h localhost -t 'test' -m 'hello'"
echo ""
echo "🛑 Stop Broker:  docker-compose down"
echo "📊 View Logs:    docker logs esp-mqtt-broker"
