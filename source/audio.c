#include <3ds.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "audio.h"
#include "audio_assets.h"
#include "music_assets.h"
#define RATE 22050
#define MAX_SFX_SAMPLES 65536
#define SFX_CHANNELS 3
// Fixed, immutable PCM buffers; no streaming, runtime synthesis, or buffer
// reuse across music tracks. Channels 0, 4, 5, 6, 7 and 8 are music; 1-3 remain SFX.
static const int musicChannels[MUSIC_COUNT]={0,4,5,6,7,8};
static const int16_t *const musicSources[MUSIC_COUNT]={music_menu,music_outskirts,music_pause,music_yard,music_boot,music_rush};
static const unsigned musicSamples[MUSIC_COUNT]={MUSIC_MENU_SAMPLES,MUSIC_OUTSKIRTS_SAMPLES,MUSIC_PAUSE_SAMPLES,MUSIC_YARD_SAMPLES,MUSIC_BOOT_SAMPLES,MUSIC_RUSH_SAMPLES};
static const float musicVolumes[MUSIC_COUNT]={.54f,.66f,.46f,.60f,.51f,.60f};
static int16_t *musicData[MUSIC_COUNT];
static ndspWaveBuf musicBuf[MUSIC_COUNT];
static float musicGain[MUSIC_COUNT];
static bool musicPlaying[MUSIC_COUNT];
static MusicMode musicMode=MUSIC_MENU;
// Each unique recording has one immutable DMA-safe copy, shared by
// independent channel descriptors. Pitch and gain are set on the channel.
#define SFX_CLIP_COUNT 12
typedef struct {const int16_t *source;unsigned samples;int16_t *data;} SfxCache;
static SfxCache sfxCache[SFX_CLIP_COUNT]={
    {audio_zombie_death,AUDIO_ZOMBIE_DEATH_SAMPLES,NULL},
    {audio_gunshot,AUDIO_GUNSHOT_SAMPLES,NULL},
    {audio_melee,AUDIO_MELEE_SAMPLES,NULL},
    {audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,NULL},
    {audio_zombie_alt,AUDIO_ZOMBIE_ALT_SAMPLES,NULL},
    {audio_ui_hover,AUDIO_UI_HOVER_SAMPLES,NULL},
    {audio_ui_confirm,AUDIO_UI_CONFIRM_SAMPLES,NULL},
    {audio_magic_boom,AUDIO_MAGIC_BOOM_SAMPLES,NULL},
    {audio_spore_pop,AUDIO_SPORE_POP_SAMPLES,NULL},
    {audio_wind,AUDIO_WIND_SAMPLES,NULL},
    {audio_creak,AUDIO_CREAK_SAMPLES,NULL},
    {audio_step,AUDIO_STEP_SAMPLES,NULL}
};
static ndspWaveBuf sfxBuf[SFX_CHANNELS];
static bool audioReady=false, audioEnabled=true;
static unsigned int nextChannel=0;

