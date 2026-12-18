import numpy as np,manifold3d as md
M=md.Manifold
dt='3f,(3,3)f,u2'
def load(f):
 t=np.fromfile(f+'.stl',dt,offset=84)['f1']
 v,i=np.unique(t.reshape(-1,3),axis=0,return_inverse=True)
 a=M(md.Mesh(v.copy(),i.reshape(-1,3).astype('uint32')))
 assert a.volume()>0
 return a
def save(a,f):
 m=a.to_mesh();t=m.vert_properties[m.tri_verts]
 n=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
 r=np.zeros(len(t),dt);r['f1']=t;r['f0']=n/np.linalg.norm(n,axis=1)[:,None]
 open(f+'.stl','wb').write(bytes(80)+len(t).to_bytes(4,'little')+r.tobytes())
 q=load(f)
 assert abs(q.volume()-a.volume())<.01
def box(x,X,y,Y,z,Z):return M.cube((X-x,Y-y,Z-z)).translate((x,y,z))
t=load('Espresso_Bandeja_v2').rotate((-90,0,0)).translate((80,2.5,50.5))
b=load('Espresso_Cuerpo_GRANDE_v2').rotate((180,0,0)).translate((115,84,54))
def cyl(x,z,r):return M.cylinder(5,r,r,56).rotate((-90,0,0)).translate((x,10,z))
