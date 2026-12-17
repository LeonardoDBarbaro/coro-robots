// voz.h - motor de voz cantada del Coro (v4)
// C++ puro: el MISMO archivo se usa en el ESP32 y en el programa de prueba de Windows.
//
// Sintesis fuente-filtro (como la voz humana):
//   1. FUENTE: pulso glotal (cuerdas vocales, desde tabla) + aire + opcion "robot"
//   2. BOCA: 5 formantes que dicen que vocal es, + resonancia nasal
//   3. CONSONANTES por fases: cierre -> explosion -> aspiracion -> transicion a la vocal
//      (l m n r b d g p t k s f h). "m" sola = tarareo.
//   4. EXPRESION: vibrato vivo, portamento, inestabilidad humana
//   Optimizado para ESP32: nada de seno/coseno por muestra (todo por tabla o cada 16 muestras).

#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

#ifndef PI
#define PI 3.14159265358979f
#endif

static const int VFS = 22050;   // muestras por segundo
static const int CTRL = 16;     // cada cuantas muestras se recalcula la "boca"

inline float vrand() {          // ruido -1..1
  static uint32_t s = 22222;
  s = s * 1664525u + 1013904223u;
  return (int32_t)s / 2147483648.0f;
}
inline float tanhRapida(float x) {
  if (x > 3) return 1;
  if (x < -3) return -1;
  float x2 = x * x;
  return x * (27 + x2) / (27 + 9 * x2);
}

// ======================= PERILLAS DE CADA VOZ =======================
struct Preset {
  const char* nombre;
  const char* registro;
  int   transp;     // semitonos (+12 = una octava arriba)
  float tamano;     // boca: 0.85 grandote .. 1.0 hombre .. 1.2 mujer .. 1.35 nene
  float tension;    // 0 suave/aireada .. 1 tensa/brillante
  float aire;       // soplido 0..0.3
  float vibVel;     // Hz
  float vibProf;    // 0.018 = ~0.3 semitono
  float vibDemora;  // segundos hasta que aparece
  float jitter;     // inestabilidad humana 0..1
  float glide;      // segundos de portamento
  float brillo;     // dB extra en 2.5-3.5 kHz ("formante del cantante")
  float nasal;      // 0..1
  float robot;      // 0 humano .. 1 robot
  float rasgado;    // 0 limpia .. 1 voz rasposa/gutural (subarmonico)
  float zumbido;    // 0 .. 1 bzzz tipo kazoo/membrana
  float lata;       // 0 .. 1 resonancia metalica (voz "dentro de una lata")
  float susurro;    // 0 .. 1 voz susurrada / fantasma
  float temblor;    // 0 .. 1 tremolo rapido del volumen (voz que tiembla)
  float anillo;     // 0 .. 1 modulacion en anillo (voz de dalek / radio)
};

static Preset PRESETS[6] = {
  //  nombre      registro             tr   tam    tens   aire   vVel  vProf   vDem   jit   glide brillo nasal robot  rasg  zumb  lata  susu  temb  anil
  {"Afrogatto", "soprano fantasma",  +12, 1.35f, 0.30f, 0.14f, 6.5f, 0.020f, 0.20f, 0.3f, 0.08f, 2.0f, 0.0f, 0.00f, 0.0f, 0.0f, 0.00f, 0.45f, 0.0f, 0.0f},
  {"Lumbro",    "mezzo de opera",     +7, 1.15f, 0.60f, 0.03f, 5.0f, 0.025f, 0.35f, 0.3f, 0.10f, 9.0f, 0.0f, 0.00f, 0.0f, 0.0f, 0.00f, 0.00f, 0.0f, 0.0f},
  {"Narirish",  "alto kazoo",         +5, 1.08f, 0.70f, 0.00f, 7.5f, 0.012f, 0.05f, 0.5f, 0.06f, 0.0f, 0.9f, 0.00f, 0.0f, 0.9f, 0.00f, 0.00f, 0.35f, 0.0f},
  {"Latella",   "tenor sonador",       0, 1.00f, 0.35f, 0.10f, 4.5f, 0.022f, 0.70f, 0.2f, 0.25f, 4.0f, 0.1f, 0.10f, 0.0f, 0.0f, 0.35f, 0.10f, 0.0f, 0.0f},
  {"Presso",    "baritono rasposo",   -8, 0.90f, 0.80f, 0.02f, 5.0f, 0.016f, 0.35f, 0.5f, 0.05f, 7.0f, 0.0f, 0.00f, 0.50f, 0.10f, 0.00f, 0.00f, 0.0f, 0.0f},
  {"Meka",      "bajo robot",        -15, 0.80f, 0.85f, 0.00f, 0.0f, 0.000f, 0.00f, 0.0f, 0.00f, 3.0f, 0.1f, 0.80f, 0.1f, 0.2f, 0.40f, 0.00f, 0.0f, 0.3f},
};

