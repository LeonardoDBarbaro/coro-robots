# Coro

Seis robots cantantes impresos en 3D, cada uno con un ESP32, que cantan juntos como un coro. Se manejan desde una cajita maestra (ESP32-S3) conectada a la compu, que les manda las notas por ESP-NOW. Cada robot también funciona solo como parlante Bluetooth.

| Robot | Color | Qué hace la cabeza | Pieza principal |
|---|---|---|---|
| Afrogatto | blanco | Niebla bajo la cúpula | Atomizador ultrasónico + frasco impreso |
| Lumbro | verde | Faro de 11 LEDs | LEDs amarillos 5 mm en matriz diagonal |
| Narirish | azul | Nariz-globo que se infla | Bomba y válvula de un tensiómetro de muñeca |
| Latella | violeta | Estrellas que giran (cuna de luna) | Servo 360° |
| Presso | rojo | Medidor con aguja | Servo SG90 |
| Meka | amarillo | Pantalla en la cara | TFT ILI9341 SPI |

## Carpetas

- `imprimir/` — archivos listos para la Bambu A1: un `.3mf` por robot con las planchas armadas, y los STL sueltos en `planchas/` (la carpeta dice el color de filamento).
- `firmware/` — programas para el ESP32. `prueba_cuerpo/` prueba el cuerpo sin la cabeza: sonido, botones y LED.
- `electronica/` — plano de la placa principal armada a mano (vista de componentes y lado del cobre), conexiones, visor 3D de la placa y diagrama de LEDs de Lumbro.
- `modelos/` — archivos de Blender (montajes con el hardware adentro, despiece y placa).
- `imagenes/` — renders de cada robot.
- `docs/` — lista de compras y visor 3D de los seis robots.

## Electrónica (igual en los seis cuerpos)

- ESP32 DevKit V1 de 30 pines (ESP32-WROOM-32) en zócalos hembra.
- Amplificador MAX98357A: LRC → GPIO25, BCLK → GPIO26, DIN → GPIO27.
- Parlante 66 × 66 mm, 4 Ω.
- Batería 18650 → J5019 (regulado a 5,0 V) → pulsador de encendido → placa.
- Carga por conector USB-C de panel soldado a IN+/IN– del J5019.
- Botonera trasera: BTN2 → GPIO32, PAIR → GPIO33, LED de estado → GPIO13 (330 Ω).
- Capacitor de 1000 µF entre 5V y GND.
- Cabeza: dos conectores JST micro de 5 pines (5V, GND, S1–S8). S1 = GPIO23, S2 = GPIO22, S3 = GPIO21, S4 = GPIO17, S5 = GPIO16, S6 = GPIO4, S7 = GPIO2, S8 = GPIO15.

## Impresión

- PLA o PETG, capa 0,2 mm, 3 perímetros, relleno 15–20 %.
- Compensación de pata de elefante 0,1–0,15 mm (las caras con LEDs y cuencas de ojos apoyan en la cama).
- Soportes de árbol solo donde el 3MF los tiene activados (cuerpos y cabezas).
- Frasco de Afrogatto en PETG, 4 paredes y 6 capas de fondo.

## Estado

- [x] Diseño de los seis robots
- [x] Lumbro y Presso impresos
- [ ] Prueba del cuerpo (ESP32 + sonido + botones)
- [ ] Placas de las cabezas
- [ ] Firmware de robots (modo coro y modo parlante Bluetooth)
- [ ] Cajita maestra y página de control
