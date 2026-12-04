# V5 firmware and protocol

The active sketch is a byte-for-byte copy of `kumanda_v5_ack_telemetry_full.ino`. It targets Arduino Nano with RF24, Wire, SPI, Adafruit GFX and Adafruit SSD1306.

## Command packet (packed, 12 bytes)

| Field | Type |
|---|---|
| throttle, yaw, pitch, roll | int16_t each |
| flags | uint8_t |
| pktCount | uint16_t |
| checksum | uint8_t |

Flags: bit 0 armed, 1 autopilot, 2 sport, 3 stabilize, 4 autoland. Axes map to -500 through +500 with deadband 18. Arm with throttle below -400 and yaw below -400 for 2 s; disarm with throttle below -400 and yaw above +400 for 2 s. These are local commands, not receiver confirmation.

## ACK telemetry packet (packed, 17 bytes)

Magic 0xA5, version 5, status flags, error code (four uint8_t); roll, pitch, yaw in tenths of degrees (three int16_t); battery millivolts, IMU error count and receiver packet count (three uint16_t); XOR checksum (uint8_t). Freshness threshold: 1500 ms. XOR is not cryptographic integrity protection. The RF hardware also uses 16-bit CRC.

Legacy configuration: pipe DRN01, channel 108, 250 kbps, maximum PA, auto ACK and dynamic payloads. Channel 108 corresponds to 2508 MHz; check locally authorized frequencies and change both endpoints before on-air use. This historical configuration is retained for source fidelity.

## Menu logic

Button 1 long press cycles three pages. Button 2 long press cycles PID parameter on PID page, or axis outside it. Short presses of buttons 1/2 decrease/increase a selected local gain. Changes are not in the transmitted packet and are not saved to EEPROM. Default roll/pitch gains: 1.20, 0.040, 0.180; yaw: 2.00, 0.020, 0.100.

## Scheduling and feedback

Command interval target 10 ms; display interval 150 ms; link statistic window 500 ms. Blocking buzzer and other operations prevent guaranteed periods. The RF percentage is successful ACK writes divided by send attempts. The displayed dBm number is a linear mapping from percentage (-95 to -45), not measured RSSI. The radio is initialized once during setup in V5; no retry/reinitialization path is present.
