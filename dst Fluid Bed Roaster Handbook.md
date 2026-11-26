# Project Summary - dst Fluid Bed Roaster

## Project Goal

-   Build a DIY Fluid Bed Coffee Roaster controlled by ESP32 and Artisan. Dashboard is for debugging. Heater control architecture: PID -> heater.power (%) -> Window PWM -> SSR.

## Hardware

-   ESP32 WROOM32, 2x MAX31856 (ET/BT), SSR, HP blower PWM, K thermocouples, WiFi dashboard, Artisan.

## ESP32 Pins

-   GPIO25 SSR
-   GPIO26 Fan PWM
-   GPIO4 BT CS
-   GPIO15 ET CS
-   GPIO18 SCK
-   GPIO19 MISO
-   GPIO23 MOSI
-   USB Serial Artisan.

## Libraries

-   WiFi, WebServer, SPI, Adafruit\_MAX31856, ESP32 Arduino core.

## Source Structure

-   setup, loop, processArtisan, readTemperatures, checkFaults, heaterControl, updatePID, applyHeaterOutput, fanControl, handleRoot, handleJson.

## Completed

-   WiFi Dashboard
-   JSON
-   Artisan
-   ET/BT
-   Fault detection
-   Heater/Fan control
-   Struct refactor
-   Window PWM
-   Manual/Auto
-   P foundation
-   PI foundation
-   dt
-   Integral
-   pTerm/iTerm/dTerm.

## Not Finished

-   Conditional Anti-Windup
-   Integral reset
-   Derivative
-   PID tuning
-   PID debug dashboard
-   Roast validation.

## Suggested Files

-   main.ino, config.h, web.\*, artisan.\*, heater.\*, fan.\*, temperature.\*, pid.\*, state.\*

## Coding Rules

-   Refactor first. Small compile-safe steps. No runtime Serial.print while Artisan connected. heater.power is the only heater output. updatePID contains PID only. Window PWM independent of PID.

## Solved Bugs

-   MAX31856 replacement fixed BT. COM conflict. Struct refactor. Window PWM verified. dt≈0.200s verified.

## Do Not Change

-   heater.power architecture
-   updatePID ownership
-   Window PWM separation
-   Dashboard for debug
-   Artisan protocol.

## Next Plan

-   Finish Anti-Windup, Integral reset, Derivative, PID tuning, PID debug dashboard, roast validation.

# Software Design Document (SDD)

## 1\. Purpose

This document defines the software architecture of the ESP32 Fluid Bed Coffee Roaster. It is intended to preserve design decisions so development can continue in future ChatGPT conversations without losing context.

## 2\. Design Philosophy

• Refactor first, then add features.  
• Every version must compile.  
• Small incremental changes.  
• Dashboard is only for debugging.  
• Artisan is the primary roasting interface.  
• Separation of responsibilities between sensing, control, output and UI.

## 3\. System Architecture

Artisan <-> Serial <-> ESP32 Firmware

ESP32 Firmware contains:  
\- Temperature acquisition  
\- Fault detection  
\- Roast state machine  
\- PID controller  
\- Heater output (Window PWM)  
\- Fan control  
\- Web Dashboard

Only heater.power is allowed to drive the SSR.

## 4\. Main Data Structures

TempData  
\- ET  
\- BT  
\- faultET  
\- faultBT

HeaterData  
\- target  
\- request  
\- output  
\- power  
\- mode  
\- manualPower  
\- windowStart  
\- windowSize

FanData  
\- level  
\- PWM output

PIDData  
\- kp, ki, kd  
\- error  
\- lastError  
\- integral  
\- derivative  
\- pTerm  
\- iTerm  
\- dTerm  
\- output  
\- lastUpdate  
\- period  
\- dt

## 5\. Functional Modules

processArtisan(): parses Artisan commands.

readTemperatures(): reads ET/BT from MAX31856.

checkFaults(): checks thermocouple faults.

heaterControl(): selects MANUAL or AUTO.

updatePID(): computes PID only.

applyHeaterOutput(): converts heater.power into Window PWM.

fanControl(): applies blower PWM.

handleJson()/handleRoot(): dashboard services.

## 6\. Heater Control Pipeline

Manual:  
manualPower -> heater.power -> Window PWM -> SSR

Auto:  
ET Target -> updatePID() -> heater.power -> Window PWM -> SSR

Window PWM must never contain PID logic.

## 7\. PID Development History

Completed:  
\- P controller  
\- PI foundation  
\- Fixed sample time (dt≈0.2 s)  
\- Integral accumulation  
\- pTerm/iTerm/dTerm separation

Remaining:  
\- Conditional Anti-Windup  
\- Integral reset  
\- Derivative term  
\- PID tuning

## 8\. Roast State Machine

IDLE  
READY  
PREHEAT  
ROAST  
COOLING

State transitions are controlled by Artisan events (ON, CHARGE, DROP, OFF, RESET).

## 9\. Coding Rules

• No runtime Serial.print while Artisan is connected.  
• updatePID() contains algorithm only.  
• applyHeaterOutput() contains hardware output only.  
• heater.power is the single heater command.  
• Avoid global variables when a struct exists.  
• Preserve backward compatibility whenever possible.

## 10\. Known Decisions

• Dashboard is for debugging, not machine operation.  
• PID output unit is percentage (0–100%).  
• SSR uses time-proportional Window PWM.  
• ESP32 communicates with Artisan over Serial.  
• Future code should remain modular even if currently implemented in one .ino file.

## 11\. Future Roadmap

F08:  
\- Finish Anti-Windup  
\- Integral reset  
\- Derivative

F09:  
\- Dashboard PID diagnostics  
\- Feed-forward experiments  
\- Roast validation  
\- Modularize into .h/.cpp files

