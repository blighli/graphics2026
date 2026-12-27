"""从几何构件生成天文台的 Wavefront 文件。只依赖 Python 3 标准库。"""
from math import sin, cos, sqrt, pi, radians
from pathlib import Path
from random import Random

OUT = Path(__file__).resolve().parents[1] / 'assets'
OUT.mkdir(exist_ok=True)
TAU = 2*pi
O = (0, 0, -0.65)
rng = Random(31)
# 漫反射色（sRGB）、高光强度、发光亮度
palette = {
    'ivory': ('ebd4aa', .12, 0), 'sand': ('b38b6a', .12, 0),
    'slate': ('344361', .24, 0), 'tile': ('58627a', .15, 0),
    'iron': ('192b40', .52, 0), 'brass': ('efae51', .85, 0),
    'copper': ('be6336', .55, 0), 'jade': ('137880', .48, 0),
    'sea': ('21928e', .48, 0), 'rib': ('163f50', .45, 0),
    'lens': ('52d9fa', .9, .62), 'window': ('ffac48', .24, 2.4),
    'lamp': ('ffbf60', .28, 4), 'snow': ('deecff', .1, 0),
    'rock': ('32445d', .05, 0), 'cliff': ('45546a', .06, 0),
    'pine': ('164951', .06, 0), 'red': ('963930', .16, 0),
}
with (OUT/'summit.mtl').open('w') as mtl:
    for name,(color,ks,glow) in palette.items():
        rgb = [int(color[i:i+2],16)/255 for i in (0,2,4)]
        print('newmtl',name,file=mtl)
        print('Kd',*(round(x,5) for x in rgb),file=mtl)
        print('Ks',ks,ks,ks,file=mtl)
        print('Ns',round(15+80*ks),file=mtl)
        print('Ke',*(round(glow*x*x,5) for x in rgb),file=mtl)

verts, commands = {}, []
material = None

def group(name):
    commands.append('o '+name)

def face(mat,*points):
    global material
    if material != mat:
        commands.append('usemtl '+mat)
        material = mat
    ids = [verts.setdefault(tuple(round(x,5) for x in p),len(verts)+1) for p in points]
    ids = list(dict.fromkeys(ids))
    if len(ids) > 2:
        commands.append('f '+' '.join(map(str,ids)))

def add(a,b):
    return tuple(x+y for x,y in zip(a,b))

def scale(a,k):
    return tuple(x*k for x in a)

def cross(a,b):
    x,y,z = a
    i,j,k = b
    return (y*k-z*j,z*i-x*k,x*j-y*i)

def unit(v):
    return scale(v,1/sqrt(sum(x*x for x in v)))

def polar(c,r,a,h=0):
    return add(c,(r*sin(a),h,r*cos(a)))

def pairs(n,start=0,end=TAU):
    for i in range(n):
        yield start+(end-start)*i/n, start+(end-start)*(i+1)/n

def frustum(c,low,high,r,s,mat,n=64,capped=True,phase=0):
    for a,b in pairs(n,phase,phase+TAU):
        p,q = polar(c,r,a,low),polar(c,r,b,low)
        t,u = polar(c,s,a,high),polar(c,s,b,high)
        face(mat,p,q,u,t)
        if capped:
            face(mat,polar(c,0,0,high),t,u)
            face(mat,polar(c,0,0,low),q,p)

def drum(c,y,h,r,mat,n=64):
    frustum(c,y,y+h,r,r,mat,n)

def band(c,y,r,s,mat,h=.05,n=64):
    # 中空环带，内侧保留可通行空间
    for a,b in pairs(n):
        for k,j,l,m in [(r,y,r,y+h),(s,y+h,s,y),(r,y+h,s,y+h),(s,y,r,y)]:
            face(mat,polar(c,k,a,j),polar(c,k,b,j),polar(c,l,b,m),polar(c,l,a,m))

