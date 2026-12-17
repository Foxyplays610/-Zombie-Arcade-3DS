#include <3ds.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "audio.h"
#include "audio_assets.h"
#define RATE 22050
#define MUSIC_SAMPLES (RATE * 12)
#define MAX_SFX_SAMPLES 65536
#define SFX_CHANNELS 3
static int16_t *musicData;
static int16_t *sfxData[SFX_CHANNELS];
static ndspWaveBuf musicBuf, sfxBuf[SFX_CHANNELS];
static bool audioReady=false, audioEnabled=true;
static unsigned int nextChannel=0;
static void makeMusic(void) {
 for(int i=0;i<MUSIC_SAMPLES;i++){
  float t=(float)i/RATE; int beat=(int)(t*2.0f);
  float f=(beat%8==0||beat%8==4)?110.0f:82.41f;
  float v=(sinf(6.2831853f*f*t)*0.10f+sinf(3.14159265f*f*t)*0.12f)*(((int)(t*4.0f)%4==0)?1.0f:0.55f);
  musicData[i]=(int16_t)(v*32767.0f);
 }
}
typedef struct { const int16_t *samples; unsigned int count; float pitch,gain; } SfxClip;
static SfxClip getClip(int kind) {
 switch(kind) {
  case SFX_SHOOT: return (SfxClip){audio_gunshot,AUDIO_GUNSHOT_SAMPLES,1.0f,1.0f};
  case SFX_MENU: return (SfxClip){audio_ui_hover,AUDIO_UI_HOVER_SAMPLES,1.0f,0.85f};
  case SFX_MENU_CONFIRM: case SFX_LEVEL: return (SfxClip){audio_ui_confirm,AUDIO_UI_CONFIRM_SAMPLES,1.0f,0.95f};
  case SFX_KILL: return (SfxClip){audio_zombie_death,AUDIO_ZOMBIE_DEATH_SAMPLES,1.0f,0.9f};
  case SFX_MELEE: return (SfxClip){audio_zombie_death,AUDIO_ZOMBIE_DEATH_SAMPLES,1.35f,0.55f};
  case SFX_HURT: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,1.18f,0.8f};
  case SFX_ZOMBIE_RUNNER: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,1.32f,0.8f};
  case SFX_ZOMBIE_TANK: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,0.78f,0.95f};
  case SFX_ZOMBIE_SPITTER: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,1.12f,0.8f};
  case SFX_ZOMBIE_BRUTE: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,0.68f,1.0f};
  case SFX_ZOMBIE_NORMAL: default: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,1.0f,0.8f};
 }
}
void audioInit(void) {
 if(R_FAILED(ndspInit()))return;
 ndspSetOutputMode(NDSP_OUTPUT_STEREO);
 musicData=linearAlloc(MUSIC_SAMPLES*sizeof(int16_t));
 if(!musicData){ndspExit();return;}
 for(int i=0;i<SFX_CHANNELS;i++){
  sfxData[i]=linearAlloc(MAX_SFX_SAMPLES*sizeof(int16_t));
  if(!sfxData[i]){for(int j=0;j<i;j++)linearFree(sfxData[j]);linearFree(musicData);musicData=NULL;ndspExit();return;}
 }
 makeMusic(); memset(&musicBuf,0,sizeof musicBuf);
 musicBuf.data_vaddr=musicData; musicBuf.nsamples=MUSIC_SAMPLES; musicBuf.looping=true;
 DSP_FlushDataCache(musicData,MUSIC_SAMPLES*sizeof(int16_t));
 ndspChnReset(0); ndspChnSetInterp(0,NDSP_INTERP_LINEAR); ndspChnSetRate(0,RATE); ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
 ndspSetMasterVol(0.72f); ndspChnWaveBufAdd(0,&musicBuf);
 for(int i=0;i<SFX_CHANNELS;i++){int ch=i+1;ndspChnReset(ch);ndspChnSetInterp(ch,NDSP_INTERP_LINEAR);ndspChnSetRate(ch,RATE);ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);}
 audioReady=true;
}
void audioSetEnabled(bool enabled) {
 audioEnabled=enabled;if(!audioReady)return;
 ndspChnSetPaused(0,!enabled);
 for(int i=0;i<SFX_CHANNELS;i++)ndspChnSetPaused(i+1,!enabled);
}
void audioPlaySfx(int kind) {
 if(!audioReady||!audioEnabled)return;
 SfxClip clip=getClip(kind); if(!clip.samples||!clip.count||clip.count>MAX_SFX_SAMPLES)return;
 // Reuse channels in strict round-robin order. Clear the DSP queue BEFORE
 // touching a buffer: the DSP may still own a buffer even when playback has
 // just ended, and overwriting it can cause audio corruption or a system hang.
 int slot=(int)(nextChannel%SFX_CHANNELS);
 int ch=slot+1;
 ndspChnWaveBufClear(ch);
 nextChannel=(nextChannel+1)%SFX_CHANNELS;
 for(unsigned int n=0;n<clip.count;n++) sfxData[slot][n]=(int16_t)((float)clip.samples[n]*clip.gain);
 DSP_FlushDataCache(sfxData[slot],clip.count*sizeof(int16_t));
 memset(&sfxBuf[slot],0,sizeof sfxBuf[slot]);
 sfxBuf[slot].data_vaddr=sfxData[slot];sfxBuf[slot].nsamples=clip.count;
 ndspChnSetRate(ch,RATE*clip.pitch);
 ndspChnSetPaused(ch,false);ndspChnWaveBufAdd(ch,&sfxBuf[slot]);
}
void audioFini(void) {
 if(audioReady) {
  for(int i=0;i<SFX_CHANNELS;i++) ndspChnWaveBufClear(i+1);
  ndspChnWaveBufClear(0);
  ndspExit();
 }
 if(musicData)linearFree(musicData);
 for(int i=0;i<SFX_CHANNELS;i++)if(sfxData[i])linearFree(sfxData[i]);
 musicData=NULL;for(int i=0;i<SFX_CHANNELS;i++)sfxData[i]=NULL;audioReady=false;
}
