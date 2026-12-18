#pragma once
#include "3ds.h"
enum {GPU_NEAREST,GPU_LINEAR,GPU_CLAMP_TO_EDGE,GPU_RGBA8};
#define C3D_DEFAULT_CMDBUF_SIZE 0
#define C3D_FRAME_SYNCDRAW 0
#define C2D_WithColor 1
typedef struct {SDL_Texture *handle;void *data;int width,height;} C3D_Tex;
typedef struct {int width,height;float left,top,right,bottom;} Tex3DS_SubTexture;
typedef Tex3DS_SubTexture *Tex3DS_Texture;
typedef struct {C3D_Tex *tex;const Tex3DS_SubTexture *subtex;} C2D_Image;
typedef struct {u32 color;float blend;bool alphaOnly;} C2D_ImageTint;
typedef struct {struct {float x,y,w,h;} pos;struct {float x,y;} center;float depth,angle;} C2D_DrawParams;
typedef struct {float x,y;} C3D_Mtx;
typedef struct {SDL_Texture *handle;int width,height;} C3D_RenderTarget;
typedef void *C2D_TextBuf;typedef struct {const char *s;} C2D_Text;
static inline u32 C2D_Color32(int r,int g,int b,int a){return ((u32)(r&255))|((u32)(g&255)<<8)|((u32)(b&255)<<16)|((u32)(a&255)<<24);}
bool C3D_Init(int n);void C3D_Fini(void);bool C2D_Init(int n);void C2D_Prepare(void);void C2D_Fini(void);
bool C3D_TexInit(C3D_Tex *t,int w,int h,int format);void C3D_TexDelete(C3D_Tex *t);void C3D_TexFlush(C3D_Tex *t);void C3D_TexSetFilter(C3D_Tex *t,int a,int b);
static inline void C3D_TexSetWrap(C3D_Tex *t,int a,int b){(void)t;(void)a;(void)b;}
Tex3DS_Texture Tex3DS_TextureImport(const void *data,size_t n,C3D_Tex *t,void *cube,bool vram);
const Tex3DS_SubTexture *Tex3DS_GetSubTexture(Tex3DS_Texture t,int index);void Tex3DS_TextureFree(Tex3DS_Texture t);
C3D_RenderTarget *C2D_CreateScreenTarget(int screen,int eye);
void C2D_TargetClear(C3D_RenderTarget *target,u32 color);void C2D_SceneBegin(C3D_RenderTarget *t);void C3D_FrameBegin(int flags);void C3D_FrameEnd(int flags);
void C2D_ViewSave(C3D_Mtx *m);void C2D_ViewRestore(C3D_Mtx *m);void C2D_ViewTranslate(float x,float y);
static inline void C2D_AlphaImageTint(C2D_ImageTint *t,float a){*t=(C2D_ImageTint){C2D_Color32(255,255,255,(int)(255*a)),0,true};}
static inline void C2D_PlainImageTint(C2D_ImageTint *t,u32 c,float f){*t=(C2D_ImageTint){c,f,false};}
bool C2D_DrawRectSolid(float x,float y,float z,float w,float h,u32 c);
bool C2D_DrawRectangle(float x,float y,float z,float w,float h,u32 a,u32 b,u32 c,u32 d);
bool C2D_DrawCircleSolid(float x,float y,float z,float r,u32 c);
bool C2D_DrawEllipseSolid(float x,float y,float z,float w,float h,u32 c);
bool C2D_DrawTriangle(float x,float y,u32 c,float x2,float y2,u32 c2,float x3,float y3,u32 c3,float z);
bool C2D_DrawLine(float x,float y,u32 c,float x2,float y2,u32 c2,float w,float z);
bool C2D_DrawImage(C2D_Image im,const C2D_DrawParams *p,const C2D_ImageTint *t);
bool C2D_DrawImageAt(C2D_Image im,float x,float y,float z,const C2D_ImageTint *t,float sx,float sy);
static inline C2D_TextBuf C2D_TextBufNew(int n){(void)n;return (void*)1;}
static inline void C2D_TextBufClear(C2D_TextBuf b){(void)b;}static inline void C2D_TextBufDelete(C2D_TextBuf b){(void)b;}
static inline void C2D_TextParse(C2D_Text *t,C2D_TextBuf b,const char *s){(void)b;t->s=s;}static inline void C2D_TextOptimize(C2D_Text *t){(void)t;}
void C2D_DrawText(C2D_Text *t,int flags,float x,float y,float depth,float sx,float sy,u32 color);
