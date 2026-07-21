# ☕ Fluid Bed Coffee Roaster

ESP32-based Fluid Bed Coffee Roaster Controller with **Artisan Integration**

---

## Overview

This project is a custom-designed Fluid Bed Coffee Roaster developed from scratch.

The objective is to build a complete coffee roasting system using ESP32 as the main controller while integrating seamlessly with Artisan roasting software.

The controller supports both manual and automatic roasting modes with real-time temperature monitoring, heater control, blower control and roast profile logging.

---

## Project Goals

✔ Build a complete Fluid Bed Coffee Roaster

✔ ESP32 based controller

✔ Native Artisan Integration

✔ Professional firmware architecture

✔ Easy future expansion

---

## Current Status

Project Status

🟢 Active Development

Current Firmware

**F08.xx**

---

# Machine Specifications

| Item | Specification |
|------|---------------|
| Roaster Type | Fluid Bed |
| Controller | ESP32 DevKit |
| Software | Arduino IDE |
| Roasting Software | Artisan |
| Temperature Sensors | 2 × MAX31856 |
| Thermocouples | K-Type |
| Heater Control | SSR |
| Blower Control | PWM |
| Communication | Serial |
| Protocol | TC4 Emulator |
| Roast Modes | Manual / Automatic |

---

# Main Features

## Temperature

- Bean Temperature (BT)

- Environment Temperature (ET)

- Delta BT

- Delta ET

- RoR Calculation

---

## Heater Control

- SSR Output

- Manual Power

- Artisan Commands

- Future PID Control

---

## Fan Control

- PWM Output

- Manual Fan Speed

- Artisan Commands

---

## Artisan Integration

- Native Connection

- TC4 Emulator

- BT / ET Streaming

- Event Logging

- Roast Profile Recording

---

## Firmware Architecture
Roaster.ino

│

├── Initialization

├── Temperature

├── Artisan Communication

├── Heater Control

├── Fan Control

├── Roast State Machine

├── Safety

├── EEPROM

└── Utility



---

# Repository Structure
FluidBedRoaster

│

├── Firmware

│ └── Roaster

│ └── Roaster.ino

│

├── Hardwares

│ ├── ESP32 Wiring

│ ├── MAX31856

│ ├── SSR

│ └── Fan

│

├── Mechanical

│ ├── Draw.io


│ └── Photos

│

├── RoastProfiles

│ ├── *.alog

│ └── Screenshots

│

├── Documents

│ ├── Manuals

│ ├── BOM

│ └── Notes

│

└── README.md


---

# Firmware Development History

| Version | Description |
|----------|-------------|
| F05 | Initial ESP32 Development |
| F06 | Hardware Integration |
| F07 | Fan & Heater Control |
| F08 | Artisan Integration |
| F09 | *(Future)* |

---

# Hardware

Main Controller

- ESP32 DevKit

Temperature

- MAX31856 ×2

- K-Type Thermocouple

Heating

- Heater

- SSR

Air System

- Blower Fan

- PWM Driver

Power

- AC Heater

- DC Power Supply

---

# Software

Arduino IDE

Artisan

GitHub Desktop

Draw.io

---

# Development Roadmap

## Completed

- Mechanical Design

- Electrical Design

- ESP32 Firmware

- MAX31856

- Artisan Communication

- BT / ET Monitoring

- Fan PWM

- Heater SSR

---

## In Progress

- Roast State Machine

- Artisan Commands

- Firmware Refactoring

---

## Future

- PID Control

- Auto Roast

- EEPROM Profiles

- OLED Display

- Web Configuration

- WiFi Update

---

# Coffee Roast Functions

✔ Charge

✔ Dry End

✔ First Crack

✔ Development

✔ Drop

✔ Cooling

---

# Safety

- Sensor Failure Detection

- Heater Protection

- Fan Safety

- Emergency Stop

---

# Development Environment

OS

Windows 11

IDE

Arduino IDE

Programming Language

C++

Microcontroller

ESP32

Version Control

Git + GitHub

---

# Screenshots

(To be added)

Machine Photos

Artisan

Firmware

Hardware

---

# License

Private Project

Copyright © 2026 Tuyen Dao

All Rights Reserved.

---

# Author

**Tuyen Dao**

Vietnam

Coffee Roasting Enthusiast

ESP32 Firmware Developer

Fluid Bed Coffee Roaster Designer


