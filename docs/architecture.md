# System architecture


**2026-12-07 update:** the owner confirmed the serial retest banner and reported all motors working after instructions to raise duty to 50%. The local [RC arrow remote](phone-control.md) now uses the soldered eight-GPIO map with combined forward/reverse/turn controls, release/timeout stopping, and adjustable provisional wheel assignments. Its build, state tests and browser harness pass; flashing and physical phone/combined-drive tests remain pending. USB still powers the ESP32. GPIO3/46 reset behavior and the earlier M2 fault's cause remain unverified.

## Current RC runtime

```mermaid
flowchart TD
    PHONE[Phone arrow pad / keyboard] -->|Ordered drive commands while held| HTTP[SoftAP HTTP service]
    HTTP -->|Token + bounded parser| QUEUE[Latest-command queue]
    QUEUE --> TASK[Single output task]
    CLOCK[10 ms tick / disconnect stop] --> TASK
    TASK --> CORE[car_state: mixing, lease, immediate duty]
    CORE --> LEDC[Eight LEDC lanes, one input per motor]
    LEDC --> DRIVERS[1k series + 10k pulldown / U1 + U2]
    TASK --> SNAPSHOT[Locked status snapshot]
    SNAPSHOT -->|HTTP status| PHONE
```

The car mode requests the selected duty immediately, without ramping or a fixed reversal pause, as requested by the owner. The output task disables inactive lanes before enabling new ones. Stop requests zero. This output ordering does not sense current or establish that a shaft has stopped. The output task owns motor state and LEDC writes. HTTP and console handlers submit commands or stop notifications. The radio service stores only its generated Wi-Fi password in NVS; wheel assignments remain in RAM. GPIO pairs are M1 10/9, M2 46/3, M3 8/18 and M4 17/16. The owner authorized provisional side/direction assignments; hardware wheel roles remain unmeasured. See [phone controls](phone-control.md) for the protocol, mode selection and physical-test limits.

**Earlier architecture proposal (2026-11-07):** the sections below retain the original integration plan; the current car runtime is described in the phone-control guide. This is a design boundary document, not a wiring schematic or a completed circuit.

The [motor-control reverse-engineering milestone](completed-motor-map.md) is complete: all eight inputs and four output pairs are mapped and each channel has an owner-reported working bench test. The permanent interface and full vehicle architecture below are the next stage.

## Objective and scope

Use the original JG-21264R board as the motor-power stage, with an ESP32-S3 providing local smartphone control. The motor-control access paths are now mapped and individually bench-tested by the owner. Preserve that interface while constructing the permanent board and developing independent four-channel firmware.

## Original wiring and current rework state

U3 is now removed according to the owner. This graph preserves the original wiring reference; U3 labels now denote its PCB footprint pads. The owner reports the 3.3 V rail remains present, but the agent has not inspected a post-removal image or repeated those measurements. See the [bench record](bench-record.md).

## Existing board: evidence model

```mermaid
flowchart TB
    U1["U1 · 1818BM marking\nMotor-driver candidate"]
    U2["U2 · 1818BM marking\nMotor-driver candidate"]
    U3["U3 footprint · controller removed\nOriginal wiring reference"]
    ANT["ANT connection"]
    X1["X1 · 16.000 MHz crystal\nTwo non-polarized leads"]
    POS["Battery positive\nOwner-identified terminal"]
    NEG["Battery negative\nOwner-identified terminal"]
    M1["M1 · U1 channel 1"]
    M2["M2 · U1 channel 2"]
    M3["M3 · U2 channel 1"]
    M4["M4 · U2 channel 2"]
    U1 ---|"C, D, H, E · reported continuity"| U3
    U2 ---|"F, G, I, J · reported continuity"| U3
    U1 ---|"A and B · shared reported groups"| U2
    U3 ---|"A · shared reported group"| U1
    ANT ---|"Reported to U3-16"| U3
    X1 ---|"Near-X1 lead to U3-3; other lead to U3-4"| U3
    POS ---|"B · reported continuity"| U1
    POS ---|"B · reported continuity"| U2
    NEG ---|"NEG · reported beeps"| U1
    NEG ---|"NEG · reported beeps"| U2
    NEG ---|"NEG · reported beeps"| U3
    U1 ---|"Pins 16 / 13 · separate terminals"| M1
    U1 ---|"Pins 12 / 9 · separate terminals"| M2
    U2 ---|"Pins 16 / 13 · separate terminals"| M3
    U2 ---|"Pins 12 / 9 · separate terminals"| M4
```

Undirected lines summarize owner-reported connections; they do not imply signal direction or verified direct copper. Each motor edge labels two distinct output terminals, not a short between those pins. M3/M4 are project aliases for the U2 channels; M1 is owner-identified at the first/top-left socket and M3 at the third; remaining numeric socket positions are open. Group names correspond to the [canonical map](../hardware/data/pin-map.json).

