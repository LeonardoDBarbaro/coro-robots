import cairocffi as cairo
P=36; NJ,NI=24,16; M=130; LEG=470
W,H=NJ*P+2*M+LEG+60, NI*P+2*M+150
s=cairo.ImageSurface(cairo.FORMAT_RGB24,W,H); c=cairo.Context(s); c.set_source_rgb(1,1,1); c.paint()
X=lambda j: M+j*P+P/2; Y=lambda i: M+i*P+P/2
def dot(j,i,r,col): c.new_path(); c.arc(X(j),Y(i),r,0,6.2832); c.set_source_rgb(*col); c.fill()
def ring(j,i,r,col,lw=3): c.new_path(); c.arc(X(j),Y(i),r,0,6.2832); c.set_source_rgb(*col); c.set_line_width(lw); c.stroke()
def txt(x,y,t,sz=14,col=(0.1,0.1,0.1),bold=False,center=False):
    c.select_font_face('Sans',0,1 if bold else 0); c.set_font_size(sz)
    if center: x-=c.text_extents(t)[4]/2
    c.set_source_rgb(*col); c.move_to(x,y); c.show_text(t)
def wire(pts,col,lw=4.5,a=0.92):
    c.new_path(); c.move_to(X(pts[0][0]),Y(pts[0][1]))
    for j,i in pts[1:]: c.line_to(X(j),Y(i))
    c.set_source_rgba(*col,a); c.set_line_width(lw); c.set_line_join(1); c.set_line_cap(1); c.stroke()
def puente(a,b): wire([a,b],(0.55,0.55,0.58),11,1.0)
def num(j,i,n,col=(0,0,0)):
    c.new_path(); c.arc(X(j),Y(i),11,0,6.2832); c.set_source_rgb(*col); c.fill(); txt(X(j),Y(i)+5,str(n),13,(1,1,1),True,True)
c.rectangle(M,M,NJ*P,NI*P); c.set_source_rgb(0.88,0.76,0.5); c.fill()
for j in range(NJ):
    for i in range(NI): dot(j,i,3.6,(0.6,0.43,0.2))
# ESP32
c.new_path(); c.rectangle(X(2)-P*0.45,Y(1.45)+P*0.6,P*20.9,P*10.0); c.set_source_rgba(0.12,0.16,0.38,0.10); c.fill_preserve(); c.set_source_rgb(0.12,0.16,0.38); c.set_line_width(2); c.set_dash([8,6]); c.stroke(); c.set_dash([])
txt(X(12),Y(7)+6,'ESP32 DevKit V1 (en zócalos hembra)',18,(0.12,0.16,0.38),True,True)
txt(X(12),Y(8)+12,'USB del ESP32 ← este lado  ·  antena →',13,(0.12,0.16,0.38),False,True)
top=['VIN','GND','D13','D12','D14','D27','D26','D25','D33','D32','D35','D34','VN','VP','EN']
bot=['3V3','GND','D15','D2','D4','RX2','TX2','D5','D18','D19','D21','RX0','TX0','D22','D23']
# MAX arriba, invertido: VIN j6 ... LRC j12
mp={6:'VIN',7:'GND',8:'SD',9:'GAIN',10:'DIN',11:'BCLK',12:'LRC'}
# --- PUENTES (gris): agujeros vecinos unidos con estaño ---
for p in [((5,0),(5,1)),((5,1),(5,2)),((5,0),(6,0)),      # 5V: entrada (5,0) -> VIN ESP y VIN MAX
          ((7,1),(7,0)),((7,1),(6,1)),((6,1),(6,2))]:     # GND: entrada (7,1) -> GND MAX y GND ESP
    puente(*p)
