#pragma once
/* All unordered pairs of the nine naturally spawning kinds, in triangular
 * order. The sprite atlas and the index use this exact stable recipe ID. */
#define FUSION_PARENT_COUNT 9
#define FUSION_RECIPE_COUNT 45
#define FUSION_TITAN_ID 17
enum { FF_SPIT=1,FF_CALL=2,FF_LUNGE=4,FF_PULSE=8,FF_REGEN=16,FF_STALK=32,FF_VOLLEY=64,FF_REGEN_PLUS=128 };
typedef struct {
    const char *name,*trait;
    unsigned char a,b,flags,hpBonus,armor;
    float speed,body,cooldown;
} FusionDef;
static const FusionDef fusionDefs[FUSION_RECIPE_COUNT]={
    {"CONFLUX","STURDY",0,0,0,3,1,0.92f,1.22f,3.20f},
    {"DASHER","QUICK LUNGE",0,1,4,2,0,1.28f,1.03f,3.20f},
    {"BULWARK","HEAVY ARMOR",0,2,0,7,3,0.72f,1.48f,4.00f},
    {"SPORECASTER","RANGED ORBS",0,3,1,3,0,0.90f,1.15f,2.80f},
    {"LOWLING","LOW PROFILE",0,4,32,2,0,1.04f,0.86f,3.00f},
    {"BELLWALKER","RALLY CALL",0,5,2,3,0,0.94f,1.10f,3.20f},
    {"SENTINEL","ARMOR",0,6,0,5,4,0.84f,1.24f,4.00f},
    {"SIPHON","POOL REGEN",0,7,16,3,0,1.14f,1.06f,3.20f},
    {"CINDER HUSK","SHORT PULSE",0,8,8,5,2,0.81f,1.30f,4.00f},
    {"BLITZER","FAST LUNGE",1,1,4,2,0,1.65f,0.96f,2.40f},
    {"RAMMER","HEAVY CHARGE",1,2,4,7,2,1.04f,1.42f,3.60f},
    {"FALCON","QUICK ORBS",1,3,1,3,0,1.37f,0.99f,2.10f},
    {"SKITTER","LOW LUNGE",1,4,36,2,0,1.49f,0.82f,2.80f},
    {"SIREN","SWIFT CALL",1,5,2,3,0,1.36f,1.02f,2.70f},
    {"RAIDER","ARMORED DASH",1,6,4,5,3,1.18f,1.15f,3.10f},
    {"VELOCITE","SWIFT REGEN",1,7,16,3,0,1.56f,0.95f,2.00f},
    {"VOLT HUSK","ARMORED DASH",1,8,4,6,2,1.12f,1.24f,3.40f},
    {"REACTOR TITAN","BOSS: PULSE + DASH",2,2,12,18,4,0.90f,1.92f,2.10f},
    {"SIEGE","THREE ORBS",2,3,65,8,2,0.68f,1.51f,3.70f},
    {"ANCHOR","LOW ARMOR",2,4,32,8,3,0.65f,1.34f,4.00f},
    {"WAR HORN","CALL + PULSE",2,5,10,7,2,0.78f,1.46f,4.20f},
    {"BASTION","THICK ARMOR",2,6,0,11,6,0.63f,1.55f,4.30f},
    {"RESERVOIR","REGEN + PULSE",2,7,24,9,2,0.78f,1.44f,3.80f},
    {"COLOSSUS","HEAVY PULSE",2,8,8,12,4,0.65f,1.63f,4.30f},
    {"CASCADE","THREE ORBS",3,3,65,5,0,0.84f,1.22f,2.20f},
    {"MISTLING","LOW ORBS",3,4,33,3,0,0.92f,0.90f,2.70f},
    {"ECHOCAST","ORBS + CALL",3,5,3,4,0,0.94f,1.15f,3.10f},
    {"WARDCAST","ARMORED ORBS",3,6,1,6,4,0.78f,1.24f,3.10f},
    {"SPRING","REGEN + ORBS",3,7,17,4,0,1.10f,1.11f,2.50f},
    {"FUME SHELL","ARMORED VOLLEY",3,8,65,7,2,0.75f,1.36f,3.50f},
    {"SHADE","LOW + SPEED",4,4,32,2,0,1.23f,0.78f,3.10f},
    {"WHISPER","LOW CALL",4,5,34,3,0,1.04f,0.87f,3.40f},
    {"CRAG","LOW ARMOR",4,6,32,5,4,0.77f,0.98f,4.00f},
    {"SLIPSTREAM","LOW REGEN",4,7,48,3,0,1.24f,0.83f,2.20f},
    {"DUST HUSK","LOW PULSE",4,8,40,5,2,0.82f,1.02f,3.60f},
    {"CHORUS","CALL + PULSE",5,5,10,5,0,0.87f,1.26f,3.20f},
    {"GONG","ARMORED CALL",5,6,2,6,4,0.79f,1.26f,3.80f},
    {"HARMONIC","CALL + REGEN",5,7,18,4,0,1.08f,1.12f,2.70f},
    {"RESONATOR","CALL + PULSE",5,8,10,7,3,0.77f,1.34f,3.50f},
    {"MONOLITH","MAX ARMOR",6,6,0,10,7,0.65f,1.43f,4.50f},
    {"LOCKJAW","ARMORED REGEN",6,7,16,6,5,0.89f,1.23f,3.00f},
    {"AEGIS","ARMOR + PULSE",6,8,8,9,6,0.68f,1.42f,4.00f},
    {"SIPHON PRIME","DOUBLE REGEN",7,7,144,6,0,1.25f,1.17f,1.80f},
    {"RECLAIMER","REGEN + ARMOR",7,8,16,7,3,0.87f,1.30f,2.60f},
    {"VAULT","HEAVY PULSE",8,8,8,11,5,0.67f,1.47f,3.70f},
};
static inline int fusionRecipeIndex(int a,int b){
    if(a<0||b<0||a>=FUSION_PARENT_COUNT||b>=FUSION_PARENT_COUNT)return -1;
    if(a>b){int t=a;a=b;b=t;}
    return a*FUSION_PARENT_COUNT-a*(a-1)/2+b-a;
}
static inline const FusionDef *fusionDef(int recipe){
    return &fusionDefs[recipe>=0&&recipe<FUSION_RECIPE_COUNT?recipe:0];
}