static void setMusicGain(int i, float gain) {
 float mix[12]={0};
 mix[0]=mix[1]=gain;
 ndspChnSetMix(musicChannels[i],mix);
 musicGain[i]=gain;
}
static void setMusicPlaying(int i,bool playing) {
 if(musicPlaying[i]==playing)return;
 ndspChnSetPaused(musicChannels[i],!playing);
 musicPlaying[i]=playing;
}
void audioSetMusic(MusicMode mode) {
 if((unsigned)mode>=MUSIC_COUNT)return;
 musicMode=mode;
}
void audioUpdateMusic(float dt) {
 if(!audioReady||!audioEnabled)return;
 int desired=musicMode;
 if(!musicData[desired]) {
  desired=-1;
  if(musicMode!=MUSIC_BOOT)for(int i=0;i<MUSIC_BOOT;i++)if(musicData[i]){desired=i;break;}
 }
 // Fade all active voices over roughly 0.7 seconds; paused loops resume
 // at the exact position where they were left. No requeueing or allocation.
 float step=dt/.72f;
 for(int i=0;i<MUSIC_COUNT;i++){
  if(!musicData[i])continue;
  float goal=i==desired?musicVolumes[i]:0.0f;
  float old=musicGain[i],next=old;
  float delta=(i==MUSIC_BOOT&&desired!=MUSIC_BOOT?dt/.18f:step)*musicVolumes[i];
  if(old<goal)next=fminf(goal,old+delta);
  if(old>goal)next=fmaxf(goal,old-delta);
  if(i==desired||next>0.0f)setMusicPlaying(i,true);
  if(next!=old)setMusicGain(i,next);
  if(i!=desired&&next<=0.0f)setMusicPlaying(i,false);
 }
}
typedef struct { const int16_t *samples; unsigned int count; float pitch,gain; } SfxClip;
static SfxClip getClip(int kind) {
 switch(kind) {
  case SFX_WIND:return (SfxClip){audio_wind,AUDIO_WIND_SAMPLES,1.f,.19f};
  case SFX_CREAK:return (SfxClip){audio_creak,AUDIO_CREAK_SAMPLES,1.f,.20f};
  case SFX_STEP:return (SfxClip){audio_step,AUDIO_STEP_SAMPLES,1.f,.13f};
  case SFX_SPORE_POP: return (SfxClip){audio_spore_pop,AUDIO_SPORE_POP_SAMPLES,1.0f,0.70f};
  case SFX_MAGIC_BOOM: return (SfxClip){audio_magic_boom,AUDIO_MAGIC_BOOM_SAMPLES,1.0f,0.80f};
  case SFX_SHOOT: return (SfxClip){audio_gunshot,AUDIO_GUNSHOT_SAMPLES,1.0f,0.52f};
  case SFX_MENU: return (SfxClip){audio_ui_hover,AUDIO_UI_HOVER_SAMPLES,1.0f,0.65f};
  case SFX_MENU_CONFIRM: case SFX_LEVEL: return (SfxClip){audio_ui_confirm,AUDIO_UI_CONFIRM_SAMPLES,1.0f,0.62f};
  case SFX_KILL: return (SfxClip){audio_zombie_death,AUDIO_ZOMBIE_DEATH_SAMPLES,1.0f,0.62f};
  case SFX_MELEE: return (SfxClip){audio_melee,AUDIO_MELEE_SAMPLES,1.0f,0.58f};
  case SFX_HURT: return (SfxClip){audio_zombie_alt,AUDIO_ZOMBIE_ALT_SAMPLES,1.0f,0.58f};
  case SFX_ZOMBIE_RUNNER: return (SfxClip){audio_zombie_alt,AUDIO_ZOMBIE_ALT_SAMPLES,1.18f,0.52f};
  case SFX_ZOMBIE_TANK: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,0.78f,0.62f};
  case SFX_ZOMBIE_SPITTER: return (SfxClip){audio_zombie_alt,AUDIO_ZOMBIE_ALT_SAMPLES,0.92f,0.55f};
  case SFX_ZOMBIE_BRUTE: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,0.68f,0.62f};
  case SFX_ZOMBIE_NORMAL: default: return (SfxClip){audio_zombie_groan,AUDIO_ZOMBIE_GROAN_SAMPLES,1.0f,0.58f};
 }
}
void audioInit(void) {
 if(R_FAILED(ndspInit()))return;
 ndspSetOutputMode(NDSP_OUTPUT_STEREO);
 // Sound effects are the priority; a failed music allocation never disables them.
 for(int i=0;i<SFX_CLIP_COUNT;i++){
  SfxCache *c=&sfxCache[i];if(!c->samples||c->samples>MAX_SFX_SAMPLES)continue;
  unsigned bytes=c->samples*sizeof(int16_t);
  c->data=linearAlloc(bytes);if(!c->data)continue;
  memcpy(c->data,c->source,bytes);DSP_FlushDataCache(c->data,bytes);
 }
 for(int i=0;i<SFX_CHANNELS;i++){
  int ch=i+1;ndspChnReset(ch);ndspChnSetInterp(ch,NDSP_INTERP_LINEAR);ndspChnSetRate(ch,RATE);ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);
 }
 ndspSetMasterVol(0.58f);
 for(int i=0;i<MUSIC_COUNT;i++){
  unsigned bytes=musicSamples[i]*sizeof(int16_t);
  musicData[i]=linearAlloc(bytes);
  if(!musicData[i])continue;
  memcpy(musicData[i],musicSources[i],bytes);
  DSP_FlushDataCache(musicData[i],bytes);
  memset(&musicBuf[i],0,sizeof musicBuf[i]);
  musicBuf[i].data_vaddr=musicData[i];
  musicBuf[i].nsamples=musicSamples[i];musicBuf[i].looping=(i!=MUSIC_BOOT);
  int ch=musicChannels[i];
  ndspChnReset(ch);ndspChnSetInterp(ch,NDSP_INTERP_LINEAR);ndspChnSetRate(ch,MUSIC_RATE);ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);
  musicPlaying[i]=false;setMusicGain(i,0);
  ndspChnSetPaused(ch,true);
  ndspChnWaveBufAdd(ch,&musicBuf[i]);
 }
 musicMode=MUSIC_MENU;
 audioReady=true;
}
void audioSetEnabled(bool enabled) {
 audioEnabled=enabled;if(!audioReady)return;
 for(int i=0;i<MUSIC_COUNT;i++)if(musicData[i])
  setMusicPlaying(i,enabled&&(musicGain[i]>0.0f||i==(int)musicMode));
 for(int i=0;i<SFX_CHANNELS;i++)ndspChnSetPaused(i+1,!enabled);
}
void audioPlaySfx(int kind) {
 if(!audioReady||!audioEnabled)return;
 SfxClip clip=getClip(kind); if(!clip.samples||!clip.count||clip.count>MAX_SFX_SAMPLES)return;
 int16_t *data=NULL;
 for(int i=0;i<SFX_CLIP_COUNT;i++)if(sfxCache[i].source==clip.samples){data=sfxCache[i].data;break;}
 if(!data)return;
 int slot=(int)(nextChannel%SFX_CHANNELS),ch=slot+1;
 ndspChnWaveBufClear(ch);
 nextChannel=(nextChannel+1)%SFX_CHANNELS;
 memset(&sfxBuf[slot],0,sizeof sfxBuf[slot]);
 sfxBuf[slot].data_vaddr=data;sfxBuf[slot].nsamples=clip.count;
 float mix[12]={0};mix[0]=mix[1]=clip.gain;
 ndspChnSetMix(ch,mix);
 ndspChnSetRate(ch,RATE*clip.pitch);
 ndspChnSetPaused(ch,false);ndspChnWaveBufAdd(ch,&sfxBuf[slot]);
}
void audioFini(void) {
 if(audioReady) {
  for(int i=0;i<SFX_CHANNELS;i++)ndspChnWaveBufClear(i+1);
  for(int i=0;i<MUSIC_COUNT;i++)if(musicData[i])ndspChnWaveBufClear(musicChannels[i]);
  ndspExit();
 }
 for(int i=0;i<MUSIC_COUNT;i++){
  if(musicData[i])linearFree(musicData[i]);
  musicData[i]=NULL;musicGain[i]=0;musicPlaying[i]=false;
 }
 for(int i=0;i<SFX_CLIP_COUNT;i++){if(sfxCache[i].data)linearFree(sfxCache[i].data);sfxCache[i].data=NULL;}
 nextChannel=0;
 audioReady=false;
}

