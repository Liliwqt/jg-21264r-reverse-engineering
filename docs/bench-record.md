# Owner-reported bench observations

Recorded on **2026-11-02** from the conversation. These measurements were performed and reported by the owner. The agent did not operate the meter, inspect a post-removal photograph, or independently reproduce the electrical readings. Dates of individual earlier readings are not all established. The working IC numbering remains the owner's convention.

## Unpowered supply tracing

| Probe points / observation | Reported result | Scope |
| --- | --- | --- |
| U1-1 to B+, probes in each direction | OL both directions | No measurable resistance path in those tests; not a voltage measurement |
| B+ to U1-4 | 0.4 Ω | Reference low-resistance path |
| U1-1 to B− | OL | One reported probe orientation |
| U1-1 to U1-5 | Steady 0.3 Ω after 10 seconds | Supports the direct connection within red Group A |
| Small three-lead component marking | Something like 662K | Candidate XC6206-family 3.3 V regulator; manufacturer not independently identified |
| Lower-right leg to U1-1 | 0.4 Ω | View from above, single lead at top |
| Lower-left leg to B− | 0.4 Ω | Same physical orientation |
| Single top leg to B+ | 3.6 Ω | Unit explicitly confirmed as Ω; not the same as the 0.4 Ω reference; cause of added resistance unresolved |

A manufacturer's XC6206P332MR marking table supports the 662K identification as a candidate. Physical pin associations and output voltage evidence are recorded separately rather than assigning a manufacturer pinout from the top mark alone.

## Powered observations before U3 removal

| Point | Reported voltage / behavior |
| --- | --- |
| One PKCELL cell, separate from board | 3.88 V; nominal label 3.7 V |
| U1-1 relative to B− | Around 3.3 V |
| U1-2 (to U3-14) | Around 0.05 V |
| U1-3 (to U3-13) | 0.003 V |
| U1-6 (to U3-12) | Very low; no numeric voltage supplied |
| U1-7 (to U3-11) | −0.005 V |
| U2-2 (to U3-10) | Settles to 0 V; conversation interpreted this as the latest U2-2 test |
| U2-3 (to U3-9) | 0 V |
| U2-6 (to U3-6) | Settles to 0 V |
| U2-7 (to U3-7) | 0 V |

The motors and ESP32 were to remain disconnected for these tests. Idle near-zero voltages do not prove that U3 outputs were high-impedance. They do not establish the motor-driver truth table, PWM behavior, or input current capability.

## Rework and post-removal state

| Observation | Reported result |
| --- | --- |
| U3-14 to U1-2, before lifting | 0.4 Ω |
| Raised U3-14 lead to U1-2 | OL |
| Exposed PCB pad 14 to U1-2 | 0.4 Ω |
| U3-13 to U1-3, before lifting | 0.4 Ω; no separate after-lift result recorded |
| Final physical state | Owner reports all leads lifted and U3 completely removed |
| B+ to B−, after removal | OL, with the instructed resistance setup |
| U1-1 to B−, after removal | OL |
| U1-1 relative to B−, powered after removal | Owner explicitly confirmed approximately 3.3 V; exact displayed number not provided |
| Empty-footprint inspection | Owner says it is clear; no post-removal image reviewed by agent |

The original map is retained as a historical wiring/footprint reference. U3 numbers now identify its empty PCB pads. Removal is not evidence that every pad is undamaged, every original group still has the same connectivity, or every input is free of bridges. Only pad 14's listed continuity was separately checked during the earlier one-lead isolation step.

## Tentative LED path

The owner reports that **U3-8 appears to connect through a resistor to the LED**. This is a tentative path, not a verified direct net. It is not merged into a continuity group.

## Current integration boundary

The owner has an iron, flux, tweezers, and a multimeter, but does not have the proposed 1 kΩ/10 kΩ interface resistors. ESP-IDF with the VS Code extension is already installed. The standalone ESP32 GPIO test has now been flashed and exercised by the owner, with the salvaged board instructed to remain physically disconnected; results follow. No direct ESP32-to-driver connection, motor operation, or Wi-Fi control has been tested.


## Standalone ESP32 GPIO test — 2026-11-02

The owner selected UART as the extension flashing method, reported completion, and confirmed that the serial monitor displayed `STANDALONE GPIO BENCH: A=GPIO 4, B=GPIO 5`. The exact port name and physical USB connector were not recorded. Flashing method and firmware console configuration are separate settings.

| Check | Owner-reported result |
| --- | --- |
| GPIO4 after application startup, before a command | 0 V |
| GPIO4 after command `1`, meter referenced to ESP32 GND | 3.18 V |
| GPIO4 after approximately ten seconds without another command | Returned to approximately 0 V, explicitly confirmed |
| GPIO5 after command `2`, meter referenced to ESP32 GND | 3.18 V |
| GPIO5 after the pulse | Returned to 0 V |

These are owner-reported physical meter observations, not simulated readings or measurements independently performed by the agent. No separate startup reading for GPIO5, simultaneous check of the inactive output, reset/boot waveform, loaded-output test, or RC-driver connection was recorded. The test establishes the observed standalone commanded levels and return to LOW; it does not establish compatibility with the salvaged driver.

