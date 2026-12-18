/* Original pixel-art startup, drawn with a few hundred static-size primitives.
 * No video decode, new textures, RNG consumption, or gameplay rendering. */
#include "boot_sequence.h"
static float bootElapsed=0;
static u32 bootInk(int r,int g,int b,float light){
    light=bootUnit(light);
    return C2D_Color32((int)(r*light),(int)(g*light),(int)(b*light),255);
}
static void bootCenter(const char *s,float width,float y,float scale,u32 ink){
    float w=pixelFontReady?pixelTextWidth(s,scale):strlen(s)*8.f*scale*2.f;
    drawText(s,(width-w)*.5f,y,scale,ink);
}
static void bootRect(float x,float y,float w,float h,float depth,int r,int g,int b,float light){
    C2D_DrawRectSolid(x,y,depth,w,h,bootInk(r,g,b,light));
}
static void bootFox(float x,float y,float light){
    // Original angular fox crest, a hand-authored 17x11 pixel mosaic.
    static const char *const mark[]={
        "##.............##",
        "#o##.........##o#",
        "#oo##.......##oo#",
        "#ooo#########ooo#",
        "#ooOOOOOOOOOOOoo#",
        ".#OOOOOOOOOOOOO#.",
        "..#OO#OOOOO#OO#..",
        "...#OOWWWWWOO#...",
        "....#WW#WWWW#....",
        ".....#WWWWW#.....",
        "......#####......"};
    for(int r=0;r<11;r++)for(int c=0;c<17;c++){
        char k=mark[r][c];if(k=='.')continue;
        int red=k=='#'?87:k=='o'?168:k=='O'?233:248;
        int green=k=='#'?69:k=='o'?91:k=='O'?158:218;
        int blue=k=='#'?57:k=='o'?63:k=='O'?84:170;
        bootRect(x+c*4,y+r*4,4,4,.45f,red,green,blue,light);
    }
}
static void bootSky(float elapsed,float light){
    // Quiet gradient, slowly moving motes and original town skyline.
    for(int i=0;i<15;i++)bootRect(0,i*16,400,16,.1f,10+i,17+i,27+i,light);
    for(int i=0;i<34;i++){
        float x=(float)((i*97+17)%399),y=(float)((i*47+9)%143);
        y-=floorf(elapsed*2.0f+(i%3));if(y<0)y+=144;
        bootRect(x,y,(i%7==0?2:1),1,.2f,105,129,146,light*(.43f+.12f*(i%4)));
    }
    // Pixelated moon and hazy rim; no expensive translucent effects.
    for(int r=0;r<13;r++){
        int dy=r-6,half=(int)sqrtf(36.f-dy*dy);
        bootRect(333-half*3,33+r*3,half*6+3,3,.23f,112,140,154,light*.63f);
    }
    // Dark silhouettes include roofs, pipes, and the occasional window.
    for(int i=0;i<13;i++){
        int x=i*32-6,h=22+(i*23+13)%35, y=212-h;
        bootRect(x,y,28,h+28,.27f,10,16,23,light);
        bootRect(x+3,y-5,22,5,.27f,16,24,33,light);
        if(i%3==0)bootRect(x+18,y-12,4,8,.28f,13,19,26,light);
        for(int w=0;w<2;w++)if((i+w)%4==1)
            bootRect(x+5+w*11,y+11,5,3,.29f,104,82,53,light*.7f);
    }
    bootRect(0,218,400,22,.3f,7,11,17,light);
}
static void drawBootTop(void){
    BootFrame f=bootFrame(bootElapsed);
    float a=f.fade;
    bootSky(bootElapsed,a);
    // Horizontal framing gives the intro a deliberate cinematic composition.
    bootRect(20,13,360,1,.33f,57,74,84,a);
    bootRect(20,226,360,1,.33f,57,74,84,a);
    if(f.card==0){
        bootFox(166,43,a);
        bootCenter("FOXYPLAYS610",TOP_W,105,1.25f,bootInk(245,199,121,a));
        bootCenter("CREATOR / GAME DESIGN",TOP_W,140,.54f,bootInk(174,189,192,a));
        bootCenter("PRESENTS",TOP_W,160,.43f,bootInk(120,146,159,a));
    }else if(f.card==1){
        // Pixel circuit motif is an original mark, not an external logo.
        for(int i=0;i<3;i++){
            bootRect(166+i*26,54+i*7,16,16,.4f,45,89,89,a);
            bootRect(169+i*26,57+i*7,10,10,.43f,115,204,192,a);
            if(i<2){
                bootRect(182+i*26,60+i*7,10,2,.42f,81,150,151,a);
                bootRect(190+i*26,60+i*7,2,8,.42f,81,150,151,a);
            }
        }
        bootCenter("CHATGPT",TOP_W,105,1.65f,bootInk(217,234,219,a));
        bootCenter("PROGRAMMING ASSISTANCE",TOP_W,145,.54f,bootInk(161,191,191,a));
    }else{
        // Slower rise into the title. No strobing or hard audio transients.
        float rise=1-bootEase((bootElapsed-4.85f)/.85f);
        float y=56+8*rise;
        bootCenter("ZOMBIE",TOP_W,y+3,2.3f,bootInk(20,46,49,a));
        bootCenter("ZOMBIE",TOP_W,y,2.3f,bootInk(113,217,220,a));
        bootCenter("ARCADE",TOP_W,y+50,2.3f,bootInk(63,29,34,a));
        bootCenter("ARCADE",TOP_W,y+47,2.3f,bootInk(239,101,78,a));
        bootRect(114,155,172,1,.45f,173,124,80,a);
        bootCenter("SURVIVE THE AFTERMATH",TOP_W,164,.48f,bootInk(230,194,137,a));
    }
}
static void drawBootBottom(void){
    BootFrame f=bootFrame(bootElapsed);
    float a=.52f+.48f*f.fade;
    bootRect(0,0,320,240,.1f,8,14,20,1);
    bootRect(19,35,282,170,.2f,32,49,57,1);
    bootRect(20,36,280,168,.22f,13,23,30,1);
    bootCenter("ZOMBIE ARCADE",320,57,.8f,bootInk(235,198,135,a));
    bootCenter(f.card==0?"PRESENTATION":f.card==1?"DEVELOPMENT CREDITS":"TITLE REVEAL",320,88,.44f,bootInk(164,190,191,a));
    for(int i=0;i<3;i++)bootRect(44+i*79,115,72,3,.4f,i<=f.card?226:50,i<=f.card?169:74,i<=f.card?97:77,a);
    bootRect(44,128,232,4,.4f,43,60,65,1);
    float w=232*bootUnit(bootElapsed/BOOT_SECONDS);
    if(w>0)bootRect(44,128,w,4,.45f,121,186,177,1);
    bootRect(76,150,168,36,.45f,53,75,81,1);
    bootRect(77,151,166,34,.46f,24,40,48,1);
#ifdef ZA_PC
    bootCenter("ENTER / ESC: SKIP",320,162,.48f,bootInk(237,219,175,1));
#else
    bootCenter("A / START: SKIP",320,162,.48f,bootInk(237,219,175,1));
#endif
#ifdef ZA_PC
    bootCenter("OR CLICK TERMINAL",320,190,.35f,bootInk(135,157,164,1));
#else
    bootCenter("OR TAP SCREEN",320,190,.35f,bootInk(135,157,164,1));
#endif
}
