#include "hud.h"
#include "labels.h"
#include <math.h>
#include <stdio.h>

enum { WHITE=0xf1f6ff, GRAY=0xa7bcd3, CYAN=0x53e3ee, GREEN=0x70efbc,
       ORANGE=0xffb55b, RED=0xff7765, LINE=0x314961, DARK=0x060f20 };

static void color(int rgb, int alpha)
{
    glColor4ub(rgb>>16, (rgb>>8)&255, rgb&255, alpha);
}

static void box(float x, float y, float w, float h, int rgb, int alpha)
{
    color(rgb, alpha);
    glRectf(x, y, x+w, y+h);
}

static void label(int id, float x, float y, int rgb, float scale)
{
    struct Label a = labels[id];
    float l = a.x/2048.f, r = (a.x+a.w)/2048.f;
    float t = 1-a.y/(float)ATLAS_HEIGHT, b = 1-(a.y+a.h)/(float)ATLAS_HEIGHT;
    float w = a.w*.5f*scale, h = a.h*.5f*scale;
    y -= h*.5f;
    glEnable(GL_TEXTURE_2D);
    glBlendFunc(GL_ONE, GL_ONE);
    color(rgb, 255);
    glBegin(GL_QUADS);
    glTexCoord2f(l,t); glVertex2f(x,y);
    glTexCoord2f(r,t); glVertex2f(x+w,y);
    glTexCoord2f(r,b); glVertex2f(x+w,y+h);
    glTexCoord2f(l,b); glVertex2f(x,y+h);
    glEnd();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);
}

static void text(int id, float x, float y, int rgb) { label(id, x, y, rgb, 1); }
static void centered(int id, float x, float y, int rgb)
{
    text(id, x-labels[id].w*.25f, y, rgb);
}

static void number(float x, float y, float value, float scale, int sign, int rgb)
{
    char buffer[32];
    if (fabsf(value) < .005f) value = 0;
    snprintf(buffer, sizeof buffer, sign ? "%+.2f" : "%.2f", value);
    for (const char *p = buffer; *p; ++p) {
        int index = *p == '.' ? 10 : *p == '-' ? 11 : *p == '+' ? 12 : *p-'0';
        label(TXT_NUM0+index, x, y, rgb, scale);
        x += 19*scale;
    }
}

static int hint(const Flight *f)
{
    if (f->stage == CAPTURE) return TXT_LOCKING;
    if (f->stage != APPROACH) return TXT_ENDED;
    if (f->automatic) return TXT_AUTOHINT;
    if (offset(f) > MAX_OFFSET || attitude(f) > MAX_ANGLE) return TXT_ALIGN;
    if (f->speed > MAX_SPEED || drift(f) > MAX_DRIFT) return TXT_SLOW;
    return f->speed > 0 ? TXT_SAFE : TXT_MOVE;
}

static void guide(const Flight *f, float x, float y)
{
    box(x-109,y-141,218,341,DARK,218);
    centered(TXT_GUIDE,x,y-117,WHITE);
    color(LINE,255);
    for (int radius=27; radius<=81; radius+=27) {
        glBegin(GL_LINE_LOOP);
        for (int i=0; i<96; ++i) glVertex2f(x+radius*cosf(i*.06544985f),y+radius*sinf(i*.06544985f));
        glEnd();
    }
    box(x-89,y,178,1,LINE,255);
    box(x,y-89,1,178,LINE,255);
    box(x-2,y-2,4,4,WHITE,255);
    float radial = fminf(22,80/fmaxf(.01f,offset(f)));
    float angular = fminf(5,80/fmaxf(.01f,attitude(f)));
    float px = x+f->x*radial, py = y-f->y*radial;
    float ax = x+f->yaw*angular, ay = y-f->pitch*angular;
    color(CYAN,255);
    glBegin(GL_TRIANGLE_STRIP);
    for (int i=0; i<=40; ++i) {
        float a=i*.15707963f;
        glVertex2f(px+6*cosf(a),py+6*sinf(a));
        glVertex2f(px+9*cosf(a),py+9*sinf(a));
    }
    glEnd();
    box(ax-6,ay-1,12,2,ORANGE,255);
    box(ax-1,ay-6,2,12,ORANGE,255);
    text(TXT_AXIS,x-88,y+108,CYAN);
    text(TXT_ANGLE,x-88,y+157,ORANGE);
    number(x-89,y+130,f->x,.53f,1,WHITE);
    number(x+11,y+130,f->y,.53f,1,WHITE);
    number(x-89,y+180,f->yaw,.53f,1,WHITE);
    number(x+11,y+180,f->pitch,.53f,1,WHITE);
}

