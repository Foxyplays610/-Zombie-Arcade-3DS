#include <3ds.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "audio.h"
#define RATE 22050
#define MUSIC_SAMPLES (RATE*12)
#define SFX_SAMPLES 4096
static int16_t *musicData,*sfxData;
static ndspWaveBuf musicBuf,sfxBuf;
static bool audioReady=false,audioEnabled=true;
static void makeMusic(void){
 for(int i=0;i<MUSIC_SAMPLES;i++){float t=(float)i/RATE;int beat=(int)(t*2.0f);float f=(beat%8==0||beat%8==4)?110.0f:82.41f;float v=(sinf(6.2831853f*f*t)*0.10f+sinf(3.14159265f*f*t)*0.12f)*(((int)(t*4.0f)%4==0)?1.0f:0.55f);musicData[i]=(int16_t)(v*32767.0f);}
}
static void makeSfx(int kind){
 float freq=kind==SFX_SHOOT?880.0f:kind==SFX_MELEE?190.0f:kind==SFX_HURT?120.0f:kind==SFX_LEVEL?660.0f:kind==SFX_MENU?520.0f:440.0f;
 for(int i=0;i<SFX_SAMPLES;i++){float t=(float)i/RATE,env=1.0f-(float)i/SFX_SAMPLES;float v=sinf(6.2831853f*freq*t);if(kind==SFX_MELEE)v=(v+sinf(3.14159265f*freq*t))*0.5f;sfxData[i]=(int16_t)(v*env*0.24f*32767.0f);}
}
void audioInit(void){
 if(R_FAILED(ndspInit()))return;ndspSetOutputMode(NDSP_OUTPUT_STEREO);
 musicData=linearAlloc(MUSIC_SAMPLES*sizeof(int16_t));sfxData=linearAlloc(SFX_SAMPLES*sizeof(int16_t));
 if(!musicData||!sfxData)return;makeMusic();memset(&musicBuf,0,sizeof musicBuf);
 musicBuf.data_vaddr=musicData;musicBuf.nsamples=MUSIC_SAMPLES;musicBuf.looping=true;DSP_FlushDataCache(musicData,MUSIC_SAMPLES*sizeof(int16_t));
 ndspChnReset(0);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);ndspChnSetRate(0,RATE);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);ndspChnSetVolume(0,0.28f);ndspChnWaveBufAdd(0,&musicBuf);
 ndspChnReset(1);ndspChnSetInterp(1,NDSP_INTERP_LINEAR);ndspChnSetRate(1,RATE);ndspChnSetFormat(1,NDSP_FORMAT_MONO_PCM16);ndspChnSetVolume(1,0.45f);audioReady=true;
}
void audioSetEnabled(bool enabled){audioEnabled=enabled;if(!audioReady)return;ndspChnSetPaused(0,!enabled);if(!enabled)ndspChnSetPaused(1,true);}
void audioPlaySfx(int kind){
 if(!audioReady||!audioEnabled||!sfxData||ndspChnIsPlaying(1))return;makeSfx(kind);DSP_FlushDataCache(sfxData,SFX_SAMPLES*sizeof(int16_t));memset(&sfxBuf,0,sizeof sfxBuf);sfxBuf.data_vaddr=sfxData;sfxBuf.nsamples=SFX_SAMPLES;ndspChnSetPaused(1,false);ndspChnWaveBufAdd(1,&sfxBuf);
}
void audioFini(void){if(audioReady)ndspExit();if(musicData)linearFree(musicData);if(sfxData)linearFree(sfxData);musicData=sfxData=NULL;audioReady=false;}
