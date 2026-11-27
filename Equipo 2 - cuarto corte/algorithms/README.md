# SOFIA · kinetic panel

Firmware and control pages for the SOFIA prototype, built up gradually to 16
units: **16 units (32 servos)**. Each unit has two joints (q1 about x,
q2 about y) driven by servos on two PCA9685 boards, all controlled by one
classic ESP32.

SOFIA can be controlled two ways, alone or connected at the same time:

```
PC  (SOFIA_Camara_TRACK.html: camera, simulation, filters) ──USB cable──┐
                                                                         ├──► ESP32 ──► 2×PCA9685 ──► 2 servos per unit
Phone (phone.html, served by the ESP32)                     ──Wi-Fi─────┘
```

Only one of them moves the panel at a time; STOP works from either
([Sharing control](#sharing-control-between-pc-and-phone)).

## Files

| Path | What it is |
|---|---|
| `SOFIA_Camara_TRACK.html` | PC page: camera (MediaPipe), 16-unit simulation, filters, USB link (Web Serial). Sends the angles of units 1–N, N as reported by the firmware. |
| `SOFIA_Tracking/SOFIA_Tracking.ino` | ESP32 firmware: USB, RS485 and Wi-Fi commands, motion profiles, PCA9685 output. The unit count and per-servo calibration are set here. |
| `SOFIA_Tracking/phone.html` | Phone page (Spanish UI): draw pad, Armar, STOP, Apagar servos. |
| `SOFIA_Tracking/phone_page.h` | `phone.html` embedded in the firmware. Generated, don't edit by hand. |
| `SOFIA_Tracking/embed_phone.py` | Regenerates `phone_page.h` from `phone.html`. |

## Hardware

**Mapping.** Unit N has **q1 on PCA 0x40 channel N−1 and q2 on PCA 0x41
channel N−1**. Physical units follow the simulation's order, rows of 3, 4, 5
and 4, top to bottom and left to right as seen from the front: physical unit N
is virtual unit N. The simulation always shows 16 units; only units 1–N are
sent to the hardware, each with its own angles.

| Unit | Position | q1 | q2 |
|---|---|---|---|
| U1–U3 | top row | 0x40 CH0–2 | 0x41 CH0–2 |
| U4–U7 | 2nd row | 0x40 CH3–6 | 0x41 CH3–6 |
| U8 | 3rd row, leftmost | 0x40 CH7 | 0x41 CH7 |
| U9–U12 | rest of 3rd row | 0x40 CH8–11 | 0x41 CH8–11 |
| U13–U16 | bottom row | 0x40 CH12–15 | 0x41 CH12–15 |

**Adding units.** In `SOFIA_Tracking.ino`, raise `UNITS` (maximum 16) and add
one row per new unit to `SERVO[][]`, then reflash. STATUS reports `units=N`
and both pages adapt on their own: the PC page streams N units and lists
U1–UN in the manual selector, and the phone aims all N. Then calibrate the
new servos. At 16 units the I2C bus (100 kHz) uses ~12 ms of each 20 ms
period; if that's a problem, raise `I2C_HZ` to 400000.

**Wiring.** SDA → GPIO21, SCL → GPIO22, OE of both PCA9685 to GND. PCA VCC
from the ESP32's 3V3; servo V+ from a separate 5 V supply with a common
ground. MAX485: DI ← TX26, RO → RX27 (through a 5 V/3.3 V adapter),
DE+RE ← GPIO25.

**Calibration.** `SERVO[][]` in the `.ino` has one row per unit and, for q1
and q2, the pulse at 0° (µs), the direction (+1/−1) and the factory limits A/B.
U1–U4 hold the values measured on 2026-11-17; U5–U16 start at 1675 / 1780 µs,
+1 and no limits, and should be calibrated from the PC page (saved in NVS).
Scale 11.6667 µs/°, pulses limited to 800–2100 µs. If a servo turns the wrong
way, flip only its sign and reflash. 0° means the calibrated centre, not a
generic 1500 µs pulse. Use the PC page's *Manual individual* mode to test one unit at a
time.

## Calibration from the PC page (saved on the ESP32)

In *Modo de control físico* choose **Calibración · centros y límites por servo**
(needs ARM). Every servo of units 1–N gets a card:

- **−50/−10/+10/+50** move it in µs; **Guardar centro** makes the current pulse
  its 0°; **Ir al centro** returns to it.
- **Lím A** / **Lím B** mark the current pulse as the two ends of its travel;
  limits apply once both are set, in **every** mode (tracking, manual, phone,
  MOVE/CIRCLE), by clamping the final pulse. **✕** clears them.
- Centres and limits are stored in NVS (`Preferences`, namespace `sofia_cal`)
  and survive resets and reflashing. `SERVO[][]` only holds the factory values;
  **Restaurar fábrica** (`CALRESET`) goes back to them (centres and limits). Signs are still set in
  `SERVO[][]`.
- Leaving the mode sends `CALEND`: every servo returns to centre + target.

Serial commands (USB only): `CALGET`, `CALUS u a us`, `CALSET u a`,
`CALLA u a`, `CALLB u a`, `CALCLR u a`, `CALEND`, `CALRESET` (u = 1–N,
a = 1 for q1, 2 for q2). Tracking frames are no longer rejected for pulses
outside 800–2100 µs: the angle limit (±20°) is still checked and the pulse is
clamped to 800–2100 µs and to the calibrated limits.

## Flashing (Arduino IDE)

1. **Boards Manager:** install **esp32 by Espressif Systems** (tested with
   3.3.12). If it isn't listed, add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json` under
   File → Preferences → Additional boards manager URLs.
2. **Library Manager:** install **WebSockets by Markus Sattler** (tested with
   2.7.2). No PCA library is needed; the firmware uses `Wire` directly.
3. Open `SOFIA_Tracking/SOFIA_Tracking.ino`. The folder and the `.ino` must keep
   the same name.
4. **Tools:**
   - Board: **ESP32 Dev Module** or **NodeMCU-32S**. The board is an
     ESP-32S module, a classic ESP32 (ESP32-D0WD-V3, 4 MB flash). Not an
     ESP32-S2/S3/C3.
   - **Flash Frequency: 40MHz** and **Flash Mode: DIO**. Required: with the
     IDE defaults (80 MHz / QIO) this board crash-loops (`panic`,
     `IllegalInstruction`, `Rebooting...`).
   - Partition Scheme: default (the sketch uses ~77 % of the 1.2 MB app space).
   - Port: `/dev/ttyUSB0` on Linux (CP2102), a COM port on Windows.
5. Servo supply **off**, then Upload. If it stalls at `Connecting...`, hold
   **BOOT** until the percentages start.
6. Serial Monitor at **115200**, press **EN**. Expected:
   ```
   MOVE/CIRCLE: VMAX=150 grados/s, AMAX=120 grados/s^2. TRACK: filtros HTML, sin perfil adicional.
   Listo: 16 unidades. ARM, MOVE q1 q2, CIRCLE, STOP, OFF, STATUS, STREAM, TRACKALL ...
   WIFI red SOFIA-Maestro lista: en el telefono abrir http://192.168.4.1/
   WIFI potencia 8.5 dBm
   ```
   Turn the servo supply on only after this, with the state confirmed.

## PC control (USB)

1. Close the Arduino Serial Monitor: only one program can use the port.
2. Open `SOFIA_Camara_TRACK.html` in desktop **Chrome or Edge** (Web Serial;
   Firefox doesn't have it). If Web Serial isn't available on the `file://`
   page, run `python3 -m http.server 8000` in this folder and open
   `http://localhost:8000/SOFIA_Camara_TRACK.html`.
3. **Conectar USB**. It must show *TRACK continuo · N unidades / 2N servos*. The
   page rejects older firmware (`TRACK4` or single-unit).
4. Check the eight servos and their mechanism, turn on their supply, tick the
   confirmation and press **ARM**: the servos are powered one every 20 ms and
   go to their centres.
5. Try **Manual individual** with small angles on each unit.
6. Tracking: choose *Seguimiento de las unidades*, filter EMA and scale 20 %.
   Turn on the camera (Personas/Gestos), the cursor or a trajectory and press
   *Iniciar seguimiento del HTML*. The camera needs Internet to download the
   MediaPipe models.

**Manual individual.** In *Modo de control físico* choose *Manual individual ·
otras al centro*. Entering the mode sends all units to their centres with a
smooth profile. Pick a unit (U1–UN), set q1 and q2 and press *Enviar movimiento
manual*: only that unit gets a non-zero target, the others stay at or return
to their centres. Wait for a move to finish before sending another. Changing
the unit resets the sliders and centres all units. *Preparar destino 0/0* only
sets the sliders. Manual moves use the firmware's profile; tracking uses the
HTML's filters.

## Phone control (Wi-Fi)

1. Join the network **`SOFIA-Maestro`**, password **`sofia-maestro`**. No PC,
   Python or Internet is needed. If the phone warns about no Internet, keep
   the connection (turning mobile data off helps).
2. Open **`http://192.168.4.1`** (type the `http://`).
3. The page should say *En línea*. Press **Armar**, then hold a finger on the
   pad and drag: all units point where you drag. When you lift the
   finger they stay there.

How it works:

- The phone computes the angles with the real geometry (base → pivot
  z12 = 22 mm, 150 mm spacing, rows of 3-4-5-4), aiming at a plane 800 mm in
  front of the panel; the pad's edges are ±215 mm from the centre of the
  connected units (U1–UN, N from STATUS).
  Angles are limited to ±15° (the firmware accepts up to ±20°). These values
  are at the top of the `<script>` in `phone.html`.
- It sends `TRACKALL` about 20 times per second over a WebSocket on port 81. The
  firmware limits phone moves to 150 °/s (USB moves aren't limited: the HTML
  already filters).
- The page shows who is in control, the range of angles being sent (and how
  many units are at the limit) and the p95 command latency.
- Lifting the finger, losing Wi-Fi, locking the screen or 500 ms without
  `TRACKALL`: the firmware holds the last position.

**Editing the page:** change `phone.html`, run `python embed_phone.py` in
`SOFIA_Tracking/` (regenerates `phone_page.h`) and reflash. To try the page
from a PC joined to `SOFIA-Maestro`, open `phone.html?esp=192.168.4.1`.

## Sharing control between PC and phone

- Only one source streams (`STREAM` + `TRACKALL`) at a time. While the PC
  tracks, the phone shows *Controla: la PC (USB)* and its pad is locked. While
  the phone streams, the PC gets `ERR STREAM de otro origen; STOP primero`.
- Control is free again after STOP, 500 ms without `TRACKALL`, or when the phone
  disconnects.
- **STOP and OFF work from any source.** A STOP pressed on the phone while
  offline is sent first when it reconnects.
- **A STOP from the phone also keeps the PC from resuming on its own.** Until
  the PC sends STOP or OFF itself, its `STREAM` gets `ERR STOP desde el
  telefono`. The HTML then shows an error: press Desconectar, Conectar USB and
  *Iniciar seguimiento* again.
- Several phones can connect; the same one-at-a-time rule applies between them.

## Safety behaviour

- ARM powers the servos one every 20 ms (U1 q1, U1 q2, U2 q1…), not all at
  once, to limit the inrush current: 8 units take ~0.3 s, 16 units ~0.6 s.
- STOP cancels tracking and holds the last target with PWM on.
- OFF disables PWM over I2C. It doesn't cut V+ and the plates may not hold
  their pose.
- Without valid `TRACKALL` for more than 500 ms, all units hold their last
  targets. Nothing is centred or powered down automatically.
- When the PC loses detection it pauses and tries STOP; detection coming back
  resumes tracking. A STOP pressed by the user requires *Iniciar* to resume.
- `MOVEUNIT` (manual) and `MOVE`/`CIRCLE` don't use the `TRACKALL` watchdog.
- If I2C fails, the firmware disables PWM by registers when it can and reports
  `ERROR I2C`. With OE tied to GND it can't guarantee the outputs are off:
  cut the servo supply and check the wiring.
- Wi-Fi transmit power is reduced to 8.5 dBm to avoid brownout resets on USB
  power.
- Don't send RS485 commands while the HTML is controlling the panel.

## Serial protocol

One text line per command, terminated with `\n` over USB (115200 8N1) and
RS485 (19200 8N1, ASCII, node 1, prefix `@1 `, not Modbus). Over Wi-Fi each
WebSocket text message is one line, without `\n`.

| Command | Meaning | Sources |
|---|---|---|
| `ARM` | Enable PWM, all units to their centres, one servo every 20 ms | all |
| `STOP` | Hold the last target; ends any stream | all |
| `OFF` | Disable PWM by registers (V+ stays on) | all |
| `STATUS` | `OK health= armed= busy= q1= q2= proto=SOFIA_TRACKALL stream= units=N` (q1/q2 are U1's targets, not measurements). Over Wi-Fi it adds `owner=you\|usb\|wifi\|none`. | all |
| `STREAM` | Start streaming; claims control | USB, Wi-Fi |
| `TRACKALL u1q1 u1q2 … uNq1 uNq2` | Exactly 2×N angles in degrees; the whole frame is validated before any is applied | USB, Wi-Fi (owner only) |
| `TRACK q1 q2` | Old single-unit stream (U1) | USB (owner only) |
| `MOVEUNIT N q1 q2` | Move unit N (1–UNITS) with the firmware's profile; the others go to their centres | all |
| `MOVE q1 q2`, `CIRCLE` | Old U1 profiled moves | all |

Unsolicited lines: `EVENT TRACK_TIMEOUT HOLD` goes only to the source that
owned the stream. Log lines starting with `WIFI` are informational; the HTML
ignores them. Lines can be up to 319 characters (a 16-unit `TRACKALL` is
~233). Both pages read N from STATUS, so adding units needs no change in
either.

## Troubleshooting

| Symptom | Cause / fix |
|---|---|
| Serial log shows `panic`, `IllegalInstruction`, `Rebooting...` in a loop | Flash settings: set Flash Frequency **40MHz** and Flash Mode **DIO**, reflash. If it persists, try another USB cable or port, or a phone charger. |
| HTML: *Failed to open serial port* | Another program holds the port (usually the Arduino Serial Monitor). Close it or quit the IDE. |
| HTML: *Sin respuesta del ESP32* | The board isn't answering: check the Serial Monitor for crashes (above), then close it and retry. |
| Log: `ERROR I2C` | The PCA9685 boards don't answer: check their VCC (3V3), SDA 21, SCL 22 and ground. The Wi-Fi still works; the phone shows the fault and Armar stays disabled. |
| Phone page: *Sin conexión con el ESP32* / *Reconectando…* | Check that the phone is still on `SOFIA-Maestro`, turn mobile data off, reload `http://192.168.4.1`. |
| Upload stalls at `Connecting...` | Hold BOOT until writing starts. |

## Verification

**On the real board (ESP-32S, Arduino IDE, core 3.3.12, WebSockets 2.7.2):**
the 4-unit phone version was flashed; with 80 MHz / QIO it crash-looped, with
40 MHz / DIO it runs and the phone page connects. **The 8-unit version
(`TRACKALL`) hasn't been flashed yet.**

**Off the board:**

- PC page and original firmware: JavaScript syntax checked with Node; firmware
  run as C++ on a PC with Arduino/Wire stand-ins (eight channels and centres,
  full frames, limits, invalid commands, manual U1–U4, centring the others,
  watchdog, STOP/OFF, serial input, I2C failure); USB bridge tested with a
  simulated DOM and serial port.
- Phone and Wi-Fi: compiled with no warnings for core 2.0.17 and 3.3.12. The
  real `.ino`, run on a PC with Arduino/Wi-Fi stand-ins and joined to the real
  page in headless Chrome at phone size, passed 44 checks: arming, pad, ~20 Hz,
  slew limit, IK, who controls, the PC lockout after a phone STOP, a second
  phone, disconnection, reconnection, an unresponsive ESP32, OFF, I2C failure,
  portrait/landscape layout.

- 8 units: compiled with no warnings for core 3.3.12 (40 MHz / DIO). The real
  `.ino` on a PC with stand-ins: STATUS `units=8`, staggered ARM, burst I2C
  writes to channels 0–7, full/short/out-of-range `TRACKALL` frames. Phone
  page in headless Chrome: 46 checks (the ones above, with 8 units). PC page
  in headless Chrome (GPU) through a simulated Web Serial port: 16 checks,
  3/3 runs: firmware recognised as 8 units / 16 servos, manual selector
  U1–U8, ARM, `MOVEUNIT 7`, tracking streams `TRACKALL` with 16 angles that
  match the page's readout (~24 frames/s), phone STOP → PC blocked → the
  page's own STOP clears the lock → reconnect and track again.

**Not verified yet:** the 8-unit version on the real board, servo motion and
directions, calibration of U2–U8, PC and phone connected at once on the real
board, real latency and range, iPhone/Safari.
