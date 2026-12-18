// Host check of the actual timeline and drawing code at 240 Hz.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
typedef uint32_t u32;
#define TOP_W 400
static bool pixelFontReady=true;
static unsigned draws;
static float maxWidth=400;
static u32 C2D_Color32(int r,int g,int b,int a){
    assert(r>=0&&r<=255&&g>=0&&g<=255&&b>=0&&b<=255&&a>=0&&a<=255);
    return (u32)r|((u32)g<<8)|((u32)b<<16)|((u32)a<<24);
}
static int pixelTextWidth(const char *s,float scale){
    // Conservative upper bound for the real 5x7 font (all letters width 5).
    int size=(int)(scale*2.6f+.5f);if(size<1)size=1;
    return ((int)strlen(s)*6-1)*size;
}
static void drawText(const char *s,float x,float y,float scale,u32 c){
    (void)c;draws++;int size=(int)(scale*2.6f+.5f);if(size<1)size=1;
    assert(x>=0&&x+pixelTextWidth(s,scale)<=maxWidth+.01f);
    assert(y>=0&&y+size*7<=240);
}
static bool C2D_DrawRectSolid(float x,float y,float z,float w,float h,u32 c){
    (void)c;draws++;assert(isfinite(x)&&isfinite(y)&&z>=0&&z<=1&&w>0&&h>0);
    return true;
}
#include "../source/boot_render.h"
int main(void){
    int peak=0;
    for(int i=0;i<=1920;i++){
        bootElapsed=i/240.f;BootFrame f=bootFrame(bootElapsed);
        assert(f.card>=0&&f.card<3&&f.fade>=0&&f.fade<=1);
        assert(bootFinished(bootElapsed,false)==(i==1920));
        assert(bootFinished(bootElapsed,true));
        draws=0;maxWidth=400;drawBootTop();maxWidth=320;drawBootBottom();
        if((int)draws>peak)peak=draws;
    }
    assert(bootFrame(0).fade==0&&bootFrame(8).fade==0);
    assert(bootFrame(1).card==0&&bootFrame(3.5f).card==1&&bootFrame(6).card==2);
    assert(peak<400);
    printf("Boot: 1921 timeline samples, all cards and skip bounds, text fits, max %d draw calls.\n",peak);
}