def rod(p,q,r,mat,n=10,top=None):
    axis = unit(add(q,scale(p,-1)))
    u = unit(cross((1,0,0) if abs(axis[1])>.95 else (0,1,0),axis))
    v = cross(axis,u)
    def rim(point,w,a):
        return add(point,add(scale(u,w*cos(a)),scale(v,w*sin(a))))
    end = r if top is None else top
    for a,b in pairs(n):
        A,B,C,D = rim(p,r,a),rim(p,r,b),rim(q,end,b),rim(q,end,a)
        face(mat,A,B,C,D)
        face(mat,p,B,A)
        face(mat,q,D,C)

def block(c,w,h,d,mat,a=0):
    # 局部 x 沿圆周，z 指向外侧
    def point(i,j,k):
        return add(c,(i*w*cos(a)+k*d*sin(a),j*h,k*d*cos(a)-i*w*sin(a)))
    b,t = [[point(i*.5,j,k*.5) for i,k in ((-1,1),(1,1),(1,-1),(-1,-1))] for j in (-.5,.5)]
    face(mat,*t)
    face(mat,*reversed(b))
    for i in range(4):
        face(mat,b[i-1],b[i],t[i],t[i-1])

def railing(c,r,y,h,count,start=0,end=TAU):
    for i,(a,b) in enumerate(pairs(count,start,end)):
        for dh in (.34*h,h):
            rod(polar(c,r,a,y+dh),polar(c,r,b,y+dh),.028,'brass',6)
        if i%2 == 0 or count<20:
            rod(polar(c,r,a,y),polar(c,r,a,y+h+.06),.042,'iron',6)
    rod(polar(c,r,end,y),polar(c,r,end,y+h+.06),.042,'iron',6)

def window(c,r,a,base,w,h):
    # 拱形窗扇、金属包边和窗棂
    def p(u,y,z=0):
        return add(polar(c,r+.017+z,a,base+y),(u*cos(a),0,-u*sin(a)))
    k = h-w
    block(p(0,k/2),2*w,k,.032,'window',a)
    for u in (-w,w):
        rod(p(u,0),p(u,k),.052,'iron',8)
    for t,s in pairs(12,0,pi):
        b,d = p(w*cos(t),k+w*sin(t)),p(w*cos(s),k+w*sin(s))
        face('window',p(0,k),b,d)
        rod(b,d,.053,'iron',6)
    block(p(0,-.025),2*w+.27,.105,.27,'sand',a)
    block(p(0,h/2,.04),.046,h,.042,'brass',a)
    for y in (k,k*.42):
        block(p(0,y,.04),2*w,.044,.04,'brass',a)

group('Basalt')
# 不规则山岩与积雪台地
for i,(a,b) in enumerate(pairs(48)):
    def edge(t,row):
        r = [6.38,6.74,6.53,5.45][row]+.22*sin(9*t+row)+.12*sin(17*t)
        y = [0,-.39,-1.22,-2.12][row]+.13*row*sin(7*t+row)
        return polar((0,0,0),r,t,y)
    for k in range(3):
        p,q,u,v = edge(a,k),edge(b,k),edge(b,k+1),edge(a,k+1)
        face('snow' if k==0 else 'rock',p,v,u)
        face('snow' if k==0 else rng.choice(['rock','cliff']),p,u,q)
    face('snow',(0,0,0),edge(a,0),edge(b,0))
    face('rock',(0,-2.2,0),edge(b,3),edge(a,3))
drum((0,0,0),0,.06,5.94,'snow')
drum(O,.04,.10,4.78,'tile')
band(O,.14,4.71,4.64,'brass',.015)
for a,b in pairs(40):
    rod(polar(O,3.32,a,.14),polar(O,4.63,a,.14),.013,'slate',5)

group('Rotunda')
R = 3.18
drum(O,.12,.61,R+.15,'slate')
drum(O,.69,.07,R+.08,'tile')
band(O,.76,2.52,2.44,'brass',.01)
# 正门跨过 0 度，内外两层墙在门洞处用拱券相连
gap = .294
def wall(a,b,ya,yb):
    for r in (R,R-.22):
        face('ivory',polar(O,r,a,ya),polar(O,r,b,yb),polar(O,r,b,4.21),polar(O,r,a,4.21))
    face('sand',polar(O,R,a,ya),polar(O,R-.22,a,ya),polar(O,R-.22,b,yb),polar(O,R,b,yb))