static void meter(float x, float y, int title, float value, float limit, int note)
{
    int rgb = fabsf(value) <= limit ? GREEN : ORANGE;
    text(title,x,y,GRAY);
    number(x-1,y+35,value,1,0,rgb);
    text(note,x+125,y+37,GRAY);
}

static void result(const Flight *f, float x, float y)
{
    int heading = TXT_LOCKED, info = TXT_SUCCESS;
    if (f->stage == MISSED) { heading = TXT_MISSED; info = TXT_MISSINFO; }
    if (f->stage == IMPACT) {
        heading = TXT_IMPACT;
        if (offset(f) > MAX_OFFSET) info = TXT_OFF;
        else if (attitude(f) > MAX_ANGLE) info = TXT_TILT;
        else if (drift(f) > MAX_DRIFT) info = TXT_SIDEFAST;
        else info = TXT_FAST;
    }
    int rgb = f->stage == DOCKED ? GREEN : RED;
    box(x-240,y-55,480,110,DARK,242);
    box(x-240,y-55,480,3,rgb,255);
    centered(heading,x,y-18,rgb);
    centered(info,x,y+24,WHITE);

}

void drawHud(const Flight *f, GLuint atlas, int width, int height, int view, int paused, int help)
{
    float scale = fminf(width/1280.f, height/770.f);
    float w = width/scale, h = height/scale;
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0,w,h,0,-1,1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D,atlas);
    box(0,0,w,66,DARK,232);
    box(26,20,4,26,CYAN,255);
    text(TXT_TITLE,41,33,WHITE);
    text(TXT_SUB,171,34,GRAY);
    int mode = f->automatic ? TXT_AUTO : TXT_MANUAL;
    if (f->stage == CAPTURE) mode = TXT_CAPMODE;
    if (f->stage == DOCKED) mode = TXT_LOCKMODE;
    if (f->stage == MISSED || f->stage == IMPACT) mode = TXT_ENDED;
    text(mode,w-276,33,CYAN);
    text(TXT_ORBIT+view,w-134,33,WHITE);
    if (f->stage == APPROACH || f->stage == CAPTURE) centered(hint(f),w*.5f,33,WHITE);
    guide(f,w-132,(h-140)*.5f);
    float y=h-143;
    box(0,y,w,143,DARK,239);
    box(0,y,w,1,LINE,255);
    float col=w/5;
    for (int i=1;i<5;++i) box(col*i,y+20,1,54,LINE,255);
    text(TXT_RANGE,27,y+28,GRAY);
    number(26,y+63,f->range,1,0,WHITE);
    if (f->stage == APPROACH) {
        text(TXT_TARGET,158,y+27,GRAY);
        number(157,y+59,f->targetSpeed,.59f,0,CYAN);
    }
    meter(col+25,y+28,TXT_SPEED,f->speed,MAX_SPEED,TXT_LIMITV);
    meter(2*col+25,y+28,TXT_ERROR,offset(f),MAX_OFFSET,TXT_LIMITR);
    meter(3*col+25,y+28,TXT_ATT,attitude(f),MAX_ANGLE,TXT_LIMITA);
    meter(4*col+25,y+28,TXT_DRIFT,drift(f),MAX_DRIFT,TXT_LIMITD);
    box(27,h-51,w-54,1,LINE,255);
    if (f->stage >= DOCKED) {
        text(TXT_ENDNOTE,26,h-25,WHITE);
        text(TXT_AFTER,w-360,h-25,CYAN);
    } else {
        text(TXT_KEYS,26,h-25,WHITE);
        text(f->automatic ? TXT_AUTOOFF : TXT_SHORTCUTS,w-520,h-25,CYAN);
    }
    float x=w*.5f, mid=(h-77)*.5f;
    if (help) {
        box(0,0,w,h,DARK,132);
        box(x-330,mid-225,660,450,DARK,250);
        text(TXT_HELP,x-293,mid-183,WHITE);
        for (int i=0;i<7;++i) text(TXT_HELP1+i,x-293,mid-124+37*i,WHITE);
        text(TXT_GOAL,x-293,mid+145,GREEN);
        text(TXT_CLOSEHELP,x-293,mid+191,CYAN);
    } else if (paused) {
        box(x-160,mid-60,320,120,DARK,239);
        centered(TXT_PAUSED,x,mid-19,WHITE);
        centered(TXT_RESUME,x,mid+25,CYAN);
    } else if (f->stage >= DOCKED) result(f,x,144);
    glDisable(GL_BLEND);
}
