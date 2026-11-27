# SOFIA · Guía rápida de montaje

Firmware para el ESP32, página de control para la PC y página para el celular.
La calibración se probó en el hardware real con 4 unidades. El firmware está
configurado para 8 unidades (`UNITS=8`): las que no están conectadas no afectan nada.

## Contenido

| Archivo | Qué es |
|---|---|
| `SOFIA_Tracking/SOFIA_Tracking.ino` | Firmware del ESP32. Es lo único que se sube desde Arduino. |
| `SOFIA_Tracking/phone_page.h` | Página del celular, ya incluida en el firmware. No se edita a mano. |
| `SOFIA_Tracking/phone.html` | Fuente de la página del celular (solo si se quiere modificar). |
| `SOFIA_Tracking/embed_phone.py` | Regenera `phone_page.h` después de editar `phone.html`. |
| `SOFIA_Camara_TRACK.html` | Página de la PC: simulación, cámara, seguimiento y **calibración**. |
| `README.md` | Documentación técnica completa (en inglés). |

## 1. Conexiones

| Unidad | q1 (servo inferior) | q2 (servo superior) |
|---|---|---|
| U1 | PCA 0x40, canal 0 | PCA 0x41, canal 0 |
| U2 | PCA 0x40, canal 1 | PCA 0x41, canal 1 |
| U3 | PCA 0x40, canal 2 | PCA 0x41, canal 2 |
| U4 | PCA 0x40, canal 3 | PCA 0x41, canal 3 |
| U5–U8 | PCA 0x40, canales 4–7 | PCA 0x41, canales 4–7 |

- ESP32 clásico: **SDA → GPIO21**, **SCL → GPIO22**.
- OE de ambos PCA a GND. VCC de los PCA al **3V3** del ESP32. GND común.
- PCA 0x41: puente **A0 soldado**. PCA 0x40: sin soldar.
- Servos: **V+ de una fuente de 5 V aparte** (no del USB ni del ESP32), con GND unido al del ESP32.

## 2. Subir el firmware (Arduino IDE)

1. **Gestor de placas:** instalar *esp32 by Espressif Systems*.
2. **Gestor de bibliotecas:** instalar **WebSockets** de Markus Sattler (versión 2.7.2).
3. Abrir `SOFIA_Tracking/SOFIA_Tracking.ino`. La carpeta y el `.ino` deben llamarse igual.
   `phone_page.h` debe quedarse junto al `.ino`; ya está actualizado.
4. En **Herramientas**:
   - Placa: **ESP32 Dev Module**
   - **Flash Frequency: 40MHz** y **Flash Mode: DIO** (obligatorio: con 80MHz/QIO esta placa se reinicia en bucle)
   - **Erase All Flash Before Sketch Upload: Disabled** (si se activa, borra la calibración guardada)
   - Puerto: el del ESP32 (`/dev/cu.usbserial-…` en Mac, `COMx` en Windows)
5. **Fuente de servos apagada** → Subir. Si se queda en `Connecting...`, mantener presionado **BOOT**.
6. Monitor Serie a 115200: debe aparecer `Listo: 8 unidades…` y `WIFI red SOFIA-Maestro lista`.
   Cerrar el Monitor Serie antes de usar la página.

## 3. Calibración: dónde se guarda

Los centros y límites de cada servo se guardan **en la memoria del propio ESP32**
(NVS), no en la PC. Sobreviven a reinicios y a volver a subir el firmware.

- **Mismo ESP32 que ya se usó:** ya trae su calibración.
- **ESP32 nuevo:** arranca con los valores de `SERVO[][]` del `.ino`, que ya incluyen
  la calibración de U1–U4 de abajo. Como cada montaje es un poco distinto, conviene
  revisarla con el modo Calibración.

Calibración actual (17 nov 2026), en microsegundos:

| Unidad | q1 centro | q1 límites | q2 centro | q2 límites |
|---|---|---|---|---|
| U1 | 1465 | 875–2075 | 1850 | 1330–2100 |
| U2 | 1700 | 1075–2100 | 1730 | 1230–2050 |
| U3 | 1810 | 1175–2100 | 1540 | 980–2100 |
| U4 | 1770 | 1125–2100 | 1330 | 800–1900 |
| U5–U8 | 1675 | sin límites | 1780 | sin límites |

## 4. Control desde la PC

1. Abrir `SOFIA_Camara_TRACK.html` en **Chrome o Edge** de escritorio.
   Si no deja conectar el USB desde el archivo, ejecutar en esta carpeta
   `python3 -m http.server 8000` y abrir `http://localhost:8000/SOFIA_Camara_TRACK.html`.
2. Panel izquierdo, sección **00 Tus unidades reales · USB** → **Conectar USB**.
3. Encender la fuente de servos → marcar la casilla → **ARM**.
4. **Modo de control físico:**
   - **Seguimiento de las unidades del HTML:** los servos siguen la simulación, cámara o cursor.
   - **Manual individual:** mover una unidad a la vez.
   - **Calibración · centros y límites por servo:** una tarjeta por servo.
     - −50/−10/+10/+50 mueven el servo en µs.
     - **Guardar centro**: la posición actual pasa a ser su 0°. **Ir al centro** regresa a él.
     - **Lím A** en un extremo y **Lím B** en el otro: el servo ya no sale de ese rango,
       en ningún modo (PC, manual ni celular). **✕** quita los límites.
     - **Restaurar fábrica** vuelve a los valores de `SERVO[][]`.

## 5. Control desde el celular

1. Conectarse a la red Wi-Fi **`SOFIA-Maestro`**, clave **`sofia-maestro`**
   (si avisa que no hay Internet, mantener la conexión; ayuda apagar los datos móviles).
2. Abrir **`http://192.168.4.1`** (siempre la misma IP). Si ya se había abierto antes, recargar la página.
3. Debe decir *En línea* → **Armar** → arrastrar el dedo en el pad.
   Cada servo se mueve dentro de sus límites calibrados (sin límites: ±15°).
4. **Unidades que siguen el dedo:**
   - *Todas las unidades*: todas apuntan al objetivo del dedo.
   - *Solo unidad N*: primero todas van a su centro; al terminar, solo N sigue el dedo y las demás
     se quedan en su centro calibrado.
5. **Filtro de los ángulos:** los mismos 10 filtros de la PC (EMA, media móvil, Butterworth,
   mediana, límite de velocidad, trapezoidal, curva S, resorte, PD o sin filtro) con sus parámetros.
   Por defecto: Todas y EMA τ 0.35 s. Al recargar la página vuelven a sus valores iniciales.
   El ESP32 además limita los movimientos del celular a 150 °/s.

Solo un origen controla a la vez: si la PC está en seguimiento, el celular no deja
mover hasta que la PC haga STOP. STOP y OFF funcionan desde cualquiera de los dos.
Para alternar no hace falta recablear ni volver a subir el programa.

## Problemas comunes

| Síntoma | Solución |
|---|---|
| `panic` / `Rebooting...` en bucle | Flash 40MHz y DIO, volver a subir. |
| La página no conecta | Cerrar el Monitor Serie de Arduino (solo un programa puede usar el puerto). |
| `ERROR I2C` | Revisar VCC 3V3, SDA 21, SCL 22, GND y el puente A0 del segundo PCA. |
| Un servo vibra pero no se mueve | Casi siempre es la fuente de servos: revisar voltaje en V+ mientras se mueve. |
| La calibración desapareció | Se subió con *Erase All Flash* activado o se pulsó Restaurar fábrica. |
| El celular no muestra los controles nuevos | Recargar `http://192.168.4.1`. |
