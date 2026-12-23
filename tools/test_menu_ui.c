#include <assert.h>
#include <stdio.h>
#include "../source/menu_ui.h"
int main(void){
    assert(MAIN_MENU_COUNT==6&&PAUSE_MENU_COUNT==5&&SETTINGS_COUNT==7);
    assert(menuWrap(0,-1,MAIN_MENU_COUNT)==MAIN_MENU_COUNT-1);
    assert(menuWrap(SETTINGS_COUNT-1,1,SETTINGS_COUNT)==0);
    for(int y=0;y<240;y++)for(int x=0;x<320;x++){
        int m=mainMenuRowAt(x,y),s=settingsRowAt(x,y),b=settingsBackAt(x,y);
        assert(m>=-1&&m<MAIN_MENU_COUNT&&s>=-1&&s<SETTINGS_COUNT);
        assert(!(s>=0&&b));
        if(x<MENU_X||x>=MENU_X+MENU_W)assert(m==-1&&s==-1&&!b);
        if(m>=0)assert(y>=MENU_Y+m*MENU_PITCH&&y<MENU_Y+m*MENU_PITCH+MENU_H);
        if(s>=0)assert(y>=SETTINGS_Y+s*SETTINGS_PITCH&&y<SETTINGS_Y+s*SETTINGS_PITCH+SETTINGS_H);
    }
    for(int i=0;i<MAIN_MENU_COUNT;i++){
        assert(mainMenuRowAt(12,MENU_Y+i*MENU_PITCH)==i);
        assert(mainMenuRowAt(307,MENU_Y+i*MENU_PITCH+MENU_H-1)==i);
        assert(mainMenuRowAt(160,MENU_Y+i*MENU_PITCH+MENU_H)==-1);
    }
    for(int i=0;i<SETTINGS_COUNT;i++){
        assert(settingsRowAt(12,SETTINGS_Y+i*SETTINGS_PITCH)==i);
        assert(settingsRowAt(307,SETTINGS_Y+i*SETTINGS_PITCH+SETTINGS_H-1)==i);
        assert(settingsRowAt(160,SETTINGS_Y+i*SETTINGS_PITCH+SETTINGS_H)==-1);
    }
    assert(settingsBackAt(160,217)&&!settingsBackAt(160,204)&&!settingsBackAt(160,230));
    puts("Menu geometry: all 6 navigation rows, 7 preference rows, gaps, boundaries, back button and wrapping passed.");
}
