# Phone RC controls

The ESP32 serves an arrow-pad remote at `http://192.168.4.1` on its own Wi-Fi network. Hold an arrow to drive and release it to stop. No app, router, or internet connection is needed.

The owner reported all motors working after the serial retest and the instruction to raise duty from 25% to 50% on 2026-12-07. This new combined drive mode has local build, state-test, and browser verification; it has not yet been flashed or tested with a physical phone/car.

## Flash and connect

1. Disconnect the RC battery. Open `firmware/gpio_bench` in VS Code and run **ESP-IDF: Build, Flash and Start a Monitor on Your Device**, using UART as before.
2. Confirm **RC CAR REMOTE READY**. Serial Monitor prints the `JG-21264R-XXXX` Wi-Fi name, password, and `http://192.168.4.1`.
3. Join that network on the phone. Choose to stay connected if it warns that there is no internet. Open the HTTP address in a browser and use one remote tab.
4. Keep wheels/motor shafts clear for the first combined-mode test. Confirm the page says **Stopped**, then connect the original RC single cell.
5. Hold an arrow. Release to stop. The center **Stop** button also stops all motors. Power starts at 50%, adjustable to 25/50/75/100%.

Keep the ESP32 powered through computer USB for now. The only alternative supply reported is a raw nominal 3.7 V cell, which may reach 4.2 V fully charged; it must not feed a 3V3 pin. Portable use needs a suitable regulated supply, such as a 5 V USB power bank or battery-to-5 V converter feeding USB. The exact development-board battery-input support is unconfirmed. ESP32 GND and motor board B− remain common. Remove RC power before USB power and before changing wiring.

## Controls and provisional wheel setup

| Control | Outputs |
| --- | --- |
| Up / Forward | Both sides forward |
| Down / Reverse | Both sides reverse |
| Left | Right side forward; left side LOW |
| Right | Left side forward; right side LOW |
| Release / Stop / Space | All eight control inputs LOW |

Keyboard arrow keys work while held. Enter holds a focused direction button until released. Leaving the page, hiding its tab, or losing window focus while driving sends a stop request.

The car is disassembled. At the owner's request, the initial wheel assignments are provisional:

| Motor | Assigned side | Forward input | GPIO A/B |
| --- | --- | --- | --- |
| M1 | Left | A | 10 / 9 |
| M2 | Right | A | 46 / 3 |
| M3 | Left | A | 8 / 18 |
| M4 | Right | A | 17 / 16 |

These are software assignments, not measured wheel positions/directions. After assembly, open **Wheel setup** and choose each motor's side and forward input A/B. Unused motors can be disabled. At least one motor must remain on each side. Applying setup stops the car first. Setup is held in RAM and returns to the defaults above after an ESP32 restart; the page states this explicitly.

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

Commands carry increasing sequence numbers. An older packet cannot replace a newer stop. Incoming commands older than 200 ms are rejected; the single-slot queue keeps only the latest admitted command. A direction change requests all inputs LOW for a 50 ms software interval before applying the new direction. For each motor, only its A or B input may be driven; both are never requested HIGH together. PWM is 1,000 Hz, 10-bit, using the existing soldered GPIO map and 1 kΩ/10 kΩ interfaces.

These are software deadlines, not measured physical cutoff or electrical dead-time guarantees. Simultaneous motor current, driver heating, supply sag, reset/strapping behavior on GPIO3/46, radio latency/range, and chassis steering still need physical tests. The cause of the earlier intermittent M2 behavior was not identified by the later general success report.

## Implementation and verification

- `main/car_state.c/.h`: pure C command parser, side/direction mapping, sequence handling, drive lease, timeout-release interlock, and direction-change delay.
- `main/car_control.c`: ESP-IDF SoftAP/HTTP service and the sole LEDC output task. Console and HTTP handling never apply GPIO/LEDC changes directly.
- `main/web/car.html`: embedded touch/keyboard arrow pad, power buttons, status, and wheel setup.
- `tests/test_car_state.c`: all four drive directions/duties, exclusive motor inputs, timeout/release, heartbeat refresh, ordered stop, direction delay, configuration and parser boundaries.

The AP accepts one station. It reuses the generated 16-character password stored in NVS; Serial Monitor prints it at startup. A per-boot token is required for commands. The HTTP service supplies no-store/frame-blocking headers and does not enable cross-origin command access. Actual device passwords are not recorded in this repository.

`GET /api/status` returns direction, applied duty, latest admitted/processed sequence numbers, release-block state, wheel mapping and the boot token. `POST /api/drive` requires `X-Control-Token` and a bounded plain-text body: `sequence,F|B|L|R|S,duty`, or `sequence,C,0,LA,RA,LA,RA` for setup. Setup pairs mean side L/R/X followed by forward input A/B. An HTTP accepted response means queued; status carries the processed sequence.

Host check, from repository root:

```bash
cc -std=c11 -Wall -Wextra -Werror -pedantic -Ifirmware/gpio_bench/main firmware/gpio_bench/main/car_state.c firmware/gpio_bench/tests/test_car_state.c -o /tmp/jg-car-state-test
/tmp/jg-car-state-test
```

Browser verification uses the real page against localhost HTTP backed by the compiled C state. It covers touch/keyboard hold/release, turns/reverse, Stop/Space, pointer release outside a button, wheel configuration, command loss, status loss/recovery, and 320/390 CSS-pixel layouts. The harness simulates transport; it does not run the ESP-IDF HTTP handlers, Wi-Fi, GPIOs or motors. Physical phone/car testing remains a separate step.

Official references: [ESP-IDF HTTP server](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32s3/api-reference/protocols/esp_http_server.html), [SoftAP example](https://github.com/espressif/esp-idf/blob/v6.0.2/examples/wifi/getting_started/softAP/main/softap_example_main.c).