// ======================= VOCALES =======================
struct Vocal { char c; float f[5], bw[5], db[5]; };
// formantes de vocales del CASTELLANO (voz de hombre; "tamano" los escala para las otras voces)
static const Vocal VOCALES[5] = {
  //        F1    F2    F3    F4    F5        anchos                     niveles dB
  {'a', {700, 1250, 2550, 3300, 3800}, {80, 90, 120, 150, 200}, {0,  -4, -12, -20, -28}},
  {'e', {450, 1900, 2550, 3300, 3800}, {60, 90, 120, 150, 200}, {0,  -4, -10, -20, -28}},
  {'i', {290, 2250, 2950, 3500, 4000}, {50, 90, 120, 150, 200}, {0,  -6,  -8, -18, -26}},
  {'o', {480,  860, 2500, 3300, 3800}, {60, 80, 120, 150, 200}, {0,  -2, -20, -26, -32}},
  {'u', {310,  720, 2400, 3300, 3800}, {50, 70, 120, 150, 200}, {0,  -6, -24, -30, -36}},
};

// ======================= CONSONANTES =======================
// f1-f3: donde esta la boca durante la consonante
// cierre: duracion (s) y cuanta voz suena mientras tanto
// expl: explosion (p t k b d g): duracion, frecuencia y fuerza del "chasquido"
// asp: soplido despues de la explosion (p t k), pasa por la boca
// fric: siseo sostenido (s f): frecuencia y fuerza (dura lo que el cierre)
// trans: cuanto tarda la boca en llegar a la vocal
struct Consonante {
  char c; float f1, f2, f3;
  float cierre, vCierre;
  float expl, explF, explA;
  float asp;
  float fricF, fricA;
  float nasal, trans;
  float vibra;      // Hz de vibracion de la lengua (solo "rr")
};
// pensadas para CANTO LIGADO: la voz casi no se corta (el "soporte" sigue), las consonantes son cortas
static const Consonante CONSONANTES[] = {
  // c    f1    f2    f3   cierre vCierre  expl  explF  explA  asp    fricF  fricA nasal trans  vibra
  {'l', 360, 1100, 2800, 0.050f, 0.85f, 0.000f,    0, 0.0f, 0.000f,    0, 0.00f, 0, 0.050f,  0},
  {'m', 250,  900, 2200, 0.070f, 0.80f, 0.000f,    0, 0.0f, 0.000f,    0, 0.00f, 1, 0.040f,  0},
  {'n', 250, 1600, 2600, 0.060f, 0.80f, 0.000f,    0, 0.0f, 0.000f,    0, 0.00f, 1, 0.040f,  0},
  {'r', 400, 1300, 2400, 0.022f, 0.55f, 0.000f,    0, 0.0f, 0.000f,    0, 0.00f, 0, 0.030f,  0},
  {'R', 420, 1300, 1900, 0.120f, 0.80f, 0.000f,    0, 0.0f, 0.000f,    0, 0.00f, 0, 0.030f, 26},
  {'b', 250,  800, 2200, 0.040f, 0.40f, 0.006f, 1000, 0.25f, 0.000f,   0, 0.00f, 0, 0.040f,  0},
  {'d', 300, 1700, 2600, 0.035f, 0.40f, 0.006f, 3500, 0.25f, 0.000f,   0, 0.00f, 0, 0.045f,  0},
  {'g', 280, 2000, 2600, 0.035f, 0.40f, 0.008f, 2000, 0.25f, 0.000f,   0, 0.00f, 0, 0.050f,  0},
  {'p', 400,  800, 2200, 0.035f, 0.05f, 0.008f,  800, 0.35f, 0.025f,   0, 0.00f, 0, 0.045f,  0},
  {'t', 400, 1800, 2600, 0.030f, 0.05f, 0.008f, 4500, 0.35f, 0.025f,   0, 0.00f, 0, 0.045f,  0},
  {'k', 300, 2000, 2500, 0.030f, 0.05f, 0.012f, 2000, 0.35f, 0.030f,   0, 0.00f, 0, 0.050f,  0},
  {'s', 350, 1700, 2600, 0.080f, 0.05f, 0.000f,    0, 0.0f, 0.000f, 6500, 0.45f, 0, 0.040f,  0},
  {'f', 350, 1100, 2400, 0.070f, 0.05f, 0.000f,    0, 0.0f, 0.000f, 4000, 0.40f, 0, 0.040f,  0},
  {'h', 500, 1500, 2500, 0.000f, 0.00f, 0.000f,    0, 0.0f, 0.050f,    0, 0.00f, 0, 0.040f,  0},
};
static const int NCONS = sizeof(CONSONANTES) / sizeof(CONSONANTES[0]);

