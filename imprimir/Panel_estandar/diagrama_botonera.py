import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Circle, Rectangle
fig,ax=plt.subplots(figsize=(12,7.5));ax.set_xlim(0,120);ax.set_ylim(0,75);ax.axis('off')
ax.set_title('Botonera Espresso — vista desde ATRÁS (adentro del robot)',fontsize=15,weight='bold')
ax.add_patch(FancyBboxPatch((4,40),112,26,boxstyle='round,pad=0.5',fc='#eee',ec='k'))
W=61;sx=lambda x:4+(W-x)*112/W*0.95+3
def pin(x,y,c='#c90'):ax.add_patch(Circle((x,y),0.9,fc=c,ec='k',zorder=5))
# USB
x=sx(50.5);ax.add_patch(Rectangle((x-6,48),12,8,fc='#bbb',ec='k'));ax.text(x,58,'USB-C',ha='center',weight='bold')
pin(x-2.5,46);pin(x+2.5,46);ax.text(x,42,'→ módulo de carga\n(no va al JST)',ha='center',fontsize=8,color='#a00')
# latches
for xx,name,col,note in((25.5,'LATCH 1\nENCENDIDO','#a00','→ módulo de carga\n(no va al JST)'),(36.5,'LATCH 2\nMÚSICA','#06c',None)):
    x=sx(xx);ax.add_patch(Rectangle((x-6,45),12,12,fc='#ddd',ec='k'));ax.text(x,57.5,name,ha='center',weight='bold',fontsize=9)
    for dx in(-2.5,0,2.5):
        for dy in(-2.5,0,2.5)[::2]+(0,) if False else (-2.5,2.5):pin(x+dx,51+dy,'#999')
    if note:ax.text(x,41,note,ha='center',fontsize=8,color='#a00')
# active pins latch2: middle-top (com) and left-top
L2=sx(36.5);pin(L2,53.5,'#06c');pin(L2-2.5,53.5,'#222')
P=sx(14.5);ax.add_patch(Circle((P,51),4.5,fc='#ddd',ec='k'));ax.text(P,58.5,'PAIR',ha='center',weight='bold')
pin(P-2.5,51,'#0a0');pin(P+2.5,51,'#222')
Lx=sx(5);ax.add_patch(Circle((Lx,51),2,fc='#ffe066',ec='k'));ax.text(Lx,58.5,'LED',ha='center',weight='bold')
pin(Lx-1.3,51,'#f80');pin(Lx+1.3,51,'#222');ax.text(Lx+1.3,47.5,'corta (−)',fontsize=7,ha='center')
# GND chain
g=[(L2-2.5,53.5),(P+2.5,51),(Lx+1.3,51)]
ax.plot([g[0][0],g[0][0],g[1][0],g[1][0]],[g[0][1],62.5,62.5,g[1][1]],'k',lw=3,zorder=4);ax.plot([g[1][0],g[2][0]],[g[1][1],g[2][1]],'k',lw=3,zorder=4)
ax.text((L2+P)/2,63.5,'alambre GND común (por arriba, sin tocar el latch 1)',ha='center',fontsize=9,weight='bold')
# JST
jx,jy=30,14
ax.add_patch(Rectangle((jx-2,jy-3),62,10,fc='#fff',ec='k',lw=2));ax.text(jx+29,jy+9,'JST 5 pines → placa ESP32',ha='center',weight='bold',fontsize=11)
pins=[('D32\nmúsica','#06c',(L2,53.5)),('D33\nPAIR','#0a0',(P-2.5,51)),('D13\nLED (220Ω en placa ESP)','#f80',(Lx-1.3,51)),('GND','#222',g[-1]),('libre','#ccc',None)]
for i,(t,c,src) in enumerate(pins):
    x=jx+5+i*12;pin(x,jy+2,c);ax.text(x,jy-8,t,ha='center',fontsize=8)
    if src:ax.plot([src[0],src[0],x,x],[src[1],30,30-i*1.5,jy+3],color=c,lw=2)
ax.text(60,2,'Patas del latch: usá la del medio + una de la punta de la MISMA fila (chequealo con el tester: cambia al apretar).',ha='center',fontsize=9,style='italic')
plt.savefig('/mnt/user-data/outputs/Diagrama_botonera.png',dpi=130,bbox_inches='tight')