# --- señales al MAX: derecho para arriba ---
for j,col in ((10,(0.1,0.65,0.3)),(11,(0.15,0.4,0.9)),(12,(0.95,0.7,0.0))): wire([(j,2),(j,0)],col,6)
# --- botones: derecho para arriba ---
wire([(13,2),(13,0)],(0.95,0.45,0.05),6); wire([(14,2),(14,0)],(0.6,0.2,0.8),6)
# --- LED ---
wire([(7,2),(7,3),(20,3),(20,0)],(0.9,0.3,0.5))
# --- JST 1 (izquierda, filas 7-11) ---
wire([(5,2),(5,7),(0,7)],(0.85,0.1,0.1))
wire([(6,2),(6,8),(0,8)],(0.1,0.1,0.1))
wire([(9,2),(9,9),(0,9)],(0.3,0.7,0.9))
wire([(10,12),(10,10),(0,10)],(0.85,0.55,0.75))
wire([(9,12),(9,11),(0,11)],(0.55,0.35,0.15))
# --- JST 2 (derecha, filas 4-8) ---
wire([(13,12),(13,4),(23,4)],(0.0,0.6,0.6))
wire([(14,12),(14,5),(23,5)],(0.8,0.6,0.0))
wire([(19,12),(19,6),(23,6)],(0.4,0.3,0.9))
wire([(6,12),(6,13),(19.5,13),(19.5,7),(23,7)],(0.1,0.1,0.1))
wire([(5,12),(5,14),(20.2,14),(20.2,8),(23,8)],(0.95,0.6,0.6))
# pines ESP
for k in range(15):
    dot(5+k,2,7.5,(0.1,0.12,0.3)); dot(5+k,12,7.5,(0.1,0.12,0.3))
    txt(X(5+k),Y(2)+P*0.95,top[k],10,(0.1,0.12,0.3),True,True); txt(X(5+k),Y(12)-P*0.65,bot[k],10,(0.1,0.12,0.3),True,True)
for j,l in mp.items(): dot(j,0,7.5,(0.75,0.1,0.4)); txt(X(j),M-10,l,10,(0.65,0.05,0.35),True,True)
txt(X(9),M-30,'MAX98357A parado (bornera del parlante para afuera)',12,(0.65,0.05,0.35),True,True)
# entrada y pads
dot(5,0,8.5,(0.85,0.1,0.1)); dot(7,1,8.5,(0.1,0.1,0.1))
txt(X(3.3),Y(0)+5,'5V →',12,(0.75,0.05,0.05),True,True); txt(X(8.6),Y(1)+18,'← GND',12,(0,0,0),True,True)
txt(X(4.2),M-48,'ENTRADA del módulo de carga',12,(0.7,0.05,0.05),True,True)
for j,i,l in ((13,0,'PAIR'),(14,0,'BTN2'),(20,0,'LED')):
    ring(j,i,10,(0.1,0.55,0.25),3); txt(X(j),M-10,l,10,(0.1,0.45,0.2),True,True)
c.new_path(); c.rectangle(X(5)-10,Y(1)-10,X(6)-X(5)+20,20); c.set_source_rgba(0.15,0.3,0.7,0.35); c.fill()
txt(X(5.5),Y(1)+28,'C',12,(0.15,0.3,0.7),True,True)
# JST
def jst(j0,labs,name):
    c.new_path(); c.rectangle(X(j0)-P/2,Y(14.6)-P/2,5*P,1.5*P); c.set_source_rgb(0.97,0.97,0.94); c.fill_preserve(); c.set_source_rgb(0.4,0.4,0.4); c.set_line_width(2); c.stroke()
    for k in range(5): dot(j0+k,15,6.5,(0.35,0.35,0.35)); txt(X(j0+k),Y(16)+2,labs[k],10,(0.2,0.2,0.2),True,True)
    txt(X(j0+2),Y(13.9)+2,name,12,(0.3,0.3,0.3),True,True)

def jstv(j,i0,labs,name,lado):
    x0=X(j)-P*0.75 if lado<0 else X(j)-P*0.75
    c.new_path(); c.rectangle(X(j)-P*0.6,Y(i0)-P/2,P*1.2,5*P); c.set_source_rgb(0.97,0.97,0.94); c.fill_preserve(); c.set_source_rgb(0.4,0.4,0.4); c.set_line_width(2); c.stroke()
    for k in range(5):
        dot(j,i0+k,6.5,(0.35,0.35,0.35))
        xt=X(j)-P*0.9 if lado<0 else X(j)+P*0.9
        c.select_font_face('Sans',0,1); c.set_font_size(11); w=c.text_extents(labs[k])[4]
        txt(xt-(w if lado<0 else 0),Y(i0+k)+4,labs[k],11,(0.2,0.2,0.2),True)
    txt(X(j)+(-P*0.9 if lado<0 else P*0.9)-(70 if lado<0 else 0),Y(i0)-P*0.8,name,12,(0.3,0.3,0.3),True)
