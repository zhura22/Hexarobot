# RobotHexapod_v2 Professional Documentation

## Overview

RobotHexapod_v2 adalah robot hexapod 6 kaki berbasis ESP32 yang menggunakan:

- ESP32 sebagai kontrol utama
- PCA9685 untuk mengendalikan 18 servo
- MPU6050 untuk auto balancing
- Web Controller berbasis WiFi
- Inverse Kinematics 3 DOF
- Terrain Adaptation menggunakan limit switch

Arsitektur proyek telah dipisahkan menjadi beberapa modul sehingga mudah dikembangkan.

---

# Hardware Architecture

## Controller

ESP32 Dev Module

## Servo Driver

PCA9685

Konfigurasi:

- Frequency : 50Hz
- SERVOMIN : 102
- SERVOMAX : 512

## IMU

MPU6050

Fungsi:

- Pitch Detection
- Roll Detection
- Auto Balance

## Ground Sensor

6 buah limit switch

GPIO:

| Kaki | GPIO |
|------|------|
| 1 | 34 |
| 2 | 35 |
| 3 | 32 |
| 4 | 33 |
| 5 | 25 |
| 6 | 26 |

---

# Mechanical Configuration

## Total Servo

18 Servo

Setiap kaki:

| Joint | Servo |
|---------|---------|
| Coxa | 1 |
| Femur | 1 |
| Tibia | 1 |

Total:

6 x 3 = 18 Servo

---

# Leg Geometry

```text
COXA  = 27 mm
FEMUR = 55 mm
TIBIA = 70 mm
```

Default Foot Position:

```text
X = ±80 mm
Y = ±60~80 mm
Z = -60 mm
```

---

# Software Architecture

```text
RobotHexapod.ino
│
├── Config.h
├── Servos.h
├── Kinematics.h
├── Gait.h
├── IMU.h
└── WebController.h
```

---

# Module Description

## Config.h

Pusat seluruh deklarasi global:

- Konstanta robot
- Geometri kaki
- Variabel gait
- Variabel IMU
- Terrain adaptation

---

## Servos.h

Fungsi:

- Angle → PWM Conversion
- Servo Smoothing
- Servo Update

Improvement:

Menggunakan floating point interpolation sehingga lebih presisi dibanding Arduino map().

---

## Kinematics.h

Menghitung:

- Coxa Angle
- Femur Angle
- Tibia Angle

Input:

```text
X
Y
Z
```

Output:

```text
θ Coxa
θ Femur
θ Tibia
```

Fitur:

- Right/Left leg compensation
- Constraint angle protection
- Reachability correction

---

## IMU.h

Fitur:

- MPU6050 initialization
- Calibration
- Offset compensation
- Low-pass filter

Parameter:

```cpp
alphaIMU = 0.15
```

Digunakan untuk mengurangi noise sensor.

---

## Gait.h

Fitur:

- Stand Pose
- Terrain Adaptation
- Tripod Gait
- Rotation Gait
- Dance Mode
- Servo Calibration
- Ground Contact Detection

---

## WebController.h

Menyediakan:

- WebServer Port 80
- Futuristic HUD UI
- Real-time robot control

Kontrol:

- Forward
- Backward
- Rotate Left
- Rotate Right
- Turn Left
- Turn Right
- Stop
- Dance

---

# WiFi Configuration

```cpp
const char* WIFI_SSID = "NamaWiFi";
const char* WIFI_PASS = "PasswordWiFi";
```

Setelah boot:

```text
http://IP-ESP32
```

---

# Gait System

## Tripod Group

Group A

```text
LF
RM
LR
```

Group B

```text
RF
LM
RR
```

Keuntungan:

- Stabil
- Cepat
- Efisien

---

# Terrain Adaptation

Menggunakan:

- Limit Switch
- Ground Detection

Saat kaki belum menyentuh tanah:

```text
desiredZ -= DESCENT_STEP
```

Robot akan menurunkan kaki perlahan sampai tanah terdeteksi.

---

# Auto Balance System

MPU6050 membaca:

```text
Pitch
Roll
```

Kemudian sistem melakukan kompensasi posisi kaki secara otomatis.

Fix yang sudah diterapkan:

- Reset filter setelah kalibrasi
- Konversi sudut derajat ke radian
- Filtering IMU lebih stabil

---

# Memory Usage Estimate

ESP32

Komponen utama:

- Web Server
- HTML UI
- JSON Parser
- IK Engine
- Servo Controller

Perkiraan RAM:

```text
120 KB - 220 KB
```

Flash:

```text
700 KB - 1.5 MB
```

---

# Wiring Diagram

## I2C

```text
ESP32 GPIO21 → SDA
ESP32 GPIO22 → SCL

SDA → PCA9685
SDA → MPU6050

SCL → PCA9685
SCL → MPU6050
```

## Power

```text
ESP32 = USB 5V

Servo = External 5V 10A–20A
```

PENTING:

Ground servo dan ESP32 wajib disatukan.

---

# Improvements Already Included

## FIX #1

Servo pulse precision improvement

## FIX #2

Tripod rotation synchronization

## FIX #3

IMU filter reset correction

## FIX #4

Dance timer reset bug

## FIX #5

WebServer rename conflict fix

## FIX #6

Web handler execution optimization

## FIX #7

Balance correction unit conversion

---

# Recommended Future Features

## V3

- OTA Firmware Update
- Battery Monitoring
- OLED Status Display

## V4

- VL53L0X ToF Sensor
- LiDAR
- Obstacle Avoidance

## V5

- ROS2
- SLAM
- Autonomous Navigation

## V6

- Camera Vision
- Object Tracking
- AI Navigation

---

# Bill of Materials

| Item | Qty |
|--------|------|
| ESP32 | 1 |
| PCA9685 | 2 |
| MPU6050 | 1 |
| Servo | 18 |
| Limit Switch | 6 |
| Power Supply 5V 20A | 1 |
| Frame Hexapod | 1 |

---

# License

MIT License

---

# Author

RobotHexapod_v2

Professional ESP32 Hexapod Platform with:

- Inverse Kinematics
- Terrain Adaptation
- Auto Balance
- Web Controller
- Modular Architecture