for a,b in pairs(72,gap,TAU-gap):
    wall(a,b,.75,.75)
    for y,h,r,m in [(.74,.26,3.27,'sand'),(1,.09,3.28,'brass'),(3.22,.22,3.31,'sand')]:
        face(m,polar(O,r,a,y),polar(O,r,b,y),polar(O,r,b,y+h),polar(O,r,a,y+h))
        face(m,polar(O,R,a,y+h),polar(O,r,a,y+h),polar(O,r,b,y+h),polar(O,R,b,y+h))
for a,b in pairs(24,0,pi):
    def arch(t):
        return gap*cos(t),2.34+.9*sin(t)
    x,y=arch(a)
    z,h=arch(b)
    wall(z,x,h,y)
    rod(polar(O,R+.03,x,y),polar(O,R+.03,z,h),.102,'sand',8)
    rod(polar(O,R+.09,x,y),polar(O,R+.09,z,h),.044,'brass',8)
for j in (-1,1):
    block(polar(O,R-.08,gap*j,1.53),.17,1.63,.44,'sand',gap*j)
    block(polar(O,R+.14,gap*j,1.53),.063,1.63,.08,'brass',gap*j)
for i in range(1,12):
    a=i*pi/6
    window(O,R,a,1.3,.355,1.48)
    window(O,-2.91,a+pi,1.49,.355,1.48)
    for j in (-.37,.37):
        block(polar(O,R-.215,a+j*.38,2.1),.095,2.67,.1,'copper',a+j*.38)
    if i<11:
        t=a+pi/12
        block(polar(O,R,t,2.14),.21,2.17,.17,'sand',t)
for y,r,h,m in [(3.36,3.5,.12,'iron'),(3.48,3.77,.14,'slate'),(3.62,3.81,.065,'brass'),
                (3.68,3.75,.04,'snow'),(4.05,3.35,.14,'rib'),(4.18,3.43,.11,'brass'),
                (4.29,3.38,.1,'iron')]:
    band(O,y,r,2.92,m,h)
railing(O,3.67,3.7,.45,56)
for a,b in pairs(28):
    if abs(sin(a))<.15 and cos(a)>0:
        continue
    rod(polar(O,R,a,2.98),polar(O,3.68,a,3.48),.071,'iron',6)
    block(polar(O,3.2,a,3.9),.33,.17,.06,'jade',a)

group('Stair')
for i in range(8):
    y=.76-i*.09
    z=2.66+i*.337
    block((0,y/2,z),2.48,y,.36,'slate')
    block((0,y-.022,z),2.53,.048,.365,'tile')
    block((0,y-.012,z+.17),2.51,.028,.036,'brass')
    for s in (-1,1):
        block((s*1.27,y/2,z),.2,y+.12,.356,'sand')
        if i%2==0 or i==7:
            rod((s*1.27,y,z),(s*1.27,y+.66,z),.041,'iron')
for s in (-1,1):
    rod((s*1.27,1.42,2.66),(s*1.27,.79,5.019),.054,'brass')

