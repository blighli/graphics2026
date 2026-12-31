"""Run with blender --background --python scripts/build_models_blender.py."""
import bpy, bmesh, struct, zlib, random
from pathlib import Path
from math import sin, cos, pi, tau, radians, sqrt
from mathutils import Matrix, Vector
import numpy as np

out = Path(__file__).resolve().parents[1] / 'models'
(out/'textures').mkdir(parents=True,exist_ok=True)
gold,bronze,ink,sea,bone,ruby,dial = 'Champagne','Bronze','Onyx','Atlantic','Pearl','Garnet','Meridian'
palette = {
    gold: (.57,.285,.075,.88,92), bronze:(.23,.073,.022,.6,48),
    ink:(.016,.034,.051,.24,70), sea:(.011,.085,.114,.42,115),
    bone:(.77,.65,.43,.33,40), ruby:(.42,.017,.012,.65,128),
    dial:(.04,.08,.12,.2,65),
    'Brick':(.44,.043,.023,.17,30),'Chalk':(.68,.59,.44,.11,22),
    'Slate':(.075,.097,.125,.08,18),'Basalt':(.037,.05,.065,.09,16),
    'Glass':(.95,.46,.09,.8,105),'Verdigris':(.03,.23,.195,.37,55)
}
I=Matrix.Identity(4)
def turn(a): return Matrix.Rotation(a,4,'Z')
def shift(*p): return Matrix.Translation(p)
front=Matrix.Rotation(pi/2,4,'X')
def reset():
    global frame,group,parts
    bpy.ops.wm.read_factory_settings(use_empty=True)
    frame=I
    group='Base'
    parts=[]
    for key,c in palette.items():
        bpy.data.materials.new(key).diffuse_color=(*c[:3],1)

def mesh(mat,v,f,bevel=0,smooth=True,sub=0):
    data=bpy.data.meshes.new(mat)
    data.from_pydata(v,[],f)
    bm=bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(data)
    bm.free()
    data.transform(frame)
    ob=bpy.data.objects.new(mat,data)
    bpy.context.collection.objects.link(ob)
    data.materials.append(bpy.data.materials[mat])
    parts.append((group,mat,ob))
    for face in data.polygons: face.use_smooth=smooth
    if bevel:
        b=ob.modifiers.new('Rolled edges','BEVEL')
        b.width=bevel
        b.segments=3
        b.angle_limit=.42
        w=ob.modifiers.new('Face weights','WEIGHTED_NORMAL')
        w.keep_sharp=True
    if sub:
        mod=ob.modifiers.new('Silk','SUBSURF')
        mod.levels=mod.render_levels=sub
    return ob

def bridge(n,m,loop=False):
    return [(i*n+j,i*n+(j+1)%n,(i+1)%m*n+(j+1)%n,(i+1)%m*n+j)
            for i in range(m if loop else m-1) for j in range(n)]

def lathe(mat,profile,n=80,loop=False,bev=0,p=(0,0,0),smooth=True):
    x,y,z=p
    v=[(x+r*cos(tau*j/n),y+r*sin(tau*j/n),z+h) for r,h in profile for j in range(n)]
    f=bridge(n,len(profile),loop)
    if not loop: f.extend([tuple(range(n)),tuple(range(len(v)-n,len(v)))])
    return mesh(mat,v,f,bev,smooth)

def disc(mat,r,z,h,b=.008,n=64,x=0,y=0,r2=None):
    return lathe(mat,[(r,z),(r2 or r,z+h)],n,bev=b,p=(x,y,0))
def ring(mat,r,z,d,n=80,m=8,p=(0,0,0)):
    lathe(mat,[(r+d*cos(tau*i/m),z+d*sin(tau*i/m)) for i in range(m)],n,True,p=p)
def prism(mat,xy,z,h,b):
    n=len(xy)
    mesh(mat,[(x,y,k) for k in (z,z+h) for x,y in xy],
         bridge(n,2)+[tuple(range(n)),tuple(range(n,2*n))],b)
def box(mat,x,y,z,w,d,h,b=.006):
    prism(mat,[(x+i*w/2,y+j*d/2) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]],z,h,b)

