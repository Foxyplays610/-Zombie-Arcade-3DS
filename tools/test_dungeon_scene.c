#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
typedef uint32_t u32;
#define PI_F 3.14159265358979323846f
#define ART_PLAYER0_0 29
#define ST_DUNGEON_INTRO 1
#define ST_DUNGEON_CHOICE 2
#define ST_DUNGEON_SHIFT 3
#define ST_DUNGEON_MID 4
#define ST_DUNGEON_END 5
#include "../source/dungeon_story.h"
static struct { int state; DungeonStory dungeon; } g;
static bool combatEffectsEnabled=true;
static bool catArtReady=true,artReady=true,divineArtReady=true,spriteExtraReady=true;
static float clampf(float x,float lo,float hi){return fmaxf(lo,fminf(hi,x));}
static unsigned altarCount,occupiedCount;
static float altarX,altarY,altarW,altarH;
static void dunAltar(float x,float y,float w,float h,float z,bool occupied){
    (void)z;altarCount++;occupiedCount+=occupied;altarX=x;altarY=y;altarW=w;altarH=h;
}
static u32 dunCol(int a,int b,int c){return (u32)a|((u32)b<<8)|((u32)c<<16);}
static void drawStub(float ignored,...){(void)ignored;}
static void textStub(const char *ignored,...){(void)ignored;}
#define C2D_Color32(r,g,b,a) (dunCol(r,g,b)|((u32)(a)<<24))
#define dunRelicSymbol drawStub
#define dunRect drawStub
#define dunPerson drawStub
#define dunCage drawStub
#define dunThrone drawStub
#define C2D_DrawCircleSolid drawStub
#define C2D_DrawLine drawStub
#define catGradeDraw drawStub
#define artGradeDraw drawStub
#define divineDraw drawStub
#define spriteCastDraw drawStub
#define drawText textStub
#define indexCenter textStub
#define hudPanel drawStub
static void terminalBg(void){}
#include "../source/dungeon_cinematic.h"
static void verify(bool captive){
    assert(altarCount==1&&occupiedCount==(unsigned)captive);
    assert(altarX==20&&altarW==66&&altarH==40);
    assert(altarY>=36&&altarY<=81&&altarY+altarH<176);
    altarCount=occupiedCount=0;
}
int main(void){
    g.state=ST_DUNGEON_INTRO;
    for(int i=0;i<(int)(DUNGEON_INTRO_SECONDS*60);i++){
        g.dungeon.time=i/60.f;dunIntroTop();verify(true);
    }
    g.state=ST_DUNGEON_CHOICE;g.dungeon.time=0;dunIntroTop();verify(true);dunSceneBottom();
    g.state=ST_DUNGEON_MID;
    for(int rescued=0;rescued<2;rescued++){
        g.dungeon.rescued=rescued;
        for(int i=0;i<(int)(DUNGEON_MID_SECONDS*60);i++){
            g.dungeon.time=i/60.f;dunMidTop();verify(!rescued);
        }
    }
    g.state=ST_DUNGEON_SHIFT;g.dungeon.rescued=false;
    for(int i=0;i<(int)(DUNGEON_SHIFT_SECONDS*60);i++){
        g.dungeon.time=i/60.f;dunShiftTop();verify(g.dungeon.time<DUNGEON_RITUAL_REVEAL);
    }
    g.state=ST_DUNGEON_END;
    for(int branch=0;branch<2;branch++){
        g.dungeon.endAscended=branch;
        for(int i=0;i<(int)(DUNGEON_END_SECONDS*60);i++){
            g.dungeon.time=i/60.f;dunEndTop();verify(false);
        }
        dunSceneBottom();
    }
    puts("Scott and altar: every intro, midpoint, ritual and ending frame passed on both branches.");
}