## Powered candidate-input readings after U3 removal — 2026-11-02

Setup instructed: RC board powered from the previously checked single 3.7 V nominal cell, ESP32 and motors disconnected, multimeter on DC volts, black probe on B−, red probe on each listed lead. The owner confirmed U1-2 was 0 V with the board powered; subsequent reports used that setup.

| IC | Pin 2 | Pin 3 | Pin 6 | Pin 7 |
| --- | --- | --- | --- | --- |
| U1 | 0 V | 0 V | 0 V | 0 V |
| U2 | 0 V | 0 V | 0 V | 0 V |

U1 results were reported individually; U2 was reported as all zero. These physical observations were owner-reported, not independently repeated by the agent. Near-zero idle voltage does not establish a pulldown, input impedance, compatible drive voltage, or a motor stop truth table. No direct ESP32-to-RC-board connection has been reported.

## Unpowered candidate-input resistance to B− — 2026-11-02

Setup instructed: battery, USB, ESP32, and motors disconnected; confirm the logic rail discharged in DC-voltage mode before switching to resistance. U1-2 was tested with black on B−/red on the pin, then with probes reversed; the owner reported OL separately for each direction. For the remaining seven pins, the owner was asked to test both directions and reported “ol all.” Meter model and resistance range were not recorded.

| IC | Pin 2 | Pin 3 | Pin 6 | Pin 7 |
| --- | --- | --- | --- | --- |
| U1 | OL both ways | OL, batch report | OL, batch report | OL, batch report |
| U2 | OL, batch report | OL, batch report | OL, batch report | OL, batch report |

These owner-reported physical readings indicate no measurable resistance to B− under the tested conditions. They do not establish infinite resistance, a faulty/disconnected input, a guaranteed floating state, or the absence of every internal bias path. No measurable external pulldown has been demonstrated. No direct ESP32 connection or powered drive test has occurred.

## Control-trace continuity after complete U3 removal — 2026-11-02

With all power instructed disconnected and the meter in continuity mode, the owner reports a steady beep for every listed pair:

| Driver lead | Empty U3 footprint pad | Owner result |
| --- | --- | --- |
| U1-2 | 14 | Steady beep |
| U1-3 | 13 | Steady beep |
| U1-6 | 12 | Steady beep |
| U1-7 | 11 | Steady beep |
| U2-2 | 10 | Steady beep |
| U2-3 | 9 | Steady beep |
| U2-6 | 6 | Steady beep |
| U2-7 | 7 | Steady beep |

The owner reported “steady beep all” in response to the complete table. This supports that the eight mapped paths still conduct after removal; no numeric resistance, reverse-polarity check, adjacent-pad isolation, driver input function, or loaded behavior is established by this result. Observations were not independently repeated by the agent.

## Interface parts and passive assembly plan — 2026-11-02

The owner now has two 1 kΩ and two 10 kΩ resistors. Asked to check each loose resistor with the meter, the owner replied “perfect”; interpreted as confirmation of approximately the expected values, without exact readings or tolerances supplied.

Proposed first input pair: U1-2 via empty U3 pad 14, and U1-3 via empty U3 pad 13. Motor association and truth table remain to be tested. Use one 1 kΩ series resistor per signal and one 10 kΩ pulldown per driver-side node. This is a provisional bench interface, not a manufacturer-specified circuit or guaranteed voltage conversion. Resistors are nonpolarized.

**Initial passive assembly step (now owner-reported complete):** battery, ESP32 USB, motors, and ESP32 GPIO/ground wires were instructed disconnected. The two resistor branches were assembled beside the RC board with future ESP32 ends loose and insulated:

```text
Future GPIO4 end (loose) -- 1k --+-- empty U3 pad 14 --> U1-2
                                |
                               10k
                                |
                               B-

Future GPIO5 end (loose) -- 1k --+-- empty U3 pad 13 --> U1-3
                                |
                               10k
                                |
                               B-
```

Both pulldowns share the RC board B− reference. The 10 kΩ parts attach on the RC-pad side of the 1 kΩ parts. No ESP32 3.3 V/5 V connection is proposed.

### Owner-reported passive network checks

The owner reported the assembly complete, then approximately 10 kΩ for the requested pad-to-B− checks. For the following three checks the owner reported “match exaxtly”; no separate numeric readings or meter tolerances were supplied.

| Black probe | Red probe | Expected value / matched owner report |
| --- | --- | --- |
| B− | Empty U3 pad 14 | Approximately 10 kΩ |
| B− | Empty U3 pad 13 | Approximately 10 kΩ |
| B− | Loose 1 kΩ end for pad 14 | Approximately 11 kΩ |
| B− | Loose 1 kΩ end for pad 13 | Approximately 11 kΩ |
| Empty U3 pad 13 | Empty U3 pad 14 | Approximately 20 kΩ |

All checks were instructed unpowered, with ESP32 wires and motors disconnected. These are owner-reported physical measurements, not independently reproduced by the agent. They support the intended passive paths but do not certify all adjacent pads or driven input behavior.

