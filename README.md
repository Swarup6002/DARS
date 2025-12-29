**🚗 DARS (Dynamic Accident Reporting System) - Firmware**

DARS is a robust IoT-based safety system designed to detect vehicle accidents in real-time and instantly notify emergency contacts with precise GPS coordinates. 
By automating the "Golden Hour" response, this system aims to bridge the gap between crash occurrence and emergency medical intervention.

This repository contains the firmware (Arduino/C++) code for the ESP32-based hardware unit.

🌟 Key Features
⚡ Instant Impact Detection: Uses an MPU6050 accelerometer to monitor G-force spikes (3-axis).

📍 Precise Location Tracking: Integrated NEO-6M GPS module provides real-time Latitude & Longitude.

📶 Automated Alerts: Sends immediate Pushbullet Notifications to emergency contacts via WiFi (ESP32).

🛡️ False Alarm Filtering:

Vibration Filtering: Logic to distinguish between potholes/speed bumps and actual crashes.

Safety Switch: Physical button allowing the driver to cancel the alert within 10 seconds if they are safe.

🚀 Non-Blocking Code: Optimized logic ensures the GPS stream is read continuously without freezing the crash sensor.

🛠️ Hardware Components
Component,Function
ESP32 Dev Module,"The main controller handling logic, WiFi, and HTTP requests."
MPU6050,6-Axis Accelerometer & Gyroscope for measuring impact force.
NEO-6M GPS,Satellite module for extracting global coordinates and speed.
Push Button / Switch,"""Safe"" switch to cancel accidental triggers."
Piezo Buzzer,Audio feedback for calibration and pre-alert warnings.
Power Supply,5V Power Bank or Li-Ion Battery pack.


**🔌 Pin Connections (ESP32)**
Module Pin,ESP32 Pin,Note
MPU6050 SDA,GPIO 21,I2C Data
MPU6050 SCL,GPIO 22,I2C Clock
GPS TX,GPIO 18,Connect to ESP32 RX
GPS RX,GPIO 19,Connect to ESP32 TX
Buzzer (+),GPIO 4,Positive leg
Safe Switch,GPIO 23,"One leg to Pin 23, other to GND"

**⚙️ How It Works**
Calibration: On startup, the system calibrates the MPU6050 to determine the vehicle's "zero" orientation.
Monitoring: The loop continuously calculates the Total G-Force Vector ($F = \sqrt{x^2 + y^2}$).Detection: If force exceeds the CRASH_THRESHOLD (e.g., 2.0G) 
for consecutive readings, the "Impact State" is triggered.Verification: A buzzer sounds for 10 seconds. If the driver presses the Safe Switch, 
the alert is cancelled.Alerting: If no action is taken, the ESP32 connects to WiFi and sends a Pushbullet API request containing:Time of CrashVehicle SpeedGoogle Maps Link 
(Exact Coordinates)Emergency Contact Number.

📦 Setup & Installation
Install Libraries: Ensure you have the following libraries installed in your Arduino IDE:

TinyGPSPlus

MPU6050 (by Electronic Cats or similar)

WiFi.h & WiFiClientSecure.h (Standard ESP32 libraries)

Wire.h

Configure Credentials: Open the .ino file and update the following lines with your details:

#define WIFI_SSID "Your_WiFi_Name"
#define WIFI_PASSWORD "Your_WiFi_Password"
const char* PUSHBULLET_TOKEN = "Your_API_Token";

Upload:

Select Board: DOIT ESP32 DEVKIT V1.

Connect your ESP32 via USB.

Upload the code.

👨‍💻 Developer
Swarup Purkayastha

LinkedIn: Swarup Purkayastha

GitHub: Swarup6002

Developed at NIT Silchar as a robust solution for road safety.
