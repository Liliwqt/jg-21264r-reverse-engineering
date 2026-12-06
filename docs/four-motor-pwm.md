# Four-motor PWM bench

The latest local selection is the [RC arrow remote](phone-control.md). This guide documents the retained single-motor PWM bench and serial retest. Disable `CONFIG_GPIO_BENCH_CAR_CONTROL` for bench mode; also disable phone control for serial motion commands. Stop-only must be off.

On 2026-12-07 the owner supplied the serial retest banner, reported beeping at 25% duty, and then reported all working after instructions to select 50%. This is a general owner report, without separate new readings for every channel/direction or the cause of the intermittent M2 issue. The bench now initializes at 50%; 25% remains selectable.

## Soldered GPIO map

| Motor | Input A | GPIO A | Input B | GPIO B | Original U3 pads A/B |
| --- | --- | --- | --- | --- | --- |
| M1 | U1-2 | 10 | U1-3 | 9 | 14 / 13 |
| M2 | U1-6 | 46 | U1-7 | 3 | 12 / 11 |
| M3 | U2-2 | 8 | U2-3 | 18 | 10 / 9 |
| M4 | U2-6 | 17 | U2-7 | 16 | 6 / 7 |

Each path has 1 kΩ series resistance, with a 10 kΩ pulldown on the driver side. ESP32 GND connects to B−. The owner declined another photo and the proposed resistance checks; soldering/placement is owner-reported and its electrical correctness is not established by the build.

GPIO3 and GPIO46 are ESP32-S3 strapping pins and can also serve as outputs. Their levels during reset affect configuration. ESP-IDF 6.0.2's S3 output mask includes both pins. The exact development-board model remains unconfirmed; boot/reset behavior with this harness has not been tested. See [Espressif's schematic checklist](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html).

## Build and flash

Open `firmware/gpio_bench` in VS Code. The ignored local SDK configuration now selects `CONFIG_GPIO_BENCH_FOUR_MOTOR_PWM=y`. For a fresh checkout, use `idf.py menuconfig` → **JG-21264R bench test → Enable four-motor PWM bench for soldered GPIO map**. Fresh default configurations still select the original standalone meter mode; it must not be used with motors.

Keep the RC battery unplugged while building/flashing. Use **ESP-IDF: Build, Flash and Start a Monitor on Your Device**, selecting **UART** as before. Confirm:

```text
FOUR-MOTOR PWM BENCH: 500 ms | PWM 1000 Hz | default duty 50%
M1=10/9 M2=46/3 M3=8/18 M4=17/16 | all outputs LOW
DISARMED | M1 | duty 50% | direction 0
```

The old GPIO4/5 bench banner does not match this wiring. No device flash is performed by repository preparation or local builds.

## Serial commands

These motion commands apply when phone/car controls are disabled. Send one character at a time:

| Command | Result |
| --- | --- |
| `q`, `w`, `e`, `r` | Select M1, M2, M3, M4 respectively; selection disarms |
| `+` / `-` | Increase/decrease requested duty by 25 percentage points, from 25% to 100%; edits disarm |
| `a` | Arm the selected motor for five seconds; wait for `ARMED` |
| `1` / `2` | When armed, jog input A or B for about 500 ms |
| `0` or `s` | Request all eight outputs LOW and disarm |
| `?` | Print status and command help |
| Other characters | Request all outputs LOW and disarm |

Newlines are ignored. Duty/motor edits and repeated direction/arm commands during a pulse cannot extend it, reverse it, or move the pulse to another motor. After a pulse, all outputs stay LOW for a two-second cooldown; wait for `DISARMED`, then arm again. Selection/duty edits during cooldown are ignored. Changing either selection or duty while armed cancels that arm.

Keep wheels/shafts free to turn. After flashing and confirming the correct banner on USB power, send `0`, then attach the same original single nominal 3.7 V RC cell. USB powers the ESP32; the RC cell powers the motor board. To try M1 at the startup duty, send `q`, then `a`, wait for `ARMED`, and send `1`. A subsequent jog requires waiting for `DISARMED` and rearming. Select another motor with `w`/`e`/`r` only after cooldown. Stop and remove RC battery first, then USB before changing wires.

