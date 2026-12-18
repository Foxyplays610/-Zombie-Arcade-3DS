#pragma once
#define CULT_COUNT 5
#define CULT_PAGES ((CULT_COUNT+BESTIARY_PER_PAGE-1)/BESTIARY_PER_PAGE)
static const char *cultNames[CULT_COUNT]={"INITIATE","DISCIPLE","ZEALOT","WARDEN","HIGH PRIEST"};
static const BestiaryNotes cultNotes[CULT_COUNT]={
 {"CLOSE CONTACT / WANDERING","Plain purple marks the lowest rank.","They drift through the empty pews."},
 {"FAST PURSUIT","Silver trim marks sworn Disciples.","They answer disturbances quickly."},
 {"RANGED ORB / CLOSE CONTACT","Crimson sashes mark the Zealots.","Their parasite casts luminous spores."},
 {"ARMORED / CLOSE CONTACT","Gold plates mark the temple guard.","They shelter beneath heavy robes."},
 {"TRIPLE ORBS / RALLY / ARMOR","A golden crown marks the High Priest.","His call awakens nearby followers."}
};
static int cultRankForWave(int wave,int roll,bool boss,bool first){
    if(boss)return 5;
    int cap=wave<1?1:wave>4?4:wave;
    return first?cap:1+roll%cap;
}
