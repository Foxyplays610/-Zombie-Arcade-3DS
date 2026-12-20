#pragma once
#include <string.h>
/* Presentation-only. Uses the existing attack cooldown, never changes
 * eligibility, shot count, speed, collision, or cooldown. */
enum { SPIT_WALK, SPIT_SWELL, SPIT_CONTRACT, SPIT_RELEASE };
#define SPITTER_CHARGE_SECONDS .75f
#define SPITTER_RELEASE_SECONDS .20f
#define SPITTER_ORB_LIFT_SECONDS .12f
#define SPITTER_ORB_LIFT 8.f
#define SPORE_BURST_CAP 12
#define SPORE_PARTICLES 5
#define SPORE_LIFE .64f
static inline int spitterChargePose(float cooldown){
    if(cooldown<=0||cooldown>SPITTER_CHARGE_SECONDS)return SPIT_WALK;
    return ((int)((SPITTER_CHARGE_SECONDS-cooldown)*8.f)&1)?SPIT_CONTRACT:SPIT_SWELL;
}
static inline int spitterHeadLift(int pose){
    return pose==SPIT_RELEASE?2:pose==SPIT_SWELL||pose==SPIT_CONTRACT?1:0;
}
typedef struct {float x,y,dx,dy,life;} SporeBurst;
typedef struct {SporeBurst burst[SPORE_BURST_CAP];unsigned next;} SpitterEffects;
typedef struct {float x,y,size,alpha;} SporeParticle;
static inline void spitterClear(SpitterEffects *fx){memset(fx,0,sizeof *fx);}
static inline void spitterEmit(SpitterEffects *fx,float x,float y,float dx,float dy){
    fx->burst[fx->next]=(SporeBurst){x,y,dx,dy,SPORE_LIFE};
    fx->next=(fx->next+1)%SPORE_BURST_CAP;
}
static inline void spitterTick(SpitterEffects *fx,float dt){
    for(unsigned i=0;i<SPORE_BURST_CAP;i++){
        SporeBurst *b=&fx->burst[i];
        if(b->life>0){b->life-=dt;if(b->life<0)b->life=0;}
    }
}
static inline SporeParticle spitterParticle(const SporeBurst *b,int i){
    float age=SPORE_LIFE-b->life;
    float flight=.25f+.035f*i;
    float u=age/flight;if(u<0)u=0;if(u>1)u=1;
    float distance=(9.f+3.f*i)*u,side=(i-2)*3.3f*u;
    float x=b->x+b->dx*distance-b->dy*side;
    float y=b->y+b->dy*distance+b->dx*side;
    // Pixel-sized glowing fantasy spores briefly arc and settle on the floor.
    y-=SPITTER_ORB_LIFT*(1-u)+12.f*u*(1-u);
    float alpha=b->life/.19f;if(alpha>1)alpha=1;if(alpha<0)alpha=0;
    return (SporeParticle){x,y,u<1?1.6f:1.2f,alpha};
}
