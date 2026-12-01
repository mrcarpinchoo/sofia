# SOFIA_Tracking firmware: final version (protocol SOFIA_TRACKALL, 16 units)

| Field | Value |
|---|---|
| Files | `SOFIA_Tracking/SOFIA_Tracking.ino`, `phone.html`, `phone_page.h` (generated from `phone.html` by `embed_phone.py`), byte-identical to the team's final package |
| Date | 2026-11-26 (package `sofiafirmware`); the phone page is unchanged since 2026-11-17 |
| Status | Flashed on the bench ESP32; four units connected (U1–U4) |
| SHA-256 `.ino` | `e0421d5379cd37afebc9141a24ab6dce2e2ce00cec1b9ff620341a4082158e30` |
| SHA-256 `phone.html` | `3bd86370d095daaccab6cdba29939cd387375f82040f2bcc9a67e2739f665ea2` |
| SHA-256 `phone_page.h` | `d01909a0ac5b1320651071fa857a74140ab86bd48d0f49d77d6f57a3e5efb536` |
| Build | Arduino IDE, esp32 core 3.3.12, WebSockets (Markus Sattler) 2.7.2; ESP32 Dev Module, **Flash 40 MHz, DIO** |
| Drivers | PCA9685 0x40 (q1) and 0x41 (q2), channel N−1 for unit N; SDA 21 / SCL 22; OE tied to GND |

Behavior described in the article (Sections III-C and III-D):

- `UNITS = 16`; `STATUS` reports `proto=SOFIA_TRACKALL units=16` and both pages adapt to N.
- `TRACKALL u1q1 … uNq2`: exactly 2N angles, validated as a whole before any channel changes (finite, |q| ≤ 90°); pulses are clamped to the servo's calibrated limits or, without them, to 500–2500 µs.
- Calibrated limits count only when A and B are at least 100 µs apart. During calibration only the adjusted servo is powered.
- Calibration version 2: on its first boot this firmware cleared the limits stored by earlier versions (centres kept). Factory values in `SERVO[][]`: centres of U1–U4 from 2026-11-17, no limits; U5–U16 at 1675/1780 µs.
- 500 ms without a valid `TRACKALL` while streaming → hold the last command and send `EVENT TRACK_TIMEOUT HOLD` to the stream owner. A phone that disconnects while streaming also triggers a hold.
- One stream owner at a time (USB or one phone). STOP and OFF are accepted from any source; a STOP from the phone after a PC stream blocks the PC's next `STREAM` until the PC sends STOP or OFF.
- Phone streams are rate-limited in the firmware to 150 °/s per joint; USB streams are applied without a profile (the desktop page filters them).
- MOVE, MOVEUNIT, CIRCLE: trapezoidal profile, 150 °/s and 120 °/s². The desktop page's manual mode uses MOVEUNIT.
- ARM switches the servos on one every 20 ms (U1 q1, U1 q2, U2 q1, …).
- Wi-Fi: access point `SOFIA-Maestro` (WPA2 password in the source), 192.168.4.1, HTTP on port 80 serves the phone page, WebSocket on port 81; transmit power reduced to 8.5 dBm to avoid brownout resets on USB power.

Note: `firmware/README.md` (team guide) still mentions pulses limited to 800–2100 µs in its calibration paragraph; the firmware uses 500–2500 µs.

The desktop page that the team guide lists next to `SOFIA_Tracking/` is in `percepcion/SOFIA_Camara_TRACK.html`.

Superseded versions in `historial/`: `firmware_8units_2026-11-17/` (8 units, ±20°, 800–2100 µs, U1–U4 limits), `firmware_track4_a3be33a/` (four-unit TRACK4), and `datos/corte2/source/SOFIA_Camara_Tracking/` (single pair, second milestone).
