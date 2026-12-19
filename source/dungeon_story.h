#pragma once
#include <stdbool.h>
/* A choice is irreversible for this run. The decision, not the damage source,
 * controls the transformation. */
typedef enum { DUNGEON_NONE, DUNGEON_INTRO, DUNGEON_CHOICE, DUNGEON_FIGHT1,
    DUNGEON_SHIFT, DUNGEON_FIGHT2, DUNGEON_DONE } DungeonPhase;
typedef struct { DungeonPhase phase; float time; bool rescued, yes; } DungeonStory;
#define DUNGEON_INTRO_SECONDS 34.f
#define DUNGEON_SHIFT_SECONDS 3.f
/* Shared event times: update loop plays each cue once, independent of stereo
 * rendering, audio mute, or the number of draw calls. */
#define DUN_SHOT_ONE 13.65f
#define DUN_SHOT_TWO 14.45f
#define DUN_PORTAL 22.10f
#define DUN_RITUAL 27.f
enum { DUN_CUE_DIALOGUE=1, DUN_CUE_SHOT1=2, DUN_CUE_SHOT2=4,
       DUN_CUE_PORTAL=8, DUN_CUE_CAGE=16 };
static inline bool dungeonCrossed(float before,float after,float when){
    return before<when&&after>=when;
}
static inline unsigned dungeonIntroCues(float before,float after){
    unsigned cues=0;
    static const float dialogue[]={.2f,3.6f,6.3f,9.8f,12.2f,15.25f,17.4f,20.f,22.1f,27.f,30.4f};
    for(unsigned i=0;i<sizeof dialogue/sizeof dialogue[0];i++)
        if(dungeonCrossed(before,after,dialogue[i]))cues|=DUN_CUE_DIALOGUE;
    if(dungeonCrossed(before,after,DUN_SHOT_ONE))cues|=DUN_CUE_SHOT1;
    if(dungeonCrossed(before,after,DUN_SHOT_TWO))cues|=DUN_CUE_SHOT2;
    if(dungeonCrossed(before,after,DUN_PORTAL))cues|=DUN_CUE_PORTAL;
    if(dungeonCrossed(before,after,17.15f))cues|=DUN_CUE_CAGE;
    return cues;
}
#define JOSH_FIRST_HP 72
#define JOSH_SECOND_HP 90
static inline void dungeonStoryBegin(DungeonStory *s){
    *s=(DungeonStory){.phase=DUNGEON_INTRO,.yes=true};
}
static inline void dungeonStoryOffer(DungeonStory *s){
    if(s->phase==DUNGEON_INTRO){s->phase=DUNGEON_CHOICE;s->time=0;}
}
static inline bool dungeonStoryChoose(DungeonStory *s,bool rescue){
    if(s->phase!=DUNGEON_CHOICE)return false;
    s->rescued=rescue;s->phase=DUNGEON_FIGHT1;s->time=0;return true;
}
static inline bool dungeonStoryNeedsShift(const DungeonStory *s,int hp,int maxHp){
    return s->phase==DUNGEON_FIGHT1&&!s->rescued&&hp*10<=maxHp*3;
}
static inline void dungeonStoryShift(DungeonStory *s){s->phase=DUNGEON_SHIFT;s->time=0;}
static inline void dungeonStoryFinishShift(DungeonStory *s){
    if(s->phase==DUNGEON_SHIFT){s->phase=DUNGEON_FIGHT2;s->time=0;}
}
