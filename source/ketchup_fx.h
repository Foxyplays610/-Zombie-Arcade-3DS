#pragma once
#include <stdbool.h>
#include <string.h>
#include <math.h>
/* Small abstract, cartoon condiment pixels. Fixed-size rings avoid per-hit
 * allocation, gameplay RNG, and unbounded stereo submissions. */
#define KETCHUP_PARTICLES 32
#define KETCHUP_STAINS 48
#define KETCHUP_DEFEATS 32
#define KETCHUP_HOLD 30.f
#define KETCHUP_FADE 4.f
#define KETCHUP_BOSS 8
typedef struct {float x,y,z,vx,vy,vz;bool active;} KetchupPixel;
typedef struct {float x,y,life;unsigned size;bool permanent;} KetchupStain;
typedef struct {KetchupPixel pixels[KETCHUP_PARTICLES];KetchupStain stains[KETCHUP_STAINS],boss[KETCHUP_BOSS];unsigned nextPixel,nextStain,nextDefeat,seed;} KetchupFX;
typedef bool (*KetchupBlocked)(float,float);
static inline void ketchupClear(KetchupFX *f){memset(f,0,sizeof *f);}
static inline float ketchupRand(KetchupFX *f){f->seed=f->seed*1664525u+1013904223u;return (float)(f->seed>>16)/65535.f;}
static inline void ketchupPlace(KetchupFX *f,float x,float y,unsigned size){
    // Keep large defeat marks separate so rapid hits cannot evict them.
    unsigned slot;
    if(size>3){slot=f->nextDefeat;f->nextDefeat=(f->nextDefeat+1)%KETCHUP_DEFEATS;}
    else {slot=KETCHUP_DEFEATS+f->nextStain;f->nextStain=(f->nextStain+1)%(KETCHUP_STAINS-KETCHUP_DEFEATS);}
    f->stains[slot]=(KetchupStain){x,y,KETCHUP_HOLD+KETCHUP_FADE,size,false};
}
static inline void ketchupEmit(KetchupFX *f,float x,float y,bool defeat,KetchupBlocked blocked){
    if(blocked(x,y))return;
    if(defeat)ketchupPlace(f,x,y,7);
    for(int i=0;i<(defeat?5:3);i++){
        float dx=ketchupRand(f)*2-1,dy=ketchupRand(f)*2-1;
        f->pixels[f->nextPixel]=(KetchupPixel){x,y,3,dx*26,dy*26,18+ketchupRand(f)*18,true};
        f->nextPixel=(f->nextPixel+1)%KETCHUP_PARTICLES;
    }
}
static inline void ketchupTick(KetchupFX *f,float dt,KetchupBlocked blocked){
    for(unsigned i=0;i<KETCHUP_STAINS;i++)if(f->stains[i].life>0)f->stains[i].life=fmaxf(0,f->stains[i].life-dt);
    for(unsigned i=0;i<KETCHUP_PARTICLES;i++){
        KetchupPixel *p=&f->pixels[i];if(!p->active)continue;
        float nx=p->x+p->vx*dt,ny=p->y+p->vy*dt;
        if(!blocked(nx,p->y))p->x=nx;else p->vx=0;
        if(!blocked(p->x,ny))p->y=ny;else p->vy=0;
        p->vz-=100*dt;p->z+=p->vz*dt;
        if(p->z<=0){p->active=false;if(!blocked(p->x,p->y))ketchupPlace(f,p->x,p->y,2);}
    }
}
static inline void ketchupBoss(KetchupFX *f,float x,float y,KetchupBlocked blocked){
    for(unsigned i=0;i<KETCHUP_BOSS;i++){
        float a=i*2.399963f,r=9+(i%4)*5,px=x+cosf(a)*r,py=y+sinf(a)*r;
        if(!blocked(px,py))f->boss[i]=(KetchupStain){px,py,1,6+i%3,true};
    }
}
static inline float ketchupAlpha(const KetchupStain *s){return s->permanent?1:fminf(1,s->life/KETCHUP_FADE);}
