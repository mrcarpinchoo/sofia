# SOFIA_Tracking firmware (four units, protocol SOFIA_TRACK4)

| Field | Value |
|---|---|
| File | `SOFIA_Tracking/SOFIA_Tracking.ino` (201 lines), byte-identical to the source commit |
| Source commit | `a3be33a9dc82f4e45a46350788e6e8ba1d4d2841` (2026-11-16, "Add the 4-unit firmware and PC page (teammate's version)") |
| First packaged | `SOFIA_4_Unidades.zip`, 2026-11-11 |
| SHA-256 | `4676079a0c1fa2f7f26245ab31d89921b174b38f29c166f3435d819e2cd78a12` |
| Target | Classic ESP32 (WROOM-32), Arduino core; USB 115200 baud |
| Drivers | PCA9685 0x40 (q1, CH0–3) and 0x41 (q2, CH0–3), SDA 21 / SCL 22, OE tied to GND |

Behavior described in the article (Section III-C):

- `TRACK4 u1q1 u1q2 … u4q1 u4q2`: the whole frame is validated before any channel changes (8 finite angles, |q| ≤ 20°, 800–2100 µs; surplus arguments rejected).
- 500 ms without a valid TRACK4 while streaming → hold the last command and print `EVENT TRACK_TIMEOUT HOLD`.
- MOVE, MOVEUNIT, CIRCLE: trapezoidal profile, 150 °/s and 120 °/s².
- TRACK4 frames are applied **without** an extra profile; the 90 °/s slew criterion (Eq. 8) is enforced by the page's rate-limiting conditioner when it is selected.
- The MAX485 code (pins 25/26/27, ASCII, not Modbus) is inert on the revised board, which has no RS-485 transceiver.

The earlier single-pair firmware of the second milestone is kept in `datos/corte2/source/SOFIA_Camara_Tracking/` for traceability.
