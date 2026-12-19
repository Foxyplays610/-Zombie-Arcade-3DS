#pragma once
#include <math.h>
#include <stdbool.h>
typedef enum { JOSH_NONE, JOSH_VOLLEY, JOSH_PULSE, JOSH_SIGIL, JOSH_CROWN, JOSH_ECLIPSE } JoshMove;
typedef enum { JOSH_IDLE, JOSH_WARNING, JOSH_RECOVERY } JoshStage;
typedef struct {
    JoshMove move;
    JoshStage stage;
    unsigned next;
    bool ascended;
    float remaining, total, x, y, aim;
} JoshAttack;
typedef struct { float warning, recovery, cooldown, radius, inner, speed, spread; int bolts; } JoshMoveDef;
static inline JoshMoveDef joshProfile(JoshMove move,bool second){
    float cd=second?.70f:1.05f;
    switch(move){
        case JOSH_VOLLEY: return (JoshMoveDef){.warning=second?.65f:.80f,.recovery=.40f,.cooldown=cd,.speed=second?175:145,.spread=.24f,.bolts=second?5:3};
        case JOSH_PULSE: return (JoshMoveDef){.warning=1.10f,.recovery=.50f,.cooldown=cd,.radius=second?72:55};
        case JOSH_SIGIL: return (JoshMoveDef){.warning=second?.90f:1.05f,.recovery=.42f,.cooldown=cd,.radius=second?48:39};
        case JOSH_CROWN: return (JoshMoveDef){.warning=1.f,.recovery=.50f,.cooldown=cd,.speed=155,.spread=6.2831853f/10,.bolts=10};
        case JOSH_ECLIPSE: return (JoshMoveDef){.warning=1.25f,.recovery=.48f,.cooldown=cd,.radius=92,.inner=29};
        default: return (JoshMoveDef){0};
    }
}
static inline const char *joshMoveName(JoshMove m){
    switch(m){
        case JOSH_VOLLEY:return "PROPHET'S VOLLEY";
        case JOSH_PULSE:return "CONSECRATION RING";
        case JOSH_SIGIL:return "MARKED SIGIL";
        case JOSH_CROWN:return "ASTRAL CROWN";
        case JOSH_ECLIPSE:return "ECLIPSE RING";
        default:return "";
    }
}
static inline JoshMove joshNextMove(bool second,unsigned i){
    static const JoshMove first[]={JOSH_VOLLEY,JOSH_PULSE,JOSH_SIGIL};
    static const JoshMove ascended[]={JOSH_CROWN,JOSH_SIGIL,JOSH_ECLIPSE,JOSH_VOLLEY,JOSH_PULSE};
    return second?ascended[i%5]:first[i%3];
}
static inline void joshReset(JoshAttack *a,bool second){
    *a=(JoshAttack){.ascended=second,.remaining=1.15f};
}
enum { JOSH_EVENT_NONE, JOSH_EVENT_WARN, JOSH_EVENT_CAST };
/* A single cast per warning; all targets lock on entry, never follow the player. */
static inline int joshTick(JoshAttack *a,float dt,bool ready,float bx,float by,float px,float py){
    a->remaining=fmaxf(0,a->remaining-dt);
    if(a->remaining>0)return JOSH_EVENT_NONE;
    if(a->stage==JOSH_IDLE){
        if(!ready)return JOSH_EVENT_NONE;
        a->move=joshNextMove(a->ascended,a->next++);
        JoshMoveDef d=joshProfile(a->move,a->ascended);
        a->x=a->move==JOSH_SIGIL?px:bx;a->y=a->move==JOSH_SIGIL?py:by;
        a->aim=atan2f(py-by,px-bx);a->stage=JOSH_WARNING;a->remaining=a->total=d.warning;
        return JOSH_EVENT_WARN;
    }
    JoshMoveDef d=joshProfile(a->move,a->ascended);
    if(a->stage==JOSH_WARNING){
        a->stage=JOSH_RECOVERY;a->remaining=a->total=d.recovery;
        return JOSH_EVENT_CAST;
    }
    a->stage=JOSH_IDLE;a->remaining=d.cooldown;a->move=JOSH_NONE;
    return JOSH_EVENT_NONE;
}
static inline bool joshAreaContains(const JoshAttack *a,float x,float y){
    JoshMoveDef d=joshProfile(a->move,a->ascended);
    float dx=x-a->x,dy=y-a->y,dd=dx*dx+dy*dy;
    return d.radius>0&&dd<=d.radius*d.radius&&dd>=d.inner*d.inner;
}
static inline float joshBoltAngle(const JoshAttack *a,int i){
    JoshMoveDef d=joshProfile(a->move,a->ascended);
    return a->aim+(a->move==JOSH_CROWN?i:i-(d.bolts-1)*.5f)*d.spread;
}
