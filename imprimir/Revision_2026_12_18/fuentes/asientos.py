from modelos import *
from collections import Counter
import trimesh as tr
fs=[Path('Espresso_Cuerpo_GRANDE_v2.stl'),Path('Cuellos/Espresso/Espresso_Cabeza_GRANDE_v11_D30.stl'),F['Espresso_Cabeza_tapa_trasera_GRANDE'][0],F['Espresso_Tapa_trasera_GRANDE'][0]]
def items():
 for i,(f,z,h) in enumerate(zip(fs,[100,67.5,10.8,8],[3.2,4.32,4.32,3.2])):
  m=load(np.fromfile(f,'3f,(3,3)f,u2',offset=84)['f1'].reshape(-1,3))
  a,b=(3.472,3.472) if i in (1,2) else (3.317,3.1)
  coords=[[(37.985,52),(54.035,-70)],[(52.08,-37.594),(52.08,14.486)],[(52.08,-26.319),(52.08,25.761)],[(37.985,-62.5),(54.035,59.5)]][i]
  yield i,m,z,h,a,b,coords
def others():
 for n,(g,v) in F.items():
  if not n.startswith(('Afrogatto','Meka','Narirish','Latella','Lumbro')) or any(w in n for w in ['Cuello','disco','Base','Cupula']):continue
  if n.endswith('_Cabeza'):g=next((Path('Cuellos')/n.split('_')[0]).glob('*D30.stl'))
  if n in ['Afrogatto_Cuerpo','Afrogatto_Tapa_trasera']:g=Path('Afrogatto_Cuerpo_integrado.stl' if n.endswith('Cuerpo') else 'Afrogatto_Tapa.stl')
  m=load(np.fromfile(g,'3f,(3,3)f,u2',offset=84)['f1'].reshape(-1,3))
  ax={'Afrogatto_Cuerpo':90,'Afrogatto_Tapa_trasera':-90,'Meka_Cuerpo':90,'Meka_Tapa_trasera':90,'Lumbro_Cuerpo':90,'Lumbro_Tapa_trasera_boca_abajo':180}.get(n,0)
  m=m.rotate((ax,0,0))
  yield n,m,ax
def save(m,n):
 a=m.to_mesh()
 q=tr.Trimesh(a.vert_properties,a.tri_verts)
 f=out/(n+'.stl')
 q.export(f)
 r=tr.load(f)
 print(n,r.is_volume,r.body_count,flush=True)
 assert r.is_volume and r.body_count==1 and r.is_watertight
def flutes(x,y,a,b,z,h):
 return M.batch_boolean([M.cylinder(h+.5,.75,.75,40).translate((x+(a-.35)*np.cos(t),y+(b-.35)*np.sin(t),z-h+.25)) for t in np.arange(6)*np.pi/3],md.OpType.Add)
root=Path('Imanes_6x3');root.mkdir(exist_ok=True)
def work():
 for i,m,z,h,a,b,coords in items():
  yield ['Espresso_Cuerpo_v2','Espresso_Cabeza_v11_D30','Espresso_Tapa_Cabeza','Espresso_Tapa_Cuerpo'][i],m,0,z,h,[(s*x,y) for x,y in coords for s in [1,-1]]
 for n,m,ax in others():
  z=m.bounding_box()[5]
  if n in ['Narirish_Cuerpo','Latella_Cuerpo']:z=100
  if n in ['Afrogatto_Cuerpo','Lumbro_Cuerpo','Meka_Cuerpo']:
   z=97 if n=="Afrogatto_Cuerpo" else float(Counter(m.to_mesh().vert_properties[:,2]).most_common(1)[0][0])
  pts=[(q.min(0)+q.max(0))/2 for q in m.slice(z-1).to_polygons() if 6.15<np.ptp(q,0)[0]<6.65 and 6.15<np.ptp(q,0)[1]<6.65]
  if n.startswith('Meka_Cabeza'):pts.extend([(s*46,27.6 if 'tapa' in n else -36.475) for s in [-1,1]])
  yield n,m,ax,z,3.5 if n.startswith('Lumbro') else 3.2,pts
def tool(x,y,z):return M.cylinder(3.5,3.1,3.1,96).translate((x,y,z-3))+flutes(x,y,3.1,3.1,z,3)
