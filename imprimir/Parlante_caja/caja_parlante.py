# Caja cerrada para el parlante 66 x 66 x 30 mm - igual para los 6 robots (entra en Ø100)
import numpy as np, trimesh
from manifold3d import Manifold, CrossSection

D = 98.0          # diametro exterior (entra en el robot mas angosto, Presso: Ø100 libre)
CUAD = 66.8       # asiento del parlante (parlante 66 mm + 0.4 de juego por lado)
MARCO = 5.0       # espesor del marco del parlante (MEDIR y ajustar)
PROF = 30.0       # profundidad total del parlante
BOCA = 58.0       # boca cuadrada al frente
FRENTE = 3.0      # espesor de la cara frontal
PARED = 2.5       # pared de la tapa
R_TORN = 43.5     # radio de los 3 tornillos (entre las esquinas del parlante; columnas pegadas a la pared)
ANG = [0, 120, 240]
FN = 128

def cil(d, h, z=0, x=0, y=0, fn=FN):
    return Manifold.cylinder(h, d/2, d/2, fn).translate([x, y, z])
def caja(sx, sy, sz, z=0):
    return Manifold.cube([sx, sy, sz], True).translate([0, 0, z + sz/2])

# ---------- FRENTE: cara con boca + asiento del parlante + 3 agujeros avellanados ----------
alto_frente = FRENTE + MARCO
f = cil(D, alto_frente)
f = f - caja(BOCA, BOCA, FRENTE + 1, -0.5)                 # boca
f = f - caja(CUAD, CUAD, MARCO + 1, FRENTE)               # asiento (el parlante entra de atras)
for a in ANG:
    x, y = R_TORN*np.cos(np.radians(a)), R_TORN*np.sin(np.radians(a))
    f = f - cil(2.9, alto_frente + 2, -1, x, y, 32)                      # paso del tornillo M2.5
    f = f - Manifold.cylinder(1.6, 2.9, 5.4/2, 32).rotate([180,0,0]).translate([x, y, 1.6])  # avellanado
    pass

# ---------- TAPA (vaso): pared, fondo, 3 columnas con agujero guia, agujero del cable ----------
h_int = PROF - MARCO + 2.0      # lo que sobresale el parlante por detras + 2 mm de aire
h_tapa = h_int + PARED
t = cil(D, h_tapa) - cil(D - 2*PARED, h_int + 0.01, -0.01)
for a in ANG:
    x, y = R_TORN*np.cos(np.radians(a)), R_TORN*np.sin(np.radians(a))
    col = cil(7.5, h_tapa, 0, x, y, 32)                    # columna de punta a punta: se imprime sin soportes
    t = t + (col ^ cil(D - 0.1, h_tapa))
    t = t - cil(2.2, 11, -0.01, x, y, 24)                  # agujero guia M2.5 (autorroscante)
t = t - cil(5.0, PARED + 2, h_int - 1, 0, -25, 24)         # cable (sellar con silicona)

def guardar(m, nombre):
    mm = m.to_mesh()
    tm = trimesh.Trimesh(mm.vert_properties[:, :3], mm.tri_verts)
    tm.export(nombre)
    print(nombre, 'ext %.1f x %.1f x %.1f' % tuple(tm.extents), 'estanco', tm.is_watertight, 'vol %.1f cm3' % (tm.volume/1000))
    return tm
a = guardar(f, 'Parlante_frente_D98.stl')
b = guardar(t.rotate([180,0,0]).translate([0,0,h_tapa]), 'Parlante_tapa_D98.stl')   # fondo apoyado en la cama
print('profundidad total armada: %.1f mm, aire interior ~%.2f L' % (alto_frente + h_tapa, np.pi*((D-2*PARED)/2)**2*h_int/1e6))