def bake_groups():
    bpy.context.view_layer.update()
    deps=bpy.context.evaluated_depsgraph_get()
    groups={}
    for g,mat,ob in parts:
        data=bpy.data.meshes.new_from_object(ob.evaluated_get(deps))
        bpy.data.objects.remove(ob,do_unlink=True)
        obj=bpy.data.objects.new(g+'_'+mat,data)
        bpy.context.collection.objects.link(obj)
        groups.setdefault((g,mat),[]).append(obj)
    bpy.ops.object.select_all(action='DESELECT')
    for objects in groups.values():
        for obj in objects: obj.select_set(True)
        bpy.context.view_layer.objects.active=objects[0]
        if len(objects)>1: bpy.ops.object.join()
        objects[0].select_set(False)
    bpy.ops.object.select_all(action='SELECT')

# Rasterise the enamel and the matching linear reflectance mask in dial coordinates.
def artwork():
    def png(name,a):
        def chunk(k,d):
            return struct.pack('>I',len(d))+k+d+struct.pack('>I',zlib.crc32(k+d))
        data=b''.join(b'\0'+row.tobytes() for row in a)
        (out/'textures'/name).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',1024,1024,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(data,8))+chunk(b'IEND',b''))
    a=(np.arange(2048,dtype='f')+.5)/1024-1
    x,y=np.meshgrid(a,-a)
    r=np.hypot(x,y)
    t=np.arctan2(x,y)
    wave=np.cos(235*r+5*np.sin(24*t))*np.cos(235*r-5*np.sin(24*t))
    rgb=np.zeros((*r.shape,3),'f')
    spec=rgb.copy()
    rgb[:]=[12,47,65]+(14*wave+13*r)[:,:,None]
    spec[:]=[26,39,46]+(17*wave)[:,:,None]
    def paint(mask,c=(243,191,97),s=(185,129,63)):
        rgb[mask]=c
        spec[mask]=s
    paint((r>.664)&(r<.918),(222,202,161),(40,37,30))
    for rad,w in [(.32,.003),(.565,.003),(.59,.006),(.65,.005),(.67,.006),(.905,.006),(.925,.004)]:
        paint(abs(r-rad)<w)
    paint((r>.594)&(r<.647)&(np.cos(t*120)>.7))
    paint((r>.93)&(r<.99)&(np.cos(t*60)>.93))
    # Eight-point faceted compass rose
    u=abs((t+pi/8)%(pi/4)-pi/8)
    star=r*(np.cos(u)+4*np.sin(u))<.54
    paint(star,(169,101,39))
    paint(star&(np.sin(t*8)>0))
    # Engraved serif Roman chapter ring
    for i,label in enumerate('XII I II III IV V VI VII VIII IX X XI'.split()):
        theta=i*pi/6
        cx,cy=.79*sin(theta),.79*cos(theta)
        mask=(abs(x-cx)<.23)&(abs(y-cy)<.23)
        X=x[mask]*cos(theta)-y[mask]*sin(theta)
        Y=x[mask]*sin(theta)+y[mask]*cos(theta)-.79
        widths=[.056 if c=='I' else .108 for c in label]
        l=-sum(widths)/2
        mark=False
        for c,w in zip(label,widths):
            q=X-l-w/2
            l+=w
            if c=='I': stroke=abs(q)<.012
            elif c=='X': stroke=(abs(q+.51*Y)<.013)|(abs(q-.51*Y)<.006)
            else: stroke=(abs(q+.26*(Y+.079))<.012)|(abs(q-.26*(Y+.079))<.006)
            mark=mark|((abs(Y)<.08)&(stroke|((abs(Y)>.073)&(abs(q)<w*.41)&((c!='V')|(Y>0)))))
        tmp=mask.copy()
        tmp[mask]=mark
        paint(tmp,(20,32,40),(19,19,19))
    for name,img in [('enamel',rgb),('reflection',spec)]:
        png(name+'.png',img.reshape(1024,2,1024,2,3).mean((1,3)).clip(0,255).astype('uint8'))

