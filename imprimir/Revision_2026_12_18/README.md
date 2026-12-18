# Coro de robots · piezas del 18/12/2026

Esta carpeta reemplaza únicamente las piezas indicadas. Para las demás, usar las carpetas originales de cada robot. Los STL están en milímetros.

## Montaje

- Espresso usa la bandeja v2, la cabeza grande v11 D30 y las guías U V2. La pila queda a la izquierda. Dejar 2 mm bajo el amplificador si sobresale 5 mm y comprobar en seco. La placa de referencia tiene 1,6 mm de espesor.
- En Comunes, elegir un frente de pulsadores (015 o 025) y la contratapa original. Usar la tira de 2 mm del controlador de carga y elegir un capuchón para el USB-C. Los tornillos entran por debajo del piso y roscan en la bandeja.
- Afrogatto tiene su propia bandeja y piso integrado. Verificar el montaje antes de replicar el conjunto. Los demás robots tienen actualizaciones de cuello e imanes, sin bandejas nuevas en esta revisión.
- Usar un anillo por robot. En Espresso el estándar mide 36 mm por fuera y las opciones 40 y 44 mm. El lado plano de Lumbro sigue el recorte de la cabeza. Las pruebas de rosca y anillo de Espresso son muestras cortas.

## Imanes 6 x 3 mm para el coro | 18/12/2026
Esta revisión reemplaza los alojamientos y las pruebas anteriores. Después de escalar cualquier robot, rehacer el alojamiento a diámetro 6,2 mm y profundidad 3,0 mm para el imán nominal de diámetro 6 mm y espesor 3 mm. Seis huecos laterales para La Gotita. El asiento plano se conserva en los últimos 0,25 mm.
Primero imprimir Prueba_6x3_Arriba_y_Lateral.stl sin rotar, a 0,2 mm sin soportes. Ambos huecos tienen la misma medida. Probar en seco. Si el imán queda levantado, medir espesor y comprobar rebabas antes de pegar. Comprobar polaridad y cierre antes de aplicar adhesivo lateral.
Espresso usa cuerpo v2 y cabeza grande v11 D30. Conservar bandeja, guías, anillos y módulo de salida. Cambiar ambas tapas junto con sus contrapartes.
El paquete completo contiene solo las piezas afectadas y dos pruebas. Afrogatto usa cuerpo integrado y tapa, con ocho alojamientos. Los otros cinco modelos llevan 16 cada uno. Meka requiere utilizar la cabeza y su tapa nuevas juntas por la reubicación simétrica de dos pares y el refuerzo interior. Su cuerpo y tapa del cuerpo conservan las posiciones. Las cabezas de Narirish, Lumbro y Meka incluyen el cuello D30. Latella mantiene su carcasa de motor.
Verificación digital de las 22 mallas de producción y de los 88 asientos con cilindros nominales de 6 x 3 mm. Pendiente el montaje físico, incluido el espacio de accesorios internos en Meka.

## Regeneración

Con Git LFS descargado, instalar las dependencias de fuentes/requirements.txt y ejecutar python fuentes/generar.py desde esta carpeta. La salida intermedia y final queda en generado/. Las piezas comunes del panel son STL de entrada. Los visores y los dibujos de montaje son referencias anteriores al ajuste de imanes y guías.
