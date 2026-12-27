#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "run_checkpoint.h"
typedef enum { DIFF_EASY, DIFF_NORMAL, DIFF_HARD, DIFF_COUNT } Difficulty;
static const char *const difficultyNames[]={"EASY","NORMAL","HARD"};
enum {SK_PRECISION,SK_RELOAD,SK_MELEE,SK_ARSENAL,SK_BLAST,SK_FLAME,SK_AMMO,
      SK_SPEED,SK_STEALTH,SK_DODGE,SK_EXPOSURE,SK_STAIRS,
      SK_FORTIFY,SK_SCAVENGE,SK_MEDIC,SK_BAG,SK_RESIST,SK_SPIRIT,SK_SENSES,SK_LIMIT,SK_INNER,SK_ODDS,SK_ASCENDED,SK_COUNT};
typedef struct {const char *name,*detail;int cost,prereq;} Skill;
static const Skill skills[SK_COUNT]={
    {"PRECISION","+5% RANGED DAMAGE",1,-1},
    {"QUICK HANDS","5% FASTER RELOADS",2,SK_PRECISION},
    {"MELEE MASTERY","+5% MELEE DAMAGE",2,SK_PRECISION},
    {"EXPANDED ARSENAL","RARE ARCANE PROJECTOR",3,SK_RELOAD},
    {"BLAST CHARGE","ARCANE AREA ITEM DROPS",3,SK_ARSENAL},
    {"FLAME ORB","MAGIC FLAME ITEM DROPS",3,SK_ARSENAL},
    {"DEEP POCKETS","+5% AMMO CAPACITY",2,SK_MELEE},
    {"ENDURANCE","+5% MOVEMENT SPEED",1,-1},
    {"LIGHT STEPS","10% LESS FOOTSTEP NOISE",2,SK_SPEED},
    {"QUICK REFLEXES","UNLOCK SHORT DODGE",3,SK_SPEED},
    {"RESIST FALLOUT","10% SLOWER EXPOSURE",2,SK_STEALTH},
    {"ESCAPE ARTIST","LONGER STAIR GRACE",2,SK_DODGE},
    {"FORTIFICATION","+10% BARRICADE STRENGTH",1,-1},
    {"SCAVENGER","+5% SUPPLY FIND CHANCE",2,SK_FORTIFY},
    {"MEDICAL TRAINING","SHORTER HEAL COOLDOWN",2,SK_FORTIFY},
    {"BIGGER BACKPACK","+1 HEALING ITEM",3,SK_SCAVENGE},
    {"RESILIENCE","5% CHANCE TO BLOCK DAMAGE",3,SK_MEDIC},
    {"FIGHTING SPIRIT","+5% ALL DAMAGE",2,-1},
    {"HEIGHTENED SENSES","LONGER INFECTED WARNING",2,SK_SPIRIT},
    {"LIMIT BREAKER","+5% MOVEMENT SPEED",3,SK_SPIRIT},
    {"INNER ENERGY","+20% MELEE KNOCKBACK",3,SK_LIMIT},
    {"AGAINST ALL ODDS","LONGER HIT RECOVERY AT LOW LIFE",3,SK_SENSES},
    {"ASCENDED SURVIVOR","UNLOCK SAIYGEN TRANSFORMATION",5,SK_ODDS}
};
typedef struct {uint32_t magic,points,unlocked,difficulty,checksum;} Progression;
#define PROGRESS_MAGIC 0x5a415038u
static inline bool skillOwned(const Progression *p,int id){return id>=0&&id<SK_COUNT&&(p->unlocked&(1u<<id))!=0;}
static inline bool skillAvailable(const Progression *p,int id){
    return id>=0&&id<SK_COUNT&&!skillOwned(p,id)&&(skills[id].prereq<0||skillOwned(p,skills[id].prereq))&&p->points>=(unsigned)skills[id].cost;
}
static inline bool skillPurchase(Progression *p,int id){
    if(!skillAvailable(p,id))return false;
    p->points-=skills[id].cost;p->unlocked|=1u<<id;return true;
}
static inline void skillEarn(Progression *p,unsigned n){if(p->points<1000000)p->points+=n;if(p->points>1000000)p->points=1000000;}
static inline uint32_t progressChecksum(const Progression *p){
    return (p->magic*16777619u)^(p->points*2246822519u)^(p->unlocked*3266489917u)^(p->difficulty*668265263u);
}
static inline bool progressRead(const char *path,Progression *p){
    FILE *f=fopen(path,"rb");if(!f)return false;Progression t;
    bool ok=fread(&t,sizeof t,1,f)==1&&fgetc(f)==EOF&&!ferror(f);fclose(f);
    if(!ok||t.magic!=PROGRESS_MAGIC||t.points>1000000||t.difficulty>=DIFF_COUNT||
       t.unlocked>=(1u<<SK_COUNT)||t.checksum!=progressChecksum(&t))return false;
    for(int i=0;i<SK_COUNT;i++)if(skillOwned(&t,i)&&skills[i].prereq>=0&&!skillOwned(&t,skills[i].prereq))return false;
    *p=t;return true;
}
static inline bool progressLoad(const char *path,Progression *p){
    char tmp[2048],bak[2048];*p=(Progression){.difficulty=DIFF_NORMAL};
    return runPaths(path,tmp,bak)&&(progressRead(path,p)||progressRead(bak,p));
}
static inline bool progressSave(const char *path,Progression p){
    char tmp[2048],bak[2048];if(!runPaths(path,tmp,bak))return false;
    p.magic=PROGRESS_MAGIC;p.checksum=progressChecksum(&p);FILE *f=fopen(tmp,"wb");if(!f)return false;
    bool ok=fwrite(&p,sizeof p,1,f)==1&&fflush(f)==0;if(fclose(f))ok=false;
    if(!ok){remove(tmp);return false;}
    Progression old;
    if(progressRead(path,&old)){remove(bak);if(rename(path,bak)){remove(tmp);return false;}}
    else if(remove(path)&&errno!=ENOENT){remove(tmp);return false;}
    if(rename(tmp,path)){rename(bak,path);remove(tmp);return false;}remove(bak);return true;
}
