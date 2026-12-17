// tracto.h - voz por MODELO FISICO del tracto vocal (como "Pink Trombone" de Neil Thapen, licencia MIT)
// En vez de imitar el sonido, se simula el tubo de la boca: 44 tramitos de distinto ancho por donde viajan
// las ondas, mas la nariz. Las consonantes salen "solas" al cerrar la boca de verdad: la m cierra los labios
// y abre la nariz, la d cierra con la lengua y al soltarla aparece el golpe, la s estrecha y hace turbulencia...
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

// ------------------------- cuerdas vocales (modelo LF) -------------------------
struct Glotis {
  float fs = 22050, frecuencia = 440, tension = 0.6f, intensidad = 0, loudness = 1;
  float tiempo = 0, largo = 1.0f / 440;
  float alpha, E0, epsilon, shift, Delta, Te, omega;
  uint32_t sem = 1;
  float ruido() { sem = sem * 1664525u + 1013904223u; return (int32_t)sem / 2147483648.0f; }

  void forma() {
    float Rd = clampf(3 * (1 - tension), 0.5f, 2.7f);
    float Ra = -0.01f + 0.048f * Rd, Rk = 0.224f + 0.118f * Rd;
    float Rg = (Rk / 4) * (0.5f + 1.2f * Rk) / (0.11f * Rd - Ra * (0.5f + 1.2f * Rk));
    float Ta = Ra, Tp = 1 / (2 * Rg);
    Te = Tp + Tp * Rk;
    epsilon = 1 / Ta; shift = expf(-epsilon * (1 - Te)); Delta = 1 - shift;
    float rhs = ((1 / epsilon) * (shift - 1) + (1 - Te) * shift) / Delta;
    float lower = -(Te - Tp) / 2 + rhs, upper = -lower;
    omega = 3.14159265f / Tp;
    float s = sinf(omega * Te);
    float y = -3.14159265f * s * upper / (Tp * 2);
    alpha = logf(y) / (Tp / 2 - Te);
    E0 = -1 / (s * expf(alpha * Te));
    loudness = powf(tension, 0.25f);
  }
  // devuelve la onda glotal + el aire (aspiracion)
  float tick(float& aire) {
    tiempo += 1 / fs;
    if (tiempo > largo) { tiempo -= largo; largo = 1 / frecuencia; forma(); }
    float t = tiempo / largo, v;
    if (t > Te) v = (-expf(-epsilon * (t - Te)) + shift) / Delta;
    else v = E0 * expf(alpha * t) * sinf(omega * t);
    float mod = 0.1f + 0.2f * fmaxf(0, sinf(6.2831853f * t));   // el aire late con las cuerdas
    aire = intensidad * (1 - sqrtf(tension)) * mod * ruido() * (0.2f + 0.02f * ruido());
    return v * intensidad * loudness;
  }
};

// ------------------------- tracto (boca + nariz) -------------------------
struct Tracto {
  static const int NMAX = 44, NNMAX = 28;
  int NN = 28;
  int n = 44, bladeStart = 10, tipStart = 32, lipStart = 39, noseStart = 17;
  float R[NMAX], L[NMAX], refl[NMAX + 1], nuevaRefl[NMAX + 1], jR[NMAX + 1], jL[NMAX + 1];
  float diam[NMAX], reposo[NMAX], objetivo[NMAX], A[NMAX];
  float nR[NNMAX], nL[NNMAX], nJR[NNMAX + 1], nJL[NNMAX + 1], nRefl[NNMAX + 1], nDiam[NNMAX], nA[NNMAX];
  float reflIzq = 0, reflDer = 0, reflNariz = 0, nReflIzq = 0, nReflDer = 0, nReflNariz = 0;
  float glotalRefl = 0.75f, labioRefl = -0.85f, velo = 0.01f, salidaLabio = 0, salidaNariz = 0;

