#include <assert.h>
#include <stdio.h>
#include "../source/dungeon_story.h"
int main(void){
    DungeonStory s={0};
    assert(!dungeonStoryChoose(&s,true));
    dungeonStoryBegin(&s);assert(s.phase==DUNGEON_INTRO&&s.yes);
    dungeonStoryOffer(&s);assert(s.phase==DUNGEON_CHOICE);
    assert(dungeonStoryChoose(&s,true)&&s.rescued&&s.phase==DUNGEON_FIGHT1);
    for(int hp=100;hp>=-100;hp--)assert(!dungeonStoryNeedsShift(&s,hp,100));
    assert(!dungeonStoryChoose(&s,false));
    dungeonStoryBegin(&s);dungeonStoryOffer(&s);assert(dungeonStoryChoose(&s,false)&&!s.rescued);
    assert(!dungeonStoryNeedsShift(&s,31,100));
    assert(dungeonStoryNeedsShift(&s,30,100));
    assert(dungeonStoryNeedsShift(&s,-50,100));
    dungeonStoryShift(&s);assert(s.phase==DUNGEON_SHIFT&&!dungeonStoryNeedsShift(&s,0,100));
    dungeonStoryFinishShift(&s);assert(s.phase==DUNGEON_FIGHT2);
    assert(!dungeonStoryNeedsShift(&s,-50,100)&&!dungeonStoryChoose(&s,true));
    puts("Dungeon story: rescue choice, threshold, lethal-hit protection and irreversible phase-two transition passed.");
}
