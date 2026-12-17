import trimesh, numpy as np
from manifold3d import Manifold as Mf, CrossSection
TP=1.0; TE=0.25; TR=1.40; TJ=0.45      # rosca del aro del parlante v13 (anduvo)
def rosquita(r,largo):
    cs=CrossSection.circle(r,48).translate([TE,0]); v=largo/TP
    return Mf.extrude(cs,largo,int(v*24),v*360.0)
W=32.8; L=28.5; T=1.6; SEP=20.32
p=Mf.cube([W,L,T])
for x in (W/2-SEP/2, W/2+SEP/2):
    p=p+Mf.cylinder(T+4.0,3.5,3.5,48).translate([x,L/2,0])
    p=p-rosquita(TR+TJ,T+6).translate([x,L/2,-1])
# pestaña para tirar (queda atras, afuera de las guias)
p=p+Mf.cube([12,6,T]).translate([W/2-6,L,0])-Mf.cylinder(T+2,2.0,2.0,24).translate([W/2,L+3,-1])
m=p.to_mesh(); t=trimesh.Trimesh(m.vert_properties[:,:3],m.tri_verts)
t.export('/mnt/user-data/outputs/Espresso_grande/Bandeja_placa_estandar.stl'); print(t.extents.round(2),t.is_watertight)
