// Coro - voz sintetizada "epica" v2
// - Pulso glotal (Rosenberg) en vez de diente de sierra: menos zumbido
// - 5 formantes de cantante (tablas de tenor), incluye el "brillo" de 2.6-3.2 kHz
// - Vibrato real: 5.5 Hz, ~0.6 semitono, entra de a poco en notas largas
// - Una sola voz
// - Portamento: se desliza entre notas
// - Reverb tipo catedral
//
// PAIR   = pasa a vocal manual y la va cambiando (m en Serial vuelve a automatico)
// BTN2   = trabado: pausa
// Serial = a e i o u elige vocal, m = automatico
//          + / - volumen,  ] / [ empuje

#include <ESP_I2S.h>
#include <math.h>

const int LRC = 25, BCLK = 26, DIN = 27;
const int BTN2 = 32, PAIR = 33, LED = 13;
const int FS = 22050;

// ---------- perillas ----------
float volumen    = 0.8;   // 0.0 a 1.0 (1.0 es el maximo digital, mas no suma)
float empuje     = 2.0;   // 1 = limpio, 2-3 = mas fuerte y "apretado", 4+ = distorsiona
float tempo      = 0.55;  // segundos por pulso (mas grande = mas lento)
float reverbMix  = 0;  // 0 seco, 0.6 catedral
float vibProf    = 0.018; // profundidad del vibrato (0.018 = ~0.3 semitono, natural)
float vibVel     = 5.5;   // Hz (centro; varia sola entre ~5 y ~6)
float vibVar = 0, vibProfVar = 1, tremolo = 0;  // variaciones vivas del vibrato

I2SClass i2s;

// ---------- vocales: frecuencia, ancho y nivel (dB) de 5 formantes ----------
struct Vocal { const char* nombre; float f[5], bw[5], db[5]; };
Vocal vocales[5] = {
  {"A", {650, 1080, 2650, 2900, 3250}, {80, 90, 120, 130, 140}, {0,  -6,  -7,  -8, -22}},
  {"E", {400, 1700, 2600, 3200, 3580}, {70, 80, 100, 120, 120}, {0, -14, -12, -14, -20}},
  {"I", {290, 1870, 2800, 3250, 3540}, {40, 90, 100, 120, 120}, {0, -15, -18, -20, -30}},
  {"O", {400,  800, 2600, 2800, 3000}, {40, 80, 100, 120, 120}, {0, -10, -12, -12, -26}},
  {"U", {350,  600, 2700, 2900, 3300}, {40, 60, 100, 120, 120}, {0, -20, -17, -14, -26}},
};
int  vocal = 0;
bool vocalAuto = true;

// ---------- melodia original (nota MIDI, pulsos, vocal 0=A..4=U) ----------
int   notas[] = {48,52,55,60, 59,55,57,55, 53,52,50,52, 48,  50,53,57,60, 59,57,55,53, 52,50,48};
float durs[]  = { 1, 1, 1, 3,  1, 1, 1, 3,  1, 1, 1, 1,  4,   1, 1, 1, 3,  1, 1, 1, 1,  1, 1, 5};
int   vocs[]  = { 0, 3, 0, 0,  1, 2, 1, 0,  3, 4, 3, 1,  0,   2, 1, 0, 0,  3, 0, 1, 2,  3, 4, 0};
const int NNOTAS = sizeof(notas) / sizeof(notas[0]);

// ---------- filtro de formante ----------
struct Reso {
  float a1 = 0, a2 = 0, g = 0, y1 = 0, y2 = 0;
  void set(float f, float bw) {
    float r = expf(-PI * bw / FS);
    a1 = 2 * r * cosf(2 * PI * f / FS);
    a2 = -r * r;
    g  = 1 - r;
  }
  float tick(float x) {
    float y = g * x + a1 * y1 + a2 * y2;
    y2 = y1; y1 = y;
    return y;
  }
};
Reso  R[5];
float F[5], B[5], A[5];

// ---------- voces del coro ----------
struct Voz { float mult, gan, fase, vibFase, vibRel, deriva, prev; };
Voz voces[4] = {
  {1.0000f, 1.0f, 0.0f, 0.0f, 1.00f, 0, 0},
  {1.0041f, 0.8f, 0.3f, 1.7f, 1.07f, 0, 0},   // +7 cents
  {0.9965f, 0.8f, 0.6f, 3.1f, 0.94f, 0, 0},   // -6 cents
  {0.5000f, 0.4f, 0.1f, 4.4f, 0.97f, 0, 0},   // octava abajo
};

// pulso glotal de Rosenberg (como se abren y cierran las cuerdas vocales)
inline float glotal(float ph) {
  const float Tp = 0.40f, Tn = 0.16f;
  if (ph < Tp)      return 0.5f * (1 - cosf(PI * ph / Tp));
  if (ph < Tp + Tn) return cosf(0.5f * PI * (ph - Tp) / Tn);
  return 0;
}