# Firmware Developer Guide

## Purpose

Developer reference for maintaining the firmware.

## Project Structure

-   \- setup()
-   \- loop()
-   \- processArtisan()
-   \- readTemperatures()
-   \- checkFaults()
-   \- heaterControl()
-   \- updatePID()
-   \- applyHeaterOutput()
-   \- fanControl()
-   \- handleJson()/handleRoot()

## Coding Principles

-   \- Refactor before adding features
-   \- Every version must compile
-   \- Small incremental commits
-   \- heater.power is the only heater output
-   \- updatePID() only calculates control
-   \- Window PWM only drives SSR

## Debug Rules

-   \- Dashboard for debugging
-   \- No Serial.print during Artisan runtime
-   \- Test every feature in MANUAL before AUTO

## Roadmap

F08: PI/PID completion

F09: Dashboard PID debug

F10: Feed-forward & roast optimization

# Part 1: Firmware Architecture & Source Organization

# Chapter 1. Firmware Overview

The firmware is designed around a simple principle: separate hardware control,  
control algorithms, communication and user interface into independent modules.  
Artisan is the primary user interface for roasting. The web dashboard is used only  
for debugging, diagnostics and development.

## 1.1 Design Objectives

-   Reliable communication with Artisan.
-   Stable ET control using PID.
-   Clear separation between control algorithm and hardware output.
-   Every firmware revision must compile successfully.
-   Easy future migration from one .ino file to multiple .cpp/.h modules.

## 1.2 Firmware Layers

Application Layer  
Artisan protocol  
Dashboard  
  
Control Layer  
Roast State Machine  
Heater Controller  
Fan Controller  
PID Controller  
  
Hardware Layer  
MAX31856  
SSR  
PWM Fan  
WiFi  
Serial

## 1.3 Data Flow

Artisan  
↓  
processArtisan()  
↓  
heater.target / fan.level  
↓  
heaterControl()  
↓  
updatePID()  
↓  
heater.power (0-100%)  
↓  
applyHeaterOutput()  
↓  
SSR

# Chapter 2. Firmware Architecture

## setup()

Initializes GPIO, WiFi, MAX31856, WebServer and default states.

## loop()

Main scheduler. Calls communication, temperature, control and dashboard tasks.

## processArtisan()

Receives Artisan commands (READ, HEAT, FAN, CHARGE, DROP...).

## readTemperatures()

Reads ET and BT from MAX31856.

## checkFaults()

Updates fault status and protects heater.

## heaterControl()

Selects Manual or Auto mode.

## updatePID()

Calculates heater.power only. No GPIO access.

## applyHeaterOutput()

Converts heater.power into Window PWM for SSR.

## fanControl()

Outputs PWM to blower.

## handleJson()

Provides dashboard JSON.

## handleRoot()

Serves HTML dashboard.

## Architecture Rules

-   updatePID() must never control GPIO directly.
-   applyHeaterOutput() must never calculate PID.
-   heater.power is the only heater command.
-   Dashboard never modifies control algorithm.
-   Artisan remains the master roasting interface.

# Chapter 3. Source Organization

Current project is implemented in a single .ino file. Future versions will  
be split into modules without changing behaviour.

## Planned Directory Layout

  
src/  
main.ino  
config.h  
  
artisan.cpp / artisan.h  
heater.cpp / heater.h  
fan.cpp / fan.h  
pid.cpp / pid.h  
temperature.cpp / temperature.h  
dashboard.cpp / dashboard.h  
state.cpp / state.h  

## Module Responsibilities

Module

Responsibility

artisan

Serial protocol with Artisan only.

heater

State machine and heater control.

pid

P/PI/PID algorithm only.

temperature

MAX31856 acquisition and fault handling.

fan

PWM blower control.

dashboard

HTTP server and JSON API.

state

Roast states and transitions.

config

Pin definitions and constants.

## Development Workflow

1.  Refactor structure.
2.  Compile successfully.
3.  Verify Dashboard.
4.  Verify Artisan.
5.  Test without beans.
6.  Test with beans.
7.  Commit as new firmware version.

## End of Part 1

Next document:  
Part 2 - Data Structures.  
This chapter documents HeaterData, FanData, TempData and PIDData in detail,  
including ownership, lifecycle, read/write permissions and future extensions.

# Part 2  
Chapter 4. Data Structures

The firmware uses a small set of shared data structures. Each structure has a defined owner, writer and readers to minimize global variables and simplify future modularization.

## 4.1 Design Principles

-   Each subsystem owns one structure.
-   Only the owner writes to the structure.
-   Other modules read but should not modify it.
-   Prefer structures over scattered global variables.
-   Future modules should reuse these structures.

## TempData

Owner: Temperature module

Field

Purpose

Comment

ET

Environment temperature

BT

Bean temperature

faultET

ET sensor fault

faultBT

BT sensor fault

## HeaterData

Owner: Heater module

Field

Purpose

Comment

target

Target ET

request

Logical heater request

output

Actual SSR output

PID result.

power

Final heater power (%)

Only command to Window PWM.

mode

Manual/Auto

manualPower

Manual heater power

windowStart

PWM window start

windowSize

PWM window duration

## FanData

Owner: Fan module

Field

Purpose

Comment

level

Fan level

pwm

PWM duty

## PIDData

Owner: PID module

Field

Purpose

Comment

kp

P gain

ki

I gain

kd

D gain

error

Current error

lastError

Previous error

integral

Accumulated error

derivative

Error rate

pTerm

P contribution

iTerm

I contribution

dTerm

D contribution

output

Controller output

PID result.

lastUpdate

Last execution

period

Sample period

dt

Measured sample time

Seconds.

## Ownership Summary

