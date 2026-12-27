"""Compile the actual shared crate and powerup functions with scripted random rolls."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / "source/main.c").read_text()
def function(name):
    m = re.search(r"^static [^\n]*\b" + name + r"\([^;\n]*\)\s*\{", src, re.M)
    assert m, name
    pos = m.end()
    depth = 1
    while depth:
        depth += (src[pos] == "{") - (src[pos] == "}")
        pos += 1
    return src[m.start():pos]

loot_enum = re.search(r"enum \{ LOOT_NONE.*?\};", src).group()
power_enum = re.search(r"typedef enum \{\s*PU_SPREAD,.*?\} PowerType;", src, re.S).group()
stub = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "round_progress.h"
typedef uint8_t u8;
enum {HIGHWAY_MAP=4,DIRT_ROAD_MAP=5,FOREST_MAP=6,DUNGEON_MAP=7,
      FOREST_COLS=72,DIRT_COLS=56,G_PISTOL=0,G_SHOTGUN=1,G_SMG=2,G_RIFT=3,
      DIFF_EASY=0,DIFF_NORMAL=1,DIFF_HARD=2,
      SK_SCAVENGE=1,SK_ARSENAL,SK_BLAST,SK_FLAME,ST_LOG,
      SFX_MENU_CONFIRM,SFX_LEVEL,GEAR_CAP=6,MATERIAL_CAP=12,PROJECTOR_ENERGY=500,MAX_PICKUPS=16};
'''
stub += loot_enum + "\n" + power_enum + r'''
typedef struct {float x,y,life; PowerType type; bool active;} Pickup;
struct {int difficulty,projectorEnergy,blastCharges,flameOrbs,materials,medkits,bandages,supplies,damageUpgrade,loreSelected,loreRead,state;
 bool silencer,quietShoes,owned[4],openedCrates[54][72];int mag[4],ammo[4];u8 crateReward[54][72]; Pickup pickups[MAX_PICKUPS];} g;
static const struct{int mag;} GUNS[4]={{12},{6},{24},{20}};
static int currentMap,bottomTab,col0,row0,lastNotice;
static bool hospital,shelter,scavenger;
static int rolls[16],numRolls,rollPos;
static int nextRand(void){assert(rollPos<numRolls);return rolls[rollPos++];}
#define rand() nextRand()
static float frand(void){return 0.0f;}
static bool hospitalStairAction(void){return false;}
static int nearestPickup(int r){(void)r;return -1;}
static void collectPickup(Pickup *p){(void)p;}
static bool interactEgg(void){return false;}
static int crateEggBonus(void){return LOOT_NONE;}
static bool safeAction(void){return false;}
static int nearLore(void){return -1;}
static struct{int archiveId;} logEntry;
static const void *unused; /* log shape is sufficient for compilation */
#define loreLog(i) (&logEntry)
static void contextUnlock(int *p,int id){(void)p;(void)id;}
static void recoverContextLog(int i){(void)i;}
static bool nearestCrate(int *c,int *r){if(g.openedCrates[row0][col0])return false;*c=col0;*r=row0;return true;}
static bool hospitalInside(int c,int r){(void)c;(void)r;return hospital;}
static bool safeInterior(int c,int r){(void)c;(void)r;return shelter;}
static bool hasSkill(int id){return id==SK_SCAVENGE&&scavenger;}
static void notice(int n){lastNotice=n;}
static void audioPlaySfx(int s){(void)s;}
static int bagCapacity(void){return 7;}
static int chooseAmmoKind(void){return G_PISTOL;}
static void addAmmo(int k,int n){(void)k;(void)n;}
static int ammoNotice(int k){return LOOT_PISTOL_AMMO+k;}
static bool safeDropPosition(float*x,float*y){(void)x;(void)y;return true;}
'''
test = r'''
static void clear(int map,int c,int r,int difficulty){
    memset(&g,0,sizeof g);currentMap=map;col0=c;row0=r;g.difficulty=difficulty;
    hospital=shelter=scavenger=false;lastNotice=0;numRolls=rollPos=0;
}
static void push(int n){rolls[numRolls++]=n;}
static void crateRoll(int first,bool districtRandom,int district,int gate){
    push(first);if(districtRandom)push(district);push(99);push(99);push(gate);
}
int main(void){
    /* Every medical area and generic crate, all difficulties and skill states.
       Out of ten otherwise-successful healing candidates, exactly one remains. */
    const int maps[]={0,0,0,1,2,3,4,5,6,7};
    const int cols[]={5,60,34,5,5,5,5,5,5,5};
    const int rows[]={15,8,25,10,25,25,15,15,15,15};
    for(int area=0;area<10;area++)for(int diff=0;diff<3;diff++)for(int skill=0;skill<2;skill++)
        for(int med=0;med<2;med++){
            int kept=0;
            for(int gate=0;gate<10;gate++){
                clear(maps[area],cols[area],rows[area],diff);
                hospital=area==1;shelter=area==3;scavenger=skill;
                bool district=area!=0&&area!=5&&area!=9;
                crateRoll(med?3:4,district,med,gate);
                searchContainer();
                assert(rollPos==numRolls&&g.openedCrates[row0][col0]);
                if(g.medkits+g.bandages){kept++;assert(g.supplies==1);}
                else assert(lastNotice==LOOT_CRATE_EMPTY&&g.supplies==0);
            }
            assert(kept==1);
        }
    // Duplicated upgrades are also filtered.
    for(int gear=0;gear<2;gear++)for(int gate=0;gate<10;gate++){
        clear(0,5,15,DIFF_NORMAL);g.silencer=gear==0;g.quietShoes=gear==1;
        crateRoll(gear,false,0,gate);searchContainer();
        assert(g.medkits+g.bandages==(gate==0));
        assert(rollPos==numRolls);
    }
    // Full bag retries preserve the already selected rare heal without rerolling.
    clear(0,5,15,DIFF_NORMAL);g.bandages=7;crateRoll(3,false,0,0);
    searchContainer();assert(!g.openedCrates[row0][col0]&&lastNotice==LOOT_BAGFULL);
    assert(g.crateReward[row0][col0]==LOOT_MEDKIT&&rollPos==numRolls);
    g.bandages=6;searchContainer();assert(g.medkits==1&&g.openedCrates[row0][col0]&&rollPos==numRolls);
    // Nonhealing crate loot does not take another random roll.
    clear(0,5,15,DIFF_NORMAL);push(2);push(99);push(99);
    searchContainer();assert(g.damageUpgrade==1&&rollPos==numRolls);
    for(int gate=0;gate<10;gate++){
        clear(0,5,15,DIFF_NORMAL);push(PU_LIFE);push(gate);
        dropPickup(50,50);assert(g.pickups[0].active==(gate==0));
        if(gate==0)assert(g.pickups[0].type==PU_LIFE);
        assert(rollPos==numRolls);
    }
    clear(0,5,15,DIFF_NORMAL);push(PU_SHIELD);dropPickup(50,50);
    assert(g.pickups[0].active&&g.pickups[0].type==PU_SHIELD&&rollPos==numRolls);
    puts("v80.1: one in ten final healing candidates, all map sources/difficulties, scavenger, duplicates, cached retries, Extra Life and unchanged other loot passed.");
}
'''
with tempfile.TemporaryDirectory() as d:
    c = Path(d) / "healing.c"
    exe = Path(d) / "healing"
    c.write_text(stub+"\n"+"\n".join(function(n) for n in ("searchContainer","randomPower","dropPickup"))+test)
    subprocess.run(["cc","-std=c11","-O2","-I"+str(root/"source"),str(c),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
