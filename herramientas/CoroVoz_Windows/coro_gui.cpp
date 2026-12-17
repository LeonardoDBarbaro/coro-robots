// CoroVoz.exe - probador de voces del Coro (con ventana)
// Usa EXACTAMENTE el mismo voz.h que el ESP32.
// Compilar: x86_64-w64-mingw32-g++ -O2 -static -mwindows coro_gui.cpp -lwinmm -lcomctl32 -o CoroVoz.exe

#include <windows.h>
#include <commctrl.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stddef.h>
#include <vector>
#include "voz.h"

static Cantante voz;
static Secuencia sec;
static Preset editados[6];
static int actual = 0;
static volatile bool pausa = false, salir = false;
static CRITICAL_SECTION cs;

// ---------------- perillas ----------------
struct Perilla { const char* nombre; size_t off; float min, max; const char* ayuda; };
#define OFF(x) offsetof(Preset, x)
static const Perilla PERILLAS[] = {
  {"Transponer",   OFF(transp),    -24, 24,    "semitonos (+12 = una octava arriba)"},
  {"Tamano boca",  OFF(tamano),    0.7f, 1.5f, "chico = grave/grandote, grande = agudo/nene"},
  {"Tension",      OFF(tension),   0, 1,       "0 suave y aireada .. 1 tensa y brillante"},
  {"Aire",         OFF(aire),      0, 0.4f,    "soplido en la voz"},
  {"Vibrato vel.", OFF(vibVel),    0, 9,       "Hz"},
  {"Vibrato prof.",OFF(vibProf),   0, 0.08f,   "0.018 = natural"},
  {"Vibrato demora",OFF(vibDemora),0, 2,       "segundos hasta que entra"},
  {"Jitter",       OFF(jitter),    0, 1,       "inestabilidad humana"},
  {"Glide",        OFF(glide),     0, 0.5f,    "portamento entre notas (s)"},
  {"Brillo",       OFF(brillo),    -10, 15,    "dB de 'voz de cantante'"},
  {"Nasal",        OFF(nasal),     0, 1,       "voz por la nariz"},
  {"Robot",        OFF(robot),     0, 1,       "0 humano .. 1 robot"},
  {"Rasgado",      OFF(rasgado),   0, 1,       "voz rasposa / gutural"},
  {"Zumbido",      OFF(zumbido),   0, 1,       "bzzz tipo kazoo"},
  {"Lata",         OFF(lata),      0, 1,       "resonancia metalica"},
  {"Susurro",      OFF(susurro),   0, 1,       "voz susurrada / fantasma"},
  {"Temblor",      OFF(temblor),   0, 1,       "tremolo rapido del volumen"},
  {"Anillo",       OFF(anillo),    0, 1,       "voz de dalek / radio"},
};
static const int NPER = sizeof(PERILLAS) / sizeof(PERILLAS[0]);

static float leer(const Preset& p, int k) {
  if (PERILLAS[k].off == OFF(transp)) return (float)p.transp;
  return *(const float*)((const char*)&p + PERILLAS[k].off);
}
static void escribir(Preset& p, int k, float v) {
  if (PERILLAS[k].off == OFF(transp)) p.transp = (int)lroundf(v);
  else *(float*)((char*)&p + PERILLAS[k].off) = v;
}