Structure

Owner

Written By

Read By

TempData

Temperature

readTemperatures/checkFaults

PID, Dashboard, Artisan

HeaterData

Heater

heaterControl

Output, Dashboard

FanData

Fan

fanControl

Dashboard

PIDData

PID

updatePID

heaterControl, Dashboard

## Critical Design Decisions

-   heater.power is the only heater command.
-   updatePID() must never access GPIO.
-   Window PWM must never calculate PID.
-   Dashboard is read-only for diagnostics.
-   Future features should extend structures instead of adding globals.

## Future Extensions

Possible future fields: feedForwardPower, output limits, antiWindupEnabled, autoTuneState, ET2, ambient temperature, exhaust temperature.

## End of Part 2

Next: Part 3 - State Machine and Artisan Protocol.

# Part 3  
Chapter 5-6 : State Machine & Artisan Protocol

## Chapter 5 - Roast State Machine

The firmware is organized around a finite state machine. Every roasting action belongs to one state. This prevents conflicting behaviour and makes the firmware predictable.

State

Purpose

Heater

Fan

IDLE

Safe state after power-up or stop. Heater OFF. Fan OFF or minimum.

See description

Depends on state

READY

Machine connected and waiting. Heater OFF. Ready for preheat.

See description

Depends on state

PREHEAT

Heating to target ET before roasting.

See description

Depends on state

ROAST

Normal roasting. PID controls heater. Fan follows Artisan.

See description

Depends on state

COOLING

Heater forced OFF. Fan cools beans until COOL END.

See description

Depends on state

### State Transitions

-   ON -> READY
-   HEAT>0 in READY -> PREHEAT
-   CHARGE -> ROAST
-   DROP -> COOLING
-   COOL END -> READY
-   OFF -> IDLE
-   RESET -> READY

### State Design Rules

-   Only setState() changes roastState.
-   PID active only in AUTO mode.
-   Heater OFF immediately in IDLE and COOLING.
-   Dashboard reflects current state only.
-   Future features must integrate through the state machine.

## Chapter 6 - Artisan Protocol

ESP32 communicates with Artisan using Serial. Artisan is the master interface. ESP32 executes commands and returns measurements.

Command

Direction

Meaning

Firmware Action

READ

Artisan->ESP32

Request temperatures

Command\_READ()

HEAT;n

Artisan->ESP32

Target ET

heater.target

FAN;n

Artisan->ESP32

Fan level

fan.level

ON

Artisan->ESP32

Enable roast

READY

OFF

Artisan->ESP32

Disable

IDLE + heater off

CHARGE

Artisan->ESP32

Start roast

ROAST

DROP

Artisan->ESP32

Drop beans

COOLING

COOL END

Artisan->ESP32

Cooling finished

READY

RESET

Artisan->ESP32

Reset state

READY

CHAN

Artisan->ESP32

Channel config

Ignored

UNITS

Artisan->ESP32

Units

Ignored

### Protocol Rules

-   Never print debug text to Serial while Artisan is connected.
-   Only protocol responses are allowed on Serial.
-   Dashboard debugging must not interfere with Artisan.
-   Communication errors must never leave heater ON.

### Future Extensions

-   Additional Artisan commands.
-   Third temperature sensor.
-   Profile download/upload.
-   Alarm and event reporting.
-   Extended JSON diagnostics.

## End of Part 3

Next document: Part 4 - Temperature System and Heater Control.

# Part 4

## Chapter 7 - Temperature System

Temperature philosophy:  
\- ET is the primary controlled variable.  
\- BT is used to observe bean response.  
\- Sensor layout:  
Heater -> ET -> Perforated Plate -> Bean Bed -> BT  
\- Two MAX31856 in continuous mode.  
\- 50 Hz noise filter.  
\- Fault detection disables heater.  
\- ET feeds PID.  
\- BT is logged to Artisan and Dashboard.  
\- Third sensor intentionally postponed to reduce complexity.

### Temperature Flow

MAX31856 -> readTemperatures() -> TempData -> checkFaults() ->  
heaterControl() -> updatePID() -> Dashboard / Artisan

## Chapter 8 - Heater Control

Control pipeline:  
  
Artisan  
\-> heater.target  
\-> heaterControl()  
\-> updatePID()  
\-> heater.power (0-100%)  
\-> applyHeaterOutput()  
\-> Window PWM  
\-> SSR  
\-> Heater  
  
Manual Mode:  
manualPower -> heater.power -> Window PWM  
  
Auto Mode:  
PID -> heater.power -> Window PWM  

### Critical Design Rules

-   heater.power is the ONLY heater command.
-   updatePID() never accesses GPIO.
-   applyHeaterOutput() never performs PID calculations.
-   Dashboard is read-only for debugging.
-   Manual and Auto use the same output stage.
-   Heater OFF in IDLE, COOLING and sensor faults.

### Future Work

Part 5 will document:  
\- Window PWM  
\- P / PI / PID  
\- Anti-windup  
\- Derivative  
\- PID tuning  
\- Timing diagrams

# Part 5  
Chapter 9-10 : Window PWM & PID Design

# Chapter 9 - Window PWM

The heater is driven by an AC SSR. Instead of high-frequency PWM, the firmware uses time proportional control (Window PWM). Heater power is represented as a percentage of a fixed time window, currently 1000 ms.

## 9.1 Control Pipeline

heater.power (%)  
↓  
applyHeaterOutput()  
↓  
Window PWM  
↓  
SSR  
↓  
Heater

## 9.2 Example

Power

ON Time

OFF Time

20%

200 ms

800 ms

50%

500 ms

500 ms

80%

800 ms

200 ms

100%

1000 ms

0 ms

## 9.3 Design Rules

