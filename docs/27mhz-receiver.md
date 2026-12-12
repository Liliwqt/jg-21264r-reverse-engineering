# 27 MHz receiver comparison

**12 December 2026 · Fault unresolved.** This separate receiver has a TXM 8D423TS IC and two reversible motor outputs. The JG-21264R pin map and ESP32 firmware apply only to the original car board.

The first receiver initially ran a motor in both directions. It later showed 0 V across the forward/backward output with either command, even after disconnecting the motors and cycling power. The owner also reported no response on the steering pair. A second receiver worked with the same transmitter. Both boards measured 3.85 V at B+ to B−.

## Three-lead component marked LW 625

The letters identify probe positions in the owner's photo. The component type and manufacturer pinout remain unknown.

```text
        toward TXM 8D423TS
      [dark horizontal part]

       A o             o B
          [  LW 625  ]
                o C
        toward board edge
```

The owner measured these DC voltages with the black probe on board B−, motors disconnected and transmitter idle, before lifting any lead.

| Receiver | A | B | C |
| --- | ---: | ---: | ---: |
| Working | 0.32 V | 0.92 V | 1.29 V |
| Faulty | 0 V | 0 V | 3.85 V |

## Diode checks with power disconnected

Each arrow runs from the red probe to the black probe. Readings are in volts. OL means the meter showed overrange. The final column uses the raised metal lead B on the faulty receiver, with A and C still soldered.

| Probes | Working, in circuit | Faulty, in circuit | Faulty, B lifted |
| --- | ---: | ---: | ---: |
| B → A | 0.700 | 0.647 | 0.698 |
| A → B | OL | 0.735 | OL |
| B → C | 0.695 | 0.300 | 0.692 |
| C → B | OL | 0.277 | OL |
| A → C | 1.515 | 0.546 | — |
| C → A | 0.986 | 0.538 | — |

The faulty board's 0.735 V reading held steady for five seconds. Lifting B brought all four readings involving B close to those of the working receiver. Other paths through the board likely affected the original readings. These tests cannot establish whether the part works at radio frequencies or identify the failed component.

**Next check** — Keep the battery and motors disconnected while B is lifted. Measure continuity from the exposed **PCB pad B** to each end of the dark horizontal part directly above it. Record resistance and whether the meter beeps for each end. Keep the probe clear of the raised lead. Both results are pending.
