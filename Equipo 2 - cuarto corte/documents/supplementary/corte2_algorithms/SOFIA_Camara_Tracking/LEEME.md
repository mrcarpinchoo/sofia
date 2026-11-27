# SOFIA: cámara corregida y filtros desde el HTML

## Qué estaba pasando

El puente anterior apagaba su bandera de seguimiento al cargar la cámara o perder detección corporal durante 800 ms. La simulación se recuperaba sola, pero los servos quedaban sin nuevas órdenes. Esta versión mantiene la intención de seguir: envía STOP una vez, espera y reanuda al recuperar detección. STOP pulsado por el usuario sí cancela el seguimiento hasta pulsar Iniciar otra vez. Ocultar la página también lo cancela.

Además, tu Arduino usa un planificador de movimiento reposo-a-reposo para cada MOVE. Es un perfil triangular o trapezoidal de velocidad, no un filtro de cámara. Con VMAX=150 y AMAX=120, el umbral para alcanzar velocidad máxima es 187.5°; dentro de ±20° los desplazamientos permitidos producen perfiles triangulares. Esperar a terminar cada perfil añade retraso sobre los filtros del HTML.

## Archivos

- SOFIA_Tracking/SOFIA_Tracking.ino: nuevo firmware para ESP32 WROOM clásico.
- SOFIA_Camara_TRACK.html: HTML con cámara corregida y detección automática del firmware.

Con el Arduino anterior también funciona el HTML corregido, pero seguirá por tramos usando MOVE. Para evaluar los filtros del HTML sin un segundo perfil del Arduino, cargar el nuevo firmware de este paquete.

## Puesta en marcha

1. Apagar la fuente de servos. Mantener USB para programar.
2. Abrir SOFIA_Tracking/SOFIA_Tracking.ino en Arduino IDE y cargarlo en el ESP32 clásico con la selección de placa/puerto que ya funciona. Solo necesita el core ESP32; no bibliotecas externas.
3. Cerrar Monitor Serie y Plotter Serie.
4. Abrir SOFIA_Camara_TRACK.html en Chrome o Edge de escritorio; conectar USB desde el apartado 00.
5. Esperar «Firmware reconocido». Debe aparecer «TRACK continuo · filtros en HTML · sin perfil adicional en Arduino».
6. Encender la fuente de servos, confirmar mecanismo preparado y pulsar ARM. Se mantienen centros 1675/1780 µs y escala 11.6667 µs/grado, con SIGN +1/+1.
7. Probar manualmente q1=3 y q2=0 mediante Enviar movimiento manual; este botón utiliza MOVE y conserva el perfil original. Después volver a 0/0 si se desea.
8. Activar cámara, elegir Personas y comprobar esqueleto y movimiento virtual. Elegir la unidad virtual en el recuadro de telemetría.
9. Elegir el filtro en los controles originales. Para una prueba inicial, seleccionar EMA y escala física del 20 %. Pulsar Iniciar seguimiento del HTML. Puede pulsarse antes de terminar la carga de cámara: quedará en espera y reanudará al detectar.
10. Probar desplazamientos corporales pequeños. Aumentar escala gradualmente si se necesita. El HTML mantiene un límite de ±15° en los destinos físicos.

Si abrir por doble clic bloquea USB/cámara, ejecutar en esta carpeta `py -m http.server 8000 --bind 127.0.0.1` (requiere Python) y visitar http://localhost:8000/SOFIA_Camara_TRACK.html. Internet es necesario para descargar MediaPipe.

## Filtros y modos

| Acción | Procesamiento |
|---|---|
| Seguimiento con firmware nuevo | El HTML calcula cinemática y filtros; envía TRACK aproximadamente a 20 Hz. Arduino aplica la última referencia en su actualización de 20 ms, sin añadir perfil/rampa. |
| MOVE manual / CIRCLE | Conservan el planificador original triangular/trapezoidal, VMAX=150°/s, AMAX=120°/s². |
| Seguimiento con firmware anterior | Usa MOVE y espera busy=0; cámara corregida, pero conserva retraso por tramos. |

