# 👣 IoT Smart Footstep Tracker & GPS Telemetry Node

**A high-precision wearable telemetry system with real-time web-mapping and obstacle sensing.**

![Project Status](https://img.shields.io/badge/Status-Advanced%20Prototype-blue)
![Hardware](https://img.shields.io/badge/Hardware-ESP32%20|%20MPU6050%20|%20Ultrasonic-orange)
![IoT](https://img.shields.io/badge/IoT-Real--time%20Dashboard%20|%20mDNS-success)

The **Smart Footstep Tracker** is an advanced ESP32-based wearable or node designed for motion analytics and safety. It combines inertial sensing (accelerometer) for step counting, GPS for precise localization, and ultrasonic sensors for proximity alerts. All data is served via a responsive, dark-mode web dashboard accessible over local WiFi.

## 🌟 Key Features
- **🚶 Intelligent Step Counting**: Uses an **MPU6050 IMU** with magnitude-filtered algorithms for accurate gait detection.
- **📍 Real-time GPS Mapping**: Integrated **TinyGPS++** support with a live Leaflet.js map interface.
- **📡 Dual-Core Processing**: Sensor polling runs on Core 0, while the Web Server runs on Core 1 via FreeRTOS for zero-lag performance.
- **⚠️ Proximity Alerts**: Configurable ultrasonic-based obstacle detection with adjustable thresholds from the web UI.
- **🌐 mDNS Support**: Access the device instantly at `http://tracker.local` without needing to remember IP addresses.
- **📱 Responsive Dashboard**: A sleek, dark-mode telemetry interface for mobile and desktop monitoring.

## 🛠️ Hardware Stack
- **ESP32 DevKit**: Core processor with dual-core FreeRTOS support.
- **MPU6050**: 6-Axis Accelerometer for step and motion detection.
- **NEO-6M GPS**: For real-time global positioning and speed data.
- **HC-SR04**: Ultrasonic sensor for obstacle avoidance.

## 📂 Project Structure
- `maincode/`: Primary Arduino/ESP32 firmware.
- `docs/`: (If applicable) Wiring diagrams and setup logs.

## 🚀 Quick Start
1. **Configure WiFi**: Update `ssid` and `password` in `maincode.ino`.
2. **Flash ESP32**: Upload the code using the Arduino IDE (Requires `Adafruit MPU6050`, `TinyGPSPlus`, and `Adafruit Sensor` libraries).
3. **Connect**: Join the `FootStep` WiFi network or your configured router.
4. **Monitor**: Open [http://tracker.local](http://tracker.local) or the device IP in your browser.

## 📄 License
MIT License - Open for research, health-tech, and navigation projects.