-   Window PWM only converts power into SSR timing.
-   It never performs PID calculations.
-   The window period is configurable (default 1000 ms).
-   Both Manual and Auto modes share the same output stage.

## 9.4 Advantages

-   Suitable for zero-cross SSRs.
-   Low electrical noise.
-   Simple to debug.
-   Power output is intuitive (0-100%).

# Chapter 10 - PID Design

The controller regulates Environment Temperature (ET). PID output is always expressed as heater.power (%). The hardware layer never knows whether the value came from Manual mode or PID.

## 10.1 Data Flow

Target ET  
↓  
Error = Target - ET  
↓  
P Term  
↓  
I Term  
↓  
D Term (future)  
↓  
Output Limit  
↓  
heater.power  
↓  
Window PWM

## 10.2 PID Variables

Variable

Purpose

Status

error

Target - ET

Implemented

dt

Measured sample period

Implemented

pTerm

Proportional contribution

Implemented

iTerm

Integral contribution

Implemented

dTerm

Derivative contribution

Reserved

output

Final controller output

Implemented

integral

Accumulated error

Implemented

derivative

Rate of change

Reserved

## 10.3 Development History

-   F08.01: heater.power introduced.
-   F08.02: Window PWM implemented.
-   F08.03: Proportional controller.
-   F08.04: PI controller, dt, pTerm, iTerm.
-   F08.05: Conditional Anti-Windup (in progress).
-   Future: Derivative term and PID tuning.

## 10.4 PID Rules

-   updatePID() is the only function allowed to calculate automatic heater.power.
-   heater.power is the only interface between control and hardware.
-   Dashboard displays PID values but never changes them.
-   Manual mode bypasses PID but still uses Window PWM.

## 10.5 Future Work

-   Complete Conditional Anti-Windup.
-   Reset integral on mode/state changes.
-   Implement derivative term.
-   Add Dashboard pages for P/I/D visualization.
-   Tune Kp, Ki and Kd using real roast data.

## End of Part 5

Next: Part 6 - Dashboard, Fault Management, Coding Rules, Development Workflow and Version History.

# Part 6

## Chapter 11 - Dashboard Design

-   Dashboard is for diagnostics only.
-   Display ET, BT, Target ET.
-   Display heater.power, SSR Output, Fan, State.
-   Future: P/I/D, error, dt.

## Chapter 12 - Fault Management

-   Monitor MAX31856 faults.
-   Disable heater on ET/BT faults.
-   Future watchdog and over-temperature protection.

## Chapter 13 - Coding Rules

-   Refactor first.
-   Compile every revision.
-   updatePID() only calculates.
-   applyHeaterOutput() only drives SSR.
-   heater.power is the only heater command.
-   Dashboard is read-only.

## Chapter 14 - Development Workflow

-   Design
-   Refactor
-   Compile
-   Dashboard
-   Artisan
-   No-bean test
-   Bean test
-   Document
-   Version

## Appendix D - Firmware Roadmap

-   F08: Finish PI/PID.
-   F09: PID tuning and validation.
-   F10: Modular firmware and advanced control.

## Chapter 15 - Version History

Version

Summary

F07

Dashboard, Artisan, ET/BT

F07.10

Struct refactor

F08.01

heater.power

F08.02

Window PWM

F08.03

P

F08.04

PI

F08.05

Anti-Windup in progress

## Appendix A - ESP32 Pins

GPIO25 SSR  
GPIO26 Fan PWM  
GPIO4 BT CS  
GPIO15 ET CS  
GPIO18 SCK  
GPIO19 MISO  
GPIO23 MOSI

## Appendix B - JSON API

/json returns ET, BT, target, state, fan, heater.power, request, output, RSSI, uptime.

## Appendix C - Artisan Commands

READ, HEAT;n, FAN;n, ON, OFF, CHARGE, DROP, COOL END, RESET, CHAN, UNITS

# Firmware Development History

## F01 - Project Initialization

-   Init ESP32 project.
-   Test Arduino IDE.
-   Test upload firmware.

## F02 - WiFi Foundation

-   Test WiFi.
-   Static IP.
-   Init WebServer.

## F03 - Web Dashboard

-   First dashboard HTML.
-   JSON API.
-   AJAX auto refresh.

## F04 - Temperature System

-   Read MAX31856.
-   Read ET.
-   Read BT.
-   Show temp to dashboard.

# F05 - Artisan Communication

## F05\_01

-   ESP32 commuicate to Artisan.
-   READ command.
-   Artisan read ET/BT.

## F05\_02

-   Add protocol Artisan.
-   ON/OFF.
-   CHARGE.

## F05\_03

-   DROP.
-   RESET.
-   COOL END.

## F05\_04

-   Add HEAT slider.
-   Add FAN slider.

## F05\_05

-   Command Parser.
-   Serial error fix.

# F06 - Heater & Fan

## F06\_01

-   SSR control.
-   Heater control.

## F06\_02

-   PWM HP fan.

## F06\_03

-   Fan slider working.

## F06\_04

-   Heater Target.
-   Heater Request.

## F06\_05

-   State READY.
-   PREHEAT.

## F06\_06

-   State ROAST.
-   COOLING.

# F07 - Dashboard & Firmware ổn định

## F07\_01

-   Update Dashboard.
-   Show State.

## F07\_02

-   SSR Output.
-   Heater Request.

## F07\_03

-   Fan Level.

## F07\_04

-   WiFi RSSI.

## F07\_05

-   Uptime.

## F07\_06

-   Update JSON.

## F07\_07

-   Dashboard bug fix.

## F07\_08

-   Fault Detection.
-   MAX31856 Fault.

## F07\_09

Milestone lớn.

Update:

-   Dashboard.
-   Artisan.
-   Heater.
-   Fan.
-   Fault.

Firmware working.

# F07\_10 - Firmware Refactor

Big Milestone before PID.

## F07\_10\_1

-   Refactor loop().
-   Split Scheduler.

## F07\_10\_2

-   TempData.
-   ET.
-   BT.
-   faultET.
-   faultBT.

## F07\_10\_3

-   HeaterData.
-   heater.target
-   heater.request
-   heater.output

## F07\_10\_4

-   heater.power.
-   HeaterData.

## F07\_10\_5

-   FanData.

## F07\_10\_6

-   RoastState.
-   enum RoastState.

## Kết quả F07\_10

Firmware change:

global variables to struct-based architecture

Base for PID.

# F08 - PID

## F08\_01

-   heater.power.
-   Show heater.power on Dashboard.

## F08\_02\_A

-   Window PWM.

## F08\_02\_B

-   Manual Power.

## F08\_02\_C

-   PWM Window timing.

## F08\_02\_D

-   Show power to Dashboard.
-   LED test Window PWM.

## F08\_03\_01

-   HeaterMode.
-   HEATER\_MANUAL.
-   HEATER\_AUTO.

## F08\_03\_02

-   P Controller.
-   error.

## F08\_03\_03

-   PIDData.

## F08\_03\_04

-   pTerm.

## F08\_03\_05

-   Output Limit.

## F08\_03\_06

-   heater.power = pid.output.

## F08\_03\_07

**P Controller.**

## F08\_04\_01

-   dt.

## F08\_04\_02

-   derivative.

## F08\_04\_03

-   integral.

## F08\_04\_04

-   Clamp integral.

## F08\_04\_05

-   output = pTerm
-   iTerm

## F08\_04\_06

-   pid.pTerm.
-   pid.iTerm.
-   pid.dTerm.

Đưa toàn bộ vào PIDData.

## F08\_05\_01

-   predictedIntegral.
-   predictedOutput.

Chuẩn bị Anti-Windup.

## F08\_05\_02

-   Conditional Anti-Windup.

# Milestone Summary

### Milestone 1

F05

✅ Artisan Communication

### Milestone 2

F07\_09

✅ Dashboard

✅ Heater

✅ Fan

✅ Fault

### Milestone 3

F07\_10

✅ Refactor

✅ Struct Architecture

### Milestone 4

F08\_02

✅ Window PWM

### Milestone 5

F08\_03

✅ P Controller

### Milestone 6

F08\_04

✅ PI Foundation

### Milestone 7

F08\_05

🚧 Anti-Windup

# Hardware Design Document

## Hardware Overview

ESP32, 2x MAX31856, SSR, HP blower PWM, K thermocouples, heater, WiFi dashboard.

## ESP32 Pin Assignment

GPIO25 SSR

GPIO26 Fan PWM

GPIO4 BT CS

GPIO15 ET CS

GPIO18 SCK

GPIO19 MISO

GPIO23 MOSI

## Temperature Sensors

ET probe after heater.

BT probe in bean bed.

MAX31856 continuous mode.

## Control Outputs

SSR uses Window PWM.

Fan uses PWM.

## Safety

PE grounding

Sensor fault detection

Heater OFF on faults

Future watchdog and thermal limits.

# Roasting Theory & Tuning Guide

## Roasting Philosophy

Stable ET is the primary control objective. BT is the bean response.

## Control Strategy

Artisan sets ET target.

PID calculates heater.power.

Fan is controlled independently.

## Roast Phases

Drying

Maillard

First Crack

Development

Drop

## Tuning Guide

Adjust Kp first.

Then Ki.

Add D only if needed.

Validate with real beans.

## Future Experiments

Anti-windup

Feed-forward

Different batch sizes

Different airflow maps

Profile comparison.

# Note

## F08\_05\_03 – PI Controller & Integral Behavior (Design Note)

Trong quá trình phát triển F08\_05\_03, đã kiểm tra hoạt động của PI Controller và hiểu rõ sự khác nhau giữa Integral và Power.

Ban đầu có suy nghĩ rằng chỉ cần giá trị Power là đủ để điều khiển Heater, còn Integral dường như không cần thiết. Tuy nhiên sau khi phân tích và thử nghiệm, xác định được vai trò của từng thành phần như sau.

Luồng điều khiển hiện tại

Target ET

│

▼

Error = Target - ET

│

▼

PI Controller

│

├── P Term

└── I Term

│

▼

pid.output

│

▼

heater.power (0~100%)

│

▼

Window PWM

│

▼

SSR

│

▼

Heater

1\. Heater Power là gì?

heater.power (hay pid.output) là lệnh điều khiển cuối cùng gửi tới Heater.

Ví dụ:

Power = 30%

với Window PWM = 1000 ms sẽ tương ứng:

Heater ON khoảng 300 ms

Heater OFF khoảng 700 ms

Đây là giá trị thực sự điều khiển SSR.

Dashboard hiển thị Power để biết bộ điều khiển hiện đang yêu cầu Heater bao nhiêu phần trăm công suất.

2\. Integral là gì?

pid.integral không điều khiển Heater trực tiếp.

Integral chỉ là bộ nhớ của bộ PI.

Nó lưu lại sai số trong quá khứ.

Nói đơn giản:

"Hệ thống đã thiếu nhiệt bao lâu rồi?"

Nếu ET luôn thấp hơn Target trong một thời gian dài thì Integral sẽ tăng dần.

Nếu ET cao hơn Target thì Integral sẽ giảm dần.

Integral chỉ dùng để tạo ra:

I Term = Ki × Integral

sau đó:

Output = P Term + I Term

Cuối cùng mới tạo thành:

heater.power

3\. Vì sao cần Integral?

