# MODULO DE SALIDAS (caja cerrada, 2 piezas) - igual para los 6 robots
#  FRENTE: caja con agujeros (pasa por la ventana del cuerpo, pestaña de tope adentro, trabas afuera)
#  TAPA ATRAS: placa con agujeritos; los componentes se montan ahi y las patas salen atras para soldar
# local: x ancho, y alto, z profundidad (0 = cara de afuera del frente, crece hacia adentro)
import trimesh, numpy as np
from manifold3d import Manifold as Mf
def box(x0,x1,y0,y1,z0,z1): return Mf.cube([x1-x0,y1-y0,z1-z0]).translate([x0,y0,z0])
def cz(x,y,r,z0,z1,fn=40): return Mf.cylinder(z1-z0,r,r,fn).translate([x,y,z0])
W,H=61.0,13.0; T=1.5; F=2.0             # caja, paredes, espesor del frente
PW=2.5; SAL=1.2                          # pared del cuerpo; el frente asoma 1.2 (ahi enganchan las trabas)
D=12.9                                   # cara de afuera -> borde de atras del frente (traba 12 mm, recorrido 1.2)
PT=1.6                                   # espesor de la placa de atras
yc=H/2
COMP={'led':5.0,'pair':14.5,'l1':25.5,'l2':36.5,'usb':50.5}
ZF=SAL+PW                                 # donde arranca la pestaña (cara de adentro de la pared del cuerpo)
FL,FT=3.0,1.5
# ---------------- FRENTE ----------------
# v2: el tope es un MARCO por AFUERA (se imprime boca abajo, apoya toda la cara en la cama, sin voladizos)
#     y las trabas enganchan por ADENTRO de la pared del cuerpo. Se mete desde afuera.
BZ=1.5; BF=3.0                                   # marco: espesor y ancho
f=box(0,W,0,H,0,D)-box(T,W-T,T,H-T,F,D+1)
f=f+box(-BF,W+BF,-BF,H+BF,0,BZ)
f=f-box(T,W-T,T,H-T,F,D+1)
f=f-cz(COMP['led'],yc,1.6,-1,F+0.1)                                      # LED 3 mm
f=f-cz(COMP['pair'],yc,3.2,-1,F+0.1,64)   # PAIR con keycap REDONDO: agujero Ø6.4
for k in ('l1','l2'):
    f=f-box(COMP[k]-3.2,COMP[k]+3.2,yc-3.2,yc+3.2,-1,F+0.1)
    f=f-box(COMP[k]-4.1,COMP[k]+4.1,yc-4.1,yc+4.1,F-1.0,F+0.1)        # rebaje por dentro para la pestaña del keycap (frente de 1 mm ahi)
f=f-box(COMP['usb']-7.2,COMP['usb']+7.2,yc-2.75,yc+2.75,-1,F+0.1)        # recorte de tu porta (2 mm)
ZI=BZ+PW                                          # cara de adentro de la pared del cuerpo
# trabas FLEXIBLES: lengüetas recortadas en las paredes de arriba y abajo (se doblan al entrar y saltan atras
# de la pared con 0.9 mm de enganche -> no se sale al tirar del cable USB). Ubicadas donde no hay nada adentro.
# v3: SIN trabas ni guias. El modulo va ATORNILLADO a la bandeja con 2 orejas y entra de arriba
# en la ranura en U de la pared (la pared queda entre el marco de afuera y la caja).
# costillas a los costados, justo atras de la pared: no deja que el modulo salga para afuera al tirar el USB
for xa,xb,xi in ((-1.2,0.01,-1.2),(W-0.01,W+1.2,W+1.2)):
    f=f+Mf.hull_points([[xa,0,ZI+0.15],[xb,0,ZI+0.15],[xa,H,ZI+0.15],[xb,H,ZI+0.15],[xa,0,ZI+3],[xb,0,ZI+3],[xa,H,ZI+3],[xb,H,ZI+3]])
# 2 TOPES arriba: la tapa trasera del robot (borde a y 21.7) pisa aca y el modulo no puede subir
for xb in (18.0,37.0):
    f=f+Mf.hull_points([[xb,H-0.01,ZI+0.3],[xb+6,H-0.01,ZI+0.3],[xb,H-0.01,ZI+5.0],[xb+6,H-0.01,ZI+5.0],
                        [xb,H+2.4,ZI+2.7],[xb+6,H+2.4,ZI+2.7],[xb,H+2.4,ZI+5.0],[xb+6,H+2.4,ZI+5.0]])
for x in (W*0.2,W*0.8):                                                     # ventanitas para el clic de la tapa
    for y0 in (-0.1,H-T-0.1): f=f-box(x-3,x+3,y0,y0+T+0.2,D-1.6,D-0.6)
