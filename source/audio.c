#include <3ds.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "audio.h"
#define RATE 22050
#define MUSIC_SAMPLES (RATE * 12)
#define SFX_SAMPLES 8192
static int16_t *musicData, *sfxData;
static ndspWaveBuf musicBuf, sfxBuf;
static bool audioReady = false, audioEnabled = true;

static float noiseAt(int i, unsigned int salt) {
    unsigned int x = (unsigned int)i * 1664525u + salt * 1013904223u + 12345u;
    x ^= x >> 16; x *= 2246822519u; x ^= x >> 13;
    return ((x & 65535u) / 32767.5f) - 1.0f;
}
static void makeMusic(void) {
    for (int i = 0; i < MUSIC_SAMPLES; i++) {
        float t = (float)i / RATE;
        int beat = (int)(t * 2.0f);
        float f = (beat % 8 == 0 || beat % 8 == 4) ? 110.0f : 82.41f;
        float v = (sinf(6.2831853f * f * t) * 0.10f + sinf(3.14159265f * f * t) * 0.12f) *
                  (((int)(t * 4.0f) % 4 == 0) ? 1.0f : 0.55f);
        musicData[i] = (int16_t)(v * 32767.0f);
    }
}
static void makeSfx(int kind) {
    float duration = 0.22f, base = 120.0f;
    unsigned int salt = (unsigned int)kind + 17u;
    if (kind == SFX_ZOMBIE_NORMAL) { duration=0.34f; base=92.0f; }
    if (kind == SFX_ZOMBIE_RUNNER) { duration=0.24f; base=165.0f; }
    if (kind == SFX_ZOMBIE_TANK) { duration=0.42f; base=58.0f; }
    if (kind == SFX_ZOMBIE_SPITTER) { duration=0.30f; base=125.0f; }
    if (kind == SFX_ZOMBIE_BRUTE) { duration=0.48f; base=43.0f; }
    for (int i = 0; i < SFX_SAMPLES; i++) {
        float t=(float)i/RATE, env=t<duration?(1.0f-t/duration):0.0f, v=0.0f;
        if (kind == SFX_SHOOT) {
            float crack=expf(-t*75.0f)*noiseAt(i,salt)*0.72f;
            float boom=sinf(6.2831853f*(105.0f-48.0f*t)*t)*expf(-t*19.0f)*0.65f;
            float snap=sinf(6.2831853f*(920.0f-2100.0f*t)*t)*expf(-t*48.0f)*0.25f;
            v=crack+boom+snap;
        } else if (kind>=SFX_ZOMBIE_NORMAL && kind<=SFX_ZOMBIE_BRUTE) {
            float wobble=1.0f+0.10f*sinf(6.2831853f*(kind==SFX_ZOMBIE_RUNNER?13.0f:5.0f)*t);
            float pitch=base*(1.0f-0.38f*t/duration);
            float voice=sinf(6.2831853f*pitch*wobble*t)*0.55f+sinf(6.2831853f*pitch*2.03f*t)*0.20f;
            float rasp=noiseAt(i,salt)*(kind==SFX_ZOMBIE_TANK||kind==SFX_ZOMBIE_BRUTE?0.38f:0.25f);
            v=(voice+rasp)*env*fminf(1.0f,t/0.025f);
            if(kind==SFX_ZOMBIE_SPITTER)v+=sinf(6.2831853f*520.0f*t)*expf(-t*13.0f)*0.14f;
        } else {
            float freq=kind==SFX_MELEE?190.0f:kind==SFX_HURT?120.0f:kind==SFX_LEVEL?660.0f:kind==SFX_MENU?520.0f:440.0f;
            float tone=sinf(6.2831853f*freq*t);
            float transient=kind==SFX_MELEE?noiseAt(i,salt)*expf(-t*35.0f)*0.32f:0.0f;
            v=(tone*0.42f+transient)*env;
        }
        if(t>=duration)v=0.0f;
        if(v>0.95f)v=0.95f;if(v< -0.95f)v=-0.95f;
        sfxData[i]=(int16_t)(v*24500.0f);
    }
}
void audioInit(void) {
    if(R_FAILED(ndspInit()))return;
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    musicData=linearAlloc(MUSIC_SAMPLES*sizeof(int16_t));sfxData=linearAlloc(SFX_SAMPLES*sizeof(int16_t));
    if(!musicData||!sfxData)return;
    makeMusic();memset(&musicBuf,0,sizeof musicBuf);
    musicBuf.data_vaddr=musicData;musicBuf.nsamples=MUSIC_SAMPLES;musicBuf.looping=true;
    DSP_FlushDataCache(musicData,MUSIC_SAMPLES*sizeof(int16_t));
    ndspChnReset(0);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);ndspChnSetRate(0,RATE);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
    ndspSetMasterVol(0.75f);ndspChnWaveBufAdd(0,&musicBuf);
    ndspChnReset(1);ndspChnSetInterp(1,NDSP_INTERP_LINEAR);ndspChnSetRate(1,RATE);ndspChnSetFormat(1,NDSP_FORMAT_MONO_PCM16);
    audioReady=true;
}
void audioSetEnabled(bool enabled) {
    audioEnabled=enabled;if(!audioReady)return;ndspChnSetPaused(0,!enabled);if(!enabled)ndspChnSetPaused(1,true);
}
void audioPlaySfx(int kind) {
    if(!audioReady||!audioEnabled||!sfxData||ndspChnIsPlaying(1))return;
    makeSfx(kind);DSP_FlushDataCache(sfxData,SFX_SAMPLES*sizeof(int16_t));memset(&sfxBuf,0,sizeof sfxBuf);
    sfxBuf.data_vaddr=sfxData;sfxBuf.nsamples=SFX_SAMPLES;ndspChnSetPaused(1,false);ndspChnWaveBufAdd(1,&sfxBuf);
}
void audioFini(void) {
    if(audioReady)ndspExit();if(musicData)linearFree(musicData);if(sfxData)linearFree(sfxData);
    musicData=sfxData=NULL;audioReady=false;
}
