import trimesh, numpy as np, manifold3d
from manifold3d import Manifold
P='/home/claude/coro-robots/imprimir/Presso/planchas/'
S=np.array([1.12,1.12,1.35]); PIV=np.array([115.0,178.5,7.0])
def M(m): return Manifold(manifold3d.Mesh(np.asarray(m.vertices,np.float32),np.asarray(m.faces,np.uint32)))
def T(m):
    mm=m.to_mesh(); return trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts)
esc=lambda v: PIV+(v-PIV)*S
# ---- cabeza: STL -> glb, escalar, -> STL nuevo
h=trimesh.load(P+'Presso_Cabeza.stl'); v=h.vertices
g=np.c_[v[:,0]+115, 198.45-v[:,1], 32-v[:,2]]
arriba=g[:,1]>178.5
g[arriba]=esc(g[arriba])   # el cuello (encastre al cuerpo) queda en medida original
ZF=PIV[2]+(32-PIV[2])*S[2]; YC=PIV[1]+(198.45-PIV[1])*S[1]
toS=lambda g: np.c_[g[:,0]-115, YC-g[:,1], ZF-g[:,2]]
h2=trimesh.Trimesh(toS(g),h.faces)
H=M(h2)
# servo (medidas reales): eje en X115, Y eje escalado; orejas a 8.3 mm detras del cuadrante
Yeje=PIV[1]+(221.5-PIV[1])*S[1]; Zcuad=PIV[2]+(25.8-PIV[2])*S[2]; Zorej=Zcuad-8.3
yh=YC-Yeje; z0=ZF-(Zorej+4.5); z1=ZF-Zorej
# MARCO para el servo: placa de 6.5 mm (orejas atras), colgada del techo por tiras de 1 mm que siguen la forma del techo
from manifold3d import Manifold as Mf
yh=yh+2.0   # todo el soporte del servo 2 mm mas abajo
xa,xb=95.6-115,123.4-115
x0=xa-6.0; x1=xb+6.0
# placa DETRAS de las orejas: las orejas apoyan en su cara de adelante y se atornillan desde adelante
z0b=z1+2.5; z1=z0b+6.5
yba=yh+7.0+4.5
fr=None
for xi in np.arange(x0,x1,1.0):
    loc,_,_=h2.ray.intersects_location([[xi+0.5,yh,(z0b+z1)/2]],[[0,-1,0]])
    yt=max(l for l in loc[:,1] if l<yh)-1.0
    tira=Mf.cube([1.0,yba-yt,z1-z0b]).translate([xi,yt,z0b])
    # cartela a 45 grados detras de la placa, solo fuera del servo
    if xi< 93.0-115-1 or xi>126.0-115:
        loc2,_,_=h2.ray.intersects_location([[xi+0.5,yh,z0b-4]],[[0,-1,0]])
        yt2=max(l for l in loc2[:,1] if l<yh)-1.0
        L=min(7.0, yba-yt2-1)
        pts=[[xi,yt2,z0b],[xi+1,yt2,z0b],[xi,yt2+L,z0b],[xi+1,yt2+L,z0b],[xi,yt2,z0b-L],[xi+1,yt2,z0b-L],[xi,yt2,z0b+0.1],[xi+1,yt2,z0b+0.1]]
        tira=tira+Mf.hull_points(pts)
    fr=tira if fr is None else fr+tira
fr=fr-Mf.cube([24.6, 14.0, z1-z0b+2]).translate([97.2-115, yh-7.0, z0b-1])
fr=fr-Mf.cube([3.6, 4.5, z1-z0b+2]).translate([121.8-115, yh+2.5, z0b-1])   # muesca del cable: punta derecha
for x in (xa,xb):
    fr=fr-Mf.cylinder(z1-z0b+2,0.9,0.9,24).translate([x,yh,z0b-1])
H=H+fr
# MODULITO del servo: placa perforada de 32 x 30 mm acostada, entra desde atras por 2 guias en el piso
XC=28.0; YB=15.1; ZA,ZB=25.0,55.0      # centro en x, altura de la placa (5 mm sobre el piso), largo de las guias
for sx in (1,-1):
    xin=XC+sx*14.1                      # cara interna de la guia
    x_lo=min(xin, xin+sx*4.5)
    g=Mf.cube([4.5, 21.0-12.2, ZB-ZA]).translate([x_lo,12.2,ZA])
    ranura=Mf.cube([2.5+0.01, 1.8, ZB-ZA-1.5+0.01]).translate([min(xin,xin+sx*2.5),YB-0.9,ZA+1.5])   # deja 1.5 mm de tope adelante
    H=H+(g-ranura)
techo='marco'
cab=T(H); cab.export('Espresso_Cabeza_GRANDE_v8.stl'); print('cabeza',cab.extents.round(1),cab.is_watertight,len(cab.split()),'techo',techo)
# ---- tapa: sacar la cuna y escalar
L=trimesh.load(P+'Presso_Cabeza_tapa_trasera.stl'); LC=L.bounds.mean(0)
Lm=M(L)-Manifold.cube([35,27,33]).translate([-19,-8,2.6])
Lt=T(Lm); gc=np.array([115,208.95,-9.0])
gl=esc(Lt.vertices-LC+gc); Lt2=trimesh.Trimesh(gl-gl.min(0)*[0,0,1]-[115,0,0]-[0,gl[:,1].mean(),0],Lt.faces)
Lt2.vertices[:,2]-=Lt2.vertices[:,2].min()
Lt2.export('Espresso_Cabeza_tapa_trasera_GRANDE.stl'); print('tapa',Lt2.extents.round(1),Lt2.is_watertight)
# chequeo servo vs tapa escalada (en glb)
sv_body=Manifold.cube([22.8,12.2,22.7]).translate([98.1,Yeje-2.0-6.1,Zcuad-4.7-22.7])
tap=M(trimesh.Trimesh(gl,Lt.faces)); cabg=M(trimesh.Trimesh(np.c_[cab.vertices[:,0]+115,YC-cab.vertices[:,1],ZF-cab.vertices[:,2]],cab.faces))
print('servo vs tapa %.1f mm3, servo vs cabeza %.1f mm3, tapa vs cabeza %.1f'%((sv_body^tap).volume(),(sv_body^cabg).volume(),(tap^cabg).volume()))
# ---- piezas planas del medidor: solo XY x1.12
for n,o in [('Presso_cuadrante_D_blanco.stl','Espresso_cuadrante_D_GRANDE.stl'),('Presso_marco_del_medidor_en_D_pieza_aparte_se_pega.stl','Espresso_marco_medidor_GRANDE.stl'),('Presso_ojo_pieza_aparte_se_pega.stl','Espresso_ojo_GRANDE.stl')]:
    m=trimesh.load(P+n); m.apply_scale([1.12,1.12,1.0]); m.export(o); print(o,m.extents.round(1))
