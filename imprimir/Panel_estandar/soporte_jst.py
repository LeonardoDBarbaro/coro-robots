# SOPORTE para la plaquita del JST (va pegado atras de la tapa del modulo de salidas)
# Plaquita perforada de 20.3 mm de ancho (8 agujeros) x ~25 de alto, parada; entra de arriba en 2 guias en C.
# Queda 2 mm separada de la tapa (lugar para las soldaduras de los botones) y sobresale ~12 mm por arriba del modulo:
# el JST de 5 va en esa parte de arriba, mirando hacia adentro del robot.
import trimesh
from manifold3d import Manifold as Mf
def box(x0,x1,y0,y1,z0,z1): return Mf.cube([x1-x0,y1-y0,z1-z0]).translate([x0,y0,z0])
PB=20.3+0.3; H=9.4; B=1.2            # ancho plaquita, alto (pegado arriba de la tapa, deja libre abajo para el modulo de carga), base
GAP=1.5; PT=1.6+0.2                   # separacion para soldaduras, ranura
RW=2.4                                # ancho de cada guia
s=box(-PB/2-RW,PB/2+RW,0,H,0,B)                                       # base (se pega a la tapa)
for sx in (-1,1):
    x0=PB/2 if sx>0 else -PB/2-RW
    g=box(x0,x0+RW,0,H,B,B+GAP+PT+1.0)                                # guia
    xs0=PB/2-0.01 if sx>0 else -PB/2-1.2                               # ranura de 1.2 dentro de la guia
    g=g-box(min(xs0,xs0+1.2),max(xs0,xs0+1.2) if sx>0 else -PB/2+0.01,-1,H+1,B+GAP,B+GAP+PT)
    s=s+g
s=s+box(-PB/2-RW,PB/2+RW,0,1.2,B,B+GAP+PT+1.0)-box(-PB/2+1.5,PB/2-1.5,-1,1.3,B-0.01,B+GAP+PT+1.1)   # tope abajo (con hueco para cables)
mm=s.to_mesh(); t=trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts); t.apply_translation(-t.bounds[0])
t.export('/mnt/user-data/outputs/Espresso_grande/Soporte_JST_modulo_salidas.stl'); print(t.extents.round(2),t.is_watertight,len(t.split()))
