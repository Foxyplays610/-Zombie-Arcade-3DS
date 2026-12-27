#pragma once
/* Original collectibles and mastery. Separate from established save files. */
#include "run_checkpoint.h"
enum { E_ORB0,E_ORB1,E_ORB2,E_ORB3,E_ORB4,E_ORB5,E_ORB6,
E_TYPEWRITER,E_SAFEHOUSE,E_FUNGUS,E_TV,E_EQUIPMENT,E_HAT,E_ARCADE,
E_GARDEN,E_REAPERS,E_EMBER,E_RIFT,E_HERO,E_COUNT };
#define ORB_MASK 127u
#define EGG_MAGIC 0x5a453832u
typedef struct {uint32_t magic,found,mastery1,mastery2,skin,checksum;} EasterArchive;
typedef struct {float gauge,remaining;unsigned stage;} SaiygenRun;
static inline bool eggHas(const EasterArchive *a,int id){return id>=0&&id<E_COUNT&&(a->found&(1u<<id));}
static inline bool eggDiscover(EasterArchive *a,int id){if(id<0||id>=E_COUNT||eggHas(a,id))return false;a->found|=1u<<id;return true;}
static inline bool eggOrbs(const EasterArchive *a){return (a->found&ORB_MASK)==ORB_MASK;}
static inline int eggCount(const EasterArchive *a){int n=0;for(int i=0;i<E_COUNT;i++)n+=eggHas(a,i);return n;}
static inline unsigned saiygenStage(const EasterArchive *a){return a->mastery1<10?1:a->mastery2<25?2:3;}
static inline void saiygenHurt(SaiygenRun *s,bool unlocked){if(unlocked&&!s->stage){s->gauge+=50;if(s->gauge>100)s->gauge=100;}}
static inline bool saiygenStart(SaiygenRun *s,const EasterArchive *a,bool unlocked){
    if(!unlocked||!eggOrbs(a)||s->stage||s->gauge<100)return false;
    const float duration[]={0,30,25,20};s->stage=saiygenStage(a);s->remaining=duration[s->stage];s->gauge=0;return true;
}
static inline bool saiygenTick(SaiygenRun *s,EasterArchive *a,float dt){
    if(!s->stage)return false;
    s->remaining-=dt;if(s->remaining>0)return false;
    unsigned stage=s->stage;s->stage=0;s->remaining=0;
    if(stage==1&&a->mastery1<10){a->mastery1++;return true;}
    if(stage==2&&a->mastery2<25){a->mastery2++;return true;}
    return false;
}
static inline float saiygenDamage(unsigned stage){const float b[]={0,.20f,.35f,.50f};return stage<=3?b[stage]:0;}
static inline float saiygenSpeed(unsigned stage){const float b[]={0,.10f,.15f,.20f};return stage<=3?b[stage]:0;}
static inline uint32_t eggChecksum(const EasterArchive *a){return a->magic*16777619u^a->found*2246822519u^a->mastery1*3266489917u^a->mastery2*668265263u^a->skin*374761393u;}
static inline bool eggRead(const char *path,EasterArchive *a){
    FILE *f=fopen(path,"rb");if(!f)return false;EasterArchive t;
    bool ok=fread(&t,sizeof t,1,f)==1&&fgetc(f)==EOF&&!ferror(f);fclose(f);
    if(!ok||t.magic!=EGG_MAGIC||t.found>=(1u<<E_COUNT)||t.mastery1>10||t.mastery2>25||t.skin>1||
       (t.mastery2&&t.mastery1<10)||((t.mastery1||t.mastery2)&&!eggOrbs(&t))||(t.skin&&!eggHas(&t,E_HERO))||t.checksum!=eggChecksum(&t))return false;
    *a=t;return true;
}
static inline bool eggLoad(const char *path,EasterArchive *a){
    char tmp[2048],bak[2048];*a=(EasterArchive){0};return runPaths(path,tmp,bak)&&(eggRead(path,a)||eggRead(bak,a));
}
static inline bool eggSave(const char *path,EasterArchive a){
    char tmp[2048],bak[2048];if(!runPaths(path,tmp,bak))return false;
    a.magic=EGG_MAGIC;a.checksum=eggChecksum(&a);FILE *f=fopen(tmp,"wb");if(!f)return false;
    bool ok=fwrite(&a,sizeof a,1,f)==1&&fflush(f)==0;if(fclose(f))ok=false;
    if(!ok){remove(tmp);return false;}
    EasterArchive old;if(eggRead(path,&old)){remove(bak);if(rename(path,bak)){remove(tmp);return false;}}
    else if(remove(path)&&errno!=ENOENT){remove(tmp);return false;}
    if(rename(tmp,path)){rename(bak,path);remove(tmp);return false;}remove(bak);return true;
}
/* Independent, additive crate bonus; no changes to ordinary loot odds. */
static inline int eggCrateBonus(unsigned roll,bool riftOwned,bool heroFound){
    roll%=1000;
    if(!riftOwned&&roll==0)return E_RIFT;
    if(!heroFound&&roll>=1&&roll<=2)return E_HERO;
    if(riftOwned&&roll>=3&&roll<28)return E_COUNT; // spare energy cells
    return -1;
}
typedef struct {const char *title,*line1,*line2,*line3;int map,col,row;} EggDef;
/* Seven unique existing locations. Anchors are checked against the map grid. */
static const EggDef eggDefs[E_COUNT]={
 {"AMBER ECHO I","An amber stone with a luminous spiral.","Seven fragments hold a hidden power.","",0,21,29},
 {"AMBER ECHO II","A warm relic left by the roadside.","Its glow answers the other fragments.","",4,54,6},
 {"AMBER ECHO III","A pulse beneath the machinery.","It belongs to a set of seven.","",1,19,30},
 {"AMBER ECHO IV","An amber relic under the dust.","Something stirs within.","",5,8,31},
 {"AMBER ECHO V","A relic untouched by the fallout.","Its light never fades.","",2,25,21},
 {"AMBER ECHO VI","A warm stone in the quiet woods.","Its glow points to a greater power.","",6,49,19},
 {"AMBER ECHO VII","The final fragment of an ancient power.","Collect all seven to reveal Saiygen.","",3,14,29},
 {"THE OLD TYPEWRITER","A journal beside a forgotten typewriter.","Someone tried to record every escape.","",0,9,3},
 {"WORDS ON THE WALL","KEEP THE LIGHTS ON. KEEP THE DOOR SHUT.","If you're reading this, keep going.","",0,7,28},
 {"THE SPORE ROOM","Fungal growth has overtaken the room.","The colony seems strangely quiet.","",2,11,20},
 {"MIDNIGHT BROADCAST","An old TV flickers: check your supplies,","stay alert, and always plan an exit.","",0,18,5},
 {"THE TOOL COLLECTOR","A pile of absurd improvised equipment.","A broom, a kettle and a toy helmet.","",1,14,6},
 {"THE LOST VOYAGER","A weathered woven hat and a chest.","A little map promises a grand voyage.","",6,20,22},
 {"ARCADE ORIGINS","The cabinet still plays the dot prototype.","Blue survivor. Green dots. One arena.","",0,38,26},
 {"THE LAST GARDEN","DEER GARDEN HOOMAN, PLEEZ STOP","GROWING ANGRY VEGETABLES.","WE RETURN FOR DINNER. YOU ARE DINNER.",0,6,13},
 {"THE ASHEN REAPERS","When the age of flames ends,","perhaps an age of souls will begin.","A strange crescent and a dormant scythe.",1,10,27},
 {"EMBER REAPER","An original ember-forged scythe.","Its flame lingers on infected.","",1,-1,-1},
 {"RIFT RAY","A rare energy launcher from another age.","Its violet-green pulse scatters echoes.","",0,-1,-1},
 {"RELICS OF THE FORGOTTEN HERO","A silver blade and a navy shield.","One golden triangle marks the shield.","Toggle this cosmetic in the index.",0,-1,-1}
};
