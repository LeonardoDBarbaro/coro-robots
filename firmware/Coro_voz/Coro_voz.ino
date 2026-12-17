// Coro - voz sintetizada v3 (6 voces)
// El motor de voz esta en voz.h (misma carpeta). Aca solo: parlante, botones y Monitor serie.
//
// PAIR  = siguiente robot (voz)
// BTN2  = trabado: pausa
//
// Monitor serie (115200, con "Nueva linea"):
//   1..6          elegir voz (1 Afrogatto, 2 Lumbro, 3 Narirish, 4 Latella, 5 Presso, 6 Meka)
//   + / -         volumen          ] / [   empuje
//   ver           muestra las perillas de la voz actual (para copiar a voz.h)
//   perilla=valor cambia una perilla en vivo, ej:  robot=0.5   vibProf=0.03   tamano=1.1
//                 perillas: transp tamano tension aire vibVel vibProf vibDemora jitter
//                           glide brillo nasal robot rasgado zumbido lata
//                           susurro temblor anillo tempo
//   c             melodia / prueba de consonantes
//   a e i o u     prueba de consonantes con esa vocal
//   carga         cuanto trabaja el ESP32 (si pasa de 100% el audio se corta)

#include <ESP_I2S.h>
#include "voz.h"

const int LRC = 25, BCLK = 26, DIN = 27;
const int BTN2 = 32, PAIR = 33, LED = 13;

I2SClass  i2s;
Cantante  voz;
Secuencia sec;
int  actual = 0;
bool pausa = false;
float carga = 0;   // % del tiempo que usa el ESP32 para generar la voz

void elegir(int n) {
  actual = n;
  voz.cambiarPreset(PRESETS[n]);
  Serial.printf("Voz %d: %s (%s)\n", n + 1, PRESETS[n].nombre, PRESETS[n].registro);
}

void ver() {
  Preset& p = voz.p;
  Serial.printf("{\"%s\", \"%s\", %+d, %.2ff, %.2ff, %.2ff, %.1ff, %.3ff, %.2ff, %.2ff, %.2ff, %.1ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff},\n",
    p.nombre, p.registro, p.transp, p.tamano, p.tension, p.aire, p.vibVel, p.vibProf, p.vibDemora,
    p.jitter, p.glide, p.brillo, p.nasal, p.robot, p.rasgado, p.zumbido, p.lata, p.susurro, p.temblor, p.anillo);
  Serial.printf("volumen %.1f  empuje %.1f  tempo %.2f\n", voz.volumen, voz.empuje, sec.tempo);
}

bool setPerilla(String k, float v) {
  Preset& p = voz.p;
  if (k == "transp")    { p.transp = (int)v; return true; }
  if (k == "tamano")    { p.tamano = v; return true; }
  if (k == "tension")   { p.tension = v; return true; }
  if (k == "aire")      { p.aire = v; return true; }
  if (k == "vibVel")    { p.vibVel = v; return true; }
  if (k == "vibProf")   { p.vibProf = v; return true; }
  if (k == "vibDemora") { p.vibDemora = v; return true; }
  if (k == "jitter")    { p.jitter = v; return true; }
  if (k == "glide")     { p.glide = v; return true; }
  if (k == "brillo")    { p.brillo = v; return true; }
  if (k == "nasal")     { p.nasal = v; return true; }
  if (k == "robot")     { p.robot = v; return true; }
  if (k == "rasgado")   { p.rasgado = v; return true; }
  if (k == "zumbido")   { p.zumbido = v; return true; }
  if (k == "lata")      { p.lata = v; return true; }
  if (k == "susurro")   { p.susurro = v; return true; }
  if (k == "temblor")   { p.temblor = v; return true; }
  if (k == "anillo")    { p.anillo = v; return true; }
  if (k == "tempo")     { sec.tempo = v; return true; }
  return false;
}

void leerSerial() {
  if (!Serial.available()) return;
  String l = Serial.readStringUntil('\n');
  l.trim();
  if (l.length() == 0) return;

  if (l.length() == 1 && l[0] >= '1' && l[0] <= '6') { elegir(l[0] - '1'); return; }
  if (l == "ver") { ver(); return; }
  if (l.length() == 1 && strchr("aeiou", l[0])) {
    sec.vocalPrueba = l[0];
    if (!sec.modo) { sec.modo = 1; sec.reiniciar(); }
    Serial.printf("Prueba de consonantes con '%c'\n", l[0]);
    return;
  }
  if (l == "c") { sec.modo = !sec.modo; sec.reiniciar(); Serial.println(sec.modo ? "Prueba de consonantes" : "Melodia"); return; }
  if (l == "carga") { Serial.printf("Carga: %.0f%%\n", carga); return; }

  int eq = l.indexOf('=');
  if (eq > 0) {
    String k = l.substring(0, eq); k.trim();
    float v = l.substring(eq + 1).toFloat();
    if (setPerilla(k, v)) Serial.printf("%s = %.3f\n", k.c_str(), v);
    else Serial.println("No conozco esa perilla");
    return;
  }

  for (unsigned i = 0; i < l.length(); i++) {
    char c = l[i];
    if (c == '+') voz.volumen = fminf(voz.volumen + 0.1f, 1.0f);
    if (c == '-') voz.volumen = fmaxf(voz.volumen - 0.1f, 0.0f);
    if (c == ']') voz.empuje = fminf(voz.empuje + 0.5f, 6.0f);
    if (c == '[') voz.empuje = fmaxf(voz.empuje - 0.5f, 1.0f);
  }
  Serial.printf("volumen %.1f  empuje %.1f\n", voz.volumen, voz.empuje);
}

void leerBotones() {
  static int antes = HIGH;
  static unsigned long tUlt = 0;
  int ahora = digitalRead(PAIR);
  if (ahora == LOW && antes == HIGH && millis() - tUlt > 200) {
    elegir((actual + 1) % 6);
    tUlt = millis();
  }
  antes = ahora;

  pausa = (digitalRead(BTN2) == LOW);
  digitalWrite(LED, pausa ? (millis() / 300) % 2 : HIGH);
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(PAIR, INPUT_PULLUP);
  pinMode(LED, OUTPUT);

  i2s.setPins(BCLK, LRC, DIN);
  if (!i2s.begin(I2S_MODE_STD, VFS, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("Error iniciando I2S");
    while (1) delay(1000);
  }
  voz.begin(PRESETS[0]);
  Serial.println("Coro voz v3. Escribi 1-6 para cambiar de robot, 'ver' para ver perillas.");
  elegir(0);
}

void loop() {
  leerBotones();
  leerSerial();

  const int N = 256;
  int16_t buf[N];
  uint32_t t0 = micros();
  for (int i = 0; i < N; i++) {
    if (pausa) { buf[i] = 0; continue; }
    sec.tick(voz);
    buf[i] = (int16_t)(voz.tick() * 32767);
  }
  float usado = micros() - t0, disponible = N * 1e6f / VFS;
  carga = carga * 0.95f + 5.0f * usado / disponible;
  i2s.write((uint8_t*)buf, sizeof(buf));
}
