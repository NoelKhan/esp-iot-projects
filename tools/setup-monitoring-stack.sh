#!/usr/bin/env bash
set -euo pipefail

# Set up InfluxDB and Grafana with Docker
# For local IoT data visualization

#!/bin/bash

echo "📊 Setting up InfluxDB + Grafana Stack"
echo "======================================="

# Check Docker
if ! command -v docker &> /dev/null; then
    echo "❌ Docker is not installed!"
    echo "   Install from: https://www.docker.com/products/docker-desktop"
    exit 1
fi

# Create directory structure
mkdir -p monitoring-stack/{influxdb,grafana}
cd monitoring-stack

# Create docker-compose.yml
cat > docker-compose.yml << 'EOF'
version: '3.8'

services:
  influxdb:
    image: influxdb:2.7
    container_name: influxdb
    ports:
      - "8086:8086"
    volumes:
      - ./influxdb/data:/var/lib/influxdb2
      - ./influxdb/config:/etc/influxdb2
    environment:
      - DOCKER_INFLUXDB_INIT_MODE=setup
      - DOCKER_INFLUXDB_INIT_USERNAME=admin
      - DOCKER_INFLUXDB_INIT_PASSWORD=adminpassword
      - DOCKER_INFLUXDB_INIT_ORG=home
      - DOCKER_INFLUXDB_INIT_BUCKET=sensors
      - DOCKER_INFLUXDB_INIT_ADMIN_TOKEN=my-super-secret-token
    restart: unless-stopped

  grafana:
    image: grafana/grafana:latest
    container_name: grafana
    ports:
      - "3000:3000"
    volumes:
      - ./grafana/data:/var/lib/grafana
    environment:
      - GF_SECURITY_ADMIN_USER=admin
      - GF_SECURITY_ADMIN_PASSWORD=admin
    depends_on:
      - influxdb
    restart: unless-stopped

  mosquitto:
    image: eclipse-mosquitto:2
    container_name: mosquitto
    ports:
      - "1883:1883"
      - "9001:9001"
    volumes:
      - ./mosquitto/config:/mosquitto/config
      - ./mosquitto/data:/mosquitto/data
      - ./mosquitto/log:/mosquitto/log
    restart: unless-stopped
EOF

# Create Mosquitto config
mkdir -p mosquitto/config
cat > mosquitto/config/mosquitto.conf << 'EOF'
persistence true
persistence_location /mosquitto/data/
log_dest file /mosquitto/log/mosquitto.log
log_dest stdout
allow_anonymous true
listener 1883
listener 9001
protocol websockets
EOF

echo "🐳 Starting containers..."
docker-compose up -d

echo ""
echo "⏳ Waiting for services to start..."
sleep 10

echo ""
echo "✅ Stack is running!"
echo ""
echo "📊 Access Points:"
echo "   InfluxDB:  http://localhost:8086"
echo "              Username: admin"
echo "              Password: adminpassword"
echo "              Token: my-super-secret-token"
echo ""
echo "   Grafana:   http://localhost:3000"
echo "              Username: admin"
echo "              Password: admin"
echo ""
echo "   MQTT:      localhost:1883"
echo ""
echo "📝 ESP32 Configuration:"
echo '   #define INFLUXDB_URL "http://YOUR_COMPUTER_IP:8086"'
echo '   #define INFLUXDB_TOKEN "my-super-secret-token"'
echo '   #define INFLUXDB_ORG "home"'
echo '   #define INFLUXDB_BUCKET "sensors"'
echo ""
echo "🔧 Grafana Setup:"
echo "   1. Log in to Grafana"
echo "   2. Add Data Source → InfluxDB"
echo "   3. Query Language: Flux"
echo "   4. URL: http://influxdb:8086"
echo "   5. Organization: home"
echo "   6. Token: my-super-secret-token"
echo "   7. Default Bucket: sensors"
echo ""
echo "🛑 Stop Stack: docker-compose down"
echo "📋 View Logs:  docker-compose logs -f"