## PWM limits

The initial setting is **1,000 Hz, 10-bit PWM**, adjustable in menuconfig from 50 to 20,000 Hz. This is an experimental setting, not a confirmed 1818BM operating specification. Default duty is 50%; `+` selects 75%, then 100%, and `-` can select 25%. A low duty may not start an unloaded motor, and duty percentage is not a measured speed percentage. There is no automatic startup boost. Stop a motor that hums without turning rather than leaving it stalled.

LEDC channels 0 through 7 correspond to the eight table entries in A/B order. One shared timer sets frequency. Only one lane is driven for each jog; its opposite input and all other motor inputs stay LOW. At 10-bit resolution the requested duties are 256/512/768/1024; S3 supports 1024 for full duty because the selected resolution is below its 14-bit hardware maximum. See the [LEDC API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/ledc.html).

The output task handles motion/timeouts and never writes to the console. A separate lower-priority task prints status. Stop/invalid-input and command-queue overflow use a separate notification, which takes precedence over queued motion commands. On a state change the runtime stops all channels before starting the selected PWM lane. Logging queue overflow drops messages instead of delaying a stop. USB disconnect is not detected as a dedicated fault; the short pulse still has a software deadline.

PWM response, current, driver temperature, physical pulse duration, startup/reset behavior, and simultaneous operation have not been measured on this permanent wiring. A software deadline is not a physical cutoff guarantee. The owner now reports a successful general serial retest on the permanent wiring, but no new waveform/current/temperature measurements.

## Host verification

From the repository root:

```bash
cc -std=c11 -Wall -Wextra -Werror -pedantic -Ifirmware/gpio_bench/main firmware/gpio_bench/main/motor_bench_state.c firmware/gpio_bench/main/four_motor_state.c firmware/gpio_bench/tests/test_four_motor_state.c -o /tmp/jg-four-motor-state-test
/tmp/jg-four-motor-state-test
```

This test exercises the real command/state/duty-plan functions for every motor, both directions, all four duties, and their arming/stop/timeout rules. It does not measure GPIO waveforms, FreeRTOS scheduling, wiring, or motors.


## Stop-only diagnostic

During the 2026-12-06 investigation, M2 was reported running without commands. The later successful general retest did not identify the cause. The owner reports GPIO46 at approximately 0.06 V while other outputs read 0 V; power/probe-reference/command/timing conditions were not specified. A steady 60 mV reading is near ground and is not evidence of an asserted HIGH by itself. A multimeter reading cannot rule out brief PWM/reset pulses, an incorrect reference, or a problem farther along the wiring. The 1818BM input thresholds remain undocumented.

The diagnostic is available by selecting `CONFIG_GPIO_BENCH_STOP_ONLY=y` (the 2026-12-06 diagnostic selection; current local mode is the RC arrow remote). This overrides the other modes without deleting their code or erasing saved NVS/Wi-Fi settings. Fresh configurations default this option off. The diagnostic starts no Wi-Fi/HTTP/LEDC control, preloads all eight GPIO output latches LOW, enables output and readback with internal pulldowns, and reasserts LOW every 20 ms. It contains no command path that requests HIGH. GPIO3/46 boot/ROM behavior occurs before the application and is not changed by this diagnostic.

1. Disconnect RC battery and any external ESP32 supply. Unplug the motors. Keep only computer USB for flashing.
2. In the same VS Code `firmware/gpio_bench` project, build/flash via UART and open the monitor. Confirm:

```text
STOP-ONLY DIAGNOSTIC: all 8 motor inputs LOW
M1=10/9 M2=46/3 M3=8/18 M4=17/16
```

