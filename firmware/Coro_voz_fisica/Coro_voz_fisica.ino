// Coro - Afrogatto con VOZ FISICA: se simula el tubo de la boca y la nariz (consonantes reales)
// Archivos: tracto.h (la voz), graves.h (filtros), plantasia_melodia.h (notas de tu MIDI, no se sube al repo)
//
// PAIR = play / stop      BTN2 trabado = pausa
// Monitor serie (115200, "Nueva linea"):
//   + / -          volumen
//   tension=0.6    cuerdas vocales: 0.3 suave/aireada .. 0.9 tensa/brillante
//   vib=0.012      vibrato
//   r              reiniciar la cancion
//   carga          cuanto trabaja el ESP32

#include <ESP_I2S.h>
#include "tracto.h"
#include "graves.h"
#include "plantasia_corno.h"   // cambiar por "plantasia_melodia.h" o "melodia_propia.h"

const int LRC = 25, BCLK = 26, DIN = 27;
const int BTN2 = 32, PAIR = 33, LED = 13;
const int FS = 22050;

I2SClass i2s;
CantanteFisico silbo;
float volumen = 0.35f;

// salida: sin graves, la zona chillona domada, compensacion del oido segun la nota
Biquad hp, domar;   // (domar ahora es "presencia": realza la zona de las consonantes)
float gSon = 1, gSonObj = 1;
float ponderacionA(float f) {
  float f2 = f * f;
  float ra = 12194.0f * 12194.0f * f2 * f2 /
             ((f2 + 20.6f * 20.6f) * sqrtf((f2 + 107.7f * 107.7f) * (f2 + 737.9f * 737.9f)) * (f2 + 12194.0f * 12194.0f));
  return 20 * log10f(ra) + 2.0f;
}
void sonoridad(int nota) { gSonObj = powf(10, -ponderacionA(440.0f * powf(2, (nota - 69) / 12.0f)) / 20); }
inline float salida(float x) {
  gSon += (gSonObj - gSon) * 0.002f;
  float y = domar.tick(hp.tick(x * gSon)) * volumen * 1.6f;
  y = y / (1 + fabsf(y) * 0.6f) * 1.6f;
  if (y > 0.98f) y = 0.98f;
  if (y < -0.98f) y = -0.98f;
  return y;
}

bool tocando = true, pausa = false, sonando = false;
float carga = 0;
long tMuestras = 0;
int idx = 0;
const uint32_t INICIO = PISTA[0].inicio > 400 ? PISTA[0].inicio - 400 : 0;
const uint32_t FIN = PISTA[NPISTA - 1].inicio + PISTA[NPISTA - 1].dur + 2000;

void reiniciar() { idx = 0; sonando = false; tMuestras = (long)INICIO * FS / 1000; silbo.apagar(); }

void secuenciar() {
  uint32_t ahora = (uint32_t)((int64_t)tMuestras * 1000 / FS);
  if (idx < NPISTA && ahora >= PISTA[idx].inicio) {
    // silabas suaves; si la nota viene pegada a la anterior, solo vocal (ligado)
    // silabas SONORAS (la voz no se corta): l m n d b
    static const char* sil[8] = {"la", "ma", "no", "da", "lu", "na", "lo", "mu"};
    static int cuenta = 0;
    // solo se liga (sin consonante) si la nota es muy cortita; si no, siempre se articula la silaba
    bool ligada = PISTA[idx].dur < 140;
    const char* s = sil[cuenta++ % 8];
    silbo.nota(PISTA[idx].nota, ligada ? s + 1 : s);
    sonoridad(PISTA[idx].nota);
    sonando = true; idx++;
  }
  if (sonando && idx > 0) {
    const NotaPista& p = PISTA[idx - 1];
    bool sigue = idx < NPISTA && PISTA[idx].inicio <= p.inicio + p.dur + 150;   // silencios cortos: no corta (sin choppeo)
    if (ahora >= p.inicio + p.dur && !sigue) { silbo.apagar(); sonando = false; }
  }
  tMuestras++;
  if (ahora >= FIN) reiniciar();
}

void leerSerial() {
  if (!Serial.available()) return;
  String l = Serial.readStringUntil('\n');
  l.trim();
  if (l == "r") { reiniciar(); Serial.println("Desde el principio"); return; }
  if (l == "carga") { Serial.printf("Carga: %.0f%%\n", carga); return; }
  int eq = l.indexOf('=');
  if (eq > 0) {
    String k = l.substring(0, eq);
    float v = l.substring(eq + 1).toFloat();
    if (k == "tension") silbo.tension = v;
    else if (k == "vib") silbo.vibProf = v;
    else { Serial.println("Perillas: tension, vib"); return; }
    Serial.printf("%s = %.3f\n", k.c_str(), v);
    return;
  }
  for (unsigned i = 0; i < l.length(); i++) {
    if (l[i] == '+') volumen = fminf(volumen + 0.1f, 1.0f);
    if (l[i] == '-') volumen = fmaxf(volumen - 0.1f, 0.0f);
  }
  Serial.printf("volumen %.1f\n", volumen);
}

void leerBotones() {
  static int antes = HIGH;
  static unsigned long tUlt = 0;
  int ahora = digitalRead(PAIR);
  if (ahora == LOW && antes == HIGH && millis() - tUlt > 250) {
    tocando = !tocando;
    if (tocando) reiniciar(); else silbo.apagar();
    Serial.println(tocando ? "Play" : "Stop");
    tUlt = millis();
  }
  antes = ahora;
  pausa = (digitalRead(BTN2) == LOW);
  digitalWrite(LED, (tocando && !pausa) ? HIGH : (millis() / 300) % 2);
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(PAIR, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  i2s.setPins(BCLK, LRC, DIN);
  if (!i2s.begin(I2S_MODE_STD, FS, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("Error iniciando I2S");
    while (1) delay(1000);
  }
  silbo.begin(FS);
  hp.pasaAltos(110, 0.707f, FS);          // antes 220: cortaba el "mmm" de la m/n (vive en ~250 Hz)
  domar.campana(2600, 0.9f, +3, FS);      // antes -6 dB: le sacaba justo lo que hace entender las consonantes
  reiniciar();
  Serial.printf("Voz fisica. %d notas. PAIR play/stop, BTN2 pausa.\n", NPISTA);
}

void loop() {
  leerBotones();
  leerSerial();
  const int N = 256;
  int16_t buf[N];
  uint32_t t0 = micros();
  for (int i = 0; i < N; i++) {
    if (pausa) { buf[i] = 0; continue; }
    if (tocando) secuenciar();
    buf[i] = (int16_t)(salida(silbo.tick()) * 32767);
  }
  float usado = micros() - t0, disponible = N * 1e6f / FS;
  carga = carga * 0.95f + 5.0f * usado / disponible;
  i2s.write((uint8_t*)buf, sizeof(buf));
}