inline const Consonante* buscarConsonante(char c) {
  for (int k = 0; k < NCONS; k++) if (CONSONANTES[k].c == c) return &CONSONANTES[k];
  return nullptr;
}
inline int buscarVocal(char c) {
  for (int k = 0; k < 5; k++) if (VOCALES[k].c == c) return k;
  return -1;
}

// ======================= FILTRO =======================
// resonador de 2 polos con pico normalizado a 1
struct Reso {
  float a1 = 0, a2 = 0, g = 0, y1 = 0, y2 = 0;
  void set(float f, float bw) {
    if (f < 50) f = 50;
    if (f > VFS * 0.45f) f = VFS * 0.45f;
    if (bw < 20) bw = 20;
    float r = expf(-PI * bw / VFS);
    float th = 2 * PI * f / VFS;
    a1 = 2 * r * cosf(th);
    a2 = -r * r;
    g = (1 - r) * sqrtf(1 - 2 * r * cosf(2 * th) + r * r);
  }
  inline float tick(float x) {
    float y = g * x + a1 * y1 + a2 * y2;
    y2 = y1; y1 = y;
    return y;
  }
};

// ======================= EL CANTANTE =======================
class Cantante {
 public:
  Preset p;
  float volumen = 0.8f;   // 0..1
  // ataque y suelta de las notas (segundos). En voces graves conviene mas largo: una nota grave
  // que arranca o corta en menos de un ciclo hace "click".
  void envolvente(float ataque, float suelta) {
    kAtaque = 1.0f - expf(-1.0f / (ataque / 3 * VFS));
    kSuelta = 1.0f - expf(-1.0f / (suelta / 3 * VFS));
  }
  float empuje  = 2.0f;   // 1 limpio, 2-3 mas fuerte

  void begin(const Preset& pr) {
    p = pr;
    for (int v = 0; v < 5; v++)
      for (int k = 0; k < 5; k++) ampVocal[v][k] = powf(10.0f, VOCALES[v].db[k] / 20.0f);
    for (int k = 0; k < 5; k++) { F[k] = VOCALES[0].f[k] * p.tamano; B[k] = VOCALES[0].bw[k]; A[k] = ampVocal[0][k]; }
    tensionHecha = -1; brilloHecho = -999; nfHecha = -1;
    ctl = 0;
    control();
  }
  void cambiarPreset(const Preset& pr) { p = pr; }

  // canta una nota MIDI con una silaba: "a", "la", "pa", "sa", "m" (tarareo)...
  void nota(int midi, const char* sil) {
    fObj = 440.0f * powf(2.0f, (midi + p.transp - 69) / 12.0f);
    cons = nullptr; vocal = -1; tarareo = false;
    if (sil && sil[0]) {
      int salto = 1;
      const Consonante* c = buscarConsonante(sil[0]);
      if (sil[0] == 'r' && sil[1] == 'r') { c = buscarConsonante('R'); salto = 2; }   // "rra"
      if (c) {
        cons = c;
        if (sil[salto]) vocal = buscarVocal(sil[salto]);
        else tarareo = true;
      } else {
        vocal = buscarVocal(sil[0]);
      }
    }
    if (vocal < 0) vocal = tarareo ? 4 : 0;
    float tr = cons ? cons->trans : 0.05f;
    kTrans = 1.0f - expf(-(float)CTRL / (tr * VFS / 2.5f));
    if (!sonando) { fGlide = fObj; desdeSilencio = true; }   // entra afinada (antes entraba un poco abajo y sonaba desafinado en ensamble)
    sonando = true;
    t = 0;
  }
  void silencio() { sonando = false; }

