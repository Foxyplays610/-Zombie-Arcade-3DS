/* Shared menu layout and touch geometry (320x240 logical bottom screen).
 * Selection and hit testing use the same row definitions on both platforms. */
#pragma once
typedef enum { MENU_START, MENU_CONTINUE, MENU_LEVEL, MENU_CONTEXT, MENU_SKILLS, MENU_SETTINGS, MAIN_MENU_COUNT } MainMenuItem;
typedef enum { PAUSE_RESUME, PAUSE_SAVE, PAUSE_RESTART, PAUSE_SETTINGS, PAUSE_TITLE, PAUSE_MENU_COUNT } PauseMenuItem;
typedef enum { SET_MODE, SET_SOUND, SET_LIGHT, SET_GRAPHICS, SET_DISPLAY, SET_COMBAT, SET_DIFFICULTY, SET_SEASON, SETTINGS_COUNT } SettingsItem;
enum { MENU_X=12, MENU_W=296, MENU_Y=40, MENU_PITCH=28, MENU_H=26,
       SETTINGS_Y=40, SETTINGS_PITCH=20, SETTINGS_H=18, SETTINGS_BACK_Y=205, SETTINGS_BACK_H=25 };
static int menuWrap(int item,int delta,int count){return (item+delta+count)%count;}
static int menuRowAt(int x,int y,int first,int pitch,int height,int count){
    if(x<MENU_X||x>=MENU_X+MENU_W||y<first||y>=first+pitch*count)return -1;
    int d=y-first;return d%pitch<height?d/pitch:-1;
}
static int mainMenuRowAt(int x,int y){return menuRowAt(x,y,MENU_Y,MENU_PITCH,MENU_H,MAIN_MENU_COUNT);}
static int settingsRowAt(int x,int y){return menuRowAt(x,y,SETTINGS_Y,SETTINGS_PITCH,SETTINGS_H,SETTINGS_COUNT);}
static int settingsBackAt(int x,int y){return x>=MENU_X&&x<MENU_X+MENU_W&&y>=SETTINGS_BACK_Y&&y<SETTINGS_BACK_Y+SETTINGS_BACK_H;}