// ---------- reverb (Schroeder/Freeverb chico) ----------
struct Comb {
  float* buf; int n, i = 0; float fb, damp, st = 0;
  float tick(float x) {
    float y = buf[i];
    st = y * (1 - damp) + st * damp;
    buf[i] = x + st * fb;
    if (++i >= n) i = 0;
    return y;
  }
};
struct AllPass {
  float* buf; int n, i = 0;
  float tick(float x) {
    float b = buf[i];
    buf[i] = x + b * 0.5f;
    if (++i >= n) i = 0;
    return b - x;
  }
};
const int combLen[4] = {558, 594, 638, 678};
const int apLen[2]   = {278, 220};
Comb    combs[4];
AllPass aps[2];

// ---------- estado ----------
int   notaIdx = 0;
long  muestra = 0, largoNota = 0;
float fGlide = 130, agc = 0.01f;
bool  pausa = false;
bool  ataqueVocal = true;  // al empezar cada nota la vocal se pone de golpe

float midiAHz(int n) { return 440.0f * powf(2, (n - 69) / 12.0f); }
float dbALin(float d) { return powf(10, d / 20); }
float azar() { return (esp_random() & 0xFFFF) / 32768.0f - 1.0f; }

void empezarNota() {
  largoNota = (long)(durs[notaIdx] * tempo * FS);
  muestra = 0;
  if (vocalAuto) vocal = vocs[notaIdx];
  ataqueVocal = true;
  fGlide *= 0.97f;  // pequeno "scoop": entra apenas abajo y sube, como un cantante
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(PAIR, INPUT_PULLUP);
  pinMode(LED, OUTPUT);

  i2s.setPins(BCLK, LRC, DIN);
  if (!i2s.begin(I2S_MODE_STD, FS, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("Error iniciando I2S");
    while (1) delay(1000);
  }

  for (int k = 0; k < 4; k++) {
    combs[k].n = combLen[k];
    combs[k].buf = (float*)calloc(combLen[k], sizeof(float));
    combs[k].fb = 0.84f;
    combs[k].damp = 0.25f;
  }
  for (int k = 0; k < 2; k++) {
    aps[k].n = apLen[k];
    aps[k].buf = (float*)calloc(apLen[k], sizeof(float));
  }

  for (int k = 0; k < 5; k++) {
    F[k] = vocales[0].f[k]; B[k] = vocales[0].bw[k]; A[k] = dbALin(vocales[0].db[k]);
    R[k].set(F[k], B[k]);
  }
  empezarNota();
  fGlide = midiAHz(notas[0]);
  Serial.println("Coro voz v2: PAIR vocal manual, BTN2 pausa, a/e/i/o/u, m = automatico, +/- volumen, ]/[ empuje");
}

void leerControles() {
  static int antes = HIGH;
  static unsigned long tUlt = 0;
  int ahora = digitalRead(PAIR);
  if (ahora == LOW && antes == HIGH && millis() - tUlt > 200) {
    if (vocalAuto) vocalAuto = false;
    else vocal = (vocal + 1) % 5;
    tUlt = millis();
    Serial.printf("Vocal manual: %s\n", vocales[vocal].nombre);
  }
  antes = ahora;

  if (Serial.available()) {
    char c = tolower(Serial.read());
    if (c == '+') { volumen = fminf(volumen + 0.1f, 1.0f); Serial.printf("Volumen: %.1f\n", volumen); }
    if (c == '-') { volumen = fmaxf(volumen - 0.1f, 0.0f); Serial.printf("Volumen: %.1f\n", volumen); }
    if (c == ']') { empuje = fminf(empuje + 0.5f, 6.0f); Serial.printf("Empuje: %.1f\n", empuje); }
    if (c == '[') { empuje = fmaxf(empuje - 0.5f, 1.0f); Serial.printf("Empuje: %.1f\n", empuje); }
    if (c == 'm') { vocalAuto = true; Serial.println("Vocal automatica"); }
    const char* v = "aeiou";
    for (int k = 0; k < 5; k++) if (c == v[k]) {
      vocal = k; vocalAuto = false;
      Serial.printf("Vocal manual: %s\n", vocales[vocal].nombre);
    }
  }

  pausa = (digitalRead(BTN2) == LOW);
  if (pausa) digitalWrite(LED, (millis() / 300) % 2);
  else       digitalWrite(LED, HIGH);
}

void loop() {
  leerControles();

  const int N = 256;
  int16_t buf[N];
  const float kGlide = 1.0f - expf(-1.0f / (0.06f * FS));  // portamento ~60 ms
  const int nVoces = 1;  // una sola voz

  for (int i = 0; i < N; i++) {
    if (pausa) { buf[i] = 0; continue; }

    // formantes se deslizan a la vocal nueva
    if ((i & 31) == 0 || ataqueVocal) {
      Vocal& v = vocales[vocal];
      float k2 = ataqueVocal ? 1.0f : 0.12f;  // al inicio de nota: vocal exacta
      ataqueVocal = false;
      for (int k = 0; k < 5; k++) {
        F[k] += (v.f[k] - F[k]) * k2;
        B[k] += (v.bw[k] - B[k]) * k2;
        A[k] += (dbALin(v.db[k]) - A[k]) * k2;
        R[k].set(F[k], B[k]);
      }
    }

    // portamento
    fGlide += (midiAHz(notas[notaIdx]) - fGlide) * kGlide;

    // vibrato que entra despues de 0.2 s
    float seg = (float)muestra / FS;
    // entra suave (curva S) entre 0.25 y 0.85 s, como un cantante que "abre" la nota
    float x = fminf(fmaxf((seg - 0.25f) / 0.6f, 0.0f), 1.0f);
    x = x * x * (3 - 2 * x);
    // velocidad y profundidad cambian lento y al azar: nunca es un seno perfecto
    if ((i & 63) == 0) {
      vibVar     = vibVar * 0.995f + azar() * 0.02f;               // +-~0.5 Hz
      vibProfVar = vibProfVar * 0.99f + 0.01f + azar() * 0.02f;    // +-~20%
      vibProfVar = fminf(fmaxf(vibProfVar, 0.7f), 1.3f);
    }
    float prof = vibProf * vibProfVar * x;

    // fuente: suma de voces
    float src = 0;
    for (int v = 0; v < nVoces; v++) {
      Voz& z = voces[v];
      z.deriva = z.deriva * 0.9995f + azar() * 0.00004f;          // pequena inestabilidad humana
      z.vibFase += 2 * PI * (vibVel + vibVar) * z.vibRel / FS;
      if (z.vibFase > 2 * PI) z.vibFase -= 2 * PI;
      // forma no perfecta: un poco de 2a armonica
      float vs = sinf(z.vibFase) + 0.15f * sinf(2 * z.vibFase + 0.7f);
      tremolo = vs * x;  // el volumen acompana el vibrato
      float f = fGlide * z.mult * (1 + prof * vs) * (1 + z.deriva);
      z.fase += f / FS;
      if (z.fase >= 1) z.fase -= 1;
      float g = glotal(z.fase);
      src += (g - z.prev) * z.gan;  // derivada = radiacion de la boca
      z.prev = g;
    }
    src += azar() * 0.004f;  // aire

    // formantes
    float s = 0;
    for (int k = 0; k < 5; k++) s += A[k] * R[k].tick(src);

    // nivel automatico
    agc = 0.9995f * agc + 0.0005f * fabsf(s);
    s = s / (agc * 3 + 1e-5f);

    // envolvente: legato, crece y decrece en cada nota, fade en la ultima
    float env = fminf(1.0f, 0.15f + 0.85f * muestra / (0.06f * FS));  // re-articula cada nota
    if (notaIdx == 0) env = fminf(1.0f, muestra / (0.15f * FS));
    env *= 0.8f + 0.2f * sinf(PI * (float)muestra / largoNota);
    // al final de cada nota baja suave hasta 0.15 (empalma con el ataque de la siguiente: sin "plaz")
    float finN = 0.03f * FS;
    long quedan = largoNota - muestra;
    if (quedan < finN) env *= 0.15f + 0.85f * quedan / finN;
    if (notaIdx == NNOTAS - 1) {
      float resto = (float)(largoNota - muestra) / largoNota;
      env *= fminf(1.0f, resto * 2.5f);
    }
    env *= 1.0f + 0.07f * tremolo;  // leve tremolo ligado al vibrato
    float seco = s * env;

    // reverb
    float in = seco * 0.2f, wet = 0;
    for (int k = 0; k < 4; k++) wet += combs[k].tick(in);
    for (int k = 0; k < 2; k++) wet = aps[k].tick(wet);

    float out = seco * (1 - reverbMix) + wet * reverbMix * 1.5f;
    // empuje: comprime la voz (mas fuerte en promedio) sin pasarse nunca de 1.0
    out = tanhf(out * empuje) / tanhf(empuje);
    out *= fminf(volumen, 1.0f);                 // tope digital: nunca mas de 1.0
    if (out > 0.98f) out = 0.98f;
    if (out < -0.98f) out = -0.98f;
    buf[i] = (int16_t)(out * 32767);

    if (++muestra >= largoNota) {
      notaIdx = (notaIdx + 1) % NNOTAS;
      empezarNota();
    }
  }
  i2s.write((uint8_t*)buf, sizeof(buf));
}