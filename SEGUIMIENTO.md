# Coro: seguimiento (actualizado al 18/12/2026)

## Revisión del 18/12/2026

Usar [las piezas actualizadas](imprimir/Revision_2026_12_18/README.md) para las partes modificadas. Los modelos originales quedan disponibles. Esta sección tiene prioridad sobre las notas del 17/12.

- Espresso lleva la pila adelantada 4 mm. Insertar el módulo desde arriba con el frente afuera. La tapa trasera limita su desplazamiento. Se conserva el módulo original y hay dos variantes del frente para los pulsadores con retención.
- Placa perforada de 64 × 42,5 mm. Las dos guías en U V2 con base de 3 mm se probaron físicamente en Espresso. Atornillarlas antes de deslizar la placa. El piso lleva cuatro pasantes de 3,8 mm con rebaje de 7,6 mm. Las roscas van en la bandeja.
- Afrogatto lleva cuerpo hueco con piso integrado y bandeja propia. Para futuras bandejas evaluar subir los postes 3 mm si hay espacio. No se modificó la altura de Espresso.
- Los seis cuellos tienen tramo liso de 30 mm. Los anillos se imprimen planos, se colocan antes de enroscar y conservan las roscas de cada cuerpo.
- Imanes de 6 × 3 mm. Rehacer los asientos después de escalar, con diámetro 6,2 mm y profundidad 3 mm más seis cavidades para adhesivo. Usar la última prueba en dos orientaciones. Pendiente validación física.
- [Cuellos en 3D](docs/Revision_2026_12_18/Coro_Cuellos_3D.html) · [Interior de Espresso](docs/Revision_2026_12_18/Espresso_interior.html) · [Interior de Afrogatto](docs/Revision_2026_12_18/Afrogatto_interior.html). Los visores interiores muestran las presillas anteriores. Usar los STL para fabricar.


Proyecto: 6 robots que cantan (Afrogatto, Lumbro, Narirish, Latella, Espresso, Meka). Se imprimen en una Bambu A1 con nozzle 0.4 y cada uno lleva un ESP32.
Toda la CAD es código Python (manifold3d + trimesh). Cada script de `imprimir/` genera sus STL.

## Reglas del repo
- Los commits van con **Leonardo Barbaro <lbarbaro@circostudio.com>** y sin líneas de coautor.
- No subir música con copyright: `firmware/*/data/*.mp3` y `firmware/*/plantasia*.h` están en el .gitignore.

## Coordenadas (Espresso, mm)
- **Ensamble (glb):** el centro del cuerpo está en x = 115.
- **STL del cuerpo → glb:** x = X+115, y = 84−Y, z = 54−Z.
- **Pared de atrás:** z −54..−51.5. **Piso (cara de arriba):** y = 2.5.
- **Escala:** el cuerpo está agrandado ×1.07 en X alrededor de x = 115. La cabeza, ×[1.12, 1.12, 1.35] alrededor del pivote (115, 178.5, 7).
- **Rosca impresa (probada, anda):** hélice de círculo excéntrico, paso 1.0, excentricidad 0.25, radio 1.40, juego de la hembra 0.45. Tornillos de cabeza Ø7 con ranura.
- **Lecciones de impresión:**
  - Los agujeros salen unos 0.2 mm más chicos.
  - Para encajes a presión, costillitas de 0.15.
  - Nada de trabitas finas: se rompen.
  - Chaflanes a 45° en vez de soportes.

## Estado

### Cerrado (probado y OK)
- **Caja del parlante:** `imprimir/Parlante_caja/FINAL` (aro v13, tapa v8 = v12, tornillos v12).
- **Cuna de la pila 18650:** `Cuna_pila_18650_OFICIAL.stl`, entra a presión con clic.
- **Cabeza de Espresso v11:** soporte del servo y guías en C para una placa de 30 mm.
- **Pinout estándar de la cabeza** (igual en los 6), con 2 JST de 5 pines:
  - **JST1:** 5V, GND, D14, RX2 (GPIO16), D4.
  - **JST2:** D18, D19, D23, GND, 3V3.
  - La tabla por robot está en el artifact "Placa base estándar".
- **Plan de la placa del ESP32** (perfboard de 24×16): `protoboard_base_esp32.py` genera `Protoboard_base_ESP32.png`.
  - MAX98357A en DIN D27, BCLK D26, LRC D25.
  - BTN2 en D32, PAIR en D33, LED en D13 (con 220 Ω en esta placa).
- **Módulo de salidas:** la tapa de atrás y el keycap del PAIR quedaron perfectos.