angle = radians(57)
def dome(c,r,y,open_roof):
    def p(a,b,t=0):
        return polar(c,(r+t)*cos(b),a,y+(r+t)*sin(b))
    for i,(a,b) in enumerate(pairs(32,angle-pi/8,angle-pi/8+TAU)):
        if open_roof and i<4:
            continue
        for j,(h,k) in enumerate(pairs(15,0,pi/2)):
            face(['jade','sea'][i%2],p(a,h),p(b,h),p(b,k),p(a,k))
            if i%2==0:
                rod(p(a,h),p(a,k),r*.014,'brass' if i in (4,8,16,24) else 'rib',6)
            if j in (2,7,11):
                rod(p(a,k),p(b,k),r*.009,'rib',5)
            if open_roof and i==31:
                rod(p(b,h),p(b,k),.07,'brass',6)
    drum(c,y+r-.045,.14,.145*r,'rib',32)
    drum(c,y+r+.086,.06,.138*r,'brass',32)
    frustum(c,y+r+.14,y+r+.42,.11*r,.018,'jade',20)
    rod(polar(c,0,0,y+r+.38),polar(c,0,0,y+r+.8),.026,'brass')
    frustum(c,y+r+.72,y+r+.92,.09,0,'brass',8)

group('Meridian_dome')
dome(O,3.33,4.37,True)
group('Refractor')
for y,h,r,m in [(.76,.21,1.09,'iron'),(.97,.10,1.0,'brass'),(1.07,.2,.81,'slate'),
                 (1.27,2.65,.56,'jade'),(1.33,.1,.62,'brass'),(2.01,.1,.58,'brass'),
                 (3.63,.35,.76,'iron'),(3.71,.09,.79,'brass'),(3.96,.31,.48,'copper')]:
    drum(O,y,h,r,m,32)
for a,b in pairs(12):
    block(polar(O,.56,a,2.84),.055,1.46,.044,'brass',a)
pivot=add(O,(0,4.42,0))
D=(sin(angle)*cos(.555),sin(.555),cos(angle)*cos(.555))
side=(cos(angle),0,-sin(angle))
up=cross(D,side)
def shaft(t,u=0,v=0):
    return add(add(pivot,scale(D,t)),add(scale(side,u),scale(up,v)))
for start,end,r,t,m in [(-2.42,-1.47,.16,.19,'brass'),(-1.58,-.46,.21,.38,'iron'),
    (-.51,2.7,.42,.45,'copper'),(2.65,4.6,.455,.53,'iron'),(4.62,5.72,.54,.618,'jade'),
    (5.70,5.9,.68,.68,'brass'),(5.9,5.94,.575,.575,'iron'),(5.94,5.951,.515,.515,'lens')]:
    rod(shaft(start),shaft(end),r,m,40,t)
# 凸透镜的截面近似为一段抛物线
for u,v in pairs(10,0,.513):
    rod(shaft(6.023-.26*u*u),shaft(6.023-.26*v*v),u,'lens',40,v)
for t,r in [(-2.4,.21),(-1.58,.26),(-.5,.46),(.48,.48),(2.65,.515),(3.47,.55),(4.4,.57),(4.62,.61),(5.6,.65)]:
    rod(shaft(t),shaft(t+.11),r,'brass',32)
for s in (-1,1):
    rod(shaft(0,s*.68),shaft(0,s*.46),.36,'brass',28)
    rod(shaft(0,s*.68),shaft(0,s*.69),.22,'iron',28)
for t in (3.83,4.85):
    rod(shaft(t,0,.44),shaft(t,0,.83),.07,'copper')
rod(shaft(3.59,0,.79),shaft(5.26,0,.79),.12,'iron',18)
rod(shaft(5.12,0,.79),shaft(5.28,0,.79),.15,'brass',18)
rod(shaft(5.28,0,.79),shaft(5.29,0,.79),.12,'lens',18)

group('Library')
annex=(-3.69,0,-1.75)
for y,h,r,m in [(.08,.49,1.72,'slate'),(.57,1.71,1.6,'ivory'),(.57,.15,1.68,'sand'),
                 (2.17,.13,1.73,'iron'),(2.29,.1,1.78,'brass'),(2.39,.09,1.77,'snow')]:
    drum(annex,y,h,r,m,40)
for i in range(10):
    window(annex,1.6,i*TAU/10,.93,.244,1.02)
dome(annex,1.59,2.44,False)