# ---------------- TAPA ATRAS (placa) v2 ----------------
J=0.15; PT=1.0                                     # placa finita (1 mm) para que las patas salgan bien
PF=D-0.6                                           # cara donde se montan los componentes
# atras queda TODO PLANO (pestaña + placa al mismo nivel): se imprime con esa cara en la cama, sin puentes
t=box(0,W,0,H,D,D+0.8)                                                  # pestaña de 0.8 que apoya en el borde del frente
t=t+box(T+J,W-T-J,T+J,H-T-J,PF,D+0.8)                                   # placa de 1 mm
for x in (W*0.2,W*0.8):                                               # pollerita SOLO donde estan los clics (no tapa a las trabas)
    t=t+(box(x-3.5,x+3.5,T+J,H-T-J,D-2.0,D)-box(x-3.6,x+3.6,T+J+1.2,H-T-J-1.2,D-2.1,D+0.1))
for x in (W*0.2,W*0.8):
    for y,sg in ((T+J,-1),(H-T-J,1)):
        t=t+Mf.hull_points([[x-2.8,y,D-1.5],[x+2.8,y,D-1.5],[x-2.8,y,D-0.7],[x+2.8,y,D-0.7],[x-2.8,y+sg*0.6,D-1.1],[x+2.8,y+sg*0.6,D-1.1]])
def pin(x,y,s=1.1): return box(x-s/2,x+s/2,y-s/2,y+s/2,0,D+5)
for dx in (-1.27,1.27): t=t-pin(COMP['led']+dx,yc)                          # LED 3 mm: patas a 2.54
t=t+(cz(COMP['led'],yc,2.6,PF-7.3,PF)-cz(COMP['led'],yc,1.65,PF-7.8,D))      # tubito LED (la punta asoma ~0.3)
# PAIR: taquito de 3 mm + cajoncito de paredes GRUESAS (1.6) con costillitas que lo aprietan (sin pestañitas frágiles)
px=COMP['pair']; PB=6.6; WL=1.6; HB=3.3
TQ=3.1
t=t+box(px-1.8,px+1.8,yc-3.0,yc+3.0,PF-TQ,PF)
caj=box(px-PB/2-WL,px+PB/2+WL,yc-PB/2-WL,yc+PB/2+WL,PF-TQ-HB,PF)-box(px-PB/2,px+PB/2,yc-PB/2,yc+PB/2,PF-TQ-HB-1,PF-TQ+0.01)
for sx in (-1,1):                                  # costados: libres abajo (pasan las patas) y con muescas
    caj=caj-box(px+sx*(PB/2+WL/2)-WL,px+sx*(PB/2+WL/2)+WL,yc-PB/2-WL-1,yc+PB/2+WL+1,PF-TQ,PF+0.1)
    caj=caj-box(px+sx*(PB/2+WL/2)-WL,px+sx*(PB/2+WL/2)+WL,yc-2.95,yc+2.95,PF-TQ-HB-1,PF)   # hueco donde salen las 4 patas
for sy in (-1,1):                                  # costillitas que aprietan (arriba y abajo)
    for dx in (-1.6,1.6):
        y0=yc+sy*PB/2; caj=caj+box(px+dx-0.5,px+dx+0.5,min(y0,y0-sy*0.15),max(y0,y0-sy*0.15),PF-TQ-HB,PF-TQ)
t=t+caj
# TRABAS: cuna cuadrada que las sostiene (paredes 1.6 a los lados, 0.8 arriba/abajo) con costillitas
LB=8.6; LH=4.0
for k in ('l1','l2'):
    xc=COMP[k]
    cu=box(xc-LB/2-1.6,xc+LB/2+1.6,yc-LB/2-0.6,yc+LB/2+0.6,PF-LH,PF)-box(xc-LB/2,xc+LB/2,yc-LB/2,yc+LB/2,PF-LH-1,PF+0.01)
    for sx in (-1,1):
        x0=xc+sx*LB/2
        for dy in (-2.0,2.0): cu=cu+box(min(x0,x0-sx*0.15),max(x0,x0-sx*0.15),yc+dy-0.5,yc+dy+0.5,PF-LH,PF)
    t=t+cu
for dx in (-3.25,3.25): t=t-box(COMP['pair']+dx-1.0,COMP['pair']+dx+1.0,yc-3.4,yc+3.4,0,D+5)   # ranuras para soldar a las patas
for k in ('l1','l2'):                                                         # trabas: patas a 5.0 x 2.5 (medido)
    for dx in (-2.5,2.5):
        for dy in (-2.5,0,2.5): t=t-pin(COMP[k]+dx,yc+dy)
for dx in (-2.5,2.5): t=t-cz(COMP['usb']+dx,yc,1.1,0,D+5)                    # cables del USB-C: 2 agujeros de 2.2 mm
def g(m,n,flip):
    mm=m.to_mesh(); s=trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts)
    if flip: s.vertices[:,2]=-s.vertices[:,2]; s.fix_normals()
    s.apply_translation(-s.bounds[0]); s.export('/mnt/user-data/outputs/Espresso_grande/'+n); print(n,s.extents.round(1),s.is_watertight,len(s.split()))
    return mm
g(f,'Modulo_salidas_FRENTE.stl',False); g(t,'Modulo_salidas_TAPA_atras.stl',True)
# version en coordenadas locales para chequear
for m,n in ((f,'mod_f.stl'),(t,'mod_t.stl')):
    mm=m.to_mesh(); trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts).export(n)
print('frente vs tapa %.3f'%((f^t).volume()))