Giả sử:

ET = 34.5°C

Target = 35°C

Error chỉ còn:

0.5°C

Nếu chỉ dùng P Controller thì Power sẽ rất nhỏ.

Heater yếu đi.

ET có thể dừng luôn ở:

34.6°C

không bao giờ đạt đúng 35°C.

Integral giải quyết việc này.

Vì trước đó hệ thống đã thiếu nhiệt trong thời gian dài nên Integral vẫn còn lớn.

Ví dụ:

P Term = 5%

I Term = 25%

thì:

Power = 30%

Heater vẫn đủ mạnh để đưa ET lên đúng Target.

4\. Ví dụ trong máy rang

Giai đoạn Preheat

ET = 100

Target = 200

Power:

100%

Integral:

0

10

20

40

60

...

Gần đạt Target

ET = 198

Target = 200

P Term chỉ còn:

5%

Nhưng Integral đã tích lũy từ trước:

I Term = 35%

Do đó:

Power = 40%

Máy vẫn tiếp tục giữ nhiệt.

5\. Ý nghĩa của Dashboard

Power chỉ cho biết:

Heater hiện đang chạy bao nhiêu %.

Integral cho biết:

Bộ PI đang "ghi nhớ" bao nhiêu sai số trong quá khứ.

Hai giá trị này hoàn toàn khác nhau.

Ví dụ:

Power = 40%

không cho biết Power đó được tạo ra bởi:

P = 40%

I = 0%

hay

P = 5%

I = 35%

Hai trường hợp trên cho hành vi PID hoàn toàn khác nhau.

6\. Bài học rút ra từ F08\_05\_03

Trong quá trình thử nghiệm đã thử áp dụng Conditional Anti-Windup (freeze integral).

Kết quả:

Heater Power vẫn hoạt động bình thường.

Nhưng Integral bị "đóng băng", không giảm khi Target giảm.

Thuật toán trở nên khó kiểm chứng.

Sau khi bỏ cơ chế Freeze:

Integral = Integral + Error × dt

thì:

Integral tăng đúng khi ET < Target.

Integral giảm đúng khi ET > Target.

PI hoạt động đúng như mong muốn.

Đồng thời giới hạn Integral:

0 ≤ Integral ≤ 100

để tránh tích lũy âm không cần thiết đối với hệ thống Heater chỉ có công suất từ 0~100%.

7\. Kết luận

Power là giá trị điều khiển cuối cùng gửi tới SSR.

Integral là bộ nhớ của bộ PI, phản ánh sai số tích lũy trong quá khứ.

Integral không điều khiển Heater trực tiếp mà chỉ tạo ra I Term, sau đó kết hợp với P Term để tính ra Power.

Hiểu đúng sự khác nhau giữa Integral và Power là nền tảng quan trọng trước khi tiếp tục phát triển PID đầy đủ (P + I + D) ở các phiên bản firmware tiếp theo.

# 2026.09.10 - Development Update

This section records the developments made after the earlier F08.05 PID documentation, including Artisan diagnostics, the one-screen operating workflow, the heater/fan control strategy, and recent real-bean roast validation.

## 16. Artisan PID Diagnostic Charts

### 16.1 Purpose

The project added additional Artisan channels so the PID controller can be observed directly during a roast without needing the web dashboard.

The objective is to see not only ET/BT, but also the internal control behaviour:

- PID SV (target ET)
- PID Error
- I Term
- P Term
- %Heater Power
- Fan

These values make it possible to distinguish:

- what temperature the PID is trying to reach,
- how far ET is from the target,
- how much of the heater command comes from P,
- how much comes from I,
- the final heater power sent to the Window PWM,
- and how airflow is being adjusted during the roast.

### 16.2 Artisan Device Assignment

The additional Artisan channels were assigned through Device Assignment using the ArduinoTC4 devices.

Current logical assignments developed during testing:

| Artisan value | Purpose |
|---|---|
| PID SV | PID target / set value |
| PID Error | Target ET - actual ET |
| I Term | Integral contribution |
| P Term | Proportional contribution |
| Heater / %Heater Power | Final heater power |
| Fan | Current fan level |

The exact display colour is configurable in Artisan. The important requirement is that the six channels are visually distinguishable.

### 16.3 %Heater Power

`%Heater Power` was added to the roast graph.

This is especially useful because it shows the actual output of the automatic heater controller:

```text
PID
 ↓
P Term + I Term
 ↓
PID Output
 ↓
heater.power (%)
 ↓
Window PWM
 ↓
SSR
 ↓
Heater
```

The graph therefore allows the PID response to be evaluated against ET/BT in the same Artisan window.

### 16.4 One-Screen Operating Principle

During development, the web dashboard was useful for checking internal values.

After the PID diagnostic channels were added to Artisan, the normal roasting workflow was simplified:

```text
Artisan = primary operating screen
Dashboard = development / diagnostic tool
```

For normal roasting, there is no need to keep the dashboard open beside Artisan.

The dashboard should remain in the firmware for debugging until the control system is considered stable. It can be reduced or removed later after the corresponding diagnostics are no longer required.

---

# 17. Current Heater and Fan Control Strategy

## 17.1 Heater

The heater is now operated automatically by the PI/PID controller.

Normal roasting:

```text
Artisan target ET
      ↓
PID controller
      ↓
heater.power (%)
      ↓
Window PWM
      ↓
SSR
      ↓
Heater
```

The operator should not manually adjust heater power during a normal AUTO roast unless deliberately performing a controlled development test.

`heater.power` remains the single interface between the control algorithm and the heater output stage.

## 17.2 Fan

Fan control remains manual during the current development stage.

The operator watches the bean movement/fluidization and gradually adjusts the fan:

