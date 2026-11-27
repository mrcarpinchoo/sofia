# SOFIA_Tracking firmware: final version (protocol SOFIA_TRACKALL)

| Field | Value |
|---|---|
| Files | `SOFIA_Tracking/SOFIA_Tracking.ino`, `phone.html`, `phone_page.h` (generated from `phone.html` by `embed_phone.py`), byte-identical to the team's final package |
| Date | 2026-11-17 (package `SOFIA_4_Unidades_entrega`); later than commit `a3be33a` and not in a commit of the local repository |
| Status | Flashed on the bench ESP32; four units connected and calibrated (U1–U4) |
| SHA-256 `.ino` | `d64b32e38e13773d0f1bb914f05e581a4160fc991be62ff0a9d1a98c09d3b790` |
| SHA-256 `phone.html` | `3bd86370d095daaccab6cdba29939cd387375f82040f2bcc9a67e2739f665ea2` |
| SHA-256 `phone_page.h` | `d01909a0ac5b1320651071fa857a74140ab86bd48d0f49d77d6f57a3e5efb536` |
| Build | Arduino IDE, esp32 core 3.3.12, WebSockets (Markus Sattler) 2.7.2; ESP32 Dev Module, **Flash 40 MHz, DIO** |
| Drivers | PCA9685 0x40 (q1) and 0x41 (q2), channel N−1 for unit N; SDA 21 / SCL 22; OE tied to GND |

Behavior described in the article (Section III-C, III-D):

- `UNITS = 8`; `STATUS` reports `proto=SOFIA_TRACKALL units=8` and both pages adapt to N.
- `TRACKALL u1q1 … uNq2`: exactly 2N angles, validated as a whole before any channel changes (finite, |q| ≤ 20°, or ≤ 45° when the servo has calibrated limits); pulses are clamped to 800–2100 µs and to the calibrated limits.
- 500 ms without a valid `TRACKALL` while streaming → hold the last command and send `EVENT TRACK_TIMEOUT HOLD` to the source that owned the stream. A phone that disconnects while streaming also triggers a hold.
- One stream owner at a time (USB or one phone). STOP and OFF are accepted from any source; a STOP from the phone after a PC stream blocks the PC's next `STREAM` until the PC sends STOP or OFF.
- Phone streams are rate-limited in the firmware to 150 °/s per joint; USB streams are applied without a profile (the desktop page filters them).
- MOVE, MOVEUNIT, CIRCLE: trapezoidal profile, 150 °/s and 120 °/s². The desktop page's manual mode uses MOVEUNIT.
- ARM switches the servos on one every 20 ms (U1 q1, U1 q2, U2 q1, …).
- Calibration (USB only): per-servo centre and limits stored in NVS (`CALGET`, `CALUS`, `CALSET`, `CALLA`, `CALLB`, `CALCLR`, `CALEND`, `CALRESET`). Factory values in `SERVO[][]` hold the 2026-11-17 calibration of U1–U4.
- Wi-Fi: access point `SOFIA-Maestro` (WPA2 password in the source), 192.168.4.1, HTTP on port 80 serves the phone page, WebSocket on port 81; transmit power reduced to 8.5 dBm to avoid brownout resets on USB power.
- The phone page aims with its own constants (150 mm pitch, 22 mm base-to-pivot); the article and the desktop model use 135 mm and 60 mm.

Superseded versions: `documents/history/firmware_track4_a3be33a/` (four-unit TRACK4, commit `a3be33a`) and `documents/supplementary/corte2_algorithms/` (single pair, second milestone).
