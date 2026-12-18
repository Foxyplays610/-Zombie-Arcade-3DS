/* Host regression: cc tools/test_bestiary_record.c -o /tmp/bestiary-record-test && /tmp/bestiary-record-test */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/fusion_recipes.h"
#include "../source/bestiary.h"
#include "../source/bestiary_record.h"
int main(void){
    const char *path="bestiary_record_test.bin";
    unsigned short data[BESTIARY_BASE_COUNT]={0},restored[BESTIARY_BASE_COUNT]={0};
    remove(path);
    assert(!bestiaryBaseLoad(path,restored));
    for(int i=0;i<FUSION_PARENT_COUNT;i++){
        assert(bestiaryBaseSlot(i,false)==i);
        assert(bestiaryBaseSlot(i,true)==FUSION_PARENT_COUNT);
    }
    assert(bestiaryBaseSlot(FUSION_PARENT_COUNT,false)==-1);
    assert(bestiaryBaseSlot(FUSION_PARENT_COUNT+1,true)==-1);
    assert(bestiaryBaseSlot(-1,false)==-1);
    data[0]=7;data[2]=65535;data[FUSION_PARENT_COUNT]=2;
    assert(bestiaryFound(data,BESTIARY_BASE_COUNT)==3);
    assert(bestiaryBaseWrite(path,data));
    assert(bestiaryBaseLoad(path,restored)&&memcmp(data,restored,sizeof data)==0);
    FILE *bad=fopen(path,"wb");assert(bad);fwrite("ZB01",1,4,bad);fclose(bad);
    assert(!bestiaryBaseLoad(path,restored)&&memcmp(data,restored,sizeof data)==0);
    bad=fopen(path,"wb");assert(bad);fwrite("ZF01",1,4,bad);fwrite(data,sizeof data,1,bad);fclose(bad);
    assert(!bestiaryBaseLoad(path,restored));
    remove(path);
    puts("Verified separate ordinary save, missing/truncated/wrong magic handling, count preservation, Brute mapping, fusion exclusion.");
    return 0;
}