## Target control path

![Proposed system boundaries](../assets/diagrams/architecture.svg)

```mermaid
flowchart LR
    PHONE["Smartphone\nLocal browser controls"]
    NET["ESP32-S3\nWi-Fi command transport"]
    GUARD["Command arbiter\nValidation · arming · timeout"]
    MOTION["Motion controller\nDesired motor states"]
    HAL["Board-specific adapter\nVerified truth table and PWM"]
    IFACE["Electrical interface · TBD\nVoltage compatibility + input ownership"]
    DRV["JG-21264R power stage\nU1/U2 suitability unverified"]
    MOT["Existing motors"]
    PHONE --> NET --> GUARD --> MOTION --> HAL
    HAL -.-> IFACE -.-> DRV -.-> MOT
```

All blocks in the target path are planned. Dashed links cross hardware boundaries that must be validated before connection.

## Responsibilities and contracts

| Boundary | Responsibility | Required evidence / acceptance condition |
| --- | --- | --- |
| Phone → transport | Deliver deliberate local commands and a stop action | Single active controller; reject malformed/out-of-range commands |
| Transport → command arbiter | Provide commands plus freshness/ownership information | Stale packets and abandoned sessions cannot keep motion enabled |
| Arbiter → motion controller | Admit commands only while deliberately armed | Startup, disconnect, timeout, and fault request the verified stop state |
| Motion → board adapter | Request individual motor direction and bounded speed | Physical motor/socket assignments established before steering or tank mixing |
| Board adapter → interface | Translate abstract states to measured input combinations | Driver truth table, PWM capability, input levels, and transition behavior verified |
| Interface → existing driver stage | Deliver valid signals with one electrical driver per control input | U3 removal reported; verify pad integrity, input compatibility, and biasing |
| Supply → board and ESP32 | Provide appropriate motor and regulated logic power | Fitted board voltage, motor load, dev-board power input, and reference ground verified |

“Stop” must be verified per channel. For M1, the owner observed motion in both directions and stopping after each pulse returned the requested inputs LOW. M2 was later reported working after a connection repair, without separate final per-command stop observations. M2 and M3 were subsequently explicitly reported working on both commands, and M4 was reported working. Coast versus brake, reset behavior, and detailed per-channel stop characterization remain unverified. The first channel has observations for the two single-HIGH commands and both-LOW; both-HIGH remains untested and is not commanded by the bench program. No dead-time, PWM frequency, or current rating has been selected. GPIO4/5 are reused for one channel at a time, sequentially across the M1–M4 test procedures; the final full-vehicle GPIO map remains open.

## Power architecture

```mermaid
flowchart LR
    PACK["Battery / protected supply\nVoltage and capability to verify"]
    BOARD["JG-21264R motor supply\nB+ path not yet mapped"]
    REG["Suitable logic power path\nRegulation / dev-board input TBD"]
    ESP["ESP32-S3 development board"]
    REF["Verified signal reference\nGround routing TBD"]
    PACK -.-> BOARD
    PACK -.-> REG -.-> ESP
    REF -.- BOARD
    REF -.- ESP
```

Battery-positive identification is separate from logic-supply identification. Motor current must not pass through ESP32 GPIO or an unsuitable logic rail. The final schematic must show any common ground, power switching, decoupling, and back-power prevention required by the measured interface. USB and battery power must not be combined without checking the actual dev-board circuit.

## Control ownership

U3 removal is owner-reported and recorded in the bench log. The owner has rechecked all eight mapped control paths with steady continuity; the two-input passive network at U3 pads 14/13 also matched its 10/11/20 kΩ resistance checks. These checks do not establish input electrical compatibility or certify every adjacent pad. Never parallel driven controller outputs. The eight U1/U2-to-U3 pairs are **candidate control paths**, not proven input pins.

## First-pair bench interface checkpoint

The owner assembled two 1 kΩ series resistors and two 10 kΩ pulldowns at empty U3 pads 14/13. The proposed signal assignments are GPIO4→1 kΩ→pad 14 (U1-2) and GPIO5→1 kΩ→pad 13 (U1-3), with each 10 kΩ pulldown on the driver-side node to B− and ESP32 GND proposed to B−. The owner confirmed the three ESP32 wires connected and the no-motor-load input experiment measured approximately 2.94 V command pulses returning to 0 V, with 3.3 V at U1-1. For the first U1-16/13 output pair, the owner then reported +3.89 V on command `1`, −3.89 V on `2`, and 0 V on `0` with no motors attached. The [bench record](bench-record.md) contains the assembly diagram and matched passive measurements.

