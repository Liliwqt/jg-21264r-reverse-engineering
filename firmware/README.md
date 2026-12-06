# Firmware

Open [firmware/gpio_bench](gpio_bench/README.md) in VS Code with ESP-IDF 6.0.2.

The current local mode is the [phone RC remote](../docs/phone-control.md): press-and-hold touch/keyboard arrows, release-to-stop, 50% initial power and adjustable wheel assignments. It uses the soldered GPIO pairs M1 10/9, M2 46/3, M3 8/18, M4 17/16. The owner authorized provisional M1/M3 left, M2/M4 right, A-forward assignments while the car is disassembled.

Flash with RC battery disconnected; confirm **RC CAR REMOTE READY** and use the monitor's Wi-Fi name/password at `http://192.168.4.1`. Keep USB power for the ESP32 until suitable portable power is arranged. The new combined mode has local build/state/browser verification, with physical phone/car testing still pending. Individual motors were reported working in the preceding serial retest.

The single-motor serial/phone benches and stop-only diagnostic remain selectable. Earlier GPIO4/5 meter and motor modes remain for their historical procedures; they do not match the permanent eight-pin harness. Fresh defaults still select meter mode, which must not be used with motors. GPIO3/46 reset behavior, current/load limits, driver heating and chassis steering remain unverified.
