#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#define COMBAT_BURST_CAP 24
typedef struct {float x,y,life;bool defeat;} CombatBurst;
typedef struct {CombatBurst bursts[COMBAT_BURST_CAP];unsigned next;} CombatEffects;
/* Presentation-only, capped and deterministic. No allocations or gameplay RNG. */
static inline float combatDuration(bool defeat){return defeat?.42f:.20f;}
static inline void combatClear(CombatEffects *fx){memset(fx,0,sizeof *fx);}
static inline void combatEmit(CombatEffects *fx,bool enabled,float x,float y,bool defeat){
    if(!enabled)return;
    fx->bursts[fx->next]=(CombatBurst){.x=x,.y=y,.life=combatDuration(defeat),.defeat=defeat};
    fx->next=(fx->next+1)%COMBAT_BURST_CAP;
}
static inline void combatTick(CombatEffects *fx,float dt){
    for(unsigned i=0;i<COMBAT_BURST_CAP;i++){
        CombatBurst *b=&fx->bursts[i];
        if(b->life>0){b->life-=dt;if(b->life<0)b->life=0;}
    }
}
/* Opt-in; old installations and corrupt/missing preferences use clean visuals. */
static inline bool combatPrefLoad(const char *path){
    FILE *f=fopen(path,"rb");if(!f)return false;
    int v=fgetc(f),end=fgetc(f);fclose(f);return v==1&&end==EOF;
}
static inline bool combatPrefSave(const char *path,bool enabled){
    FILE *f=fopen(path,"wb");if(!f)return false;
    bool ok=fputc(enabled?1:0,f)!=EOF;
    return fclose(f)==0&&ok;
}