def chronometer():
    global frame
    reset()
    artwork()
    base=turn(radians(29))
    frame=base
    # Stepped elliptical plinth and twin swept supports
    frame=base@Matrix.Diagonal((1,.53,1,1))
    lathe(ink,[(.94,0),(.94,.055),(.89,.09),(.87,.15),(.78,.21)],bev=.014)
    ring(gold,.897,.091,.017)
    disc(bronze,.795,.19,.045,.012)
    for s in [-1,1]:
        frame=base
        prism(sea,[(s*x,y) for x,y in [(.22,-.14),(.65,-.14),(.65,.14),(.22,.14)]],.224,.18,.043)
        disc(gold,.155,.39,.15,.018,32,.48*s,0,.105)
    # Case, pendant bow and winding crown
    face=base@shift(0,0,1.48)@front
    frame=face
    ring(gold,.216,0,.032,64,10,(0,1.398,0))
    frame=base
    lathe(bronze,[(.115,2.57),(.09,2.69),(.137,2.72),(.137,2.84),(.084,2.88)],bev=.009)
    for k in range(24):
        frame=base@turn(tau*k/24)
        box(gold,0,.136,2.726,.018,.014,.11,.004)
    frame=face
    lathe(sea,[(.86,-.263),(1.02,-.24),(1.12,-.16),(1.15,-.09),(1.15,.105),(1.11,.19),(1,.23)],112,bev=.023)
    for r,z,d,m in [(1.117,-.16,.026,bronze),(1.146,-.102,.016,gold),(1.15,.11,.017,gold),(1.097,.2,.053,bronze),(1.096,.238,.022,gold),(.976,.259,.025,gold),(.94,.253,.012,bronze),(.84,-.258,.019,gold)]:
        ring(m,r,z,d,112)
    lathe(ink,[(.935,.22),(1.09,.205),(1.09,.251),(.935,.251)],112,True,.006)
    for k in range(60):
        frame=face@turn(tau*k/60)
        if k%5==0:
            prism(gold,[(-.038,1.016),(0,.978),(.038,1.016),(0,1.064)],.248,.026,.005)
            disc(ruby,.016,.273,.009,.003,12,0,1.018)
        else:
            box(gold,0,1.026,.248,.012,.045,.014,.003)
        box(bronze,0,1.148,-.065,.032,.014,.134,.005)
    frame=face
    ob=disc(dial,.942,.229,.016,0,112)
    uv=ob.data.uv_layers.new()
    for loop in ob.data.loops:
        v=face.inverted()@ob.data.vertices[loop.vertex_index].co
        uv.data[loop.index].uv=(.5+v.x/1.884,.5+v.y/1.884)
    for poly in ob.data.polygons: poly.use_smooth=False
    for a,length,w,z in [(55,.61,.064,.266),(-61,.86,.047,.301)]:
        frame=face@turn(radians(a))
        prism(gold,[(0,-.19),(w,.02),(w*.52,length*.54),(w,length*.72),(0,length),(-w,length*.72),(-w*.52,length*.54),(-w,.02)],z,.022,.005)
        prism(ink,[(0,.066),(w*.58,length*.72),(0,length*.92),(-w*.58,length*.72)],z+.021,.005,.001)
    frame=face@turn(2.73)
    box(ruby,0,.276,.334,.016,1.09,.012,.003)
    ring(ruby,.047,.34,.009,24,6,(0,-.233,0))
    frame=face
    disc(bronze,.091,.244,.104)
    disc(gold,.074,.345,.023)
    disc(ruby,.041,.365,.027,.012,32)
    bake_groups()
    bpy.ops.wm.obj_export(filepath=str(out/'meridian.obj'),export_selected_objects=True,apply_modifiers=True,export_uv=True,export_normals=True,export_materials=True,export_pbr_extensions=False,export_triangulated_mesh=True,forward_axis='NEGATIVE_Z',up_axis='Y',path_mode='RELATIVE')
    with (out/'meridian.mtl').open('w') as f:
        for key in [gold,bronze,ink,sea,ruby,dial]:
            r,g,b,s,n=palette[key]
            f.write(f'newmtl {key}\nKa {r*.12} {g*.12} {b*.12}\nKd {r} {g} {b}\nKs {s} {s*.91} {s*.75}\nNs {n}\nillum 2\n')
            if key==dial: f.write('map_Kd textures/enamel.png\nmap_Ks textures/reflection.png\n')

