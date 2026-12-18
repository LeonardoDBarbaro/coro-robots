from modelos import *
import trimesh
out=Path('Cuellos');out.mkdir(exist_ok=True)
def export(m,f):
 a=m.to_mesh()
 q=trimesh.Trimesh(a.vert_properties,a.tri_verts)
 q.apply_translation([0,0,-q.bounds[0,2]])
 q.export(f)
 q=trimesh.load(f)
 print(f,q.is_volume,q.body_count,flush=True)
 assert q.is_volume and q.body_count==1
def cy(r,h,d):return M.cylinder(h,r,r,160).translate((0,0,-d))
for n,ax,m,x,y,z in models():
 name=n.split('_')[0];k=name[0]
 start,end,r={'E':(11.2,20.8,18),'N':(13.6,18.95,18),'A':(11.5,19.7,32.4),'M':(9.4,17.7,25),'L':(9.4,17.7,25) if name=='Lumbro' else (11.2,14,17)}[k]
 folder=out/name;folder.mkdir(exist_ok=True)
 core=m-(cy(90,end-start+.02,end)-cy(15.005,end+3,end+1)) if name!='Latella' else m
 h=end-start
 def ring(r):
  u=cy(r,h,end)-cy(15.25,h+2,end+1)
  if name=='Lumbro':u-=M.cube((80,40,40)).translate((-40,-57.9,-30))
  return u
 a=ring(r)
 print(name,(a^core).volume(),(m-core).volume(),flush=True)
 assert (a^core).volume()<.0001
 export(core.translate((x,y,z)).rotate((-ax,0,0)),folder/(n+'_D30.stl'))
 export(a,folder/(name+'_Anillo.stl'))
 if k=='E':
  for radius in [20,22]:export(ring(radius),folder/('Espresso_Anillo_D%d.stl'%(radius*2)))
  test=core^cy(25,16,15)
  export(test,folder/'Prueba_rosca_y_cuello.stl')
  export(cy(18,3,3)-cy(15.25,5,4),folder/'Prueba_anillo.stl')
