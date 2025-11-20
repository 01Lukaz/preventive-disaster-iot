# Preventive Natural Disaster Monitoring System (IoT)

An IoT prototype for **real-time environmental monitoring** and **early alerts** for flood, fire-risk, and seismic activity. Built with **ESP32 sensors**, **MQTT communication**, **Node-RED processing**, and storage/visualization via **InfluxDB + Grafana**.

## 📌 Overview

Natural disasters are increasing in frequency and impact. This project provides a low-cost monitoring station that:

- Measures **water level** to detect flood risk (HC-SR04 ultrasonic sensor)  
- Measures **temperature & humidity** to indicate fire-risk conditions (DHT22)  
- Measures **ground vibration/acceleration** to detect seismic events (MPU6050)  
- Triggers **local alerts** (LEDs + buzzer) and **remote alerts** via MQTT notifications  
- Stores time-series data in **InfluxDB** and displays dashboards in **Grafana**

## 🏗️ System Architecture

1. **ESP32 + Sensors**  
   Collects data, applies thresholds locally, and activates visual/sound alarms.

2. **MQTT Broker**  
   Publishes sensor data and alerts in structured topics.

3. **Node-RED**  
   Subscribes to MQTT topics, reshapes payloads, and forwards them to InfluxDB.

4. **InfluxDB + Grafana**  
   Stores time-series measurements and provides real-time dashboards.

## 📡 MQTT Topics

The ESP32 publishes JSON payloads on:

- `station/water_level`  
  Example:
  ```json
  {"distance_reservatory_cm": 6.5, "distance_real_cm": 6.0}
  ```
- `station/temperature_humidity`  
  Example:
  ```json
  {"humidity": 62.1, "temperature_c": 23.4}
  ```
- `station/shake`  
  Example:
  ```json
  {"acceleration_magnitude": 9.8}
  ```
- `station/notification`  
  Example:
  ```json
  {"alert":"Water level above maximum!"}
  ```

## 🔧 Hardware

- ESP32
- HC-SR04 Ultrasonic Sensor (water level)
- DHT22 (temperature/humidity)
- MPU6050 (acceleration / seismic detection)
- LEDs (status/alert indication)
- Buzzer (sound alarms)

## 🚀 Getting Started

### 1) ESP32 Firmware

1. Open `Sys_monitoration.cpp` in Arduino IDE / PlatformIO.
2. **Create a secrets file** to avoid committing Wi-Fi data:

   `secrets.example.h`
   ```cpp
   #define WIFI_SSID "YOUR_WIFI_SSID"
   #define WIFI_PASS "YOUR_WIFI_PASSWORD"
   ```

   Rename to `secrets.h` and include it in the code:
   ```cpp
   #include "secrets.h"
   const char* ssid = WIFI_SSID;
   const char* password = WIFI_PASS;
   ```

3. Set your MQTT broker (default is Eclipse public broker):
   ```cpp
   const char* mqtt_server = "mqtt.eclipseprojects.io";
   ```
4. Flash the firmware to the ESP32.

The device will start publishing sensor data periodically and sending alerts when thresholds are crossed.

### 2) Node-RED Flow

1. Open Node-RED.
2. Import the flow from:
   ```
   nodered/esquematico_Node-RED.json
   ```
3. Configure:
   - MQTT broker: `mqtt.eclipseprojects.io:1883`
   - InfluxDB connection (default `localhost:8086`, bucket `project_IoT`)

### 3) InfluxDB + Grafana

1. Ensure InfluxDB is running and the bucket exists.
2. Grafana dashboards can be built using measurements:
   - `water_level`
   - `temperature_humidity`
   - `sism` (shake/seismic)

## 🚨 Alert Logic (ESP32)

- **Flood risk**
  - Low water: notification + LED indication
  - High water: notification + LED + buzzer “flood” melody

- **Fire risk**
  - Temperature above setpoint **and** humidity below setpoint → notification + red LED

- **Seismic activity**
  - Acceleration magnitude above setpoint → notification + alert signals

## 📁 Suggested Repository Structure

```
preventive-disaster-monitoring-iot/
├── esp32/
│   ├── Sys_monitoration.cpp
│   ├── pitches.h
│   └── secrets.example.h
├── nodered/
│   └── esquematico_Node-RED.json
├── docs/
│   └── Sistema-de-Monitoramento-Preventivo.pdf
├── README.md
├── LICENSE
└── .gitignore
```

`.gitignore` additions:
```gitignore
secrets.h
*.log
```

## 🔐 Security Notes

- Never commit real Wi-Fi credentials or tokens. Use `secrets.h` locally and keep only `secrets.example.h` in the repo.
- Public MQTT brokers are fine for demos, but for real deployments use authentication and TLS.

## 📌 Results

Local tests showed:
- LEDs correctly indicate reservoir level ranges  
- Seismic events trigger buzzer + red LED  
- Fire-risk simulation responds to temperature/humidity changes  
- Data is stored and visualized in real-time dashboards

## 👥 Authors

- Lucas Paula  
- Paulo Roberto Junior  

## 📄 License

MIT License.