  float tick() {
    if (ctl == 0) control();
    if (++ctl >= CTRL) ctl = 0;
    t++;

    // envolventes suaves (por muestra: sin clics)
    float kAv;
    if (trino) kAv = 0.03f;
    else if (avT > av) kAv = desdeSilencio ? kAtaque : 0.006f;   // arranque de nota: suave (sin "click")
    else kAv = sonando ? 0.008f : kSuelta;                          // final de nota: suave
    av += (avT - av) * kAv;
    if (av > 0.9f) desdeSilencio = false;
    aa += (aaT - aa) * 0.01f;
    an += (anT - an) * 0.15f;   // explosion: rapida, es un chasquido
    murm += (murmT - murm) * 0.006f;

    // altura
    fGlide += (fObj - fGlide) * kGlide;
    float f = fGlide * fMod;
    float dt = f / VFS;
    fase += dt;
    if (fase >= 1) {
      fase -= 1;
      impar = !impar;
      shimmer = (1 + vrand() * 0.06f * p.jitter) * (impar ? 1.0f - 0.6f * p.rasgado : 1.0f);
    }

    // cuerdas vocales (tabla)
    float pos = fase * GN;
    int i = (int)pos;
    float fr = pos - i;
    float g = GT[i] + (GT[i + 1] - GT[i]) * fr;
    const float* T = DTL[nivelT];   // tabla sin armonicos por encima de lo que se puede reproducir
    float d = T[i] + (T[i + 1] - T[i]) * fr;
    float src = d;
    if (p.robot > 0) {
      float saw = 2 * fase - 1 - polyblep(fase, dt);
      src = d * (1 - p.robot) - saw * 0.7f * p.robot;
    }
    src *= shimmer;
    if (p.zumbido > 0) src = src * (1 - p.zumbido) + p.zumbido * tanhRapida(src * 4) * 0.8f;  // bzzz
    tilt += (src - tilt) * tiltC;

    // excitacion: voz + aire + aspiracion (la aspiracion pasa por la boca, como una "h")
    float nz = vrand();
    float exc = tilt * av * (1 - 0.6f * p.susurro) + nz * aa * 0.15f;   // con la boca cerrada no hay aire

    // boca + nariz
    float s = 0;
    for (int k = 0; k < 5; k++) s += Ae[k] * R[k].tick(exc);
    float n1 = Rn.tick(exc), n2 = Rn2.tick(exc);
    float sv = s * (1 - 0.35f * nasalNow) + n1 * nasalNow * 0.5f;    // vocal (mas o menos nasal)
    float sm = (n1 + n2 * 0.12f + s * 0.06f) * 1.6f;                          // "mmm": boca cerrada, suena la nariz
    s = sv * (1 - murm) + sm * murm;

    // lata: resonancia metalica AFINADA a la nota (el eco dura exactamente un periodo)
    if (p.lata > 0) {
      int D = (int)(VFS / f + 0.5f);
      if (D > LATA - 1) D = LATA - 1;
      if (D < 2) D = 2;
      int j = lataI - D; if (j < 0) j += LATA;
      float y = s + lataBuf[j] * 0.75f * p.lata;
      lataBuf[lataI] = y;
      if (++lataI >= LATA) lataI = 0;
      s = s * (1 - 0.5f * p.lata) + y * 0.5f * p.lata;
    }

    // volumen parejo SIN "bombeo": la ganancia se CALCULA (no se mide) a partir de la forma de la boca
    // y la nota, asi no reacciona a las consonantes ni llega tarde. (ver predecirNivel)
    gLev += (gPred - gLev) * 0.02f;
    s *= gLev;

    // aire / susurro: SIEMPRE la misma cantidad respecto de la voz, en todas las notas
    // el aire pasa por la MISMA forma de boca que la voz (asi se funde con ella, no es un hiss aparte)
    // y late con cada vibracion de las cuerdas vocales
    if (p.aire + p.susurro > 0) {
      float ain = nz * (0.15f + 0.85f * g);
      float ai = 0;
      for (int k = 0; k < 5; k++) ai += Ae[k] * RA[k].tick(ain);
      airMs += (ai * ai - airMs) * (1.0f / (0.05f * VFS));
      float amt = (p.aire * 0.4f + p.susurro * 0.6f) * av * (1 - murm);
      // 1) aire "pegado" a la nota: la voz modulada por ruido lento -> el soplo queda alrededor de cada
      //    armonico (se escucha como voz aireada, no como un hiss aparte)
      nl1 += (nz - nl1) * kNl;
      nl2 += (nl1 - nl2) * kNl;
      float pegado = s * nl2 * gNl;
      // 2) un poquito de soplo con la forma de la boca, para el "fff" natural
      float suelto = ai * (0.25f / sqrtf(airMs + 1e-7f)) * 0.12f;
      s += (pegado + suelto) * amt;
    }

    // temblor (despues del nivel, si no lo aplanaria)
    if (p.temblor > 0) s *= tremMul;
    // anillo: multiplica por un triangulo a la MISMA frecuencia de la nota (metalico pero afinado)
    if (p.anillo > 0) {
      float tri = 4 * fabsf(fase - 0.5f) - 1;
      s = s * (1 - p.anillo) + s * tri * p.anillo * 2.2f;
    }

    // explosion / siseo (despues del nivel, con volumen propio, sin graves)
    float nh = nz - nzPrev;
    nzPrev = nz;
    s += Rb.tick(nh) * an * 0.45f;

    // robot: baja la resolucion
    if (p.robot > 0.3f) {
      if (p.robot > 0.6f) {   // pocos bits: suena a chip
        float q = 16 + (1 - p.robot) * 60;
        s = floorf(s * q + 0.5f) / q;
      }
    }

    // limitador: fuerte pero nunca satura
    float out = tanhRapida(s * empuje) * limGain * (volumen > 1 ? 1 : volumen);
    if (out > 0.98f) out = 0.98f;
    if (out < -0.98f) out = -0.98f;
    return out;
  }

