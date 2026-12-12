// Coro - prueba del cuerpo (ESP32 + MAX98357A + botones + LED, sin cabeza)
// Placa: "ESP32 Dev Module" (núcleo ESP32 de Arduino 3.x)
// Monitor serie a 115200
//
// Conexiones (plano de la placa a mano):
//   MAX98357A  LRC -> GPIO25   BCLK -> GPIO26   DIN -> GPIO27   VIN -> 5V   GND -> GND
//   BTN2 (con retención)  -> GPIO32 y GND
//   PAIR (6x6)            -> GPIO33 y GND
//   LED de estado         -> GPIO13 -> resistencia 330 ohm -> LED (pata larga) ... pata corta -> GND

#include <ESP_I2S.h>
#include <math.h>

const int PIN_LRC  = 25;
const int PIN_BCLK = 26;
const int PIN_DIN  = 27;
const int PIN_BTN2 = 32;
const int PIN_PAIR = 33;
const int PIN_LED  = 13;

const int FS = 22050;        // muestras por segundo
const float VOLUMEN = 0.25;  // 0..1  (subilo de a poco)

I2SClass i2s;

// toca una nota (Hz) durante ms milisegundos, con ataque y caída suaves
void nota(float hz, int ms) {
  const int N = FS * ms / 1000;
  const int ATAQUE = FS / 100, CAIDA = FS / 20;
  int16_t buf[256];
  float fase = 0, paso = 2 * PI * hz / FS;
  int i = 0;
  while (i < N) {
    int n = min(256, N - i);
    for (int k = 0; k < n; k++, i++) {
      float env = 1.0;
      if (i < ATAQUE) env = (float)i / ATAQUE;
      if (i > N - CAIDA) env = (float)(N - i) / CAIDA;
      // un poco de segundo armónico para que suene menos "pitido"
      float s = sinf(fase) + 0.3f * sinf(2 * fase);
      buf[k] = (int16_t)(s * env * VOLUMEN * 24000);
      fase += paso; if (fase > 2 * PI) fase -= 2 * PI;
    }
    i2s.write((uint8_t*)buf, n * 2);
  }
}

void silencio(int ms) {
  int16_t buf[256] = {0};
  int N = FS * ms / 1000;
  while (N > 0) { int n = min(256, N); i2s.write((uint8_t*)buf, n * 2); N -= n; }
}

float midi(int m) { return 440.0f * powf(2, (m - 69) / 12.0f); }

void parpadeo(int veces) {
  for (int i = 0; i < veces; i++) { digitalWrite(PIN_LED, HIGH); delay(120); digitalWrite(PIN_LED, LOW); delay(120); }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN2, INPUT_PULLUP);
  pinMode(PIN_PAIR, INPUT_PULLUP);

  Serial.println("\n=== Coro: prueba del cuerpo ===");
  parpadeo(3);
  Serial.println("LED: tiene que haber parpadeado 3 veces");

  i2s.setPins(PIN_BCLK, PIN_LRC, PIN_DIN);
  if (!i2s.begin(I2S_MODE_STD, FS, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("ERROR: no arrancó el I2S (revisá la placa elegida y el núcleo 3.x)");
    while (true) parpadeo(1);
  }
  Serial.println("Sonido: escala de Do mayor");
  int escala[] = {60, 62, 64, 65, 67, 69, 71, 72};
  for (int m : escala) { digitalWrite(PIN_LED, HIGH); nota(midi(m), 220); digitalWrite(PIN_LED, LOW); }
  silencio(100);
  Serial.println("Listo. Probá los botones: BTN2 (cambio de estado) y PAIR.");
}

int ultimoBtn2 = -1, ultimoPair = -1;

void loop() {
  int btn2 = digitalRead(PIN_BTN2);   // LOW = apretado / trabado
  int pair = digitalRead(PIN_PAIR);

  if (btn2 != ultimoBtn2) {
    Serial.printf("BTN2: %s\n", btn2 == LOW ? "TRABADO (prendido)" : "suelto");
    if (ultimoBtn2 != -1) {                 // arpegio que sube o baja
      int sube[] = {60, 64, 67, 72}, baja[] = {72, 67, 64, 60};
      for (int m : (btn2 == LOW ? sube : baja)) nota(midi(m), 120);
    }
    ultimoBtn2 = btn2;
  }

  if (pair != ultimoPair) {
    Serial.printf("PAIR: %s\n", pair == LOW ? "apretado" : "suelto");
    if (pair == LOW && ultimoPair != -1) { digitalWrite(PIN_LED, HIGH); nota(midi(76), 90); nota(midi(79), 140); }
    else digitalWrite(PIN_LED, LOW);
    ultimoPair = pair;
  }
  delay(20);
}
