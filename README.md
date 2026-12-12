# JG-21264R Reverse Engineering

An ESP32-S3 N16R8 replacement for the missing remote on a JG-21264R RC car board. The project reuses the original motor drivers. The goal is to control the car from a phone over local Wi-Fi.

## Current status

**2026-12-11 power update:** the owner now reports one battery shared by the motor board and ESP32, with battery positive directly on ESP32 3V3. Disconnect that raw-cell feed; repeat using USB for ESP32, protected battery output for the RC board and common ground. This repeat is pending. Local software checks send/plan full duty at 100%, but do not establish the flashed image or physical GPIO behavior.

**2026-12-10:** immediate reversals at 100% reportedly cut out the HW-107 output while ESP32 stays connected on USB. The owner corrected the readings: HW-107 B+/B− stays around 3.7 V; OUT+/OUT− falls to about 1 V and recovers automatically. Its charging USB is unplugged. The 50% comparison with full stopping is reported stable. Motor-current surges are suspected; a defective module or exact trip current is not confirmed. See the [bench record](docs/bench-record.md#2026-12-10-rapid-direction-changes-cut-out-the-rc-board).

At the owner's request, the local build applies **the selected power immediately, with no ramp or fixed reversal pause**. Release requests zero output. The output task disables inactive inputs before enabling new ones. This update needs flashing and physical testing; the reported HW-107 reversal cutoff remains unresolved.

The owner reported all motors working on **2026-12-07**, after the serial retest and instructions to increase duty to 50%. All eight control inputs and four output pairs are mapped, U3 is removed, and the permanent eight-GPIO wiring and 16 resistors are reported soldered. The earlier M2 fault's cause remains unidentified.

The latest local firmware is an [RC arrow-pad remote](docs/phone-control.md): hold forward or reverse and add left/right with a second finger or keyboard arrow to steer; release all controls to stop. Defaults are M1 left, M2 right, with M3/M4 temporarily disabled. It starts at 50% power and has adjustable wheel assignments. The ESP-IDF build and host/browser checks passed. The owner now reports phone connection and control use; full combined-drive/load/reset validation remains incomplete.

The earlier individual-channel results are:

| Motor | Input A | Input B | Motor outputs | Test result |
| --- | --- | --- | --- | --- |
| M1 | U1-2 | U1-3 | U1-16 / U1-13 | Both directions worked and stopped after each pulse |
| M2 | U1-6 | U1-7 | U1-12 / U1-9 | Both commands worked after fixing a connection issue |
| M3 | U2-2 | U2-3 | U2-16 / U2-13 | Both commands worked; third motor socket |
| M4 | U2-6 | U2-7 | U2-12 / U2-9 | Reported working |

The earlier tests reused GPIO4/GPIO5 on one channel at a time. The later [serial PWM retest](docs/four-motor-pwm.md) used the soldered assignments below. The arrow remote uses the same wiring and can drive multiple channels together.

| Motor | Soldered GPIO A | Soldered GPIO B |
| --- | --- | --- |
| M1 | 10 | 9 |
| M2 | 46 | 3 |
| M3 | 8 | 18 |
| M4 | 17 | 16 |

The [bench record](docs/bench-record.md) contains the builder's readings and test results, including the M2 wiring fault. The [completed motor map](docs/completed-motor-map.md) lists the driver inputs and corresponding U3 pads. U3 pin numbers now refer to the empty PCB footprint.

![Board pin map](assets/diagrams/pin-map.svg)

## Next steps

1. Flash with the RC battery disconnected. Confirm `RC CAR REMOTE READY` and `DIRECT POWER: selected duty immediately | no ramp or fixed reversal delay` in Serial Monitor.
2. Join the monitor-reported Wi-Fi network and open `http://192.168.4.1` on the phone. Keep computer USB power for the ESP32.
3. Test with wheels clear, then adjust **Wheel setup** after assembly. The owner requested M1 left, M2 right, M3/M4 unused, A forward. Re-enable M3/M4 in Wheel setup when needed; setup resets on restart.

The owner reports all 16 resistors placed and the GPIO wiring soldered. Another photo and the proposed passive checks were skipped. GPIO3/46 are strapping pins; the exact development board and reset behavior remain unconfirmed. Simultaneous motor operation, rated load, reset/disconnect behavior, and coast versus active braking still need testing. The original radio, LED, and speaker circuits have not been fully traced; a manufacturer pinout for the driver ICs has not been verified.

## Planned control system

![Planned phone-to-motor control system](assets/diagrams/architecture.svg)

The firmware serves touch and keyboard arrow controls with a 350 ms drive-command timeout. Forward + Left/Right works with two fingers or keyboard arrows. Turns pause the inside motor group; releasing the turn resumes the held forward/reverse command. Actual wheel positions, forward polarities and the chassis turning method will be established after assembly. The diagram shows the overall phone-to-driver path; the current implementation and limits are in the phone-control guide.

## Board photos

Original photos, taken before U3 removal:

| IC side | Connector side |
| --- | --- |
| ![U1, U2, U3, and PCB traces](assets/images/board-component-side.jpg) | ![Motor, LED, and speaker connections](assets/images/board-connector-side.jpg) |

## Documentation

| File | Contents |
| --- | --- |
| [Hardware notes](docs/hardware.md) | Board markings, components, connectors, and photos |
| [Motor map](docs/completed-motor-map.md) | Eight control inputs, U3 pad references, and four output pairs |
| [Color and ASCII pin maps](docs/pin-map.md) | IC layout and recorded continuity groups |
| [Bench record](docs/bench-record.md) | Measurements, wiring changes, and motor tests |
| [Separate 27 MHz receiver](docs/27mhz-receiver.md) | Working and faulty TXM 8D423TS boards compared with a multimeter |
| [Measurement history](docs/measurement-log.md) | Original tracing records and numbering corrections |
| [ESP-IDF firmware](firmware/gpio_bench/README.md) | Build, flash, and serial-console instructions |
| [Phone controls](docs/phone-control.md) | Arrow controls, wheel setup, stopping behavior, and power requirements |
| [Four-motor PWM bench](docs/four-motor-pwm.md) | Soldered GPIO map, new mode, serial commands, and PWM limits |
| [Motor test procedure](docs/motor-bench.md) | Arming and testing one channel at a time |
| [Interface board](docs/interface-board.md) | Resistors, connectors, and wiring checks |
| [Architecture](docs/architecture.md) | Planned control software and power connections |
| [Drivetrain gearing discussion](docs/drivetrain-gearing.md) | Weak-start observations, gear-reduction trade-offs and open design questions |
| [Glossary](GLOSSARY.md) | Drive-channel, voltage and wheel-drive terminology |
| [Verification plan](docs/verification-plan.md) | Remaining hardware and integration checks |
| [References](docs/references.md) | Sources and component-identification notes |
| [Project log](PROJECT_LOG.md) | Change history and checks run |

## Updating the pin map

Edit `hardware/data/pin-map.json`, record the change in `docs/measurement-log.md`, then regenerate the diagrams:

```bash
python3 tools/render_pin_map.py
python3 tools/render_pin_map.py --check
```

`--check` validates the map data and checks that the generated files match it. Electrical connections must be checked with a meter.

## Power and wiring

Bench tests used one nominal 3.7 V cell for the RC board and USB power for the ESP32. The owner has only a 3.7 V battery for portable power; a suitable regulated ESP32 supply is still needed. Do not feed the cell directly into a 3V3 pin. Computer USB can power the ESP32 while the phone sends Wi-Fi commands. The board's printed 7.4 V option has not been tested. Disconnect both supplies before soldering or measuring resistance/continuity. Keep motor power on the original board; motors must not be driven directly from ESP32 GPIOs.
