# IoT Smart Plant Watering System (ESP32 + Blynk)

By **Harshad Jadhav**

## Features
- Automatic watering based on soil moisture
- Blynk app: moisture gauge, pump status, manual pump, auto mode
- Safety: max pump run time and pause between runs
- Sensor raw value shown for calibration

## Hardware required
- ESP32 DevKit
- Capacitive / HW-103 soil moisture sensor
- 1-channel relay module
- 5V mini water pump + pipe
- 5V 2A adapter, plant pot

## Wiring
| Component pin | ESP32 / board pin |
|---|---|
| Soil sensor AO | GPIO34 |
| Soil sensor VCC | 3V3 |
| Soil sensor GND | GND |
| Relay IN | GPIO18 |
| Relay VCC/GND | 5V / GND |
| Pump + | Relay NO |
| Pump - | Supply GND |

## How to upload / run
1. Install Blynk library in Arduino IDE.
2. Create Blynk template with datastreams V0 Moisture, V1 Pump Status, V2 Manual Pump, V3 Sensor RAW, V4 Auto Mode.
3. Put your own Template ID, Auth Token and Wi-Fi details in the code placeholders (never share them).
4. Select ESP32 Dev Module and Upload.

## Author
Harshad Jadhav
