#pragma once
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef struct {int16_t dx,dy;} circlePosition;
typedef struct {uint16_t px,py;} touchPosition;
enum {KEY_A=1u<<0,KEY_B=1u<<1,KEY_X=1u<<2,KEY_Y=1u<<3,KEY_DUP=1u<<4,KEY_DDOWN=1u<<5,KEY_DLEFT=1u<<6,KEY_DRIGHT=1u<<7,KEY_L=1u<<8,KEY_R=1u<<9,KEY_ZL=1u<<10,KEY_ZR=1u<<11,KEY_START=1u<<12,KEY_SELECT=1u<<13,KEY_TOUCH=1u<<14};
enum {GFX_TOP,GFX_BOTTOM,GFX_LEFT,GFX_RIGHT};
#define R_SUCCEEDED(x) ((x)>=0)
#define R_FAILED(x) ((x)<0)
void gfxInitDefault(void);void gfxExit(void);void gfxSet3D(bool b);
static inline int APT_CheckNew3DS(bool *isNew){*isNew=true;return 0;}
bool aptMainLoop(void);void hidScanInput(void);u32 hidKeysDown(void);u32 hidKeysHeld(void);
void hidCircleRead(circlePosition *p);void hidCstickRead(circlePosition *p);void hidTouchRead(touchPosition *p);
static inline int irrstInit(void){return 0;}static inline void irrstExit(void){}static inline void irrstScanInput(void){}
static inline float osGet3DSliderState(void){return 0;}
u64 osGetTime(void);u64 svcGetSystemTick(void);
static inline void *linearAlloc(size_t n){return malloc(n);}static inline void linearFree(void *p){free(p);}
typedef struct {int max;char initial[64];} SwkbdState;
typedef int SwkbdButton;
enum {SWKBD_TYPE_NORMAL,SWKBD_NOTEMPTY_NOTBLANK,SWKBD_BUTTON_CONFIRM};
void swkbdInit(SwkbdState *s,int type,int buttons,int max);void swkbdSetInitialText(SwkbdState *s,const char *text);
static inline void swkbdSetHintText(SwkbdState *s,const char *t){(void)s;(void)t;}
static inline void swkbdSetValidation(SwkbdState *s,int a,int b,int c){(void)s;(void)a;(void)b;(void)c;}
SwkbdButton swkbdInputText(SwkbdState *s,char *out,size_t size);
typedef struct {const void *data_vaddr; unsigned nsamples;bool looping;} ndspWaveBuf;
enum {NDSP_OUTPUT_STEREO,NDSP_INTERP_LINEAR,NDSP_FORMAT_MONO_PCM16};
int ndspInit(void);void ndspExit(void);void ndspChnReset(int i);void ndspChnSetRate(int i,float n);void ndspChnSetMix(int i,float *p);void ndspSetMasterVol(float v);void ndspChnSetPaused(int i,bool p);void ndspChnWaveBufAdd(int i,ndspWaveBuf *b);void ndspChnWaveBufClear(int i);
static inline void ndspSetOutputMode(int m){(void)m;}static inline void ndspChnSetInterp(int i,int m){(void)i;(void)m;}static inline void ndspChnSetFormat(int i,int m){(void)i;(void)m;}static inline void DSP_FlushDataCache(void *p,size_t n){(void)p;(void)n;}
const char *pcSavePath(const char *name);
void pcSetPlaying(bool p);
bool pcFirePressed(void);
bool pcAim(float playerX,float playerY,float *ax,float *ay,bool *fire);
bool pcPressed(SDL_Scancode key);
bool pcFullScreen(void);void pcToggleFullscreen(void);
bool pcSmokeRequested(void);
void pcSetSmokeMode(bool b);void pcSetSceneLabel(const char *label);
int pcRenderErrors(void);
int pcFrameDrawCount(void);