```text
Observe bean movement
        ↓
Adjust Fan
        ↓
Observe again
        ↓
Reduce/increase gradually
```

This is intentional.

The correct fan level depends strongly on:

- batch weight,
- bean size/density,
- roast phase,
- bean movement,
- and the actual airflow behaviour of the machine.

The current objective is therefore to collect good roast profiles first instead of forcing automatic fan control too early.

## 17.3 Future Automatic Profile Control

Once stable roast profiles have been identified, the next development stage can use the recorded profiles as references for automatic operation.

The intended direction is:

```text
Stable manual fan profiles
        ↓
Save successful roast profiles
        ↓
Compare repeated roasts
        ↓
Create fan/time or fan/phase map
        ↓
Automatic profile execution
```

The heater is already automatically controlled by PID. The future profile system should therefore primarily add a controlled fan trajectory and/or profile phase management rather than replacing the existing heater PID architecture.

---

# 18. Roast Event Workflow Simplification

The roast workflow was simplified after practical testing.

The `FC END` event was found unnecessary for the current operating method.

Current preferred workflow:

```text
CHARGE
   ↓
DRY END
   ↓
FC START
   ↓
DROP
   ↓
COOL END
```

The operator identifies the beginning of First Crack with `FC START`, then continues the development phase and presses `DROP` when the roast is complete.

The `FC END` button may therefore be hidden/disabled from the normal interface while the underlying configuration can be retained if needed.

This also reduces the number of event buttons that need to be operated during a noisy fluid-bed roast, where hearing the exact end of First Crack is difficult.

---

# 19. Roast Validation - 2026-08-23 and Subsequent Tests

The first real validation series used the same green-bean lot while varying batch size and roast control.

The main variables under observation were:

- batch weight,
- target ET,
- FC time,
- DROP time,
- development time,
- fan level,
- heater response,
- weight loss,
- and visual colour uniformity.

## 19.1 Batch #1 - 250 g

Recorded profile:

- Green bean: same lot used for the following tests
- Batch: 250 g
- DE: approximately 4:46
- FC: 8:52
- DROP: 11:04
- FC BT: approximately 213.6°C
- DROP BT: approximately 217.5°C
- Development: approximately 2:12
- Development ratio: approximately 19.9%

Observation:

The roast was not sufficiently uniform. The main cause was identified as roast operation rather than a fundamental machine problem: the heat setting was not ideal and the available thermal input was somewhat weak for the 250 g load.

The result became a reference point for improving heat input and airflow management.

## 19.2 Batch #2 - 250 g

Changes:

- Same green-bean lot
- Batch: 250 g
- Target ET: 233°C
- Higher heat than Batch #1
- Similar fan strategy

Recorded profile:

- DE: approximately 4:06
- FC: 7:28
- DROP: 11:20
- FC BT: approximately 217.8°C
- DROP BT: approximately 214.7°C
- Development: approximately 3:52
- Development ratio: approximately 34.1%
- Weight loss: 216 / 250 g = approximately 13.6%

The increased heat shortened the time to FC compared with Batch #1, but the roast was still being evaluated for colour uniformity and development.

## 19.3 Batch #3 - 168 g

The batch size was reduced substantially.

Recorded profile:

- Batch: 168 g
- FC: approximately 6:44
- DROP: approximately 9:18
- DE: approximately 3:32
- FC → DROP: approximately 2:34
- Development ratio: approximately 27.6%
- DROP BT: approximately 214°C

The smaller load reached the roast milestones considerably faster than the 250 g batches.

Fan requirements were also lower than for the 250 g batch because the smaller bean bed requires less airflow to maintain fluidization.

## 19.4 Batch #4 - 168 g

Batch #4 continued the 168 g test and was intentionally allowed to continue slightly longer to improve the roast result.

Recorded weight:

- Green: 168 g
- Roasted: 145 g
- Weight loss: 23 g
- Weight loss percentage:

```text
WL = (168 - 145) / 168 × 100
   = 13.69%
```

The roast was considered closer to the desired result than the earlier tests.

Visual inspection showed a relatively good overall colour, although some bean-to-bean variation remained.

## 19.5 Batch #5 - 165 g

Recorded weight:

- Green: 165 g
- Roasted: 142 g
- Weight loss:

```text
WL = (165 - 142) / 165 × 100
   = 13.94%
```

Recorded roast profile:

- DE: approximately 3:14
- FC: approximately 7:10
- DROP: approximately 11:10
- FC BT: approximately 214.5°C
- DROP BT: approximately 216.9°C
- Development: approximately 3:56
- Development ratio: approximately 35.8%

Visual result:

The roast appeared darker than the earlier 175 g test and noticeably more uniform in colour.

The operator's assessment was that this was a good improvement in colour consistency.

---

# 20. Roast Weight Loss Reference

Weight loss is now being used as an additional objective indicator when comparing roast batches.

Formula:

```text
WL (%) = (Green Weight - Roasted Weight)
         / Green Weight × 100
```

Examples from recent tests:

| Batch | Green | Roasted | WL |
|---|---:|---:|---:|
| #2 | 250 g | 216 g | 13.60% |
| #4 | 168 g | 145 g | 13.69% |
| #5 | 165 g | 142 g | 13.94% |

WL should not be interpreted alone as proof of roast level. It is a supporting measurement to be considered together with:

- BT at DROP,
- roast time,
- FC timing,
- development time,
- colour,
- and eventually cup results.

---

# 21. Batch Size and Airflow Observations

The real-roast tests confirmed an important characteristic of the fluid-bed design:

### Larger batch

250 g requires stronger airflow because the bean bed is heavier and presents greater resistance to fluidization.

A fan level around the 30-35% region was observed as appropriate during the Kenya/250 g development tests, subject to actual bean movement.