### Three-wire assembly — owner-reported complete

With battery, USB, and all motors disconnected, connect ESP32 GND to RC B−; GPIO4 to the loose 1 kΩ end leading to U3 pad 14; GPIO5 to the loose 1 kΩ end leading to U3 pad 13. This adds only ground and the two resistor-limited signal paths. Do not connect ESP32 3.3 V/5 V to RC B+. This wiring step does not authorize applying power or a motor test. The owner subsequently reported these three wires connected.

The subsequent operator-guided no-motor-load input experiment is recorded below. The existing GPIO waveform was reused as a test signal; motor-control firmware has not been implemented or flashed.


## Connected first-pair input experiment — 2026-11-02

The owner confirmed the three wires connected: ESP32 GND→B−, GPIO4→1 kΩ→U3 pad 14/U1-2, GPIO5→1 kΩ→U3 pad 13/U1-3. Both 10 kΩ driver-side pulldowns remain to B−. No ESP32 3.3 V/5 V-to-RC-supply connection was instructed. All motors remained instructed disconnected throughout.

### Firmware scope and power sequence

The already-flashed standalone GPIO program was reused as a manually commanded test signal generator; no firmware code or device flash changed for this experiment. Its source/banner still describe its original standalone use. This section records the separately guided resistor-interface experiment, not general approval to attach arbitrary RC inputs or operate motors with that program.

1. Assemble unpowered and check the passive network as recorded above.
2. With RC battery and all motors disconnected, power only the ESP32 from USB. Wait for the monitor banner and send `0`; do not send a HIGH command into the unpowered RC board. Check both input pads to B−.
3. Keep USB on and motors disconnected; attach the previously checked single nominal 3.7 V RC cell with correct polarity. Check U1-1 and both input-pad idle voltages before commands.
4. Command `1` while measuring pad 14 to B−, then confirm its return to LOW. Command `2` while measuring pad 13 to B− and confirm its return to LOW. No simultaneous-HIGH state or motor load was tested.
5. For shutdown, request `0`, disconnect RC battery, then disconnect USB before wiring or resistance changes.

### Owner-reported results

| Condition / probe setup | Reported result |
| --- | --- |
| USB-only, command `0`, red on pads 14/13 in turn, black B− | Owner replied 0 to the two-pad check; interpreted as both approximately 0 V |
| USB plus RC single cell, red U1-1, black B− | 3.3 V |
| Both powered, before HIGH commands, pads 14/13 to B− | Owner replied 0 to the two-pad check; interpreted as both approximately 0 V |
| Command `1`, pad 14/U1-2 to B− | 2.94 V |
| Pad 14 after approximately ten seconds | Returned to approximately 0 V, explicitly confirmed |
| Command `2`, pad 13/U1-3 to B− | Owner replied “same” to approximately 2.9 V and return to 0 V; recorded as matching the prior approximately 2.94 V pulse/return without a separate displayed number |

These are owner-reported physical measurements, not mocked or independently repeated by the agent. They establish the observed input-node voltages only. The resistor divider is consistent with roughly 2.9 V from the ESP32 HIGH level; acceptable driver input thresholds and motor behavior are not yet demonstrated. Reset transients, loaded behavior, inactive-input voltage during the other command, and loaded driver behavior remain unmeasured.

The subsequent differential driver-output check is recorded below; its black probe was on U1-13 rather than B−.


## First-channel differential output check — 2026-11-02

With motors instructed disconnected and both boards powered as above, the owner measured DC voltage with **red on U1-16 and black on U1-13**, keeping the probes unchanged between commands. Vout below means V(U1-16) − V(U1-13), not an individual pin voltage relative to ground.

| Serial command | Requested GPIO4 / GPIO5 state | Owner-reported differential Vout |
| --- | --- | --- |
| `1` | HIGH / LOW | **+3.89 V** |
| `2` | LOW / HIGH | **−3.89 V** |
| `0` | LOW / LOW | **0 V** |

**Sign correction:** the first reply appeared to report −3.89 V for command `1`; the owner explicitly corrected that first result to positive. The subsequent command `2` result was explicitly −3.89 V. The final table incorporates that correction; the earlier sign interpretation is superseded.

These owner-reported physical measurements demonstrate opposite differential output polarities for the two single-HIGH commands on the observed U1-16/13 pair. They do not establish output current capability, chassis direction, other channels, reset behavior, PWM, or an operating motor. A 0 V differential reading with both inputs LOW does not distinguish coast/high-impedance from active braking, nor prove that both output pins are individually at ground. Both-HIGH behavior remains untested.

Next proposed step: request `0`, disconnect RC battery first and USB second, leave motors disconnected, confirm the logic rail has discharged, then trace the two contacts of the appropriate motor socket to U1-16 and U1-13 using unpowered continuity/resistance. Physical socket identity was not yet recorded at that step; the owner subsequently identified it below. A short-pulse motor-test procedure/firmware remains to be prepared before motor connection; the current approximately ten-second GPIO test is still a measurement generator.


