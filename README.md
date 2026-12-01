# SOFIA: browser-based supervisory control and power-distribution redesign

LabDST (ITESO), **Team 2 (Equipo 2)**. Final version (fourth milestone) of the IEEE article *Browser-Based Supervisory Control and Power-Distribution Redesign for SOFIA*, with everything it reports: article sources, firmware, perception and control software, KiCad designs, analysis scripts, data and BOM.

## Team

Students: Aldo Mauricio Ocampo Martín, Oscar Said Navarro Camarena, Ignacio Gabriel Villaseñor Cervantes, Juan Pablo Del Muro Quintero, Guillermo Alejandro Romero Vazquez.

Instructors (co-authors of the article): Jorge A. Lizárraga, Graciela Baca, Luis Enrique González-Jiménez, Luis F. Luque-Vega.

## Project

SOFIA is a kinetic surface of sixteen hexagonal units, each tilted toward a visual target by two MG90S servos. This project adds:

- **Desktop control page** (`percepcion/`): runs in Chrome/Edge, tracks people (body pose) and five hand gestures with MediaPipe, simulates the sixteen units, solves their inverse kinematics, filters the references and streams them to the controller over USB (Web Serial).
- **Phone control**: the ESP32 runs its own Wi-Fi access point and serves a phone page; phone commands arrive over a WebSocket. The firmware lets only one source (PC or phone) stream at a time.
- **Controller firmware** (`firmware/`): classic ESP32 driving 32 servo channels through two PCA9685 modules, with per-servo calibration stored in flash. The current build is configured for 16 units, of which U1–U4 are connected on the bench.
- **Power-distribution PCB redesign** (`electronica/`): wider supply tracks and a ground pour, with a conservative copper loop-resistance bound of 22.5 mΩ, against 203 mΩ estimated for the original board.
- **Heart-pattern safety limit**: the amplitude is reduced to 3° from a plate-clearance bound and checked after filtering in simulation.

The design follows the reference SOFIA architecture (ESP32-C3, RS-485/Modbus), but this prototype uses a classic ESP32 over USB and does not use Modbus or RS-485 (see Sec. III of the article). Mechanical CAD, Webots models and photo/video records are not part of what the article reports, so the repository has no `cad/`, `webots/` or `media/` folders. There is no project video.

## Folder structure

| Folder | Content |
|---|---|
| [`paper/`](paper/) | LaTeX source of the article (`sofia_equipo2.tex`, `sections/`, `figures/`, `bibliography.bib`, IEEEtran class and algorithm packages) and the compiled PDF `sofia_equipo2.pdf`. `respuesta_revisores/` holds the reply to the third-milestone reviewers (`.tex`, class, PDF). `CHANGES_CORTE4.md` lists the change made for each review observation. `third_party/` holds the licenses of the bundled LaTeX packages. |
| [`firmware/`](firmware/) | `SOFIA_Tracking/`: final ESP32 firmware flashed on the bench (`SOFIA_Tracking.ino`), the phone page it serves (`phone.html`, embedded as `phone_page.h` by `embed_phone.py`). `VERSION.md`: SHA-256 hashes, build settings and behavior summary. `README.md`: team's wiring, flashing, calibration and operation guide. |
| [`percepcion/`](percepcion/) | `SOFIA_Camara_TRACK.html`: desktop page with person detection (pose), gesture recognition, sixteen-unit simulation, inverse kinematics, filters, calibration mode and USB bridge. |
| [`electronica/`](electronica/) | KiCad 9 projects (schematic + PCB) of the original board (`baseline/`) and the revised board (`redesign/`, with fabrication files in `redesign/Gerbers/`: copper, mask, silkscreen, edge cuts, PTH/NPTH drill, job file). `reportes/`: DRC and ERC reports of the revised board. |
| [`analisis/`](analisis/) | Scripts that produce the article's new results and figures: `power_path_bound.py` (copper resistance bound), `heart_filter_check.js` (Heart envelope after filtering), `make_figures.py` (the four figures and the Heart bound), `sexp.py` (KiCad file parser). |
| [`datos/`](datos/) | `bom.csv` (bill of materials, Table IV of the article). `corte4/`: Heart simulation at 3° (final) and 32° (before the fix), resistance bound (JSON). `heart_bound.json`: analytical clearance bound. `corte2/`: second-milestone programs (`scripts/`), the code they tested (`source/`) and their results (`results/`), including the 800-configuration kinematics test and the filter step responses used in the article. |
| [`historial/`](historial/) | Superseded versions kept for traceability: 8-unit firmware of 2026-11-17, four-unit TRACK4 firmware (commit `a3be33a`), third-milestone Python Wi-Fi gateway, third-milestone article, reply letter, notes and bibliography. |

The article cites this repository with tag `corte-4`.

## How to reproduce

All commands run from the repository root.

### 1. Compile the article

