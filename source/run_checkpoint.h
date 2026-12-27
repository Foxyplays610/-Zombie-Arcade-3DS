#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stddef.h>

/* Only round-start state, not a dump of live simulation structs. Fixed-width
 * words, checksum, and a previous-file backup protect both platform saves. */
enum { RUN_MAGIC=0x5a415231u, RUN_VERSION=3, RUN_MAX_WAVE=100000,
       RUN_SURVIVAL=1, RUN_SILENCER=2, RUN_SHOES=4, RUN_SHIELD=8,
       RUN_FLASHLIGHT=16, RUN_SCOTT=32, RUN_BOSS_DONE=64,
       RUN_RELIC_CLAIMED=128, RUN_RELIC_FLOOR=256 };
typedef struct {
    uint32_t magic,version,map,wave,flags,owned,gun,mag[3],ammo[3],
             medkits,bandages,upgrade,weapon,weaponMillis,fireAmmo,relics,checksum,
             difficulty,materials,blast,flame,energy,shots,hits,defeats,supplies,seconds,riftOwned,riftMag,riftAmmo;
} RunCheckpoint;
static inline uint32_t runChecksum(const RunCheckpoint *s){
    RunCheckpoint copy=*s;copy.checksum=0;
    const unsigned char *b=(const unsigned char*)&copy;
    uint32_t h=2166136261u;for(unsigned i=0;i<(s->version==1?offsetof(RunCheckpoint,difficulty):s->version==2?offsetof(RunCheckpoint,riftOwned):sizeof copy);i++)h=(h^b[i])*16777619u;
    return h;
}
static inline bool runValid(const RunCheckpoint *s){
    static const unsigned caps[3]={12,6,24},reserve[3]={227,76,303};
    if(s->magic!=RUN_MAGIC||(s->version!=1&&s->version!=2&&s->version!=RUN_VERSION)||s->checksum!=runChecksum(s)||
       s->map>=8||s->wave>RUN_MAX_WAVE||s->flags>511||s->gun>=(s->version>=3?4u:3u)||
       (s->owned&~7u)||!(s->owned&1)||(s->gun<3&&!(s->owned&(1u<<s->gun)))||
       s->medkits>8||s->bandages>8||s->medkits+s->bandages>8||
       s->upgrade>100000||s->weapon<1||s->weapon>=(s->version>=3?6u:5u)||s->weaponMillis>100000000u||
       s->fireAmmo>48||s->relics>1199||s->difficulty>2||s->materials>12||s->blast>6||s->flame>6||s->energy>500||s->hits>s->shots)return false;
    if(s->version>=3&&(s->riftOwned>1||s->riftMag>20||s->riftAmmo>84||(!s->riftOwned&&(s->riftMag||s->riftAmmo||s->gun==3))))return false;
    for(unsigned k=0;k<3;k++)if(s->mag[k]>caps[k]||s->ammo[k]>reserve[k]||(!(s->owned&(1u<<k))&&s->mag[k]))return false;
    if(s->map!=7&&(s->flags&(RUN_SCOTT|RUN_BOSS_DONE|RUN_RELIC_CLAIMED|RUN_RELIC_FLOOR)))return false;
    if(s->map==7&&s->wave>0&&!(s->flags&RUN_BOSS_DONE))return false;
    if((s->flags&RUN_RELIC_CLAIMED)&&(s->flags&RUN_RELIC_FLOOR))return false;
    return true;
}
static inline bool runReadOne(const char *path,RunCheckpoint *s){
    FILE *f=fopen(path,"rb");if(!f)return false;
    RunCheckpoint tmp={0};size_t n=fread(&tmp,1,sizeof tmp,f);
    bool ok=(n==sizeof tmp&&tmp.version==RUN_VERSION)||(n==offsetof(RunCheckpoint,difficulty)&&tmp.version==1)||(n==offsetof(RunCheckpoint,riftOwned)&&tmp.version==2);
    ok=ok&&fgetc(f)==EOF&&!ferror(f);
    fclose(f);if(!ok||!runValid(&tmp))return false;*s=tmp;return true;
}
static inline bool runPaths(const char *path,char *tmp,char *bak){
    int a=snprintf(tmp,2048,"%s.tmp",path),b=snprintf(bak,2048,"%s.bak",path);
    return a>=0&&a<2048&&b>=0&&b<2048;
}
static inline bool runLoad(const char *path,RunCheckpoint *s){
    char tmp[2048],bak[2048];return runPaths(path,tmp,bak)&&(runReadOne(path,s)||runReadOne(bak,s));
}
static inline bool runStore(const char *path,RunCheckpoint s){
    char tmp[2048],bak[2048];if(!runPaths(path,tmp,bak))return false;
    s.magic=RUN_MAGIC;s.version=RUN_VERSION;s.checksum=runChecksum(&s);if(!runValid(&s))return false;
    FILE *f=fopen(tmp,"wb");if(!f)return false;
    bool ok=fwrite(&s,sizeof s,1,f)==1&&fflush(f)==0;
    if(fclose(f)!=0)ok=false;
    if(!ok){remove(tmp);return false;}
    /* FAT and Windows may refuse rename over an existing file. Rotate only
       a valid primary; keep a recoverable backup if primary is corrupt. */
    RunCheckpoint old;
    if(runReadOne(path,&old)){
        remove(bak);
        if(rename(path,bak)){remove(tmp);return false;}
    }else if(remove(path)&&errno!=ENOENT){remove(tmp);return false;}
    if(rename(tmp,path)){rename(bak,path);remove(tmp);return false;}
    remove(bak);return true;
}
static inline bool runDelete(const char *path){
    char tmp[2048],bak[2048];if(!runPaths(path,tmp,bak))return false;
    if(remove(bak)&&errno!=ENOENT)return false;
    if(remove(path)&&errno!=ENOENT)return false;
    remove(tmp);return true;
}
