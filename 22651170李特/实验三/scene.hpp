#include "core.hpp"
double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
Vec norm(Vec a){return a*(1/sqrt(max(1.e-15,dot(a,a))));}
void vertex(Vec a){glVertex3d(a.x,a.y,a.z);}
void normal(Vec a){glNormal3d(a.x,a.y,a.z);}
void move(Vec p){glTranslated(p.x,p.y,p.z);}
void color(int c,int tag=10,double k=1){glColor4d((c>>16)*k/255.,((c>>8)&255)*k/255.,(c&255)*k/255.,tag*.1);}
map<string,GLuint> parts;
int vertices=0,triangles=0;
map<string,int> partFaces;
// OBJ groups use local coordinates; triangulate each convex polygon.
void loadMarket(){
    map<string,Vec> colors;
    istringstream m(readAsset("market.mtl"));
    string name,key,line;
    while(m>>key){
        if(key=="newmtl")m>>name;
        if(key=="Kd"){Vec c;m>>c.x>>c.y>>c.z; colors[name]=c;}
    }
    istringstream file(readAsset("market.obj"));
    vector<Vec> v(1);
    bool started=false; string part;
    while(getline(file,line)){
        istringstream s(line); string op;s>>op;
        if(op=="v"){Vec p;s>>p.x>>p.y>>p.z;v.push_back(p);}
        if(op=="g"){
            if(started){glEnd();glEndList();}
            s>>name;part=name; parts[name]=glGenLists(1);glNewList(parts[name],GL_COMPILE);glBegin(GL_TRIANGLES); started=true;
        }
        if(op=="usemtl"){s>>key;Vec c=colors.at(key);glColor4d(c.x,c.y,c.z,key=="lit"?.4:key=="warm"?.9:1.);}
        if(op=="f"){
            vector<Vec> face;
            while(s>>key){int i=stoi(key); face.push_back(v.at(i<0?int(v.size())+i:i));}
            for(size_t i=2;i<face.size();i++){
                triangles++;partFaces[part]++;Vec a=face[0],b=face[i-1],c=face[i];
                normal(norm(cross(b-a,c-a)));vertex(a);vertex(b);vertex(c);
            }
        }
    }
    if(started){glEnd();glEndList();}
    vertices=int(v.size())-1;
    printf("OBJ: %d vertices, %d groups\n",int(v.size()-1),int(parts.size()));
}
void shop(){
    for(auto name:{"shop","vending","beacon"})glCallList(parts.at(name));
}
mt19937 rng(177);
double rnd(double lo=0,double hi=1){return uniform_real_distribution<double>(lo,hi)(rng);}
void quad(Vec a,Vec b,Vec c,Vec d){
    normal(norm(cross(b-a,c-a)));vertex(a);vertex(b);vertex(c);vertex(d);
}
void box(double x,double y,double z,double w,double h,double l,int c,int tag=10){
    Vec p[8];for(int i=0;i<8;i++)p[i]={x+(i&1?.5:-.5)*w,y+(i&2?.5:-.5)*h,z+(i&4?.5:-.5)*l};
    color(c,tag);glBegin(GL_QUADS);
    for(auto f:{"0154","2673","0231","4576","0462","1375"})quad(p[f[0]-48],p[f[1]-48],p[f[2]-48],p[f[3]-48]);
    glEnd();
}
void rock(Vec p,Vec size,int c,int tag=10,int n=8,double shade=1){
    auto point=[&](int i,int j){
        double a=2*pi*i/n+j*.34,b=pi*j/5-pi/2;
        return p+Vec{size.x*cos(a)*cos(b),size.y*sin(b),size.z*sin(a)*cos(b)};
    };
    glBegin(GL_TRIANGLES);
    for(int j=0;j<5;j++)for(int i=0;i<n;i++){
        Vec a=point(i,j),b=point(i,j+1),d=point(i+1,j),e=point(i+1,j+1);
        color(c,tag,shade*rnd(.91,1.07));
        normal(norm(cross(b-a,d-a)));vertex(a);vertex(b);vertex(d);
        normal(norm(cross(b-d,e-d)));vertex(d);vertex(b);vertex(e);
    }
    glEnd();
}
void branch(Vec a,Vec b,double r){
    Vec axis=norm(b-a),u=norm(cross(axis,{0,0,1})),v=cross(axis,u);
    glBegin(GL_QUADS);color(0x633e46);
    for(int i=0;i<7;i++){
        auto off=[&](int k){return (u*cos(k*2*pi/7)+v*sin(k*2*pi/7))*r;};
        Vec x=off(i),y=off(i+1);quad(a+x,a+y,b+y*.65,b+x*.65);
    }glEnd();
}
void tree(Vec origin,double k){
    glPushMatrix();move(origin);glScaled(k,k,k);
    Vec center={.22,2.2,0};
    branch({},center,.29);
    for(int i=0;i<10;i++){
        double a=i*2.4,l=rnd(1.1,2.55);
        Vec mid=center+Vec{cos(a)*l*.66,rnd(.35,1.12),sin(a)*l*.66};
        Vec top=mid+Vec{cos(a)*.72,rnd(.6,1.42),sin(a)*.72};
        branch(center,mid,.16);branch(mid,top,.098);
        for(int j=0;j<9;j++){
            Vec b=top+Vec{rnd(-1,1),rnd(-.46,.53),rnd(-.95,.95)};
            double s=rnd(.45,.89);
            rock(b,{s,s*.73,s},0xffffff,1,6,rnd(.82,1.18));
            if(abs(origin.x)<12 && origin.z<4){
                glBegin(GL_TRIANGLES);
                for(int m=0;m<110;m++){
                    Vec n=norm({rnd(-1,1),rnd(-1,1),rnd(-1,1)});
                    Vec cp=b+Vec{n.x,n.y*.72,n.z}*s*rnd(.9,1.21);
                    Vec w=norm(cross(n,{0,0,1}))*rnd(.044,.11);
                    Vec v=cross(w,n)*rnd(.72,1.26);
                    normal(n);color(0xffffff,1,rnd(.94,1.5));
                    vertex(cp-w);vertex(cp+v);vertex(cp+w);
                    vertex(cp-w);vertex(cp+w);vertex(cp-v);
                }
                glEnd();
            }
        }
    }
    glPopMatrix();
}
#include "shore.hpp"
