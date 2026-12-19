#include <assert.h>
#include <stdio.h>
#include "../source/combat_effects.h"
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
    puts("Combat effects: off by default, preference round trip, invalid data, 1000-event capacity, lifetimes and instant clearing passed.");
}
