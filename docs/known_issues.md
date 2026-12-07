# Known issues

## Resolved communication problem

The previous communication problems were resolved by repairing wiring and improving the RF power supply. Communication is operational. Existing `NRF INIT FAIL` and `NO DRONE TEL` photos were taken without an active connection; they document diagnostic states and are not current faults.

## Remaining limitations

| Issue | Evidence / next action |
|---|---|
| Startup recovery | V5 does not reinitialize the radio after a startup failure. This firmware limitation is separate from the resolved hardware communication problem. |
| Arming interlocks | Development code gates local arming on fresh ACK/telemetry and resets the gesture on link loss. Receiver-side disarm/rearm and physical timeout tests remain required. The display shows a local request, not receiver confirmation. |
| Timing validation | Audio busy waits removed on development branch; verify tone/Timer2 behavior and command intervals during alerts. RF retries and OLED transfers remain synchronous. |
| PID editing | Local RAM values only; no gain packet and no persistent storage. |
| Link indicator | dBm is derived from ACK success, not RSSI. Rename or replace the metric. |
| Joystick calibration | Fixed ADC endpoints and deadband; no learned center or per-axis calibration. |
| Mode flags | Names do not demonstrate aircraft-side functionality. Verify the matching receiver. |
| Additional controls | Extra buttons, LEDs and knobs are visible but their functions are not established in V5. |
| RF migration | Development TX/RX use channel 76 (2476 MHz). Main/archive retain channel 108. Mismatched endpoints do not communicate; verify module/power/local authorization and interference before testing. |
| Power | Final power and charging topology not confirmed. |

The development branch contains software safety changes that still require physical verification; main/archive retain the historical source. See [review](rf-safety-review.md).
