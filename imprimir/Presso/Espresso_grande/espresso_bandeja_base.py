import trimesh, numpy as np, manifold3d
from manifold3d import Manifold as Mf, CrossSection
def M(m): return Mf(manifold3d.Mesh(np.asarray(m.vertices,np.float32),np.asarray(m.faces,np.uint32)))
def T(m): mm=m.to_mesh(); return trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts)
def box(x0,x1,y0,y1,z0,z1): return Mf.cube([x1-x0,y1-y0,z1-z0]).translate([x0,y0,z0])
def cilz(cx,cy,r,z0,z1,fn=40): return Mf.cylinder(z1-z0,r,r,fn).translate([cx,cy,z0])          # eje z (profundidad)
def cily(cx,cz,r,y0,y1,fn=40): return Mf.cylinder(y1-y0,r,r,fn).rotate([-90,0,0]).translate([cx,y0,cz])  # eje y (vertical)
TP=1.0; TE=0.25; TR=1.40; TJ=0.45
def rosca_y(cx,cz,r,y0,y1):
    cs=CrossSection.circle(r,48).translate([TE,0]); v=(y1-y0)/TP
    return Mf.extrude(cs,y1-y0,int(v*24),v*360.0).rotate([-90,0,0]).translate([cx,y0,cz])
EX=1.07; sx=lambda x: 115+(x-115)*EX
P='/home/claude/coro-robots/imprimir/Presso/planchas/'
# ================= CUERPO (glb mm) =================
b=trimesh.load(P+'Presso_Cuerpo.stl'); v=b.vertices
g=np.c_[sx(v[:,0]+115), 84-v[:,1], 54-v[:,2]]
B=M(trimesh.Trimesh(g,b.faces))
B=B-box(60,170,40,140,44,51.45)                     # saco las 4 torres viejas del parlante (ahora va la caja Ø104)
B=B+box(80,150,2.4,21.5,-54.0,-51.5)   # tapo los agujeros viejos
# ventana del MODULO DE SALIDAS (61 x 13 + 0.15 de juego)
B=B-box(115-30.65,115+30.65,12.5-6.65,30,-55,-50)   # v3: ranura en U abierta arriba (el modulo baja con la bandeja)
TORN=[(85.5,-39.5),(144.8,-40.0),(86,44),(146.8,40)]
for x,z in TORN:
    B=B-cily(x,z,1.9,-1,4)                         # paso del tornillito
    B=B-cily(x,z,3.8,-1,2.1)                       # rebaje para la cabeza (queda al ras)
cu=T(B); w=cu.vertices
cu=trimesh.Trimesh(np.c_[w[:,0]-115, 84-w[:,1], 54-w[:,2]],cu.faces)
cu.export('Espresso_Cuerpo_GRANDE.stl'); print('cuerpo',cu.extents.round(1),cu.is_watertight)
# tapa trasera del cuerpo +7%
t=trimesh.load(P+'Presso_Tapa_trasera.stl'); t.vertices[:,0]*=EX; t.export('Espresso_Tapa_trasera_GRANDE.stl'); print('tapa',t.extents.round(1))
# ================= BANDEJA (glb mm) =================
Y0=2.5; BASE=4.0; YT=Y0+BASE                       # piso del cuerpo y arriba de la bandeja
X0,X1,Z0,Z1=80.0,150.0,-51.0,50.5
Bj=box(X0,X1,Y0,YT,Z0,Z1)
for x,z in TORN: Bj=Bj-rosca_y(x,z,TR+TJ,Y0-1,YT+1)
# --- modulo de carga (33 x 24) girado, detras de la placa en L ---
cw,cl=33.6,24.6; cx0=109.8; cz0=-36.4      # (espejado: carga a la derecha... vista de atras: izquierda)
c=box(cx0-1.2,cx0+cw+1.2,YT,YT+3.0,cz0-1.2,cz0+cl+1.2)-box(cx0,cx0+cw,YT+0.8,YT+6,cz0,cz0+cl)
c=c-box(cx0+2,cx0+cw-2,YT,YT+0.81,cz0+2,cz0+cl-2)
# 2 PRESILLAS atornilladas (sin nada que flexe): torrecita con rosca a cada lado + plaquita que pisa el borde
zm=cz0+cl/2; TOP=YT+0.8+1.6
PRES=[(cx0-1.2-2.6,zm),(cx0+cw+1.2+2.6,zm)]
for px_,pz_ in PRES:
    c=c+cily(px_,pz_,2.6,YT-0.01,TOP)
    c=c-rosca_y(px_,pz_,TR+TJ,Y0-1,TOP+0.1)
