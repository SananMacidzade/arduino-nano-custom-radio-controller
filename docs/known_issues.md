# Known issues

| Issue | Evidence / next action |
|---|---|
| NRF initialization failure | Current supplied images show NRF INIT FAIL. Inspect radio supply, continuity and SPI wiring. V5 does not reinitialize after startup failure. |
| Local arming independent of radio state | A stick gesture can set the local armed flag even without a link. Add verified interlocks in a future revision; do not treat the display as receiver confirmation. |
| Blocking buzzer | Software waveform loops and delays suspend normal loop work. Move audio to non-blocking scheduling in a future revision. |
| PID editing | Local RAM values only; no gain packet and no persistent storage. |
| Link indicator | dBm is derived from ACK success, not RSSI. Rename or replace the metric. |
| Joystick calibration | Fixed ADC endpoints and deadband; no learned center or per-axis calibration. |
| Mode flags | Names do not demonstrate aircraft-side functionality. Verify the matching receiver. |
| Additional controls | Extra buttons, LEDs and knobs are visible but their functions are not established in V5. |
| RF configuration | Historical channel 108 maps to 2508 MHz. Verify local frequency authorization before transmitting. |
| Power | Final power and charging topology not confirmed. |

The repository preserves the source rather than introducing untested fixes.
