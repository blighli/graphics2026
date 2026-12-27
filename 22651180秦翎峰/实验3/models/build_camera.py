"""Rebuild the included twin-lens camera. Python 3, no dependencies."""
from pathlib import Path
from math import sin, cos, pi, tau
root = Path(__file__).parent
palette = dict(
    enamel=(.025,.145,.154,.32,64), leather=(.018,.068,.072,.12,18),
    graphite=(.014,.019,.025,.28,52), brass=(.72,.38,.115,.86,88),
    ivory=(.95,.84,.54,.26,42), steel=(.38,.43,.47,.72,76),
    ruby=(.74,.036,.016,.46,58), glass=(.012,.043,.092,.95,125))
with (root/'camera.mtl').open('w') as m:
    for name,(r,g,b,s,n) in palette.items():
        print(f'newmtl {name}\nKd {r} {g} {b}\nKs {s} {s} {s}\nNs {n}',file=m)
out=(root/'camera.obj').open('w')
print('mtllib camera.mtl',file=out)
count=0

# Sweep circular or rounded rectangular sections along the local Z axis.
def sweep(mat,center,sections,axis=0,rot=0):
    global count
    print('usemtl',mat,file=out)
    start=count+1
    n=len(sections[0][1])
    for z,points in sections:
        for u,v in points:
            x,y=u*cos(rot)-v*sin(rot),v*cos(rot)+u*sin(rot)
            p=[(x,y,z),(z,y,-x),(-z,y,x),(x,z,-y)][axis]
            print('v',*('%.5f'%(a+b) for a,b in zip(center,p)),file=out)
            count+=1
    print('f',*reversed(range(start,start+n)),file=out)
    for j in range(len(sections)-1):
        for i in range(n):
            a=start+j*n+i
            b=start+j*n+(i+1)%n
            print('f',a,b,b+n,a+n,file=out)
    print('f',*range(count-n+1,count+1),file=out)

def box(m,x,y,z,w,h,d,r=0,axis=0,rot=0):
    b=min(r*.35,d*.26)
    def section(t):
        if not r:return [(w*i/2,h*j/2) for i,j in [(1,1),(-1,1),(-1,-1),(1,-1)]]
        return [((w/2-r)*i+(r-t)*cos(a),(h/2-r)*j+(r-t)*sin(a))
                for k,(i,j) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)])
                for l in range(7) for a in [(k+l/6)*pi/2]]
    sweep(m,(x,y,z),[(-d/2,section(b))]+([(-d/2+b,section(0)),(d/2-b,section(0))] if b else [])+[(d/2,section(b))],axis,rot)

def disc(m,x,y,z,r,d,axis=0,n=80,teeth=0):
    b=min(.024,d*.24,r*.16)
    if teeth:n=teeth*2
    def ring(t):
        return [((r-t-.012*(i%2 if teeth else 0))*cos(i*tau/n),
                 (r-t-.012*(i%2 if teeth else 0))*sin(i*tau/n)) for i in range(n)]
    sweep(m,(x,y,z),[(-d/2,ring(b)),(-d/2+b,ring(0)),(d/2-b,ring(0)),(d/2,ring(b))],axis)

box('enamel',0,0,0,2.46,3.56,1.5,.21)
for s in [-1,1]:
    box('leather',1.225*s,0,0,1.32,2.99,.04,.09,1)
    for y,m,h in [(1.65,'graphite',.29),(1.49,'brass',.042),(1.785,'brass',.055)]:
        box(m,0,s*y,0,2.51,1.56,h,.17,3)
    for y in [-1.29,1.29]:
        disc('brass',s*1.26,y,0,.087,.055,1,24)
    for i,(r,d,m) in enumerate([(.49,.09,'brass'),(.46,.21,'graphite'),(.41,.07,'brass'),(.36,.028,'enamel'),(.18,.04,'steel'),(.12,.04,'graphite')]):
        disc(m,s*[1.27,1.41,1.53,1.57,1.59,1.62][i],.46,0,r,d,1 if s>0 else 2,64,54 if i==1 else 0)
    for k in range(24):
        a=k*tau/24
        box('ivory',s*1.59,.46+.30*sin(a),-.30*cos(a),.08 if k%3==0 else .04,.014,.012,axis=1,rot=a)
    disc('steel',s*1.28,-.89,0,.24,.12,1)
    disc('graphite',s*1.37,-.89,0,.20,.10,1,48,30)
    disc('brass',s*1.43,-.89,0,.095,.045,1)
box('leather',0,0,-.76,2.28,2.93,.055,.13)
box('graphite',0,.48,-.81,1.45,1.12,.09,.09)
box('brass',0,.48,-.863,1.30,.97,.03,.06)
box('enamel',0,.48,-.89,1.22,.89,.04,.05)
disc('ruby',0,-.74,-.84,.16,.11)
for y,w,d,h,m in [(1.87,2.13,1.32,.14,'enamel'),(1.96,2.07,1.26,.05,'brass'),(2.035,2.1,1.29,.11,'graphite'),(2.10,1.8,1.03,.055,'leather')]:
    box(m,0,y,0,w,d,h,.09,3)
box('leather',0,0,.76,2.34,2.94,.05,.14)
box('brass',0,-.055,.81,1.85,2.83,.12,.27)
box('graphite',0,-.055,.87,1.78,2.76,.11,.25)
for y in [.635,-.715]:
    z=.92
    for r,d,m in [(.657,.08,'steel'),(.626,.095,'graphite'),(.596,.05,'brass'),(.581,.125,'graphite'),(.557,.045,'brass'),(.528,.055,'graphite'),(.408,.035,'brass'),(.381,.04,'graphite'),(.346,.024,'steel'),(.326,.025,'graphite'),(.297,.02,'glass')]:
        disc(m,0,y,z+d/2,r,d,teeth=80 if d==.125 else 0)
        z+=d
    for i in range(48):
        a=tau*i/48
        box('ruby' if i==12 else 'ivory',.466*cos(a),y+.466*sin(a),1.373,.076 if i%4==0 else .034,.013,.012,rot=a)
for x in [-1.05,1.05]:
    for y in [-1.31,1.29]:
        disc('steel',x,y,.80,.063,.048,n=20)
        box('graphite',x,y,.827,.088,.013,.009,rot=.63)
for x,y,m in [(.73,.0,'ruby'),(-.73,0,'steel')]:
    disc('brass',x,y,.99,.138,.16,n=40)
    disc(m,x,y,1.09,.105,.068,n=40)
# Raised five-row lettering on the maker's plate.
box('brass',0,1.604,.822,1.52,.34,.09,.052)
box('enamel',0,1.604,.87,1.46,.296,.034,.038)
glyphs=[[4,4,4,4,7],[5,5,5,5,7],[5,7,7,5,5],[7,2,2,2,7],[0,0,0,0,0],[7,4,7,5,7],[7,1,7,4,7]]
for j,rows in enumerate(glyphs):
    for i,row in enumerate(rows):
        for k in range(3):
            if row & (4>>k):
                box('ivory',(j-3)*.18+(k-1)*.037,1.604+(2-i)*.041,.899,.038,.042,.024)
out.close()