## M1 socket identification and short-pulse firmware preparation — 2026-11-02

The owner identifies **Motor 1 at the very top left**, in response to the request to identify the U1-16/13 socket with the connector-side photo upright. Recorded as the first of four left motor sockets in that photo. No separate per-contact resistance values or new photograph were supplied.

An opt-in M1 bench mode is now prepared in the existing ESP-IDF project. It uses GPIO4/5 and the measured 1 kΩ/10 kΩ network, requires lowercase `a` followed by `1`/`2` within five seconds, requests LOW after an approximately 500 ms pulse, ignores pulse-extension/reversal attempts during a pulse, and enforces a two-second software cooldown plus a fresh arm. Console logging is isolated from the output task; stop requests have a separate notification. Original ten-second meter mode remains the default for fresh configurations and must not be used for a motor test.

Local SDK configuration selects the new mode and its build passed. Pure-C host tests passed startup, no unarmed output, arm expiry, fixed deadline, repeated/reverse commands, cooldown, rearming, early/unknown stop, delayed tick, and reset scenarios. These simulate time/commands and are not hardware evidence. The standalone branch was additionally cross-compiled with real ESP32-S3 SDK/compiler flags. No new flash, motor connection, motor motion, or physical pulse-timing test has occurred. The existing device image is still the prior meter-test firmware until the owner flashes and confirms the new banner.

Next step is **flash only**, RC battery and every motor unplugged, USB powering ESP32, then confirm `MOTOR BENCH: 500 ms` and `DISARMED` in the monitor. The [motor-bench procedure](motor-bench.md) separates this step from subsequent no-motor startup checks and an eventual single original unloaded motor pulse. This follow-up remains local and uncommitted; no push was made.


## First M1 motor pulses — owner-reported physical results, 2026-11-02

The owner confirmed uploading and seeing the **MOTOR BENCH: 500 ms** banner. With the new image, the owner reported 0 V for the USB-only pad-14/13 check and matching expected powered no-motor checks (U1-1 approximately 3.3 V, U1-16 relative to U1-13 approximately 0 V). Separate numeric readings were not supplied for the matching reply.

The owner then confirmed connecting one original motor to top-left M1 after the instructed shutdown (RC battery first, USB second). Other motors remained instructed unplugged; wheel-raised/free-running setup was instructed, not photographed or inspected by the agent. ESP32 USB was applied before the RC single cell, with the new mode DISARMED and command `0` requested.

| Observation | Owner report |
| --- | --- |
| Both powered, M1 attached, before arming | Motor stayed still |
| Lowercase `a`, wait for ARMED, then `1` | Motor moved and stopped |
| Wait for DISARMED/complete stop; `a`, wait for ARMED, then `2` | Yes to opposite direction and then stopping |

This establishes owner-observed bidirectional motion and automatic stopping for the first M1 experiment. The configured pulse is 500 ms; actual physical pulse duration, stop time, current, temperature, reset transients, and loaded/stall behavior were not measured. No physical manual-midpulse-stop, stop-on-wire-loss, multi-motor, Wi-Fi, or PWM claim is made. Coast versus active brake remains unresolved.

### Chassis role remains partly unknown

The owner reports no separate steering mechanism in the car and assumes M1 is a driving-wheel motor. This is a tentative role, not identification of which wheel, axle, or side is connected. The steering method and left/right/chassis mapping remain unconfirmed; do not choose skid-steer/tank mixing from that statement alone.

At that 2026-11-02 checkpoint, the next task was to power down and identify which wheel/mechanism M1 moved. Only M1 had been exercised and its interface used two series resistors and two pulldowns; see the later M2 record below. These follow-up results were included in the 2026-11-02 published checkpoint.


## Disassembled setup and cleanup plan — 2026-11-02

The owner clarified that the car is disassembled. After confirming power and motors disconnected, the owner was instructed to temporarily disconnect GPIO4/5 and move the resistor junctions from U3 14/13 to 12/11 for M2. The owner asked whether resoldering was necessary; **completion of that move was never reported**. The next request is to clean up the wiring and make a separate board. That plan supersedes the pending temporary retarget instruction.

The [permanent interface plan](interface-board.md) exposes eight separate control traces (U3 14, 13, 12, 11, 10, 9, 6, 7) plus a larger B− ground connection, with one 1 kΩ series and one 10 kΩ driver-side pulldown per lane. It does not connect all sixteen U3 pads, motor power, the original oscillator/antenna, or the tentative LED path. Full population needs eight of each resistor (six additional of each beyond the existing two); M1-only initial population remains possible. At that 2026-11-02 checkpoint, board construction, its continuity/isolation checks, six additional ESP32 GPIO assignments, and M2–M4 function tests remained pending. See the 2026-11-05 M2 follow-up below for the later working report. No PCB artwork or mechanical dimensions have been prepared.


## Permanent breakout clarification — 2026-11-02

