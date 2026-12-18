from soporte import *
plate=box(104.43,146.93,17.5,19.1,-13.4,50.6)
amp=box(137.93,151.93,21.1,24.9,9,28)
bed=M();ass=M()
for i,x in enumerate([109.17,142.19]):
 c=box(-1.6,0,11.5,17.5,-14.9,50.6)
 c+=box(-1.6,0.98,16.7,17.5,-13.5,50.6)
 for z in [-6.69,46.65]:
  c+=box(-1.6,9.5,11.5,14.5,z-4.1,z+4.1)
  c-=cyl(4.69,z,1.755)+cyl(4.99,z,1.755)+box(4.69,4.99,10,15,z-1.755,z+1.755)
 for a,d in [(-14.9,4),(34,50.6)]:
  c+=box(-1.6,0,16,20.5,a,d)+box(-1.6,1.0,19.35,20.5,a,d)
 c+=box(-1.6,1.45,14,20.5,-14.9,-13.5)
 if i:c=c.mirror((1,0,0))
 m=c.translate(([104.33,147.03][i],0,0))
 for o in [t,b,plate,amp,box(104.43,146.93,17.5,19.1,-13.4,120),box(137.93,151.93,21.1,24.9,9,120)]:
  print(i,(m^o).volume(),(m^o).bounding_box())
 for z in [-6.69,46.65]:
  assert (m^(cyl(x,z,1.65)+M.cylinder(2,3.5,3.5,48).rotate((-90,0,0)).translate((x,14.5,z)))).volume()<1e-5
 for delta in [-.25,0,.25]:
  u=m.translate((delta,0,0))
  for obj in [t,b,box(104.7,146.66,17.5,19.1,-13.4,120)]:
   assert (u^obj).volume()<1e-5
  for z in [-6.69,46.65]:
   head=M.cylinder(12,3.5,3.5,64).rotate((-90,0,0)).translate((x,14.5,z))
   shaft=M.cylinder(5,1.65,1.65,64).rotate((-90,0,0)).translate((x,10,z))
   assert (u^(shaft+head)).volume()<1e-5,(delta,(u^(shaft+head)).volume())
 ass+=m
 r=c.rotate((0,90 if i else -90,0))
 bed+=r.translate(-np.array(r.bounding_box()[:3])).translate((0,i*13,0))
print('amp', (amp^b).volume())
for h in range(0,90,2):
 assert ((ass+plate+amp).translate((0,h,0))^b).volume()<1e-5,h
f='Espresso_Guias_U_V2_3mm'
save(bed,f)
assert len(load(f).decompose())==2
import trimesh
q=trimesh.load(f+'.stl')
print(q.is_volume,q.is_watertight,q.extents)
