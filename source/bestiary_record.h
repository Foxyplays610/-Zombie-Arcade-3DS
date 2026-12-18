#pragma once
/* Ordinary bestiary record, separate from the original score and fusion saves.
 * Stable slots: nine natural infected, then the ordinary wave boss.
 * No fused type can accidentally count as the Brute. */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
static inline int bestiaryBaseSlot(int kind,bool boss){
    if(kind<0||kind>=FUSION_PARENT_COUNT)return -1;
    return boss?FUSION_PARENT_COUNT:kind;
}
static inline int bestiaryFound(const unsigned short *record,int count){
    int n=0;for(int i=0;i<count;i++)n+=record[i]>0;return n;
}
static inline bool bestiaryBaseLoad(const char *path,unsigned short *record){
    FILE *f=fopen(path,"rb");if(!f)return false;
    char magic[4];unsigned short counts[BESTIARY_BASE_COUNT];
    bool ok=fread(magic,1,4,f)==4&&!memcmp(magic,"ZB01",4)&&fread(counts,sizeof counts,1,f)==1;
    fclose(f);
    if(ok)memcpy(record,counts,sizeof counts);
    return ok;
}
static inline bool bestiaryBaseWrite(const char *path,const unsigned short *record){
    FILE *f=fopen(path,"wb");if(!f)return false;
    bool ok=fwrite("ZB01",1,4,f)==4&&fwrite(record,sizeof(unsigned short),BESTIARY_BASE_COUNT,f)==BESTIARY_BASE_COUNT;
    if(fclose(f)!=0)ok=false;
    return ok;
}
