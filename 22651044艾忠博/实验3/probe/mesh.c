#define _POSIX_C_SOURCE 200809L
#include "mesh.h"
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float (*data)[3]; int count; } Vectors;
typedef struct {
    Mesh *mesh;
    Vectors positions, normals;
    int texcoords, material;
    char name[64];
} Reader;

void freeMesh(Mesh *mesh)
{
    free(mesh->vertices);
    free(mesh->parts);
    free(mesh->materials);
    *mesh=(Mesh){0};
}

// Before appending item n, double the array when n is a power of two.
static void *grow(void *data,int n,size_t stride)
{
    if (n==INT_MAX) return NULL;
    if (n && (n & (n-1))) return data;
    return realloc(data,(n ? 2u*n : 1u)*stride);
}

static bool numbers(char *s,float *values,int count)
{
    for (int i=0;i<count;i++) {
        char *end;
        values[i]=strtof(s,&end);
        if (end==s || (*end && !isspace((unsigned char)*end)) || !isfinite(values[i])) return false;
        s=end;
    }
    return true;
}

static bool addVector(Vectors *v,char *s)
{
    void *p=grow(v->data,v->count,sizeof *v->data);
    if (!p) return false;
    v->data=p;
    if (!numbers(s,v->data[v->count],3)) return false;
    v->count++;
    return true;
}

static bool addMaterial(Mesh *m,const char *name)
{
    if (!*name || strlen(name)>=sizeof m->materials->name) return false;
    Material *p=grow(m->materials,m->materialCount,sizeof *p);
    if (!p) return false;
    m->materials=p;
    Material *mat=&p[m->materialCount++];
    *mat=(Material){"",{.64,.68,.74},{.25,.25,.25},{0},32};
    strcpy(mat->name,name);
    return true;
}

// OBJ counts positive indices from 1 and negative ones from the current end.
static int indexOf(char **s,int count)
{
    long i=strtol(*s,s,10);
    if (!i || i>count || i < -count) return -1;
    return i>0 ? (int)i-1 : count+(int)i;
}

static bool corner(Reader *r,char *s,Vertex *v)
{
    int p=indexOf(&s,r->positions.count);
    if (p<0 || !r->positions.data) return false;
    memcpy(v->p,r->positions.data[p],sizeof v->p);
    memset(v->n,0,sizeof v->n);
    if (*s=='/') {
        s++;
        if (*s!='/' && indexOf(&s,r->texcoords)<0) return false;
        if (*s=='/') {
            s++;
            int n=indexOf(&s,r->normals.count);
            if (n<0 || !r->normals.data) return false;
            memcpy(v->n,r->normals.data[n],sizeof v->n);
        }
    }
    return !*s;
}

static bool triangle(Reader *r,Vertex a,Vertex b,Vertex c)
{
    Mesh *m=r->mesh;
    double u[3],v[3],normal[3];
    for (int i=0;i<3;i++) {
        u[i]=(double)b.p[i]-a.p[i];
        v[i]=(double)c.p[i]-a.p[i];
    }
    for (int i=0;i<3;i++) {
        int j=(i+1)%3, k=(i+2)%3;
        normal[i]=u[j]*v[k]-u[k]*v[j];
    }
    double len=hypot(hypot(normal[0],normal[1]),normal[2]);
    if (!len) return true;  // Zero-area triangles have no surface.

    Part *part=m->partCount ? &m->parts[m->partCount-1] : NULL;
    if (!part || part->material!=r->material || strcmp(part->name,r->name)) {
        Part *p=grow(m->parts,m->partCount,sizeof *p);
        if (!p) return false;
        m->parts=p;
        part=&p[m->partCount++];
        *part=(Part){m->count,0,r->material,""};
        strcpy(part->name,r->name);
    }
    if (m->count>INT_MAX-3) return false;
    Vertex *p=grow(m->vertices,m->count/3,3*sizeof *p);
    if (!p) return false;
    m->vertices=p;
    Vertex tri[]={a,b,c};
    for (int i=0;i<3;i++) {
        float *n=tri[i].n;
        double d=hypot(hypot(n[0],n[1]),n[2]);
        for (int j=0;j<3;j++) n[j]=(float)(d ? n[j]/d : normal[j]/len);
        m->vertices[m->count++]=tri[i];
    }
    part->count+=3;
    return true;
}