Bj=Bj+c
# --- lugar para el MODULO DE SALIDAS: la bandeja se corta ahi ---
Bj=Bj-box(83.2,146.8,Y0-1,40,-52,-41.7)
# muesca: al bajar la bandeja pasa al lado de los 2 postes de la tapa trasera (x<83 / >147, z -46..-35.5)
Bj=Bj-box(70,83.4,Y0-1,40,-52,-35.0)-box(146.6,160,Y0-1,40,-52,-35.0)
# 2 GANCHOS que sostienen el modulo de salidas: poste atras + labio que pisa el techo de la caja
for gx in (100.0,130.0):
    Bj=Bj+box(gx-3,gx+3,YT-0.01,20.6,-41.65,-39.25)
    Bj=Bj+box(gx-3,gx+3,19.15,20.6,-45.0,-41.6)
    Bj=Bj+Mf.hull_points([[gx-3,YT,-39.3],[gx+3,YT,-39.3],[gx-3,YT,-36.5],[gx+3,YT,-36.5],[gx-3,YT+2.8,-39.3],[gx+3,YT+2.8,-39.3]])
# --- placa perforada del ESP32 + MAX98357A: 24 x 16 agujeros (61 x 40.6 mm), 4 torrecitas con rosca ---
PX0,PZ0=105.36,-10.5; PL,PW=40.64,60.96      # x = ancho 40.64, z = largo 60.96
for i in (1,14):
    for j in (1,22):
        hx=PX0+1.27+2.54*i; hz=PZ0+1.27+2.54*j
        Bj=Bj+cily(hx,hz,3.4,YT-0.5,YT+5.0)
        Bj=Bj-rosca_y(hx,hz,TR+TJ,YT-0.6,YT+5.1)
ESPHOLES=[(PX0+1.27+2.54*i,PZ0+1.27+2.54*j) for i in (1,14) for j in (1,22)]
# --- pila 18650 suelta: cuna en U (Ø18.6, 66 mm) con topes en las puntas y ranuras para 2 precintos ---
xc=91.1; R=9.15; L0,L1=-33.5,34.5; yc=YT+1.0+R
cuna=box(xc-R-1.6,xc+R+1.6,YT,yc+3.0,L0-2.0,L1+2.0)     # paredes 3 mm arriba del centro: la pila entra a presion (clic)
cuna=cuna-Mf.cylinder(L1-L0,R,R,64).translate([xc,yc,L0])
cuna=cuna-box(xc-3,xc+3,YT+1.0,yc+4,L0-3,L1+3)
cuna=cuna-box(xc-R*0.6,xc+R*0.6,yc+0.5,yc+4,L0-3,L1+3)   # sin techo arriba     # ranura en los topes para los cables de las puntas
for zc in (-18,16):
    cuna=cuna-box(xc-R-3,xc+R+3,Y0-1,YT+0.6,zc-1.75,zc+1.75)   # tunel del precinto por abajo
Bj=Bj+cuna
for zc in (-18,16):
    Bj=Bj-box(xc-R-3,xc+R+3,Y0+1.2,YT+0.6,zc-1.75,zc+1.75)
Bj=Bj^box(X0,X1,Y0,40,-51.45,Z1)                     # nada fuera de la huella
bj=T(Bj)
# chequeo contra el cuerpo (en glb)
cg=T(B)
print('bandeja vs cuerpo: %.2f mm3'%((M(bj)^B).volume()))
bj.export('Espresso_Bandeja_base_glb.stl')
w=bj.vertices; pr=trimesh.Trimesh(np.c_[w[:,0]-115, -w[:,2], w[:,1]-Y0],bj.faces)   # impresion: base en la cama
pr.export('Espresso_Bandeja_base.stl'); print('bandeja',pr.extents.round(1),pr.is_watertight,len(pr.split()))
# tornillitos cortos para la base (rosca 4.5)
def rosquita(r,largo):
    cs=CrossSection.circle(r,48).translate([TE,0]); v=largo/TP
    return Mf.extrude(cs,largo,int(v*24),v*360.0)
tor=Mf.cylinder(2.0,3.5,3.5,48)-box(-0.6,0.6,-4,4,-0.01,1.2)
tor=tor+rosquita(TR,4.6).translate([0,0,2.0])
allt=None
for k in range(10):
    tt=tor.translate([(k%5)*10,(k//5)*10,0]); allt=tt if allt is None else allt+tt
T(allt).export('Tornillos_base_x10.stl')
import json; json.dump({'esp':ESPHOLES},open('pos.json','w'))
