# Arduino Nano Custom Radio Controller

An experimental handheld radio controller for a small ESP32-S3 quadcopter. The project combines a custom enclosure, analog joystick inputs, a 2.4 GHz radio interface, OLED feedback and embedded firmware.

![Assembled controller](images/01_controller_front_powered.webp)

## Project Overview

This controller was developed as a companion to my [ESP32 Mini Quadcopter Control System](https://github.com/SananMacidzade/esp32-mini-quadcopter-control-system). Instead of using a commercial transmitter, I assembled the electronics, designed the physical control layout and developed a custom command and feedback interface.

## Project Status

**Experimental prototype â€” assembled, firmware developed, bench testing ongoing.** The OLED interface and its menus are visible in the project photos. Earlier tests reported working throttle and telemetry on the paired system. Communication is operational after wiring repairs and improvements to the RF power supply. The `NRF INIT FAIL` and `NO DRONE TEL` photos were taken without an active connection and do not represent current faults. Stable flight is not demonstrated.

## Development RF Safety Review

The `development/rf-safety-review` branch contains unvalidated safety changes; `main` remains the historical baseline. Both this transmitter and the Mini Quadcopter development receiver now use channel **76 (2476 MHz)** at 250 kbps. Update the pair together with motors disconnected. The fixed-wing RC Aircraft uses a separate packet format and its own matching TX/RX; sharing a channel does not make those firmwares compatible.

Buzzer patterns now use a non-blocking timer-driven `tone()` sequencer. Local arming requires recent ACKs and valid telemetry, a healthy IMU flag, no critical-battery/RF-failsafe flag and no blocking receiver error (LOW_BAT remains a warning), gesture release and a new two-second arm gesture. Link/telemetry loss after 500 ms clears the local arm request. Receiver-side interlocks remain authoritative. No physical validation of this branch is claimed. See [review and bench plan](docs/rf-safety-review.md).

## Project Objective

Build a handheld interface that reads four primary control axes, sends structured command packets, receives diagnostic telemetry and displays system state. The project also explores enclosure design, wiring reliability and fault reporting.

## System Architecture

```mermaid
flowchart LR
    A[Joysticks and mode switches] --> B[Arduino Nano]
    C[Menu buttons] --> B
    B --> D[Command mapping and packet encoder]
    D --> E[nRF24L01 transmitter]
    E -->|Control packet| F[Companion drone receiver]
    F -->|ACK telemetry| E
    E --> G[Telemetry validation]
    G --> B
    B --> H[SSD1306 OLED]
    B --> I[Buzzer]
    B --> J[Local PID menu]
```

The drone receiver is a separate project. The local PID menu does not send gain updates to the drone in V5.

## Technical Specifications

| Parameter | V5 design |
|---|---|
| MCU | Arduino Nano |
| Primary inputs | Four analog joystick axes |
| Control value range | -500 to +500; deadband 18 |
| Radio | nRF24L01 family, external antenna on prototype |
| RF data rate | 250 kbps |
| Protocol | Custom packed control packet and ACK payload telemetry |
| Packet size | 12 bytes control / 17 bytes telemetry |
| Command schedule | 10 ms target interval (not measured) |
| OLED | SSD1306, 128 x 64, I2C |
| Display refresh | 150 ms target interval |
| RF metric | ACK success percentage, not calibrated RSSI |
| Audio | Non-blocking `tone()` / `noTone()` patterns on the development branch |
| Enclosure | Custom black panel enclosure |

## Hardware Components

| Component | Role |
|---|---|
| Arduino Nano | Reads inputs, sends commands and manages interface |
| Two dual-axis joystick assemblies | Four primary control axes |
| nRF24L01 radio module | Command and ACK payload link |
| SSD1306 OLED | Main, telemetry and PID screens |
| Toggle switches, tactile buttons | Mode selection and menu navigation |
| Buzzer | Audible feedback |
| Two rotary potentiometers and three colored LEDs | Visible hardware; V5 assignments not confirmed |
| Internal battery and power electronics | Visible in enclosure; final supply topology not verified |
| Perfboard and wiring | Prototype interconnection |

Four toggle switches, six tactile buttons, a slide switch and two rotary knobs are visible on the panel. V5 defines four mode inputs and two menu buttons. The remaining physical controls and LEDs are not assigned functions in this baseline.

## Electrical Schematic

![Transmitter signal schematic](hardware/transmitter_schematic.png)

[SVG version](hardware/transmitter_schematic.svg) Â· [Pin mapping and power notes](docs/hardware.md)

The drawing reconstructs known signal connections from V5. It is not a complete as-built power schematic. Battery wiring, charger, regulator, buzzer return and unused panel controls require physical verification.

## Mechanical Design

The controller has a custom front panel with joystick openings, display access and additional control positions. The open-enclosure photo shows the internal packaging and hand-wired assemblies. Two native SolidWorks files are supplied: [Part1](hardware/cad/part1_1.SLDPRT) and [aviation logo laser cut](hardware/cad/aviation_logo_laser_cut.SLDPRT). Their geometry has not been opened or verified in SolidWorks; no exact dimensions or manufacturing process are claimed.

![Internal electronics](images/04_internal_electronics.jpg)

## Software Architecture and Control Algorithms

The Arduino sketch uses a main loop for analog input mapping, mode flags, arming gestures, RF scheduling, telemetry validation, buzzer alerts and OLED updates. It scans the display address during startup and attempts radio operation even if the display fails. The development branch changes scheduling and arming safety while preserving the packed V5 wire format, axis mapping and local PID defaults. The historical source remains on `main`.

The joystick mapping converts 10-bit ADC values to signed commands. A deadband reduces small movements around the center. A packed packet contains throttle, yaw, pitch, roll, mode flags, a packet counter and an XOR checksum. ACK telemetry is checked for the expected magic byte, version and checksum before display. See [firmware details](docs/software.md).

## Operating Modes and Features

| Function | Implementation / evidence |
|---|---|
| Arm / disarm | Two-second stick gestures implemented; local state is not proof of receiver arming |
| Main screen | Implemented; status and fault screens photographed |
| Telemetry screen | Implemented; no-data state photographed; earlier link operation reported |
| PID menu | Implemented locally; gain adjustment is not transmitted |
| Autopilot, Sport, Stabilize, AutoLand | Command flags implemented; aircraft-side behavior depends on receiver firmware |
| RF fault alerts | Initialization failure, weak/lost link messages implemented; failure screen photographed |
| Buzzer alerts | Implemented in V5; later V6 regression reported |

## Engineering Challenges and Solutions

- OLED reliability: address scanning, initialization before the radio, flash-resident strings and a display-failure fallback were implemented.
- Intermittent radio connection: earlier development identified fragile wires breaking near solder joints. Wiring was repaired during that development stage. Subsequent wiring repairs and RF power-supply improvements resolved the communication problem; communication is now operational.
- Telemetry visibility: separate main, telemetry and PID pages make it easier to distinguish a missing link from a display problem.
- Timing and memory: the project uses compact packets and a small display interface. The development branch removes audio busy waits. Synchronous RF retries and display transfers still prevent a guaranteed fixed command period.
- Version management: V5 is the preferred baseline; later experiments are archived because improvements were not consistently verified.

## Testing and Results

The latest photos show the interface powered, the PID roll page (P=1.200, I=0.040, D=0.180), a no-telemetry page and an explicit `NRF INIT FAIL` screen. These are evidence of the UI and diagnostic reporting, not a current communication fault or a successful RF test. The `NRF INIT FAIL` and `NO DRONE TEL` screens were photographed without an active connection. Communication subsequently worked after wiring repairs and RF power-supply improvements. Earlier paired-system tests reported working throttle and ACK telemetry, but no verified range or stable hover. See [test record](docs/testing.md).

| Local PID interface | Diagnostic screen photographed without an active connection |
|---|---|
| ![PID menu](images/08_pid_roll_menu.jpg) | ![RF fault](images/10_nrf_init_failure_closeup.webp) |

## Project Gallery

| Prototype view | Prototype view |
|---|---|
| ![Front oblique](images/02_controller_front_oblique.jpg) | ![Top oblique](images/03_controller_top_oblique.jpg) |
| ![RF fault front](images/05_rf_fault_front_view.jpg) | ![Alternate RF fault](images/06_rf_fault_alternate_view.jpg) |
| ![Telemetry front](images/07_telemetry_page_front_view.jpg) | ![Telemetry close-up](images/09_no_telemetry_closeup.webp) |

[Photo index](docs/photos.md)

## Current Limitations

- The previous communication problem has been resolved through wiring repairs and RF power-supply improvements. Existing disconnected-state photos are retained as interface documentation.
- The displayed dBm number is an estimate mapped from ACK success, not a real RSSI measurement.
- V5 PID edits stay in RAM on the transmitter; there is no gain-update packet or persistent storage.
- Audio is non-blocking on this branch; synchronous RF/display work remains. There is no verified fixed-rate transmission or range test.
- Receiver-side failsafe, arming and mode behavior require physical validation. Both endpoints must run the development channel-76 configuration; archive/main firmware still uses channel 108.
- The exact power circuit and some front-panel control assignments are not confirmed.

[Known issues and next steps](docs/known_issues.md)

## Future Improvements

Record repeatable bench tests of the repaired RF connection, validate the new audio scheduling and safety interlocks, add deliberate radio reinitialization, calibrate individual joystick endpoints, improve cable strain relief, and document the complete power circuit. A future receiver-compatible PID update protocol could enable remote tuning; it is not implemented here.

## Repository Structure

```text
README.md
.gitignore
firmware/transmitter/transmitter.ino
hardware/
  transmitter_schematic.png
  transmitter_schematic.svg
  cad/
docs/
images/
archive/
```

## Setup and Usage

1. Open [transmitter.ino](firmware/transmitter/transmitter.ino) in Arduino IDE. Select the correct Arduino Nano board and processor for the hardware.
2. Install RF24, Adafruit GFX and Adafruit SSD1306 (and library dependencies). SPI and Wire are provided by the Arduino platform.
3. Verify the wiring using the [hardware notes](docs/hardware.md). Confirm the radio's regulated 3.3 V supply and module compatibility before applying power.
4. Update both development endpoints to channel 76 (2476 MHz), matching address, data rate and packet format. Verify local radio requirements, module variant, power and interference before on-air tests. Archive/main source is unchanged.
5. Keep the companion drone unpowered or disconnect its motors for bench testing. Start with the transmitter disarmed. Test input values, display pages and error indications. Do not use the prototype for flight until both sides pass independent safety and link checks.

This branch preserves development evidence and the V5 wire format. Historical test reports do not validate these safety changes. No new physical hardware test or CAD verification has been performed. Build results and required bench checks are recorded in [the review](docs/rf-safety-review.md).
