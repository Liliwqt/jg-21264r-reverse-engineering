# JG-21264R Reverse Engineering

An ESP32-S3 N16R8 replacement for the missing remote on a JG-21264R RC car board. The project reuses the original motor drivers. The goal is to control the car from a phone over local Wi-Fi.

## Current status

The motor-control interface is reverse engineered. All eight control inputs and four motor-output pairs are mapped, U3 has been removed, and all four channels have been tested individually. The latest hardware tests were recorded on **2026-11-07**.

| Motor | Input A | Input B | Motor outputs | Test result |
| --- | --- | --- | --- | --- |
| M1 | U1-2 | U1-3 | U1-16 / U1-13 | Both directions worked and stopped after each pulse |
| M2 | U1-6 | U1-7 | U1-12 / U1-9 | Both commands worked after fixing a connection issue |
| M3 | U2-2 | U2-3 | U2-16 / U2-13 | Both commands worked; third motor socket |
| M4 | U2-6 | U2-7 | U2-12 / U2-9 | Reported working |

Tests used the same GPIO4/GPIO5 pair, connected to one channel at a time through series resistors and pulldowns. The ESP-IDF bench firmware requires arming before each 500 ms pulse. It does not yet control four channels independently.

The [bench record](docs/bench-record.md) contains the builder's readings and test results, including the M2 wiring fault. The [completed motor map](docs/completed-motor-map.md) lists the driver inputs and corresponding U3 pads. U3 pin numbers now refer to the empty PCB footprint.

![Board pin map](assets/diagrams/pin-map.svg)

## Next steps

1. Choose eight ESP32 GPIOs to suit the wire routing, then check them against the exact development-board model.
2. Build the [interface board](docs/interface-board.md): one 1 kΩ series resistor and one driver-side 10 kΩ pulldown per input. Eight inputs need eight of each resistor, with a shared B−/ESP32 ground.
3. Update the firmware for those GPIOs and test the completed wiring, startup, stopping, and combined motor operation.
4. Add phone controls, a command timeout, and PWM speed control.

The separate interface board has not been built yet. Simultaneous motor operation, rated load, reset/disconnect behavior, and coast versus active braking still need testing. The original radio, LED, and speaker circuits have not been fully traced; a manufacturer pinout for the driver ICs has not been verified.

## Planned control system

![Planned phone-to-motor control system](assets/diagrams/architecture.svg)

The current firmware is a serial bench test. Wi-Fi controls and the four-channel controller are still to be written. Wheel positions and the turning method will be mapped when the car is assembled.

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
| [Measurement history](docs/measurement-log.md) | Original tracing records and numbering corrections |
| [ESP-IDF firmware](firmware/gpio_bench/README.md) | Build, flash, and serial-console instructions |
| [Motor test procedure](docs/motor-bench.md) | Arming and testing one channel at a time |
| [Interface board](docs/interface-board.md) | Resistors, connectors, and wiring checks |
| [Architecture](docs/architecture.md) | Planned control software and power connections |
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

Bench tests used one nominal 3.7 V cell for the RC board and USB power for the ESP32. The board's printed 7.4 V option has not been tested. Disconnect both supplies before soldering or measuring resistance/continuity. Keep motor power on the original board; motors must not be driven directly from ESP32 GPIOs.
