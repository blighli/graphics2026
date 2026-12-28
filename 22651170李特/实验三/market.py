"""Generate the store, vending machines and roadside sign as OBJ groups."""
from pathlib import Path
from math import pi,sin,cos
from PIL import Image,ImageFont,ImageDraw
root=Path(__file__).parent
out=(root/'market.obj').open('w')
def emit(*a): print(*a,file=out)
emit('mtllib market.mtl')
palette=dict(ivory='ffefd2',blue='0c7286',teal='19c6bb',shade='283456',glass='375979',gold='fbb641',metal='8296a3',black='14223b',glow='fff3b5',red='ef3c39',warm='ffd895',cream='fff0be',rose='f586a1',green='8fbe42',wood='985739',lit='fff9db',white='fffef4')
with (root/'market.mtl').open('w') as f:
 for name,h in palette.items():
    print('newmtl',name,file=f)
    print('Kd',*(round(c/255,4) for c in bytes.fromhex(h)),file=f)
cnt=0
def loft(c,loops):
 global cnt
 emit('usemtl',c)
 n=len(loops[0]);start=cnt+1
 for ring in loops:
    for point in ring:
        emit('v',*('%.5f'%v for v in point));cnt+=1
 for k in range(start,cnt-n+1,n):
    for i in range(n):
        a=k+i;b=k+(i+1)%n;emit('f',a,b,b+n,a+n)
 emit('f',*reversed(range(start,start+n)))
 emit('f',*range(cnt-n+1,cnt+1))
def box(c,x,y,z,w,h,d,b=0):
 a=w/2;r=d/2
 shape=[(-a,r),(a,r),(a,-r),(-a,-r)]
 if b:shape=[(-a+b,r),(a-b,r),(a,r-b),(a,-r+b),(a-b,-r),(-a+b,-r),(-a,-r+b),(-a,r-b)]
 loft(c,[[(x+i,Y,z+j) for i,j in shape] for Y in (y-h/2,y+h/2)])
import random
random.seed(31)
def text(s,x,y,z,w,h,c='blue'):
    global cnt
    f=ImageFont.truetype('C:/Windows/Fonts/msyhbd.ttc',48)
    l,t,r,b=f.getbbox(s)
    mask=Image.new('1',(r-l,b-t));ImageDraw.Draw(mask).text((-l,-t),s,font=f,fill=1)
    emit('usemtl',c)
    for j in range(mask.height):
        i=0
        while i<mask.width:
            if not mask.getpixel((i,j)):i+=1;continue
            k=i
            while i<mask.width and mask.getpixel((i,j)):i+=1
            for u,v in [(k,j+1.03),(i,j+1.03),(i,j),(k,j)]:
                emit('v',round(x+w*(u/mask.width-.5),5),round(y+h*(.5-v/mask.height),5),z)
            emit('f',cnt+1,cnt+2,cnt+3,cnt+4);cnt+=4
def disc(x,y,z,r,c):
    loft(c,[[(x+r*cos(i*pi/20),y+r*sin(i*pi/20),Z) for i in range(40)] for Z in (z-.012,z)])
emit('g shop')
# Concrete shell, lit interior and projecting canopy
box('ivory',-2,.205,-3,10,.09,6.1)
box('ivory',-2,1.76,-6,10,3.24,.15)
box('metal',-2,3.33,-2.66,10.62,.4,7.52)
box('warm',-2,3.09,-2.66,10.52,.1,7.45)
box('shade',-2,4.09,-2.66,10.64,.18,7.53)
for x in (-6.9,2.9):
 box('ivory',x,1.73,-4.56,.2,3.26,3.)
 for z in [-3.,-1.52,0]:
    box('shade',x,1.7,z,.135,3,.123)
 for h in (.32,2.95):
    box('shade',x,h,-1.5,.126,.16,3.1)
 for h,color in [(1.14,'teal'),(1.055,'gold')]:
    box(color,x,h,-1.5,.1,.076,3.)
 for z in [-.5,-2,-3.5,-5]:
    box('shade',x+(.36 if x>0 else -.36),3.61,z,.11,1.,.031)
for j in range(3):
 z=1.128
 for c,y,h in [('blue',3.635,1.),('teal',3.998,.19),('lit',3.61,.618),('gold',3.24,.119)]:
    if j==0:box(c,-2,y,z,10.6,h,.078);z+=.067
    else:box(c,3.26 if j==1 else -7.26,y,-2.57,.095,h,7.47)
