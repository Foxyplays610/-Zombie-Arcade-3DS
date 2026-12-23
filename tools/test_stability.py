#!/usr/bin/env python3
"""Exercise actual defeat-save scheduling and the immutable NDSP SFX cache."""
import pathlib, re, shutil, subprocess, tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
src=(ROOT/'source/main.c').read_text()
def function(name):
    m=re.search(r'^static [^\n]*\b'+name+r'\([^;\n]*\)\s*\{',src,re.M)
    assert m,name
    pos=m.end();depth=1
    while depth:
        depth+=(src[pos]=='{')-(src[pos]=='}');pos+=1
    return src[m.start():pos]+'\n'
def run(d,filename,body,extra=()):
    p=d/filename;p.write_text(body)
    subprocess.run(['cc','-std=c11','-O2','-I'+str(d),'-I'+str(ROOT/'source'),str(p),*extra,'-lm','-o',str(d/'test')],check=True)
    subprocess.run([str(d/'test')],cwd=d,check=True)
with tempfile.TemporaryDirectory() as tmp:
    d=pathlib.Path(tmp)
    # Actual save functions with isolated temporary save paths.
    stub=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t u64;
#define FUSION_PARENT_COUNT 9
#define BESTIARY_BASE_COUNT 10
#define CULT_COUNT 5
#define FUSION_RECIPE_COUNT 45
#define MAX_ZOMBIES 80
#include "bestiary_record.h"
#define CULT_SAVE_PATH "cult.tmp"
#define FUSION_SAVE_PATH "fusion.tmp"
#define BASE_INDEX_SAVE_PATH "base.tmp"
static unsigned short baseRecord[BESTIARY_BASE_COUNT],cultRecord[CULT_COUNT],fusionRecord[FUSION_RECIPE_COUNT];
static bool baseRecordDirty,cultDirty,fusionRecordDirty;
static u64 defeatRecordLastAttempt;
static int writes;
#define ZA_SAVE_DIR() (++writes)
enum {ST_PLAY,ST_PAUSE};
static struct {int state,toSpawn;float waveDelay;struct {bool active;} zombies[MAX_ZOMBIES];} g;
'''
    funcs=''.join(function(n) for n in ('writeCultRecord','recordCultDefeat','writeBaseRecord','recordBaseDefeat','writeFusionRecord','flushDefeatRecords','defeatSaveQuiet','serviceDefeatRecords'))
    test=r'''
