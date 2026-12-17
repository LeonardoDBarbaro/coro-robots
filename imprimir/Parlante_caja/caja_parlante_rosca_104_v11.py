# Caja a rosca Ø104 v3: rosca trapezoidal (paso 4, 1.4 mm), tope con pestaña, junta de goma eva
import numpy as np, trimesh
from manifold3d import Manifold, CrossSection
D=104.0; CUAD=66.8; MARCO=5.0; BOCA=58.0; FRENTE=6.0; PROF=30.0
PASO=4.0; H=1.4; JUEGO=0.45; L=12.0; R0=47.0   # R0 = cresta del aro (Ø94 pasa diagonal 93.3)
JUNTA=1.5   # luz para goma eva de 2 mm (se aplasta)
FN=240
R_ESQ=8.0   # radio de las esquinas redondeadas del marco (MEDIR)
BOCA_D=62.0 # boca redonda al frente (deja ver el cono)
def cuad_red(lado,rad,h,z):
    cs=CrossSection.square([lado-2*rad,lado-2*rad],True).offset(rad)
    return Manifold.extrude(cs,h).translate([0,0,z])
def cil(d,h,z=0,x=0,y=0,fn=FN): return Manifold.cylinder(h,d/2,d/2,fn).translate([x,y,z])
def cubo(sx,sy,sz,z=0): return Manifold.cube([sx,sy,sz],True).translate([0,0,z+sz/2])
def onda(u):  # trapecio 0..1: 30% abajo, 20% sube, 30% arriba, 20% baja
    u=u%1
    return np.select([u<.1,u<.5,u<.6],[0,(u-.1)/.4,1],1-(u-.6)/.4)   # flancos a ~45° (imprimen sin soporte)
def rosca(rbase,largo,z=0):
    th=np.linspace(0,2*np.pi,FN,endpoint=False)
    r=rbase+H*onda(th/(2*np.pi))
    cs=CrossSection([np.c_[r*np.cos(th),r*np.sin(th)]])
    v=largo/PASO
    return Manifold.extrude(cs,largo,int(v*40),v*360.0).translate([0,0,z])
# FRENTE
za=FRENTE+MARCO
f=cil(D,za+L)-cil(BOCA_D,FRENTE+1,-0.5)-cuad_red(CUAD,R_ESQ+0.4,MARCO+0.01,FRENTE)
f=f-Manifold.cylinder(1.2,BOCA_D/2+1.2,BOCA_D/2,FN).translate([0,0,-0.01])  # chaflan de la boca
f=f-rosca(R0,L+0.02,za-0.01)
# 4 agujeros CON ROSCA para tornillos impresos (rosca gruesa: Ø3.4, paso 1.0)
TP=1.0; TE=0.28; TR=1.42; TJ=0.18
def rosquita(r,largo):
    cs=CrossSection.circle(r,48).translate([TE,0]); v=largo/TP
    return Manifold.extrude(cs,largo,int(v*24),v*360.0)
for k in range(4):
    a=np.pi/4+k*np.pi/2
    f=f-rosquita(TR+TJ,FRENTE+2).translate([36*np.cos(a),36*np.sin(a),-1])
f=f-Manifold.cylinder(1.0,R0+H,R0+H+1.0,FN).translate([0,0,za+L-1.0])  # entrada
# TAPA (z=0 = cara que mira al parlante)
rm=R0-JUEGO           # raiz del macho (la cresta entra en el aro)
LT=L-JUNTA             # rosca de la tapa
PARED=2.0; FL=2.5      # pestaña tope
h_detras=PROF-MARCO+2
ri=rm-PARED
h_t=JUNTA+h_detras+PARED-JUNTA  # altura desde la cara
t=rosca(rm,LT,0)+cil(2*rm,h_t,0)
t=t+cil(102.0,FL,LT)                   # pestaña: apoya en la cara trasera del aro = TOPE
CH=51.0-rm+0.2
t=t+Manifold.cylinder(CH,51.0,rm-0.2,FN).translate([0,0,LT+FL])   # chaflan 45 debajo de la pestaña (imprime sin soporte)
t=t-cil(2*ri,h_detras-JUNTA,-0.01)
PH=ri+0.2-30.0
# (sin pisador: el parlante va fijo con los pernos)
t=t-cil(5.1,h_t-(h_detras-JUNTA)+2,h_detras-JUNTA-1,0,-25,24) # cable
for k in range(30):
    a=2*np.pi*k/30
    t=t-cil(2.4,FL+CH,LT-0.1,51.0*np.cos(a),51.0*np.sin(a),16)  # muescas para agarrar
def g(m,n):
    mm=m.to_mesh(); tm=trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts); tm.export(n)
    print(n,'%.1f x %.1f x %.1f'%tuple(tm.extents),'estanco',tm.is_watertight)
g(f,'Parlante_frente_rosca_D104_v11.stl')
g(t.rotate([180,0,0]).translate([0,0,h_t]),'Parlante_tapa_rosca_D104_v11.stl')
# chequeo armado: tapa en z=za+JUNTA
tt=t.translate([0,0,za+JUNTA])
print('interferencia cm3: %.3f'%((f^tt).volume()/1000))
print('pared min aro %.2f | paso libre Ø%.1f | armado %.1f mm'%(D/2-R0-H,2*R0,za+JUNTA+h_t))

# TORNILLO impreso: cabeza Ø7 x 2 con ranura, rosca 7 mm (pasa el agujero del parlante de ~3.5)
tor=cil(7.0,2.0,0,fn=48)-cubo(1.2,8,1.2,-0.01)
tor=tor+rosquita(TR,7.0).translate([0,0,2.0])
tor=tor+Manifold.cylinder(0.4,TR-0.3+TE,TR+TE,48).translate([0,0,8.6])  # punta
tor=tor.rotate([180,0,0]).translate([0,0,9.0])  # cabeza abajo... (se imprime parado, cabeza en la cama)
tor=tor.rotate([180,0,0]).translate([0,0,9.0])
g(Manifold.batch_boolean([tor.translate([x,0,0]) for x in (0,10,20,30,40,50)],manifold3d.OpType.Add) if False else tor+tor.translate([10,0,0])+tor.translate([20,0,0])+tor.translate([30,0,0])+tor.translate([40,0,0])+tor.translate([50,0,0]),'Tornillos_parlante_x6_v11.stl')