3. Leave the RC battery disconnected. Check GPIO46 and GPIO3 to ESP32 GND, then U1-6/U1-7 to board B− in DC-voltage mode; report actual readings and confirm the common-ground connection. The monitor's digital readback is not an analog-voltage measurement or proof of the signal at the driver.
4. Do not restart motor runs until these checks distinguish an input issue from the power/output stage. If powered driver/output checks are subsequently needed, keep motors unplugged and record both driver inputs plus differential output voltage.

To return to phone/PWM mode later, disable **Stop-only diagnostic: all eight soldered inputs LOW** in menuconfig and select the intended mode. Do not use erase-flash to investigate this symptom; it would remove stored settings without fixing a wiring/driver fault. No physical success for this diagnostic has yet been reported.


## Serial retest 2026-12-07

The owner requested retesting all motors after later reporting M2's idle output as 0 V. Its cause, actual repair, and current GPIO46 connection remain unconfirmed. Retest channels individually, not through an automatic sequence or simultaneous run.

Configuration used for the serial retest (the current local arrow mode enables phone and car controls):

```text
CONFIG_GPIO_BENCH_FOUR_MOTOR_PWM=y
# CONFIG_GPIO_BENCH_STOP_ONLY is not set
# CONFIG_GPIO_BENCH_PHONE_CONTROL is not set
```

In menuconfig, these are **Enable four-motor PWM bench**, **Stop-only diagnostic**, and **Use Wi-Fi phone controls instead of serial motion commands**. Fresh defaults remain standalone meter mode, so select the retest settings explicitly on a new checkout. Phone mode continues to require browser presence and leaves serial as stop/status only; serial retest mode does not start Wi-Fi and accepts the command table above.

### Flash and idle checks

1. RC battery and motors unplugged. With all power off, confirm/restore any temporarily isolated ESP signal connections to the recorded 1 kΩ/10 kΩ network; M2 is GPIO46/3→U1-6/7. No wiring change while powered. Use USB to flash and open the monitor via UART as before.
2. Confirm the FOUR-MOTOR PWM BENCH 500 ms banner, exact GPIO map, and `SERIAL RETEST READY`. Send `0`. Keep all motors unplugged; power only USB initially.
3. With USB on and all motors unplugged, attach the original RC single cell. In DC-voltage mode check each idle differential output, expected near 0 V:

| Motor | Red probe | Black probe |
| --- | --- | --- |
| M1 | U1-16 | U1-13 |
| M2 | U1-12 | U1-9 |
| M3 | U2-16 | U2-13 |
| M4 | U2-12 | U2-9 |

4. If a pair has unexpected battery-like voltage, leave its motor unplugged and return to input/wiring diagnosis. A brief 0 V reading does not prove an intermittent fault repaired. Establish repeatable idle behavior before reconnecting a motor.

### One original motor at a time

Send `0`, remove RC battery then USB, connect only the motor under test, and keep its shaft/wheel free. Reapply USB first and confirm DISARMED, then attach the RC cell. It must stay still before arming; disconnect RC power if it starts unexpectedly.

| Channel | Select | First direction | After cooldown and full stop |
| --- | --- | --- | --- |
| M1 | `q` | `a`, wait ARMED, `1` | `a`, wait ARMED, `2` |
| M2 | `w` | `a`, wait ARMED, `1` | `a`, wait ARMED, `2` |
| M3 | `e` | `a`, wait ARMED, `1` | `a`, wait ARMED, `2` |
| M4 | `r` | `a`, wait ARMED, `1` | `a`, wait ARMED, `2` |

Send one command at a time. Every jog should end after about 500 ms; wait for DISARMED and full physical stop before the next arm. Selection/duty changes disarm. The retest image started at 25%; the current bench starts at 50%. do not leave a humming/stalled motor powered or assume a failed jog means only low duty. M3's earlier 6 kΩ in-circuit reading was not resolved by an isolated motor measurement. Record no-motion results before increasing duty. Stop and remove power between motor changes.

Record per motor: stayed still before arming, `1` move/stop, `2` reverse/stop, requested duty, and any unexpected motion or heating. The owner later reported “all works” after the instruction to increase duty to 50%, without supplying this separate per-channel checklist. The original motor-map evidence is unchanged.
