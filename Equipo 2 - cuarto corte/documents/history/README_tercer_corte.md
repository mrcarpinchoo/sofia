# SOFIA — Corte 3

Artículo IEEE en inglés, basado en el LaTeX original del corte 2 y actualizado con los archivos y decisiones del equipo. Conserva los antecedentes del referente y completa Introduction, Materials and Methods, Design and Implementation, Results, Discussion y Conclusions.

## Compilar el artículo

Abrir `paper/main.tex` como documento principal (por ejemplo, en Overleaf) y compilar con pdfLaTeX y BibTeX. Se conservan la clase IEEEtran de LabDST y su numeración de líneas. En una instalación completa de TeX Live:

```sh
cd paper
pdflatex -interaction=nonstopmode -halt-on-error main.tex
bibtex main
pdflatex -interaction=nonstopmode -halt-on-error main.tex
pdflatex -interaction=nonstopmode -halt-on-error main.tex
```

El PDF compilado se incluye como `paper/main.pdf`. Las figuras y la bibliografía están incluidas; no se requiere acceso a internet para compilar. Se incluyen las dependencias algorithm/algorithmicx bajo sus licencias originales.

## Contenido

- `paper/`: fuentes LaTeX, estilo, bibliografía, figuras y PDF.
- `software/`: HTML de escritorio y mando móvil recibidos, sin modificar.
- `hardware/baseline/`: diseño anterior.
- `hardware/redesign/`: diseño nuevo y archivos de fabricación recibidos, sin modificar.
- `analysis/`: script de las figuras nuevas y cálculo de Heart; requiere Python, NumPy y Matplotlib.
- `supplementary/`: resultados históricos del corte 2, programas históricos y reportes CAD.

Para regenerar las figuras nuevas y el cálculo de Heart:

```sh
python analysis/make_figures.py
```

Los programas y resultados dentro de `supplementary/corte2_*` son históricos y conservan rutas de su organización original. No constituyen una nueva ejecución ni validación del firmware TRACK4. El script actual reproduce las figuras nuevas y vuelve a dibujar las curvas de filtro a partir del JSON histórico. Las fuentes numéricas se conservan para inspección.

## Estado de esta revisión

- Los avances físicos y la calibración manual se describen como reportados por el equipo; no se inventaron registros, instrumentos o repeticiones.
- La PCB está en fabricación. La inspección CAD no equivale a validación de corriente o temperatura.
- OE permanece conectado a GND por decisión del equipo. La recomendación de control independiente no se implementó.
- Heart a 3° es una propuesta calculada: el HTML recibido sigue en 32°. No se modificó software de actuación al editar el paper.
- El firmware TRACK4 actual no fue recibido. El programa de un par de servos del corte 2 se conserva únicamente como histórico.
- Corrientes 1.8 A / 7.2 A: estimaciones del equipo, no máximos medidos. Cobre 35 µm: supuesto por confirmar.
- No existe todavía URL del repositorio. Las contribuciones específicas de profesores y las declaraciones individuales de conflicto de interés requieren confirmación; el artículo lo indica expresamente.
- La documentación experimental se planea para corte 4; esto no se presenta como autorización para omitir los requisitos de validación del corte 3.

## Revisión editorial

Consultar `REVISION_NOTES.md`, que incluye el triaje de los 15 pendientes: qué se aplicó y qué sigue abierto. No es la carta formal en clase LabDSTresponse; esa plantilla y los 14 comentarios textuales no fueron aportados.
