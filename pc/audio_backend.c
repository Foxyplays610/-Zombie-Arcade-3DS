#include "3ds.h"
#include <math.h>
#include <string.h>
typedef struct {const int16_t *data; unsigned count;double pos;float rate,gain;bool loop,paused;} Channel;
static Channel channels[8];
static SDL_AudioDeviceID dev;
static float master=0.58f;
static void lock(void){if(dev)SDL_LockAudioDevice(dev);}
static void unlock(void){if(dev)SDL_UnlockAudioDevice(dev);}
static void mix(void *unused,Uint8 *stream,int len){
    (void)unused;int16_t *out=(int16_t*)stream;
    for(int i=0;i<len/4;i++){
        float sum=0;
        for(int j=0;j<8;j++){Channel *c=&channels[j];if(c->paused||!c->data||!c->count)continue;
            unsigned k=(unsigned)c->pos;
            if(k>=c->count){if(!c->loop){c->data=NULL;continue;}c->pos=fmod(c->pos,c->count);k=(unsigned)c->pos;}
            unsigned next=k+1<c->count?k+1:c->loop?0:k;
            float f=(float)(c->pos-k);sum+=(c->data[k]*(1-f)+c->data[next]*f)*c->gain;
            c->pos+=c->rate/48000.0;
        }
        sum=fminf(32767,fmaxf(-32768,sum*master));
        out[i*2]=out[i*2+1]=(int16_t)sum;
    }
}
int ndspInit(void){
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)<0)return -1;
    SDL_AudioSpec want={0};want.freq=48000;want.channels=2;want.format=AUDIO_S16SYS;want.samples=1024;want.callback=mix;
    dev=SDL_OpenAudioDevice(NULL,0,&want,NULL,0);
    if(!dev){SDL_Log("Audio unavailable: %s",SDL_GetError());return -1;}
    memset(channels,0,sizeof channels);SDL_PauseAudioDevice(dev,0);return 0;
}
void ndspExit(void){if(dev){SDL_CloseAudioDevice(dev);dev=0;}SDL_QuitSubSystem(SDL_INIT_AUDIO);}
void ndspChnReset(int i){lock();channels[i]=(Channel){.rate=22050,.gain=1};unlock();}
void ndspChnSetRate(int i,float n){lock();channels[i].rate=n;unlock();}
void ndspChnSetMix(int i,float *p){lock();channels[i].gain=p[0];unlock();}
void ndspSetMasterVol(float v){lock();master=v;unlock();}
void ndspChnSetPaused(int i,bool p){lock();channels[i].paused=p;unlock();}
void ndspChnWaveBufAdd(int i,ndspWaveBuf *b){lock();channels[i].data=b->data_vaddr;channels[i].count=b->nsamples;channels[i].pos=0;channels[i].loop=b->looping;unlock();}
void ndspChnWaveBufClear(int i){lock();channels[i].data=NULL;channels[i].count=0;channels[i].pos=0;unlock();}