  void begin(int largo) {
    n = largo;
    NN = (int)(28 * n / 44.0f + 0.5f);   // la nariz en proporcion
    bladeStart = (int)(10 * n / 44.0f + 0.5f); tipStart = (int)(32 * n / 44.0f + 0.5f);
    lipStart = (int)(39 * n / 44.0f + 0.5f); noseStart = n - NN + 1;
    for (int i = 0; i < n; i++) {
      float d = (i < 7 * n / 44.0f - 0.5f) ? 0.6f : (i < 12 * n / 44.0f ? 1.1f : 1.5f);
      diam[i] = reposo[i] = objetivo[i] = d; R[i] = L[i] = 0;
    }
    for (int i = 0; i <= n; i++) refl[i] = nuevaRefl[i] = jR[i] = jL[i] = 0;
    for (int i = 0; i < NN; i++) {
      float d = 2 * ((float)i / NN);
      d = (d < 1) ? 0.4f + 1.6f * d : 0.5f + 1.5f * (2 - d);
      d = fminf(d, 1.9f);
      nDiam[i] = d; nR[i] = nL[i] = 0;
    }
    for (int i = 0; i <= NN; i++) nJR[i] = nJL[i] = nRefl[i] = 0;
    calcRefl(); calcNariz();
    nDiam[0] = velo;
  }
  void calcRefl() {
    for (int i = 0; i < n; i++) A[i] = diam[i] * diam[i];
    for (int i = 1; i < n; i++) {
      refl[i] = nuevaRefl[i];
      nuevaRefl[i] = (A[i] == 0) ? 0.999f : (A[i - 1] - A[i]) / (A[i - 1] + A[i]);
    }
    reflIzq = nReflIzq; reflDer = nReflDer; reflNariz = nReflNariz;
    float suma = A[noseStart] + A[noseStart + 1] + nA[0];
    nReflIzq = (2 * A[noseStart] - suma) / suma;
    nReflDer = (2 * A[noseStart + 1] - suma) / suma;
    nReflNariz = (2 * nA[0] - suma) / suma;
  }
  void calcNariz() {
    for (int i = 0; i < NN; i++) nA[i] = nDiam[i] * nDiam[i];
    for (int i = 1; i < NN; i++) nRefl[i] = (nA[i - 1] - nA[i]) / (nA[i - 1] + nA[i]);
  }
  // mueve la boca hacia el objetivo (dt en segundos)
  void moldear(float dt) {
    float cant = dt * 35.0f;   // velocidad de los musculos (cantando se articula rapido y limpio)
    for (int i = 0; i < n; i++) {
      float d = diam[i], o = objetivo[i];
      float lento = (i < noseStart) ? 0.8f : (i >= tipStart ? 1.0f : 0.8f + 0.2f * (i - noseStart) / (tipStart - noseStart));
      if (d < o) diam[i] = fminf(d + cant * lento, o);       // abrir: un poco mas lento
      else if (d > o) diam[i] = fmaxf(d - cant * 2, o);      // cerrar: rapido
    }
    float v = nDiam[0];
    if (v < velo) nDiam[0] = fminf(v + cant * 1.0f, velo); else if (v > velo) nDiam[0] = fmaxf(v - cant * 0.4f, velo);   // la nariz se abre rapido: la m/n suenan enseguida
    nA[0] = nDiam[0] * nDiam[0];
    calcRefl();
  }
  void paso(float glotal, float lambda) {
    jR[0] = L[0] * glotalRefl + glotal;
    jL[n] = R[n - 1] * labioRefl;
    for (int i = 1; i < n; i++) {
      float r = refl[i] * (1 - lambda) + nuevaRefl[i] * lambda;
      float w = r * (R[i - 1] + L[i]);
      jR[i] = R[i - 1] - w; jL[i] = L[i] + w;
    }
    int i = noseStart;
    float r = nReflIzq * (1 - lambda) + reflIzq * lambda;
    jL[i] = r * R[i - 1] + (1 + r) * (nL[0] + L[i]);
    r = nReflDer * (1 - lambda) + reflDer * lambda;
    jR[i] = r * L[i] + (1 + r) * (R[i - 1] + nL[0]);
    r = nReflNariz * (1 - lambda) + reflNariz * lambda;
    nJR[0] = r * nL[0] + (1 + r) * (L[i] + R[i - 1]);
    for (int k = 0; k < n; k++) { R[k] = jR[k] * 0.999f; L[k] = jL[k + 1] * 0.999f; }
    salidaLabio = R[n - 1];
    nJL[NN] = nR[NN - 1] * labioRefl;
    for (int k = 1; k < NN; k++) {
      float w = nRefl[k] * (nR[k - 1] + nL[k]);
      nJR[k] = nR[k - 1] - w; nJL[k] = nL[k] + w;
    }
    for (int k = 0; k < NN; k++) { nR[k] = nJR[k] * 0.999f; nL[k] = nJL[k + 1] * 0.999f; }
    salidaNariz = nR[NN - 1];
  }
  // turbulencia en una estrechez (s, f, explosion de t/k/p)
  void turbulencia(float ruido, float indice, float d) {
    if (indice < 2 || indice > n) return;
    if (d <= 0) return;
    float fino = clampf(8 * (0.7f - d), 0, 1), abierto = clampf(30 * (d - 0.3f), 0, 1);
    int i = (int)indice; float delta = indice - i;
    float r0 = ruido * (1 - delta) * fino * abierto / 2, r1 = ruido * delta * fino * abierto / 2;
    if (i + 1 < n) { R[i + 1] += r0; L[i + 1] += r0; }
    if (i + 2 < n) { R[i + 2] += r1; L[i + 2] += r1; }
  }
};

