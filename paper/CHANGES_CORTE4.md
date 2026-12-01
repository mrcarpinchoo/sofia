# Fourth milestone: changes made for each review observation

Date: 2026-11-26. Source: "Equipo 2 - observaciones - tercer corte.pdf" (12 keys, R1.1–R4.4).
Exact line numbers for every change are in the reply letter (`respuesta_revisores/`), generated from the article's labels.
Status: A = addressed, P = partially addressed, N = not addressed (justified).

| Key | Status | What changed | Where |
|---|---|---|---|
| R1.1 Length | A | Article reduced from 12 to 10 pages. BOM moved to column width; repeated disclaimers removed; the bound table and the board-net table folded into Table VII and the text (section sources: 7911 → 7103 words while adding the new results). Tables I and II kept separate. | Whole article; Table IV |
| R1.2 Reply letter | A | New letter with one `\LabDSTcomment` per key R1.1–R4.4, in order, comments copied verbatim, locations via `\rln`/`\rref`/`\req` from the article's `.aux`, `.tex` + separate PDF in a sibling folder. The course class file was not available, so a stand-in `LabDSTresponse.cls` is included. | `Equipo 2 - respuesta - cuarto corte/` |
| R2.1 Repeated disclaimers | A | Matches of the flagged phrases reduced from 94 to 13. Evidence classes stated once (Sec. II-A); limits gathered in the new Sec. V-D "Limitations and Threats to Validity"; Results paragraphs labeled by evidence class. | Sec. II-A, IV, V-D |
| R2.2 General parts | A | Faculty contributions and "The authors declare no conflicts of interest." added; Data Availability completed. **Needs confirmation by the faculty co-authors.** | Back matter |
| R2.3 Internal references | A | Internal course documents cited reduced from 6 to 1 (reference design). First-milestone results reported directly; kinematic convention defined by Eqs. (2)–(4). Bibliography holds only the 15 cited entries (WebSocket RFC added for the direct phone link). "scales" sentence rewritten with the sourced budget. | Sec. I, II-C, II-D; `bibliography.bib` |
| R3.1 Firmware | A | Final 16-unit firmware **flashed on the bench** archived with the phone page it serves (`firmware/SOFIA_Tracking/`, SHA-256 and build settings in `VERSION.md`). Sec. III-C/III-D rewritten to match it: phone connects directly to the ESP32 (Wi-Fi AP + WebSocket), stream ownership in the firmware, TRACKALL for N = 16 units, full servo travel (500–2500 µs) clamped by per-servo limits, staggered ARM, NVS calibration. **Correction:** USB streams are not rate-limited by the firmware (phone streams: 150 °/s); Eq. (8) is enforced by the pages' rate-limiting conditioner when selected. | Sec. III-A, III-C, III-D; Fig. 2; Tables V, VI; Table X (R5, R7, R12) |
| R3.2 Resistance and current | A | Current budget sourced from the AZ-Delivery MG90S datasheet (0.25 A moving, 0.7 A stall). Conservative copper bound from the KiCad file: 22.5 mΩ (U2) and 17.0 mΩ (U3) vs. 0.163/0.203 Ω. Table VIII with idle, moving and 2/4/8-stall cases. Script `analisis/power_path_bound.py`; results in `documents/supplementary/corte4_results/power_path_bound.json`. | Sec. II-C, IV-C; Table VIII |
| R3.3 BOM fields | P | Table IV rewritten with the known data (part type, silicon vendor, design specification, footprint). **Seller and order links of the generic modules and servos were not available; add them if the team finds the orders.** | Table IV |
| R4.1 Physical evidence | P | Added the bench calibration of U1–U4 of 2026-11-17 (Table V; the current firmware keeps the centers and its first boot cleared the old limits, which must be set again), the phone page's p95 round-trip measurement and the test protocol, plus the Heart simulation and copper bound. **Photo/video, recorded p95 at 1/3/5 m, and Wi-Fi/USB cuts not yet measured.** | Sec. II-E, III-C, III-D, IV-D; Table V |
| R4.2 Heart in code | A | `HEART_AMPLITUDE_DEG = 3` in the final `SOFIA_Camara_TRACK.html` (was 32°), plus a post-filter box \|q_j\| ≤ A/√2. Simulation with 14 filter settings: envelope held, min. modeled clearance 11.37 mm (32°: negative). Expressiveness quantified and two alternatives proposed (4.81° tighter bound; common-direction tilt with phase offset between rings). Script `analisis/heart_filter_check.js`; results in `documents/supplementary/corte4_results/`. | Sec. III-F, IV-B, V-B; Table VII; Fig. 5 |
| R4.3 Repository and increments | A | Table IX of integration increments (date, increment, test, result, version), including the move from the PC gateway to the direct phone link and the 16-unit firmware. Repository with tag `corte-4` cited in Data Availability. Repository: https://github.com/mrcarpinchoo/sofia (tag `corte-4`). | Table IX; Data Availability; Sec. V-E |
| R4.4 Baseline drop | N | Not measured. The predicted drop of both boards per load case (Table VIII) and the measurement procedure (supply to each PCA9685 V+, 2/4/8 servos) were added. | Sec. II-E, V-E; Table VIII |

## Code and file changes in this milestone

- `firmware/SOFIA_Tracking/` (`SOFIA_Tracking.ino`, `phone.html`, `phone_page.h`, `embed_phone.py`) and `firmware/README.md`: team's final 16-unit package (2026-11-26), **unmodified**.
- `percepcion/SOFIA_Camara_TRACK.html`: team's final page with one change: Heart amplitude 32° → 3° and post-filter Heart box (`heartLimits`).
- New: `firmware/VERSION.md`, `analisis/heart_filter_check.js`, `analisis/power_path_bound.py`.
- `analisis/make_figures.py`: paths updated to the new folder layout.
- Moved to `historial/`: the 8-unit firmware of 2026-11-17 with its README and assembly guide, the four-unit TRACK4 firmware (commit `a3be33a`), the Python gateway of the third milestone (`gateway_corte3/`, as delivered), the third-milestone PDF, letter, notes and bibliography.

Verification done here: Node.js syntax check of the desktop page and Heart simulation with its own code. **Not done:** running the changed desktop page with the ESP32 and servos. Test the Heart gesture on the bench before the demonstration.

## Folder reorganization (checklist A-06, A-07)

Folder and main file renamed `Equipo 2 - cuarto corte`; `paper/` content moved to the root; `references.bib` → `bibliography.bib`; software, firmware and analysis → `algorithms/`; `hardware/` → `cads/`; README, supplementary and third-party files → `documents/`. KiCad folders `Librer├¡as` (broken encoding, not referenced by the library tables) renamed `Libraries`. Auxiliary files removed. Unused packages and macros removed from the preamble (`amssymb`, `multirow`, `xcolor`, `listings`, `url`, `placeins`, `\evid`, `\kicadpcb`, `\pend`). Algorithm 1 is now cited in the text.

## Repository layout for the final delivery (2026-12-01)

For the final repository delivery the milestone folder was split into the course's folder names, without spaces or accents: `paper/` (article, figures, reply letter in `paper/respuesta_revisores/`, this log), `firmware/`, `percepcion/`, `electronica/` (KiCad projects, Gerbers, DRC/ERC reports), `analisis/` (scripts), `datos/` (results and `bom.csv`), and `historial/` (superseded versions). The main file is now `paper/sofia_equipo2.tex`. The article text is unchanged.
