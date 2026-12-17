import trimesh,numpy as np,json
sx=lambda x:115+(x-115)*1.07
out=trimesh.Scene()
def add(n,m,col):
    m=m.copy(); m.visual=trimesh.visual.ColorVisuals(m,face_colors=col); m.apply_scale(0.001); out.add_geometry(m,node_name=n,geom_name=n)
c=trimesh.load('Espresso_Cuerpo_GRANDE.stl'); w=c.vertices
add('cuerpo',trimesh.Trimesh(np.c_[w[:,0]+115,84-w[:,1],54-w[:,2]],c.faces),[200,40,40,255])
add('bandeja',trimesh.load('Espresso_Bandeja_base_glb.stl'),[235,225,205,255])
B=lambda a,b2,col,n: add(n,trimesh.creation.box(bounds=[a,b2]),col)
YT=6.5; xu=sx(96)
B([109.8,YT+0.8,-36.4],[143.4,YT+2.4,-11.8],[30,80,200,255],'carga')
B([105.36,YT+5,-10.5],[146.0,YT+6.6,50.46],[180,150,60,255],'placa')
B([111.7,YT+6.6,-5],[140.0,YT+19,46.5],[30,30,40,255],'esp32')
p=trimesh.creation.cylinder(radius=9,height=65); p.apply_transform(trimesh.transformations.rotation_matrix(0,[1,0,0])); p.apply_translation([91.1,YT+10.4,0.5])
add('pila',p,[20,120,200,255])
add('modF',trimesh.load('modF_glb.stl'),[200,40,40,255]); add('modT',trimesh.load('modT_glb.stl'),[245,200,60,255])
YC=12.5; PF=-55.5+12.3      # cara de la placa de atras del modulo
for xc in (84.5+25.5,84.5+36.5):
    B([xc-4,YC-4,PF-8],[xc+4,YC+4,PF],[240,240,240,255],'traba%d'%xc)
    B([xc-2.9,YC-2.9,PF-9.6-5.2+0.6],[xc+2.9,YC+2.9,PF-9.6],[30,30,30,255],'key%d'%xc)
xp=84.5+14.5; B([xp-3,YC-3,PF-3.1-3],[xp+3,YC+3,PF-3.1],[30,30,30,255],'pair')
c2=trimesh.creation.cylinder(radius=2.9,height=5.7); c2.apply_translation([xp,YC,-55.5-3+2.85]); add('pairkey',c2,[240,240,240,255])
l=trimesh.creation.cylinder(radius=1.5,height=5.3); l.apply_translation([84.5+5,YC,PF-7.3-2.65]); add('led',l,[255,60,60,255])
B([84.5+50.5-7.2,YC-2.75,-55.9],[84.5+50.5+7.2,YC+2.75,-46],[20,20,20,255],'usbc')
for px_ in (109.8-1.2-2.6, 109.8+33.6+1.2+2.6):
    pz=-36.4+12.3; B([px_-3.2 if px_<125 else px_-5.4, 6.5+3.2, pz-4],[px_+5.4 if px_<125 else px_+3.2, 6.5+4.8, pz+4],[255,140,0,255],'presilla%d'%px_)
out.export('base.glb')
