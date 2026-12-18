"""Espresso. Geometría en mm basada en los generadores del 17/12/2026.
Ejecutar con Python, numpy, manifold3d y trimesh. Eje vertical del montaje Y.
"""
import numpy as np
import trimesh
from manifold3d import Manifold as M, CrossSection

def box(a,b,c,d,e,f):
    return M.cube((b-a,d-c,f-e)).translate((a,c,e))

def cyl(x,y,r,a,b,n=40):
    return M.cylinder(b-a,r,r,n).translate((x,y,a))

def post(x,z,r,a,b):
    return cyl(0,0,r,0,b-a).rotate((-90,0,0)).translate((x,a,z))

def thread(x,z,a,b):
    cs=CrossSection.circle(1.85,48).translate((.25,0))
    return M.extrude(cs,b-a,int((b-a)*24),(b-a)*360).rotate((-90,0,0)).translate((x,a,z))

def tray():
    # Base y muescas para los postes de la carcasa
    b=box(80,150,2.5,6.5,-35,50.5)+box(83.4,146.6,2.5,6.5,-41.7,-35)
    for x,z in [(90,-38),(86,44),(146.8,40)]:
        b-=thread(x,z,1.5,7.5)
    c=box(108.6,144.6,6.5,9.5,-37.6,-10.6)-box(109.8,143.4,7.3,12.5,-36.4,-11.8)
    c-=box(111.8,141.4,6.5,7.31,-34.4,-13.8)
    for x in (106,147.2):
        c+=post(x,-24.1,2.6,6.49,8.9)
        c-=thread(x,-24.1,1.5,9)
    b+=c
    for i in (1,14):
        for j in (1,22):
            x,z=106.63+2.54*i,-9.23+2.54*j
            b+=post(x,z,3.4,6,11.5)
            b-=thread(x,z,5.9,11.6)
    c=box(80.35,101.85,6.5,19.65,-31.5,40.5)-cyl(91.1,16.65,9.15,-29.5,38.5,64)
    c-=box(88.1,94.1,7.5,21,-32.5,41.5)
    c-=box(85.61,96.59,17.15,21,-32.5,41.5)
    b+=c
    for z in (-14,20):
        b-=box(78.95,103.25,3.7,7.1,z-1.75,z+1.75)
    b-=thread(140,-38,1.5,7.0)
    return b

def save(m,name):
    mm=m.rotate((90,0,0)).to_mesh()
    s=trimesh.Trimesh(mm.vert_properties[:,:3],mm.tri_verts)
    s.apply_translation(-s.bounds[0])
    s.export(name+'.stl')
    s=trimesh.load(name+'.stl')
    print(name,s.extents,s.volume,s.is_volume,s.body_count,len(s.split(only_watertight=False)))
    assert s.is_volume and s.body_count==1

if __name__=='__main__':
    g=box(89,141,2.5,6,-51.05,-41.7)+box(82.65,147.35,2.5,6,-51.05,-46.35)
    for x in (82.65,145.75):
        g+=box(x,x+1.6,6,12,-48.25,-46.35)
    save(g,'Espresso_Prueba_guia')
    save(tray()+g,'Espresso_Bandeja_v2')
    from manifold3d import Mesh
    def load(path):
        s=trimesh.load(path)
        return M(Mesh(np.array(s.vertices,np.float32),np.array(s.faces,np.uint32)))
    body=load('cuerpo.stl').rotate((180,0,0)).translate((115,84,54))
    assert body.volume()>0
    for x,z in [(85.5,-39.5),(144.8,-40)]:
        body+=post(x,z,3.95,0,2.5)
    for x,z in [(90,-38),(140,-38)]:
        body-=post(x,z,3.8,-1,2.1)+post(x,z,1.9,-1,3)
        assert (body^post(x,z,1.89,-1,3)).volume()<1e-5
    m=body.translate((-115,-84,-54)).rotate((180,0,0)).to_mesh()
    name='Espresso_Cuerpo_GRANDE_v2.stl'
    trimesh.Trimesh(m.vert_properties[:,:3],m.tri_verts).export(name)
    s=trimesh.load(name)
    print(s.is_volume,s.body_count,s.extents)
    assert s.is_volume and s.body_count==1
    print('interferencia',((tray()+g)^body).volume())
    t=load('Espresso_Bandeja_v2.stl').rotate((-90,0,0)).translate((80,2.5,50.5))
    for x in (90,140):
        ring=post(x,-38,3.69,2.501,6.499)-post(x,-38,2.12,2,7)
        print('faltante', (ring-t).volume())
        assert (ring-t).volume()<1e-4
    assert (t^load(name).rotate((180,0,0)).translate((115,84,54))).volume()<1e-4
