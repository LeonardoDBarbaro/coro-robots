// CoroVoz.exe - probador de voces del Coro para Windows
// Usa EXACTAMENTE el mismo voz.h que el ESP32.
// Compilar (desde Linux): x86_64-w64-mingw32-g++ -O2 -static coro_win.cpp -lwinmm -o CoroVoz.exe

#include <windows.h>
#include <mmsystem.h>
#include <conio.h>
#include <stdio.h>
#include <vector>
#include "voz.h"

static Cantante voz;
static Secuencia sec;
static Preset editados[6];
static int actual = 0;
static volatile bool pausa = false, salir = false;
static CRITICAL_SECTION cs;

struct Perilla { const char* nombre; size_t off; float paso, min, max; const char* ayuda; };
#define OFF(x) offsetof(Preset, x)
static const Perilla PERILLAS[] = {
  {"transp",    OFF(transp),    1,     -24,  24, "semitonos (+12 = octava arriba)"},
  {"tamano",    OFF(tamano),    0.02f, 0.7f, 1.5f, "boca: chico=grave/grande, grande=agudo/nene"},
  {"tension",   OFF(tension),   0.05f, 0,    1,  "0 suave/aireada .. 1 tensa/brillante"},
  {"aire",      OFF(aire),      0.01f, 0,    0.4f, "soplido en la voz"},
  {"vibVel",    OFF(vibVel),    0.1f,  0,    9,  "velocidad del vibrato (Hz)"},
  {"vibProf",   OFF(vibProf),   0.002f,0,    0.08f, "profundidad del vibrato"},
  {"vibDemora", OFF(vibDemora), 0.05f, 0,    2,  "segundos hasta que entra el vibrato"},
  {"jitter",    OFF(jitter),    0.05f, 0,    1,  "inestabilidad humana"},
  {"glide",     OFF(glide),     0.01f, 0,    0.5f, "portamento entre notas (s)"},
  {"brillo",    OFF(brillo),    0.5f,  -10,  15, "dB en 2.5-3.5 kHz (voz de cantante)"},
  {"nasal",     OFF(nasal),     0.05f, 0,    1,  "voz por la nariz"},
  {"robot",     OFF(robot),     0.05f, 0,    1,  "0 humano .. 1 robot"},
};
static const int NPER = sizeof(PERILLAS) / sizeof(PERILLAS[0]);
static int sel = 0;

static float leer(const Preset& p, const Perilla& k) {
  if (k.off == OFF(transp)) return (float)p.transp;
  return *(const float*)((const char*)&p + k.off);
}
static void escribir(Preset& p, const Perilla& k, float v) {
  if (v < k.min) v = k.min;
  if (v > k.max) v = k.max;
  if (k.off == OFF(transp)) p.transp = (int)lroundf(v);
  else *(float*)((char*)&p + k.off) = v;
}

// ---------------- audio ----------------
static const int NBUF = 4, LBUF = 1024;
static DWORD WINAPI hiloAudio(LPVOID) {
  WAVEFORMATEX fmt = {};
  fmt.wFormatTag = WAVE_FORMAT_PCM; fmt.nChannels = 1; fmt.nSamplesPerSec = VFS;
  fmt.wBitsPerSample = 16; fmt.nBlockAlign = 2; fmt.nAvgBytesPerSec = VFS * 2;
  HWAVEOUT wo;
  if (waveOutOpen(&wo, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
    printf("No pude abrir la salida de audio\n");
    return 0;
  }
  static int16_t datos[NBUF][LBUF];
  WAVEHDR h[NBUF] = {};
  for (int b = 0; b < NBUF; b++) {
    h[b].lpData = (LPSTR)datos[b]; h[b].dwBufferLength = LBUF * 2;
    waveOutPrepareHeader(wo, &h[b], sizeof(WAVEHDR));
    h[b].dwFlags |= WHDR_DONE;
  }
  while (!salir) {
    for (int b = 0; b < NBUF; b++) {
      if (!(h[b].dwFlags & WHDR_DONE)) continue;
      EnterCriticalSection(&cs);
      for (int i = 0; i < LBUF; i++) {
        if (pausa) { datos[b][i] = 0; continue; }
        sec.tick(voz);
        datos[b][i] = (int16_t)(voz.tick() * 32767);
      }
      LeaveCriticalSection(&cs);
      h[b].dwFlags &= ~WHDR_DONE;
      waveOutWrite(wo, &h[b], sizeof(WAVEHDR));
    }
    Sleep(3);
  }
  waveOutReset(wo);
  waveOutClose(wo);
  return 0;
}

// ---------------- archivos ----------------
static void guardarPresets() {
  FILE* f = fopen("presets_coro.txt", "w");
  if (!f) return;
  fprintf(f, "// Pegar en voz.h reemplazando la tabla PRESETS\n");
  fprintf(f, "static Preset PRESETS[6] = {\n");
  for (int n = 0; n < 6; n++) {
    Preset& p = editados[n];
    fprintf(f, "  {\"%s\", \"%s\", %+d, %.2ff, %.2ff, %.2ff, %.1ff, %.3ff, %.2ff, %.2ff, %.2ff, %.1ff, %.2ff, %.2ff},\n",
            p.nombre, p.registro, p.transp, p.tamano, p.tension, p.aire, p.vibVel, p.vibProf, p.vibDemora,
            p.jitter, p.glide, p.brillo, p.nasal, p.robot);
  }
  fprintf(f, "};\n");
  fclose(f);
}

static void grabarWav() {
  static Cantante c;
  c = Cantante();
  c.begin(editados[actual]);
  c.volumen = voz.volumen; c.empuje = voz.empuje;
  Secuencia s; s.tempo = sec.tempo; s.modo = sec.modo;
  std::vector<int16_t> v(VFS * 20);
  for (size_t i = 0; i < v.size(); i++) { s.tick(c); v[i] = (int16_t)(c.tick() * 32767); }
  char nom[64];
  snprintf(nom, sizeof(nom), "coro_%s.wav", editados[actual].nombre);
  FILE* f = fopen(nom, "wb");
  if (!f) return;
  int n = (int)v.size() * 2, fs = VFS, br = VFS * 2, sz = 36 + n, h16 = 16;
  short a = 1, ch = 1, ba = 2, bps = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&sz, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&h16, 4, 1, f);
  fwrite(&a, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&fs, 4, 1, f); fwrite(&br, 4, 1, f);
  fwrite(&ba, 2, 1, f); fwrite(&bps, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&n, 4, 1, f);
  fwrite(v.data(), 2, v.size(), f);
  fclose(f);
}