int main(void){
 g.state=ST_PLAY;g.waveDelay=2;g.toSpawn=1;g.zombies[0].active=true;
 for(int i=0;i<200;i++){recordBaseDefeat(0,false);recordCultDefeat(1);}
 fusionRecord[0]=3;fusionRecordDirty=true;
 assert(baseRecord[0]==200&&cultRecord[0]==200&&writes==0);
 serviceDefeatRecords(12000);assert(writes==0);
 g.zombies[0].active=false;g.toSpawn=0;serviceDefeatRecords(13000);assert(writes==0);
 g.waveDelay=1.2f;serviceDefeatRecords(14000);assert(writes==3);
 assert(!baseRecordDirty&&!cultDirty&&!fusionRecordDirty);
 unsigned short check[BESTIARY_BASE_COUNT]={0};
 assert(bestiaryBaseLoad(BASE_INDEX_SAVE_PATH,check)&&check[0]==200);
 FILE *f=fopen(CULT_SAVE_PATH,"rb");char h[4];unsigned short n;
 assert(f&&fread(h,1,4,f)==4&&!memcmp(h,"ZCR1",4)&&fread(&n,2,1,f)==1&&n==200);fclose(f);
 f=fopen(FUSION_SAVE_PATH,"rb");assert(f&&fread(h,1,4,f)==4&&!memcmp(h,"ZF01",4)&&fread(&n,2,1,f)==1&&n==3);fclose(f);
 recordBaseDefeat(1,false);recordCultDefeat(2);assert(writes==3);
 g.state=ST_PAUSE;flushDefeatRecords();assert(writes==5&&!baseRecordDirty&&!cultDirty);
 puts("Defeat saves: immediate RAM unlocks, no combat I/O, quiet intermission and pause flushes, compatible file bytes passed.");
}
'''
    run(d,'record_test.c',stub+funcs+test)
    # The actual piercing-hit helper remembers every slot, not just two.
    bullet_type=re.search(r'^typedef struct .* } Bullet;',src,re.M).group()
    run(d,'pierce_test.c',r"""
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t u32;
#define MAX_ZOMBIES 80
"""+bullet_type+'\n'+function('bulletFirstHit')+function('bulletResetHitSlot')+r"""
int main(void){
 Bullet b={0};
 for(int i=0;i<MAX_ZOMBIES;i++)assert(bulletFirstHit(&b,i));
 for(int i=MAX_ZOMBIES-1;i>=0;i--)assert(!bulletFirstHit(&b,i));
 bulletResetHitSlot(&b,32);
 assert(bulletFirstHit(&b,32)&&!bulletFirstHit(&b,32)&&!bulletFirstHit(&b,31)&&!bulletFirstHit(&b,33));
 puts("Piercing hits: all 80 slots, repeated hits and slot reuse passed.");
}
""")
    # Use real audio.c and a deterministic stub for the platform DSP. The
    # real clip data isn't needed to confirm DMA lifetime, gain and copy policy.
    shutil.copy(ROOT/'source/audio.c',d/'audio.c')
    (d/'3ds.h').write_text(r'''
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#define R_FAILED(x) ((x)<0)
#define NDSP_OUTPUT_STEREO 0
#define NDSP_INTERP_LINEAR 0
#define NDSP_FORMAT_MONO_PCM16 0
typedef struct{const void *data_vaddr;unsigned nsamples;bool looping;} ndspWaveBuf;
extern unsigned allocs,frees,flushes,queues;
extern float gain[9],rate[9];
extern const void *queued[9];
static inline void *linearAlloc(unsigned bytes){allocs++;return malloc(bytes);}
static inline void linearFree(void *p){frees++;free(p);}
static inline void DSP_FlushDataCache(void *p,unsigned n){(void)p;(void)n;flushes++;}
static inline int ndspInit(void){return 0;}
static inline void ndspExit(void){}
static inline void ndspSetOutputMode(int x){(void)x;}
static inline void ndspSetMasterVol(float x){(void)x;}
static inline void ndspChnReset(int i){(void)i;}
static inline void ndspChnSetInterp(int i,int v){(void)i;(void)v;}
static inline void ndspChnSetFormat(int i,int v){(void)i;(void)v;}
static inline void ndspChnSetRate(int i,float v){rate[i]=v;}
static inline void ndspChnSetMix(int i,float *v){gain[i]=v[0];}
static inline void ndspChnSetPaused(int i,bool v){(void)i;(void)v;}
static inline void ndspChnWaveBufClear(int i){queued[i]=NULL;}
static inline void ndspChnWaveBufAdd(int i,ndspWaveBuf *b){queued[i]=b->data_vaddr;queues++;}
''')
    (d/'audio_assets.h').write_text('\n'.join(f'static const int16_t audio_{n}[]={{1000,-2000,3000}};\n#define AUDIO_{n.upper()}_SAMPLES 3' for n in ('zombie_death','gunshot','melee','zombie_groan','zombie_alt','ui_hover','ui_confirm','magic_boom','spore_pop','wind','creak','step')))
    (d/'music_assets.h').write_text('#define MUSIC_RATE 22050\n'+'\n'.join(f'static const int16_t music_{n}[]={{10,20,30}};\n#define MUSIC_{n.upper()}_SAMPLES 3' for n in ('menu','outskirts','pause','yard','boot','rush')))
    audio_test=r'''
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "audio.c"
unsigned allocs,frees,flushes,queues;
float gain[9],rate[9];const void *queued[9];
int main(void){
 audioInit();assert(allocs==18&&flushes==18);
 unsigned a=allocs,f=flushes,q=queues;
 audioPlaySfx(SFX_KILL);const void *first=queued[1];
 assert(first&&fabsf(gain[1]-.62f)<.001f&&rate[1]==22050);
 audioPlaySfx(SFX_KILL);assert(queued[2]==first&&queued[1]==first);
 for(int i=0;i<1000;i++)audioPlaySfx(i%17);
 assert(allocs==a&&flushes==f&&queues==q+1002);
 assert(((const int16_t*)first)[0]==1000&&((const int16_t*)first)[1]==-2000);
 q=queues;audioSetEnabled(false);audioPlaySfx(SFX_KILL);assert(queues==q);
 audioFini();assert(frees==allocs);
 puts("SFX: twelve shared immutable clips, 1002 plays without new allocations or cache uploads, independent gain and proper teardown passed.");
}
'''
    run(d,'audio_test.c',audio_test)