jstv(0,7,['5V','GND','D14','RX2','D4'],'JST 1 (5V)',-1)
jstv(23,4,['D18','D19','D23','GND','3V3'],'JST 2 (3.3V)',1)
for j,i in ((1,1),(1,14),(22,1),(22,14)): ring(j,i,14,(0.9,0.15,0.1),3); dot(j,i,7,(1,1,1))
# leyenda / pasos
lx=M+NJ*P+110; ly=M-40
txt(lx,ly,'Orden para soldar (de lo bajo a lo alto)',18,(0,0,0),True); ly+=32
pasos=['Cortar 24 × 16 agujeros, agrandar los 4 ○ rojos a 3.5 mm.',
'Puentes de estaño (gris): 5V y GND, sin cables.',
'Cables por ABAJO, en líneas rectas como el dibujo.',' Ninguno se cruza. Hacé uno, probá, seguí.',
'Zócalos hembra del ESP32 (2 × 15) y la tira de 7 del MAX.',
'Capacitor C ACOSTADO hacia la izquierda (si va parado',' choca con el ESP32): + en (5,1), − en (6,1).',' ¡Esos 2 agujeros NO se unen entre sí!',
'Los 2 JST.',
'Cables a botones / LED / parlante (el LED lleva',' su resistencia de 220 Ω en la pata, con termo).',
'Antes de enchufar el ESP32: tester entre 5V y GND',' (que NO dé 0 Ω) y alimentar sin el ESP32.']
for k,t in enumerate(pasos):
    if not t.startswith(' '): num_k=sum(1 for q in pasos[:k+1] if not q.startswith(' '))
    txt(lx,ly,(f'{num_k}. ' if not t.startswith(' ') else '    ')+t.strip(),13.5); ly+=23
ly+=12; txt(lx,ly,'Conexiones',16,(0,0,0),True); ly+=26
items=[((0.55,0.55,0.58),'puentes de estaño: 5V y GND (sin cables)'),
((0.95,0.7,0.0),'D25 → LRC   (derecho)'),((0.15,0.4,0.9),'D26 → BCLK (derecho)'),((0.1,0.65,0.3),'D27 → DIN   (derecho)'),
((0.95,0.45,0.05),'D33 → PAIR (derecho)'),((0.6,0.2,0.8),'D32 → BTN2 (derecho)'),((0.9,0.3,0.5),'D13 → LED'),
((0.85,0.1,0.1),'VIN → JST1 5V'),((0.1,0.1,0.1),'GND → JST1 y JST2'),((0.3,0.7,0.9),'D14 → JST1'),((0.85,0.55,0.75),'RX2 (16) → JST1'),((0.55,0.35,0.15),'D4 → JST1'),
((0.0,0.6,0.6),'D18 → JST2'),((0.8,0.6,0.0),'D19 → JST2'),((0.4,0.3,0.9),'D23 → JST2'),((0.95,0.6,0.6),'3V3 → JST2')]
for col,t in items:
    c.new_path(); c.move_to(lx,ly-5); c.line_to(lx+30,ly-5); c.set_source_rgb(*col); c.set_line_width(6); c.stroke(); txt(lx+40,ly,t,13); ly+=23
txt(M,H-60,'Vista desde ARRIBA (lado de los componentes). Del lado de las soldaduras todo queda espejado.',15,(0.3,0.3,0.3),True)
txt(M,H-34,'La otra pata de botones y LED: a cualquier GND (pin 2 de un JST o la entrada GND).  MAX: GAIN y SD sin conectar.',14,(0.3,0.3,0.3))
s.write_to_png('/mnt/user-data/outputs/Espresso_grande/Protoboard_base_ESP32.png')
