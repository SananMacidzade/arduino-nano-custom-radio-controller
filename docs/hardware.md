# Hardware and electrical connections

## V5 signal mapping

| Nano pin | Signal |
|---|---|
| A0 | Yaw |
| A1 | Throttle |
| A2 | Roll |
| A3 | Pitch |
| A4 | OLED SDA |
| A5 | OLED SCL |
| A6 | Autopilot analog input |
| A7 | Sport analog input |
| D3 | AutoLand, active low |
| D4 | Buzzer output |
| D5 | Button 1, active low |
| D6 | Button 2, active low |
| D7 | Stabilize, active low |
| D9 | RF CE |
| D10 | RF CSN |
| D11 | SPI MOSI |
| D12 | SPI MISO |
| D13 | SPI SCK |

The analog switch inputs use ADC threshold 512; the earlier design notes describe switching between supply and ground. The digital buttons and switches use internal pull-ups. The drawing shows a signal-level reconstruction and typical switch symbols, not a verified physical circuit.

## Power and physical hardware

The photos show a battery, power electronics, external antenna, two joysticks, four toggle switches, six tactile buttons, two rotary knobs, three LEDs, a slide switch and an enclosure. The antenna is visible but the exact RF module variant and regulator are not verified. The nRF24L01 requires a regulated 3.3 V supply; do not connect its VCC to 5 V. Verify power rail, logic compatibility, common ground and regulator current capability. Exact battery capacity, topology, charging circuit, USB-C-shaped port function, resistor values, and LED wiring are not established from photos. The buzzer type/return and physical assignment of extra panel controls are unknown. Do not infer the transmitter regulator from the drone's HT7333 supply.

The [schematic PNG](../hardware/transmitter_schematic.png) and [SVG](../hardware/transmitter_schematic.svg) retain the verified V5 pin assignments and mark supply uncertainties. Verify every connection on the real unit before power-up. The schematic is not a fabrication drawing.

## CAD files

Two user-supplied native SolidWorks part files are stored without content modification. The filenames are normalized. The parts have not been opened in SolidWorks; their dimensions and role in the final enclosure are unverified.

## Development ADC and buzzer review

The transmitter has no defined battery-voltage ADC input or documented battery divider. Its battery display comes from validated drone telemetry; do not apply the drone ADC calibration to the Nano. Joystick ADC endpoints remain 0..1023 with deadband 18; measure each physical center and endpoint before introducing calibration constants. A6/A7 are analog-only switch inputs. No pin, axis sign or electrical schematic has been changed. Development audio uses `tone()` on D4 (Timer2 on ATmega328P); verify buzzer type, return wiring and interactions with any future Timer2/PWM users.
