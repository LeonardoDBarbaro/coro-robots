from asientos import *
total=0
for n,old,ax,z,h,pts in work():
 f=root/n.split('_')[0]/(n+'_6x3.stl')
 m=load(np.fromfile(f,'3f,(3,3)f,u2',offset=84)['f1'].reshape(-1,3)).rotate((ax,0,0))
 assert m.volume()>0
 for x,y in pts:
  if n.startswith('Meka_Cabeza') and abs(abs(y)- (27.6 if 'tapa' in n else 36.475))<.1:
   x=np.sign(x)*42;y=24.125 if 'tapa' in n else -33
   boundary=md.CrossSection([old.slice(z-3.5).to_polygons()[0]])
   print(n,'outside',(md.CrossSection.circle(4.35,96).translate((x,y))-boundary).area())
  def cy(r,d,height):return M.cylinder(height,r,r,96).translate((x,y,z-d))
  assert (m^cy(3,3,3)).volume()<.001,n
  assert (cy(2.99,3.06,.05)-m).volume()<.001,n
  assert (m^tool(x,y,z)).volume()<.002,n
  total+=1
print(total)

assert total==88