The owner wants permanent extensions from the removed U3 footprint to a separate board. The clarified plan is one independent wire per signal pad (6, 7, 9, 10, 11, 12, 13, 14), plus ground from the larger B− point. “Bridge” here means extending the signals to a header, not joining pads electrically. The remaining pads are left available and unconnected for this motor-only interface; original ground/shared rail/crystal/antenna and tentative LED associations are listed in the interface-board document. No soldered breakout completion or new board construction has been reported. The owner then explicitly requested publishing this progress.


## M2 follow-up and connection repair — owner report, 2026-11-05

The owner reported M2 wiring ready. The instructed single-channel bench setup reuses GPIO4/5: GPIO4 through 1 kΩ to U3 pad 12/U1-6, GPIO5 through 1 kΩ to U3 pad 11/U1-7, with a 10 kΩ driver-side pulldown on each input and common B−. This reuses the existing 500 ms bench image; no additional GPIOs or simultaneous two-channel control were implemented.

| Observation | Owner-reported result / limit |
| --- | --- |
| Initial run | Command `2` ran the motor; command `1` did not |
| Fresh-arm retry | `0`, wait, `a`, wait for `ARMED`, then `1` still did not move the motor |
| A-signal attachment | Owner explicitly says the wire is soldered directly to U1 pin 6, rather than U3 pad 12; these are the same originally mapped signal |
| Series-path resistance | With battery and USB instructed disconnected, GPIO4-side end of the series resistor to U1-6 measured approximately **1 kΩ** (`1k yes`) |
| Resolution | Owner then reports the motor works fine and the issue was a connection; exact failed joint and repair details were not specified |

The USB-only and powered startup checks were proposed, but the owner advanced with “next” without individual readings. U1-6-to-B− was subsequently requested with approximately 10 kΩ expected; no numeric result was supplied before the owner reported the connection issue resolved. Do not copy M1's measured voltages, differential polarity, startup behavior, per-command stopping observations, or measured resistor quantities into M2's record. M2's final report is a general working result after repair, not a separate measured timing/load/stop-mode characterization.

The owner requested recording and pushing this checkpoint. M3/M4, the full permanent interface-board/harness assembly, final multi-channel GPIO assignments, and chassis/socket mapping remain open. Current power state and simultaneous M1/M2 wiring were not specified. No firmware change or new flash was reported for this follow-up.


## Motor-control mapping complete — owner reports, 2026-11-07

### M2 retest and corrected failing command

The owner requested diagnosis again, initially describing command `2` as failing and confirming the proposed `PULSE 2` monitor message. In the instructed unpowered resistance check, GPIO5 to U1-7 read approximately **1 kΩ**. The owner then explicitly corrected the symptom: command **`1`** did not work, while `2` did. GPIO4 header to U1-6 subsequently read **8.90 kΩ**, rather than the approximately 1 kΩ expected for that series path. A direct resistor-lead check was requested, but no value or repair detail was supplied; the owner instead reported **both commands now working**. Preserve both dated resistance readings; neither establishes the exact failed joint or a final stable path resistance. No firmware change or new flash was reported.

### M3 socket and functional test

With battery/USB/motors instructed disconnected, the socket check was U2-16 to one contact and U2-13 to the other contact of the same socket. The owner answered **3**, identifying the third motor socket from the top with the connector-side JG-21264R print upright. The next wiring instruction reused GPIO4 through 1 kΩ to U2-2 and GPIO5 through 1 kΩ to U2-3, each with a driver-side 10 kΩ pulldown to B− and shared ESP32 ground. The owner explicitly reported **working on both `1` and `2`**. Separate voltage, pulse duration, current, startup, and stopping readings were not supplied.

### M4 functional test

The proposed socket check used U2-12 and U2-9 as separate output contacts. The owner replied yes, acknowledging the check, without giving a numeric socket position. The instructed wiring then moved the test pair to GPIO4→1 kΩ→U2-6 and GPIO5→1 kΩ→U2-7, with the same driver-side pulldown arrangement. The owner reported **M4 works now**. This is a working-channel report; separate final per-command stopping, timing, startup, or voltage results were not supplied. Do not infer a fourth-socket number from the motor alias alone.

### Completed milestone and construction handoff

Motor-control reverse engineering is complete for the project's reuse scope: eight control inputs and four output pairs are mapped, U3 is removed, and M1–M4 each have an owner-reported individual working test. The [completed map](completed-motor-map.md) is the construction reference. These are physical owner reports, not simulated hardware or independent agent measurements; no simultaneous four-channel run is claimed.

The owner will manually choose eight GPIOs for neat routing before building the separate resistor interface. Final GPIOs, the exact development-board pin availability, and completed interface-board fabrication are not supplied. Plan remains eight 1 kΩ series resistors, eight driver-side 10 kΩ pulldowns, and common B−/ESP32 ground. The current firmware drives only GPIO4/5; independent four-channel firmware, integrated checks, rated load, reset/stop mode, PWM, and phone control are next-stage work. The owner explicitly requested pushing this completed motor-control mapping checkpoint.


## Permanent GPIO wiring and PWM mode — 2026-12-06

