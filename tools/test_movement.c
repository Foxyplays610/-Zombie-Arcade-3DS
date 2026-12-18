/* Host regression test: cc tools/test_movement.c -lm -o /tmp/za-move && /tmp/za-move */
#include <assert.h>
#include <stdio.h>
#include "../source/movement.h"

static float speed(float rawX,float rawY){
    float x,y;zaMovementVector(rawX,rawY,&x,&y);
    return sqrtf(x*x+y*y);
}
int main(void){
    // Simulate differing full-travel values on the two physical axes.
    for(int x=-180;x<=180;x++){
        float expected=fabsf((float)x)<=15?0: fminf(1,(fabsf((float)x)-15)/75);
        assert(fabsf(speed(x,0)-expected)<.0001f);
        assert(fabsf(speed(0,x)-expected)<.0001f);
    }
    assert(fabsf(speed(90,0)-speed(0,156))<.0001f);
    assert(fabsf(speed(-100,0)-speed(0,-156))<.0001f);
    float x,y;zaMovementVector(100,100,&x,&y);
    assert(fabsf(x-y)<.0001f&&fabsf(x*x+y*y-1)<.0001f);
    zaMovementVector(100,5,&x,&y);
    assert(fabsf(x-1)<.0001f&&y==0);
    for(int i=-180;i<=180;i+=3)for(int j=-180;j<=180;j+=3){
        zaMovementVector(i,j,&x,&y);
        assert(x*x+y*y<=1.00001f);
        assert(x*i>=0&&y*j>=0);
    }
    printf("Equal cardinal speeds, deadzone, signs, diagonal cap and analog ramp verified.\n");
    return 0;
}