 private:
  static const int GN = 512;
  float GT[GN + 2], DT[GN + 2];
  // tablas "limpias": la misma onda pero con menos armonicos, para notas agudas.
  // sin esto, en notas agudas los armonicos se "doblan" y suenan notas falsas (chillon y desafinado)
  static const int NT = 7;
  float DTL[NT][GN + 2];
  int nivelT = 0;
  float magS2[129] = {0};   // energia de cada armonico de las cuerdas vocales
  int ctlCnt = 0;

  // respuesta compleja de un resonador en z = e^{-jw}
  static inline void resp(const Reso& R, float zr, float zi, float z2r, float z2i, float& re, float& im) {
    float dr = 1 - R.a1 * zr - R.a2 * z2r;
    float di = -R.a1 * zi - R.a2 * z2i;
    float den = dr * dr + di * di + 1e-12f;
    re = R.g * dr / den;
    im = -R.g * di / den;
  }

  // calcula cuanta energia va a tener la voz con esta boca y esta nota, y la ganancia para llevarla al nivel fijo
  void predecirNivel(float f0) {
    int H = (int)(VFS * 0.45f / f0);
    if (H > 60) H = 60;
    if (H > (128 >> nivelT)) H = 128 >> nivelT;
    float w0 = 2 * PI * f0 / VFS, cw = cosf(w0), sw = sinf(w0);
    float zr = 1, zi = 0, q = 1 - tiltC, E = 0;
    float kN = 1 - 0.35f * nasalNow, nN = 0.5f * nasalNow;
    for (int h = 1; h <= H; h++) {
      float nr = zr * cw + zi * sw, ni = zi * cw - zr * sw;
      zr = nr; zi = ni;
      float z2r = zr * zr - zi * zi, z2i = 2 * zr * zi;
      float orR = 0, orI = 0, re, im;
      for (int k = 0; k < 5; k++) { resp(R[k], zr, zi, z2r, z2i, re, im); orR += Ae[k] * re; orI += Ae[k] * im; }
      float n1r, n1i, n2r, n2i;
      resp(Rn, zr, zi, z2r, z2i, n1r, n1i);
      resp(Rn2, zr, zi, z2r, z2i, n2r, n2i);
      float svR = orR * kN + n1r * nN, svI = orI * kN + n1i * nN;
      float smR = (n1r + 0.12f * n2r + 0.06f * orR) * 1.6f, smI = (n1i + 0.12f * n2i + 0.06f * orI) * 1.6f;
      float vR = svR * (1 - murm) + smR * murm, vI = svI * (1 - murm) + smI * murm;
      float T2 = tiltC * tiltC / (1 - 2 * q * zr + q * q);
      float sawA = 0.7f * p.robot * 2 / (PI * h);
      float S2 = magS2[h] * (1 - p.robot) * (1 - p.robot) + sawA * sawA;
      E += S2 * T2 * (vR * vR + vI * vI);
    }
    float L = p.lata, kL = (1 - 0.5f * L) + 0.5f * L / (1 - 0.75f * L);
    E *= kL * kL;
    float g = 0.25f / sqrtf(E * 0.5f + 1e-9f);
    if (g > 40) g = 40;
    gPred = g;
  }
  float ampVocal[5][5];
  Reso R[5], RA[5], Rn, Rn2, Rb;
  float F[5], B[5], A[5], Ae[5] = {0};
  float fObj = 220, fGlide = 220, fMod = 1, fase = 0, tilt = 0, shimmer = 1;
  float vibFase = 0, vibVar = 0, vibProfVar = 1, deriva = 0;
  float av = 0, aa = 0, an = 0, avT = 0, aaT = 0, anT = 0;
  float nl1 = 0, nl2 = 0, kNl = 0.05f, gNl = 10, airMs = 0.01f, tremMul = 1, tremFase = 0, anFase = 0;
  float kAtaque = 0.006f, kSuelta = 0.008f;
  bool desdeSilencio = false;
  float nasalNow = 0, murm = 0, murmT = 0, gPred = 2.5f, gLev = 2.5f, nzPrev = 0;
  static const int LATA = 1024;
  float lataBuf[LATA] = {0};
  int lataI = 0;
  bool impar = false;
  float kGlide = 0.001f, tiltC = 0.6f, kTrans = 0.1f, limGain = 1, brilloLin = 1, brilloOscuro = 1;
  float tensionHecha = -1, brilloHecho = -999, nfHecha = -1;
  long t = 0;
  const Consonante* cons = nullptr;
  int vocal = 0;
  bool tarareo = false, sonando = false, pleno = false, trino = false;
  int ctl = 0;
  uint32_t holdCnt = 0;
  float hold = 0;

