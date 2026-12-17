# PLACA EN L (capa de atras): componentes del lado de la pared, patas expuestas atras para soldar.
# Coordenadas = robot (glb mm). La base apoya en la bandeja y hace tope adelante contra la pared del cuerpo.
import trimesh, numpy as np
from manifold3d import Manifold as Mf
def box(x0,x1,y0,y1,z0,z1): return Mf.cube([x1-x0,y1-y0,z1-z0]).translate([x0,y0,z0])
def cz(x,y,r,z0,z1,fn=32): return Mf.cylinder(z1-z0,r,r,fn).translate([x,y,z0])
YT=6.5; BE=2.0; LX0,LX1=81.1,148.9; Z0=-51.4; ZP=-51.45+8.0; TW=1.6; ZB=-39.0; H=YT+20.5; YC=14.0
m=box(LX0,LX1,YT,YT+BE,Z0,ZB)                                  # base
m=m+box(LX0,LX1,YT,H,ZP,ZP+TW)                                 # pared de la L (a 8 mm de la pared del cuerpo)
for x in (LX0+0.8,102.0,114.0,128.5,LX1-2.3):                  # cartelas atras
    m=m+Mf.hull_points([[x,YT+BE,ZP+TW],[x+1.5,YT+BE,ZP+TW],[x,YT+BE,ZB],[x+1.5,YT+BE,ZB],[x,H-3,ZP+TW],[x+1.5,H-3,ZP+TW]])
def pin(x,y,s=1.2): return box(x-s/2,x+s/2,y-s/2,y+s/2,ZP-6,ZP+TW+1)
for dx in (-1.27,1.27): m=m-pin(86.0+dx,YC,1.1)                # LED 5 mm (patas a 2.54)
# PAIR 6x6: suplemento de 4 mm para que el botoncito llegue a la pared
m=m+box(96-3.6,96+3.6,YC-3.6,YC+3.6,ZP-4.0,ZP)
for dx in (-3.25,3.25):
    for dy in (-2.25,2.25): m=m-pin(96+dx,YC+dy)
for xc in (108.0,120.0):                                       # 2 botones con traba 8x8 (6 patas)
    for dx in (-3.0,3.0):
        for dy in (-2.5,0,2.5): m=m-pin(xc+dx,YC+dy)
# USB-C de goma: costilla adelante (mismo recorte que tu porta) + 2 agujeros para los cables en la pared
m=m+(box(137-9,137+9,YT+BE-0.01,YC+UH if False else YC+5.75,Z0,Z0+2.0)-box(137-7.2,137+7.2,YC-2.75,YC+2.75,Z0-1,Z0+3))
for dx in (-2.5,2.5): m=m-cz(137+dx,YC,0.9,ZP-1,ZP+TW+1)
mm=m.to_mesh(); t=trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts)
print('placa L',t.extents.round(1),t.is_watertight,len(t.split()))
t.export('PlacaL_glb.stl')
p=trimesh.Trimesh(np.c_[t.vertices[:,0],-t.vertices[:,2],t.vertices[:,1]-YT],t.faces); p.apply_translation(-p.bounds[0])
p.export('/mnt/user-data/outputs/Espresso_grande/Placa_L_botones_LED_USB.stl')