static bool face(Reader *r,char *s)
{
    // Convex polygon fan: (0,1,2), (0,2,3), ...
    char *next;
    Vertex first,prev,current;
    int count=0;
    for (char *t=strtok_r(s," \t",&next);t;t=strtok_r(NULL," \t",&next)) {
        if (!corner(r,t,&current)) return false;
        if (!count) first=current;
        if (count>=2 && !triangle(r,first,prev,current)) return false;
        prev=current;
        count++;
    }
    return count>=3;
}

static bool readFile(Reader *r,const char *path,bool mtl);

static bool readObj(Reader *r,const char *path,const char *tag,char *s)
{
    Mesh *m=r->mesh;
    if (!strcmp(tag,"v")) return addVector(&r->positions,s);
    if (!strcmp(tag,"vn")) return addVector(&r->normals,s);
    if (!strcmp(tag,"vt")) {
        float u;
        if (!numbers(s,&u,1) || r->texcoords==INT_MAX) return false;
        r->texcoords++;
    } else if (!strcmp(tag,"f")) {
        return face(r,s);
    } else if (!strcmp(tag,"o") || !strcmp(tag,"g")) {
        if (strlen(s)>=sizeof r->name) return false;
        strcpy(r->name,s);
    } else if (!strcmp(tag,"mtllib")) {
        char file[PATH_MAX];
        const char *slash=strrchr(path,'/');
        int dir=slash ? (int)(slash-path)+1 : 0;
        if (!strncmp(s,"./",2)) s+=2;
        if (!*s || strchr(s,'/') || snprintf(file,sizeof file,"%.*s%s",dir,path,s)>=(int)sizeof file)
            return false;
        return readFile(r,file,true);
    } else if (!strcmp(tag,"usemtl")) {
        for (int i=m->materialCount-1;i>=0;i--) {
            if (!strcmp(m->materials[i].name,s)) {
                r->material=i;
                return true;
            }
        }
        fprintf(stderr,"Unknown material: %s\n",s);
        return false;
    }
    return true;
}

static bool readMtl(Mesh *m,const char *tag,char *s)
{
    if (!strcmp(tag,"newmtl")) return addMaterial(m,s);
    Material *mat=&m->materials[m->materialCount-1];
    if (!strcmp(tag,"Kd")) return numbers(s,mat->kd,3);
    if (!strcmp(tag,"Ks")) return numbers(s,mat->ks,3);
    if (!strcmp(tag,"Ke")) return numbers(s,mat->ke,3);
    if (!strcmp(tag,"Ns")) return numbers(s,&mat->ns,1) && mat->ns>=0;
    return true;
}

static bool readFile(Reader *r,const char *path,bool mtl)
{
    FILE *fp=fopen(path,"r");
    if (!fp) { perror(path); return false; }
    char *line=NULL;
    size_t size=0;
    int number=0;
    bool ok=true;
    while (getline(&line,&size,fp)>=0) {
        number++;
        line[strcspn(line,"#\r\n")]=0;
        char *end=line+strlen(line);
        while (end>line && isspace((unsigned char)end[-1])) *--end=0;
        char *s, *tag=strtok_r(line," \t",&s);
        if (!tag) continue;
        s=s ? s+strspn(s," \t") : end;
        ok=mtl ? readMtl(r->mesh,tag,s) : readObj(r,path,tag,s);
        if (!ok) {
            fprintf(stderr,"%s:%d: invalid %s record\n",path,number,tag);
            break;
        }
    }
    if (ok && !feof(fp)) { perror(path); ok=false; }
    free(line);
    fclose(fp);
    return ok;
}

bool loadMesh(const char *path,Mesh *mesh)
{
    *mesh=(Mesh){0};
    Reader r={.mesh=mesh};
    bool ok=addMaterial(mesh,"default") && readFile(&r,path,false);
    mesh->positionCount=r.positions.count;
    free(r.positions.data);
    free(r.normals.data);
    if (!ok || !mesh->count) {
        if (ok) fprintf(stderr,"%s: no valid triangles\n",path);
        freeMesh(mesh);
        return false;
    }

    // Only referenced positions contribute to the bounding box.
    double center[3], longest=0;
    for (int j=0;j<3;j++) {
        double lo=mesh->vertices[0].p[j], hi=lo;
        for (int i=1;i<mesh->count;i++) {
            double x=mesh->vertices[i].p[j];
            lo=fmin(lo,x);
            hi=fmax(hi,x);
        }
        center[j]=(lo+hi)*.5;
        longest=fmax(longest,hi-lo);
    }
    for (int i=0;i<mesh->count;i++) {
        float *p=mesh->vertices[i].p;
        for (int j=0;j<3;j++) p[j]=(float)((p[j]-center[j])*6/longest);
    }
    return true;
}