### Smaller batch

168-175 g requires less airflow.

The fan can therefore be reduced progressively while maintaining stable bean movement.

The current operating principle is:

```text
Increase batch weight
        → generally increase required airflow

Decrease batch weight
        → generally decrease required airflow
```

However, fan level should be determined from actual bean movement rather than from batch weight alone.

---

# 22. Heat and Fan Strategy for Colour Uniformity

The recent tests suggest that colour uniformity is affected by both thermal input and airflow.

Important observations:

1. Insufficient heat on a large batch can prolong the roast and make it harder to obtain a consistent result.
2. Increasing heat for the 250 g batch moved FC earlier.
3. Excessive airflow is undesirable because it increases fan noise and can make First Crack difficult to hear.
4. Too little airflow risks poor fluidization and uneven bean exposure.
5. Smaller batches naturally require less airflow.
6. The goal is not maximum airflow; the goal is stable, complete fluidization with the minimum practical airflow.

The practical tuning method currently used is therefore:

```text
Set enough fan to fluidize all beans
        ↓
Use automatic heater PID for ET
        ↓
Watch BT response and bean movement
        ↓
Gradually reduce fan when possible
        ↓
Observe colour uniformity
        ↓
Record successful profile
```

---

# 23. First Crack Detection Constraint

The machine has sufficient blower power to fluidize the target batch sizes.

The main drawback is noise.

The blower/cyclone system is loud enough that First Crack can be difficult to hear reliably.

Therefore, the roast workflow should not depend exclusively on auditory FC detection.

Current practical method:

- monitor Artisan graph,
- monitor BT/ET,
- visually observe bean colour,
- use `FC START` when the event can be confidently identified,
- use `DROP` as the final roast event.

Future work may investigate a physical or electronic acoustic solution for FC detection, but this is separate from the core PID control system.

---

# 24. Current Operating Model

The project has now reached a useful separation between automatic thermal control and manual airflow control.

```text
                 ARTISAN
                    │
          ┌─────────┴─────────┐
          │                   │
       ET Target           Fan Level
          │                   │
          ▼                   ▼
      PID Controller       Fan PWM
          │                   │
          ▼                   ▼
   heater.power (%)        Blower
          │
          ▼
     Window PWM
          │
          ▼
         SSR
          │
          ▼
        Heater
```

During roasting:

- **Heater:** automatic PID.
- **Fan:** manual, based on bean movement.
- **Artisan:** primary operating screen.
- **Dashboard:** development/diagnostic tool.
- **PID diagnostics:** displayed directly in Artisan.
- **Roast events:** CHARGE → DRY END → FC START → DROP → COOL END.

This is the current baseline for future development.

---

# 25. Next Development Stage

The next stage should not immediately add more control complexity.

Priority should be:

1. Repeat successful roast profiles.
2. Compare colour uniformity.
3. Record green/roasted weight.
4. Record FC and DROP timing.
5. Record fan trajectory.
6. Record heater power trajectory.
7. Identify one or more stable profiles.
8. Only then design automatic fan/profile execution.

The intended future architecture is:

```text
Stable Roast Profile
        │
        ├── ET Target / PID behaviour
        │
        └── Fan Profile
                 ↓
          Automatic Profile Run
```

The existing PID → `heater.power` → Window PWM → SSR architecture should remain unchanged.

---

# 26. Documentation Rule for Future Roast Tests

For each useful roast, record at minimum:

```text
Date:
Bean:
Green weight:
Roasted weight:
WL %:
Target ET:
Charge:
Dry End:
FC Start:
DROP:
FC BT:
DROP BT:
Development time:
Development %:
Fan trajectory:
Heater power trajectory:
Visual colour:
Roast assessment:
```

A successful profile should be saved as a candidate reference before changing multiple variables.

This will make it possible to distinguish machine behaviour from operator changes and eventually build a reliable automatic fan/profile system.



# 27. Load profile, Auto roarsting

**Chuẩn bị**
1. Cân đúng **200 g** hạt xanh (ví dụ)
2. **Load profile** tham chiếu: Playback Aid = bật; Playback Events = **by time**, chọn **Air** và **Burner**; Ramp = tắt; Lookahead = 0; Align = **CHARGE**; Playback DROP = tắt.

**Làm nóng máy**

3. Đặt **Air = 30 %** trước, sau đó **Burner (SV) = 215**, rồi nhấn **ON**.
4. Nhấn **START**.

**Rang**

5. Khi **ET khoảng 145 °C**, đổ hạt vào. Artisan tự đánh dấu CHARGE và bắt đầu Playback.
6. **Dry End**: Artisan tự đánh dấu khi BT đạt ngưỡng. Nếu không tự đánh dấu thì bấm tay.
7. **FC Start**: bấm theo **quy tắc cố định** (ví dụ tiếng nổ thứ 3).
8. **DROP**: bấm tay, dựa trên màu hạt và thời gian phát triển (tham chiếu khoảng 1:40 sau FC).
9. **Cool End**: bấm tay khi hạt đã nguội.

**Sau khi rang**

10. Cân hạt ra và **nhập khối lượng vào Artisan** (Roast Properties).
11. Lưu file theo quy ước tên: `Ngày_Tên hạt_khối lượng_WL%.alog`.
12. **Vệ sinh bộ gom vỏ lụa.**

## 3. Lưu ý an toàn khi rang tự động

- **Luôn đứng cạnh máy** suốt mẻ. Playback chỉ tự động hóa thao tác chỉnh nhiệt và quạt, không thay được người giám sát.
- Nếu thấy bất thường (khói nhiều, mùi khét, hạt không sôi), tắt Playback hoặc tắt heater ngay, không chờ hết profile.