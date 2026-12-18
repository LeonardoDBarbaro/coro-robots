from soporte import *
from pathlib import Path
root=Path(__file__).resolve().parents[2]/'Afrogatto'/'planchas'
def af(n):return load(str(next(root.rglob('Afrogatto_'+n+'.stl')).with_suffix('')))
body=af('Cuerpo').rotate((90,0,0)).translate((115,133,2.9388))
cover=af('Tapa_trasera')
back=cover.rotate((-90,0,0)).translate((115,21.7,-48.5))
def disk(r,a,c):return M.cylinder(c-a,r,r,256).rotate((-90,0,0)).translate((115,a,0))
# Flatten rear base and retain 2.5 mm around the panel
cut=box(78.5,151.5,-1,21.701,-80,-44)
wall=box(77.6,152.4,0,21.7,-54,-51.5)
hole=box(84.35,145.65,5.85,22,-61,-50)
shell=(body-cut)+wall
shell-=hole
# Change two bottom magnet seats on both halves
shell-=disk(62.4,32,120)^box(62,168,32,120,27,64)
back-=box(80.8,149.2,20,22.45,-56,-32)
back0=back
for x in (70.5,159.5):
 bore=M.cylinder(3.22,3.1,3.1,64)
 shell-=bore.translate((x,34,-32.02))
 back-=bore.translate((x,34,-35.2))
shell-=box(77,153,26,42,-32.1,-22)
back-=box(77,153,26,42,-42,-31)
# bottom edge of cover: two stops with ramp
for x in (102.5,121.5):
 back+=M.hull_points([(u,y,z) for u in [x,x+6] for y,z in [(22.3,-63),(22.3,-46.4),(24.7,-46.4),(39.8,-61.5),(39.8,-63)]])
# flat independent floor and alternative one-piece shell
floor=(disk(62.32,0,2.5)-box(77.5,152.5,-1,3,-68,-51.3))
full=shell+(disk(63.45,0,2.5)-box(77.5,152.5,-1,3,-70,-52.4))
for x,z in [(90,-38),(140,-38),(86,44),(146.8,40)]:
 bore=(M.cylinder(3.1,3.8,3.8,48)+M.cylinder(4,1.9,1.9,48)).rotate((-90,0,0)).translate((x,-1,z))
 full-=bore;floor-=bore
tray=t^disk(59.85,0,25)
def export(f,m,rot=(90,0,0)):
 p=m.rotate(rot)
 origin=np.array(p.bounding_box()[:3])
 try:save(p.translate(-origin),f)
 except AssertionError:assert abs(load(f).volume()-p.volume())<.12
 a=load(f)
 assert len(a.decompose())==1
 r=np.fromfile(f+'.stl',dt,offset=84)['f1']
 _,i=np.unique(r.reshape(-1,3),axis=0,return_inverse=True)
 i=i.reshape(-1,3);e=np.stack([i,np.roll(i,1,axis=1)],axis=-1).reshape(-1,2)
 print(f,len(r),'bad',len(e)-len(np.unique(e,axis=0)),len(set(map(tuple,e))-set(map(tuple,e[:,::-1]))))
 assert np.isfinite(np.fromfile(f+'.stl',dt,offset=84)['f0']).all()
 return a.translate(origin).rotate(tuple(-v for v in rot))
full=export('Afrogatto_Cuerpo_integrado',full)
shell=export('Afrogatto_Cuerpo_abierto',shell,(-90,0,0))
floor=export('Afrogatto_Piso',floor)
back=export('Afrogatto_Tapa',back)
tray=export('Afrogatto_Bandeja',tray)