This is a provisional experiment, not a validated motor-control interface. USB, battery, and motors stay disconnected during assembly. The separately guided first-pair input experiment reused the flashed GPIO waveform with USB applied first, then the single RC cell; measured input behavior is in the bench record. The first output pair changes polarity electrically; reset transients, loaded behavior, and coast-versus-brake behavior still need verification. The owner subsequently attached one original M1 motor and reported opposite-direction jogs and stopping after both pulses; M2 was later reported working after a connection repair. M3 and M4 were subsequently reported working in individual tests. Rated load and simultaneous operation remain untested. The planned power architecture above is a future design; standalone tests used USB for the ESP32 and separate single-cell RC-board measurements.

## Permanent interface-board plan

The owner now prefers a separate wired board to clean up the temporary connections. The [interface-board plan](interface-board.md) uses only U3 pads 14/13, 12/11, 10/9, and 6/7 as eight distinct signal wires, plus ground from B−. Each lane has 1 kΩ in series from an ESP32 GPIO and 10 kΩ from the driver-side node to ground. Supply/crystal/antenna/LED-related U3 pads are not connected by this motor-only interface.

The full arrangement needs eight resistors of each value and two labeled nine-position harness connections. Existing four resistors can populate M1 first while the remaining lanes stay open. All four channels now have individual working reports. The owner will manually choose eight final GPIOs to suit routing and have them checked against the exact development board. The current firmware still operates only GPIO4/5. This is a construction plan, not a fabricated or fully tested board. The disassembled chassis does not yet supply wheel/side mapping.

## Planned firmware structure

```text
transport/       Wi-Fi session and command transport; optional later BLE adapter
control/         Command validation, ownership, arming, and timeout
motion/          Motor-state requests and measured chassis mapping
board/           JG-21264R input truth table and hardware configuration
platform/        GPIO, PWM, timers, and board startup handling
```

These are module boundaries for a future implementation; the standalone bench program does not implement the future motion-control stack. ESP-IDF is selected. The project under `firmware/gpio_bench` provides the previously measured ten-second meter mode plus an opt-in manually armed 500 ms M1 test. The latter is locally built/host-tested, flashed by the owner, and has produced bidirectional M1 motion with automatic stopping in the owner-reported first experiment. The same GPIO4/5 bench pair was later instructed for M2, which the owner reported working after a connection repair; no additional GPIOs or firmware changes were made. M2 and M3 were later explicitly reported working on both commands, and M4 was reported working after the corresponding retarget instructions. The final eight GPIOs are to be selected by the owner; independent four-channel firmware remains pending. Its pure-C state machine is separate from GPIO/RTOS handling; console logging cannot block the output task in motor mode. Full vehicle-control firmware remains unimplemented. A future board configuration must reject incomplete pin assignments and must not ship with guessed defaults.

## Decisions and open questions

| Topic | Current decision / open question |
| --- | --- |
| Reuse | Retain the original power stage; individual reuse demonstrated by owner reports, integrated load behavior still to test |
| Wireless | Local Wi-Fi browser control first; Bluetooth LE optional later |
| Driver identity | No verified 1818BM manufacturer pinout obtained |
| Controller identity | XC24558 versus XC2455B marking unresolved |
| Supply | Owner reports a 3.88 V single cell and approximately 3.3 V logic rail; full supply routing and behavior under load remain unverified |
| Motor allocation | Four output pairs recorded; M1 top-left socket and first bidirectional jog/stop observed by owner. M2 reported working after connection repair; other socket positions, chassis sides, and turning method remain open; all four channels have working bench reports, with M3 at socket three |
| PWM | Required capability to test; no supported range assumed |
| GPIO interface | Eight control paths and first-pair passive network rechecked by owner; ESP32 wiring and approximately 2.94 V input pulses owner-confirmed; first output pair measured +3.89/−3.89/0 V; reset behavior, threshold limits, loaded behavior, and stop mode remain unverified |
| Validation | Unpowered tracing first, then bounded power/logic checks, then unloaded motor tests |

The [verification plan](verification-plan.md) defines what closes each uncertainty.


## Current two-motor controls (2026-12-10)

The owner requested M1 left, M2 right and M3/M4 temporarily unused. GPIO assignments remain unchanged. The embedded page tracks each pointer/key separately and combines the held controls into one motion command. Forward with Left/Right pauses the inside group and drives the outside group forward; reverse combinations drive the same outside group backward. Releasing one input recomputes the command from the others. Stop, pointer cancellation and page loss clear the set. The pure C planner keeps unused lanes LOW; Wheel setup can re-enable them until restart. Power is applied immediately without a ramp or fixed reversal pause; the 350 ms drive lease remains. This is locally verified software behavior; chassis motion and supply cutoff need physical testing.
