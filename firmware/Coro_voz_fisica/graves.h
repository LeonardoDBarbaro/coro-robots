// graves.h - "bajo grande en parlante chico"
// Un parlante chico NO puede mover las frecuencias mas graves (por debajo de ~120-150 Hz):
// si se las mandas, solo se esfuerza, distorsiona y "cruje", y casi no se escuchan.
// El truco (el mismo de los parlantes de celulares y notebooks):
//   1. sacar lo que el parlante no puede dar (filtro pasa-altos)
//   2. generar armonicos de esas notas graves: el oido "completa" la nota grave aunque no este (fundamental fantasma)
//   3. un poco de cuerpo en 150-250 Hz, donde el parlante todavia rinde
//   4. limitador suave al final

#pragma once
#include <math.h>

struct Biquad {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  void pasaAltos(float f, float q, float fs) {
    float w = 2 * 3.14159265f * f / fs, c = cosf(w), al = sinf(w) / (2 * q), a0 = 1 + al;
    b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  }
  void pasaBajos(float f, float q, float fs) {
    float w = 2 * 3.14159265f * f / fs, c = cosf(w), al = sinf(w) / (2 * q), a0 = 1 + al;
    b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  }
  void campana(float f, float q, float dB, float fs) {
    float A = powf(10, dB / 40), w = 2 * 3.14159265f * f / fs, c = cosf(w), al = sinf(w) / (2 * q), a0 = 1 + al / A;
    b0 = (1 + al * A) / a0; b1 = -2 * c / a0; b2 = (1 - al * A) / a0; a1 = -2 * c / a0; a2 = (1 - al / A) / a0;
  }
  inline float tick(float x) {   // forma transpuesta II
    float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};

class RealceGraves {
 public:
  float corte    = 130;   // Hz: por debajo de esto el parlante no rinde (subilo si cruje, bajalo si es un parlante mas grande)
  float armonicos = 0.8f; // cuanto "bajo fantasma" agregar (0 = nada)
  float cuerpo   = 4;     // dB de refuerzo en ~180 Hz
  float salida   = 1.0f;

  void begin(float fs) {
    this->fs = fs;
    hp1.pasaAltos(corte, 0.707f, fs);
    hp2.pasaAltos(corte, 0.707f, fs);           // dos filtros = corte bien firme (24 dB/octava)
    sub.pasaBajos(corte * 1.2f, 0.707f, fs);    // lo grave que se va a convertir en armonicos
    armHP.pasaAltos(corte, 0.707f, fs);         // los armonicos generados, sin sus propios graves
    armLP.pasaBajos(900, 0.707f, fs);           // y sin agudos sucios
    cuerpoEQ.campana(corte * 1.4f, 1.0f, cuerpo, fs);
  }

  inline float tick(float x) {
    // 2. armonicos: la parte grave pasa por una saturacion suave (crea 2do, 3ro, 4to armonico)
    float g = sub.tick(x);
    float h = g * 3.0f;
    h = h / (1 + fabsf(h));                     // saturacion suave y barata
    h = armLP.tick(armHP.tick(h));
    // 1. + 3. la voz sin lo que el parlante no puede dar, con un poco de cuerpo
    float y = cuerpoEQ.tick(hp2.tick(hp1.tick(x)));
    y += h * armonicos;
    // 4. limitador suave
    y *= salida;
    y = y / (1 + fabsf(y) * 0.6f) * 1.6f;
    if (y > 0.98f) y = 0.98f;
    if (y < -0.98f) y = -0.98f;
    return y;
  }

 private:
  float fs = 22050;
  Biquad hp1, hp2, sub, armHP, armLP, cuerpoEQ;
};