for x in [-6.1,-4.25,-2.38,-.51,1.36,2.68]:
 box('shade',x,1.64,.01,.071,2.99,.085)
for x,w in [(-5,3.86),(.98,3.81)]:
 for y,h,c in [(.346,.17,'metal'),(2.91,.13,'shade'),(1.07,.038,'gold'),(1.15,.078,'teal')]:
    box(c,x,y,.03,w,h,.055)
for x in (-3.08,-.93):
 box('blue',x,1.59,.09,.12,2.74,.16)
box('blue',-2,2.82,.09,2.2,.24,.18)
text('OPEN  24H',-2,2.815,.194,1.36,.148,'lit')
# Enamel lightbox
text('\u6674 \u7a7a \u4fbf \u5229 \u5e97',-2.82,3.61,1.316,3.38,.47,'blue')
text('SKY MART',.24,3.61,1.316,2.12,.35,'blue')
disc(-5.14,3.61,1.315,.276,'teal')
disc(-5.14,3.64,1.333,.17,'gold')
box('lit',-5.14,3.565,1.352,.52,.046,.011)
text('24h',2.53,3.61,1.32,.76,.35,'blue')
for i in range(5):
 for j in range(3):box('lit',-6+i*2,3.01,.63-j*2.28,1.41,.061,.16)
for i in range(4):
 box('metal',-5+i*2,4.45,-3.8,1.36,.67,1.)
 for j in range(7):box('shade',-5+i*2,4.23+j*.066,-3.28,1.13,.033,.034)
# Refrigerators and stocked shelves
colors=['red','gold','blue','teal','cream','rose','green']
def shelf(x,z,w,n):
 box('wood',x,1.15,z-.204,w,1.94,.05)
 for level in range(5):
    y=.39+level*.35
    box('warm',x,y,z,w,.054,.49)
    box('gold',x,y,z+.256,w,.037,.02)
    for j in range(n):
        X=x-w*.5+(j+.5)*w/n;h=random.uniform(.175,.29)
        box(random.choice(colors),X,y+.035+h/2,z+.074,w/n*.86,h,.24)
        box('cream',X,y+.063+h/2,z+.197,w/n*.68,.037,.013)
for i in range(5):
 x=-5.6+1.8*i
 box('shade',x,1.53,-5.6,1.78,2.58,.55)
 box('lit',x,2.53,-5.26,1.69,.32,.075)
 shelf(x,-5.02,1.68,9)
for z in [-.72,-2.72]:
 for x in [-5.,.96]:shelf(x,z,3.48,16)
for x,c,s in [(-5.6,'red','SALE'),(-4.08,'blue','ICE'),(1.84,'red','NEW')]:
 box(c,x,2.31,.086,.755,.912,.027)
 box('cream',x,2.31,.11,.701,.85,.02)
 box(c,x,2.535,.131,.66,.35,.018)
 text(s,x,2.537,.15,.55,.19,'lit')
 disc(x,2.117,.147,.178,'gold')
 disc(x-.047,2.15,.169,.089,'rose')
emit('g vending')
for x,c in [(-6.5,'red'),(2.47,'red')]:
 box(c,x,1.202,.51,.958,2.036,.803,.045)
 box('lit',x,1.546,.922,.855,1.022,.041)
 for i in range(3):
    for j in range(6):
        X=x-.34+j*.137;y=1.235+i*.319
        box(random.choice(colors),X,y,.96,.105,.192,.061)
        box('cream',X,y+.089,.96,.082,.034,.063)
        box('blue',X,y-.152,.961,.055,.021,.068)
    box('metal',x,1.114+i*.319,.98,.846,.048,.042)
 box('black',x,.5,.929,.68,.214,.036)
 box('shade',x+.24,.848,.927,.24,.176,.04)
 text('SODA',x-.15,.833,.958,.422,.11,'lit')
 box('black',x,.224,.55,.91,.14,.79)
# Freestanding roadside sign
emit('g beacon')
box('shade',3.96,2.52,1.45,.109,4.86,.16)
box('blue',3.96,4.48,1.45,1.35,1.42,.29)
box('lit',3.96,4.59,1.615,1.242,1.058,.066)
disc(3.96,4.79,1.67,.28,'teal')
disc(3.96,4.81,1.685,.176,'gold')
box('lit',3.96,4.735,1.70,.51,.046,.01)
text('SKY MART',3.96,4.296,1.683,1.094,.22,'blue')
text('24 HOURS',3.96,3.913,1.61,1.,.16,'lit')
out.close()
print(cnt,'vertices')
