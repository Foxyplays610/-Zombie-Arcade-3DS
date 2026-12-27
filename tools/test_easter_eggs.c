#include <assert.h>
#include <math.h>
#include "../source/easter_eggs.h"
#include "../source/progression.h"
int main(int argc,char **argv){
    assert(argc==2);char path[1024];snprintf(path,sizeof path,"%s.eggs",argv[1]);runDelete(path);
    EasterArchive a,b;assert(!eggLoad(path,&a));assert(!eggOrbs(&a));
    SaiygenRun s={0};assert(!saiygenStart(&s,&a,true));
    for(int i=0;i<7;i++){assert(eggDiscover(&a,i));assert(!eggDiscover(&a,i));assert(eggOrbs(&a)==(i==6));}
    assert(eggCount(&a)==7);
    saiygenHurt(&s,false);assert(s.gauge==0);saiygenHurt(&s,true);assert(s.gauge==50);assert(!saiygenStart(&s,&a,true));
    for(int i=0;i<35;i++){
        saiygenHurt(&s,true);saiygenHurt(&s,true);assert(s.gauge==100);
        assert(!saiygenStart(&s,&a,false));assert(saiygenStart(&s,&a,true));
        assert(s.stage==(i<10?1:2));assert(s.remaining==(i<10?30:25));
        saiygenHurt(&s,true);assert(s.gauge==0);assert(!saiygenStart(&s,&a,true));
        assert(!saiygenTick(&s,&a,1));assert(saiygenTick(&s,&a,30)&&!s.stage);
    }
    assert(saiygenStage(&a)==3);saiygenHurt(&s,true);saiygenHurt(&s,true);
    assert(saiygenStart(&s,&a,true)&&s.stage==3&&s.remaining==20);
    assert(fabsf(saiygenDamage(3)-.5f)<.001f&&fabsf(saiygenSpeed(3)-.2f)<.001f);
    assert(eggDiscover(&a,E_HERO));a.skin=1;assert(eggSave(path,a)&&eggLoad(path,&b)&&b.skin&&b.mastery2==25&&b.found==a.found);
    char temp[2048],bak[2048];assert(runPaths(path,temp,bak)&&!rename(path,bak));
    FILE *f=fopen(path,"wb");assert(f);fputs("bad",f);fclose(f);assert(eggLoad(path,&b)&&b.mastery2==25);assert(eggSave(path,b));runDelete(path);
    RunCheckpoint old={.magic=RUN_MAGIC,.version=2,.map=0,.wave=3,.owned=1,.gun=0,.mag={12},.ammo={84},.weapon=1,.weaponMillis=99000000,.difficulty=1};
    old.checksum=runChecksum(&old);f=fopen(argv[1],"wb");assert(f);assert(fwrite(&old,offsetof(RunCheckpoint,riftOwned),1,f)==1);fclose(f);
    RunCheckpoint next;assert(runLoad(argv[1],&next)&&next.version==2&&!next.riftOwned);
    next.gun=3;next.riftOwned=1;next.riftMag=19;next.riftAmmo=80;next.weapon=5;
    assert(runStore(argv[1],next)&&runLoad(argv[1],&old)&&old.version==3&&old.riftMag==19&&old.weapon==5);
    next.riftOwned=0;assert(!runStore(argv[1],next));runDelete(argv[1]);
    int rift=0,hero=0,cells=0;
    for(unsigned i=0;i<1000;i++){rift+=eggCrateBonus(i,false,false)==E_RIFT;hero+=eggCrateBonus(i,false,false)==E_HERO;cells+=eggCrateBonus(i,true,true)==E_COUNT;}
    assert(rift==1&&hero==2&&cells==25);
    puts("v82: persistent collectibles, mastery thresholds, duration, gauge, backup recovery, old checkpoint migration and rare weapon state passed.");
}