// ---------------- audio ----------------
static const int NBUF = 4, LBUF = 1024;
static DWORD WINAPI hiloAudio(LPVOID) {
  WAVEFORMATEX fmt = {};
  fmt.wFormatTag = WAVE_FORMAT_PCM; fmt.nChannels = 1; fmt.nSamplesPerSec = VFS;
  fmt.wBitsPerSample = 16; fmt.nBlockAlign = 2; fmt.nAvgBytesPerSec = VFS * 2;
  HWAVEOUT wo;
  if (waveOutOpen(&wo, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
    MessageBoxA(NULL, "No pude abrir la salida de audio", "CoroVoz", MB_ICONERROR);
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
static void carpetaExe(char* out, const char* nombre) {
  GetModuleFileNameA(NULL, out, MAX_PATH);
  char* b = strrchr(out, '\\');
  if (b) b[1] = 0;
  strcat(out, nombre);
}

static bool guardarPresets(char* ruta) {
  carpetaExe(ruta, "presets_coro.txt");
  FILE* f = fopen(ruta, "w");
  if (!f) return false;
  fprintf(f, "// Pegar en voz.h reemplazando la tabla PRESETS\n");
  fprintf(f, "static Preset PRESETS[6] = {\n");
  for (int n = 0; n < 6; n++) {
    Preset& p = editados[n];
    fprintf(f, "  {\"%s\", \"%s\", %+d, %.2ff, %.2ff, %.2ff, %.1ff, %.3ff, %.2ff, %.2ff, %.2ff, %.1ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff},\n",
            p.nombre, p.registro, p.transp, p.tamano, p.tension, p.aire, p.vibVel, p.vibProf, p.vibDemora,
            p.jitter, p.glide, p.brillo, p.nasal, p.robot, p.rasgado, p.zumbido, p.lata, p.susurro, p.temblor, p.anillo);
  }
  fprintf(f, "};\n");
  fclose(f);
  return true;
}

static bool grabarWav(char* ruta) {
  static Cantante c;
  c = Cantante();
  c.begin(editados[actual]);
  c.volumen = voz.volumen; c.empuje = voz.empuje;
  Secuencia s; s.tempo = sec.tempo; s.modo = sec.modo;
  std::vector<int16_t> v(VFS * 20);
  for (size_t i = 0; i < v.size(); i++) { s.tick(c); v[i] = (int16_t)(c.tick() * 32767); }
  char nom[64];
  snprintf(nom, sizeof(nom), "coro_%s.wav", editados[actual].nombre);
  carpetaExe(ruta, nom);
  FILE* f = fopen(ruta, "wb");
  if (!f) return false;
  int n = (int)v.size() * 2, fs = VFS, br = VFS * 2, sz = 36 + n, h16 = 16;
  short a = 1, ch = 1, ba = 2, bps = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&sz, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&h16, 4, 1, f);
  fwrite(&a, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&fs, 4, 1, f); fwrite(&br, 4, 1, f);
  fwrite(&ba, 2, 1, f); fwrite(&bps, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&n, 4, 1, f);
  fwrite(v.data(), 2, v.size(), f);
  fclose(f);
  return true;
}

// ---------------- ventana ----------------
enum { ID_VOZ = 100, ID_PAUSA, ID_MODO, ID_VOCAL, ID_RESTAURAR, ID_GUARDAR, ID_WAV,
       ID_SLIDER = 200, ID_VOL = 300, ID_EMP, ID_TEMPO };
static HWND hVoz, hPausa, hModo, hEstado, hVocal;
static HWND hSl[NPER], hVal[NPER];
static HWND hVol, hEmp, hTempo, hVolV, hEmpV, hTempoV;
static HFONT fuente, fuenteTitulo;
static const int RES = 1000;

static HWND crear(const char* clase, const char* txt, DWORD estilo, int x, int y, int w, int h, HWND padre, int id) {
  HWND c = CreateWindowExA(0, clase, txt, WS_CHILD | WS_VISIBLE | estilo, x, y, w, h, padre,
                           (HMENU)(INT_PTR)id, GetModuleHandle(NULL), NULL);
  SendMessage(c, WM_SETFONT, (WPARAM)fuente, TRUE);
  return c;
}

static int aPos(float v, float mn, float mx) { return (int)lroundf((v - mn) / (mx - mn) * RES); }
static float dePos(int p, float mn, float mx) { return mn + (mx - mn) * p / RES; }

static void mostrarValores() {
  char b[32];
  for (int k = 0; k < NPER; k++) {
    float v = leer(editados[actual], k);
    if (PERILLAS[k].off == OFF(transp)) snprintf(b, sizeof(b), "%+d", (int)v);
    else snprintf(b, sizeof(b), "%.3f", v);
    SetWindowTextA(hVal[k], b);
  }
  snprintf(b, sizeof(b), "%.2f", voz.volumen); SetWindowTextA(hVolV, b);
  snprintf(b, sizeof(b), "%.1f", voz.empuje);  SetWindowTextA(hEmpV, b);
  snprintf(b, sizeof(b), "%.2f s", sec.tempo); SetWindowTextA(hTempoV, b);
}

static void cargarSliders() {
  for (int k = 0; k < NPER; k++)
    SendMessage(hSl[k], TBM_SETPOS, TRUE, aPos(leer(editados[actual], k), PERILLAS[k].min, PERILLAS[k].max));
  SendMessage(hVol, TBM_SETPOS, TRUE, aPos(voz.volumen, 0, 1));
  SendMessage(hEmp, TBM_SETPOS, TRUE, aPos(voz.empuje, 1, 6));
  SendMessage(hTempo, TBM_SETPOS, TRUE, aPos(sec.tempo, 0.1f, 1.2f));
  mostrarValores();
}

static void estado(const char* t) { SetWindowTextA(hEstado, t); }

static HWND slider(HWND w, int x, int y, int wd, int id) {
  HWND s = crear(TRACKBAR_CLASSA, "", TBS_HORZ | TBS_NOTICKS, x, y, wd, 26, w, id);
  SendMessage(s, TBM_SETRANGE, TRUE, MAKELPARAM(0, RES));
  SendMessage(s, TBM_SETPAGESIZE, 0, 50);
  return s;
}

static void construir(HWND w) {
  int y = 12;
  HWND t = crear("STATIC", "CORO  -  probador de voces", 0, 16, y, 400, 28, w, 0);
  SendMessage(t, WM_SETFONT, (WPARAM)fuenteTitulo, TRUE);
  y += 40;

  crear("STATIC", "Robot:", 0, 16, y + 4, 50, 20, w, 0);
  hVoz = crear("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, 70, y, 220, 300, w, ID_VOZ);
  for (int n = 0; n < 6; n++) {
    char b[64]; snprintf(b, sizeof(b), "%d. %s  (%s)", n + 1, PRESETS[n].nombre, PRESETS[n].registro);
    SendMessageA(hVoz, CB_ADDSTRING, 0, (LPARAM)b);
  }
  SendMessage(hVoz, CB_SETCURSEL, 0, 0);
  hPausa = crear("BUTTON", "Pausa", BS_PUSHBUTTON, 305, y, 90, 26, w, ID_PAUSA);
  hModo = crear("BUTTON", "Probar consonantes", BS_PUSHBUTTON, 405, y, 170, 26, w, ID_MODO);
  crear("STATIC", "con vocal:", 0, 585, y + 4, 70, 20, w, 0);
  hVocal = crear("COMBOBOX", "", CBS_DROPDOWNLIST, 655, y, 60, 200, w, ID_VOCAL);
  const char* vs[] = {"a", "e", "i", "o", "u"};
  for (int k = 0; k < 5; k++) SendMessageA(hVocal, CB_ADDSTRING, 0, (LPARAM)vs[k]);
  SendMessage(hVocal, CB_SETCURSEL, 0, 0);
  y += 42;

  crear("STATIC", "PERILLAS DE LA VOZ", 0, 16, y, 300, 18, w, 0);
  y += 24;
  for (int k = 0; k < NPER; k++) {
    crear("STATIC", PERILLAS[k].nombre, 0, 16, y + 4, 115, 20, w, 0);
    hSl[k] = slider(w, 130, y, 300, ID_SLIDER + k);
    hVal[k] = crear("STATIC", "", SS_RIGHT, 432, y + 4, 55, 20, w, 0);
    crear("STATIC", PERILLAS[k].ayuda, 0, 500, y + 4, 300, 20, w, 0);
    y += 30;
  }
  y += 10;
  crear("STATIC", "GENERAL", 0, 16, y, 300, 18, w, 0);
  y += 24;
  crear("STATIC", "Volumen", 0, 16, y + 4, 115, 20, w, 0);
  hVol = slider(w, 130, y, 300, ID_VOL);
  hVolV = crear("STATIC", "", SS_RIGHT, 432, y + 4, 55, 20, w, 0);
  crear("STATIC", "1.0 es el maximo (no satura)", 0, 500, y + 4, 300, 20, w, 0);
  y += 30;
  crear("STATIC", "Empuje", 0, 16, y + 4, 115, 20, w, 0);
  hEmp = slider(w, 130, y, 300, ID_EMP);
  hEmpV = crear("STATIC", "", SS_RIGHT, 432, y + 4, 55, 20, w, 0);
  crear("STATIC", "comprime: mas fuerte en promedio", 0, 500, y + 4, 300, 20, w, 0);
  y += 30;
  crear("STATIC", "Tempo", 0, 16, y + 4, 115, 20, w, 0);
  hTempo = slider(w, 130, y, 300, ID_TEMPO);
  hTempoV = crear("STATIC", "", SS_RIGHT, 432, y + 4, 55, 20, w, 0);
  crear("STATIC", "segundos por pulso", 0, 500, y + 4, 300, 20, w, 0);
  y += 44;

  crear("BUTTON", "Restaurar esta voz", BS_PUSHBUTTON, 16, y, 170, 30, w, ID_RESTAURAR);
  crear("BUTTON", "Guardar presets (para voz.h)", BS_PUSHBUTTON, 196, y, 230, 30, w, ID_GUARDAR);
  crear("BUTTON", "Grabar WAV (20 s)", BS_PUSHBUTTON, 436, y, 160, 30, w, ID_WAV);
  y += 42;
  hEstado = crear("STATIC", "Cantando la melodia.", 0, 16, y, 780, 20, w, 0);

  cargarSliders();
}

static LRESULT CALLBACK WndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case WM_CREATE: construir(w); return 0;
    case WM_CTLCOLORSTATIC: {
      HDC dc = (HDC)wp;
      SetBkColor(dc, GetSysColor(COLOR_WINDOW));
      return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }
    case WM_HSCROLL: {
      HWND s = (HWND)lp;
      int pos = (int)SendMessage(s, TBM_GETPOS, 0, 0);
      EnterCriticalSection(&cs);
      for (int k = 0; k < NPER; k++) if (s == hSl[k]) {
        escribir(editados[actual], k, dePos(pos, PERILLAS[k].min, PERILLAS[k].max));
        voz.cambiarPreset(editados[actual]);
      }
      if (s == hVol) voz.volumen = dePos(pos, 0, 1);
      if (s == hEmp) voz.empuje = dePos(pos, 1, 6);
      if (s == hTempo) sec.tempo = dePos(pos, 0.1f, 1.2f);
      LeaveCriticalSection(&cs);
      mostrarValores();
      return 0;
    }
    case WM_COMMAND: {
      int id = LOWORD(wp);
      char ruta[MAX_PATH + 64], msg[MAX_PATH + 100];
      if (id == ID_VOZ && HIWORD(wp) == CBN_SELCHANGE) {
        EnterCriticalSection(&cs);
        actual = (int)SendMessage(hVoz, CB_GETCURSEL, 0, 0);
        voz.cambiarPreset(editados[actual]);
        LeaveCriticalSection(&cs);
        cargarSliders();
      } else if (id == ID_VOCAL && HIWORD(wp) == CBN_SELCHANGE) {
        EnterCriticalSection(&cs);
        sec.vocalPrueba = "aeiou"[SendMessage(hVocal, CB_GETCURSEL, 0, 0)];
        if (!sec.modo) { sec.modo = 1; sec.reiniciar(); }
        LeaveCriticalSection(&cs);
        SetWindowTextA(hModo, "Volver a la melodia");
        estado("Prueba de consonantes con la vocal elegida.");
      } else if (id == ID_PAUSA) {
        pausa = !pausa;
        SetWindowTextA(hPausa, pausa ? "Seguir" : "Pausa");
      } else if (id == ID_MODO) {
        EnterCriticalSection(&cs);
        sec.modo = !sec.modo; sec.reiniciar();
        LeaveCriticalSection(&cs);
        SetWindowTextA(hModo, sec.modo ? "Volver a la melodia" : "Probar consonantes");
        estado(sec.modo ? "Prueba: la ma na ra ba da ga pa ta ka sa fa ha rra mmm (elegi la vocal a la derecha)"
                        : "Cantando la melodia.");
      } else if (id == ID_RESTAURAR) {
        EnterCriticalSection(&cs);
        editados[actual] = PRESETS[actual];
        voz.cambiarPreset(editados[actual]);
        LeaveCriticalSection(&cs);
        cargarSliders();
        estado("Voz restaurada a como venia.");
      } else if (id == ID_GUARDAR) {
        if (guardarPresets(ruta)) { snprintf(msg, sizeof(msg), "Guardado: %s", ruta); estado(msg); }
        else estado("No pude guardar el archivo.");
      } else if (id == ID_WAV) {
        estado("Grabando...");
        EnterCriticalSection(&cs);
        bool ok = grabarWav(ruta);
        LeaveCriticalSection(&cs);
        if (ok) { snprintf(msg, sizeof(msg), "Grabado: %s", ruta); estado(msg); }
        else estado("No pude grabar el WAV.");
      }
      return 0;
    }
    case WM_DESTROY:
      salir = true;
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProc(w, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
  InitializeCriticalSection(&cs);
  INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_BAR_CLASSES};
  InitCommonControlsEx(&icc);
  for (int n = 0; n < 6; n++) editados[n] = PRESETS[n];
  voz.begin(editados[0]);

  fuente = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
  fuenteTitulo = CreateFontA(-22, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");

  WNDCLASSA wc = {};
  wc.lpfnWndProc = WndProc;
  wc.hInstance = inst;
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
  wc.lpszClassName = "CoroVoz";
  wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
  RegisterClassA(&wc);

  RECT r = {0, 0, 820, 910};
  AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
  HWND w = CreateWindowA("CoroVoz", "CoroVoz - voces del Coro", WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
                         CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
  ShowWindow(w, show);

  CreateThread(NULL, 0, hiloAudio, NULL, 0, NULL);

  MSG msg;
  while (GetMessage(&msg, NULL, 0, 0)) {
    if (!IsDialogMessage(w, &msg)) { TranslateMessage(&msg); DispatchMessage(&msg); }
  }
  Sleep(100);
  return 0;
}
