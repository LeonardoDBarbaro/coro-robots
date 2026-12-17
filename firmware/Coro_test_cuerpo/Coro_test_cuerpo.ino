// Coro - test del cuerpo, paso a paso
// Prueba en orden: LED rojo, parlante, pulsador PAIR y BTN2 (latch).
// Placa: "ESP32 Dev Module" (soporte esp32 de Espressif 3.x). Monitor Serie a 115200.
//
//   LED  -> GPIO13 (con 330 ohm)      PAIR -> GPIO33 y GND      BTN2 (latch) -> GPIO32 y GND
//   MAX98357A: LRC -> GPIO25, BCLK -> GPIO26, DIN -> GPIO27

#include <ESP_I2S.h>
#include <math.h>

const int LED = 13, PAIR = 33, BTN2 = 32;
const int LRC = 25, BCLK = 26, DIN = 27;
const int FS = 22050;
float volumen = 0.10;          // subilo o bajalo si suena muy bajo o distorsiona

I2SClass i2s;
bool okLed = false, okSonido = false, okPair = false, okLatch = false;

void nota(float hz, int ms) {
  int16_t buf[256]; int N = FS * ms / 1000, i = 0; float f = 0, d = 2 * PI * hz / FS;
  while (i < N) {
    int n = min(256, N - i);
    for (int k = 0; k < n; k++, i++) {
      float env = min(1.0f, min(i / (FS * 0.01f), (N - i) / (FS * 0.05f)));
      buf[k] = (int16_t)((sinf(f) + 0.3f * sinf(2 * f)) * env * volumen * 24000);
      f += d; if (f > 2 * PI) f -= 2 * PI;
    }
    i2s.write((uint8_t*)buf, n * 2);
  }
}
float midi(int m) { return 440.0f * powf(2, (m - 69) / 12.0f); }

// espera una respuesta s/n por el Monitor Serie
bool pregunta(const char* txt) {
  Serial.printf("%s  (s/n + Enter)\n", txt);
  while (true) {
    if (Serial.available()) {
      char c = tolower(Serial.read());
      if (c == 's') return true;
      if (c == 'n') return false;
    }
    delay(10);
  }
}

// espera que un pin cambie de estado, con tiempo límite
bool esperaCambio(int pin, int estado, int segundos) {
  unsigned long t = millis();
  while (millis() - t < segundos * 1000UL) {
    if (digitalRead(pin) == estado) { delay(30); if (digitalRead(pin) == estado) return true; }
    delay(5);
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);
  pinMode(PAIR, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  delay(1500);
  Serial.println("\n===== Coro: test del cuerpo =====");

  // 1. LED
  Serial.println("\n[1/4] LED rojo: parpadea 5 veces...");
  for (int i = 0; i < 5; i++) { digitalWrite(LED, HIGH); delay(250); digitalWrite(LED, LOW); delay(250); }
  okLed = pregunta("¿Parpadeó el LED rojo?");

  // 2. Parlante
  i2s.setPins(BCLK, LRC, DIN);
  if (!i2s.begin(I2S_MODE_STD, FS, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("[2/4] ERROR: no arrancó el audio (revisá la versión del soporte esp32: tiene que ser 3.x)");
  } else {
    Serial.println("\n[2/4] Parlante: escala de Do a Do...");
    int esc[] = {60, 62, 64, 65, 67, 69, 71, 72};
    for (int m : esc) nota(midi(m), 220);
    okSonido = pregunta("¿Sonó la escala por el parlante?");
  }

  // 3. PAIR
  Serial.println("\n[3/4] Pulsador PAIR: apretalo (tenés 20 segundos)...");
  if (esperaCambio(PAIR, LOW, 20)) {
    okPair = true; digitalWrite(LED, HIGH);
    if (okSonido) { nota(midi(76), 90); nota(midi(79), 140); }
    Serial.println("      PAIR detectado. Soltalo.");
    esperaCambio(PAIR, HIGH, 10); digitalWrite(LED, LOW);
  } else Serial.println("      No se detectó PAIR.");

  // 4. BTN2 (latch)
  Serial.printf("\n[4/4] BTN2 (latch): ahora está %s.\n", digitalRead(BTN2) == LOW ? "TRABADO" : "suelto");
  int inicial = digitalRead(BTN2);
  Serial.println("      Apretalo una vez para cambiarlo (tenés 20 segundos)...");
  if (esperaCambio(BTN2, !inicial, 20)) {
    Serial.printf("      Cambió a %s.\n", digitalRead(BTN2) == LOW ? "TRABADO" : "suelto");
    Serial.println("      Apretalo otra vez para volverlo como estaba...");
    okLatch = esperaCambio(BTN2, inicial, 20);
    if (okSonido && okLatch) { int a[] = {60, 64, 67, 72}; for (int m : a) nota(midi(m), 110); }
  }
  if (!okLatch) Serial.println("      No se detectó el cambio del latch.");

  // resumen
  Serial.println("\n===== Resultado =====");
  Serial.printf("LED rojo .......... %s\n", okLed ? "OK" : "FALLA -> revisá GPIO13, la resistencia y la pata larga del LED");
  Serial.printf("Parlante .......... %s\n", okSonido ? "OK" : "FALLA -> revisá LRC/BCLK/DIN (25/26/27) y el 5V del amplificador");
  Serial.printf("Pulsador PAIR ..... %s\n", okPair ? "OK" : "FALLA -> revisá GPIO33 y GND; probá patas en diagonal");
  Serial.printf("BTN2 (latch) ...... %s\n", okLatch ? "OK" : "FALLA -> revisá GPIO32 y GND; cambiá el cable a la otra punta");
  Serial.println("\nDespués del test: el LED copia los botones y suena una nota al tocarlos.");
}

int prevP = -1, prevB = -1;
void loop() {
  int p = digitalRead(PAIR), b = digitalRead(BTN2);
  digitalWrite(LED, (p == LOW || b == LOW) ? HIGH : LOW);
  if (p != prevP) { Serial.printf("PAIR: %s\n", p == LOW ? "apretado" : "suelto"); if (p == LOW && prevP != -1 && okSonido) nota(midi(72), 120); prevP = p; }
  if (b != prevB) { Serial.printf("BTN2: %s\n", b == LOW ? "TRABADO" : "suelto"); if (prevB != -1 && okSonido) nota(midi(b == LOW ? 67 : 60), 150); prevB = b; }
  delay(20);
}