The owner reports all four motors ready, 16 resistors placed, and the GPIO wiring soldered: M1 U1-2/3→GPIO10/9; M2 U1-6/7→GPIO46/3; M3 U2-2/3→GPIO8/18; M4 U2-6/7→GPIO17/16. The proposed change away from GPIO46/3 was not accepted; the owner is retaining the soldered map. ESP32-S3 supports output on these pins, but GPIO3/46 are strapping pins. The development-board model, new photo, and boot/reset measurements remain unavailable.

The owner explicitly skipped the proposed photo and unpowered signal-resistance checks. No new readings, inspected resistor topology, ground wiring, or electrical pass is inferred. This is an owner-reported construction update, not a new motor result or confirmed simultaneous operation.

Firmware now has an opt-in four-motor PWM bench mode for these assignments: one motor at a time, default 25% duty at 1,000 Hz, configurable frequency, 500 ms pulse, five-second arm window, and two-second cooldown. The current local ignored SDK configuration selects it. The pure-C controller reuses the existing pulse guard; changes of motor/duty disarm, active jogs cannot be extended/retargeted, and stop requests/queue overflow take precedence over queued motion. Old GPIO4/5 modes remain available. The [PWM guide](four-motor-pwm.md) records build/flash commands, serial keys, and limits. No device flash or new physical PWM test is claimed; driver response and temperature/current/stop/reset behavior still need testing.


## Serial PWM banner and phone-control request — 2026-12-06

The owner confirmed the **FOUR-MOTOR PWM BENCH: 500 ms | PWM 1000 Hz | default duty 25%** banner after the upload instructions. This confirms the owner-flashed serial image/banner only. The proposed powered all-motors-still check was not answered; no new PWM motion, startup voltage, or stop result is recorded.

The owner then asked to unplug the computer and control from a phone. They have only a nominal 3.7 V battery, with no 5 V boost/USB module reported. They asked about 3.3 V VIN/VOUT labels; the exact board and power-pin meanings remain unconfirmed. No battery connection was authorized/performed by the agent. A raw cell must not feed a 3V3 pin; computer USB can remain as power while phone Wi-Fi supplies commands.

The newer local firmware adds SoftAP and an embedded phone page, retaining the soldered map and individual armed PWM jogs. It stores a generated AP password, uses a per-boot request token, queues commands with processed-ticket status, and stops on Wi-Fi leave, missing browser polls, stale commands, or queue overflow. Serial becomes stop/status only in this mode. The [phone guide](phone-control.md) records setup, controls, power requirements, and test limits. Flash/real Wi-Fi/phone operation and portable-power setup remain pending.


## Uncommanded M2 operation and stop-only diagnostic — 2026-12-06

The owner reports M2 running without received signals and a motor that cannot be stopped. It is not yet established which firmware/banner is running, whether a stop command was acknowledged, how long motion persisted, or whether the problem occurs during reset versus after application startup. Instructions were to remove RC battery and ESP32 power; execution of the shutdown/isolation steps has not been separately confirmed.

Owner measurements during the discussion:

| Observation | Reporting limit |
| --- | --- |
| U1-6 to B− in requested unpowered resistance setup | Approximately 1 kΩ, explicitly confirmed; ESP32 remained connected or its isolation was not reported, so the value can include parallel paths and does not establish the pulldown's standalone value |
| Resistor color confirmation | Owner says it matches/is correct; no explicit band sequence transcribed. Do not declare the resistor wrong from the in-circuit reading alone |
| M3 motor path measured at its board-connected wires | About 6 kΩ; motor was not reported isolated. Possible wire/joint/brush/winding path issue remains unresolved |
| M1/M2 motor path readings | 0.003, described as like probes touching; displayed units/range not confirmed, so do not convert to ohms or conclude a short |
| Proposed M3 one-lead isolation test | No result supplied |
| GPIO46 versus other outputs | Owner reports 0.06 V on GPIO46, others 0 V; reference, power state, sampling timing and command state unspecified |

