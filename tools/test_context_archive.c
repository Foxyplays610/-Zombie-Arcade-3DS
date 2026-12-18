/* Host regression: cc tools/test_context_archive.c -o /tmp/context-test && /tmp/context-test */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/context_archive.h"
int main(void){
    const char *path="context_archive_test.bin";ContextArchive a={0},b={0};
    remove(path);assert(!contextLoad(path,&b));
    for(int i=0;i<CONTEXT_ARCHIVE_CAPACITY;i++)assert(!contextHas(&a,i));
    assert(contextUnlock(&a,0)&&contextUnlock(&a,4)&&contextUnlock(&a,127));
    assert(!contextUnlock(&a,0)&&!contextUnlock(&a,-1)&&!contextUnlock(&a,128));
    assert(!contextHas(&a,-1)&&!contextHas(&a,128)&&!contextHas(&a,1));
    assert(contextWrite(path,&a)&&contextLoad(path,&b)&&memcmp(&a,&b,sizeof a)==0);
    assert(contextHas(&b,0)&&contextHas(&b,4)&&contextHas(&b,127)&&!contextHas(&b,2));
    FILE *f=fopen(path,"wb");assert(f);fwrite("ZF01",1,4,f);fwrite(a.bits,1,sizeof a.bits,f);fclose(f);
    assert(!contextLoad(path,&b)&&memcmp(&a,&b,sizeof a)==0);
    f=fopen(path,"wb");assert(f);fwrite("ZC01",1,4,f);fclose(f);
    assert(!contextLoad(path,&b)&&memcmp(&a,&b,sizeof a)==0);
    remove(path);puts("Context archive: stable IDs, locked entries, repeat unlocks, bounds, persistence and corrupt record handling passed.");
}
