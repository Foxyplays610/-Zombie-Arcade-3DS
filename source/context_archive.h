#pragma once
/* Persistent lore archive. IDs are stable, independent of level/list order.
 * Slots 0-4 belong to the original Ground Zero records. Later maps can
 * assign new IDs without changing existing saves. */
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#define CONTEXT_ARCHIVE_CAPACITY 128
#define CONTEXT_ARCHIVE_BYTES (CONTEXT_ARCHIVE_CAPACITY/8)
typedef struct {unsigned char bits[CONTEXT_ARCHIVE_BYTES];} ContextArchive;
static inline bool contextHas(const ContextArchive *a,int id){
    return id>=0&&id<CONTEXT_ARCHIVE_CAPACITY&&(a->bits[id/8]&(1u<<(id%8)))!=0;
}
static inline bool contextUnlock(ContextArchive *a,int id){
    if(id<0||id>=CONTEXT_ARCHIVE_CAPACITY||contextHas(a,id))return false;
    a->bits[id/8]|=(unsigned char)(1u<<(id%8));return true;
}
static inline bool contextLoad(const char *path,ContextArchive *a){
    FILE *f=fopen(path,"rb");if(!f)return false;
    char magic[4];ContextArchive tmp;
    bool ok=fread(magic,1,4,f)==4&&!memcmp(magic,"ZC01",4)&&fread(tmp.bits,1,sizeof tmp.bits,f)==sizeof tmp.bits;
    fclose(f);
    if(ok)*a=tmp;
    return ok;
}
static inline bool contextWrite(const char *path,const ContextArchive *a){
    FILE *f=fopen(path,"wb");if(!f)return false;
    bool ok=fwrite("ZC01",1,4,f)==4&&fwrite(a->bits,1,sizeof a->bits,f)==sizeof a->bits;
    if(fclose(f)!=0)ok=false;
    return ok;
}
