# Development RF safety review

Branch: `development/rf-safety-review`. No merge, flash, flight or physical bench test is implied. Main/archive firmware, images, CAD and schematics remain unchanged.

## Coordinated radio migration

| Endpoint | Branch configuration |
|---|---|
| This Nano transmitter | Channel 76 / 2476 MHz, DRN01, 250 kbps, CRC16, ACK payloads |
| Mini Quadcopter receiver | Matching development channel 76 and V5 12-byte commands / 17-byte telemetry |
| RC Aircraft TX/RX | Their own coordinated channel-76 / PLN01 pair; a different packet format, not interchangeable with this DRN01 transmitter |

Flash neither side for operation with an old channel-108 peer. Program the pair with receiver motor power disconnected, verify radio settings and packet sizes, then start with disarmed low throttle. The RF24 module permits channel 108, but its 2508 MHz center is outside the usual 2400–2483.5 MHz ISM allocation. Channel 76 places the center inside that range, without certifying the physical module, antenna, power or local authorization. The existing PA setting has not been raised or retuned; inspect the fitted module and applicable limits before transmitting.

## Implemented software changes

- Named channel constant; static assertions retain the wire sizes.
- ACK payload length must be exactly 17 bytes before reading/validating the frame.
- `tone()` / `noTone()` replace software waveform loops. A fixed-storage sequencer schedules sound and silence by elapsed time. Lower-priority UI sounds cannot interrupt arm/disarm warnings. No buzzer `delay()` or busy wait remains.
- Local arming needs ACK and valid telemetry within 500 ms, IMU OK and no critical-battery/RF-failsafe flag and no blocking receiver error (LOW_BAT remains a warning). Display telemetry freshness remains 1500 ms and does not relax the safety timeout.
- Losing that safety condition immediately clears the local arm request and hold timer. Releasing the arm gesture and holding it for a new full two seconds is required after recovery. Receiver-side disarm/rearm remains independent and authoritative.
- Alert and safety elapsed-time checks tolerate the 32-bit millisecond rollover.

## ADC / PID / physical mapping findings

There is no local battery ADC channel or documented battery divider in this transmitter. The battery value is received in millivolts from the drone. Its gain/offset must be calibrated at the receiver against an actual meter; no calibration measurement was invented here. Joystick ADC endpoints, deadband, axis signs and control-pin mappings are retained pending measured centers/endpoints. Nano A6/A7 remain analog switch inputs.

The local PID menu still edits only transmitter RAM. Gains, their limits and axes are unchanged; no gain-update protocol was added. IMU mounting orientation and motor mixing belong to the receiver and require props-off verification. The local ARM indication is a request, not confirmation that motors are armed.

## Software checks and limitations

`tests/safety_test.cpp` includes the same two headers used by the sketch, testing boot/link recovery with a continuously held gesture, a fresh complete arm hold, immediate disarm on unsafe link, explicit disarm hold, millisecond rollover, buzzer silence/end states, pattern priority and delayed servicing. Example with a native C++ compiler:

```text
g++ -std=c++11 -Wall -Wextra -pedantic tests/safety_test.cpp -o safety_test
./safety_test
```

Build target: `arduino:avr:nano:cpu=atmega328` with RF24, Adafruit GFX, Adafruit SSD1306 and Adafruit BusIO. Old Nano bootloader selection changes upload behavior, not this hardware validation requirement. Build/test results are to be recorded after execution; no physical tests have been executed by this review.

Audio scheduling removes a known long blocking path; it does not guarantee a fixed 100 Hz command period. RF24 writes/retries and OLED I2C transfers still block for bounded library/hardware time. The radio is still initialized once, with no automatic reinitialization after startup failure.

## Required physical tests (pending)

