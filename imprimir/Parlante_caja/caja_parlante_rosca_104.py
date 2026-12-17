# Caja cerrada A ROSCA para el parlante 66 x 66 x 30 mm - igual para los 6 robots (Ø98, entra en Presso: Ø100 libre)
# El parlante es cuadrado: en diagonal mide 93.3 mm. Por eso el aro roscado tiene por dentro Ø94 (pasa el parlante)
# y la tapa se enrosca ADENTRO del aro, apretando el marco del parlante contra el frente.
# Rosca "suave" (perfil redondeado): se imprime bien parada, sin soportes.
import numpy as np, trimesh
from manifold3d import Manifold, CrossSection

D = 104.0         # diametro exterior (entra en los 6, con Espresso +7%)
CUAD = 66.8       # asiento del parlante (66 mm + juego)
MARCO = 5.0       # espesor del marco del parlante (MEDIR)
PROF = 30.0       # profundidad total del parlante
BOCA = 58.0       # boca cuadrada al frente
FRENTE = 3.0      # cara frontal
PASO = 3.0        # paso de la rosca (mm por vuelta)
E = 0.60          # excentricidad: profundidad de rosca = 2E (1.2 mm, rosca fuerte)
R_HEMBRA = 47.60  # aro: radio "medio" -> minimo 47.0 (Ø94, pasa la diagonal del parlante 93.3)
JUEGO = 0.30      # juego radial entre rosca macho y hembra
L_ROSCA = 12.0    # largo de rosca (~5 vueltas)
PARED_T = 2.2     # pared de la tapa
FN = 160

def cil(d, h, z=0, x=0, y=0, fn=FN):
    return Manifold.cylinder(h, d/2, d/2, fn).translate([x, y, z])
def cubo(sx, sy, sz, z=0):
    return Manifold.cube([sx, sy, sz], True).translate([0, 0, z + sz/2])
def rosca(r_medio, largo, z=0):
    # circulo corrido E del centro, que gira 360 grados cada PASO: queda una rosca de una entrada
    cs = CrossSection.circle(r_medio, FN).translate([E, 0])
    vueltas = largo / PASO
    return Manifold.extrude(cs, largo, int(vueltas * 24), vueltas * 360.0).translate([0, 0, z])

# ---------- FRENTE: cara + asiento + aro con rosca hembra ----------
z_asiento = FRENTE
z_aro = FRENTE + MARCO
f = cil(D, z_aro + L_ROSCA)
f = f - cubo(BOCA, BOCA, FRENTE + 1, -0.5)
f = f - cubo(CUAD, CUAD, MARCO + 0.01, z_asiento)
f = f - rosca(R_HEMBRA, L_ROSCA + 0.02, z_aro - 0.01)
# chaflan de entrada (para que la tapa empiece a enroscar facil)
f = f - Manifold.cylinder(1.2, 47.0, 48.2, FN).translate([0, 0, z_aro + L_ROSCA - 1.2])

# ---------- TAPA: rosca macho + vaso + agujero del cable ----------
r_macho = R_HEMBRA - JUEGO
h_detras = PROF - MARCO + 2.0             # lo que sobresale el parlante por detras + aire
h_tapa = h_detras + PARED_T
r_int = r_macho - E - PARED_T             # interior del vaso
t = rosca(r_macho, L_ROSCA)               # parte roscada (abajo = boca del vaso, apoya en el marco)
t = t + cil(2*(r_macho - E) + 2*0.0, h_tapa - L_ROSCA, L_ROSCA)   # resto del vaso (liso)
t = t - cil(2*r_int, h_detras, -0.01)     # hueco
t = t - cil(5.1, PARED_T + 2, h_detras - 1, 0, -25, 24)          # cable (sellar con silicona)
# PISADOR: reborde que aprieta todo el marco del parlante (antes solo tocaba las puntas)
# sobresale 0.6 mm de la boca para que apriete al enroscar; hueco cuadrado 58 para no tocar la canasta
PIS_H = 3.0
t = t + (cil(2*r_int + 0.4, PIS_H + 0.6, -0.6) - cubo(58.0, 58.0, PIS_H + 2, -1.0))
# moleteado suave para agarrar con los dedos en la parte que queda afuera del aro
for k in range(24):
    a = 2*np.pi*k/24
    t = t - cil(2.0, h_tapa - L_ROSCA - 2, L_ROSCA + 1, (r_macho - E + 0.4)*np.cos(a), (r_macho - E + 0.4)*np.sin(a), 16)

def guardar(m, nombre):
    mm = m.to_mesh(); tm = trimesh.Trimesh(mm.vert_properties[:, :3], mm.tri_verts)
    tm.export(nombre)
    print(nombre, 'ext %.1f x %.1f x %.1f' % tuple(tm.extents), 'estanco', tm.is_watertight, 'vol %.1f cm3' % (tm.volume/1000))
    return tm
guardar(t.rotate([180, 0, 0]).translate([0, 0, h_tapa]), 'Parlante_tapa_rosca_D104_v2.stl')
print('rosca: aro interior min Ø%.1f (diagonal parlante 93.3) | pared minima del aro %.2f mm' % (2*(R_HEMBRA-E), D/2 - (R_HEMBRA+E)))
print('profundidad armada: %.1f mm' % (z_aro + (h_tapa)))