group('Armillary')
# 观测厅内的三圈浑仪
center=(0,1.92,1.10)
drum((0,0,1.10),.76,.14,.47,'iron',24)
drum((0,0,1.10),.9,.58,.16,'brass',18)
for i,tilt in enumerate((.16,1.07,1.95)):
    def rim(a):
        return add(center,scale((sin(a),cos(a)*cos(tilt),cos(a)*sin(tilt)),.48+i*.048))
    for a,b in pairs(48):
        rod(rim(a),rim(b),.026,'brass',6)
# 球形光源、刻度盘和地面八方星
for a,b in pairs(16,-pi/2,pi/2):
    frustum(center,.183*sin(a),.183*sin(b),.183*cos(a),.183*cos(b),'window',32,False)
for a,b in pairs(48):
    rod(add(center,(.48*sin(a),.48*cos(a),0)),add(center,(.51*sin(a),.51*cos(a),0)),.009,'copper',5)
band((0,0,1.1),.761,1.22,1.18,'brass',.007)
for a,b in pairs(8):
    c=(0,.764,1.10)
    tip=polar(c,1.17,a)
    for side in (-1,1):
        face('brass' if side==1 else 'sand',c,tip,polar(c,.55,a+side*pi/8))
for y in (1.18,3.25,3.6):
    band(O,y,3,2.89,'brass',.065)
for i in range(12):
    a=(i+.5)*TAU/12
    if cos(a)>.92:
        continue
    for j in (-1,1):
        rod(polar(O,2.81,a+j*.064,3.64),polar(O,.66,a,3.76),.055,'rib',6)
for a,b in pairs(32):
    block(polar(O,.577,a,2.245),.055,.20 if int(a*32/TAU+.5)%4==0 else .089,.02,'brass',a)
for i in range(1,8):
    a=i*TAU/8
    block(polar(O,2.48,a,1.08),1.27,.67,.45,'sand',a)
    block(polar(O,2.48,a,1.44),1.34,.10,.57,'iron',a)
    for j in range(7):
        h=rng.uniform(.18,.45)
        p=add(polar(O,2.48,a,1.49+h/2),scale((cos(a),0,-sin(a)),(j-3)*.125))
        block(p,.111,h,.22,rng.choice(['red','jade','copper','slate']),a)

group('Lanterns')
for x,z in [(-1.68,4.48),(1.68,4.48),(-3.92,1.94),(3.92,1.94),(2.9,-4.3),(-2.9,-4.3)]:
    c=x,0,z
    for y,h,r,m in [(.05,.25,.25,'iron'),(.29,1.13,.082,'iron'),(1.26,.16,.136,'brass'),
                    (1.4,.08,.26,'iron'),(1.47,.52,.186,'lamp'),(1.98,.09,.24,'brass')]:
        drum(c,y,h,r,m,8)
    for a,b in pairs(4):
        drum(polar(c,.201,a+.785),1.45,.56,.029,'iron',6)
    frustum(c,2.06,2.34,.31,.014,'rib',8)
group('Pines')
for x,z,h in [(-4.77,1.15,2.17),(-5.31,.08,1.56),(-3.77,3.5,1.12),(-3.18,4.6,.84),
              (4.5,1.22,2.72),(5.39,.31,1.75),(4.47,-2.29,2.21),(3.88,3.22,1.5),
              (3.26,4.43,.86),(-1.88,-5.19,2.45),(.21,-5.23,2.73),(1.27,-5.5,1.25)]:
    c=x,0,z
    drum(c,0,h*.38,.074*h,'sand',9)
    for i in range(4):
        y,r=(.16+.18*i)*h,(.32-.05*i)*h
        frustum(c,y,y+.46*h,r,0,'pine',9,phase=i)
        frustum(c,y+.073*h,y+.47*h,r*.9,0,'snow',9,phase=i)

with (OUT/'summit.obj').open('w') as obj:
    print('# Summit Observatory | Y up | meters\nmtllib summit.mtl',file=obj)
    for v in verts:
        print('v',*v,file=obj)
    print(*commands,sep='\n',file=obj)
print(len(verts),'positions,',sum(row.startswith('f ') for row in commands),'faces')
