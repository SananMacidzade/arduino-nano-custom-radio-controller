# V5 firmware and protocol

The `main` baseline retains the original V5 sketch; this development branch changes buzzer scheduling, packet-size validation and local arming safety without changing its wire format. It targets Arduino Nano with RF24, Wire, SPI, Adafruit GFX and Adafruit SSD1306.

## Command packet (packed, 12 bytes)

| Field | Type |
|---|---|
| throttle, yaw, pitch, roll | int16_t each |
| flags | uint8_t |
| pktCount | uint16_t |
| checksum | uint8_t |

Flags: bit 0 armed, 1 autopilot, 2 sport, 3 stabilize, 4 autoland. Axes map to -500 through +500 with deadband 18. Arm with throttle below -400 and yaw below -400 for 2 s; disarm with throttle below -400 and yaw above +400 for 2 s. A new arm hold is accepted only after releasing the gesture with a safe link: successful ACK and valid telemetry no older than 500 ms, IMU OK and no critical-battery/RF-failsafe flag and no blocking receiver error (LOW_BAT remains a warning). Link/telemetry loss clears the arm request and gesture state. These are local commands, not receiver confirmation. The receiver must independently require disarm then rearm after a failsafe.

## ACK telemetry packet (packed, 17 bytes)

Magic 0xA5, version 5, status flags, error code (four uint8_t); roll, pitch, yaw in tenths of degrees (three int16_t); battery millivolts, IMU error count and receiver packet count (three uint16_t); XOR checksum (uint8_t). Freshness threshold: 1500 ms. XOR is not cryptographic integrity protection. The RF hardware also uses 16-bit CRC.

Development configuration: pipe DRN01, channel 76 (2476 MHz), 250 kbps, maximum PA unchanged, auto ACK, CRC16 and dynamic payloads. Both development endpoints must be updated together. Main/archive channel 108 (2508 MHz) remains historical only. Channel center alone is not regulatory certification; verify module variant, antenna, output power and local requirements. ACK payload length must be exactly 17 bytes before the magic/version/XOR checks.

## Menu logic

Button 1 long press cycles three pages. Button 2 long press cycles PID parameter on PID page, or axis outside it. Short presses of buttons 1/2 decrease/increase a selected local gain. Changes are not in the transmitted packet and are not saved to EEPROM. Default roll/pitch gains: 1.20, 0.040, 0.180; yaw: 2.00, 0.020, 0.100.

## Scheduling and feedback

Command interval target 10 ms; display interval 150 ms; link statistic window 500 ms. `tone()` generates the waveform through an AVR timer interrupt; the bounded sequencer advances one stage per service without waiting. Boot, arm, disarm and UI patterns retain their frequencies/durations. Safety patterns preempt UI patterns; lower-priority UI sounds are dropped, and equal priority replaces. Timer2 use on the Nano must be checked against any added PWM/timer libraries. Synchronous RF retries and OLED I2C transfers still prevent guaranteed periods. The RF percentage is successful ACK writes divided by send attempts. The displayed dBm number is a linear mapping from percentage (-95 to -45), not measured RSSI. The radio is initialized once during setup in V5; no retry/reinitialization path is present.
