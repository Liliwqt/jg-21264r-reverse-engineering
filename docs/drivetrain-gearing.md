# Drivetrain gearing discussion

Updated 2026-12-12. Both direct-drive wheels need a push to start. The owner is considering gears and has yet to select a ratio. See the [glossary](../GLOSSARY.md) for drive-channel and voltage terminology.

## Established requirements and observations

The owner wants reliable starts without a push and explicitly rejected trading the current top speed for more pulling force. The owner confirms the M1/M2 wheels are mounted directly on their motor shafts. Only those two wheels touch the floor; the disabled M3/M4 wheels do not add ground drag. Both active motors spin when lifted and need a push to start driving on the floor at a selected 100% power.

The owner supplied these separate readings:

| Measurement | Reported voltage | Conditions and limits |
| --- | --- | --- |
| Across a motor | 2.54 V | Described as at start and 100%; motor identity/timing not recorded |
| RC board supply B+ to B− | 3.65 V | Reported in response to the brief-start measurement request |
| Board motor output, motor connected | 2.04 V | Same-motor comparison requested; load/timing not matched independently |
| Board motor output, motor disconnected | 3.25 V | Reported after the unplugged-motor procedure |
| Motor during Right | 3.40 V | Wheel removed, one motor commanded |
| Motor during Forward | 3.04 V | Wheel removed, both motors commanded |

These are owner-reported sequential measurements. They suggest a load-related output reduction but do not establish a simultaneous voltage-drop budget, current, driver resistance or a failed component. The exact firmware image flashed on the device was not reconfirmed during these measurements. The earlier [HW-107 reversal cutoff](bench-record.md#2026-12-10-rapid-direction-changes-cut-out-the-rc-board) is a separate observed operating condition.

A ceramic part marked 104 was described on the motor. A ceramic disc with that marking is normally a 100 nF capacitor; a healthy part across the motor terminals suppresses brush noise rather than acting as a series voltage-dropping resistor. Its shape, connection and condition have not been inspected here. See [Pololu's motor-noise guidance](https://www.pololu.com/docs/0J44/4.1).

## What adding gears would change

A reduction stage uses a smaller motor gear to drive a larger wheel/axle gear. With reduction ratio G and efficiency η, wheel speed is motor speed divided by G and wheel torque is motor torque multiplied by Gη. For example, 10 teeth driving 30 teeth gives 3:1 reduction: at the same motor speed, wheel speed is one-third and wheel torque is less than three times as large once losses are included. This is an illustration, not a proposed ratio. See [maxon's gear technology reference](https://www.maxongroup.com/assets/public/caas/v1/media/56986/data/32bb5bfabd9ce7d852292f275410c997/knowledge-support-support-antriebswissen-kurz-erklaert-gear-download.pdf).

Adding an ordinary idler between unchanged input and output gears does not change their overall speed ratio. It changes routing/direction and adds losses; it does not provide an extra torque multiplication. See [KHK's shaft-alignment and ratio explanation](https://khkgears.us/media/b5fbb4sc/gear-solutions_khk_how-does-shaft-alignment-and-speed-ratio-affect-my-design.pdf).

From the gearing relation and the [motor torque/current relationship](https://support.maxongroup.com/hc/en-us/articles/360013761160-Motor-data-and-simulation), reduction can lower the motor torque and torque-producing current needed for a given wheel torque. That is an inference, not a measurement of this car. It does not guarantee a lower instantaneous starting current or repair a supply, wiring, driver or protection fault.

## Gear selection

The owner initially wanted to keep the current top speed and later asked about adding gears. The amount of acceptable speed loss remains open. Measure the car’s floor speed after a push start to establish a baseline. Wheel speed with the chassis lifted cannot establish how fast the car travels under load.

To keep independent steering, each motor would drive its own wheel axle through a separate gear pair. Selecting a ratio and mounting arrangement still depends on wheel diameter, available space, loaded motor speed and the torque needed to start. There is no report of a gearbox installation or a repeat test with gears.

## Subsequent code and power check (2026-12-11)

The owner asked whether code could cause the weak start, then disclosed that one battery currently powers both boards with its positive lead directly connected to ESP32 3V3. This supersedes the previously reported USB-only ESP setup as the latest wiring report. The owner was instructed to remove that feed and repeat with ESP USB power, protected RC battery output and common ground. No rewiring/retest result or DIRECT POWER device banner has yet been supplied. Earlier voltage readings remain sequential, without a matched-load or power-mode trace.

The [ESP32-S3-WROOM-1 datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf) specifies a 3.6 V maximum supply; a raw single-cell Li-ion feed is unsuitable for 3V3. Shared-supply disturbance is a possibility, not an established cause of the starting problem. A regulated shared supply is a separate design from a direct raw-cell connection.

Read-only software audit: freshly compiled strict C11 car-state and immediate-response suites passed, including selected 100% mapping to 1024/1024 duty for M1/M2 and unused M3/M4 lanes LOW. Playwright exercised the actual page with mocked HTTP responses: selecting 100% transmitted duty 100 in the first and five total held Forward commands, followed by Stop on release. The local binary is newer than current sources and contains DIRECT POWER, but the installed image is unknown. These checks verify software contracts, not the physical push-to-start symptom.

The installed ESP-IDF 6.0.2 source shows ledc_update_duty enabling signal output after ledc_set_duty, and ledc_stop disabling it. The application uses 10-bit duty with a 1024 full-scale value; the ESP32-S3 hardware maximum resolution is 14 bits. The full-scale restriction at maximum resolution therefore does not apply to this configuration. See [Espressif's LEDC guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/ledc.html). No duty-calculation fault was found in this bounded audit; native LEDC behavior, pin voltage/waveform, loaded power and physical starting remain unverified. No firmware was changed or flashed.
