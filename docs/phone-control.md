# Phone RC controls

The ESP32 serves an arrow-pad remote at `http://192.168.4.1` on its own Wi-Fi network. Hold forward or reverse to drive; add left/right with another finger or keyboard arrow to steer. Release all controls to stop. No app, router, or internet connection is needed.

The owner reported all motors working after the serial retest and the instruction to raise duty from 25% to 50% on 2026-12-07. This new combined drive mode has local build, state-test, and browser verification; the owner subsequently reports phone connection/control use, but full physical validation is incomplete. On 2026-12-10 rapid direction changes were reported to cut out the RC board while ESP32 stays connected, even after changing ESP32 power to USB with the raw-cell 3V3 wire removed. See the [bench record](bench-record.md#2026-12-10-rapid-direction-changes-cut-out-the-rc-board).

## Flash and connect

1. Disconnect the RC battery. Open `firmware/gpio_bench` in VS Code and run **ESP-IDF: Build, Flash and Start a Monitor on Your Device**, using UART as before.
2. Confirm **RC CAR REMOTE READY** and the new `DIRECT POWER: selected duty immediately | no ramp or fixed reversal delay` banner. Serial Monitor prints the `JG-21264R-XXXX` Wi-Fi name, password, and `http://192.168.4.1`.
3. Join that network on the phone. Choose to stay connected if it warns that there is no internet. Open the HTTP address in a browser and use one remote tab.
4. Keep wheels/motor shafts clear for the first combined-mode test. Confirm the page says **Stopped**, then connect the original RC single cell.
5. Hold Forward, then add Left or Right with a second finger to steer. Release the turn to continue straight, or release all controls to stop. The center **Stop** button also stops all motors. Power starts at 50%, adjustable to 25/50/75/100%.

Keep the ESP32 powered through computer USB for now. The only alternative supply reported is a raw nominal 3.7 V cell, which may reach 4.2 V fully charged; it must not feed a 3V3 pin. Portable use needs a suitable regulated supply, such as a 5 V USB power bank or battery-to-5 V converter feeding USB. The exact development-board battery-input support is unconfirmed. ESP32 GND and motor board B− remain common. Remove RC power before USB power and before changing wiring.

## Controls and wheel setup

| Control | Outputs |
| --- | --- |
| Up / Forward | Both sides forward |
| Down / Reverse | Both sides reverse |
| Left or Forward + Left | M2 forward; M1 LOW |
| Right or Forward + Right | M1 forward; M2 LOW |
| Reverse + Left | M2 reverse; M1 LOW |
| Reverse + Right | M1 reverse; M2 LOW |
| Release all / Stop / Space | All eight control inputs LOW |

Two fingers or multiple keyboard arrows can be held together. Each release removes only that input: releasing Left while Forward remains held returns to straight travel. Left/Right alone retain their existing turn behavior. Forward + Reverse requests stop; Left + Right cancels steering (straight if Forward/Reverse is held, otherwise stopped). Stop, Space, pointer cancellation and page loss clear all held inputs. Enter holds a focused direction button until released. Leaving the page, hiding its tab, or losing window focus while driving sends a stop request.

The owner requested this temporary two-motor setup on 2026-12-10:

| Motor | Assigned side | Forward input | GPIO A/B |
| --- | --- | --- | --- |
| M1 | Left | A | 10 / 9 |
| M2 | Right | A | 46 / 3 |
| M3 | Unused (LOW) | A | 8 / 18 |
| M4 | Unused (LOW) | A | 17 / 16 |

These are software assignments, not measured wheel positions/directions. After assembly, open **Wheel setup** and choose each motor's side and forward input A/B. M3/M4 remain LOW unless explicitly re-enabled here. At least one motor must remain on each side. Applying setup stops the car first. Setup is held in RAM and returns to the defaults above after an ESP32 restart; the page states this explicitly.

Turning uses separate left/right drive groups. The actual chassis turning method is not yet established. This mode pauses the inside wheels instead of counter-rotating them. LOW is the requested input state; physical coast versus active braking remains uncharacterized.

## Build selection

The existing ignored `sdkconfig` selects:

```text
# CONFIG_GPIO_BENCH_STOP_ONLY is not set
CONFIG_GPIO_BENCH_FOUR_MOTOR_PWM=y
CONFIG_GPIO_BENCH_PHONE_CONTROL=y
CONFIG_GPIO_BENCH_CAR_CONTROL=y
CONFIG_GPIO_BENCH_PWM_HZ=1000
```

For a fresh checkout, use `idf.py menuconfig` → **JG-21264R bench test** to enable four-motor PWM, Wi-Fi phone controls, and **RC car arrow controls: hold to drive multiple motors**. Keep stop-only disabled. Fresh defaults still select the older standalone meter test; choose the intended mode explicitly. Serial input in car mode is a stop path: any non-newline character requests stop.

Disable car controls to return to the previous single-motor phone bench, or also disable phone controls for [serial retesting](four-motor-pwm.md#serial-retest-2026-12-07). Stop-only still overrides all other selections.

## Runtime behavior

The browser refreshes a held drive command about 100 ms after each response. The output task stops when the latest accepted drive command expires after 350 ms. Status polling cannot keep a motor running. Wi-Fi departure also requests stop. After timeout, a stop/release is required before another drive command is allowed. The browser cancels its held action on errors and reconnects without resuming it.

Commands carry increasing sequence numbers. An older packet cannot replace a newer stop. Incoming commands older than 200 ms are rejected; the single-slot queue keeps only the latest admitted command. At the owner's request, there is no fixed forward/reverse pause. Starts, power changes and reversals request the selected duty immediately, with no ramp. On reversal, the old input is requested LOW before the opposite input is enabled by the output task. The output task disables inactive lanes before enabling new lanes; opposite inputs are never deliberately driven together. Releasing the last held input requests zero immediately; releasing one of several held inputs recomputes the remaining command. Stop clears them all. There is no scheduled reversal that can run after the controls are released.

Live phase status is STOPPED or RUNNING. The selected 25/50/75/100% duty is requested in the accepting state transition, including starts, turns and reversals. Stop requests zero on the next output-task iteration. Duty-only changes keep active PWM channels enabled; lanes being turned off are stopped before any new lane is started. For each motor, only its A or B input may be driven; both are never requested HIGH together. PWM remains 1,000 Hz, 10-bit, using the existing soldered GPIO map and 1 kΩ/10 kΩ interfaces.

These are software deadlines, not measured physical cutoff or electrical dead-time guarantees. Simultaneous motor current, driver heating, supply sag, reset/strapping behavior on GPIO3/46, radio latency/range, and chassis steering still need physical tests. The cause of the earlier intermittent M2 behavior was not identified by the later general success report.

## 2026-12-10 cutoff investigation and mitigation

The owner confirms ESP32 USB power with the battery wire removed from 3V3. The HW-107 charging USB is unplugged. The corrected measurements are about 3.7 V at HW-107 B+/B− and about 1 V at OUT+/OUT− during cutoff; only the protected output falls, and it recovers automatically. The earlier claim that B+/B− also fell to 1 V was retracted.

The owner reports the 50% comparison with full stopping remains stable. The described trigger is 100% power held for a few seconds, then immediate release/opposite direction, in both directions. Motor-current surges tripping output protection are a working explanation; no current/trip threshold or defective component has been measured. The owner first requested a ramp-only test, then requested removing the ramp too. Current firmware has neither ramping nor a fixed reversal pause. This does not establish a repair or increase the module's current rating. If cutoff recurs, stop the test and investigate the protected supply's load capability rather than bypassing it. Current-limit and battery-discharge ratings still need to match the motor load. See the [bench record](bench-record.md#2026-12-10-rapid-direction-changes-cut-out-the-rc-board).

## Implementation and verification

- `main/car_state.c/.h`: pure C parser, side/direction mapping, sequence handling, drive lease, immediate selected-duty output planning.
- `main/car_control.c`: ESP-IDF SoftAP/HTTP service and the sole LEDC output task. Console and HTTP handling never apply GPIO/LEDC changes directly.
- `main/web/car.html`: embedded touch/keyboard arrow pad, power buttons, status, and wheel setup.
- `tests/test_car_state.c` and `tests/test_car_drive_response.c`: mixing/duties, stop/lease behavior, immediate starts/power changes/reversals in both directions, release and reconfiguration, phase status and parser boundaries.

The AP accepts one station. It reuses the generated 16-character password stored in NVS; Serial Monitor prints it at startup. A per-boot token is required for commands. The HTTP service supplies no-store/frame-blocking headers and does not enable cross-origin command access. Actual device passwords are not recorded in this repository.

`GET /api/status` returns direction, motion phase, requested duty, latest admitted/processed sequence numbers, release-block state, wheel mapping and the boot token. `POST /api/drive` requires `X-Control-Token` and a bounded plain-text body: `sequence,F|B|L|R|H|J|S,duty` (H/J mean reverse left/right), or `sequence,C,0,LA,RA,XA,XA` for setup. Setup pairs mean side L/R/X followed by forward input A/B. An HTTP accepted response means queued; status carries the processed sequence.

Host check, from repository root:

```bash
cc -std=c11 -Wall -Wextra -Werror -pedantic -Ifirmware/gpio_bench/main firmware/gpio_bench/main/car_state.c firmware/gpio_bench/tests/test_car_state.c -o /tmp/jg-car-state-test
/tmp/jg-car-state-test
cc -std=c11 -Wall -Wextra -Werror -pedantic -Ifirmware/gpio_bench/main firmware/gpio_bench/main/car_state.c firmware/gpio_bench/tests/test_car_drive_response.c -o /tmp/jg-car-drive-response-test
/tmp/jg-car-drive-response-test
```

Browser verification uses the real page against localhost HTTP backed by the compiled C state. It covers simultaneous two-finger and keyboard holds, independent release, forward/reverse turns, unused motor outputs, Stop/Space, pointer release outside a button, wheel configuration, command loss, status loss/recovery, and 320/390 CSS-pixel layouts. The harness simulates transport; it does not run the ESP-IDF HTTP handlers, Wi-Fi, GPIOs or motors. Physical phone/car testing remains a separate step.

Official references: [ESP-IDF HTTP server](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32s3/api-reference/protocols/esp_http_server.html), [SoftAP example](https://github.com/espressif/esp-idf/blob/v6.0.2/examples/wifi/getting_started/softAP/main/softap_example_main.c).


Latest immediate-power checkpoint (2026-12-10): ESP-IDF build and five host suites passed; car state and response suites also passed ASan/UBSan. Playwright checked the actual page with mocked HTTP responses for combined keyboard steering/releases, direct RUNNING status, no ramp wording and mobile layout. The earlier real-C/two-finger browser evidence above predates ramp removal. No new flash or physical cutoff result is claimed.
