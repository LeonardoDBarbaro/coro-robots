# Convierte UNA pista de un MIDI en un archivo .h para el ESP32 (notas con inicio y duracion en ms)
# uso: python midi_a_esp32.py cancion.mid NUMERO_DE_PISTA salida.h
import sys, mido
mid = mido.MidiFile(sys.argv[1]); pista = int(sys.argv[2]); salida = sys.argv[3]
tpb = mid.ticks_per_beat
tempos = []
for t in mid.tracks:
    now = 0
    for msg in t:
        now += msg.time
        if msg.type == 'set_tempo': tempos.append((now, msg.tempo))
tempos.sort()
if not tempos or tempos[0][0] != 0: tempos.insert(0, (0, 500000))
def ms(tick):
    s = 0.0; lt, ltp = 0, tempos[0][1]
    for tt, tp in tempos[1:]:
        if tt >= tick: break
        s += (tt - lt) * ltp / tpb / 1000; lt, ltp = tt, tp
    return s + (tick - lt) * ltp / tpb / 1000
now = 0; on = {}; notas = []
for msg in mid.tracks[pista]:
    now += msg.time
    if msg.type == 'note_on' and msg.velocity > 0: on[msg.note] = now
    elif msg.type in ('note_off', 'note_on') and msg.note in on:
        s = on.pop(msg.note); notas.append((ms(s), ms(now), msg.note))
notas.sort()
with open(salida, 'w') as f:
    f.write('// generado por midi_a_esp32.py desde "%s", pista %d (%s)\n' % (sys.argv[1].split('/')[-1], pista, mid.tracks[pista].name))
    f.write('#pragma once\n#include <stdint.h>\n')
    f.write('struct NotaPista { uint32_t inicio; uint16_t dur; uint8_t nota; };   // ms, ms, MIDI\n')
    f.write('static const NotaPista PISTA[] = {\n')
    for s, e, n in notas:
        f.write('  {%d, %d, %d},\n' % (round(s), max(1, round(e - s)), n))
    f.write('};\nstatic const int NPISTA = sizeof(PISTA) / sizeof(PISTA[0]);\n')
print(len(notas), 'notas ->', salida)