// ---------------- pantalla ----------------
static char mensaje[120] = "";
static void dibujar() {
  HANDLE hc = GetStdHandle(STD_OUTPUT_HANDLE);
  COORD c0 = {0, 0};
  SetConsoleCursorPosition(hc, c0);
  Preset& p = editados[actual];
  printf("  CORO - probador de voces                                              \n");
  printf("  ==========================================================            \n");
  printf("  Voz %d/6: %-10s (%-14s)   %s   %-9s                \n", actual + 1, p.nombre, p.registro,
         pausa ? "[PAUSA]" : "cantando", sec.modo ? "CONSONANT" : "MELODIA");
  printf("  volumen %.1f   empuje %.1f   tempo %.2f s/pulso                      \n\n",
         voz.volumen, voz.empuje, sec.tempo);
  for (int k = 0; k < NPER; k++) {
    float v = leer(p, PERILLAS[k]);
    int barra = (int)(20 * (v - PERILLAS[k].min) / (PERILLAS[k].max - PERILLAS[k].min));
    char b[22]; for (int i = 0; i < 20; i++) b[i] = i < barra ? '#' : '.'; b[20] = 0;
    printf(" %s %-10s %8.3f  [%s]  %-44s\n", k == sel ? ">>" : "  ", PERILLAS[k].nombre, v, b,
           k == sel ? PERILLAS[k].ayuda : "");
  }
  printf("\n  1-6 voz | flechas arriba/abajo elegir perilla | izq/der cambiar\n");
  printf("  + - volumen | [ ] empuje | , . tempo | espacio pausa\n");
  printf("  c melodia / prueba de consonantes | r restaurar voz\n");
  printf("  g guardar presets_coro.txt (para pegar en voz.h) | w grabar wav | q salir\n");
  printf("\n  %-70s\n", mensaje);
}

int main() {
  InitializeCriticalSection(&cs);
  for (int n = 0; n < 6; n++) editados[n] = PRESETS[n];
  voz.begin(editados[0]);
  system("cls");
  CreateThread(NULL, 0, hiloAudio, NULL, 0, NULL);

  while (!salir) {
    dibujar();
    if (!_kbhit()) { Sleep(40); continue; }
    int k = _getch();
    EnterCriticalSection(&cs);
    mensaje[0] = 0;
    if (k == 0 || k == 224) {
      int k2 = _getch();
      if (k2 == 72) sel = (sel + NPER - 1) % NPER;
      if (k2 == 80) sel = (sel + 1) % NPER;
      if (k2 == 75 || k2 == 77) {
        const Perilla& pr = PERILLAS[sel];
        float v = leer(editados[actual], pr) + (k2 == 77 ? pr.paso : -pr.paso);
        escribir(editados[actual], pr, v);
        voz.cambiarPreset(editados[actual]);
      }
    } else if (k >= '1' && k <= '6') {
      actual = k - '1';
      voz.cambiarPreset(editados[actual]);
    } else if (k == '+') voz.volumen = fminf(voz.volumen + 0.1f, 1.0f);
    else if (k == '-') voz.volumen = fmaxf(voz.volumen - 0.1f, 0.0f);
    else if (k == ']') voz.empuje = fminf(voz.empuje + 0.5f, 6.0f);
    else if (k == '[') voz.empuje = fmaxf(voz.empuje - 0.5f, 1.0f);
    else if (k == '.') sec.tempo = fminf(sec.tempo + 0.02f, 1.5f);
    else if (k == ',') sec.tempo = fmaxf(sec.tempo - 0.02f, 0.1f);
    else if (k == ' ') pausa = !pausa;
    else if (k == 'c' || k == 'C') { sec.modo = !sec.modo; sec.reiniciar(); }
    else if (k == 'r' || k == 'R') { editados[actual] = PRESETS[actual]; voz.cambiarPreset(editados[actual]); snprintf(mensaje, sizeof(mensaje), "Voz restaurada"); }
    else if (k == 'g' || k == 'G') { guardarPresets(); snprintf(mensaje, sizeof(mensaje), "Guardado presets_coro.txt (al lado del .exe)"); }
    else if (k == 'w' || k == 'W') { grabarWav(); snprintf(mensaje, sizeof(mensaje), "Grabado coro_%s.wav (20 s)", editados[actual].nombre); }
    else if (k == 'q' || k == 'Q' || k == 27) salir = true;
    LeaveCriticalSection(&cs);
  }
  Sleep(100);
  return 0;
}