// volumen de cada vocal en cada nota (medido): con esto todas las silabas suenan igual de fuerte
static const float TABLA_NIVEL[5][31] = {   // a e i o u, notas 40..100 de a 2
  {1.59f, 1.55f, 1.32f, 1.34f, 1.00f, 1.01f, 1.08f, 0.80f, 0.56f, 0.83f, 0.93f, 0.70f, 0.69f, 0.43f, 0.28f, 0.45f, 0.64f, 0.88f, 0.82f, 0.63f, 0.34f, 0.43f, 0.82f, 1.15f, 0.97f, 0.47f, 0.48f, 0.46f, 0.78f, 0.83f, 0.72f},
  {1.46f, 1.11f, 0.71f, 1.18f, 1.42f, 1.29f, 1.00f, 0.63f, 0.37f, 0.73f, 1.28f, 1.98f, 1.64f, 2.16f, 1.83f, 1.47f, 1.66f, 1.49f, 0.62f, 1.19f, 0.80f, 0.65f, 1.89f, 1.48f, 0.31f, 0.57f, 0.39f, 0.31f, 1.00f, 1.01f, 0.76f},
  {1.10f, 0.74f, 0.50f, 0.87f, 1.64f, 2.63f, 3.75f, 4.79f, 5.46f, 5.67f, 5.10f, 4.18f, 3.99f, 3.86f, 3.25f, 2.84f, 2.69f, 1.39f, 1.82f, 3.24f, 1.00f, 0.86f, 2.88f, 3.65f, 1.28f, 1.42f, 0.47f, 0.41f, 1.27f, 1.36f, 0.74f},
  {1.78f, 1.68f, 1.61f, 1.53f, 1.40f, 1.35f, 1.35f, 1.36f, 1.19f, 1.08f, 0.93f, 0.88f, 0.90f, 1.32f, 1.62f, 1.77f, 1.59f, 1.16f, 0.74f, 1.68f, 2.70f, 3.64f, 3.19f, 3.47f, 2.52f, 1.25f, 2.79f, 1.79f, 2.36f, 1.66f, 1.13f},
  {1.90f, 1.85f, 1.81f, 1.79f, 1.76f, 1.68f, 1.58f, 1.49f, 1.54f, 1.69f, 1.86f, 2.17f, 2.85f, 3.23f, 3.31f, 2.93f, 1.96f, 2.07f, 4.99f, 5.95f, 7.13f, 7.26f, 5.80f, 5.99f, 4.40f, 3.71f, 7.41f, 2.74f, 3.95f, 2.32f, 1.60f},
};

static float nivelDe(char v, float midi) {
  int iv = v == 'a' ? 0 : v == 'e' ? 1 : v == 'i' ? 2 : v == 'o' ? 3 : 4;
  float x = clampf((midi - 40) / 2, 0, 29.999f);
  int i = (int)x; float q = x - i;
  return TABLA_NIVEL[iv][i] * (1 - q) + TABLA_NIVEL[iv][i + 1] * q;
}

// ------------------------- el cantante -------------------------
class CantanteFisico {
 public:
  float fs = 22050;
  float tension = 0.6f, vibProf = 0.012f, vibVel = 5.5f, volumen = 1.0f;
  int largoTracto = 19;   // el tubo corre UNA vez por muestra: 19 tramitos = como 38 al doble de velocidad (voz femenina)

