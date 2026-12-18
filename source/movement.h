#pragma once
#include <math.h>

/* A deliberately forgiving full-travel threshold accommodates Circle Pads
 * whose individual axes report different maxima. Keep control below it,
 * and normalize the vector so diagonals do not gain extra speed. */
#define ZA_PAD_DEADZONE 15.0f
#define ZA_PAD_FULL_SPEED 90.0f

static inline void zaMovementVector(float rawX,float rawY,float *x,float *y){
    // Retain the small axial deadzone to avoid unwanted sideways drift.
    if(fabsf(rawX)<ZA_PAD_DEADZONE)rawX=0;
    if(fabsf(rawY)<ZA_PAD_DEADZONE)rawY=0;
    float length2=rawX*rawX+rawY*rawY;
    if(length2<=ZA_PAD_DEADZONE*ZA_PAD_DEADZONE){*x=*y=0;return;}
    float length=sqrtf(length2);
    float magnitude=(length-ZA_PAD_DEADZONE)/(ZA_PAD_FULL_SPEED-ZA_PAD_DEADZONE);
    if(magnitude>1)magnitude=1;
    float scale=magnitude/length;
    *x=rawX*scale;*y=rawY*scale;
}
