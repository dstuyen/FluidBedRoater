# ☕ Fluid Bed Coffee Roaster

ESP32-based Fluid Bed Coffee Roaster Controller with **Artisan Integration**

---

## Overview

This project is a custom-designed Fluid Bed Coffee Roaster developed from scratch.

The objective is to build a complete coffee roasting system using ESP32 as the main controller while integrating seamlessly with Artisan roasting software.

The controller supports manual and automatic roasting functions with real-time temperature monitoring, automatic heater control, manual fan control, roast-state control, and detailed roast profile logging.

---

## Project Goals

✔ Build a complete Fluid Bed Coffee Roaster

✔ ESP32 based controller

✔ Native Artisan Integration

✔ Automatic PID heater control

✔ Manual fan control with Artisan visualization

✔ Detailed roast profile instrumentation

✔ Professional firmware architecture

✔ Easy future expansion

---

## Current Status

**Project Status**

🟢 Active Development

**Current Firmware**

**F08.xx**

The machine is operational and has completed multiple real-bean roasting tests.

Current control philosophy:

- **Heater:** automatic PID control
- **Fan:** manual adjustment by the operator while observing bean movement
- **Artisan:** primary roast monitoring, control and profile logging interface
- **Web dashboard:** available for diagnostics and development, but currently not necessary during normal operation

The next major development step is automatic fan/profile control after a stable roast profile has been identified and validated.

---

# Machine Specifications

| Item | Specification |
|------|---------------|
| Roaster Type | Fluid Bed |
| Typical Test Batch | ~165–250 g |
| Controller | ESP32 DevKit |
| Software | Arduino IDE |
| Roasting Software | Artisan |
| Temperature Sensors | 2 × MAX31856 |
| Thermocouples | K-Type |
| Heater Control | SSR |
| Heater Regulation | PID / automatic |
| Blower Control | PWM |
| Fan Regulation | Manual |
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
- RoR calculation
- PID Error monitoring

---

## Heater Control

- SSR output
- Automatic PID control
- Heater target / PID Set Value (PID SV)
- Heater Power (%) monitoring
- P Term monitoring
- I Term monitoring
- Manual heat adjustment during development
- Artisan integration

The heater power is now fully controlled automatically by the PID loop during normal roasting.

---

## Fan Control

- PWM output
- Manual fan speed control
- Artisan fan slider
- FAN +1 / FAN -1 controls
- Fan level (%) recorded in Artisan
- Fan curve displayed on the roast graph

The fan is currently adjusted manually because fluid-bed operation requires visual observation of bean movement. A future automatic profile mode will use validated fan curves.

---

## Artisan Integration

The roaster communicates with Artisan using the **TC4 Emulator** protocol.

Artisan is currently used as the main operating/monitoring screen.

### Data monitored in Artisan

In addition to BT and ET, the roast profile now includes:

- **PID SV** — PID set value / target
- **Fan** — fan level (%)
- **Heater** — heater power (%)
- **PID Error**
- **P Term**
- **I Term**

These values are displayed as additional curves and/or numeric values in Artisan.

This allows the roast profile to show not only temperature, but also the control behavior that produced the temperature curve.

### Extra Devices / Curve Assignment

Additional Artisan devices were configured to expose the internal control values.

Current conceptual assignment:

| Signal | Meaning |
|--------|---------|
| PID SV | PID target / set value |
| Heater | Actual heater power (%) |
| Fan | Fan level (%) |
| PID Error | PID error = target − ET |
| P Term | Proportional PID component |
| I Term | Integral PID component |

The Artisan Device Assignment was tested using distinct marker values (`111`, `222`, `333`, etc.) to verify the actual TC4 field ordering before assigning the final labels.

This test confirmed the mapping used by the current Artisan configuration.

> **Important:** Keep the firmware field order and the Artisan Device Assignment synchronized. If the serial field order is changed, repeat the marker test before changing the labels.

---

# TC4 Data Mapping / Diagnostics

The TC4 stream was initially tested with known values to determine how Artisan interprets the numbered fields.

The normal stream contains:

1. Ambient
2. ET
3. BT
4. Control value
5. Control value
6. Control value
7. Control value
8. Control value

During development, known marker values such as `111`, `222`, `333`, `444`, `555`, `666`, `777`, and `888` were temporarily transmitted.