1. Remove all propellers and disconnect motor power. Confirm both radios' channel, data rate, addresses, power rails and common ground; record module/antenna variant and applicable transmit limits.
2. With no receiver, attempt the arm gesture: no local arm request. With valid telemetry, release then hold two seconds. Verify actual receiver arming separately, at low throttle.
3. Interrupt RF for over 500 ms while armed, including while the arm gesture is held. Restore RF while continuing that gesture: neither receiver nor local command may auto-arm. Release the gesture, send disarmed low throttle and repeat the full arm hold.
4. Repeat link loss with missing/invalid telemetry, critical battery and IMU error. Verify receiver shutdown with a logic analyzer or motor power disconnected, including receiver reboot and transmitter reboot.
5. Exercise all switch/menu/PID/arm/disarm sounds while recording command timing and ACK/telemetry counts. Confirm passive buzzer frequency and no Timer2 conflicts or OLED/RF regressions.
6. Measure joystick centers/endpoints and record readings without changing axis signs blindly. Compare telemetry battery voltage to a calibrated meter at several voltages with motors disconnected, then verify sag behavior under controlled load.
7. Log test duration, packet counts, firmware commits and observed outcomes. Range, flight stability and the historical 96% ACK result have not been remeasured on this branch.

## Build verification (2026-12-08)

Local Arduino CLI 1.6.0 builds were attempted with AVR core 1.8.8 and ESP32 core 3.3.12. The installed target compilers could not start on Windows (`Illegal System DLL Relocation`), before source compilation. This is an environment failure, not a successful compile. The branch includes `.github/workflows/firmware-safety.yml` to run the actual C++ safety tests and pinned Arduino target builds on Linux; its run status must be checked before flashing. No upload or physical test was performed.

Native C++ regression execution was also attempted using Zig 0.13.0. Its Windows runtime-library/cache subprocesses failed in this execution environment (`Unexpected`), so these tests are **not recorded as passed**. The committed test sources are ready for the Linux workflow. `git diff --check` passed. Physical tests remain pending.

Technical references: [Nordic nRF24L01+ product specification](https://devzone.nordicsemi.com/cfs-file/__key/communityserver-discussions-components-files/4/nRF24L01P_5F00_PS_5F00_v1.0.pdf) (channel center formula), [Espressif Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html) (calibrated millivolt API), and [Arduino CLI action](https://github.com/arduino/setup-arduino-cli).

## Nano SRAM and runtime validation

The SSD1306 library allocates a 1024-byte framebuffer dynamically for the 128x64 display. The compiler static-RAM summary excludes this allocation and cannot prove runtime memory safety. Alerts and note-pattern constants are stored in AVR flash; only the current pattern and bounded alert buffer use SRAM. The unused Serial initialization is removed so its UART buffers can be discarded by the linker. These changes reduce static storage without changing controls or sound timing.

After flashing with motor power disconnected, confirm `display.begin()` succeeds, exercise every display page and sound repeatedly, and measure minimum free SRAM/high-water stack under combined radio, OLED and buzzer activity. Heap/stack margin and timer behavior remain unverified physically; a successful CI compile is not that measurement. OLED allocation failure must keep RF/safety logic working.

## Confirmed Linux software validation

The [final GitHub Actions run](https://github.com/SananMacidzade/arduino-nano-custom-radio-controller/actions/runs/47918028021) passed on source commit `8401063e5f7162ff76880432bba656a9409e5f3a`:

- Actual C++ arming, receiver-health, buzzer priority/timing and rollover regression tests passed with `g++ -std=c++11 -Wall -Wextra -Werror -pedantic`.
- Nano (`arduino:avr:nano:cpu=atmega328`), AVR core 1.8.8, Arduino CLI 1.6.0 and pinned libraries in the workflow: compilation passed.
- Flash: 24714 / 30720 bytes. Static SRAM: 626 / 2048 bytes, reduced from the initial development build's 973 bytes.
- The SSD1306 framebuffer allocates another 1024 bytes at runtime. Approximately 398 bytes remain before heap bookkeeping, further allocations and stack; this is a compile-based budget, not a measured minimum. Physical stack/heap high-water and prolonged OLED/RF/audio stress tests remain required.

Successful Linux verification supersedes the local Windows execution failures for software checks only. No physical RF timing, range, sound, ADC, motor or flight result is claimed.