  void begin(float fs_) {
    fs = fs_; g.fs = fs; tr.begin(largoTracto);
    vocal('a'); for (int i = 0; i < tr.n; i++) tr.diam[i] = tr.objetivo[i];
    g.forma();
  }
  // silaba: "la", "ma", "no", "da", "ta", "sa", "pa", "ka", "ba", "fa", "a"...
  void nota(int midi, const char* sil) {
    fObj = 440.0f * powf(2.0f, (midi - 69) / 12.0f);
    if (!prendido) { f = fObj; tFrase = 0; }
    prendido = true; t = 0;
    cons = 0; char v = 'a';
    if (sil && sil[0]) {
      if (sil[1] && strchr("lmndtpbkgsfr", sil[0])) { cons = sil[0]; v = sil[1]; } else v = sil[0];
    }
    vocalSig = v;
    gTabAnt = gTab;
    gTab = nivelDe(v, midi);
    // duraciones de la consonante (cierre) y si es sorda (sin voz)
    durC = 0; sorda = false;
    switch (cons) {
      case 'l': durC = 0.06f; break;
      case 'm': case 'n': durC = 0.08f; break;
      case 'r': durC = 0.025f; break;
      case 'b': case 'd': case 'g': durC = 0.03f; break;
      case 'p': case 't': case 'k': durC = 0.06f; sorda = true; break;
      case 's': case 'f': durC = 0.10f; sorda = true; break;
    }
    if (!cons) vocal(v);
    if (cons == 'm' || cons == 'n') tr.velo = 0.4f;
  }
  void apagar() { prendido = false; }

  float tick() {
    t++; tFrase++;
    if ((c++ & 31) == 0) control();
    float aire;
    g.frecuencia = fAct;
    float glot = g.tick(aire);
    float y = 0;
    // el tubo corre una sola vez por muestra (liviano para el ESP32)
    if (ruidoA > 0.001f) tr.turbulencia(g.ruido() * ruidoA * 0.66f, ruidoI, ruidoD);
    tr.paso(glot + aire, 0.5f);
    y = (tr.salidaLabio + tr.salidaNariz * gNariz) * 2;   // la nariz se refuerza SOLO con la boca cerrada (m, n)
    y *= 0.125f;
    float gObj = (cons && t / fs < durC) ? fminf(gTabAnt, gTab) : gTab;   // la vocal nueva toma su volumen al abrir la boca
    gN += (gObj - gN) * 0.008f;   // rapido: la ganancia es calculada, no medida (no "bombea")   // volumen parejo: cada vocal/nota tiene su ganancia medida
    return y * gN * volumen;
  }

 private:
  Glotis g; Tracto tr;
  float f = 440, fObj = 440, fAct = 440, vibF = 0, der = 0;
  float ruidoA = 0, ruidoI = 0, ruidoD = 1, ms = 0.014f, gN = 1, gTab = 1, gTabAnt = 1, gNariz = 1;
  long t = 0, tFrase = 0; uint32_t c = 0, sem = 99;
  bool prendido = false, sorda = false;
  char cons = 0, vocalSig = 'a';
  float durC = 0;
  float azar() { sem = sem * 1664525u + 1013904223u; return (int32_t)sem / 2147483648.0f; }

