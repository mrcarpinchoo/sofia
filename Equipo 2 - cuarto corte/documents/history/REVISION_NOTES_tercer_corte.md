# Correcciones y límites de la revisión

| Observación corte 2 | Atención en el artículo actual |
|---|---|
| R1.1 Extensión | Documento dentro del máximo autorizado de 12 páginas. Apéndices y material de implementación separados. |
| R1.2 Abstract y encabezado | Abstract único de 150–250 palabras; encabezado LabDST–SOFIA sin historial de versión. |
| R1.3 Figuras | Arquitectura y geometría regeneradas; no se usan recortes de páginas del primer corte. PCB comparativa y cálculo Heart vectoriales. |
| R1.4 BOM | BOM vigente con fabricante y origen, indicando honestamente los módulos genéricos no identificados. |
| R2.1 Voz/autores | Voz del equipo y roles de los cinco estudiantes confirmados. Roles de profesores y declaraciones individuales siguen pendientes. |
| R2.2 Convención | Modelo actual 3–4–5–4, 135 mm, RxRy y gestos actuales. El antecedente a 120 mm se identifica como anterior. |
| R3.1 Métodos | ESP32 clásica, USB, dos PCA9685, fuente externa. MAX485 y adaptador eliminados de la PCB vigente. |
| R3.2 Control y OE | Cambios de firmware reportados por equipo, sin build actual disponible. OE a tierra mantenido por decisión de fabricación, con limitación explícita. No se declara cerrada la protección independiente. |
| R3.3 Potencia | PCB nueva documentada y DRC conservado. Estimaciones de corriente/cobre separadas de mediciones; validación térmica pendiente. |
| R3.4 Heart | Propuesta de 3° y cálculo conservador de 3.98 mm. No se afirma que el HTML haya sido corregido o que el mecanismo esté validado. |
| R4.1 Diferenciador | Mando móvil real en código y PCB rediseñada; desempeño integrado aún no medido. |
| R4.2 Pruebas físicas | Operación/calibración reportadas, sin evidencias consolidadas. No se inventan resultados cuantitativos. |
| R4.3 Inspección | Comparación CAD disponible; registro de inspección física y línea base instrumental pendientes. |
| R4.4 Repositorio/bitácora | Archivo organizado y procedencia conservada. URL e historial experimental aún no disponibles. |

Las secciones Discussion y Conclusions del corte 3 están redactadas: interpretan resultados, comparan con antecedentes y literatura, analizan fallas y límites, explican reproducibilidad y responden las preguntas de investigación con el alcance de la evidencia real.

La carta formal deberá copiar los 14 comentarios completos en la plantilla LabDSTresponse, asignar estados A/P/N a los cambios efectivamente implementados y referenciar sus ubicaciones finales. Esta matriz no sustituye esa carta.

## Triaje de los 15 pendientes (revisión posterior al corte 3)

Solo se aplicaron los cambios que son edición directa del paper y no dependen de nuevas pruebas físicas, datos externos ni software nuevo.

| # | Pendiente | Estado |
|---|---|---|
| 1 | Evidencia física (fotos/video) | Omitido: requiere pruebas físicas |
| 2 | Mediciones de desempeño | Omitido: requiere pruebas físicas |
| 3 | Pruebas de límites y fallas | Omitido: requiere pruebas físicas |
| 4 | Firmware TRACK4 vigente | Omitido: el `.ino` actual no está disponible |
| 5 | Heart a 3° en el HTML | Omitido: es cambio de software y verificación física; el paper ya lo declara como propuesta (HTML en 32°) |
| 6 | Validar PCB fabricada | Omitido: requiere la placa y mediciones |
| 7 | Inspección del referente físico | Omitido: requiere trabajo físico |
| 8 | Validación del mando móvil | Omitido: requiere pruebas físicas |
| 9 | Tres gestos dinámicos | Pendiente: requiere implementación o acuerdo de cambio de alcance con profesores |
| 10 | Carta formal a revisores | Pendiente: requiere los 14 comentarios textuales y la plantilla LabDSTresponse |
| 11 | Repositorio y bitácora | Pendiente: requiere la URL y la bitácora real |
| 12 | Datos eléctricos y de fabricación | Pendiente: requiere datos confirmados (fuente, cobre, conectores) |
| 13 | Identificación de componentes | Pendiente: requiere datos de fabricante/modelos |
| 14 | Declaraciones de autores | Pendiente: requiere confirmación de profesores y conflictos de interés |
| 15 | Actualizar cierre con resultados finales | Parcial: no hay evidencia nueva; se verificó que el artículo compila en 12 páginas |

### Ediciones editoriales aplicadas
- Nombre "Lizárraga" unificado con acento en autores, texto y bibliografía.
- Referencias [1]–[3], [16] (y las de diapositivas no citadas): fecha de la fuente en formato único "día, año"; se eliminó el duplicado "Aug. 19 … Aug. 2026".
- Sin cambios en resultados, tablas, cifras, afirmaciones de evidencia, software ni hardware.

### Voz de los autores (observación R2.1 del primer corte)
- El texto ya no usa la palabra "supplied" (0 apariciones en el paper) ni frases de auditoría externa como "team reports", "team-reported", "this revision" o "present revision".
- Se reescribió en primera persona del equipo autor ("we estimate", "we report", "our project archive"). En tablas y referencias, "Team"/"SOFIA team" pasó a "Authors'"/"SOFIA authors".
- Los pendientes (contribuciones de profesores, declaraciones de conflicto de interés, repositorio, firmware TRACK4) se declaran como pendientes de los propios autores, sin afirmar nada no confirmado.
- Metadatos del PDF: autor "SOFIA authors, ITESO".