  static inline float polyblep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1; }
    if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
    return 0;
  }

  // tabla del pulso glotal (Rosenberg) y su derivada normalizada
  void armarGlotal() {
    float oq = 0.75f - 0.4f * p.tension;
    float Tp = 0.7f * oq, Tn = 0.3f * oq;
    for (int i = 0; i <= GN + 1; i++) {
      float ph = (float)(i % GN) / GN;
      float g;
      if (ph < Tp) g = 0.5f * (1 - cosf(PI * ph / Tp));
      else if (ph < Tp + Tn) g = cosf(0.5f * PI * (ph - Tp) / Tn);
      else g = 0;
      GT[i] = g;
    }
    float norma = (2 * Tn / PI) * GN;
    for (int i = 0; i <= GN; i++) DT[i] = (GT[i + 1] - GT[i]) * norma;
    DT[GN + 1] = DT[1];
    // descomponer en armonicos (una vez) y rearmar con 128, 64, 32, 16, 8, 4, 2 armonicos
    static float SN[GN];
    static bool snHecho = false;
    if (!snHecho) { for (int i = 0; i < GN; i++) SN[i] = sinf(2 * PI * i / GN); snHecho = true; }
    static float ca[129], cb[129];
    for (int h = 1; h <= 128; h++) {
      float a = 0, b = 0;
      for (int n = 0; n < GN; n++) {
        int ic = (h * n + GN / 4) % GN, is = (h * n) % GN;
        a += DT[n] * SN[ic];
        b += DT[n] * SN[is];
      }
      ca[h] = a * 2 / GN; cb[h] = b * 2 / GN;
      magS2[h] = ca[h] * ca[h] + cb[h] * cb[h];
    }
    for (int L = 0; L < NT; L++) {
      int H = 128 >> L;
      for (int n = 0; n < GN; n++) {
        float v = 0;
        for (int h = 1; h <= H; h++) v += ca[h] * SN[(h * n + GN / 4) % GN] + cb[h] * SN[(h * n) % GN];
        DTL[L][n] = v;
      }
      DTL[L][GN] = DTL[L][0];
      DTL[L][GN + 1] = DTL[L][1];
    }
    tensionHecha = p.tension;
  }

  // cada 16 muestras: vibrato, hacia donde va la boca, cuanta voz y cuanto ruido
  void control() {
    if (p.tension != tensionHecha) armarGlotal();
    if (p.brillo != brilloHecho) { brilloLin = powf(10.0f, p.brillo / 20.0f); brilloOscuro = powf(10.0f, p.brillo * 0.3f / 20.0f); brilloHecho = p.brillo; }
    tiltC = 0.3f + 0.65f * p.tension;
    float gl = p.glide > 0.12f ? 0.12f : p.glide;   // tope: con notas rapidas no llega a la nota y desafina
    kGlide = 1.0f - expf(-1.0f / (gl * 0.25f * VFS + 1.0f));   // glide = tiempo en llegar a la nota
    limGain = 1.0f / tanhRapida(empuje);
    {   // ancho del "aire pegado": ~15% de la nota, para que quede junto a cada armonico
      float bwN = fGlide * 0.15f;
      if (bwN < 30) bwN = 30;
      kNl = 1.0f - expf(-2 * PI * bwN / VFS);
      gNl = 1.8f / sqrtf(kNl * 0.5f);   // compensa: mas angosto = menos energia
    }
    {   // que tabla usar segun lo aguda que sea la nota
      float fmax = fGlide * 1.1f;
      int L = 0;
      while (L < NT - 1 && (128 >> L) * fmax > VFS * 0.45f) L++;
      nivelT = L;
    }

    // vibrato vivo
    float ts = (float)t / VFS;
    float x = (ts - p.vibDemora) / 0.5f;
    x = x < 0 ? 0 : (x > 1 ? 1 : x);
    x = x * x * (3 - 2 * x);
    float vida = 1 - p.robot;
    vibVar = vibVar * 0.995f + vrand() * 0.02f * vida;
    vibProfVar = vibProfVar * 0.99f + 0.01f + vrand() * 0.02f * vida;
    if (vibProfVar < 0.7f) vibProfVar = 0.7f;
    if (vibProfVar > 1.3f) vibProfVar = 1.3f;
    vibFase += 2 * PI * (p.vibVel + vibVar) * CTRL / VFS;
    if (vibFase > 2 * PI) vibFase -= 2 * PI;
    float vs = sinf(vibFase) + 0.15f * vida * sinf(2 * vibFase + 0.7f);
    deriva = deriva * 0.992f + vrand() * 0.00016f * p.jitter;
    fMod = (1 + p.vibProf * vibProfVar * x * vs) * (1 + deriva);
    tremFase += 2 * PI * 9.0f * CTRL / VFS;
    if (tremFase > 2 * PI) tremFase -= 2 * PI;
    tremMul = 1 - p.temblor * 0.5f * (1 + sinf(tremFase));

    // objetivo: la vocal
    float tf[5], tb[5], ta[5];
    for (int k = 0; k < 5; k++) {
      tf[k] = VOCALES[vocal].f[k] * p.tamano;
      // en notas agudas los armonicos quedan muy separados: si un formante es angosto, segun la nota un armonico
      // cae justo encima (suena chillon, sin aire) o no (suena suave). Ensanchar los formantes empareja eso.
      tb[k] = VOCALES[vocal].bw[k] + (fGlide > 250 ? (fGlide - 250) * 0.6f : 0);
      ta[k] = ampVocal[vocal][k] * ((k == 2 || k == 3) ? (vocal >= 3 ? brilloOscuro : brilloLin) : 1.0f);
    }
    float vT = 1, asT = 0, nT = 0, nf = 0, nas = p.nasal, kF = kTrans, mT = 0;
    bool esPleno = true;

    // consonante por fases
    if (cons) {
      const Consonante& c = *cons;
      float t1 = c.cierre, t2 = t1 + c.expl, t3 = t2 + c.asp;
      if (tarareo || ts < t1) {                 // cierre (o tarareo sostenido)
        tf[0] = c.f1 * p.tamano; tf[1] = c.f2 * p.tamano; tf[2] = c.f3 * p.tamano;
        vT = tarareo ? 1.0f : c.vCierre;
        if (c.vibra > 0) vT = 0.15f + 0.45f * (cosf(2 * PI * c.vibra * ts) > 0 ? 1.0f : 0.0f);   // rrrr
        if (c.nasal > nas) nas = c.nasal;
        if (c.nasal > 0) mT = 1;
        if (c.fricA > 0) { nT = c.fricA; nf = c.fricF; }
        kF = 0.12f;
        esPleno = tarareo;   // el "mmm" sostenido tambien se empareja de volumen
      } else if (ts < t2) {                      // explosion
        tf[0] = c.f1 * p.tamano; tf[1] = c.f2 * p.tamano; tf[2] = c.f3 * p.tamano;
        vT = c.vCierre; nT = c.explA; nf = c.explF;
        kF = 0.12f; esPleno = false;
      } else if (ts < t3) {                      // aspiracion: la boca ya va hacia la vocal
        vT = 0; asT = 1; esPleno = false;
      } else if (ts < t3 + c.trans) {
        esPleno = false;
      }
    }
    trino = cons && cons->vibra > 0 && ts < cons->cierre;
    if (!sonando) { vT = 0; asT = 0; nT = 0; esPleno = false; }


    for (int k = 0; k < 5; k++) {
      F[k] += (tf[k] - F[k]) * kF;
      B[k] += (tb[k] - B[k]) * kF;
      A[k] += (ta[k] - A[k]) * kF;
      R[k].set(F[k], B[k]);
      RA[k].a1 = R[k].a1; RA[k].a2 = R[k].a2; RA[k].g = R[k].g;
      // compensa la caida natural de agudos de la fuente: sin esto F2 (lo que distingue e/i/o/u) queda tapado
      float e = F[k] / 500.0f;
      if (e < 1) e = 1;
      if (e > 3) e = 3;   // sin pasarse: si no, las agudas quedan chillonas
      Ae[k] = A[k] * e;
    }
    Rn.set(260 * p.tamano, 100);
    Rn2.set(2200 * p.tamano, 300);
    if (nf > 0 && nf != nfHecha) { Rb.set(nf, nf < 1500 ? 1500.0f : nf * 0.6f); nfHecha = nf; }
    nasalNow += (nas - nasalNow) * 0.25f;
    avT = vT; aaT = asT; anT = nT; murmT = mT;
    if ((ctlCnt++ & 1) == 0) predecirNivel(fGlide * fMod);
    pleno = esPleno && av > 0.8f;
  }
};

