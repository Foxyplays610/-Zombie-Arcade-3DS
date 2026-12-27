#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include "../source/progression.h"
#include "../source/round_progress.h"
int main(int argc,char **argv){
    assert(argc==2);char name[2048];snprintf(name,sizeof name,"%s.skills",argv[1]);
    runDelete(name);Progression p;assert(!progressLoad(name,&p)&&p.difficulty==DIFF_NORMAL);
    assert(!skillPurchase(&p,SK_SPEED));skillEarn(&p,100);
    assert(!skillPurchase(&p,SK_BLAST));
    for(int i=0;i<SK_COUNT;i++)assert(skillPurchase(&p,i));
    assert(p.unlocked==(1u<<SK_COUNT)-1&&!skillPurchase(&p,SK_SPEED));
    p.difficulty=DIFF_HARD;assert(progressSave(name,p));Progression copy;
    assert(progressLoad(name,&copy)&&copy.points==p.points&&copy.unlocked==p.unlocked&&copy.difficulty==DIFF_HARD);
    char tmp[2048],bak[2048];assert(runPaths(name,tmp,bak)&&!rename(name,bak));
    FILE *f=fopen(name,"wb");assert(f);fputs("broken",f);fclose(f);
    assert(progressLoad(name,&copy)&&copy.unlocked==p.unlocked);assert(progressSave(name,copy));assert(runDelete(name));
    assert(rushWave(5)&&rushWave(6)&&rushWave(7)&&!rushWave(4)&&!rushWave(8));
    assert(armoredHealth(4)==28&&tankHealth(4)==45&&difficultyHealth(10,0)==8&&difficultyHealth(10,2)==12);
    assert(increasedCapacity(180)==216&&increasedCapacity(6)==7&&increasedCapacity(60)==72);
    RunCheckpoint v1={.magic=RUN_MAGIC,.version=1,.map=0,.wave=9,.owned=1,.gun=0,.mag={8},.ammo={56},.weapon=1,.weaponMillis=99999000,.medkits=2,.bandages=2};
    v1.checksum=runChecksum(&v1);f=fopen(argv[1],"wb");assert(f);assert(fwrite(&v1,offsetof(RunCheckpoint,difficulty),1,f)==1);fclose(f);
    RunCheckpoint migrated;assert(runLoad(argv[1],&migrated)&&migrated.version==1&&migrated.wave==9&&migrated.ammo[0]==56);
    migrated.difficulty=DIFF_NORMAL;migrated.materials=3;migrated.blast=2;migrated.flame=1;migrated.energy=495;migrated.shots=100;migrated.hits=50;migrated.defeats=11;migrated.supplies=7;migrated.seconds=156;
    assert(runStore(argv[1],migrated)&&runLoad(argv[1],&v1)&&v1.version==RUN_VERSION&&v1.energy==495&&v1.hits==50&&v1.seconds==156);
    assert(runDelete(argv[1]));puts("v80: all original and new skills, prerequisites, points, backup recovery, Rush waves, health/capacity, v79 save migration and new inventory/stat fields passed.");
}
