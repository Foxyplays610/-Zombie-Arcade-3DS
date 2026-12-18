#pragma once
/* Once-per-process startup timeline. Time is wall-clock seconds, not FPS.
 * Pure functions are also exercised by the host smoke test. */
#define BOOT_SECONDS 8.0f
typedef struct { int card; float fade; } BootFrame;
static float bootUnit(float v){return v<0?0:v>1?1:v;}
static float bootEase(float v){v=bootUnit(v);return v*v*(3-2*v);}
static BootFrame bootFrame(float elapsed){
    const float start[3]={0,2.45f,4.85f}, end[3]={2.45f,4.85f,BOOT_SECONDS};
    int card=elapsed<start[1]?0:elapsed<start[2]?1:2;
    float span=elapsed-start[card],left=end[card]-elapsed;
    float a=bootEase(span/.46f),b=bootEase(left/.48f);
    return (BootFrame){card,a<b?a:b};
}
static bool bootFinished(float elapsed,bool skip){return skip||elapsed>=BOOT_SECONDS;}
