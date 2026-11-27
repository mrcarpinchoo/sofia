# SOFIA, Team 2: fourth milestone (final version)

IEEE article "Browser-Based Supervisory Control and Power-Distribution Redesign for SOFIA", final version after the third-milestone review. The reply to the reviewers is in the sibling folder `Equipo 2 - respuesta - cuarto corte/`.

## Build

Main file: `Equipo 2 - cuarto corte.tex` (pdfLaTeX + BibTeX, LabDST IEEEtran class, line numbers on).

```sh
pdflatex "Equipo 2 - cuarto corte"
bibtex   "Equipo 2 - cuarto corte"
pdflatex "Equipo 2 - cuarto corte"
pdflatex "Equipo 2 - cuarto corte"
pdflatex "Equipo 2 - cuarto corte"   # 4th pass: lineno settles the page-wise line labels used by the letter
```

Then build the letter in `../Equipo 2 - respuesta - cuarto corte/` with two pdflatex passes; it reads the article's `.aux` for line, section, table and equation numbers. Tested with TeX Live 2026 (texlive/texlive:latest-medium plus tabularx and enumitem). The article compiles to 10 pages with no LaTeX or BibTeX warnings.

## Contents

| Path | Content |
|---|---|
| `sections/` | Article sections (abstract, six sections, back matter) |
| `figures/` | Vector figures (geometry, PCB comparison, filter steps, Heart bound) |
| `bibliography.bib` | The 15 cited references |
| `algorithms/software/SOFIA_Camara_TRACK.html` | Desktop page (USB): simulation, vision, kinematics, filters, calibration mode, TRACKALL bridge. Heart at 3° with post-filter box |
| `algorithms/firmware/SOFIA_Tracking/` | Final ESP32 firmware (flashed on the bench) and the phone page it serves over its own Wi-Fi; see `algorithms/firmware/VERSION.md` |
| `algorithms/README.md` | Team's flashing, wiring, calibration and operation guide for the final firmware |
| `algorithms/analysis/make_figures.py` | Figures and Heart bound (needs NumPy, Matplotlib) |
| `algorithms/analysis/heart_filter_check.js` | Heart envelope after filtering, using the page's own code: `node heart_filter_check.js <page.html>` |
| `algorithms/analysis/power_path_bound.py` | Copper loop-resistance bound of the revised board: `python3 power_path_bound.py ../../cads/redesign/SOFIA.kicad_pcb` |
| `cads/baseline/`, `cads/redesign/` | Original and revised KiCad projects (redesign includes Gerbers) |
| `documents/supplementary/corte4_results/` | Heart simulation (final page at 3° and before the fix at 32°) and resistance bound, JSON |
| `documents/supplementary/` | DRC/ERC reports, Heart bound, historical second-milestone results and programs |
| `documents/CHANGES_CORTE4.md` | Change made for each review observation (for the team log) |
| `documents/history/` | Superseded firmware (8-unit build of 2026-11-17 with its guides; TRACK4 `a3be33a`), third-milestone Python gateway, delivered third-milestone PDF, reply letter, notes and bibliography |
| `documents/third_party/` | Licenses of the bundled algorithm packages |

## Reproducing the new results

```sh
node algorithms/analysis/heart_filter_check.js algorithms/software/SOFIA_Camara_TRACK.html
python3 algorithms/analysis/power_path_bound.py cads/redesign/SOFIA.kicad_pcb
```