// ======================= MELODIAS (originales) =======================
struct NotaM { int8_t m; uint8_t pulsos; const char* sil; };   // m = 0: silencio

static const NotaM MELODIA[] = {
  {60, 2, "a"},  {64, 1, "ma"}, {67, 1, "ri"}, {72, 3, "po"}, {0, 1, ""},
  {71, 1, "sa"}, {69, 1, "ka"}, {67, 2, "lu"}, {65, 1, "te"}, {64, 1, "na"}, {62, 3, "do"}, {0, 1, ""},
  {60, 2, "m"},  {62, 1, "m"},  {64, 1, "m"},  {65, 2, "fa"}, {64, 1, "ti"}, {62, 1, "ge"}, {67, 4, "lo"}, {0, 1, ""},
  {72, 2, "ha"}, {71, 1, "le"}, {69, 1, "bu"}, {67, 2, "ka"}, {65, 1, "pe"}, {64, 1, "rra"},
  {62, 2, "do"}, {59, 1, "ri"}, {60, 5, "a"},  {0, 3, ""},
};
static const int NMELODIA = sizeof(MELODIA) / sizeof(MELODIA[0]);

// prueba de consonantes: todas, una por una, sobre la misma nota
static const NotaM PRUEBA[] = {
  {64, 2, "a"},  {64, 2, "la"}, {64, 2, "ma"}, {64, 2, "na"}, {64, 2, "ra"},
  {64, 2, "ba"}, {64, 2, "da"}, {64, 2, "ga"}, {64, 2, "pa"}, {64, 2, "ta"},
  {64, 2, "ka"}, {64, 2, "sa"}, {64, 2, "fa"}, {64, 2, "ha"}, {64, 2, "rra"}, {64, 3, "m"}, {0, 3, ""},
};
static const int NPRUEBA = sizeof(PRUEBA) / sizeof(PRUEBA[0]);

class Secuencia {
 public:
  float tempo = 0.42f;   // segundos por pulso
  int modo = 0;          // 0 melodia, 1 prueba de consonantes
  char vocalPrueba = 'a';   // en la prueba: con que vocal van las consonantes (a e i o u)
  char silBuf[4];
  int i = 0;
  long resta = 0;
  void reiniciar() { i = 0; resta = 0; }
  void tick(Cantante& c) {
    if (--resta > 0) return;
    const NotaM* m = modo ? PRUEBA : MELODIA;
    int n = modo ? NPRUEBA : NMELODIA;
    if (i >= n) i = 0;
    const char* sil = m[i].sil;
    if (modo) {   // cambia la vocal de la silaba por la elegida
      strncpy(silBuf, sil, 3); silBuf[3] = 0;
      int L = strlen(silBuf);
      if (L > 0 && buscarVocal(silBuf[L - 1]) >= 0) silBuf[L - 1] = vocalPrueba;
      sil = silBuf;
    }
    if (m[i].m == 0) c.silencio(); else c.nota(m[i].m, sil);
    resta = (long)(m[i].pulsos * tempo * VFS);
    i = (i + 1) % n;
  }
};