This was necessary because the Artisan **ArduinoTC4 xx** device assignment labels do not by themselves guarantee the intended semantic meaning of every field.

After the marker test, the actual control signals were assigned and cross-checked against the web dashboard.

---

# PID Control

## PID Variables

The firmware uses internal PID values including:

- Target / Set Value
- PID Error
- P Term
- I Term
- Heater Output / Power
- Integral limit
- PID tuning constants

Conceptually:

**PID Error**

`error = target - ET`

The PID controller uses the error to calculate the proportional and integral response and determine the required heater power.

---

## PID Monitoring in Artisan

The addition of PID curves is an important development milestone.

The Artisan graph can now show:

- Temperature response
- PID target
- Fan command
- Heater Power
- PID Error
- P Term
- I Term

This makes it possible to analyze why the heater behaves as it does instead of looking only at ET/BT.

---

# Firmware Architecture

`Roaster.ino`

│

├── Initialization

├── Temperature

├── PID Control

├── Artisan Communication

├── Heater Control

├── Fan Control

├── Roast State Machine

├── Safety

├── EEPROM

└── Utility

---

# Repository Structure

```text
FluidBedRoaster
│
├── Firmware
│   └── Roaster
│       └── Roaster.ino
│
├── Hardwares
│   ├── ESP32 Wiring
│   ├── MAX31856
│   ├── SSR
│   └── Fan
│
├── Mechanical
│   ├── Draw.io
│   └── Photos
│
├── RoastProfiles
│   ├── *.alog
│   └── Screenshots
│
├── Documents
│   ├── Manuals
│   ├── BOM
│   └── Notes
│
└── README.md
```

---

# Firmware Development History

| Version | Description |
|----------|-------------|
| F05 | Initial ESP32 Development |
| F06 | Hardware Integration |
| F07 | Fan & Heater Control |
| F08 | Artisan Integration + PID control + expanded roast telemetry |
| F09 | Future development |

---

# Hardware

## Main Controller

- ESP32 DevKit

## Temperature

- MAX31856 ×2
- K-Type Thermocouple

## Heating

- Heater
- SSR

## Air System

- Blower Fan
- PWM Driver

## Power

- AC Heater
- DC Power Supply

---

# Software

- Arduino IDE
- Artisan 4.0.2
- GitHub Desktop
- Draw.io

---

# Artisan Operating Philosophy

For the current development stage, **Artisan is the primary operating screen**.

The web dashboard remains useful for firmware diagnostics and development, but during roast testing it is preferable to keep one main screen visible to avoid unnecessary duplication.

Current workflow:

1. Start the roaster from Artisan.
2. Use automatic PID control for heater power.
3. Adjust fan manually while observing bean movement/fluidization.
4. Monitor ET, BT, PID SV, Heater Power, Fan, PID Error, P Term and I Term in Artisan.
5. Mark Charge, Dry End, First Crack and Drop.
6. Save the `.alog` profile for later analysis.

---

# Roast Development Notes

## Fan vs. Heater

The machine has sufficient blower power to fluidize the beans.

The main operational challenge is that the blower is relatively noisy, making First Crack difficult to hear.

Therefore:

- Fan is currently adjusted by visual observation.
- Heater is automatically controlled by PID.
- Artisan curves are used to correlate fan, heater power and temperature response.

---

## Batch Size

Recent development tests used the same green bean lot at several batch sizes, including approximately:

- 250 g
- 218 g
- 216 g
- 175 g
- 168 g
- 165 g

Batch size has a significant effect on the required airflow and thermal response.

In general, larger batches require stronger airflow to maintain fluidization.

---

# Roast Tests — 23 Aug

A series of tests was performed using the same green bean type/lot.

### Mẻ #1

- Batch: 250 g
- Result: uneven color
- Main cause identified: operator set the heat incorrectly and heat input was somewhat weak
- Used as a reference for subsequent adjustments

### Mẻ #2

- Batch: 250 g
- PID target: approximately 233°C
- Same green bean lot as #1
- Heat was increased slightly
- Drop: approximately 216 g
- Result: improved compared with #1, but development was still being evaluated

### Mẻ #3

- Batch: 168 g
- Same green bean type
- Profile was adjusted to evaluate the effect of batch size, airflow and development

### Mẻ #4

