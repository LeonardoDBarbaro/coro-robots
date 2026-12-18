import asientos
from asientos import *
for n,m,ax,z,h,pts in work():
 print(n,z,len(pts),flush=True)
 asientos.out=out=root/n.split('_')[0];out.mkdir(exist_ok=True)
 try:
  assert len(pts)==4
  old=m
  for x,y in pts:
   def disc(r,d,height):return M.cylinder(height,r,r,96).translate((x,y,z-d))
   move=n.startswith('Meka_Cabeza') and abs(abs(y)- (27.6 if 'tapa' in n else 36.475))<.1
   if move:
    patch=(old.slice(z-3.45)^md.CrossSection.circle(3.35,64).translate((x,y))).extrude(3.44).translate((0,0,z-3.44))
    m=m+patch
    x=np.sign(x)*42;y=24.125 if 'tapa' in n else -33
    m=m+disc(4.35,5.6,5.6)
    plug=disc(4.35,5.6,5.6)
   else:
    assert (old^disc(2.95,h-.01,h-.02)).volume()<.001
    assert (old^disc(2.95,h+.1,.08)).volume()>1.4
   if n.startswith('Espresso'):
    plug=disc(3.55,h+.06,h+.06)
    if abs(x)>54:
     plug-=M.cube((2.7,3,h+1)).translate((x-1.35,y+(3.0 if y<0 else -6.0),z-h-.5))
   elif not move:
    plug=disc(3.4 if h==3.5 else 3.16,h+.05,h-2.94)
    if n.startswith('Meka_Cabeza'):
     plug=plug^(old^disc(3.5,h+.5,.45)).translate((0,0,.32))
   m=(m+plug)-tool(x,y,z)
   assert (m^disc(3,3,3)).volume()<.0001
   assert (m^disc(2.98,3.05,.04)).volume()>1.10
  assert np.allclose(m.bounding_box(),old.bounding_box(),atol=.001)
  save(m.rotate((-ax,0,0)),n+'_6x3')
 except Exception:
  raise
asientos.out=out=root/'Espresso'
p=M.cube((16,16,6))-tool(8,8,6)
save(p,'Prueba_6x3')
a=p+p.rotate((90,0,0)).translate((0,30,0))
q=a.to_mesh();f=out/'Prueba_6x3_Arriba_y_Lateral.stl';tr.Trimesh(q.vert_properties,q.tri_verts).export(f)
q=tr.load(f);assert q.is_volume and len(q.split())==2 and all(r.bounds[0,2]==0 for r in q.split())
