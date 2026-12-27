/* Shared, low-cost rustic progression screens. */
static const int skillStarts[]={0,7,12,17},skillCounts[]={7,5,5,6};
static const char *const branchNames[]={"COMBAT","MOBILITY","SURVIVAL","SAIYGEN"};
static const char *const rewardNames[]={"SUPPLY CACHE","FIELD KIT","ADRENALINE"};
static const char *const rewardDetails[]={"EXTRA AMMO FOR EQUIPPED GUN","BANDAGE OR SHIELD IF BAG FULL","15 SEC SPEED + REPAIR MATERIAL"};
static void drawSkillsTop(void){
    rusticSky();rusticPlate(18,22,364,196,false);
    char buf[64];snprintf(buf,sizeof buf,"SKILL POINTS: %u",progression.points);
    rusticCenter("PERMANENT SKILL TREE",18,364,35,.95f,rusticCream());
    rusticCenter(buf,18,364,60,.63f,rusticGold());
    int id=skillStarts[skillBranch]+skillSelection;const Skill *sk=&skills[id];
    rusticCenter(sk->name,18,364,94,.79f,rusticCream());
    rusticCenter(sk->detail,18,364,118,.48f,rusticGold());
    if(sk->prereq>=0){snprintf(buf,sizeof buf,"REQUIRES: %s",skills[sk->prereq].name);rusticCenter(buf,18,364,141,.42f,rusticMuted());}
    snprintf(buf,sizeof buf,skillOwned(&progression,id)?"UNLOCKED":"COST: %d POINTS",sk->cost);
    rusticCenter(buf,18,364,165,.55f,skillAvailable(&progression,id)?rusticGold():rusticMuted());
    if(skillBranch==3){snprintf(buf,sizeof buf,"MASTERY I: %u/10  II: %u/25",eggs.mastery1,eggs.mastery2);rusticCenter(buf,18,364,187,.42f,rusticGold());}
    else rusticCenter(progressError?"SAVE ERROR - TRY AGAIN":"UPGRADES CARRY BETWEEN RUNS",18,364,194,.42f,rusticCream());
}
static void drawSkillsBottom(void){
    rusticWood(320,240);char buf[64];snprintf(buf,sizeof buf,"SKILLS / %u POINTS",progression.points);
    drawText(buf,12,10,.68f,rusticCream());
    int nbranches=skillBranchCount(),w=320/nbranches;for(int i=0;i<nbranches;i++){rusticPlate(3+i*w,35,w-6,24,i==skillBranch);rusticCenter(branchNames[i],3+i*w,w-6,42,.42f,rusticCream());}
    for(int i=0;i<skillCounts[skillBranch];i++){
        int id=skillStarts[skillBranch]+i,y=62+i*20;rusticPlate(7,y,306,18,i==skillSelection);
        drawText(skills[id].name,18,y+4,.44f,skillOwned(&progression,id)?rusticGold():rusticCream());
        snprintf(buf,sizeof buf,skillOwned(&progression,id)?"OWNED":"%d PT",skills[id].cost);drawText(buf,247,y+5,.37f,skillAvailable(&progression,id)?rusticGold():rusticMuted());
    }
    rusticPlate(6,208,85,25,false);rusticCenter("BACK",6,85,216,.44f,rusticCream());
    int id=skillStarts[skillBranch]+skillSelection;rusticPlate(98,208,216,25,skillAvailable(&progression,id));
    rusticCenter(skillOwned(&progression,id)?"UNLOCKED":skillAvailable(&progression,id)?"UNLOCK / A":"LOCKED / NEED POINTS",98,216,216,.44f,rusticCream());
}
static void drawRewardTop(void){
    rusticSky();rusticPlate(28,30,344,172,true);char buf[64];
    snprintf(buf,sizeof buf,"WAVE %d CLEARED",g.wave);rusticCenter(buf,28,344,54,1.f,rusticCream());
    snprintf(buf,sizeof buf,"+%d SKILL POINT%s",g.wave%5==0?2:1,g.wave%5==0?"S":"");rusticCenter(buf,28,344,90,.64f,rusticGold());
    rusticCenter(rushWave(g.wave+1)?"NEXT: RUSH WAVE":"SELECT ONE RUN REWARD",28,344,124,.64f,rusticCream());
    rusticCenter("SMALL RESERVE REFILL INCLUDED",28,344,166,.4f,rusticMuted());
}
static void drawRewardBottom(void){
    rusticWood(320,240);rusticCenter("CHOOSE A REWARD",0,320,21,.8f,rusticCream());
    for(int i=0;i<3;i++){int y=66+42*i;rusticPlate(10,y,300,37,i==rewardSelection);drawText(rewardNames[i],22,y+5,.62f,rusticGold());drawText(rewardDetails[i],22,y+22,.37f,rusticCream());}
    rusticCenter("A / ENTER / TAP: CONTINUE",0,320,211,.4f,rusticCream());
}
static void drawGearPanel(void){
    const char *const names[]={"ARCANE PROJECTOR","BLAST CHARGE","FLAME ORB","REPAIR BARRICADE","DODGE"};
    const int vals[]={g.projectorEnergy,g.blastCharges,g.flameOrbs,g.materials,(int)ceilf(g.dodgeCd)};
    const int ids[]={SK_ARSENAL,SK_BLAST,SK_FLAME,-1,SK_DODGE};
    for(int i=0;i<5;i++){
        int y=73+i*24;hudPanel(6,y,308,22,false);
        bool owned=ids[i]<0||hasSkill(ids[i]);char buf[40];
        drawText(names[i],12,y+5,.48f,owned?rusticCream():rusticMuted());
        if(!owned)snprintf(buf,sizeof buf,"LOCKED");
        else if(i==4)snprintf(buf,sizeof buf,g.dodgeCd>0?"%ds":"READY",vals[i]);
        else snprintf(buf,sizeof buf,"%d",vals[i]);
        drawText(buf,202,y+6,.42f,owned?rusticGold():rusticMuted());
        drawText("USE",270,y+6,.42f,rusticCream());
    }
}
