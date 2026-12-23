#include "citro2d.h"
#include "pixel_font_texture.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define DESK_W 1120
#define DESK_H 520
#define GAME_X 12
#define GAME_Y 22
#define GAME_W 760
#define GAME_H 456
#define HUD_X 788
#define HUD_Y 22
#define CMD_CAP 32768
static SDL_Window *window;
static SDL_Renderer *renderer;
static C3D_RenderTarget screens[2],*scene;
static SDL_Texture *font;
static char *basePath,*savePath;
static bool running=true,playing=false,full=false,smoke=false;
static float viewX,viewY,mouseX,mouseY;
static bool mouseInGame,mouseInHud,leftMouse,rightMouse;
static u32 held,down,previous;
static Uint8 keyDown[SDL_NUM_SCANCODES];
static touchPosition touch;
static uint64_t nextFrame;
static int errors,frameDrawCount;
static const char *sceneLabel="ZOMBIE ARCADE";
static SDL_Color rgba(u32 c){return (SDL_Color){c&255,(c>>8)&255,(c>>16)&255,c>>24};}
static void color(u32 c){SDL_Color a=rgba(c);SDL_SetRenderDrawColor(renderer,a.r,a.g,a.b,a.a);}
static void checked(int n){if(n<0){if(errors<5)SDL_Log("Render error: %s",SDL_GetError());errors++;}}
static bool filePath(char *out,size_t n,const char *file){return snprintf(out,n,"%s%s",basePath?basePath:"",file)>0;}
static void die(const char *m){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Zombie Arcade",m,window);fprintf(stderr,"%s: %s\n",m,SDL_GetError());exit(1);}
void gfxInitDefault(void){
    smoke=getenv("ZA_PC_SMOKE")!=NULL;
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER|SDL_INIT_EVENTS)<0)die("Could not initialize SDL");
    window=SDL_CreateWindow("Zombie Arcade | PC Edition",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1344,624,SDL_WINDOW_RESIZABLE|(smoke?SDL_WINDOW_HIDDEN:0));
    if(!window)die("Could not create game window");
    SDL_SetWindowMinimumSize(window,720,336);
    renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_TARGETTEXTURE);
    if(!renderer)renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE|SDL_RENDERER_TARGETTEXTURE);
    if(!renderer)die("Could not create renderer");
    SDL_RenderSetLogicalSize(renderer,DESK_W,DESK_H);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    basePath=SDL_GetBasePath();savePath=SDL_GetPrefPath("Foxyplays610","Zombie Arcade");
    if(!savePath)die("Could not create save directory");
    char path[2048];filePath(path,sizeof path,"assets/icon.bmp");
    SDL_Surface *icon=SDL_LoadBMP(path);if(icon){SDL_SetWindowIcon(window,icon);SDL_FreeSurface(icon);}
}
void gfxExit(void){for(int i=0;i<2;i++)if(screens[i].handle)SDL_DestroyTexture(screens[i].handle);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_free(basePath);SDL_free(savePath);SDL_Quit();}
void gfxSet3D(bool b){(void)b;}
bool aptMainLoop(void){return running;}
u64 osGetTime(void){return SDL_GetTicks64();}
u64 svcGetSystemTick(void){return SDL_GetPerformanceCounter();}
const char *pcSavePath(const char *name){static char path[2048];snprintf(path,sizeof path,"%s%s",savePath?savePath:"",name);return path;}
void pcSetPlaying(bool p){playing=p;}
bool pcPressed(SDL_Scancode key){return keyDown[key]!=0;}
bool pcFullScreen(void){return full;}
void pcToggleFullscreen(void){bool target=!full;if(SDL_SetWindowFullscreen(window,target?SDL_WINDOW_FULLSCREEN_DESKTOP:0)==0)full=target;}
bool pcSmokeRequested(void){return smoke;}
void pcSetSmokeMode(bool b){smoke=b;}
void pcSetSceneLabel(const char *s){sceneLabel=s;}
int pcRenderErrors(void){return errors;}
int pcFrameDrawCount(void){return frameDrawCount;}
static void mouseLogical(int x,int y){SDL_RenderWindowToLogical(renderer,x,y,&mouseX,&mouseY);mouseInGame=mouseX>=GAME_X&&mouseX<GAME_X+GAME_W&&mouseY>=GAME_Y&&mouseY<GAME_Y+GAME_H;mouseInHud=mouseX>=HUD_X&&mouseX<HUD_X+320&&mouseY>=HUD_Y&&mouseY<HUD_Y+240;}
static bool gameFireClick=false;
bool pcFirePressed(void){return gameFireClick;}
void hidScanInput(void){
    SDL_Event ev;bool click=false;
    memset(keyDown,0,sizeof keyDown);
    while(SDL_PollEvent(&ev)){if(ev.type==SDL_QUIT)running=false;else if(ev.type==SDL_KEYDOWN&&!ev.key.repeat){keyDown[ev.key.keysym.scancode]=1;}else if(ev.type==SDL_MOUSEBUTTONDOWN&&ev.button.button==SDL_BUTTON_LEFT)click=true;}
    if(pcPressed(SDL_SCANCODE_F11))pcToggleFullscreen();
    const Uint8 *k=SDL_GetKeyboardState(NULL);int mx,my;Uint32 buttons=SDL_GetMouseState(&mx,&my);
    mouseLogical(mx,my);gameFireClick=click&&mouseInGame&&playing;leftMouse=(buttons&SDL_BUTTON_LMASK)&&mouseInGame;rightMouse=(buttons&SDL_BUTTON_RMASK)&&mouseInGame;
    #define K(s) k[SDL_SCANCODE_##s]
    held=0;
    if(K(ESCAPE))held|=KEY_START;
    if(playing){
        if(K(E))held|=KEY_DUP;if(K(R))held|=KEY_DDOWN;if(K(Q))held|=KEY_DLEFT;if(K(F))held|=KEY_DRIGHT;
        if(K(SPACE)||rightMouse)held|=KEY_L;
    }else{
        if(K(UP)||K(W))held|=KEY_DUP;if(K(DOWN)||K(S))held|=KEY_DDOWN;
        if(K(LEFT)||K(A))held|=KEY_DLEFT;if(K(RIGHT)||K(D))held|=KEY_DRIGHT;
        if(K(RETURN)||K(KP_ENTER)||K(SPACE))held|=KEY_A;if(K(BACKSPACE))held|=KEY_B;
        if(K(PAGEUP))held|=KEY_L;if(K(PAGEDOWN))held|=KEY_R;if(K(HOME))held|=KEY_X;if(K(END))held|=KEY_Y;
    }
    down=held&~previous;previous=held;
    // Keep very quick menu/action taps even if released between video frames.
    if(pcPressed(SDL_SCANCODE_ESCAPE))down|=KEY_START;
    if(playing){if(pcPressed(SDL_SCANCODE_E))down|=KEY_DUP;if(pcPressed(SDL_SCANCODE_R))down|=KEY_DDOWN;if(pcPressed(SDL_SCANCODE_Q))down|=KEY_DLEFT;if(pcPressed(SDL_SCANCODE_F))down|=KEY_DRIGHT;}
    else{if(pcPressed(SDL_SCANCODE_RETURN)||pcPressed(SDL_SCANCODE_SPACE))down|=KEY_A;if(pcPressed(SDL_SCANCODE_UP)||pcPressed(SDL_SCANCODE_W))down|=KEY_DUP;if(pcPressed(SDL_SCANCODE_DOWN)||pcPressed(SDL_SCANCODE_S))down|=KEY_DDOWN;if(pcPressed(SDL_SCANCODE_LEFT)||pcPressed(SDL_SCANCODE_A))down|=KEY_DLEFT;if(pcPressed(SDL_SCANCODE_RIGHT)||pcPressed(SDL_SCANCODE_D))down|=KEY_DRIGHT;}
    if(click&&mouseInHud){touch.px=(u16)(mouseX-HUD_X);touch.py=(u16)(mouseY-HUD_Y);down|=KEY_TOUCH;}
    #undef K
}
u32 hidKeysDown(void){return down;}u32 hidKeysHeld(void){return held;}
void hidTouchRead(touchPosition *p){*p=touch;}
void hidCircleRead(circlePosition *p){const Uint8 *k=SDL_GetKeyboardState(NULL);p->dx=156*((k[SDL_SCANCODE_D]!=0)-(k[SDL_SCANCODE_A]!=0));p->dy=156*((k[SDL_SCANCODE_W]!=0)-(k[SDL_SCANCODE_S]!=0));}
void hidCstickRead(circlePosition *p){*p=(circlePosition){0,0};}
bool pcAim(float px,float py,float *ax,float *ay,bool *fire){
    *fire=leftMouse||gameFireClick;
    if(!mouseInGame||!playing)return false;
    *ax=(mouseX-GAME_X)*400/GAME_W-px;*ay=(mouseY-GAME_Y)*240/GAME_H-py;
    return *ax**ax+*ay**ay>1;
}
bool C3D_Init(int n){(void)n;return true;}void C3D_Fini(void){}bool C2D_Init(int n){(void)n;return true;}void C2D_Prepare(void){}void C2D_Fini(void){}
bool C3D_TexInit(C3D_Tex *t,int w,int h,int format){
    (void)format;memset(t,0,sizeof *t);t->width=w;t->height=h;t->data=calloc((size_t)w*h,4);
    t->handle=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,w,h);
    if(!t->handle||!t->data){C3D_TexDelete(t);return false;}SDL_SetTextureBlendMode(t->handle,SDL_BLENDMODE_BLEND);return true;
}
void C3D_TexDelete(C3D_Tex *t){if(t->handle)SDL_DestroyTexture(t->handle);free(t->data);memset(t,0,sizeof *t);}
void C3D_TexSetFilter(C3D_Tex *t,int a,int b){(void)b;if(t->handle)SDL_SetTextureScaleMode(t->handle,a==GPU_LINEAR?SDL_ScaleModeLinear:SDL_ScaleModeNearest);}
void C3D_TexFlush(C3D_Tex *t){
    // Original runtime texture writers use Nintendo's Morton-order layout and
    // 0xRRGGBBAA words. Convert only these small dynamic masks, not sprite atlases.
    if(!t->data||!t->handle)return;void *pixels;int pitch;
    if(SDL_LockTexture(t->handle,NULL,&pixels,&pitch)<0){errors++;return;}
    for(unsigned y=0;y<(unsigned)t->height;y++)for(unsigned x=0;x<(unsigned)t->width;x++){
        unsigned block=((y>>3)*(t->width>>3)+(x>>3))*64;
        unsigned z=(x&1)|((y&1)<<1)|((x&2)<<1)|((y&2)<<2)|((x&4)<<2)|((y&4)<<3);
        u32 c=((u32*)t->data)[block+z];Uint8 *p=(Uint8*)pixels+y*pitch+x*4;
        p[0]=c>>24;p[1]=c>>16;p[2]=c>>8;p[3]=c;
    }
    SDL_UnlockTexture(t->handle);
}
Tex3DS_Texture Tex3DS_TextureImport(const void *data,size_t n,C3D_Tex *t,void *cube,bool vram){
    (void)cube;(void)vram;if(!n)return NULL;
    char path[2048];filePath(path,sizeof path,(const char*)data);FILE *f=fopen(path,"rb");if(!f){SDL_Log("Missing atlas %s",path);return NULL;}
    u32 dims[2];if(fread(dims,4,2,f)!=2||dims[0]<1||dims[1]<1||dims[0]>2048||dims[1]>2048){fclose(f);return NULL;}
    size_t bytes=(size_t)dims[0]*dims[1]*4;unsigned char *p=malloc(bytes);if(!p){fclose(f);return NULL;}
    bool ok=fread(p,1,bytes,f)==bytes;fclose(f);if(!ok){free(p);return NULL;}
    memset(t,0,sizeof *t);t->width=dims[0];t->height=dims[1];
    t->handle=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,t->width,t->height);
    if(!t->handle||SDL_UpdateTexture(t->handle,NULL,p,t->width*4)<0){free(p);C3D_TexDelete(t);return NULL;}
    free(p);SDL_SetTextureBlendMode(t->handle,SDL_BLENDMODE_BLEND);
    if(strstr((const char*)data,"pixel_font"))font=t->handle;
    Tex3DS_SubTexture *sub=malloc(sizeof *sub);if(!sub){C3D_TexDelete(t);return NULL;}
    *sub=(Tex3DS_SubTexture){.width=t->width,.height=t->height,.left=0,.top=1,.right=1,.bottom=0};return sub;
}
const Tex3DS_SubTexture *Tex3DS_GetSubTexture(Tex3DS_Texture t,int i){return i==0?t:NULL;}void Tex3DS_TextureFree(Tex3DS_Texture t){free(t);}
typedef enum {RECT,GRAD,TRI,LINE,ELLIPSE,IMG} Kind;
typedef struct {Kind kind;float z;unsigned ord;float x,y,w,h,x2,y2,angle,cx,cy;u32 c[4];SDL_Texture *tex;SDL_Rect src;} Cmd;
static Cmd commands[CMD_CAP];static unsigned count;
static Cmd *add(Kind kind,float z){if(count==CMD_CAP){errors++;return NULL;}Cmd *c=commands+count;*c=(Cmd){.kind=kind,.z=z,.ord=count};count++;frameDrawCount++;return c;}
static int compare(const void *a,const void *b){const Cmd *x=a,*y=b;return x->z<y->z?-1:x->z>y->z?1:x->ord<y->ord?-1:x->ord>y->ord;}
static SDL_Vertex vert(float x,float y,u32 c){return (SDL_Vertex){{x,y},rgba(c),{0,0}};}
static void geometry(SDL_Vertex *v,int n,int *idx,int ni){checked(SDL_RenderGeometry(renderer,NULL,v,n,idx,ni));}
static void flush(void){
    if(!scene||!count)return;
    SDL_SetRenderTarget(renderer,scene->handle);SDL_RenderSetLogicalSize(renderer,scene->width,scene->height);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    qsort(commands,count,sizeof *commands,compare);
    for(unsigned i=0;i<count;i++){
        Cmd *c=&commands[i];SDL_FRect r={c->x,c->y,c->w,c->h};
        switch(c->kind){
        case RECT:color(c->c[0]);checked(SDL_RenderFillRectF(renderer,&r));break;
        case GRAD:{SDL_Vertex v[]={vert(c->x,c->y,c->c[0]),vert(c->x+c->w,c->y,c->c[1]),vert(c->x,c->y+c->h,c->c[2]),vert(c->x+c->w,c->y+c->h,c->c[3])};int ix[]={0,1,2,2,1,3};geometry(v,4,ix,6);break;}
        case TRI:{SDL_Vertex v[]={vert(c->x,c->y,c->c[0]),vert(c->w,c->h,c->c[1]),vert(c->x2,c->y2,c->c[2])};geometry(v,3,NULL,0);break;}
        case LINE:{float dx=c->x2-c->x,dy=c->y2-c->y,l=sqrtf(dx*dx+dy*dy);if(l<.01f)break;float ox=dy*c->w/(2*l),oy=-dx*c->w/(2*l);SDL_Vertex v[]={vert(c->x+ox,c->y+oy,c->c[0]),vert(c->x-ox,c->y-oy,c->c[0]),vert(c->x2+ox,c->y2+oy,c->c[1]),vert(c->x2-ox,c->y2-oy,c->c[1])};int ix[]={0,1,2,2,1,3};geometry(v,4,ix,6);break;}
        case ELLIPSE:{SDL_Vertex v[25];int ix[72];v[0]=vert(c->x,c->y,c->c[0]);for(int k=0;k<24;k++){float a=k*6.283185307f/24;v[k+1]=vert(c->x+cosf(a)*c->w,c->y+sinf(a)*c->h,c->c[0]);ix[k*3]=0;ix[k*3+1]=k+1;ix[k*3+2]=(k+1)%24+1;}geometry(v,25,ix,72);break;}
        case IMG:{SDL_Color tint=rgba(c->c[0]);SDL_SetTextureColorMod(c->tex,tint.r,tint.g,tint.b);SDL_SetTextureAlphaMod(c->tex,tint.a);SDL_FPoint pivot={c->cx,c->cy};checked(SDL_RenderCopyExF(renderer,c->tex,&c->src,&r,c->angle,&pivot,SDL_FLIP_NONE));break;}
        }
    }
    count=0;
}
C3D_RenderTarget *C2D_CreateScreenTarget(int s,int eye){(void)eye;C3D_RenderTarget *t=&screens[s==GFX_BOTTOM?1:0];t->width=s==GFX_BOTTOM?320:400;t->height=240;t->handle=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,t->width,t->height);if(!t->handle)die("Could not create screen texture");SDL_SetTextureBlendMode(t->handle,SDL_BLENDMODE_NONE);return t;}
void C2D_TargetClear(C3D_RenderTarget *t,u32 c){flush();scene=NULL;SDL_SetRenderTarget(renderer,t->handle);SDL_RenderSetLogicalSize(renderer,t->width,t->height);color(c);checked(SDL_RenderClear(renderer));}
void C2D_SceneBegin(C3D_RenderTarget *t){flush();scene=t;viewX=viewY=0;}
void C3D_FrameBegin(int flags){(void)flags;count=0;frameDrawCount=0;scene=NULL;}
void C2D_ViewSave(C3D_Mtx *m){*m=(C3D_Mtx){viewX,viewY};}void C2D_ViewRestore(C3D_Mtx *m){viewX=m->x;viewY=m->y;}void C2D_ViewTranslate(float x,float y){viewX+=x;viewY+=y;}
bool C2D_DrawRectSolid(float x,float y,float z,float w,float h,u32 c){if(w<=0||h<=0)return true;Cmd *q=add(RECT,z);if(!q)return false;q->x=x+viewX;q->y=y+viewY;q->w=w;q->h=h;q->c[0]=c;return true;}
bool C2D_DrawRectangle(float x,float y,float z,float w,float h,u32 a,u32 b,u32 c,u32 d){if(w<=0||h<=0)return true;Cmd *q=add(GRAD,z);if(!q)return false;q->x=x+viewX;q->y=y+viewY;q->w=w;q->h=h;q->c[0]=a;q->c[1]=b;q->c[2]=c;q->c[3]=d;return true;}
bool C2D_DrawCircleSolid(float x,float y,float z,float r,u32 c){Cmd *q=add(ELLIPSE,z);if(!q)return false;q->x=x+viewX;q->y=y+viewY;q->w=q->h=r;q->c[0]=c;return true;}
bool C2D_DrawEllipseSolid(float x,float y,float z,float w,float h,u32 c){Cmd *q=add(ELLIPSE,z);if(!q)return false;q->x=x+viewX+w/2;q->y=y+viewY+h/2;q->w=w/2;q->h=h/2;q->c[0]=c;return true;}
bool C2D_DrawTriangle(float x,float y,u32 c,float x2,float y2,u32 c2,float x3,float y3,u32 c3,float z){Cmd *q=add(TRI,z);if(!q)return false;q->x=x+viewX;q->y=y+viewY;q->w=x2+viewX;q->h=y2+viewY;q->x2=x3+viewX;q->y2=y3+viewY;q->c[0]=c;q->c[1]=c2;q->c[2]=c3;return true;}
bool C2D_DrawLine(float x,float y,u32 c,float x2,float y2,u32 c2,float w,float z){Cmd *q=add(LINE,z);if(!q)return false;q->x=x+viewX;q->y=y+viewY;q->x2=x2+viewX;q->y2=y2+viewY;q->w=w;q->c[0]=c;q->c[1]=c2;return true;}
bool C2D_DrawImage(C2D_Image im,const C2D_DrawParams *p,const C2D_ImageTint *t){
    if(!im.tex||!im.tex->handle||!im.subtex)return false;Cmd *q=add(IMG,p->depth);if(!q)return false;
    q->x=p->pos.x+viewX-p->center.x;q->y=p->pos.y+viewY-p->center.y;q->w=p->pos.w;q->h=p->pos.h;q->cx=p->center.x;q->cy=p->center.y;q->angle=p->angle*57.295779513f;q->tex=im.tex->handle;
    const Tex3DS_SubTexture *s=im.subtex;q->src=(SDL_Rect){(int)roundf(s->left*im.tex->width),(int)roundf((1-s->top)*im.tex->height),s->width,s->height};
    q->c[0]=0xffffffffu;
    if(t){SDL_Color c=rgba(t->color);float f=t->blend;q->c[0]=t->alphaOnly?t->color:C2D_Color32(255*(1-f)+c.r*f,255*(1-f)+c.g*f,255*(1-f)+c.b*f,c.a);}
    return true;
}
bool C2D_DrawImageAt(C2D_Image im,float x,float y,float z,const C2D_ImageTint *t,float sx,float sy){if(!im.subtex)return false;C2D_DrawParams p={{x,y,im.subtex->width*sx,im.subtex->height*sy},{0,0},z,0};return C2D_DrawImage(im,&p,t);}
static void overlayText(const char *s,float x,float y,int size,u32 tint){
    if(!font)return;SDL_Color c=rgba(tint);SDL_SetTextureColorMod(font,c.r,c.g,c.b);SDL_SetTextureAlphaMod(font,c.a);
    for(;*s;s++){unsigned i=(unsigned char)*s;i=i>=32&&i<=126?i-32:'?'-32;int w=pixelFontWidths[i];SDL_Rect src={(i%16)*8+1,(i/16)*8,w,7};SDL_FRect dst={x,y,w*size,7*size};if(*s!=' ')SDL_RenderCopyF(renderer,font,&src,&dst);x+=(w+1)*size;}
}
void C2D_DrawText(C2D_Text *t,int flags,float x,float y,float depth,float sx,float sy,u32 c){(void)flags;(void)depth;(void)sy;overlayText(t->s,x+viewX,y+viewY,(int)fmaxf(1,roundf(sx*2.6f)),c);}
static void desktop(void){
    SDL_SetRenderTarget(renderer,NULL);SDL_RenderSetLogicalSize(renderer,DESK_W,DESK_H);
    color(C2D_Color32(10,18,23,255));SDL_RenderClear(renderer);
    SDL_Rect game={GAME_X,GAME_Y,GAME_W,GAME_H},hud={HUD_X,HUD_Y,320,240};
    SDL_RenderCopy(renderer,screens[0].handle,NULL,&game);SDL_RenderCopy(renderer,screens[1].handle,NULL,&hud);
    color(C2D_Color32(119,103,73,255));SDL_RenderDrawRect(renderer,&game);SDL_RenderDrawRect(renderer,&hud);
    const u32 gold=C2D_Color32(235,190,113,255),muted=C2D_Color32(168,188,188,255);
    overlayText(sceneLabel,GAME_X,6,1,gold);overlayText("FIELD TERMINAL",HUD_X,6,1,gold);
    if(!strcmp(sceneLabel,"STARTUP")||!strcmp(sceneLabel,"TRAVEL")){
        // The boot sequence owns both panels. Hide gameplay instructions until the menu.
        SDL_ShowCursor(SDL_ENABLE);
        return;
    }
    overlayText("PC CONTROLS",HUD_X,278,2,gold);
    overlayText("WASD       MOVE",HUD_X,308,2,muted);
    overlayText("MOUSE      AIM / FIRE",HUD_X,328,2,muted);
    overlayText("RMB / SPACE  MELEE",HUD_X,348,2,muted);
    overlayText("E SEARCH  R RELOAD",HUD_X,368,2,muted);
    overlayText("Q GUN     F LIGHT",HUD_X,388,2,muted);
    overlayText("I ITEMS   M MAP",HUD_X,408,2,muted);
    overlayText("J INDEX   H HEAL",HUD_X,428,2,muted);
    overlayText("ESC PAUSE  F11 FULLSCREEN",HUD_X,464,1,gold);
    overlayText("CLICK THE TERMINAL OR USE ARROWS + ENTER",GAME_X,495,1,muted);
    if(playing&&mouseInGame){float x=mouseX,y=mouseY;SDL_SetRenderDrawColor(renderer,224,224,193,255);SDL_RenderDrawLineF(renderer,x-8,y,x-3,y);SDL_RenderDrawLineF(renderer,x+3,y,x+8,y);SDL_RenderDrawLineF(renderer,x,y-8,x,y-3);SDL_RenderDrawLineF(renderer,x,y+3,x,y+8);}
    SDL_ShowCursor(playing&&mouseInGame?SDL_DISABLE:SDL_ENABLE);
}
void C3D_FrameEnd(int flags){
    (void)flags;flush();scene=NULL;desktop();
    if(smoke&&getenv("ZA_PC_CAPTURE")){
        static unsigned frame=0;char path[1024];snprintf(path,sizeof path,"%s/frame-%02u.bmp",getenv("ZA_PC_CAPTURE"),frame++);
        int w,h;SDL_GetRendererOutputSize(renderer,&w,&h);
        SDL_Surface *capture=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);
        if(capture){if(SDL_RenderReadPixels(renderer,NULL,SDL_PIXELFORMAT_RGBA32,capture->pixels,capture->pitch)==0)SDL_SaveBMP(capture,path);SDL_FreeSurface(capture);}
    }
    SDL_RenderPresent(renderer);
    if(smoke)return;
    // Fixed simulation tick at 60 Hz, independent of monitor refresh rate.
    uint64_t now=SDL_GetPerformanceCounter(),freq=SDL_GetPerformanceFrequency(),step=freq/60;
    if(!nextFrame||now>nextFrame+step*3)nextFrame=now;
    nextFrame+=step;now=SDL_GetPerformanceCounter();
    if(nextFrame>now){uint64_t ms=(nextFrame-now)*1000/freq;if(ms>0)SDL_Delay((Uint32)ms);}
}
void swkbdInit(SwkbdState *s,int type,int buttons,int max){(void)type;(void)buttons;memset(s,0,sizeof *s);s->max=max;}
void swkbdSetInitialText(SwkbdState *s,const char *text){snprintf(s->initial,sizeof s->initial,"%s",text);}
SwkbdButton swkbdInputText(SwkbdState *s,char *out,size_t size){
    if(smoke){snprintf(out,size,"TEST");return SWKBD_BUTTON_CONFIRM;}
    char name[64];snprintf(name,sizeof name,"%s",s->initial);SDL_StartTextInput();bool done=false,commit=false;
    while(!done&&running){SDL_Event ev;while(SDL_PollEvent(&ev)){
        if(ev.type==SDL_QUIT){running=false;done=true;}
        else if(ev.type==SDL_KEYDOWN){if(ev.key.keysym.scancode==SDL_SCANCODE_ESCAPE){done=true;}else if(ev.key.keysym.scancode==SDL_SCANCODE_RETURN){commit=true;done=true;}else if(ev.key.keysym.scancode==SDL_SCANCODE_BACKSPACE&&*name)name[strlen(name)-1]=0;}
        else if(ev.type==SDL_TEXTINPUT){for(char *p=ev.text.text;*p&&strlen(name)<(size_t)s->max&&strlen(name)<sizeof name-1;p++)if((unsigned char)*p>=32&&(unsigned char)*p<127){size_t n=strlen(name);name[n]=*p;name[n+1]=0;}}
    }
    desktop();SDL_FRect panel={250,160,620,180};color(C2D_Color32(14,20,28,250));SDL_RenderFillRectF(renderer,&panel);overlayText("NEW HIGH SCORE",280,184,3,0xff77c4ebu);overlayText("ENTER YOUR NAME",280,220,2,0xffc0dce8u);overlayText(name,280,260,3,0xffffffffu);overlayText("ENTER SAVE   ESC CANCEL",280,310,2,0xffa0b7c0u);SDL_RenderPresent(renderer);SDL_Delay(15);}
    SDL_StopTextInput();snprintf(out,size,"%s",name);return commit?SWKBD_BUTTON_CONFIRM:-1;
}

