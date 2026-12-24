#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "../source/run_checkpoint.h"
#include "../source/round_progress.h"
#include "../source/ketchup_fx.h"
#include "../source/legacy_history.h"
static bool blocked(float x,float y){return x>=20||y>=20||x<0||y<0;}
static bool openFloor(float x,float y){(void)x;(void)y;return false;}
int main(int argc,char **argv){
    assert(argc==2);const char *path=argv[1];runDelete(path);
    RunCheckpoint s={.map=5,.wave=5,.flags=RUN_SILENCER|RUN_SHOES,.owned=7,.gun=1,.mag={4,2,7},.ammo={21,12,33},.medkits=2,.bandages=3,.upgrade=2,.weapon=2,.weaponMillis=18000,.fireAmmo=9,.relics=1};
    RunCheckpoint out;assert(!runLoad(path,&out));assert(runStore(path,s)&&runLoad(path,&out));
    assert(out.wave==5&&out.map==5&&out.mag[1]==2&&out.ammo[2]==33&&out.medkits==2&&out.upgrade==2&&out.relics==1);
    s.map=7;s.wave=0;s.flags=RUN_SCOTT|RUN_RELIC_CLAIMED;assert(runStore(path,s)&&runLoad(path,&out)&&out.flags==s.flags);
    s.map=0;s.wave=10;s.flags=0;s.ammo[1]=999;assert(!runStore(path,s)&&runLoad(path,&out)&&out.map==7);
    s.ammo[1]=8;assert(runStore(path,s)&&runLoad(path,&out)&&out.wave==10);
    char tmp[2048],bak[2048];assert(runPaths(path,tmp,bak));assert(rename(path,bak)==0);
    FILE *f=fopen(path,"wb");assert(f);fputs("broken",f);fclose(f);
    assert(runLoad(path,&out)&&out.wave==10);assert(runStore(path,s)&&runLoad(path,&out));
    assert(runDelete(path)&&!runLoad(path,&out));
    assert(waveEnemyCount(10,0,false)==36&&waveEnemyCount(5,2,true)==29);
    assert(tankHealth(4)==45&&tankHealth(5)==58);
    assert(shotRequested(true,true,true)&&!shotRequested(true,true,false)&&shotRequested(false,true,false)&&!shotRequested(false,false,true));
    assert(legacyStep(87,5)==91);
    assert(legacyDisplayVersion(81)==75&&legacyDisplayVersion(85)==76&&legacyDisplayVersion(86)==77&&legacyDisplayVersion(87)==78&&legacyDisplayVersion(88)==79&&legacyDisplayVersion(89)==80&&legacyDisplayVersion(90)==80.1&&legacyDisplayVersion(91)==81.0);
    int retained=0;for(unsigned i=0;i<10000;i++)retained+=keepHealingSpawn(i);assert(retained==1000);
    KetchupFX fx={0};
    ketchupEmit(&fx,10,10,true,blocked);assert(fx.stains[0].life==34);
    for(int i=0;i<60;i++)ketchupTick(&fx,1.f/60,blocked);
    for(int i=0;i<KETCHUP_PARTICLES;i++)assert(!fx.pixels[i].active);
    for(int i=0;i<KETCHUP_STAINS;i++)if(fx.stains[i].life>0)assert(!blocked(fx.stains[i].x,fx.stains[i].y));
    assert(ketchupAlpha(&fx.stains[0])==1);
    ketchupTick(&fx,30,blocked);assert(ketchupAlpha(&fx.stains[0])<1&&ketchupAlpha(&fx.stains[0])>0);
    ketchupTick(&fx,4,blocked);assert(fx.stains[0].life==0);
    ketchupBoss(&fx,100,100,openFloor);ketchupTick(&fx,100,openFloor);
    for(int i=0;i<KETCHUP_BOSS;i++)assert(fx.boss[i].permanent&&ketchupAlpha(&fx.boss[i])==1);
    for(int i=0;i<1000;i++)ketchupEmit(&fx,10,10,true,blocked);
    assert(fx.nextStain<KETCHUP_STAINS&&fx.nextPixel<KETCHUP_PARTICLES);
    ketchupClear(&fx);assert(!fx.boss[0].permanent&&!fx.pixels[0].active);
    puts("v79: checkpoint validation, recovery, round count, ammo fields, press policy, Tank health, Legacy labels, bounded physics, expiry and persistent marks passed.");
    return 0;
}
