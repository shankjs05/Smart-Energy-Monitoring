# Smart Energy Monitoring System

An ESP32-based prototype for real-time electrical parameter monitoring, fault alerts, local data logging, IoT visualization and MATLAB machine learning analysis.

## Project files

- [SmartEnergyMonitor.ino](SmartEnergyMonitor.ino) — ESP32 firmware.
- [SmartEnergy_ML_Analysis.m](SmartEnergy_ML_Analysis.m) — MATLAB decision-tree classification script.

## Hardware

| Component | Function / ESP32 connection |
| --- | --- |
| PZEM-004T v3 | Voltage, current, power and frequency; RX 16, TX 17 |
| DHT22 | Temperature; GPIO 4 |
| Relay module | Active-low control; GPIO 26 |
| Buzzer | Active-low alert; GPIO 27 |
| SSD1306 OLED | I2C SDA 21, SCL 22 |
| MicroSD module | SPI chip select GPIO 5 |

## Features

- OLED display of electrical readings, temperature and relay state.
- Configured voltage (200–250 V), frequency (49–51 Hz) and temperature (40 °C) threshold checks.
- CSV logging to MicroSD and ThingSpeak uploads every 15 seconds.
- MATLAB decision-tree training, 80/20 holdout evaluation, confusion matrix, feature importance and sample prediction.

## Setup

1. Install Arduino IDE, ESP32 board support and the PZEM004Tv30, DHT, Adafruit GFX, Adafruit SSD1306 and ThingSpeak libraries.
2. Save the sketch in a folder named SmartEnergyMonitor. Enter your own Wi-Fi credentials, ThingSpeak channel ID and write API key locally. Do not commit real credentials.
3. Configure the ThingSpeak channel fields as shown below.
4. In MATLAB, configure the channel ID and read API key, then run the analysis script with ThingSpeak access and Statistics and Machine Learning Toolbox.

| Field | Data |
| --- | --- |
| 1 | Voltage (V) |
| 2 | Current (A) |
| 3 | Power (W) |
| 4 | Temperature (°C) |
| 5 | Relay status (0/1) |
| 6 | Frequency (Hz) |

## Scope and limitations

This repository contains the supplied prototype logic, with credentials replaced by placeholders. It is not a certified mains electrical protection system. The relay logic depends on the prototype wiring, and sensor failures or blocked network operations may prevent timely fault detection. Do not rely on it as the sole safety device.

The MATLAB classifier learns labels derived from the configured thresholds; its accuracy measures agreement with those labels, not independently validated fault detection performance. The model is trained in MATLAB and is not deployed on the ESP32. Some firmware and MATLAB threshold behaviors differ.
