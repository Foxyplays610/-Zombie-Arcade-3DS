#pragma once
#include <stdbool.h>
/* A choice is irreversible for this run. The decision, not the damage source,
 * controls the transformation. */
typedef enum { DUNGEON_NONE, DUNGEON_INTRO, DUNGEON_CHOICE, DUNGEON_FIGHT1,
    DUNGEON_SHIFT, DUNGEON_FIGHT2, DUNGEON_DONE } DungeonPhase;
typedef struct { DungeonPhase phase; float time; bool rescued, yes; } DungeonStory;
#define DUNGEON_INTRO_SECONDS 30.f
#define DUNGEON_SHIFT_SECONDS 3.f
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