def bloom():
    global frame
    reset()
    lathe(bone,[(.73,0),(.74,.046),(.72,.086),(.63,.109),(.63,.15),(.56,.185),(.44,.224),(.38,.35),(.34,.59)],96,bev=.009)
    ring(bone,.644,.129,.016,96)
    # Cross sections fold around a raised keel, then sweep outward in a helix.
    for layer,(reach,height,twist) in enumerate([(1.46,1.12,1.13),(1.03,1.97,1.44),(.57,2.51,1.82)]):
        for k in range(8):
            frame=turn((k+layer*.5)*tau/8)
            v=[]
            n,m=16,18
            for j in range(m):
                u=j/(m-1)
                r=.27-.085*layer+(reach-.27+.085*layer)*u+.22*sin(pi*u)
                if layer: r-=layer*.17*u**4
                a=twist*u
                z=.24+height*(u**(1.62 if not layer else 1.13))
                w=(.445-.113*layer)*(.025+sin(pi*u)**.74)
                for i in range(n):
                    t=i*tau/n
                    q=w*cos(t)
                    fold=w*(.25*sin(t)+.54*cos(t)**2+.19*abs(sin(t))**14+.34*cos(t))
                    rho=r+fold
                    v.append((rho*cos(a)-q*sin(a),rho*sin(a)+q*cos(a),z-.42*fold))
            mesh(bone,v,bridge(n,m)+[tuple(range(n)),tuple(range(n*(m-1),n*m))],sub=1)
    frame=I
    lathe(bone,[(.16,.25),(.205,.69),(.19,1.18),(.115,1.8),(.01,2.19)],48,bev=.025)
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.wm.stl_export(filepath=str(out/'silk_bloom.stl'),ascii_format=False,export_selected_objects=True,apply_modifiers=True,forward_axis='NEGATIVE_Z',up_axis='Y')

def write3ds():
    # Z-up world vertices. Each mesh matrix cancels its inherited keyframe offset.
    def pack(fmt,*values): return struct.pack('<'+fmt,*values)
    def chunk(tag,*args):
        b=b''.join(args)
        return pack('HI',tag,len(b)+6)+b
    def name(s): return s.encode()+b'\0'
    def color(tag,c): return chunk(tag,chunk(0x10,pack('3f',*c)))
    edit=[]
    keys=[]
    def node(label,parent,z):
        idx=len(keys)
        keys.append(chunk(0xb002,chunk(0xb030,pack('H',idx)),chunk(0xb010,name(label),pack('HHh',0,0,parent)),chunk(0xb020,pack('HIIIIHfff',0,0,0,1,0,0,0,0,z))))
        return idx
    levels={'Reef':0,'Tower':.4,'Gallery':2.76,'Beacon':3.14,'Roof':3.68}
    ids={}

    for mat in sorted(set(m for _,m,_ in parts)):
        r,g,b,s,p=palette[mat]
        edit.append(chunk(0xafff,chunk(0xa000,name(mat)),color(0xa020,(r,g,b)),color(0xa030,(s,s,s)),chunk(0xa040,chunk(0x30,pack('H',int(p/2))))))
    for i,ob in enumerate(sorted(bpy.context.scene.objects,key=lambda o:list(levels).index(o.name.split("_")[0]))):
        g,mat=ob.name.split('_')
        if g not in ids: ids[g]=node(g,-1 if not ids else 0,levels[g])
        label='Part%02d'%i
        data=ob.data
        data.calc_loop_triangles()
        tri=data.loop_triangles
        verts=chunk(0x4110,pack('H',len(data.vertices)),*(pack('3f',*v.co) for v in data.vertices))
        faces=chunk(0x4120,pack('H',len(tri)),*(pack('4H',*t.vertices,7) for t in tri),
                    chunk(0x4130,name(mat),pack('H',len(tri)),pack(str(len(tri))+'H',*range(len(tri)))),
                    chunk(0x4150,*(pack('I',1 if data.polygons[t.polygon_index].use_smooth else 0) for t in tri)))
        matrix=chunk(0x4160,pack('12f',1,0,0,0,1,0,0,0,1,0,0,levels[g]))
        edit.append(chunk(0x4000,name(label),chunk(0x4100,verts,faces,matrix)))
        node(label,ids[g],0)
    (out/'northlight.3ds').write_bytes(chunk(0x4d4d,chunk(2,pack('I',3)),chunk(0x3d3d,*edit),chunk(0xb000,*keys)))

