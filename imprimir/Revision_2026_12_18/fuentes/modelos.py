from pathlib import Path
import numpy as np
base=Path(__file__).resolve().parents[2]
F={}
for folder in ['Presso/Espresso_grande','Afrogatto/planchas','Lumbro/planchas','Meka/planchas','Narirish/planchas','Latella/planchas']:
 for f in (base/folder).rglob('*.stl'):
  if not (f.stem.endswith(('_Cuerpo','_Cabeza','_Cuello','_Tapa_trasera','_Cabeza_tapa_trasera','_Tapa_trasera_boca_abajo','_tapa_trasera_magnetica','_carcasa_del_motor')) or f.stem in ['Espresso_Cabeza_GRANDE_v11','Espresso_Tapa_trasera_GRANDE','Espresso_Cabeza_tapa_trasera_GRANDE']):continue
  if f.stat().st_size<200:raise RuntimeError(f'Falta git lfs pull para {f}')
  F[f.stem]=(f,np.fromfile(f,'3f,(3,3)f,u2',offset=84)['f1'].reshape(-1,3))

import manifold3d as md
M=md.Manifold
def load(v):
 a,i=np.unique(v,axis=0,return_inverse=True)
 return M(md.Mesh(a.copy(),i.reshape(-1,3).astype('uint32')))
def models():
 for n,(g,v) in F.items():
  if not n.endswith(('_Cuello','_Cabeza','_carcasa_del_motor','_Cabeza_GRANDE_v11')):continue
  ax=0 if 'Cuello' in n else 90
  m=load(v).rotate((ax,0,0));z=m.bounding_box()[5];q=m.slice(z-1).to_polygons()[-1]
  x,y=(q.min(0)+q.max(0))/2
  yield n,ax,m.translate((-x,-y,-z)),x,y,z