### Esperando prueba impresa
1. **Frente del módulo de salidas v3** (`imprimir/Panel_estandar/Modulo_salidas_FRENTE.stl`, sale de `modulo_salidas.py`).
   - Ya no tiene trabas flexibles ni guías JST.
   - Tiene costillas a los costados que quedan atrás de la pared, y el rebaje para el keycap de las trabas.
   - Tiene 2 topes arriba (hasta y 21.4) donde lo pisa el borde de la tapa trasera del robot (y 21.7).
   - Se imprime boca abajo, sin soporte.
2. **Keycaps de las trabas** (`Keycaps_trabas_x2.stl`, con pestaña): hay que verificar que el latch llegue a engancharlo con el frente rebajado. Si no llega, ese es el problema abierto más viejo.
3. **Bandeja nueva** (`Espresso_Bandeja_base.stl`, sale de `espresso_bandeja_base.py`).
   - Sin ganchos: los descartamos porque eran frágiles y tapaban los pines de la tapa del módulo.
   - Tiene muescas para pasar al lado de los 2 postes de la tapa trasera (x < 83.4 y x > 146.6, z −46..−35).
   - Los 2 tornillos de atrás del piso se movieron a (85.5, −39.5) y (144.8, −40).
4. **Cuerpo de Espresso** (`Espresso_Cuerpo_GRANDE.stl`): la ventana de atrás ahora es una **ranura en U abierta hacia arriba**, y tiene los 4 agujeros del piso nuevos. **Imprimirlo después** de validar el frente y la bandeja.
5. **Presillas del módulo de carga** (`Presillas_modulo_carga_x3.stl`): sin probar todavía.

### Cómo se arma
1. Se cablea todo sobre la bandeja: pila, módulo de carga (TP4056+MT3608 en una sola placa), placa del ESP32 y módulo de salidas.
2. Se baja la bandeja por la abertura de atrás, junto con el módulo (están unidos por los cables). El módulo entra en la ranura en U, con la pared quedando entre el marco de afuera y la caja.
3. Se atornilla la bandeja desde abajo con 4 tornillos impresos (`Tornillos_base_x10.stl`).
4. Se pone la tapa trasera del robot: pisa los 2 topes del módulo y lo traba.

### Cableado de la botonera (`Diagrama_botonera.png`)
- **USB-C y latch 1 (encendido):** van directo al módulo de carga. El latch va entre el 5V OUT y el ESP, así carga aunque esté apagado.
- **Latch 2 (música), PAIR y LED:** van por un cable JST de 5 pines que se suelda directo a las patas. El macho del JST va en la placa del ESP.
  - D32 → latch 2
  - D33 → PAIR
  - D13 → pata larga del LED
  - GND común, encadenado con un alambre pelado
  - el quinto pin queda libre
- **En los latches** se usa la pata del medio y una de la punta de la misma fila. Verificar con el tester antes de soldar.

## Pendiente (en orden)
1. Probar los 5 puntos de "Esperando prueba impresa" y ajustar.
2. **Firmware:**
   - Servo de Espresso en D14.
   - Pines nuevos: D32, D33 y D13.
   - Audio: filtro pasa-altos de 150–200 Hz, sample rate de 32–44.1 kHz y un limitador.
3. **Replicar la base en los otros 5 robots:**
   - Ranura del módulo en la pared de atrás. Lumbro es curvo y necesita un marco plano.
   - Una bandeja por cuerpo.
   - Agujeros del piso.
   - Ojo con los postes de la tapa trasera de cada uno: chequear que la bandeja pueda bajar.
   - Lugar para el parlante: el de Afrogatto queda bajo; Narirish y Latella no están verificados.
4. **Diferido:** voz con modelo de tracto vocal (consonantes).

## Visores 3D (artifacts de claude.ai)
- **Base de Espresso:** https://claude.ai/artifact/6gdB6u1fagV4tjbdsEutpU (copia local: `Espresso_base_3D.html`)
- **Cabeza y servo:** https://claude.ai/artifact/5EFFCWxUEbvba6RuwbHSBR
- **Placa base estándar y pines por robot:** https://claude.ai/artifact/6j8uZE4yP4SewBk8BcnP85

## Scripts nuevos en este commit
- `imprimir/Panel_estandar/modulo_salidas.py`: frente y tapa del módulo de salidas.
- `imprimir/Presso/Espresso_grande/espresso_bandeja_base.py`: cuerpo, bandeja, tapa y tornillos.
  - Lee los STL originales de `imprimir/Presso/planchas/`.
  - Revisar las rutas absolutas (`/home/claude/...`) antes de correrlo.
- `escena_base_3d.py`: arma el `.glb` del visor.
- `protoboard_base_esp32.py` y `diagrama_botonera.py`: generan los diagramas de cableado.