Los filtros EMA, media móvil, Butterworth, mediana, límite de velocidad, trapezoidal, curva S, resorte y PD suavizador se seleccionan desde el HTML. No se recarga Arduino al cambiar de filtro. Si se elige el trapezoidal del HTML con TRACK, solo se aplica ese perfil, no otro en Arduino.

«Sin filtro» elimina el filtro articular seleccionable, pero la cámara conserva la estabilización visual de 0.12 s que ya estaba en el HTML. Los servos tienen su propia dinámica y no se mide su posición real. El PWM nominal sigue a ~50 Hz; no confundir esa frecuencia con la actualización de referencias USB (~20 Hz) ni con los filtros virtuales (120 Hz).

No se aplica límite adicional de velocidad o aceleración en TRACK. Un cambio de unidad, ganancia, filtro o destino puede introducir un salto, especialmente con Sin filtro. Empezar con escala 20 %, filtro suave y mecanismo comprobado. Al iniciar TRACK se copia la referencia virtual actual, que puede diferir de la posición comandada previamente.

## Cableado conservado

ESP32 WROOM; SDA21/SCL22; PCA q1=0x40/CH0, q2=0x41/CH0; OE de ambas placas a GND; GPIO23 sin usar. GPIO25 sigue como dirección MAX485, TX26 y RX27 mediante adaptación de nivel. VCC de PCA a 3.3 V; V+ de servos a fuente 5 V separada; GND común. No cambiar al cableado OE=GPIO25 de la primera propuesta.

## Detención y pérdida de detección

- STOP retiene la última consigna con PWM activo. OFF desactiva PWM por I2C sin cortar alimentación; puede perder sostén.
- En TRACK, si faltan referencias válidas durante más de 500 ms, el ESP32 abandona STREAM y retiene la última consigna. Requiere STREAM otra vez; el HTML muestra el evento y solicita pulsar Iniciar para continuar.
- Este watchdog no se aplica a MOVE/CIRCLE ni al firmware anterior.
- Durante la carga de cámara o pérdida de detección corporal, el HTML envía STOP y espera. Reanuda automáticamente mientras siga habilitado el seguimiento. No exige volver a pulsar Iniciar en ese caso.
- Los gestos mantienen el último bucle reconocido como en el HTML original, incluso si las manos salen de la imagen. Apagar la cámara suspende referencias físicas; volver a activarla permite recuperarlas.
- Ocultar/cerrar la página intenta STOP. Un fallo de comunicación no permite garantizar la recepción. Con OE a GND un fallo de I2C puede impedir OFF: cortar la fuente de servos si hace falta.
- No enviar órdenes simultáneas desde RS485. STREAM/TRACK se reservan a USB; STOP/OFF/STATUS permanecen disponibles por RS485.

## Diagnóstico visible

«En espera de cámara/detección» indica que faltan datos válidos, no un fallo de PCA. «TRACK continuo» confirma el nuevo firmware. Si indica «Firmware anterior», cargar SOFIA_Tracking.ino. «Consigna ESP32» muestra referencias comandadas; no es una medición física. El contador y el destino seleccionado permiten comprobar si se están transmitiendo referencias.

## Protocolo añadido

ARM habilita. STREAM entra en seguimiento si no hay un MOVE en curso. TRACK q1 q2 actualiza la última referencia sin cola; debe enviarse periódicamente. STOP sale de STREAM y retiene. STATUS añade `proto=SOFIA_TRACK1 stream=0/1`. Se mantienen MOVE, CIRCLE, OFF y el formato RS485 ASCII anterior. Límites del firmware: ±20° y pulsos 800–2100 µs; el HTML usa ±15°. Se corrigieron los textos antiguos de velocidad/aceleración y el mensaje incorrecto que decía q2 máximo 18.85°.

## Validación realizada

Sintaxis JavaScript y pruebas del puente con puerto simulado en ambos protocolos: carga de cámara, pérdida/recuperación, pausa, recorte, STOP, OFF y desconexión. Firmware compilado y probado con sustitutos de Arduino/Wire: centros/bits PWM, perfiles originales, TRACK directo, límites, NaN, parser, timeout, exclusión RS485 y fallo I2C. No se compiló con la cadena completa ESP32 ni se probó con tu cámara/mecanismo; esas verificaciones deben realizarse al cargarlo y probarlo en banco.