- Batch: 168 g
- Drop: approximately 145 g
- Weight loss: approximately **13.69%**
- Development was intentionally extended
- Result: visually improved, but the roast was still considered lighter than desired; 13.69% weight loss should not be classified as a conventional medium roast solely from the number

### Mẻ #5

- Batch: 165 g
- Drop: approximately 142 g
- Weight loss: approximately **13.94%**
- Same green bean type
- Visually darker and noticeably more even than #4
- This became a useful reference profile for continued testing

The visual comparison between #4 and #5 suggested that slightly greater development helped improve overall color uniformity.

---

# Roast Profile Development Strategy

The current approach is deliberately incremental.

### Current target

Find a stable roast profile that produces:

- Good color uniformity
- Adequate internal development
- Controlled RoR
- Repeatable FC timing
- Repeatable Drop timing
- Acceptable weight loss
- Stable fluidization

### Current strategy

Do **not** change many variables at once.

For each test:

1. Keep the green bean lot consistent.
2. Record batch weight.
3. Record PID target.
4. Record fan settings.
5. Record FC and Drop times.
6. Record Drop weight and calculate weight loss.
7. Compare the Artisan profile.
8. Photograph the roasted beans under consistent lighting.
9. Compare color uniformity.
10. Keep successful profiles as reference `.alog` files.

Once a profile consistently produces good results, it can become a candidate for automatic profile execution.

---

# Future Automatic Roast Profile

The planned next-stage architecture is:

**Validated Roast Profile**

→ Time / temperature targets

→ PID heater control

→ Fan curve

→ Automatic fan adjustment

→ Artisan profile logging

The fan should **not** be automated before enough good manual profiles have been collected.

The intended workflow is:

1. Roast manually.
2. Find a profile that produces good beans.
3. Save the Artisan `.alog` profile.
4. Extract useful temperature/fan points.
5. Convert them into a machine-readable roast profile.
6. Replay the profile automatically.
7. Compare the automatic result with the original manual roast.
8. Iterate until repeatability is acceptable.

---

# Coffee Roast Functions

✔ Charge

✔ Dry End

✔ First Crack

✔ Development

✔ Drop

✔ Cooling

The current operating workflow is moving toward:

**Charge → Dry End → FC → Drop → Cooling**

The separate **FC End** event is being considered for removal because First Crack is treated as the start of the development phase and the next major operator event is Drop.

---

# Safety

- Sensor Failure Detection
- Heater Protection
- Fan Safety
- Emergency Stop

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
- PID heater control
- PID telemetry
- Artisan Fan curve
- Artisan PID SV curve
- Artisan Heater Power curve
- Artisan PID Error curve
- Artisan P Term curve
- Artisan I Term curve
- TC4 marker-field verification

---

## In Progress

- Roast State Machine refinement
- Artisan command refinement
- Firmware refactoring
- Roast profile evaluation
- Fan control optimization
- Color-uniformity optimization

---

## Future

- Automatic fan profile execution
- Automatic roast profile playback
- EEPROM roast profiles
- Profile editor / configuration
- OLED Display
- Web Configuration
- WiFi Update
- Improved First Crack detection / acoustic monitoring

---

# Lessons Learned

### 1. Heater Power and PID Terms are valuable diagnostic signals

ET alone does not explain why a roast behaves differently.

Recording Heater Power, PID Error, P Term and I Term makes it possible to distinguish between:

- insufficient heat input
- excessive thermal demand
- PID response
- target changes
- fan-related thermal effects

### 2. Fan level is not simply a fixed percentage

For a fluid bed roaster, airflow must be sufficient to maintain proper bean movement.

The correct fan setting depends on:

- batch weight
- bean density
- bean size
- roast stage
- bean expansion during roasting

Therefore manual observation remains important at the current stage.

### 3. Weight loss alone does not define roast level

Weight loss is useful as a repeatability metric, but roast color and bean development must also be considered.

The #4 test demonstrated why a value such as 13.69% should not automatically be labeled "medium" without considering the actual bean appearance and roast development.

---

# Screenshots

Recommended screenshots to maintain in the repository:

- Machine
- ESP32 / wiring
- Artisan Device Assignment
- Artisan roast profile with control curves
- Web dashboard
- Roasted beans

---

# Development Environment

**OS**

Windows 11

**IDE**

Arduino IDE

**Programming Language**

C++

**Microcontroller**

ESP32

**Version Control**

Git + GitHub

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
