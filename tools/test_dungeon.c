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
    // Advance at 60 fps exactly as the game loop does. Each shot/portal
    // and cage cue must occur once, including on fractional timestamps.
    unsigned shot1=0,shot2=0,portal=0,cage=0;float before=0;
    for(int i=0;i<2200;i++){
        float after=before+1.f/60.f;
        unsigned c=dungeonIntroCues(before,after);
        shot1+=!!(c&DUN_CUE_SHOT1);shot2+=!!(c&DUN_CUE_SHOT2);
        portal+=!!(c&DUN_CUE_PORTAL);cage+=!!(c&DUN_CUE_CAGE);
        before=after;
    }
    assert(shot1==1&&shot2==1&&portal==1&&cage==1);
    assert(DUN_SHOT_ONE<DUN_SHOT_TWO&&DUN_SHOT_TWO<DUN_PORTAL&&DUN_PORTAL<DUN_RITUAL&&DUN_RITUAL<DUNGEON_INTRO_SECONDS);
    assert(dungeonIntroCues(DUN_SHOT_ONE,DUN_SHOT_ONE+.01f)==0);
    puts("Dungeon story: rescue choice, threshold, lethal-hit protection and irreversible phase-two transition passed.");
}