The owner asked to reset/check the code. An all-eight-inputs-LOW diagnostic was prepared, preserving the soldered map and phone/PWM source. It uses no radio/PWM/motion-command path, and it does not erase NVS. It only controls the pins after application startup; strapping/ROM behavior and physical driver inputs remain to be measured. A steady 60 mV is near ground, but the readings do not identify the cause or rule out pulses/wiring/driver faults. See the [stop-only procedure](four-motor-pwm.md#stop-only-diagnostic). No successful stop-only flash, new driver-input measurement, repaired connection, or resolved motor fault is claimed.


## Later M2 measurements and retest request — 2026-12-07

The owner corrected the U1-12↔B+ resistance report to 4.95 kΩ one way and 26.6 MΩ reversed, replacing the earlier supposed zero. Ranges and displayed units were discussed because manual 200k/2M/200M selections changed readings; the corrected numbers are owner interpretations, not independent measurements. On the stated 200M range, U1-9↔B− was reported as 12.2 MΩ and 2.3 MΩ reversed. Those reports do not establish a hard ohmic short or clear a powered driver fault.

Powered owner readings, at different points in the diagnosis: U1-6 to B− initially approximately 0.006 V (U1-7 reported zero); M2 red U1-12/black U1-9 approximately +3.8 V; U1-1 to B− 3.36 V; M1 red U1-16/black U1-13 0 V. The owner later reported U1-6 at 3.3 V, then M2 measured 0 V on another power-up. The latter measurement's exact probe points and whether GPIO46 was physically isolated were asked but not confirmed. Do not combine the differing readings into a simultaneous input/output state or call the fault fixed.

Unpowered U1-5↔U1-6 was clarified as 170 kΩ and 150 kΩ reversed, correcting the initial 150-ohm statement. No new photo, exact repair, completed isolated M3 motor test, or repeatable idle result was supplied.

The owner now requests all-motor retests. A selectable serial transport was added to the eight-pin PWM runtime, with the same fixed 500 ms pulse/fresh-arm/cooldown rules. Stop-only is disabled in local configuration, four-motor PWM enabled, phone transport disabled. Phone source/settings and stop-only mode remain intact. The [serial retest procedure](four-motor-pwm.md#serial-retest-2026-12-07) starts with a new banner and all motors unplugged for idle-voltage checks; motor tests follow one at a time only if idle stays normal. No automatic multi-motor run or new physical success is claimed.


## 2026-12-07: successful retest report and RC arrow controls

The owner supplied the boot log for the serial retest image with GPIO pairs 10/9, 46/3, 8/18, 17/16 and 25% initial duty. Its repeated DISARMED messages showed motor selection without an armed pulse. After instructions to arm and jog, the owner reported beeping rather than clear motion. The next instruction was to press `+` once for 50% duty and retry. The owner then reported “all works” and requested phone controls. This is a general owner-reported successful retest after that instruction, not separate new measurements of each direction, stopping time, current, temperature or reset behavior. The original cause of M2's intermittent uncommanded motion remains unidentified.

The owner clarified that the page should use RC-style arrows and authorized arbitrary wheel assignments because the car is still disassembled. Software defaults are M1/M3 left, M2/M4 right, A forward for each motor; these are not observed chassis positions or polarities. Wheel setup allows changes in RAM for the current boot. Combined drive is a new implementation with host/browser/build verification only; no new flash, physical phone connection or combined motor run is claimed. See [phone RC controls](phone-control.md).


## 2026-12-10: rapid direction changes cut out the RC board

The owner initially described ESP32 restarts while rapidly alternating forward/reverse. At that time, the ESP32 and motor board shared a single cell, measured around 3.8 V, with battery positive directly on ESP32 3V3. The owner later confirmed changing the ESP32 to USB power and removing the battery wire from 3V3; the direction-change symptom persisted. Subsequent clarification was: “RC board loses power, but ESP32 stays connected.” This supersedes treating the latest symptom as a confirmed ESP32 reboot. No reset log, RC-input voltage during failure, recovery behavior, driver temperature or motor-current measurement has been supplied. No additional cell/parallel pack was reported installed.

The existing firmware requests a 50 ms all-LOW interval between direction changes. It does not measure motor speed or guarantee the shafts have stopped. No firmware timing/PWM change, added component, physical repair or successful rapid-reversal test is claimed. Software-only tests cannot reproduce this physical power-cutoff report.

Next evidence requested: whether the RC board recovers by itself or only after battery reconnection, and RC B+ to B− voltage before running and immediately after cutoff, using DC-voltage mode. These observations distinguish loss of supply at the board from a driver/output/control stoppage; a handheld meter may miss a brief transient. The owner is instructed to let motors stop before reversing while diagnosis is pending.


Follow-up readings on 2026-12-10: the owner reports RC B+ to B− drops to approximately 1 V at cutoff, then rises gradually. The RC board recovers by itself; battery reconnection is not required. The owner waits for the reading to reach roughly 3 V or 3.7 V before trying again. The owner explicitly confirms that this gradual rise is measured only at the RC board with the battery still connected. A separate measurement across the unplugged battery's external terminals reads 3.7 V; this is an unloaded reading and does not establish loaded battery output. Exact pre-fault voltage in this test, recovery time, and battery output during cutoff have not been supplied.

These observations establish an owner-reported collapse of the board's input supply, not merely a commanded output stop. They do not isolate battery internal resistance/protection, wiring/connector resistance, or excessive load/driver current. No protected-pack circuitry is confirmed. The next requested reading is at the battery's accessible external output terminals while it remains connected and the RC-board input is still low. If both outputs fall, investigate the battery/protection and excessive load; if the battery output remains normal while the board input is low, investigate the intervening power path. No further rapid-reversal stress test, protection bypass, or software remedy is established by these measurements.


Further clarification on 2026-12-10: the owner states that it was connected to a charging module. The module model, battery/load pad assignments, USB charging-cable state, and whether the 3.7 V reading was directly across the cell leads or the module output are not established. Consequently, the earlier 3.7 V report must not be treated as a confirmed isolated/unloaded cell measurement or proof that battery output remains normal during the RC-board cutoff. Module identification and a photo showing chip/pad labels and wiring are the next evidence needed before further load tests. No charging/protection bypass is instructed.


Additional readings and module photo on 2026-12-10: owner now reports the internal battery remains about 3.7 V after the event while both the charging module output and its battery-input pads read approximately 1 V. The owner explicitly confirmed red on module B+ and black on module B− for the latter reading. Exact timing/simultaneity and the accessible cell measurement point are not independently established. If cell and B-pad readings differ in the same fault state, the battery-to-module path (wires/connectors/joints or intervening cell protection) must be investigated; protected-output cutoff alone is insufficient to explain that input-side discrepancy on a normally wired module.

The supplied photo clearly shows PCB marking HW-107, a USB-C connector, and right-edge pads in top-to-bottom photo order OUT+, B+, B−, OUT−. The layout is consistent with a protected 4056-type single-cell charging board; exact semiconductor markings/ratings and destinations of the four attached wires are not all readable/visible. The photo contains exposed/frayed wire strands near the pad connections; it does not establish an actual short or faulty joint. The comparison schematic is [HandsOn Technology's protected charging module](https://www.handsontec.com/dataspecs/module/18650-Lithium%20charger.pdf), not a traced schematic of this particular board. Battery belongs on B+/B− and load on OUT+/OUT−. Charge-current rating is not an established motor-discharge rating. No bypass/replacement, repaired connection, new load test or firmware change is claimed. USB charging-cable state during the fault remains unanswered.


**Owner correction, 2026-12-10:** “the b + and - dont drop on 1v my mistakes, the outputs only drops.” This explicitly retracts the earlier approximately 1 V measurement attributed to HW-107 B+/B−. Latest report is battery-side voltage around the previously stated 3.7 V while only module OUT+/OUT−, and therefore the RC-board supply, falls to approximately 1 V. The owner also confirmed the photographed two middle B wires go to the battery and the outer OUT wires go to the RC board. Those wire destinations are owner-confirmed, not traced by the agent.

The corrected comparison places the voltage loss in the HW-107 protected-output path rather than establishing collapse at the cell/B-input connection. Output protection opening under motor surges, MOSFET/connection losses or an output-stage fault remain possible; no current threshold, actual motor current, protection-chip fault indication or defective component is confirmed. Automatic recovery after rapid reversal remains the reported trigger/behavior. Do not treat the earlier cell-versus-B-input discrepancy as current evidence or bypass the protection. Firmware still has the original 50 ms direction-change interval; no ramp, timing change, physical repair, controlled retest or successful fix is claimed.


Controlled comparison and local mitigation, 2026-12-10: the owner confirms the HW-107 charging USB is unplugged. The 50% comparison with release/full stopping stays stable. The reported trigger is 100% power held for a few seconds, immediately released then switched to the opposite direction; both forward-to-reverse and reverse-to-forward show it. No current waveform/trip threshold was measured. Together with corrected stable B input and falling OUT voltage, this supports (without proving) a reversal-current-related output protection event.

The new local car firmware requires 500 ms with a motor's inputs commanded LOW before its opposite input is energized, remembering the last physical input through release/setup/timeout. PWM rises from zero to full scale over 500 ms; stops and reductions are not ramped down. A fresh held command is required throughout the pause/ramp, with the existing 350 ms lease. Pending reversals are cancelled by stop/release and cannot revive later. This is a mitigation to test on hardware, not a confirmed fix, measured electrical dead time, shaft-stop detector, or increase in HW-107 discharge capability. No new image was flashed and no successful hardware result for this update has been supplied.


Owner steering, 2026-12-10: “dont add dellay on both i test this ramping.” Removed the newly added fixed reversal pause in both directions for a ramp-only test. Old input is requested LOW and opposite input ramps from zero on the next control tick; no intentionally timed dwell remains. The 0-to-100%/500 ms ramp, immediate stop requests, ordered commands and 350 ms command lease remain. This supersedes the preceding local guard/ramp build; no hardware test or cutoff repair is claimed for either build.


### 2026-12-10 temporary two-motor setup and combined controls

The owner requested M1 on the left, M2 on the right and M3/M4 temporarily disabled, plus simultaneous Forward and Left/Right controls. Updated software defaults to LA/RA/XA/XA, retaining the existing GPIO assignments and A-forward assumption. The page accepts multiple touch pointers or keyboard arrows; releasing the turn resumes straight motion while Forward remains held, and releasing all inputs stops. Reverse combinations are supported too. Turns continue to pause the inside group. M3/M4 stay LOW until explicitly re-enabled in Wheel setup; restart restores the requested two-motor defaults. The 0-to-100%/500 ms ramp and absence of fixed reversal delay remain. No owner flash, physical wheel-direction result or cutoff repair is claimed for this build.


### 2026-12-10 power ramp removed

The owner requested “remove ramping power.” Removed the PWM slew limiter and ramp state/page wording. Starts, power changes, turns and reversals now request the selected duty in the accepting transition, with no fixed reversal pause. The output task still disables inactive inputs before enabling new ones. M1 left, M2 right, M3/M4 unused, combined touch/keyboard holds, 50% initial power and the existing stop/350 ms lease remain. This supersedes the earlier ramp-only build. No new flash, physical current/cutoff result or repair is claimed.