  // forma de la boca para cada vocal: posicion y altura de la lengua, y labios
  void vocal(char v) {
    float ti = 14, td = 3.0f, labio = 1.5f;
    switch (v) {
      case 'a': ti = 14.0f; td = 3.2f; labio = 1.6f; break;
      case 'e': ti = 30.0f; td = 2.7f; labio = 1.4f; break;   // (afinado para el tubo de 19)
      case 'i': ti = 31.0f; td = 2.05f; labio = 1.2f; break;
      case 'o': ti = 13.0f; td = 2.6f; labio = 0.75f; break;
      case 'u': ti = 12.0f; td = 2.3f; labio = 0.55f; break;
    }
    lengua(ti * tr.n / 44.0f, td);
    for (int i = tr.lipStart; i < tr.n; i++) tr.objetivo[i] = fminf(tr.objetivo[i], labio);
    tr.velo = 0.01f;
  }
  void lengua(float idx, float dia) {
    for (int i = 0; i < tr.n; i++) tr.objetivo[i] = tr.reposo[i];
    for (int i = tr.bladeStart; i < tr.lipStart; i++) {
      float tt = 1.1f * 3.14159265f * (idx - i) / (tr.tipStart - tr.bladeStart);
      float fijo = 2 + (dia - 2) / 1.5f;
      float curva = (1.5f - fijo + 1.7f) * cosf(tt);
      if (i == tr.bladeStart - 2 || i == tr.lipStart - 1) curva *= 0.8f;
      if (i == tr.bladeStart || i == tr.lipStart - 2) curva *= 0.94f;
      tr.objetivo[i] = 1.5f - curva;
    }
  }
  // cierra (o estrecha) la boca en un punto, con forma redondeada
  void constriccion(float idx, float dia) {
    float k = tr.n / 44.0f;
    float ancho = ((idx < 25 * k) ? 10 : (idx >= tr.tipStart ? 5 : 10 - 5 * (idx - 25 * k) / (tr.tipStart - 25 * k))) * k;
    if (ancho < 1.5f) ancho = 1.5f;
    for (int i = (int)(idx - ancho) - 1; i < idx + ancho + 1; i++) {
      if (i < 2 || i >= tr.n) continue;
      float rel = fabsf(i - idx) - 0.5f;
      float s = rel <= 0 ? 0 : (rel > ancho ? 1 : 0.5f * (1 - cosf(3.14159265f * rel / ancho)));
      float d = dia + (tr.objetivo[i] - dia) * s;
      if (d < tr.objetivo[i]) tr.objetivo[i] = d;
    }
  }

  void control() {
    float dt = 32 / fs, ts = t / fs;
    // altura: deslizamiento + vibrato
    f += (fObj - f) * 0.3f;
    float x = clampf((tFrase / fs - 0.25f) / 0.5f, 0, 1);
    vibF += vibVel * dt; if (vibF > 1) vibF -= 1;
    der = der * 0.99f + azar() * 0.0004f;
    fAct = f * (1 + vibProf * x * sinf(6.2831853f * vibF) + der * 0.01f);
    // consonante: cerrar / estrechar, despues soltar hacia la vocal
    float intObj = prendido ? 1.0f : 0.0f;
    ruidoA = 0;
    if (cons && ts < durC) {
      vocal(vocalSig);   // la vocal que viene ya se prepara (coarticulacion)
      float L = tr.n / 44.0f;
      switch (cons) {
        case 'm': constriccion(41 * L, 0); tr.velo = 0.4f; break;
        case 'b': case 'p': constriccion(41 * L, 0); break;
        case 'n': constriccion(36 * L, 0); tr.velo = 0.4f; break;
        case 'd': case 't': constriccion(36 * L, 0); break;
        case 'l': constriccion(35 * L, 0.45f); break;
        case 'r': constriccion(35 * L, 0.15f); break;
        case 'g': case 'k': constriccion(22 * L, 0); break;
        case 's': constriccion(37 * L, 0.38f); ruidoA = 1.0f; ruidoI = 37 * L; ruidoD = 0.38f; break;
        case 'f': constriccion(41 * L, 0.38f); ruidoA = 0.8f; ruidoI = 41 * L; ruidoD = 0.38f; break;
      }
      if (sorda) intObj = 0;
    } else if (cons) {
      vocal(vocalSig);
      // explosion al soltar p/t/k: turbulencia corta en el punto de cierre mientras abre
      if (sorda && cons != 's' && cons != 'f' && ts < durC + 0.04f) {
        float L = tr.n / 44.0f;
        ruidoI = (cons == 'p' ? 41 : cons == 't' ? 36 : 22) * L;
        ruidoD = tr.diam[(int)ruidoI]; ruidoA = 1.0f;
        intObj = 0.3f;   // la voz entra despues del soplo
      }
    }
    g.intensidad += (intObj - g.intensidad) * (intObj > g.intensidad ? 0.15f : (prendido ? 0.3f : 0.04f));   // al terminar la nota se apaga suave
    g.tension = tension;
    float nObj = (ts > 0.015f && ts < durC) ? (cons == 'm' ? 3.0f : (cons == 'n' ? 1.5f : 1.0f)) : 1.0f;
    gNariz += (nObj - gNariz) * 0.3f;
    tr.moldear(dt);
  }
};
