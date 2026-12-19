#include <assert.h>
#include <stdio.h>
#include "../source/dungeon_story.h"
#include "../source/josh_moves.h"
static int waitEvent(JoshAttack *a,int expected,float px,float py){
    for(int i=0;i<180;i++){
        int event=joshTick(a,1.f/60,true,100,100,px,py);
        if(event){assert(event==expected);return i+1;}
    }
    assert(0);return 0;
}
static void rotation(bool second){
    JoshAttack a;joshReset(&a,second);
    int count=second?5:3;
    for(int i=0;i<count*2;i++){
        waitEvent(&a,JOSH_EVENT_WARN,150,100);
        assert(a.move==joshNextMove(second,i));
        JoshMoveDef d=joshProfile(a.move,second);
        float x=a.x,y=a.y,aim=a.aim;
        assert(x==(a.move==JOSH_SIGIL?150:100)&&y==100);
        int frames=waitEvent(&a,JOSH_EVENT_CAST,210,150);
        assert(fabsf(frames/60.f-d.warning)<.04f);
        assert(a.x==x&&a.y==y&&a.aim==aim&&a.stage==JOSH_RECOVERY);
        if(d.bolts){
            assert(d.bolts<=10);
            if(a.move==JOSH_CROWN)assert(fabsf(joshBoltAngle(&a,9)-joshBoltAngle(&a,0)-9*d.spread)<.001f);
            else assert(fabsf(joshBoltAngle(&a,0)+joshBoltAngle(&a,d.bolts-1)-2*aim)<.001f);
        }else{
            assert(joshAreaContains(&a,x+d.radius-1,y));
            assert(!joshAreaContains(&a,x+d.radius+1,y));
            assert(joshAreaContains(&a,x,y)==(d.inner==0));
            if(d.inner)assert(!joshAreaContains(&a,x+d.inner-1,y));
        }
        for(int j=0;j<20;j++)assert(joshTick(&a,1.f/60,false,100,100,210,150)==JOSH_EVENT_NONE);
    }
}
int main(void){
    rotation(false);rotation(true);
    JoshAttack a;joshReset(&a,false);
    for(int i=0;i<180;i++)assert(joshTick(&a,1.f/60,false,100,100,200,200)==JOSH_EVENT_NONE);
    assert(a.stage==JOSH_IDLE&&a.next==0);
    waitEvent(&a,JOSH_EVENT_WARN,150,100);
    joshReset(&a,true);assert(a.stage==JOSH_IDLE&&a.next==0&&a.ascended);
    DungeonStory s;dungeonStoryBegin(&s);dungeonStoryOffer(&s);assert(dungeonStoryChoose(&s,true));
    assert(!dungeonStoryNeedsShift(&s,0,JOSH_FIRST_HP));
    puts("Josh: both rotations, warning timing, locked aim, one cast, area bounds, safe center, cooldown, phase reset and rescue passed.");
}