def lighthouse():
    global frame,group
    reset()
    group='Reef'
    rand=random.Random(71)
    disc('Basalt',1.14,0,.125,.025,48,r2=1.16)
    ring(bronze,1.146,.058,.012)
    disc('Slate',.89,.118,.253,.027,32,r2=.82)
    for i in range(24):
        frame=turn(tau*i/24)
        disc(rand.choice(['Slate','Basalt']),.19,.102,rand.uniform(.096,.274),.014,rand.choice([5,6,7]),.93,0,rand.uniform(.106,.182))
    frame=I
    disc('Chalk',.81,.351,.069,.013)
    group='Tower'
    disc('Slate',.698,.42,.163,.019,r2=.65)
    for i in range(5):
        disc(['Chalk','Brick'][i%2],.608-.043*i,.583+.438*i,.438,.006,r2=.565-.043*i)
    ring('Chalk',.61,.605,.027)
    for i in range(3):
        for k in range(4):
            frame=turn(.52+k*pi/2)
            r=.59-.086*i
            z=.64+.876*i
            door=i==0 and k==0
            w,h=(.259,.415) if door else (.145,.241)
            box('Slate',0,-r,z,w+.05,.082,h+.04,.016)
            box(ink,0,-r-.042,z+.019,w,.023,h,.008)
            box('Chalk',0,-r-.019,z-.015,w+.087,.129,.039)
            box('Chalk',0,-r-.019,z+h+.022,w+.069,.117,.044)
            if door:
                for j in range(6): box(bronze,(j-2.5)*.039,-r-.057,z+.03,.034,.015,.379,.003)
                box(gold,.077,-r-.077,z+.18,.037,.032,.037)
            else:
                box(gold,0,-r-.058,z+.02,.012,.01,h,.002)
                box(gold,0,-r-.058,z+h*.6,w,.01,.013,.002)
    frame=I
    group='Gallery'
    lathe('Slate',[(.396,2.74),(.431,2.79),(.537,2.89),(.666,2.93),(.666,2.99)],bev=.011)
    ring(gold,.661,2.966,.01)
    disc('Brick',.406,2.99,.157,.012)
    for i in range(16):
        frame=turn(i*tau/16)
        disc(ink,.016,2.988,.26,.003,10,0,.627)
        prism('Chalk',[(-.026,.381),(.026,.381),(.026,.416),(-.026,.416)],2.64,.136,.005)
    frame=I
    for z in (3.106,3.244): ring(ink,.627,z,.014)
    group='Beacon'
    disc(ink,.453,3.126,.065,.01)
    disc('Glass',.38,3.19,.492,0,12).data.polygons.foreach_set('use_smooth',[False]*14)
    for i in range(12):
        frame=turn(i*tau/12)
        disc(ink,.029,3.18,.508,.004,10,.386)
    frame=I
    for z in (3.227,3.433,3.642): ring(bronze,.388,z,.014,12)
    group='Roof'
    disc(ink,.49,3.669,.079,.012)
    lathe('Verdigris',[(.514,3.73),(.514,3.766),(.402,3.817),(.253,3.939),(.12,4.061),(.065,4.141)],72,bev=.009)
    ring(gold,.51,3.751,.012)
    disc(bronze,.068,4.127,.181,.009,32,r2=.015)
    lathe(gold,[(.078*sin(i*pi/12),4.166-.078*cos(i*pi/12)) for i in range(1,12)],24)
    bake_groups()
    write3ds()


def impeller():
    global frame
    reset()
    lathe(ink,[(.18,0),(1.12,0),(1.12,.102),(.94,.129),(.42,.163),(.3,.384),(.18,.384)],80,True,.012)
    ring(ink,1.091,.107,.013)
    for i in range(15):
        frame=turn(i*tau/15)
        path=[]
        for j in range(9):
            t=j/8
            a=.66*t**1.4
            r=.317+.703*t
            path.append((r*cos(a),r*sin(a)))
        def edge(j,side):
            tangent=Vector(path[min(8,j+1)])-Vector(path[max(0,j-1)])
            normal=Vector((-tangent.y,tangent.x)).normalized()
            return Vector(path[j])+side*(.036-.00155*j)*normal
        blade=[edge(j,-1) for j in range(9)]+[edge(j,1) for j in reversed(range(9))]
        prism(ink,blade,.109,.214,.012)
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.wm.stl_export(filepath=str(out/'vortex_ascii.stl'),ascii_format=True,export_selected_objects=True,apply_modifiers=True,forward_axis='NEGATIVE_Z',up_axis='Y')

if __name__ == '__main__':
    chronometer()
    bloom()
    lighthouse()
    impeller()