Requires TeX Live (pdfLaTeX + BibTeX; tested with TeX Live 2026, `texlive/texlive:latest-medium` plus `tabularx` and `enumitem`).

```sh
cd paper
pdflatex sofia_equipo2
bibtex   sofia_equipo2
pdflatex sofia_equipo2
pdflatex sofia_equipo2
pdflatex sofia_equipo2   # 4th pass settles the line labels used by the reply letter
cd respuesta_revisores
pdflatex respuesta_corte4
pdflatex respuesta_corte4   # reads ../sofia_equipo2.aux for line, table and equation numbers
```

The article is 10 pages; the letter is 4 pages. Build the article first: the letter needs its `.aux` file.

### 2. Numerical and simulation results

Requires Python 3 with NumPy and Matplotlib (`pip install numpy matplotlib`) and Node.js 18 or newer.

| Result in the article | Command | Output |
|---|---|---|
| Copper loop-resistance bound, 22.5 / 17.0 mΩ (Sec. IV-C, Table VIII) | `python3 analisis/power_path_bound.py electronica/redesign/SOFIA.kicad_pcb` | JSON on stdout; matches `datos/corte4/power_path_bound.json` |
| Heart envelope after filtering, 14 filter settings, ≥ 11.37 mm (Table VII) | `node analisis/heart_filter_check.js percepcion/SOFIA_Camara_TRACK.html final_16units_3deg` | JSON on stdout; matches `datos/corte4/heart_filter_check_corte4.json` |
| Figures 1, 3, 4 and 5, and Heart bound (3.98 mm at 3°) | `python3 analisis/make_figures.py` | Overwrites `paper/figures/*.pdf` and `datos/heart_bound.json` |
| Kinematics, 800 configurations, max. error 1.21×10⁻⁶ ° (Sec. IV, R1) | `python3 datos/corte2/scripts/kinematics_matlab_port.py` | `datos/corte2/results/kinematics_summary.json` |
| Filter step responses (Fig. 4, rate-limiter test) | `node datos/corte2/scripts/html_module_tests.js` | `datos/corte2/results/filter_responses.json` and module tests |
| Original-board geometry summary (second milestone) | `python3 datos/corte2/scripts/kicad_analysis.py` | `datos/corte2/results/pcb_summary.json` |

The committed results were produced by these commands. On a different NumPy version, the mean arccosine error of the kinematics test can differ at the 10⁻⁷ ° level; the maximum error reported in the article is reproduced exactly. `datos/corte2/scripts/run_all.sh` runs all second-milestone programs, including a host build of the second-milestone firmware (needs `g++`).

DRC/ERC: open `electronica/redesign/SOFIA.kicad_pro` in KiCad 9 and run *Inspect → Design Rules Checker* with schematic parity; the reference reports are in `electronica/reportes/`.

### 3. Firmware (ESP32)

1. Arduino IDE with the **esp32** board core 3.3.12 and the **WebSockets** library by Markus Sattler 2.7.2.
2. Open `firmware/SOFIA_Tracking/SOFIA_Tracking.ino`. Board: *ESP32 Dev Module*, **Flash Frequency 40 MHz, Flash Mode DIO**.
3. Upload, then open the Serial Monitor at 115200 baud and press EN. It must report `proto=SOFIA_TRACKALL units=16`.
4. If you edit `phone.html`, regenerate the embedded page with `python3 firmware/SOFIA_Tracking/embed_phone.py` before uploading again.

To check that the flashed source is the one in the article, compare `sha256sum firmware/SOFIA_Tracking/SOFIA_Tracking.ino` with `firmware/VERSION.md`. Wiring (PCA9685 at 0x40 for q1 and 0x41 for q2, channel N−1 for unit N, SDA 21 / SCL 22), calibration and troubleshooting are in [`firmware/README.md`](firmware/README.md).

### 4. Desktop page (perception and USB control)

1. Close the Arduino Serial Monitor.
2. Serve the page locally and open it in desktop **Chrome or Edge** (Web Serial is not available in Firefox):
   ```sh
   cd percepcion && python3 -m http.server 8000
   # open http://localhost:8000/SOFIA_Camara_TRACK.html
   ```
3. Allow the camera. Without hardware the page runs the sixteen-unit simulation with body tracking and gestures.
4. With the ESP32 connected: **Conectar USB**, confirm the servo supply, **ARM**, then choose tracking, a gesture pattern or manual mode.

### 5. Phone page

Connect the phone to the Wi-Fi network `SOFIA-Maestro` (password in `SOFIA_Tracking.ino`) and open `http://192.168.4.1/`.

### Not reproducible from this repository

As stated in the article (Sec. V-D), mobile latency and range, behavior under Wi-Fi/USB interruption, the measured voltage drop and gesture-recognition metrics were not measured. The servo calibration of Table V is stored in the firmware as factory values. The bench current readings are author observations without a recorded dataset.

## Files not included

LaTeX auxiliary files, Python caches and build folders are excluded by `.gitignore`.
