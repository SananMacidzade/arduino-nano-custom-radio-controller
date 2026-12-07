# Test evidence and verification plan

## Historical development

- Earlier paired drone and transmitter tests reported throttle response and telemetry. Roll/pitch/yaw response and stable hover were not confirmed.
- A paired-system ACK success rate of at least 96% was reported after drone receiver supply changes. Conditions and sample count are unknown; this is not a transmitter-only range measurement.
- Fragile wire connections were identified and repaired in an earlier transmitter development stage. Wiring repairs and improvements to the RF power supply resolved the previous communication problems. Communication is operational.
- V5.1 offered little perceived improvement in the drone test; later V6 introduced OLED/buzzer problems according to the development discussion. V5 remains the reference baseline.

## Supplied photos (4 December 2026)

- [Powered front panel](../images/01_controller_front_powered.webp): earlier UI layout visible, exact firmware revision not established.
- [PID menu](../images/08_pid_roll_menu.jpg): roll defaults displayed (1.200, 0.040, 0.180). No receiver-side gain change demonstrated.
- [Telemetry page](../images/09_no_telemetry_closeup.webp): NO DRONE TEL, RF 0%, TelRX 0, Bad 0. This photo was taken without an active connection. It documents the no-data interface state, not a current communication fault.
- [Fault screen](../images/10_nrf_init_failure_closeup.webp): DISARM, NRF FAIL, NRF INIT FAIL. This photo was taken without an active connection and is retained as diagnostic-screen documentation, not evidence of a current fault. The displayed -95 dBm is a derived number, not an RF measurement.
- [Internal wiring](../images/04_internal_electronics.jpg): assembled electronics and enclosure, not proof of continuity or verified power rails.

## Planned bench verification

Disconnect drone motors and remove propellers before combined testing. Check wiring continuity and power rails first, verify radio initialization, then log actual command values, ACK statistics and telemetry freshness. Check the display and buzzer, button mapping, arming/disarming, timeout and recovery behavior. Record conditions, duration and repeatability. No new physical hardware test has been performed. Build attempts and their outcomes are recorded in the RF safety review.

## Development branch verification

Historical communication and 96% ACK reports above do not validate this branch. New safety changes require the [RF safety bench plan](rf-safety-review.md). Automated host tests exercise the actual buzzer sequencer and gesture guard, including interrupted arming and millis rollover; they do not test radio hardware, Timer2 waveform or real motor shutdown.
