#include <assert.h>
#include <stdio.h>
#include "../source/combat_effects.h"
#include "../source/spitter_anim.h"
static unsigned count(const CombatEffects *fx){
    unsigned n=0;
    for(unsigned i=0;i<COMBAT_BURST_CAP;i++)n+=fx->bursts[i].life>0;
    return n;
}
int main(int argc,char **argv){
    assert(argc==2);
    const char *path=argv[1];
    remove(path);
    assert(!combatPrefLoad(path)); // missing preference defaults off
    assert(combatPrefSave(path,true)&&combatPrefLoad(path));
    assert(combatPrefSave(path,false)&&!combatPrefLoad(path));
    FILE *f=fopen(path,"wb");assert(f);fputc(7,f);fclose(f);
    assert(!combatPrefLoad(path));remove(path);
    CombatEffects fx={0};
    for(int i=0;i<1000;i++)combatEmit(&fx,false,10,20,i%2);
    assert(count(&fx)==0&&fx.next==0);
    for(int i=0;i<1000;i++)combatEmit(&fx,true,10,20,i%2);
    assert(count(&fx)==COMBAT_BURST_CAP&&fx.next==1000%COMBAT_BURST_CAP);
    combatTick(&fx,.21f);
    assert(count(&fx)==COMBAT_BURST_CAP/2);
    combatTick(&fx,.22f);
    assert(count(&fx)==0);
    combatEmit(&fx,true,10,20,true);combatClear(&fx);
    assert(count(&fx)==0&&fx.next==0);
    assert(spitterChargePose(.80f)==SPIT_WALK);
    assert(spitterChargePose(.70f)==SPIT_SWELL);
    assert(spitterChargePose(.55f)==SPIT_CONTRACT);
    assert(spitterChargePose(.40f)==SPIT_SWELL);
    assert(spitterChargePose(0)==SPIT_WALK);
    assert(spitterHeadLift(SPIT_WALK)==0&&spitterHeadLift(SPIT_RELEASE)==2);
    SpitterEffects spores={0};
    for(int i=0;i<1000;i++)spitterEmit(&spores,10,20,1,0);
    assert(spores.next==1000%SPORE_BURST_CAP);
    SporeParticle start=spitterParticle(&spores.burst[0],2);
    assert(start.x==10&&start.y==20-SPITTER_ORB_LIFT&&start.alpha==1);
    spitterTick(&spores,.48f);
    SporeParticle land=spitterParticle(&spores.burst[0],2);
    assert(land.x>start.x&&land.y==20&&land.alpha<1);
    spitterTick(&spores,.20f);assert(spores.burst[0].life==0);
    spitterClear(&spores);assert(spores.next==0);
    puts("Spitter: alternating charge, release eye anchors, capped particles, landing and expiry passed.");
    puts("Combat effects: off by default, preference round trip, invalid data, 1000-event capacity, lifetimes and instant clearing passed.");
}
