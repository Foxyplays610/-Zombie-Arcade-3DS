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
    assert(!dungeonStoryChoose(&s,false)&&!dungeonStoryBeginEnd(&s,true));
    assert(!dungeonStoryNeedsMid(&s,51,100)&&dungeonStoryNeedsMid(&s,50,100));
    dungeonStoryMid(&s);assert(s.phase==DUNGEON_MID&&s.midPlayed&&!s.relicOnFloor);
    dungeonStoryFinishMid(&s);assert(s.phase==DUNGEON_FIGHT1&&s.relicOnFloor);
    assert(dungeonStoryCollectRelic(&s)&&!dungeonStoryCollectRelic(&s));
    assert(!dungeonStoryNeedsMid(&s,0,100)&&!dungeonStoryNeedsShift(&s,0,100));
    assert(dungeonStoryBeginEnd(&s,true)&&!s.endAscended&&s.endReward&&s.phase==DUNGEON_END);
    assert(!dungeonStoryBeginEnd(&s,true)&&dungeonStoryFinishEnd(&s)&&!dungeonStoryFinishEnd(&s));
    dungeonStoryBegin(&s);dungeonStoryOffer(&s);assert(dungeonStoryChoose(&s,false)&&!s.rescued);
    assert(dungeonStoryNeedsMid(&s,-50,100)&&!dungeonStoryNeedsShift(&s,-50,100));
    dungeonStoryMid(&s);dungeonStoryFinishMid(&s);
    assert(!dungeonStoryNeedsShift(&s,31,100)&&dungeonStoryNeedsShift(&s,30,100));
    assert(dungeonStoryNeedsShift(&s,-50,100)&&!dungeonStoryBeginEnd(&s,true));
    dungeonStoryShift(&s);assert(s.phase==DUNGEON_SHIFT&&!dungeonStoryNeedsShift(&s,0,100));
    dungeonStoryFinishShift(&s);assert(s.phase==DUNGEON_FIGHT2);
    assert(!dungeonStoryNeedsShift(&s,-50,100)&&!dungeonStoryChoose(&s,true));
    assert(dungeonStoryBeginEnd(&s,false)&&s.endAscended&&!s.endReward);
    assert(dungeonStoryFinishEnd(&s)&&s.relicOnFloor); // missed item remains collectible
    assert(dungeonStoryCollectRelic(&s)&&!dungeonStoryCollectRelic(&s));
    static const DungeonPhase scenes[]={DUNGEON_MID,DUNGEON_SHIFT,DUNGEON_END};
    static const float durations[]={DUNGEON_MID_SECONDS,DUNGEON_SHIFT_SECONDS,DUNGEON_END_SECONDS};
    static const int dialog[]={3,3,8};
    for(int i=0;i<3;i++){
        int magic=0,lines=0;float t=0;
        for(int n=0;n<(int)(durations[i]*60)+2;n++){
            float after=t+1.f/60;
            unsigned cues=dungeonBossCues(scenes[i],t,after);t=after;
            magic+=!!(cues&DUN_BOSS_CUE_MAGIC);lines+=!!(cues&DUN_BOSS_CUE_DIALOGUE);
        }
        assert(magic==1&&lines==dialog[i]);
    }
    assert(DUNGEON_END_CHARGE<DUNGEON_END_DARK&&DUNGEON_END_DARK<DUNGEON_END_BOOM);
    assert(DUNGEON_END_BOOM<DUNGEON_END_REVEAL&&DUNGEON_END_REVEAL<DUNGEON_END_SECONDS);
    assert(!(dungeonBossCues(DUNGEON_END,22.4f,22.6f)&DUN_BOSS_CUE_MAGIC));
    assert(dungeonBossCues(DUNGEON_END,23.f,23.2f)&DUN_BOSS_CUE_MAGIC);
    assert(!(dungeonBossCues(DUNGEON_END,23.1f,23.2f)&DUN_BOSS_CUE_MAGIC));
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
    puts("Dungeon story: both branches, midpoint and relic, phase and ending gates, one-time rewards, cue timing and irreversible choice passed.");
}
