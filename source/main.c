// Zombie Arcade 3DS - original top-down twin-stick shooter (homebrew)
// Controls: Circle Pad = move | ABXY = shoot (Y left, A right, X up, B down)
//           C-Stick (New 3DS) = shoot any direction | L/R (or ZL/ZR) = swing melee
//           D-pad Up = interact, Down = reload, Left = swap gun, Right = flashlight
//           START = pause (quit from title); SELECT = restart after game over
#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include "seasonal.h"
#ifdef ZA_PC
#define ZA_SAVE_PATH(name) pcSavePath(name)
#define ZA_SAVE_DIR() ((void)0)
#else
#define ZA_SAVE_PATH(name) "sdmc:/3ds/" name
#define ZA_SAVE_DIR() mkdir("sdmc:/3ds",0777)
#endif
#include "audio.h"
#include "movement.h"
#define ART32_IDS_ONLY
#include "art32.h"
#include "art32_texture.h"
#include "yard_texture.h"
#include "ground_zero_texture.h"
#include "dirt_road_texture.h"
#include "forest_texture.h"
#include "fusion_texture.h"
#include "weapon_texture.h"
#include "divine_texture.h"
#include "cathedral_texture.h"
#include "legacy_texture.h"
#include "hospital_texture.h"
#include "traveler_map_texture.h"
#include "sprite_extra_texture.h"
#include "legacy_history.h"

#define TOP_W 400
#define TOP_H 240
#define MAX_BULLETS 96
#define MAX_ZOMBIES 80
#define MAX_PICKUPS 16

#define PLAYER_SPEED 121.0f
#define PLAYER_RADIUS 5.5f
#define BULLET_SPEED 320.0f
#define PI_F 3.14159265f

#define MAG_SIZE 24            // one "magazine" = 24 trigger pulls
#define TIMESTOP_SECONDS 10.0f
#define CONFUSE_SECONDS 20.0f
#define WEAPON_SECONDS 25.0f
#define SWING_TIME 0.15f
#define BASE_MAP_COLS 56
#define BASE_MAP_ROWS 36
#define MAP_COLS 72  // backing storage includes the new eastern district
#define MAP_ROWS 54  // upper floor is a sealed virtual region
#define TILE_SIZE 20
#define MAIN_LEVELS 5
#define HIGHWAY_MAP 4
#define DIRT_ROAD_MAP 5
#define FOREST_MAP 6
#define DUNGEON_MAP 7
#define TOTAL_MAPS 8
#define HIGHWAY_COLS 72
#define HIGHWAY_ROWS 22
#define DIRT_COLS 32
#define DIRT_ROWS 46
#define FOREST_COLS 64
#define FOREST_ROWS 30
static char MAPS[TOTAL_MAPS][MAP_ROWS][MAP_COLS+1];
static int currentMap=0, selectedLevel=0, menuSelection=0, pauseSelection=0;
#include "menu_ui.h"
static bool safeBarricaded=false;
static float barricadeHp=0;
static int mapCols(void){return currentMap==0?MAP_COLS:currentMap==HIGHWAY_MAP?HIGHWAY_COLS:currentMap==DIRT_ROAD_MAP?DIRT_COLS:currentMap==FOREST_MAP?FOREST_COLS:BASE_MAP_COLS;}
static int mapRows(void){return currentMap==0?MAP_ROWS:currentMap==HIGHWAY_MAP?HIGHWAY_ROWS:currentMap==DIRT_ROAD_MAP?DIRT_ROWS:currentMap==FOREST_MAP?FOREST_ROWS:BASE_MAP_ROWS;}
#define SAFE_COL 8
#define SAFE_ROW 24
static int safeCol(void){return currentMap==1?49:SAFE_COL;}
static int safeRow(void){return currentMap==1?25:SAFE_ROW;}
static bool hasShelter(void){return currentMap<=1;}
static bool safeInterior(int col,int row){
    if(currentMap==1)return col>=46&&col<=52&&row>=26&&row<=32;
    return currentMap==0&&col>=4&&col<=12&&row>=25&&row<=32;
}
static void mapRect(int map,int x0,int y0,int x1,int y1,char tile) {
    for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++)
        if(x>=0&&x<MAP_COLS&&y>=0&&y<MAP_ROWS) MAPS[map][y][x]=tile;
}
// Hand-built town. Tiles are always the single source of collision truth.
static void building(int x0,int y0,int x1,int y1,int entrance,int north,char floor) {
    mapRect(0,x0,y0,x1,y1,'#');
    mapRect(0,x0+1,y0+1,x1-1,y1-1,floor);
    MAPS[0][north?y0:y1][entrance]='D';
    // Ordinary entrances have two adjacent clear threshold tiles; the safehouse
    // intentionally retains its single barricadable entrance.
    if(floor!='R'&&entrance+1<x1)MAPS[0][north?y0:y1][entrance+1]='D';
    int winY=north?y1:y0;
    MAPS[0][winY][x0+2]='W'; MAPS[0][winY][x1-2]='W';
}
static void buildOutskirts(void) {
    // Roads connect every district and leave 2+ tiles of sidewalk/forecourt.
    mapRect(0,25,1,30,34,'='); mapRect(0,1,16,54,20,'=');
    mapRect(0,24,1,24,34,'s'); mapRect(0,31,1,31,34,'s');
    mapRect(0,1,15,23,15,'s'); mapRect(0,32,15,54,15,'s');
    mapRect(0,1,21,23,21,'s'); mapRect(0,32,21,54,21,'s');
    mapRect(0,1,10,23,10,'=');mapRect(0,13,1,14,14,'=');
    // Residential blocks and a fenced community garden with two openings.
    building(2,2,11,8,6,0,'i'); building(16,2,23,8,19,0,'i');
    MAPS[0][4][3]='B';MAPS[0][3][10]='S';MAPS[0][6][9]='C';MAPS[0][6][3]='C';
    MAPS[0][4][17]='B';MAPS[0][3][22]='S';MAPS[0][6][21]='C';
    mapRect(0,2,12,10,12,'F');mapRect(0,2,12,2,14,'F');mapRect(0,10,12,10,14,'F');
    MAPS[0][12][6]='.';MAPS[0][13][4]='T';MAPS[0][13][8]='T';
    MAPS[0][13][19]='T';MAPS[0][13][22]='T';MAPS[0][12][17]='C';
    // Police station: three obvious, wide walk-through entrances. Only the
    // compact northeast armory is locked, NOT the whole eastern wing.
    building(33,2,53,12,42,0,'i');
    mapRect(0,41,12,43,12,'D');  // main south entrance, three tiles wide
    mapRect(0,33,6,33,7,'D');    // west side entrance
    mapRect(0,53,9,53,10,'D');   // east side entrance into the public lobby
    mapRect(0,45,3,45,7,'#');mapRect(0,45,7,52,7,'#');
    MAPS[0][7][49]='A';        // armory alone unlocks at wave three
    mapRect(0,35,4,38,4,'S');mapRect(0,35,9,38,9,'S');
    MAPS[0][5][39]='C';MAPS[0][10][34]='C';MAPS[0][10][39]='C';
    MAPS[0][4][47]='C';MAPS[0][10][50]='C';MAPS[0][4][52]='S';
    mapRect(0,41,10,43,11,'i');  // unobstructed approach from the main entrance
    mapRect(0,33,13,53,14,'s');
    // Barricadable safehouse, adjoining garden and second residence.
    building(3,24,13,33,SAFE_COL,1,'R');MAPS[0][SAFE_ROW][SAFE_COL]='E';
    MAPS[0][31][5]='B';MAPS[0][30][4]='B';MAPS[0][26][11]='S';MAPS[0][29][4]='C';MAPS[0][29][11]='C';
    building(16,24,23,33,19,1,'i');
    MAPS[0][30][17]='B';MAPS[0][26][22]='S';MAPS[0][31][21]='C';
    MAPS[0][23][3]='T';MAPS[0][23][13]='T';MAPS[0][23][16]='T';
    // Market, stocked aisles with passable ends, convenience store/gas.
    building(33,24,42,33,37,1,'i');
    mapRect(0,35,27,35,30,'S');mapRect(0,39,27,39,30,'S');
    MAPS[0][31][34]='C';MAPS[0][31][40]='C';MAPS[0][25][41]='C';
    building(45,25,53,33,49,1,'i');
    MAPS[0][27][46]='S';MAPS[0][27][52]='S';MAPS[0][31][46]='C';MAPS[0][31][52]='C';
    mapRect(0,44,22,54,24,'s');
    MAPS[0][22][46]='P';MAPS[0][22][49]='P';MAPS[0][22][52]='P';
    // Wreck silhouettes occupy EXACTLY their collision footprints (4x2).
    mapRect(0,33,17,36,18,'V');mapRect(0,18,17,21,18,'V');
    MAPS[0][22][15]='C';MAPS[0][14][36]='C';MAPS[0][13][50]='T';
}
// The Abandoned Yard: a looped industrial complex with clear, multiple exits.
static void yardBuilding(int x0,int y0,int x1,int y1){
    mapRect(1,x0,y0,x1,y1,'#');
    mapRect(1,x0+1,y0+1,x1-1,y1-1,'j');
    for(int c=x0+2;c<x1;c+=4)MAPS[1][y0][c]='W';
}
static void buildYard(void){
    mapRect(1,1,1,54,34,'k');       // cracked loading apron
    mapRect(1,24,1,30,34,'q');      // central freight avenue
    mapRect(1,26,1,26,34,'v');
    mapRect(1,1,18,54,20,'q');
    mapRect(1,1,19,54,19,'r');      // freight spur, rails are WALKABLE
    MAPS[1][19][26]='r';
    // Northwest receiving warehouse, broad roller openings on two facades.
    yardBuilding(2,2,20,13);
    mapRect(1,8,13,11,13,'D');mapRect(1,20,7,20,9,'D');
    mapRect(1,5,4,9,4,'S');mapRect(1,13,4,17,4,'S');
    mapRect(1,4,9,6,9,'H');mapRect(1,15,10,17,10,'H');
    MAPS[1][6][5]='C';MAPS[1][11][5]='C';MAPS[1][6][17]='C';MAPS[1][11][18]='C';
    mapRect(1,8,11,11,12,'M');
    // Dispatch depot: public lobby and a compact locked equipment cage.
    yardBuilding(34,2,53,12);
    mapRect(1,42,12,45,12,'D');mapRect(1,34,6,34,8,'D');mapRect(1,53,9,53,10,'D');
    mapRect(1,47,3,47,7,'F');mapRect(1,47,7,52,7,'F');MAPS[1][7][50]='A';
    mapRect(1,37,4,40,4,'H');mapRect(1,37,9,39,9,'S');
    MAPS[1][5][43]='C';MAPS[1][10][40]='C';MAPS[1][9][49]='C';MAPS[1][4][49]='C';
    mapRect(1,42,10,45,11,'M');
    // Freight container stacks, each with walk-around lanes (no solid overlays).
    mapRect(1,3,15,8,16,'U');mapRect(1,11,15,16,16,'J');
    mapRect(1,3,22,8,23,'K');mapRect(1,11,22,16,23,'U');
    mapRect(1,35,15,40,16,'J');mapRect(1,44,15,49,16,'U');
    mapRect(1,34,21,39,22,'K');mapRect(1,44,21,49,22,'J');
    MAPS[1][17][7]='C';MAPS[1][17][15]='L';MAPS[1][21][6]='C';
    MAPS[1][17][39]='C';MAPS[1][17][48]='L';MAPS[1][23][38]='C';
    // Fabrication workshop, two ways in and an interconnected work floor.
    yardBuilding(2,25,21,33);
    mapRect(1,9,25,12,25,'D');mapRect(1,21,28,21,30,'D');
    mapRect(1,5,27,7,27,'H');mapRect(1,16,29,18,29,'H');
    MAPS[1][29][4]='C';MAPS[1][31][9]='C';MAPS[1][27][17]='C';
    mapRect(1,11,28,13,30,'M');
    // Maintenance garage & medical shelter, a single barricadable office door.
    yardBuilding(31,25,41,33);mapRect(1,35,25,37,25,'D');mapRect(1,41,28,41,29,'D');
    MAPS[1][27][33]='H';MAPS[1][31][39]='H';MAPS[1][29][33]='C';MAPS[1][31][36]='C';
    yardBuilding(45,25,53,33);mapRect(1,46,26,52,32,'R');MAPS[1][25][49]='E';
    MAPS[1][27][46]='C';MAPS[1][31][52]='C';MAPS[1][30][46]='B';MAPS[1][30][52]='S';
    // A few isolated fencing segments create cover without cutting off districts.
    mapRect(1,22,3,22,8,'F');mapRect(1,32,3,32,8,'F');mapRect(1,22,21,22,23,'F');
    MAPS[1][14][23]='L';MAPS[1][23][31]='L';MAPS[1][31][24]='C';
    // Wrecked service truck beside the rail line, exact 4x2 footprint.
    mapRect(1,27,10,30,11,'V');
}
#include "ground_zero_map.h"
#include "cathedral_map.h"
#include "outskirts_map.h"
#include "lore_catalog.h"
#include "dungeon_map.h"
#include "route_map.h"
#include "traveler_map.h"
static void buildMaps(void) {
    for(int m=0;m<TOTAL_MAPS;m++) {
        int cols=m==0?TOWN_COLS:m==HIGHWAY_MAP?HIGHWAY_COLS:m==DIRT_ROAD_MAP?DIRT_COLS:m==FOREST_MAP?FOREST_COLS:BASE_MAP_COLS,rows=m==0?TOWN_ROWS:m==HIGHWAY_MAP?HIGHWAY_ROWS:m==DIRT_ROAD_MAP?DIRT_ROWS:m==FOREST_MAP?FOREST_ROWS:BASE_MAP_ROWS;
        for(int y=0;y<MAP_ROWS;y++) {
            for(int x=0;x<MAP_COLS;x++) MAPS[m][y][x]=m==0&&y>=TOWN_ROWS?'~':(x==0||y==0||x>=cols-1||y>=rows-1)?'#':'.';
            MAPS[m][y][MAP_COLS]=0;
        }
        if(m==0){buildOutskirts();buildHospital();buildResidentialUpper();}else if(m==1)buildYard();else if(m==2)buildGroundZero();else if(m==3)buildCathedral();else if(m==HIGHWAY_MAP)buildHighway();else if(m==DIRT_ROAD_MAP)buildDirtRoad();else if(m==FOREST_MAP)buildForest();else buildDungeon();
    }
    buildRouteGates();
}
static bool soundEnabled=true;
#define SEASON_PREF_PATH ZA_SAVE_PATH("zombiearcade.season")
static int seasonMode=SEASON_AUTO;
static SeasonTheme seasonCalendar=SEASON_NONE,seasonActive=SEASON_NONE;
static void refreshSeason(void){
    time_t now=time(NULL);struct tm *local=now==(time_t)-1?NULL:localtime(&now);
    seasonCalendar=local?seasonForDate(local->tm_year+1900,local->tm_mon+1,local->tm_mday):SEASON_NONE;
    seasonActive=seasonResolve(seasonMode,seasonCalendar);
}
static void stepSeason(void){
    seasonMode=(seasonMode+1)%SEASON_MODE_COUNT;
    seasonActive=seasonResolve(seasonMode,seasonCalendar);
#ifdef ZA_PC
    if(pcSmokeRequested())return;
#endif
    ZA_SAVE_DIR();seasonPrefSave(SEASON_PREF_PATH,seasonMode);
}
// Keep the boot ident silent on future launches if sound was toggled off.
// Separate one-byte settings file: existing scores/lore and graphics saves stay compatible.
#define SOUND_PREF_PATH ZA_SAVE_PATH("zombiearcade.sound")
static void loadSoundPref(void){
    FILE *f=fopen(SOUND_PREF_PATH,"rb");if(!f)return;
    int v=fgetc(f);if(v==0||v==1)soundEnabled=v!=0;
    fclose(f);
}
static void toggleSound(void){
    soundEnabled=!soundEnabled;audioSetEnabled(soundEnabled);
    ZA_SAVE_DIR();FILE *f=fopen(SOUND_PREF_PATH,"wb");
    if(f){fputc(soundEnabled?1:0,f);fclose(f);}
}
#include "combat_effects.h"
#include "ketchup_fx.h"
#include "round_progress.h"
#include "run_checkpoint.h"
#include "progression.h"
#include "easter_eggs.h"
static EasterArchive eggs;
static bool eggsDirty=false,eggsError=false;
static int eggSelection=0;
#define EGG_SAVE_PATH ZA_SAVE_PATH("zombiearcade.eggs")
static int skillBranchCount(void){return eggOrbs(&eggs)?4:3;}
static void saveEggs(void){
#ifdef ZA_PC
    if(pcSmokeRequested())return;
#endif
    if(eggsDirty){ZA_SAVE_DIR();eggsError=!eggSave(EGG_SAVE_PATH,eggs);if(!eggsError)eggsDirty=false;}
}
static bool discoverEgg(int id){if(!eggDiscover(&eggs,id))return false;eggsDirty=true;saveEggs();return true;}
static Progression progression={.difficulty=DIFF_NORMAL};
#define PROGRESS_PATH ZA_SAVE_PATH("zombiearcade.skills")
static bool progressDirty=false,progressError=false;
static int skillBranch=0,skillSelection=0,rewardSelection=0;
static bool hasSkill(int id){return (id<SK_SPIRIT||eggOrbs(&eggs))&&skillOwned(&progression,id);}
static void saveProgress(void){
#ifdef ZA_PC
    if(pcSmokeRequested())return;
#endif
    if(progressDirty){ZA_SAVE_DIR();progressError=!progressSave(PROGRESS_PATH,progression);if(!progressError)progressDirty=false;}
}
static void earnSkill(unsigned n){skillEarn(&progression,n);progressDirty=true;saveProgress();}
static KetchupFX ketchupFX;
#include "spitter_anim.h"
static SpitterEffects spitterEffects;
static bool combatEffectsEnabled=false;
static CombatEffects combatEffects;
#define COMBAT_PREF_PATH ZA_SAVE_PATH("zombiearcade.combatfx")
static void restoreDungeonResidue(void);
static void toggleCombatEffects(void){
    combatEffectsEnabled=!combatEffectsEnabled;
    combatClear(&combatEffects);ketchupClear(&ketchupFX);
    if(combatEffectsEnabled)restoreDungeonResidue();
    ZA_SAVE_DIR();combatPrefSave(COMBAT_PREF_PATH,combatEffectsEnabled);
}
static bool secretRoomOpen=false;
static bool survivalMode=false;
static const char *LEVEL_NAMES[TOTAL_MAPS]={"THE OUTSKIRTS","ABANDONED YARD","GROUND ZERO","HOLLOW CATHEDRAL","THE HIGHWAY","THE DIRT ROAD","THE FOREST","THE DUNGEON"};
static bool mapTileBlocked(int col,int row) {
    if (col < 0 || col >= mapCols() || row < 0 || row >= mapRows()) return true;
    char tile = MAPS[currentMap][row][col];
    if(tile==EXIT_TILE)return !routeGateOpen;
    return (currentMap==0&&(tile=='~'||tile=='b'||tile=='f'||tile=='d'))||tile=='#'||tile=='W'||tile=='C'||tile=='B'||tile=='S'||tile=='P'||tile=='T'||tile=='F'||tile=='V'||tile=='U'||tile=='J'||tile=='K'||tile=='H'||tile=='L'||tile=='N'||tile=='O'||(tile=='E'&&safeBarricaded)||(tile=='A'&&!secretRoomOpen);
}
static bool mapBlocked(float x,float y){
    return mapTileBlocked((int)floorf(x/TILE_SIZE),(int)floorf(y/TILE_SIZE));
}

// All moving bodies use the same tile geometry. No decorative/secret-room
// overlay is allowed to create collision that is absent from the map itself.
static bool mapBlockedBody(float x, float y, float radius) {
    // Most bodies occupy one tile or cross a single edge. These cases
    // have exactly the same result as all nine samples, with fewer lookups.
    int c0=(int)floorf((x-radius)/TILE_SIZE),c1=(int)floorf((x+radius)/TILE_SIZE);
    int r0=(int)floorf((y-radius)/TILE_SIZE),r1=(int)floorf((y+radius)/TILE_SIZE);
    if(c0==c1&&r0==r1)return mapTileBlocked(c0,r0);
    if(radius<TILE_SIZE*.5f&&(c0==c1||r0==r1))
        return mapTileBlocked(c0,r0)||mapTileBlocked(c1,r1);
    const float d = radius * 0.70710678f;
    return mapBlocked(x, y) ||
           mapBlocked(x-radius, y) || mapBlocked(x+radius, y) ||
           mapBlocked(x, y-radius) || mapBlocked(x, y+radius) ||
           mapBlocked(x-d, y-d) || mapBlocked(x+d, y-d) ||
           mapBlocked(x-d, y+d) || mapBlocked(x+d, y+d);
}

// Sample the full bullet segment so fast projectiles cannot tunnel through tiles.
static bool lineOfSight(float x0,float y0,float x1,float y1) {
    float dx=x1-x0, dy=y1-y0; int steps=(int)(sqrtf(dx*dx+dy*dy)/5.0f)+1;
    for(int i=1;i<steps;i++){float t=(float)i/(float)steps;if(mapBlocked(x0+dx*t,y0+dy*t))return false;}
    return true;
}
static bool bulletHitsWall(float x0, float y0, float x1, float y1) {
    float dx=x1-x0, dy=y1-y0;
    int steps=(int)(sqrtf(dx*dx+dy*dy)/3.0f)+1;
    for(int s=1;s<=steps;s++) {
        float t=(float)s/(float)steps;
        if(mapBlocked(x0+dx*t,y0+dy*t)) return true;
    }
    return false;
}




// ---------------------------------------------------------------- save data
#define SAVE_PATH ZA_SAVE_PATH("zombiearcade.sav")
#define SAVE_MAGIC 0x5A41524Bu
#define NUM_SCORES 5
#define NAME_CHARS 12
#define NAME_LEN (NAME_CHARS * 3 + 1) // room for UTF-8 from the keyboard

typedef struct { char name[NAME_LEN]; int score; } ScoreEntry;
typedef struct {
    u32 magic;
    char lastName[NAME_LEN];
    ScoreEntry entries[NUM_SCORES];
} SaveData;

static SaveData save;

static void loadSave(void) {
    memset(&save, 0, sizeof save);
    FILE *f = fopen(SAVE_PATH, "rb");
    if (f) {
        SaveData tmp;
        if (fread(&tmp, sizeof tmp, 1, f) == 1 && tmp.magic == SAVE_MAGIC) save = tmp;
        fclose(f);
    }
    save.magic = SAVE_MAGIC;
    save.lastName[NAME_LEN - 1] = 0;
    for (int i = 0; i < NUM_SCORES; i++) {
        save.entries[i].name[NAME_LEN - 1] = 0;
        if (save.entries[i].score < 0) save.entries[i].score = 0;
    }
}

static void writeSave(void) {
    ZA_SAVE_DIR(); // harmless if it already exists
    FILE *f = fopen(SAVE_PATH, "wb");
    if (f) { fwrite(&save, sizeof save, 1, f); fclose(f); }
}

static bool qualifies(int score) {
    return score > 0 && score > save.entries[NUM_SCORES - 1].score;
}

// Returns the new rank (0 = best) or -1 if it didn't make the table.
static int insertScore(const char *name, int score) {
    int r = 0;
    while (r < NUM_SCORES && score <= save.entries[r].score) r++;
    if (r >= NUM_SCORES) return -1;
    for (int i = NUM_SCORES - 1; i > r; i--) save.entries[i] = save.entries[i - 1];
    save.entries[r].score = score;
    snprintf(save.entries[r].name, NAME_LEN, "%s", name);
    snprintf(save.lastName, NAME_LEN, "%s", name);
    return r;
}

// Opens the system keyboard. Must be called outside C3D_FrameBegin/End.
static void askName(char *out) {
    SwkbdState kb;
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, NAME_CHARS);
    swkbdSetHintText(&kb, "New high score! Enter your name");
    swkbdSetValidation(&kb, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);
    if (save.lastName[0]) swkbdSetInitialText(&kb, save.lastName);
    out[0] = 0;
    SwkbdButton btn = swkbdInputText(&kb, out, NAME_LEN);
    if (btn != SWKBD_BUTTON_CONFIRM || !out[0])
        snprintf(out, NAME_LEN, "%s", save.lastName[0] ? save.lastName : "PLAYER");
}

// ---------------------------------------------------------------- powerups
// To add a powerup: add it to this enum (before PU_TIMESTOP so the rare-drop
// reroll still works), then add one line to each of the four tables below.
typedef enum {
    PU_SPREAD, PU_RAPID, PU_BOMB, PU_SHIELD, PU_SPEED, PU_PIERCE, PU_FREEZE,
    PU_DOUBLE, PU_FIRE, PU_MELEE, PU_TIMESTOP, PU_LIFE, PU_COUNT
} PowerType;

static const char *PU_NAME[PU_COUNT] = {
    "SPREAD", "RAPID", "BOMB", "SHIELD", "SPEED", "PIERCE", "FREEZE",
    "2X SCORE", "ARCANE PROJECTOR", "MELEE", "TIME STOP", "LIFE"
};
static const char *PU_LABEL[PU_COUNT] = { "S", "R", "B", "H", "V", "P", "F", "2", "^", "M", "T", "+" };
static const char *PU_LEGEND[PU_COUNT] = {
    "S  Spread shot", "R  Rapid fire", "B  Bomb", "H  Shield", "V  Speed up", "P  Pierce",
    "F  Freeze", "2  Double score", "^  Fire rounds", "M  Melee weapon", "T  Time stop", "+  Extra life"
};
static const u8 PU_RGB[PU_COUNT][3] = {
    {255, 160, 0}, {0, 220, 255}, {255, 60, 200}, {90, 140, 255}, {120, 255, 120}, {255, 255, 255},
    {170, 230, 255}, {255, 220, 60}, {255, 110, 30}, {190, 190, 205}, {190, 120, 255}, {255, 80, 80}
};

static u32 puColor(int t, int a) { return C2D_Color32(PU_RGB[t][0], PU_RGB[t][1], PU_RGB[t][2], a); }
// Timed powerups show a countdown; the rest are instant or ammo/weapon based.
static bool isTimed(int t) {
    return t != PU_BOMB && t != PU_SHIELD && t != PU_LIFE && t != PU_FIRE && t != PU_MELEE;
}

// ---------------------------------------------------------------- melee weapons
typedef enum { W_NONE, W_KNIFE, W_SWORD, W_MACE, W_SHIELD, W_EMBER, W_COUNT } Weapon;
typedef struct {
    const char *name;
    float range, half, cooldown, knock; // reach (px), half-arc (rad), seconds, knockback (px)
    int damage;
    u8 rgb[3];
} WeaponDef;

// Add a weapon: new enum entry before W_COUNT + one row here.
static const WeaponDef WEAPONS[W_COUNT] = {
    { "",             0,    0.0f, 0.00f,  0, 0, {0, 0, 0} },
    { "KNIFE",        22,   0.9f, 0.16f,  6, 1, {225, 225, 235} },  // fast, short
    { "SWORD",        36,   1.1f, 0.35f, 10, 2, {180, 220, 255} },  // balanced
    { "MACE",         30,   1.6f, 0.75f, 45, 4, {255, 150, 60} },   // slow, huge arc, big knockback
    { "SWORD+SHIELD", 34,   0.9f, 0.40f, 12, 2, {120, 170, 255} },  // also blocks hits from the front
    {"EMBER REAPER",39,1.3f,.62f,16,3,{255,159,63}},
};

static u32 wColor(int w, int a) { return C2D_Color32(WEAPONS[w].rgb[0], WEAPONS[w].rgb[1], WEAPONS[w].rgb[2], a); }

// ---------------------------------------------------------------- game types
typedef enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_NAME, ST_OVER, ST_DEATH, ST_LOG, ST_INDEX, ST_CONTEXT, ST_NOTES, ST_DIVINE, ST_LEGACY, ST_BOOT, ST_LOADING, ST_WORLD_MAP, ST_DUNGEON_INTRO, ST_DUNGEON_CHOICE, ST_DUNGEON_SHIFT, ST_DUNGEON_MID, ST_DUNGEON_END, ST_SETTINGS, ST_CONFIRM_NEW, ST_SKILLS, ST_WAVE_REWARD, ST_EGGS, ST_EGG_FOUND } State;
static State settingsReturn=ST_TITLE;
static int settingsSelection=0;
typedef enum { LIGHT_CYCLE, LIGHT_DAY, LIGHT_NORMAL, LIGHT_NIGHT, LIGHT_DUSK, LIGHT_COUNT } LightingMode;
static LightingMode lightingMode=LIGHT_CYCLE;
static const char *LIGHT_MODES[LIGHT_COUNT]={"CYCLE","DAY","NORMAL","NIGHT","DUSK"};
static const char *LIGHT_GRADES[4]={"NORMAL","DAY","DUSK","NIGHT"};

typedef enum { Z_NORMAL,Z_RUNNER,Z_TANK,Z_SPITTER,Z_CRAWLER,Z_SCREAMER,Z_ARMORED,Z_LEECH,Z_HUSK,Z_CONFLUX,Z_TITAN,Z_COUNT } ZombieKind;
#include "dungeon_story.h"
#include "josh_moves.h"
#include "fusion_recipes.h"
#include "bestiary.h"
#include "cathedral_ranks.h"
#include "bestiary_record.h"
#include "context_archive.h"
#include "divine_profiles.h"
_Static_assert(Z_CONFLUX==FUSION_PARENT_COUNT,"Fusion parent ordering must match recipe table");
static const char *Z_NAMES[Z_COUNT+1]={"WALKER","RUNNER","TANK","SPITTER","CRAWLER","SCREAMER","ARMORED","LEECH","HUSK","CONFLUX","TITAN","BRUTE"};
typedef enum { G_PISTOL,G_SHOTGUN,G_SMG,G_RIFT,G_COUNT } GunKind;
typedef struct {const char *name;int mag,maxReserve,damage,pellets;float cool,reload;} GunDef;
static const GunDef GUNS[G_COUNT]={{"PISTOL",12,216,1,1,.18f,.70f},{"SHOTGUN",6,72,1,5,.65f,1.10f},{"SMG",24,288,1,1,.085f,.85f},{"RIFT RAY",20,80,5,1,.48f,1.3f}};
#define BAG_CAP 7
#define GEAR_CAP 6
#define MATERIAL_CAP 12
#define PROJECTOR_ENERGY 500
typedef struct { float x, y, vx, vy, spitVisual; bool active, pierce, fire, hostile,countedHit,rift; int damage;u32 hit[(MAX_ZOMBIES+31)/32]; } Bullet;
static bool bulletFirstHit(Bullet *b,int slot){
    u32 bit=1u<<(slot&31);
    if(b->hit[slot>>5]&bit)return false;
    b->hit[slot>>5]|=bit;return true;
}
static void bulletResetHitSlot(Bullet *b,int slot){
    b->hit[slot>>5]&=~(1u<<(slot&31));
}
typedef struct { float x, y; int hp, maxHp; bool active, alerted; float wa, wt, burn, burnTick, spitCd, groanCd, alertTimer,screamCd,screamFx; int armor; bool boss; ZombieKind kind; unsigned special,specialNext; float specialT,specialCd,specialAngle,regenCd,hitT; int fusionId,cultRank; bool prophet; float spitFlash; int spitPose; } Zombie;
static bool ordinarySpitter(const Zombie *z){return z->kind==Z_SPITTER&&!z->boss&&!z->cultRank&&!z->prophet;}
typedef struct {int a,b;float elapsed,flash;} FusionPool;
typedef struct { float x, y, life; PowerType type; bool active, rareWeapon; Weapon dropWeapon; int ammoCount,ammoGun; } Pickup;

typedef struct {
    State state;
    SaiygenRun saiygen;
    bool gardenActive,emberClaimed;float gardenCd,gardenShotT,gardenTargetX,gardenTargetY;
    Difficulty difficulty;
    int materials,blastCharges,flameOrbs,projectorEnergy;
    unsigned shots,hits,defeats,supplies;
    float damageCredit,meleeCredit,healCd,dodgeCd,dodgeT,rushNotice,ambientClock,stepClock,gearFx;
    float gearX,gearY,gearRadius;
    DungeonStory dungeon;
    bool dungeonRelicClaimed;
    unsigned cultRelics; // story inventory; separate from medical bag capacity
    JoshAttack joshAttack;
    float px, py, face, invuln, fireCd;
    float gunKick, muzzleT, swingAngle, damageFlash; // presentation timers only
    float camX, camY;
    float lightClock,lootNotice,weatherClock,runTime,reloadT,safeRest,flowTimer;
    int safeRestWave;
    float deathTime,exposure;
    ContextArchive loreRead;
    bool cultRankSeeded;
    int loreSelected;
    GunKind gun;
    bool owned[G_COUNT],flashlight,triggerHeld;
    int mag[G_COUNT],ammo[G_COUNT],bandages;
    int lootResult;
    float timer[PU_COUNT];
    float confuse;                  // zombies "lost" timer after a time stop
    int fireAmmo;                   // fire rounds left
    Weapon weapon;
    float weaponT, swingT, swingCd;
    bool shield;
    int lives, score, combo, wave, toSpawn, newRank, level;
    bool survival, secretClaimed;
    float spawnT, waveDelay;
    Bullet bullets[MAX_BULLETS];
    Zombie zombies[MAX_ZOMBIES];
    Pickup pickups[MAX_PICKUPS];
    bool silencer, quietShoes;
    int damageUpgrade, medkits;
    int zombieKills[Z_COUNT+1];
    int fusionKills[FUSION_RECIPE_COUNT];
    FusionPool fusionPools[GZ_POOL_COUNT];
    int fusionSeedPool,fusionPairRemaining,fusionSeedRecipe;
    float fusionNotice;
    bool fusionBossNotice;
    int fusionNoticeRecipe;
    bool openedCrates[MAP_ROWS][MAP_COLS];
    u8 crateReward[MAP_ROWS][MAP_COLS];
} Game;

static Game g;
static int bagCapacity(void){return BAG_CAP+(hasSkill(SK_BAG)?1:0);}
static int ammoCapacity(int k){return GUNS[k].maxReserve+(hasSkill(SK_AMMO)?(GUNS[k].maxReserve+10)/20:0);}
static int lifeStart(void){return g.survival?1:g.difficulty==DIFF_EASY?4:g.difficulty==DIFF_HARD?2:3;}
static int barricadeCapacity(void){return hasSkill(SK_FORTIFY)?110:100;}
static bool rollResist(void){return hasSkill(SK_RESIST)&&rand()%100<5;}
static void loseLife(void){if(!rollResist()){g.lives--;if(g.lives>0)saiygenHurt(&g.saiygen,hasSkill(SK_ASCENDED));}}
static void trySaiygen(void){if(g.state==ST_PLAY&&saiygenStart(&g.saiygen,&eggs,hasSkill(SK_ASCENDED)))audioPlaySfx(SFX_LEVEL);}
static int boostedDamage(int n,bool melee){
    float boost=(hasSkill(melee?SK_MELEE:SK_PRECISION)?.05f:0)+(hasSkill(SK_SPIRIT)?.05f:0)+saiygenDamage(g.saiygen.stage);
    if(boost<=0)return n;
    float *credit=melee?&g.meleeCredit:&g.damageCredit;*credit+=n*boost;
    int extra=(int)*credit;*credit-=extra;return n+extra;
}
static void restoreDungeonResidue(void){
    if(currentMap==DUNGEON_MAP&&g.dungeon.phase==DUNGEON_DONE)ketchupBoss(&ketchupFX,DUNGEON_JOSH_X,DUNGEON_JOSH_Y,mapBlocked);
}
#define RUN_SAVE_PATH ZA_SAVE_PATH("zombiearcade.run")
static RunCheckpoint checkpoint;
static bool hasCheckpoint=false,checkpointError=false;
static State confirmReturn=ST_TITLE;
static int confirmMap=0;
static bool confirmYes=false;
static TravelArchive travelArchive={0,0,TRAVEL_NO_LOCATION};
static State travelerReturn=ST_CONTEXT;
static bool travelArchiveDirty=false;
#define TRAVEL_SAVE_PATH ZA_SAVE_PATH("zombiearcade.travel")
static void writeTravelArchive(void){
    if(!travelArchiveDirty)return;
#ifdef ZA_PC
    if(pcSmokeRequested())return;
#endif
    ZA_SAVE_DIR();
    if(travelWrite(TRAVEL_SAVE_PATH,&travelArchive))travelArchiveDirty=false;
}
static void visitTravelLocation(int map){
    if(travelVisit(&travelArchive,map))travelArchiveDirty=true;
    writeTravelArchive();
}
static void openTravelerMap(State back){
    travelerReturn=back;g.state=ST_WORLD_MAP;audioPlaySfx(SFX_MENU_CONFIRM);
}
static void closeTravelerMap(void){
    g.state=travelerReturn;audioPlaySfx(SFX_MENU_CONFIRM);
}

static unsigned short fusionRecord[FUSION_RECIPE_COUNT];
static ContextArchive loreArchive;
static bool loreArchiveDirty=false;
#define CONTEXT_SAVE_PATH ZA_SAVE_PATH("zombiearcade.context")
_Static_assert(LORE_LOG_COUNT<=CONTEXT_ARCHIVE_CAPACITY,"archive capacity");
static bool archivedLog(int log){
    return log>=0&&log<LORE_LOG_COUNT&&contextHas(&loreArchive,loreLog(log)->archiveId);
}
static int archivedLogCount(void){
    int n=0;for(int i=0;i<LORE_LOG_COUNT;i++)n+=archivedLog(i);return n;
}
static int archivedLevelCount(int map){int start=loreStartForMap(map),n=0;if(start<0)return 0;for(int i=start;i<start+loreCountForMap(map);i++)n+=archivedLog(i);return n;
}
static void writeContextRecord(void){
    if(!loreArchiveDirty)return;
    ZA_SAVE_DIR();
    if(contextWrite(CONTEXT_SAVE_PATH,&loreArchive))loreArchiveDirty=false;
}
static void recoverContextLog(int log){
    if(log<0||log>=LORE_LOG_COUNT)return;
    if(contextUnlock(&loreArchive,loreLog(log)->archiveId))loreArchiveDirty=true;
    writeContextRecord();
}
static unsigned short baseRecord[BESTIARY_BASE_COUNT],cultRecord[CULT_COUNT];
#define CULT_SAVE_PATH ZA_SAVE_PATH("zombiearcade.cult")
static bool cultDirty=false;
static void loadCultRecord(void){FILE *f=fopen(CULT_SAVE_PATH,"rb");if(!f)return;char h[4];unsigned short counts[CULT_COUNT];if(fread(h,1,4,f)==4&&!memcmp(h,"ZCR1",4)&&fread(counts,sizeof counts,1,f)==1)memcpy(cultRecord,counts,sizeof counts);fclose(f);}
static void writeCultRecord(void){if(!cultDirty)return;ZA_SAVE_DIR();FILE *f=fopen(CULT_SAVE_PATH,"wb");if(!f)return;bool ok=fwrite("ZCR1",1,4,f)==4&&fwrite(cultRecord,sizeof cultRecord,1,f)==1;if(fclose(f)!=0)ok=false;if(ok)cultDirty=false;}
static void recordCultDefeat(int rank){int i=rank-1;if(i<0||i>=CULT_COUNT||cultRecord[i]==65535)return;cultRecord[i]++;cultDirty=true;}
static bool baseRecordDirty=false;
static bool fusionRecordDirty=false;
static u64 defeatRecordLastAttempt=0;
#define BASE_INDEX_SAVE_PATH ZA_SAVE_PATH("zombiearcade.bestiary")
static void writeBaseRecord(void){
    if(!baseRecordDirty)return;
    ZA_SAVE_DIR();
    if(bestiaryBaseWrite(BASE_INDEX_SAVE_PATH,baseRecord))baseRecordDirty=false;
}
static void recordBaseDefeat(int kind,bool boss){
    int i=bestiaryBaseSlot(kind,boss);
    if(i<0||baseRecord[i]>=65535)return;
    // The index unlocks in RAM immediately, even while a save is deferred.
    baseRecord[i]++;baseRecordDirty=true;
}
#define FUSION_SAVE_PATH ZA_SAVE_PATH("zombiearcade.fusions")
static void loadFusionRecord(void){
    FILE *f=fopen(FUSION_SAVE_PATH,"rb");
    if(!f)return;
    char magic[4];unsigned short counts[FUSION_RECIPE_COUNT];
    if(fread(magic,1,4,f)==4&&!memcmp(magic,"ZF01",4)&&fread(counts,sizeof counts,1,f)==1)memcpy(fusionRecord,counts,sizeof counts);
    fclose(f);
}
static void writeFusionRecord(void){
    if(!fusionRecordDirty)return;
    ZA_SAVE_DIR();
    FILE *f=fopen(FUSION_SAVE_PATH,"wb");if(!f)return;
    bool ok=fwrite("ZF01",1,4,f)==4&&fwrite(fusionRecord,sizeof fusionRecord,1,f)==1;
    if(fclose(f)!=0)ok=false;
    if(ok)fusionRecordDirty=false;
}
static void flushDefeatRecords(void){
#ifdef ZA_PC
    if(pcSmokeRequested())return;
#endif
    writeBaseRecord();writeCultRecord();writeFusionRecord();
}
static bool defeatSaveQuiet(void){
    // Avoid synchronous SD writes on a kill frame or during an active wave.
    // The two-second intermission starts at 2.0; wait at least .65 seconds.
    if(g.state!=ST_PLAY)return true;
    if(g.toSpawn>0||g.waveDelay>1.35f)return false;
    for(int i=0;i<MAX_ZOMBIES;i++)if(g.zombies[i].active)return false;
    return true;
}
static void serviceDefeatRecords(u64 now){
    if(!(baseRecordDirty||cultDirty||fusionRecordDirty)||now-defeatRecordLastAttempt<1000||!defeatSaveQuiet())return;
    defeatRecordLastAttempt=now;flushDefeatRecords();
}
static int pickFusionRecipe(void){
    int chosen=-1,n=0;
    for(int i=0;i<FUSION_RECIPE_COUNT;i++)if(i!=FUSION_TITAN_ID&&fusionRecord[i]==0){++n;if(rand()%n==0)chosen=i;}
    return chosen>=0?chosen:rand()%FUSION_RECIPE_COUNT;
}
static C2D_TextBuf textBuf;
static float animClock = 0.0f;
static bool playerMoving = false;
static int bottomTab=0,indexBasePage=0,indexFusionPage=0;
static int indexCategory=0,indexCultPage=0;
static int contextSelection=0,contextNoteSelection=0,divineSelection=0,legacySelection=0;
#define CONTEXT_NOTE_PER_PAGE 5
#define CONTEXT_SECTION_COUNT 6
#define CONTEXT_ROW_Y 37
#define CONTEXT_ROW_H 26
#define CONTEXT_ROW_BOX 25
static void indexStep(int direction){
    int *page=indexCategory==2?&indexCultPage:indexCategory==1?&indexFusionPage:&indexBasePage;
    int count=indexCategory==2?CULT_PAGES:indexCategory==1?BESTIARY_FUSION_PAGES:BESTIARY_BASE_PAGES;
    *page=(*page+direction+count)%count;
}
static bool indexTouch(int x,int y){
    if(y<73||y>=92)return false;
    if(x<34)indexStep(-1);else if(x>=286)indexStep(1);
    else indexCategory=x<118?0:x<205?1:2;
    return true;
}
static unsigned short pathDist[MAP_ROWS][MAP_COLS];
static int pathPlayerCol=-1,pathPlayerRow=-1;
static bool pathDirty=true;

static float frand(void) { return rand() / (float)RAND_MAX; }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static bool playerUpper(void){return currentMap==0&&hospitalUpperRow((int)(g.py/TILE_SIZE));}
static void updateCamera(void){
    float top=playerUpper()?HOSP_UPPER_ROW*TILE_SIZE:0;
    float bottom=(currentMap==0&&!playerUpper()?TOWN_ROWS:mapRows())*TILE_SIZE;
    g.camX=clampf(g.px-TOP_W*.5f,0,mapCols()*TILE_SIZE-TOP_W);
    g.camY=clampf(g.py-TOP_H*.5f,top,bottom-TOP_H);
}
static float dist2(float ax, float ay, float bx, float by) {
    float dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}
#include "route_guide.h"
static float angDiff(float a, float b) { // absolute difference between two angles
    float d = a - b;
    while (d > PI_F) d -= 2 * PI_F;
    while (d < -PI_F) d += 2 * PI_F;
    return fabsf(d);
}

// Containers can be reached from adjacent walkable ground, never through a wall.
static bool crateReachable(int col,int row) {
    float tx=col*TILE_SIZE+TILE_SIZE*0.5f, ty=row*TILE_SIZE+TILE_SIZE*0.5f;
    float dx=tx-g.px,dy=ty-g.py;
    int steps=(int)ceilf(sqrtf(dx*dx+dy*dy)/3.0f);
    if(steps<1) return true;
    for(int i=1;i<=steps;i++){
        float t=(float)i/(float)steps, x=g.px+dx*t,y=g.py+dy*t;
        if((int)(x/TILE_SIZE)==col && (int)(y/TILE_SIZE)==row) return true;
        if(mapBlocked(x,y)) return false;
    }
    return false;
}
static int nearLore(void){
    int start=loreStartForMap(currentMap);if(start<0)return -1;
    int best=-1;float dist=32*32;
    for(int i=start;i<start+loreCountForMap(currentMap);i++){
        if(loreLog(i)->archiveId==4&&!secretRoomOpen)continue;
        int c=loreLog(i)->c,r=loreLog(i)->r;
        float d=dist2(c*20+10,r*20+10,g.px,g.py);
        if(d<dist&&crateReachable(c,r)){best=i;dist=d;}
    }
    return best;
}
static bool eggPosition(int id,int *col,int *row){
    const EggDef *e=&eggDefs[id];if(e->map!=currentMap||e->col<0)return false;
    for(int radius=0;radius<=5;radius++)for(int dy=-radius;dy<=radius;dy++)for(int dx=-radius;dx<=radius;dx++){
        if(abs(dx)!=radius&&abs(dy)!=radius)continue;
        int c=e->col+dx,r=e->row+dy;if(c<1||r<1||c>=mapCols()-1||r>=mapRows()-1)continue;
        char t=MAPS[currentMap][r][c];
        if(t=='D'||t=='E'||t=='A'||t=='C'||t=='p'||t=='O'||t=='n'||t=='u'||t=='d')continue;
        if(!mapBlockedBody(c*20+10,r*20+10,PLAYER_RADIUS)){*col=c;*row=r;return true;}
    }
    return false;
}
static int nearEgg(void){
    float best=18*18;int found=-1;
    for(int i=0;i<E_COUNT;i++){
        if(i<7&&eggHas(&eggs,i))continue;
        int c,r;if(!eggPosition(i,&c,&r))continue;
        float d=dist2(c*20+10,r*20+10,g.px,g.py);
        if(d<best&&crateReachable(c,r)){best=d;found=i;}
    }
    return found;
}
static bool interactEgg(void){
    int id=nearEgg();if(id<0)return false;
    discoverEgg(id);eggSelection=id;
    if(id==E_REAPERS&&!g.emberClaimed){
        g.emberClaimed=true;g.weapon=W_EMBER;g.weaponT=90;
        discoverEgg(E_EMBER);
    }
    if(id==E_GARDEN)g.gardenActive=true;
    if(id<7&&eggOrbs(&eggs))audioPlaySfx(SFX_LEVEL);else audioPlaySfx(SFX_MENU_CONFIRM);
    g.state=ST_EGG_FOUND;return true;
}
static bool nearestCrate(int *bestCol,int *bestRow) {
    int c=(int)(g.px/TILE_SIZE),r=(int)(g.py/TILE_SIZE),bc=-1,br=-1;
    float best=30.0f*30.0f;
    for(int row=r-2;row<=r+2;row++) for(int col=c-2;col<=c+2;col++) {
        if(row<1||row>=mapRows()-1||col<1||col>=mapCols()-1) continue;
        if(MAPS[currentMap][row][col]!='C'||g.openedCrates[row][col]) continue;
        float distance=dist2(col*TILE_SIZE+10,row*TILE_SIZE+10,g.px,g.py);
        if(distance<best && crateReachable(col,row)) {best=distance;bc=col;br=row;}
    }
    if(bc<0) return false;
    if(bestCol) *bestCol=bc;
    if(bestRow) *bestRow=br;
    return true;
}
// Context actions and inventory. All equipment and loot reset with the run.
enum { LOOT_NONE,LOOT_EMPTY,LOOT_SILENCER,LOOT_SHOES,LOOT_DAMAGE,LOOT_MEDKIT,LOOT_BANDAGE,LOOT_AMMO,LOOT_SHOTGUN,LOOT_SMG,LOOT_BAGFULL,LOOT_BARRICADE,LOOT_UNBAR,LOOT_DOOR_BUSY,LOOT_REST,LOOT_BROKEN,LOOT_RELOADING,LOOT_NO_AMMO,LOOT_HEAL,LOOT_RELIC,LOOT_PISTOL_AMMO,LOOT_SHELLS,LOOT_SMG_AMMO,LOOT_PICKUP,LOOT_WEAPON,LOOT_MATERIAL,LOOT_REPAIR,LOOT_BLAST,LOOT_FLAME,LOOT_PROJECTOR,LOOT_USED,LOOT_CRATE_EMPTY,LOOT_RIFT,LOOT_CELLS,LOOT_HERO,LOOT_COUNT };
static const char *LOOT_MESSAGES[LOOT_COUNT]={"","NO CONTAINER IN REACH","FOUND: SILENCER","FOUND: QUIET SHOES","FOUND: DAMAGE UPGRADE","FOUND: MEDKIT","FOUND: BANDAGE","FOUND: AMMUNITION","FOUND: SHOTGUN","FOUND: SMG","BACKPACK FULL","SAFEHOUSE BARRICADED","BARRICADE REMOVED","CLEAR THE DOOR FIRST","SAFEHOUSE: RESTED & RESUPPLIED","BARRICADE BROKEN!","RELOADING","OUT OF AMMO","HEALED","FOUND: CURSED CULT RELIC","PISTOL AMMO COLLECTED","SHOTGUN SHELLS COLLECTED","SMG AMMO COLLECTED","POWERUP COLLECTED","MELEE WEAPON COLLECTED","FOUND: REPAIR MATERIAL","BARRICADE REPAIRED","FOUND: BLAST CHARGE","FOUND: FLAME ORB","FOUND: ARCANE PROJECTOR","SUPPLY USED","CONTAINER EMPTY","FOUND: RIFT RAY","ENERGY CELLS COLLECTED","FOUND: HERO RELICS"};
static void notice(int result){g.lootNotice=2.2f;g.lootResult=result;}
static void addAmmo(int gun,int n){
    if(gun<0||gun>=G_COUNT||n<=0)return;
    g.ammo[gun]+=n;if(g.ammo[gun]>ammoCapacity(gun))g.ammo[gun]=ammoCapacity(gun);
}
static int ammoNotice(int k){return k==G_RIFT?LOOT_CELLS:LOOT_PISTOL_AMMO+k;}
static int chooseAmmoKind(void){
    int choices[G_COUNT],n=0;
    if(g.owned[G_RIFT]&&g.ammo[G_RIFT]<ammoCapacity(G_RIFT)&&rand()%100<3)return G_RIFT;
    for(int k=0;k<3;k++)if(g.owned[k]&&g.ammo[k]<ammoCapacity(k))choices[n++]=k;
    return n?choices[rand()%n]:G_PISTOL;
}
static bool pickupReachable(const Pickup *p,float radius){
    return p->active&&dist2(p->x,p->y,g.px,g.py)<radius*radius&&
        lineOfSight(g.px,g.py,p->x,p->y)&&!mapBlocked(p->x,p->y);
}
static int nearestPickup(float radius){
    int best=-1;float d=radius*radius;
    for(int i=0;i<MAX_PICKUPS;i++)if(pickupReachable(&g.pickups[i],radius)){
        Pickup *p=&g.pickups[i];if(p->ammoCount&&g.ammo[p->ammoGun]>=ammoCapacity(p->ammoGun))continue;
        float dd=dist2(p->x,p->y,g.px,g.py);if(dd<d){d=dd;best=i;}
    }
    return best;
}
static bool collectPickup(Pickup *p);
static bool nearSafeDoor(void){
    return hasShelter()&&dist2(g.px,g.py,safeCol()*20+10,safeRow()*20+10)<36*36;
}
static bool safeAction(void){
    if(!nearSafeDoor()) return false;
    if(safeBarricaded){safeBarricaded=false;pathDirty=true;notice(LOOT_UNBAR);audioPlaySfx(SFX_MENU_CONFIRM);return true;}
    bool inside=safeInterior((int)(g.px/20),(int)(g.py/20));
    float x=safeCol()*20+10,y=safeRow()*20+10;
    if(!inside||dist2(g.px,g.py,x,y)<20*20){notice(LOOT_DOOR_BUSY);return true;}
    for(int i=0;i<MAX_ZOMBIES;i++) if(g.zombies[i].active&&dist2(g.zombies[i].x,g.zombies[i].y,x,y)<20*20){notice(LOOT_DOOR_BUSY);return true;}
    safeBarricaded=true;barricadeHp=barricadeCapacity();g.safeRest=0;pathDirty=true;notice(LOOT_BARRICADE);audioPlaySfx(SFX_LEVEL);return true;
}
static void selectGun(int gun) {
    if(gun<0||gun>=G_COUNT||!g.owned[gun])return;
    if(g.gun!=(GunKind)gun){g.gun=(GunKind)gun;g.reloadT=0;g.gunKick=0;g.muzzleT=0;audioPlaySfx(SFX_MENU_CONFIRM);}
}
static void cycleGun(void){for(int i=1;i<=G_COUNT;i++){int k=(g.gun+i)%G_COUNT;if(g.owned[k]){selectGun(k);break;}}}
static void startReload(void) {
    int k=g.gun;
    if(g.reloadT>0||g.mag[k]>=GUNS[k].mag)return;
    if(!g.ammo[k]){notice(LOOT_NO_AMMO);return;}
    g.reloadT=GUNS[k].reload*(hasSkill(SK_RELOAD)?.95f:1.f);notice(LOOT_RELOADING);
}
static void useHeal(bool kit){
    int *supply=kit?&g.medkits:&g.bandages;
    if(*supply<=0||g.lives>=5||g.healCd>0)return;
    g.healCd=hasSkill(SK_MEDIC)?.65f:1.0f;
    (*supply)--;g.lives+=kit?2:1;if(g.lives>5)g.lives=5;
    notice(LOOT_HEAL);audioPlaySfx(SFX_LEVEL);
}
static bool nearTownStair(int *col,int *row){
    if(currentMap!=0)return false;
    float best=25*25;int bc=-1,br=-1;
    for(unsigned i=0;i<TOWN_STAIR_COUNT;i++){
        int c=townStairs[i].c,r=townStairs[i].r+(playerUpper()?HOSP_OFFSET:0);
        float d=dist2(g.px,g.py,c*20+10,r*20+10);
        if(d<best&&crateReachable(c,r)){best=d;bc=c;br=r;}
    }
    if(bc<0)return false;if(col)*col=bc;if(row)*row=br;return true;
}
static bool nearHospitalStair(void){return nearTownStair(NULL,NULL);}
static bool hospitalStairAction(void){
    int c,r,nc,nr;if(!nearTownStair(&c,&r)||!hospitalStairLink(c,r,&nc,&nr))return false;
    float nx=nc*20+10,ny=nr*20+10;
    if(mapBlockedBody(nx,ny,PLAYER_RADIUS))return false;
    g.px=nx;g.py=ny;pathDirty=true;g.lootNotice=0;g.gunKick=g.muzzleT=0;
    g.invuln=fmaxf(g.invuln,hasSkill(SK_STAIRS)?1.f:.75f);
    updateCamera();audioPlaySfx(SFX_MENU_CONFIRM);return true;
}
static bool repairBarricade(void){
    if(!safeBarricaded||!nearSafeDoor()||g.materials<=0||barricadeHp>=barricadeCapacity())return false;
    g.materials--;barricadeHp=fminf(barricadeCapacity(),barricadeHp+35);
    notice(LOOT_REPAIR);audioPlaySfx(SFX_MENU_CONFIRM);return true;
}
static int crateEggBonus(void){
    int rare=eggCrateBonus((unsigned)rand(),g.owned[G_RIFT],eggHas(&eggs,E_HERO));
    if(rare==E_RIFT){g.owned[G_RIFT]=true;g.mag[G_RIFT]=20;selectGun(G_RIFT);discoverEgg(E_RIFT);return LOOT_RIFT;}
    if(rare==E_HERO){discoverEgg(E_HERO);eggs.skin=1;eggsDirty=true;saveEggs();return LOOT_HERO;}
    if(rare==E_COUNT&&g.ammo[G_RIFT]<ammoCapacity(G_RIFT)){addAmmo(G_RIFT,5);return LOOT_CELLS;}
    return LOOT_NONE;
}
static void searchContainer(void) {
    if(hospitalStairAction())return;
    int pickup=nearestPickup(32);
    if(pickup>=0){collectPickup(&g.pickups[pickup]);return;}
    if(interactEgg())return;
    if(safeAction())return;
    int log=nearLore();
    if(log>=0){g.loreSelected=log;contextUnlock(&g.loreRead,loreLog(log)->archiveId);recoverContextLog(log);g.state=ST_LOG;audioPlaySfx(SFX_MENU_CONFIRM);return;}
    int col,row;
    if(!nearestCrate(&col,&row)){notice(LOOT_EMPTY);return;}
    int reward=g.crateReward[row][col];
    if(!reward){reward=2+rand()%8;
    // District-specific caches distinguish the police station, market and gas.
    if(currentMap==HIGHWAY_MAP)reward=(col>=46?LOOT_AMMO:(rand()%2?LOOT_MEDKIT:LOOT_BANDAGE));
    else if(currentMap==FOREST_MAP)reward=col>=FOREST_COLS/2?LOOT_AMMO:(rand()%2?LOOT_MEDKIT:LOOT_BANDAGE);
    else if(currentMap==DIRT_ROAD_MAP)reward=col>=DIRT_COLS/2?LOOT_AMMO:(rand()%2?LOOT_MEDKIT:LOOT_BANDAGE);
    else if(currentMap==0&&hospitalInside(col,row))reward=rand()%2?LOOT_MEDKIT:LOOT_BANDAGE;
    else if(currentMap==0&&row<13&&col>=33&&col<=53){
        if(!g.owned[G_SHOTGUN]) reward=LOOT_SHOTGUN;
        else if(!g.owned[G_SMG]) reward=LOOT_SMG;
        else reward=LOOT_AMMO;
    } else if(currentMap==0&&row>=24&&col>=45) reward=LOOT_AMMO;
    else if(currentMap==0&&row>=24&&col>=33) reward=rand()%2?LOOT_MEDKIT:LOOT_BANDAGE;
    else if(currentMap==1){
        if(safeInterior(col,row))reward=rand()%2?LOOT_MEDKIT:LOOT_BANDAGE;
        else if(col<=20&&row<14)reward=!g.owned[G_SHOTGUN]?LOOT_SHOTGUN:LOOT_AMMO;
        else if(col>=31&&row>=25)reward=!g.owned[G_SMG]?LOOT_SMG:LOOT_AMMO;
        else if(row>=25&&col<22)reward=LOOT_DAMAGE;
        else if(col>=34&&row<13)reward=!g.owned[G_SMG]?LOOT_SMG:LOOT_AMMO;
    }else if(currentMap==3){if(row>=25&&col<15)reward=LOOT_MEDKIT;else if(row>=25&&col>40)reward=!g.owned[G_SMG]?LOOT_SMG:LOOT_AMMO;else if(row<14&&col<25)reward=!g.owned[G_SHOTGUN]?LOOT_SHOTGUN:LOOT_DAMAGE;else if(row<14&&col>30)reward=LOOT_AMMO;}
    if(currentMap==2){
        if(row>=23&&col<22)reward=rand()%2?LOOT_MEDKIT:LOOT_BANDAGE;
        else if(row>=23&&col>=34)reward=!g.owned[G_SMG]?LOOT_SMG:LOOT_AMMO;
        else if(row<16&&col<22)reward=!g.owned[G_SHOTGUN]?LOOT_SHOTGUN:LOOT_DAMAGE;
        else if(row<16&&col>=34)reward=!g.owned[G_SMG]?LOOT_SMG:LOOT_AMMO;
    }
        int roll=rand()%100, scarcity=g.difficulty==DIFF_EASY?35:g.difficulty==DIFF_HARD?65:50;
        if(hasSkill(SK_SCAVENGE))scarcity-=5;
        if((reward==LOOT_MEDKIT||reward==LOOT_BANDAGE)&&roll<scarcity)reward=LOOT_MATERIAL;
        else if(reward==LOOT_AMMO&&roll<scarcity/2)reward=LOOT_MATERIAL;
        int special=rand()%100;
        if(hasSkill(SK_ARSENAL)&&!g.projectorEnergy&&special<4)reward=LOOT_PROJECTOR;
        else if(hasSkill(SK_BLAST)&&special>=4&&special<10)reward=LOOT_BLAST;
        else if(hasSkill(SK_FLAME)&&special>=10&&special<16)reward=LOOT_FLAME;
        // Duplicate upgrades also used to yield healing. Filter the final
        // candidate once and cache it, so reopening a full bag cannot reroll.
        if(reward==LOOT_SILENCER&&g.silencer) reward=LOOT_MEDKIT;
        if(reward==LOOT_SHOES&&g.quietShoes) reward=LOOT_BANDAGE;
        if((reward==LOOT_MEDKIT||reward==LOOT_BANDAGE)&&!keepHealingSpawn((unsigned)rand()))
            reward=LOOT_CRATE_EMPTY;
        g.crateReward[row][col]=(u8)reward;
    }
    if(reward==LOOT_CRATE_EMPTY){
        g.openedCrates[row][col]=true;int extra=crateEggBonus();notice(extra?extra:reward);audioPlaySfx(SFX_MENU_CONFIRM);return;
    }
    if(reward==LOOT_SHOTGUN&&g.owned[G_SHOTGUN])reward=LOOT_AMMO;
    if(reward==LOOT_SMG&&g.owned[G_SMG])reward=LOOT_AMMO;
    if((reward==LOOT_MEDKIT||reward==LOOT_BANDAGE)&&g.medkits+g.bandages>=bagCapacity()){notice(LOOT_BAGFULL);return;}
    if((reward==LOOT_BLAST&&g.blastCharges>=GEAR_CAP)||(reward==LOOT_FLAME&&g.flameOrbs>=GEAR_CAP)||
       (reward==LOOT_MATERIAL&&g.materials>=MATERIAL_CAP)){notice(LOOT_BAGFULL);return;}
    g.openedCrates[row][col]=true;g.supplies++;
    switch(reward) {
    case LOOT_SILENCER:g.silencer=true;break;
    case LOOT_SHOES:g.quietShoes=true;break;
    case LOOT_DAMAGE:g.damageUpgrade++;break;
    case LOOT_MEDKIT:g.medkits++;break;
    case LOOT_BANDAGE:g.bandages++;break;
    case LOOT_AMMO:{int k=chooseAmmoKind();const int amount[]={24,8,32,3};addAmmo(k,amount[k]);reward=ammoNotice(k);break;}
    case LOOT_MATERIAL:if(g.materials<MATERIAL_CAP)g.materials++;break;
    case LOOT_BLAST:if(g.blastCharges<GEAR_CAP)g.blastCharges++;break;
    case LOOT_FLAME:if(g.flameOrbs<GEAR_CAP)g.flameOrbs++;break;
    case LOOT_PROJECTOR:g.projectorEnergy=PROJECTOR_ENERGY;break;
    case LOOT_SHOTGUN:case LOOT_SMG:{
        int k=reward==LOOT_SHOTGUN?G_SHOTGUN:G_SMG;
        g.owned[k]=true;g.mag[k]=GUNS[k].mag;addAmmo(k,k==G_SHOTGUN?12:48);break;}
    default:break;
    }
    int extra=crateEggBonus();if(extra)reward=extra;
    notice(reward);bottomTab=reward>=LOOT_MATERIAL&&reward<=LOOT_PROJECTOR?4:1;audioPlaySfx(SFX_LEVEL);
}

/* Stage-local state is discarded when traveling, but the current run stays
 * intact: no second starter kit, no loss of health, buffs, score or inventory. */
static void enterStage(int map,bool traveling){
    currentMap=map;g.level=map==HIGHWAY_MAP?1:map==DIRT_ROAD_MAP?2:map==FOREST_MAP?3:map==DUNGEON_MAP?4:map;
    g.dungeon=(DungeonStory){0};g.dungeonRelicClaimed=false;
    combatClear(&combatEffects);spitterClear(&spitterEffects);ketchupClear(&ketchupFX);
    routeGateOpen=false;routeCacheMap=-1;secretRoomOpen=false;safeBarricaded=false;barricadeHp=0;
    pathDirty=true;pathPlayerCol=pathPlayerRow=-1;
    g.state=ST_PLAY;g.wave=0;g.toSpawn=0;g.spawnT=0;g.waveDelay=1.f;
    g.secretClaimed=false;g.safeRest=0;g.safeRestWave=-1;g.cultRankSeeded=false;
    g.gardenActive=false;g.gardenCd=g.gardenShotT=0;g.emberClaimed=false;g.weatherClock=0;g.flowTimer=0;g.exposure=0;g.confuse=0;g.lootNotice=0;
    g.reloadT=0;g.fireCd=0;g.triggerHeld=false;g.gearFx=0;g.rushNotice=0;g.dodgeT=g.dodgeCd=0;g.ambientClock=5;g.stepClock=0;g.gunKick=0;g.muzzleT=0;g.swingT=0;g.swingCd=0;g.damageFlash=0;
    g.fusionPairRemaining=0;g.fusionSeedPool=-1;g.fusionSeedRecipe=0;g.fusionNotice=0;g.fusionBossNotice=false;
    memset(g.bullets,0,sizeof g.bullets);memset(g.zombies,0,sizeof g.zombies);memset(g.pickups,0,sizeof g.pickups);
    memset(g.openedCrates,0,sizeof g.openedCrates);memset(g.crateReward,0,sizeof g.crateReward);
    memset(g.fusionPools,0,sizeof g.fusionPools);
    for(int p=0;p<GZ_POOL_COUNT;p++)g.fusionPools[p].a=g.fusionPools[p].b=-1;
    if(map==HIGHWAY_MAP){g.px=3.5f*TILE_SIZE;g.py=11.5f*TILE_SIZE;g.face=0;}
    else if(map==DIRT_ROAD_MAP){g.px=(DIRT_COLS*.5f+.5f)*TILE_SIZE;g.py=(DIRT_ROWS-3.5f)*TILE_SIZE;g.face=-PI_F*.5f;}
    else if(map==FOREST_MAP){g.px=3.5f*TILE_SIZE;g.py=(FOREST_ROWS/2+.5f)*TILE_SIZE;g.face=0;}
    else if(map==DUNGEON_MAP){g.px=DUNGEON_PLAYER_X;g.py=DUNGEON_PLAYER_Y;g.face=-PI_F*.5f;}
    else if(traveling&&map==2){g.px=27.5f*TILE_SIZE;g.py=32.5f*TILE_SIZE;g.face=-PI_F*.5f;}
    else if(traveling){g.px=2.5f*TILE_SIZE;g.py=18.5f*TILE_SIZE;g.face=0;}
    else{g.px=27.5f*TILE_SIZE;g.py=(map==0?18.5f:31.5f)*TILE_SIZE;g.face=map>=2?-PI_F*.5f:0;}
    if(mapBlockedBody(g.px,g.py,7)){
        bool found=false;
        for(int row=1;row<mapRows()-1&&!found;row++)for(int col=1;col<mapCols()-1;col++)
            if(!mapBlockedBody(col*TILE_SIZE+10,row*TILE_SIZE+10,7)){
                g.px=col*TILE_SIZE+10;g.py=row*TILE_SIZE+10;found=true;break;
            }
    }
    g.invuln=traveling?.85f:0;playerMoving=false;updateCamera();
    bottomTab=0;
}
static void resetRunAt(int map){
    memset(&g,0,sizeof g);
    for(int i=0;i<FUSION_RECIPE_COUNT;i++)g.fusionKills[i]=fusionRecord[i];
    g.survival=survivalMode;g.difficulty=(Difficulty)progression.difficulty;g.lives=lifeStart();g.newRank=-1;
    g.medkits=1;g.bandages=1;g.owned[G_PISTOL]=true;g.mag[G_PISTOL]=12;g.ammo[G_PISTOL]=84;
    g.weapon=W_KNIFE;g.weaponT=99999;g.flashlight=true;
    if(map==2||map==3||map==DUNGEON_MAP){g.lightClock=86;if(g.difficulty==DIFF_EASY)g.medkits=2;}
    enterStage(map,false);
    indexBasePage=indexFusionPage=indexCultPage=0;indexCategory=0;
}
static void dungeonBegin(void){dungeonStoryBegin(&g.dungeon);g.state=ST_DUNGEON_INTRO;}
static void dungeonOffer(void){if(g.dungeon.phase!=DUNGEON_INTRO)return;dungeonStoryOffer(&g.dungeon);g.state=ST_DUNGEON_CHOICE;}
static void dungeonSelectRescue(bool save){
    if(!dungeonStoryChoose(&g.dungeon,save))return;
    joshReset(&g.joshAttack,false);
    g.zombies[0]=(Zombie){.x=DUNGEON_JOSH_X,.y=DUNGEON_JOSH_Y,.hp=JOSH_FIRST_HP,.maxHp=JOSH_FIRST_HP,
        .active=true,.alerted=true,.alertTimer=999,.boss=true,.prophet=true,.kind=Z_SPITTER,.spitCd=1.5f,.groanCd=999};
    // Ensure a viable starter encounter even after a long campaign.
    if(g.ammo[G_PISTOL]+g.mag[G_PISTOL]<110)addAmmo(G_PISTOL,120-g.ammo[G_PISTOL]-g.mag[G_PISTOL]);
    g.invuln=1.0f;g.state=ST_PLAY;audioPlaySfx(SFX_LEVEL);
}
static void dungeonFinishMid(void){
    if(g.dungeon.phase!=DUNGEON_MID)return;
    dungeonStoryFinishMid(&g.dungeon);
    if(g.dungeonRelicClaimed)g.dungeon.relicOnFloor=false;
    joshReset(&g.joshAttack,false);
    memset(g.bullets,0,sizeof g.bullets);g.invuln=1.2f;g.state=ST_PLAY;
}
static bool dungeonCollectRelic(void){
    if(currentMap!=DUNGEON_MAP||!g.dungeon.relicOnFloor||
       dist2(g.px,g.py,DUNGEON_RELIC_X,DUNGEON_RELIC_Y)>=15*15)return false;
    if(!dungeonStoryCollectRelic(&g.dungeon))return false;
    g.dungeonRelicClaimed=true;
    if(g.cultRelics<1199)g.cultRelics++;
    notice(LOOT_RELIC);audioPlaySfx(SFX_MENU_CONFIRM);return true;
}
static void dungeonFinishShift(void){
    if(g.dungeon.phase!=DUNGEON_SHIFT)return;
    dungeonStoryFinishShift(&g.dungeon);
    joshReset(&g.joshAttack,true);
    Zombie *z=&g.zombies[0];z->x=DUNGEON_JOSH_X;z->y=DUNGEON_JOSH_Y;z->hp=z->maxHp=JOSH_SECOND_HP;z->burn=z->hitT=0;z->spitCd=1.2f;z->alerted=true;
    memset(g.bullets,0,sizeof g.bullets);g.invuln=1.2f;g.state=ST_PLAY;
}
static void startRunAt(int map){resetRunAt(map);visitTravelLocation(map);if(map==DUNGEON_MAP)dungeonBegin();}
static void resetGame(void){startRunAt(selectedLevel);}
#define TRAVEL_SECONDS 2.6f
static int travelDestination=-1,travelOrigin=-1,travelTip=-1;
static bool travelPrepared=false;
static float travelElapsed=0;
static void beginTravel(int dest){
    if(g.state!=ST_PLAY||dest!=routeNext(currentMap))return;
    travelOrigin=currentMap;travelDestination=dest;travelElapsed=0;travelPrepared=false;
    travelTip=(travelTip+1)%5;g.state=ST_LOADING;audioPlaySfx(SFX_LEVEL);
}
static void advanceTravel(float dt){
    if(g.state!=ST_LOADING)return;
    travelElapsed+=dt;
    // Let a visible loading frame appear before clearing the old stage.
    if(!travelPrepared&&travelElapsed>=.60f){
        enterStage(travelDestination,true);travelPrepared=true;g.state=ST_LOADING;
    }
    if(travelPrepared&&travelElapsed>=TRAVEL_SECONDS){
        if(travelTransition(&travelArchive,travelOrigin,travelDestination))travelArchiveDirty=true;
        writeTravelArchive();g.state=ST_PLAY;travelDestination=-1;if(currentMap==DUNGEON_MAP)dungeonBegin();
    }
}
static void syncRouteGate(void){
    bool open=routeShouldOpen(currentMap,g.wave);
    if(routeGateOpen!=open){routeGateOpen=open;pathDirty=true;if(open)audioPlaySfx(SFX_LEVEL);}
}
/* Keep a full fresh wave, inventory and irreversible dungeon choice.
   Position, enemy HP, partial spawn counts, temporary FX and scores are reset. */
static void setupWave(int wave){
    g.wave=wave;g.cultRankSeeded=false;g.waveDelay=2.f;g.spawnT=.5f;
    g.toSpawn=wave>0?waveEnemyCount(wave,g.level,g.survival):0;
    if(rushWave(wave)){g.rushNotice=3.5f;g.confuse=0;audioPlaySfx(SFX_LEVEL);}
    if(currentMap==2&&wave>=3){g.fusionPairRemaining=2;g.fusionSeedPool=-1;g.fusionSeedRecipe=wave==3?FUSION_TITAN_ID:pickFusionRecipe();}
    secretRoomOpen=currentMap<=2&&wave>=3;pathDirty=true;syncRouteGate();
}
static RunCheckpoint snapshotRun(void){
    RunCheckpoint s={.map=currentMap,.wave=g.wave,.gun=g.gun,.medkits=g.medkits,.bandages=g.bandages,
        .upgrade=g.damageUpgrade,.weapon=g.weapon,.weaponMillis=(unsigned)(clampf(g.weaponT,0,100000)*1000),
        .fireAmmo=g.fireAmmo,.relics=g.cultRelics,.difficulty=g.difficulty,
        .materials=g.materials,.blast=g.blastCharges,.flame=g.flameOrbs,.energy=g.projectorEnergy,
        .shots=g.shots,.hits=g.hits,.defeats=g.defeats,.supplies=g.supplies,.seconds=(unsigned)g.runTime};
    s.flags=(g.survival?RUN_SURVIVAL:0)|(g.silencer?RUN_SILENCER:0)|(g.quietShoes?RUN_SHOES:0)|
        (g.shield?RUN_SHIELD:0)|(g.flashlight?RUN_FLASHLIGHT:0);
    if(currentMap==DUNGEON_MAP)s.flags|=(g.dungeon.rescued?RUN_SCOTT:0)|(g.dungeon.phase==DUNGEON_DONE?RUN_BOSS_DONE:0)|
        (g.dungeonRelicClaimed?RUN_RELIC_CLAIMED:0)|(g.dungeon.relicOnFloor?RUN_RELIC_FLOOR:0);
    for(int i=0;i<3;i++){if(g.owned[i])s.owned|=1u<<i;s.mag[i]=g.mag[i];s.ammo[i]=g.ammo[i];}
    s.riftOwned=g.owned[G_RIFT];s.riftMag=g.mag[G_RIFT];s.riftAmmo=g.ammo[G_RIFT];
    return s;
}
static bool saveRunAndQuit(void){
    ZA_SAVE_DIR();RunCheckpoint snap=snapshotRun();
    if(!runStore(RUN_SAVE_PATH,snap)){checkpointError=true;return false;}
    hasCheckpoint=runLoad(RUN_SAVE_PATH,&checkpoint);
    if(!hasCheckpoint){checkpointError=true;return false;}
    checkpointError=false;g.state=ST_TITLE;menuSelection=MENU_CONTINUE;return true;
}
static void restoreRun(const RunCheckpoint *s){
    resetRunAt(s->map);g.survival=(s->flags&RUN_SURVIVAL)!=0;g.difficulty=s->version==1?DIFF_NORMAL:(Difficulty)s->difficulty;g.lives=lifeStart();
    g.medkits=s->medkits;g.bandages=s->bandages;g.damageUpgrade=s->upgrade;g.gun=(GunKind)s->gun;
    g.weapon=(Weapon)s->weapon;g.weaponT=s->weaponMillis/1000.f;g.fireAmmo=s->fireAmmo;g.cultRelics=s->relics;
    g.materials=s->materials;g.blastCharges=s->blast;g.flameOrbs=s->flame;g.projectorEnergy=s->energy;
    g.shots=s->shots;g.hits=s->hits;g.defeats=s->defeats;g.supplies=s->supplies;g.runTime=s->seconds;
    g.silencer=(s->flags&RUN_SILENCER)!=0;g.quietShoes=(s->flags&RUN_SHOES)!=0;
    g.shield=(s->flags&RUN_SHIELD)!=0;g.flashlight=(s->flags&RUN_FLASHLIGHT)!=0;
    for(int k=0;k<3;k++){g.owned[k]=(s->owned&(1u<<k))!=0;g.mag[k]=s->mag[k];g.ammo[k]=s->ammo[k]>ammoCapacity(k)?ammoCapacity(k):s->ammo[k];}
    g.owned[G_RIFT]=s->riftOwned;g.mag[G_RIFT]=s->riftMag;g.ammo[G_RIFT]=s->riftAmmo;
    if(currentMap==DUNGEON_MAP){
        bool rescue=(s->flags&RUN_SCOTT)!=0;
        if(s->flags&RUN_BOSS_DONE){
            g.dungeon=(DungeonStory){.phase=DUNGEON_DONE,.rescued=rescue,.midPlayed=true,.relicOnFloor=(s->flags&RUN_RELIC_FLOOR)!=0};
            g.dungeonRelicClaimed=(s->flags&RUN_RELIC_CLAIMED)!=0;
            if(combatEffectsEnabled)ketchupBoss(&ketchupFX,DUNGEON_JOSH_X,DUNGEON_JOSH_Y,mapBlocked);
        }else{
            dungeonBegin();dungeonOffer();dungeonSelectRescue(rescue);
            /* Keep exactly the saved reserve, not the boss starter refill. */
            g.ammo[G_PISTOL]=s->ammo[G_PISTOL];
            g.dungeonRelicClaimed=(s->flags&RUN_RELIC_CLAIMED)!=0;
        }
    }
    setupWave(s->wave);g.invuln=1.f;visitTravelLocation(currentMap);
}
static bool continueRun(void){
    if(!runLoad(RUN_SAVE_PATH,&checkpoint)){hasCheckpoint=false;checkpointError=true;return false;}
    hasCheckpoint=true;checkpointError=false;restoreRun(&checkpoint);return true;
}
static bool discardCheckpoint(void){
    if(!runDelete(RUN_SAVE_PATH)){checkpointError=true;return false;}
    hasCheckpoint=false;checkpointError=false;return true;
}
static void requestNewRun(int map,State from){
    if(hasCheckpoint){confirmMap=map;confirmReturn=from;confirmYes=false;g.state=ST_CONFIRM_NEW;}
    else {checkpointError=false;startRunAt(map);}
}
static int multiplier(void) { return 1 + (g.combo / 10 > 9 ? 9 : g.combo / 10); }

static void shoot(float angle,int damage) {
    bool fire = g.fireAmmo > 0;
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!g.bullets[i].active) {
            g.bullets[i] = (Bullet){ .x = g.px, .y = g.py,
                .vx = cosf(angle) * BULLET_SPEED, .vy = sinf(angle) * BULLET_SPEED,
                .active = true, .fire = fire, .rift=g.gun==G_RIFT, .pierce = g.gun!=G_RIFT&&(fire || g.timer[PU_PIERCE] > 0), .damage=damage };
            g.shots++;return;
        }
    }
}

static void fireGun(float angle) {
    int k=g.gun;const GunDef *gun=&GUNS[k];
    if(g.reloadT>0)return;
    if(g.mag[k]<=0){if(g.ammo[k])startReload();else if(g.lootNotice<=0)notice(LOOT_NO_AMMO);return;}
    g.mag[k]--;
    g.gunKick=.105f;g.muzzleT=g.silencer?.055f:.045f;
    audioPlaySfx(k==G_RIFT?SFX_MAGIC_BOOM:SFX_SHOOT);
    float noiseRadius=g.silencer?58.0f:(k==G_SHOTGUN?230.0f:190.0f);
    for(int i=0;i<MAX_ZOMBIES;i++)if(g.zombies[i].active&&dist2(g.zombies[i].x,g.zombies[i].y,g.px,g.py)<noiseRadius*noiseRadius){g.zombies[i].alerted=true;g.zombies[i].alertTimer=9;}
    for(int i=0;i<gun->pellets;i++)shoot(angle+(i-(gun->pellets-1)*.5f)*.115f,gun->damage+g.damageUpgrade);
    if(g.timer[PU_SPREAD]>0){shoot(angle-.30f,gun->damage+g.damageUpgrade);shoot(angle+.30f,gun->damage+g.damageUpgrade);}
    if(g.fireAmmo>0)g.fireAmmo--;
    g.fireCd=gun->cool*(g.timer[PU_RAPID]>0?.48f:1.0f);
}
// Shared shortest-path distance field from the player, updated a few times/sec.
// All paths are derived from the same solid tile grid used by collision.
static void refreshPaths(float dt){
    int pc=(int)(g.px/20),pr=(int)(g.py/20);
    (void)dt;
    // Paths depend on the player's tile and gate/door geometry, not time.
    // Every geometry-changing interaction already marks pathDirty.
    if(!pathDirty&&pc==pathPlayerCol&&pr==pathPlayerRow)return;
    pathDirty=false;pathPlayerCol=pc;pathPlayerRow=pr;
    memset(pathDist,0xff,sizeof pathDist);
    if(hasShelter()&&safeBarricaded&&safeInterior(pc,pr)){pc=safeCol();pr=safeRow()-1;}
    if(pc<0||pc>=mapCols()||pr<0||pr>=mapRows()||mapTileBlocked(pc,pr))return;
    static unsigned short q[MAP_COLS*MAP_ROWS];
    int head=0,tail=0;pathDist[pr][pc]=0;q[tail++]=pr*MAP_COLS+pc;
    const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
    while(head<tail){
        int pos=q[head++],r=pos/MAP_COLS,c=pos%MAP_COLS;
        int sc,sr;
        if(currentMap==0&&hospitalStairLink(c,r,&sc,&sr)&&pathDist[sr][sc]==65535&&!mapTileBlocked(sc,sr)){
            pathDist[sr][sc]=pathDist[r][c]+1;q[tail++]=sr*MAP_COLS+sc;
        }
        for(int j=0;j<4;j++){
            int nr=r+dy[j],nc=c+dx[j];
            if(nr<0||nr>=mapRows()||nc<0||nc>=mapCols()||pathDist[nr][nc]!=65535)continue;
            // At a 20px tile center or cardinal edge, a 7px radius
            // can touch only the two adjacent tiles. The source is open.
            if(mapTileBlocked(nc,nr))continue;
            pathDist[nr][nc]=pathDist[r][c]+1;q[tail++]=nr*MAP_COLS+nc;
        }
    }
}
static void chaseTarget(Zombie *z,float *tx,float *ty){
    *tx=g.px;*ty=g.py;
    if(lineOfSight(z->x,z->y,g.px,g.py))return;
    if(hasShelter()&&safeBarricaded&&safeInterior((int)(z->x/20),(int)(z->y/20))&&safeInterior((int)(g.px/20),(int)(g.py/20)))return;
    int c=(int)(z->x/20),r=(int)(z->y/20);
    if(c<0||c>=mapCols()||r<0||r>=mapRows())return;
    unsigned short best=pathDist[r][c];
    const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
    for(int j=0;j<4;j++){
        int nr=r+dy[j],nc=c+dx[j];
        if(nr<0||nr>=mapRows()||nc<0||nc>=mapCols())continue;
        if(pathDist[nr][nc]<best){best=pathDist[nr][nc];*tx=nc*20+10;*ty=nr*20+10;}
    }
    // The stair edge is part of the path graph; only alerted infected
    // moving toward the player can transition, never bullets or wandering AI.
    int sc,sr;
    if(currentMap==0&&hospitalStairLink(c,r,&sc,&sr)&&pathDist[sr][sc]<best){
        float x=c*20+10,y=r*20+10;
        if(dist2(z->x,z->y,x,y)<4*4&&!mapBlockedBody(sc*20+10,sr*20+10,7)){
            z->x=sc*20+10;z->y=sr*20+10;*tx=g.px;*ty=g.py;
            return;
        }
        *tx=x;*ty=y;best=pathDist[sr][sc];
    }
    // When the safehouse is sealed, let alerted zombies approach the door.
    if(best==65535&&hasShelter()&&safeBarricaded&&safeInterior((int)(g.px/20),(int)(g.py/20))){*tx=safeCol()*20+10;*ty=safeRow()*20-10;}
}
static bool validSpawnTile(int col,int row){
    if(col<1||col>=mapCols()-1||row<1||row>=mapRows()-1)return false;
    char tile=MAPS[currentMap][row][col];
    if(tile!='.'&&tile!='s'&&tile!='='&&tile!='i'&&tile!='j'&&tile!='k'&&tile!='q'&&tile!='r'&&tile!='v'&&tile!='M'&&tile!='l'&&tile!='a'&&tile!='e'&&tile!='h'&&tile!=DIRT_TILE)return false;
    if(safeInterior(col,row)||pathDist[row][col]==65535)return false;
    /* Upper floors are now valid spawn rooms, connected by stair edges. */
    if(!secretRoomOpen&&((currentMap==0&&col>=46&&col<=52&&row>=3&&row<=6)||(currentMap==1&&col>=48&&col<=52&&row>=3&&row<=6)))return false;
    float tx=col*20+10,ty=row*20+10;
    return !mapBlockedBody(tx,ty,7)&&dist2(tx,ty,g.px,g.py)>=105.0f*105.0f;
}
static bool findSpawnPoint(float *x,float *y){
    refreshPaths(0);
    for(int attempt=0;attempt<160;attempt++){
        int col=1+rand()%(mapCols()-2),row=1+rand()%(mapRows()-2);
        if(currentMap==0){
            if(rand()%100<(playerUpper()?55:24)){
                const TownStair *t=&townStairs[rand()%TOWN_STAIR_COUNT];
                col=t->x0+1+rand()%(t->x1-t->x0-1);row=t->y0+HOSP_OFFSET+1+rand()%(t->y1-t->y0-1);
            }else row=1+rand()%(TOWN_ROWS-2);
        }
        if(validSpawnTile(col,row)){*x=col*20+10;*y=row*20+10;return true;}
    }
    // Deterministic fallback: bad random rolls can never stall a wave.
    for(int row=1;row<mapRows()-1;row++)for(int col=1;col<mapCols()-1;col++)
        if(validSpawnTile(col,row)){*x=col*20+10;*y=row*20+10;return true;}
    if(playerUpper())for(int row=1;row<TOWN_ROWS-1;row++)for(int col=1;col<mapCols()-1;col++){
        char t=MAPS[0][row][col];if(pathDist[row][col]!=65535&&!safeInterior(col,row)&&(t=='.'||t=='s'||t=='='||t=='i'||t=='h')&&!mapBlockedBody(col*20+10,row*20+10,7)){*x=col*20+10;*y=row*20+10;return true;}
    }
    return false;
}
static void endGame(void);
#include "fusion_logic.h"
static bool spawnZombie(void) {
    for(int i=0;i<MAX_ZOMBIES;i++){
        if(g.zombies[i].active)continue;
        float x,y;
        bool boss = (g.wave > 0 && g.wave % 5 == 0 && g.toSpawn == 1);
        bool seededPair=!boss&&currentMap==2&&g.fusionPairRemaining>0&&gzFindTankSpawn(&x,&y);
        if(!seededPair&&!findSpawnPoint(&x,&y))return false;
        ZombieKind kind = Z_NORMAL;
        if(seededPair){const FusionDef *d=fusionDef(g.fusionSeedRecipe);kind=(ZombieKind)(g.fusionPairRemaining==2?d->a:d->b);g.fusionPairRemaining--;}
        else if (!boss) {int roll=rand()%100;
            if(currentMap==2&&roll>=80)kind=Z_LEECH;
            else if(currentMap==2&&roll>=65&&g.wave>=2)kind=Z_HUSK;
            else if(currentMap==1&&roll>=85)kind=Z_ARMORED;
            else if(currentMap==HIGHWAY_MAP&&roll>=68)kind=Z_RUNNER;
            else if(roll<12)kind=Z_RUNNER;else if(roll<21)kind=Z_TANK;else if(roll<32)kind=Z_SPITTER;
            else if(roll<44)kind=Z_CRAWLER;else if(roll<52&&g.wave>=2)kind=Z_SCREAMER;else if(roll<59&&g.wave>=3)kind=Z_ARMORED;
        }
        int rank=0;
        if(currentMap==3){rank=cultRankForWave(g.wave,rand(),boss,!g.cultRankSeeded);g.cultRankSeeded=true;const ZombieKind kinds[]={Z_NORMAL,Z_RUNNER,Z_SPITTER,Z_ARMORED,Z_SCREAMER};kind=kinds[rank-1];}
        int hp = boss ? (18 + g.wave * 3 + g.level * 4) : (3 + g.wave / 4 + g.level * 2);
        if (kind == Z_RUNNER) hp = hp > 2 ? hp - 1 : hp;
        if (kind == Z_TANK) hp = tankHealth(hp);
        if (kind == Z_SPITTER) hp += 2;
        if(kind==Z_CRAWLER&&hp>2)hp--;
        if(kind==Z_ARMORED)hp=armoredHealth(hp);
        if(kind==Z_LEECH)hp=hp>3?hp-2:hp;
        if(kind==Z_HUSK)hp=hp*2;
        hp=difficultyHealth(hp,g.difficulty);
        // A newly spawned zombie may reuse a defeated slot. Clear that slot
        // in all active piercers so the new enemy can be hit normally.
        for(int b=0;b<MAX_BULLETS;b++)if(g.bullets[b].active&&g.bullets[b].pierce)
            bulletResetHitSlot(&g.bullets[b],i);
        g.zombies[i] = (Zombie){ .x=x, .y=y, .hp=hp, .maxHp=hp, .active=true, .alerted=rushWave(g.wave),.alertTimer=rushWave(g.wave)?999.f:0,.boss=boss, .kind=kind, .cultRank=rank, .armor=rank==5?5:kind==Z_ARMORED?3:kind==Z_HUSK?2:0, .screamCd=1.5f, .spitCd=1.0f + frand() * 1.5f, .groanCd=0.8f + frand() * 2.0f };
        return true;
    }
    return false;
}

static PowerType randomPower(void) {
    PowerType t = (PowerType)(rand() % PU_COUNT);
    // Time Stop and Extra Life are rare: usually reroll into a common powerup.
    if ((t == PU_LIFE || t == PU_TIMESTOP) && frand() > 0.4f) t = (PowerType)(rand() % PU_TIMESTOP);
    if(t==PU_FIRE)t=hasSkill(SK_ARSENAL)&&!g.projectorEnergy&&rand()%4==0?PU_FIRE:PU_SHIELD;
    return t;
}

static bool safeDropPosition(float *x,float *y){
    if(!mapBlockedBody(*x,*y,7))return true;
    float ox=*x,oy=*y,best=100.f*100.f;bool found=false;
    int c=(int)(ox/TILE_SIZE),r=(int)(oy/TILE_SIZE);
    for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
        float nx=(c+dx)*TILE_SIZE+10,ny=(r+dy)*TILE_SIZE+10,d=dist2(ox,oy,nx,ny);
        if(d<best&&!mapBlockedBody(nx,ny,7)&&lineOfSight(ox,oy,nx,ny)){*x=nx;*y=ny;best=d;found=true;}
    }
    return found;
}
static void dropAmmo(float x,float y,int k){
    if(!safeDropPosition(&x,&y))return;
    for(int i=0;i<MAX_PICKUPS;i++)if(!g.pickups[i].active){
        const int amount[]={5,2,9,2};
        g.pickups[i]=(Pickup){.x=x,.y=y,.life=34,.active=true,.ammoCount=amount[k],.ammoGun=k};return;
    }
}
static void dropPickup(float x, float y) {
    if(!safeDropPosition(&x,&y))return;
    for (int i = 0; i < MAX_PICKUPS; i++) {
        if (!g.pickups[i].active) {
            PowerType type=randomPower();
            // Extra Life is the other randomly spawned healing pickup.
            // A rejected healing candidate does not inflate other drop rates.
            if(type==PU_LIFE&&!keepHealingSpawn((unsigned)rand()))return;
            g.pickups[i] = (Pickup){ .x=x, .y=y, .life=28.0f, .type=type, .active=true };
            return;
        }
    }
}

static void dropRareWeapon(float x, float y) {
    if(!safeDropPosition(&x,&y))return;
    int slot=-1;float oldest=1e9f;
    for(int i=0;i<MAX_PICKUPS;i++){if(!g.pickups[i].active){slot=i;break;}if(g.pickups[i].ammoCount&&g.pickups[i].life<oldest){slot=i;oldest=g.pickups[i].life;}}
    if(slot>=0) {
        g.pickups[slot] = (Pickup){ .x=x, .y=y, .life=42.0f, .type=PU_MELEE, .active=true,
            .rareWeapon=true, .dropWeapon=(Weapon)(1 + rand() % (W_SHIELD)) };
        return;
    }
}

static void joshClearAttacks(void);
static bool dungeonDamageCheck(Zombie *z){
    if(!z->prophet)return false;
    if(dungeonStoryNeedsMid(&g.dungeon,z->hp,z->maxHp)){
        // Keep the midpoint playable even if a large damage source crosses it.
        z->hp=(z->maxHp+1)/2;z->burn=z->hitT=0;
        combatClear(&combatEffects);joshClearAttacks();dungeonStoryMid(&g.dungeon);
        g.state=ST_DUNGEON_MID;audioPlaySfx(SFX_LEVEL);return true;
    }
    if(dungeonStoryNeedsShift(&g.dungeon,z->hp,z->maxHp)){
        if(z->hp<1)z->hp=1;
        combatClear(&combatEffects);joshClearAttacks();dungeonStoryShift(&g.dungeon);
        g.state=ST_DUNGEON_SHIFT;audioPlaySfx(SFX_LEVEL);return true;
    }
    return false;
}
static void dungeonFinishEnd(void){
    if(!dungeonStoryFinishEnd(&g.dungeon))return;
    Zombie *z=&g.zombies[0];
    if(combatEffectsEnabled)ketchupBoss(&ketchupFX,DUNGEON_JOSH_X,DUNGEON_JOSH_Y,mapBlocked);
    z->active=false;g.score+=2500;g.waveDelay=2.f;g.combo++;
    g.state=ST_PLAY;g.invuln=1.2f;g.defeats++;earnSkill(3);
    audioPlaySfx(SFX_LEVEL);if(g.dungeon.endReward)dropRareWeapon(z->x,z->y);
}
static void killZombie(Zombie *z, bool canDrop) {
    if(!z->active)return; // multiple damage sources must not count the same defeat twice
    if(z->prophet){
        if(dungeonDamageCheck(z)||!dungeonStoryBeginEnd(&g.dungeon,canDrop))return;
        combatClear(&combatEffects);joshClearAttacks();z->hp=0;z->burn=z->hitT=0;
        memset(g.bullets,0,sizeof g.bullets);
        g.state=ST_DUNGEON_END;audioPlaySfx(SFX_MENU_CONFIRM);return;
    }
    combatEmit(&combatEffects,combatEffectsEnabled,z->x,z->y,true);
    if(combatEffectsEnabled)ketchupEmit(&ketchupFX,z->x,z->y,true,mapBlocked);
    z->active = false;g.defeats++;
    if(gzIsFusion(z)&&z->fusionId>=0&&z->fusionId<FUSION_RECIPE_COUNT){
        int id=z->fusionId;
        if(fusionRecord[id]<65535){g.fusionKills[id]=++fusionRecord[id];fusionRecordDirty=true;}
    }
    if(z->cultRank)recordCultDefeat(z->cultRank);else recordBaseDefeat(z->kind,z->boss);
    if(z->kind==Z_TITAN)g.zombieKills[Z_TITAN]++;else if(z->boss)g.zombieKills[Z_COUNT]++;else if((unsigned)z->kind<Z_COUNT)g.zombieKills[z->kind]++;
    if(canDrop&&frand()<(g.difficulty==DIFF_EASY?.16f:g.difficulty==DIFF_HARD?.09f:.13f)+(hasSkill(SK_SCAVENGE)?.01f:0))dropAmmo(z->x,z->y,chooseAmmoKind());
    g.combo++;
    g.score += (z->kind==Z_TITAN?(1800+g.wave*150):z->kind==Z_CONFLUX?200+fusionDef(z->fusionId)->hpBonus*15:z->boss?(1000+g.wave*100):100) * multiplier() * (g.timer[PU_DOUBLE] > 0 ? 2 : 1) * (g.survival ? 2 : 1);
    audioPlaySfx(SFX_KILL);
    if (z->boss && canDrop) { dropPickup(z->x, z->y); dropRareWeapon(mapBlocked(z->x+12,z->y)?z->x:z->x+12, z->y); }
    else if (canDrop && frand() < 0.025f) dropRareWeapon(z->x, z->y);
    else if (canDrop && frand() < (0.08f + (g.wave < 20 ? g.wave : 20) * 0.006f)) dropPickup(z->x, z->y);
}

static void useGear(int which){
    if(g.state!=ST_PLAY)return;
    if(which==3){if(!repairBarricade())audioPlaySfx(SFX_MENU);return;}
    if(which==4){if(hasSkill(SK_DODGE)&&g.dodgeCd<=0){g.dodgeT=.23f;g.dodgeCd=4.f;g.invuln=fmaxf(g.invuln,.23f);audioPlaySfx(SFX_MENU_CONFIRM);}return;}
    if(g.gearFx>0)return;
    float range=which==0?95:which==1?82:65;
    if(which==0){if(g.projectorEnergy<5)return;g.projectorEnergy-=5;}
    else if(which==1){if(!g.blastCharges)return;g.blastCharges--;}
    else if(which==2){if(!g.flameOrbs)return;g.flameOrbs--;}else return;
    g.gearX=g.px;g.gearY=g.py;g.gearRadius=range;g.gearFx=.35f;
    audioPlaySfx(SFX_LEVEL);
    for(int i=0;i<MAX_ZOMBIES;i++){
        Zombie *z=&g.zombies[i];if(!z->active||dist2(g.px,g.py,z->x,z->y)>range*range||!lineOfSight(g.px,g.py,z->x,z->y))continue;
        z->hp-=which==0?3:which==1?9:4;z->alerted=true;z->hitT=.12f;
        if(dungeonDamageCheck(z))return;
        if(z->hp<=0){killZombie(z,true);if(g.state!=ST_PLAY)return;}
    }
}
static void chooseWaveReward(int choice){
    if(g.state!=ST_WAVE_REWARD)return;
    setupWave(g.wave+1);
    if(g.owned[G_PISTOL])addAmmo(G_PISTOL,12);
    if(g.owned[G_SHOTGUN])addAmmo(G_SHOTGUN,4);
    if(g.owned[G_SMG])addAmmo(G_SMG,14);
    if(choice==0)addAmmo(g.gun,g.gun==G_RIFT?3:g.gun==G_SHOTGUN?5:15);
    else if(choice==1){if(g.medkits+g.bandages<bagCapacity())g.bandages++;else g.shield=true;}
    else {g.timer[PU_SPEED]=fmaxf(g.timer[PU_SPEED],15);if(g.materials<MATERIAL_CAP)g.materials++;}
    g.state=ST_PLAY;audioPlaySfx(SFX_MENU_CONFIRM);
}
static bool collectPickup(Pickup *p){
    if(!p->active)return false;
    if(p->ammoCount){
        if(g.ammo[p->ammoGun]>=ammoCapacity(p->ammoGun))return false;
        addAmmo(p->ammoGun,p->ammoCount);notice(ammoNotice(p->ammoGun));
        p->active=false;g.supplies++;audioPlaySfx(SFX_MENU_CONFIRM);return true;
    }
    p->active=false;g.supplies++;
    if(p->rareWeapon){
        g.weapon=p->dropWeapon;g.weaponT=WEAPON_SECONDS*1.5f;g.score+=500;
        notice(LOOT_WEAPON);audioPlaySfx(SFX_LEVEL);return true;
    }
    notice(LOOT_PICKUP);audioPlaySfx(SFX_MENU_CONFIRM);
            switch (p->type) {
                case PU_BOMB:
                    for (int j = 0; j < MAX_ZOMBIES; j++){
                        Zombie *z=&g.zombies[j];if(!z->active)continue;
                        if(z->kind==Z_TITAN){z->hp-=z->maxHp/3;z->armor=0;if(z->hp<=0)killZombie(z,false);}
                        else if(z->prophet){z->hp-=z->maxHp/3;if(dungeonDamageCheck(z))return true;if(z->hp<=0){killZombie(z,false);if(g.state!=ST_PLAY)return true;}}
                        else killZombie(z,false);
                    }
                    break;
                case PU_SHIELD: g.shield = true; break;
                case PU_LIFE:
                    if (g.lives < 5) g.lives++;
                    else g.score += 500;
                    break;
                case PU_FIRE: if(hasSkill(SK_ARSENAL)&&!g.projectorEnergy){g.projectorEnergy=PROJECTOR_ENERGY;notice(LOOT_PROJECTOR);}else g.shield=true;break;
                case PU_MELEE:
                    g.weapon = (Weapon)(1 + rand() % (W_SHIELD));
                    g.weaponT = WEAPON_SECONDS;
                    break;
                case PU_TIMESTOP: g.timer[PU_TIMESTOP] = TIMESTOP_SECONDS; break;
                default:
                    g.timer[p->type] = (p->type == PU_FREEZE) ? 5.0f : 10.0f;
                    break;
            }
    return true;
}
static void endGame(void) {
    if(hasCheckpoint)discardCheckpoint();
    g.deathTime=0;g.state=ST_DEATH;
}

#include "josh_combat.h"

static void recordScore(void) {
    char name[NAME_LEN];
    askName(name);
    g.newRank = insertScore(name, g.score);
    writeSave();
    g.state = ST_OVER;
}

// One melee swing: hits every zombie inside the weapon's arc and reach.
static void swingMelee(void) {
    audioPlaySfx(SFX_MELEE);
    const WeaponDef *w = &WEAPONS[g.weapon];
    g.swingT = SWING_TIME;
    g.swingAngle=g.face;
    g.swingCd = w->cooldown;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &g.zombies[i];
        if (!z->active) continue;
        float dx = z->x - g.px, dy = z->y - g.py;
        float d = sqrtf(dx * dx + dy * dy);
        // A melee swing hits reliably in close range, including enemies beside/behind the survivor.
        if (d > w->range + 10.0f || !lineOfSight(g.px,g.py,z->x,z->y)) continue;
        if (d > 0.01f) {
            float knock=w->knock*(hasSkill(SK_INNER)?1.2f:1.f);
            float kx=z->x+dx/d*knock, ky=z->y+dy/d*knock;
            if (!mapBlockedBody(kx,ky,7.0f)) { z->x=kx; z->y=ky; }
        }
        z->hp -= boostedDamage(w->damage + 1,true);
        if(g.weapon==W_EMBER){z->burn=2.f;z->burnTick=.5f;}
        z->hitT=.12f;
        if(dungeonDamageCheck(z))return;
        if (z->hp <= 0){killZombie(z, true);if(g.state!=ST_PLAY)return;}
        else {combatEmit(&combatEffects,combatEffectsEnabled,z->x,z->y,false);if(combatEffectsEnabled)ketchupEmit(&ketchupFX,z->x,z->y,false,mapBlocked);}
    }
}

static bool updateContamination(float dt){
    // Fictional contamination is an optional, visibly marked hazard. Exposure
    // accumulates slowly, gives warning, and drains quickly on safe ground.
    if(routeHasContamination(currentMap)){
        bool contaminated=MAPS[currentMap][(int)(g.py/20)][(int)(g.px/20)]=='n';
        if(contaminated){
            g.exposure=fminf(3,g.exposure+dt*(hasSkill(SK_EXPOSURE)?.9f:1.f));
            if(g.exposure>=3&&g.invuln<=0){
                g.exposure=0;g.invuln=1.5f;g.damageFlash=.6f;g.combo=0;
                if(g.shield)g.shield=false;else loseLife();
                audioPlaySfx(SFX_HURT);
                if(g.lives<=0){endGame();return true;}
            }
        }else g.exposure=fmaxf(0,g.exposure-dt*2);
    }

    return false;
}

// ---------------------------------------------------------------- simulation
static void update(float dt, u32 held, circlePosition cp, circlePosition cs) {
    if(combatEffectsEnabled){combatTick(&combatEffects,dt);ketchupTick(&ketchupFX,dt,mapBlocked);}
    spitterTick(&spitterEffects,dt);
    if(saiygenTick(&g.saiygen,&eggs,dt)){eggsDirty=true;saveEggs();}
    animClock += dt;
    g.lightClock += dt;
    if(g.lightClock>=160.0f) g.lightClock-=160.0f;
    if(g.lootNotice>0) g.lootNotice-=dt;
    g.healCd=fmaxf(0,g.healCd-dt);g.dodgeCd=fmaxf(0,g.dodgeCd-dt);g.dodgeT=fmaxf(0,g.dodgeT-dt);g.gearFx=fmaxf(0,g.gearFx-dt);g.rushNotice=fmaxf(0,g.rushNotice-dt);
    g.runTime+=dt;g.weatherClock+=dt;if(g.weatherClock>=140)g.weatherClock-=140;
    if(g.reloadT>0){g.reloadT-=dt;if(g.reloadT<=0){int k=g.gun,need=GUNS[k].mag-g.mag[k];if(need>g.ammo[k])need=g.ammo[k];g.mag[k]+=need;g.ammo[k]-=need;g.reloadT=0;}}
    // movement (circle pad dy is up-positive, screen y is down-positive)
    float speed = PLAYER_SPEED * (1+saiygenSpeed(g.saiygen.stage)+(hasSkill(SK_LIMIT)?.05f:0)) * (hasSkill(SK_SPEED)?1.05f:1.f) * (g.dodgeT>0?1.8f:1.f) * (g.quietShoes ? 1.12f : 1.0f) * (g.timer[PU_SPEED] > 0 ? 1.6f : 1.0f);
    float mx,my;
    zaMovementVector(cp.dx,-cp.dy,&mx,&my);
    playerMoving = (mx != 0.0f || my != 0.0f);
    float nextX = clampf(g.px + mx * speed * dt, 10, mapCols()*TILE_SIZE - 10);
    float nextY = clampf(g.py + my * speed * dt, 10, mapRows()*TILE_SIZE - 10);
    if (!mapBlockedBody(nextX, g.py, PLAYER_RADIUS)) g.px = nextX;
    if (!mapBlockedBody(g.px, nextY, PLAYER_RADIUS)) g.py = nextY;
    if(routeAtExit(currentMap,g.px,g.py,mx,my)){beginTravel(routeNext(currentMap));return;}
    if(updateContamination(dt))return;
    dungeonCollectRelic();

    updateCamera();
    g.ambientClock-=dt;g.stepClock-=dt;
    if(g.ambientClock<=0){
        int ambient=currentMap==0&&(playerUpper()||hospitalInside((int)(g.px/20),(int)(g.py/20)))?SFX_CREAK:SFX_WIND;
        if(currentMap==0)for(int i=0;i<MAX_ZOMBIES;i++)if(g.zombies[i].active&&hospitalUpperRow((int)(g.zombies[i].y/20))!=playerUpper()&&dist2(g.px,fmodf(g.py,HOSP_OFFSET*20),g.zombies[i].x,fmodf(g.zombies[i].y,HOSP_OFFSET*20))<100*100){ambient=SFX_CREAK;break;}
        audioPlaySfx(ambient);g.ambientClock=6+frand()*6;
    }
    if(playerMoving&&g.stepClock<=0&&g.fireCd<=0){audioPlaySfx(SFX_STEP);g.stepClock=.48f;}
    refreshPaths(dt);
    // aiming: ABXY first, then C-stick
    float ax = 0, ay = 0;
    if (held & KEY_A) ax += 1;
    if (held & KEY_Y) ax -= 1;
    if (held & KEY_B) ay += 1;
    if (held & KEY_X) ay -= 1;
    if (ax == 0 && ay == 0) {
        float cx = cs.dx, cy = -cs.dy;
        if (cx * cx + cy * cy > 40 * 40) { ax = cx; ay = cy; }
    }

#ifdef ZA_PC
    bool mouseFire=false;
    float mouseAx,mouseAy;
    if(pcAim(g.px-g.camX,g.py-g.camY,&mouseAx,&mouseAy,&mouseFire)){ax=mouseAx;ay=mouseAy;}
#endif
    // facing (used by melee): aim direction wins, otherwise movement direction
    if (ax != 0 || ay != 0) g.face = atan2f(ay, ax);
    else if (mx != 0 || my != 0) g.face = atan2f(my, mx);

    // gun
    g.fireCd -= dt;
    g.gunKick=fmaxf(0,g.gunKick-dt);g.muzzleT=fmaxf(0,g.muzzleT-dt);g.damageFlash=fmaxf(0,g.damageFlash-dt);
    bool trigger=(ax!=0||ay!=0);
#ifdef ZA_PC
    trigger=trigger&&mouseFire;
    bool pressed=pcFirePressed();
#else
    bool pressed=trigger&&(!g.triggerHeld||(hidKeysDown()&(KEY_A|KEY_B|KEY_X|KEY_Y)));
#endif
    if(shotRequested(g.gun==G_PISTOL,trigger,pressed)&&g.fireCd<=0)fireGun(atan2f(ay,ax));
    g.triggerHeld=trigger;

    // melee
    if (g.swingT > 0) g.swingT -= dt;
    if (g.swingCd > 0) g.swingCd -= dt;
    if (g.weapon != W_NONE) {
        g.weaponT -= dt;
        if(g.weaponT<=0){g.weapon=W_KNIFE;g.weaponT=99999;}
    }
    if (g.weapon != W_NONE && (held & (KEY_L | KEY_R | KEY_ZL | KEY_ZR)) && g.swingCd <= 0) swingMelee();
    if(g.state!=ST_PLAY)return;

    // timers. When Time Stop runs out, the zombies lose track of the player.
    bool wasStopped = g.timer[PU_TIMESTOP] > 0;
    for (int t = 0; t < PU_COUNT; t++) if (g.timer[t] > 0) g.timer[t] -= dt;
    if (wasStopped && g.timer[PU_TIMESTOP] <= 0) g.confuse = CONFUSE_SECONDS;
    else if (!wasStopped && g.confuse > 0) g.confuse -= dt;
    bool stopped = g.timer[PU_TIMESTOP] > 0;
    if (g.invuln > 0) g.invuln -= dt*(hasSkill(SK_ODDS)&&g.lives==1?.8f:1.f);

    // bullets (keep flying during a time stop, and zombies still take damage)
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g.bullets[i];
        if (!b->active) continue;
        float oldX=b->x, oldY=b->y;
        float nextX=b->x+b->vx*dt, nextY=b->y+b->vy*dt;
        if (bulletHitsWall(oldX,oldY,nextX,nextY)) { b->active=false; continue; }
        b->x=nextX; b->y=nextY;
        if(b->spitVisual>0)b->spitVisual=fmaxf(0,b->spitVisual-dt);
        if (b->x < -5 || b->x > mapCols()*TILE_SIZE + 5 || b->y < -5 || b->y > mapRows()*TILE_SIZE + 5) { b->active = false; continue; }
        if (b->hostile) {
            if (dist2(b->x,b->y,g.px,g.py) < 11.0f*11.0f && g.invuln <= 0) {
                b->active=false;
                if (g.shield) { g.shield=false; g.invuln=0.8f; }
                else { loseLife();g.damageFlash=.6f; g.combo=0; g.invuln=1.5f; audioPlaySfx(SFX_HURT); if (g.lives<=0) { endGame(); return; } }
            }
            continue;
        }
        for (int j = 0; j < MAX_ZOMBIES; j++) {
            Zombie *z = &g.zombies[j];
            if(!z->active)continue;
            float hitRadius=z->kind==Z_TITAN?16.0f:z->kind==Z_CONFLUX?fminf(14.0f,fmaxf(8.0f,9.0f*fusionDef(z->fusionId)->body)):9.0f;
            if (dist2(b->x,b->y,z->x,z->y)>hitRadius*hitRadius||
                ((z->kind==Z_TITAN||z->kind==Z_CONFLUX)&&!lineOfSight(b->x,b->y,z->x,z->y))) continue;
            if (b->pierce) {
                // Each piercing projectile can damage a given live slot once,
                // even when three or more zombies overlap.
                if(!bulletFirstHit(b,j))continue;
            } else {
                b->active = false;
            }
            if(!b->countedHit){b->countedHit=true;g.hits++;}
            if(z->armor>0)z->armor--;else z->hp-=boostedDamage(b->damage>0?b->damage:1,false);
            z->hitT=.12f;
            if(dungeonDamageCheck(z))return;
            if (z->hp <= 0) {
                killZombie(z, true);if(g.state!=ST_PLAY)return;
            } else {
                combatEmit(&combatEffects,combatEffectsEnabled,z->x,z->y,false);
                if(combatEffectsEnabled)ketchupEmit(&ketchupFX,z->x,z->y,false,mapBlocked);
                if (b->fire) {            // fire rounds set the target burning
                    if (z->burn <= 0) z->burnTick = 0.5f;
                    z->burn = 3.0f;
                }
            }
            if(b->rift){
                g.gearX=b->x;g.gearY=b->y;g.gearRadius=31;g.gearFx=.3f;
                for(int a=0;a<MAX_ZOMBIES;a++){Zombie *other=&g.zombies[a];if(a==j||!other->active||dist2(b->x,b->y,other->x,other->y)>31*31||!lineOfSight(b->x,b->y,other->x,other->y))continue;
                    if(other->armor>0)other->armor--;else other->hp-=2;other->hitT=.12f;
                    if(dungeonDamageCheck(other))return;
                    if(other->hp<=0){killZombie(other,true);if(g.state!=ST_PLAY)return;}
                }
            }
            if (!b->pierce) break;
        }
    }

    // The garden's little seed launcher assists only in its immediate vicinity.
    if(currentMap==0&&g.gardenActive){
        g.gardenCd-=dt;g.gardenShotT=fmaxf(0,g.gardenShotT-dt);int c,r;
        if(g.gardenCd<=0&&eggPosition(E_GARDEN,&c,&r)&&dist2(g.px,g.py,c*20+10,r*20+10)<105*105){
            for(int i=0;i<MAX_ZOMBIES;i++){Zombie *z=&g.zombies[i];if(!z->active||dist2(z->x,z->y,c*20+10,r*20+10)>70*70||!lineOfSight(c*20+10,r*20+10,z->x,z->y))continue;
                g.gardenCd=1.6f;g.gardenShotT=.24f;g.gardenTargetX=z->x;g.gardenTargetY=z->y;
                if(--z->hp<=0)killZombie(z,false);else z->hitT=.12f;break;
            }
        }
    }
    // zombies
    float base = (28.0f + (g.wave < 20 ? g.wave : 20) * 3.0f + g.level * 5.0f)*1.05f;
    float chase = g.timer[PU_FREEZE] > 0 ? 0.0f : base;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &g.zombies[i];
        if (!z->active) continue;
        z->hitT=fmaxf(0,z->hitT-dt);
        z->spitPose=SPIT_WALK;z->spitFlash=fmaxf(0,z->spitFlash-dt);
        if (stopped) continue; // time stopped: frozen in place and harmless (but still damageable)

        if (z->burn > 0) {
            z->burn -= dt;
            z->burnTick -= dt;
            if (z->burnTick <= 0) {
                z->burnTick += 0.5f;
                --z->hp;if(dungeonDamageCheck(z))return;
                if(z->hp<=0){killZombie(z,true);if(g.state!=ST_PLAY)return;continue;}
            }
        }

        float soundRange=(g.quietShoes?23.0f:48.0f)*(hasSkill(SK_STEALTH)?.9f:1.f);
        if(playerMoving&&dist2(z->x,z->y,g.px,g.py)<soundRange*soundRange){z->alerted=true;z->alertTimer=4.0f;}
        const FusionDef *hybrid=gzIsFusion(z)?fusionDef(z->fusionId):NULL;
        unsigned fusionFlags=hybrid?hybrid->flags:0;
        float sightRange=z->kind==Z_TITAN?165.0f:z->kind==Z_SCREAMER?145.0f:z->kind==Z_LEECH?132.0f:(fusionFlags&(FF_STALK|FF_CALL))?142.0f:112.0f;
        if(currentMap==0&&g.weatherClock>=102&&g.weatherClock<130)sightRange*=.76f;
        if(currentMap==1&&g.weatherClock>=84&&g.weatherClock<122)sightRange*=.88f;
        if(currentMap==1&&playerMoving&&!g.quietShoes){
            char under=MAPS[1][(int)(g.py/20)][(int)(g.px/20)];
            if((under=='r'||under=='v'||under=='M')&&dist2(z->x,z->y,g.px,g.py)<65*65){z->alerted=true;z->alertTimer=3.5f;}
        }
        if (dist2(z->x,z->y,g.px,g.py) < sightRange*sightRange && lineOfSight(z->x,z->y,g.px,g.py)) {
            z->alerted=true; z->alertTimer=5.0f;
        }
        if (z->alerted) { z->alertTimer-=dt; if(z->alertTimer<=0) z->alerted=false; }
        if(rushWave(g.wave)){z->alerted=true;z->alertTimer=999;g.confuse=0;}
        if(z->prophet){
            z->alerted=true;z->alertTimer=999;
            if(joshCombatStep(z,dt,chase)){if(g.state!=ST_PLAY)return;continue;}
        }
        if(z->screamFx>0)z->screamFx-=dt;
        if((z->kind==Z_SCREAMER||(fusionFlags&FF_CALL))&&z->alerted&&g.confuse<=0&&chase>0){
            z->screamCd-=dt;
            if(z->screamCd<=0&&dist2(z->x,z->y,g.px,g.py)<170*170){
                z->screamCd=hybrid?hybrid->cooldown+2.5f:7.0f;z->screamFx=1.0f;audioPlaySfx(SFX_ZOMBIE_RUNNER);
                for(int k=0;k<MAX_ZOMBIES;k++)if(g.zombies[k].active&&dist2(z->x,z->y,g.zombies[k].x,g.zombies[k].y)<185*185){g.zombies[k].alerted=true;g.zombies[k].alertTimer=8;}
            }
        }
        if(hybrid&&chase>0)gzFusionRegen(z,dt);
        if(hybrid&&gzTitanStep(z,dt,chase)){
            if(g.state!=ST_PLAY)return;
            continue;
        }
        if(hybrid&&(fusionFlags&FF_REGEN)&&chase>0&&!z->alerted&&g.confuse<=0&&z->burn<=0&&z->hp<z->maxHp&&gzPoolAt(z->x,z->y)>=0)continue;
        if(currentMap==2&&chase>0&&g.confuse<=0&&!z->alerted&&gzAttract(z,chase,dt))continue;
        if (g.confuse > 0 || !z->alerted) {
            z->wt -= dt;
            if (z->wt <= 0) {
                z->wa = frand() * 2.0f * PI_F; z->wt = 0.8f + frand() * 1.8f;
                int sc,sr;
                if(currentMap==0&&hospitalStairLink((int)(z->x/20),(int)(z->y/20),&sc,&sr)&&frand()<.3f){
                    z->x=sc*20+10;z->y=sr*20+10;
                }
            }
            float ws = chase * (g.confuse > 0 ? 0.6f : 0.22f);
            float nx=z->x+cosf(z->wa)*ws*dt, ny=z->y+sinf(z->wa)*ws*dt;
            if(!mapBlockedBody(nx,z->y,7.0f)) z->x=nx;
            if(!mapBlockedBody(z->x,ny,7.0f)) z->y=ny;
            if(mapBlockedBody(z->x+cosf(z->wa)*8.0f,z->y+sinf(z->wa)*8.0f,7.0f))
                z->wa += (frand()<0.5f ? 1.35f : -1.35f);
        } else {
            float tx,ty;chaseTarget(z,&tx,&ty);
            float cx=tx-z->x,cy=ty-z->y;
            float cd = sqrtf(cx * cx + cy * cy);
            if (cd > 0.01f) {
                float zombieSpeed = chase * (z->boss ? 0.72f : 1.0f);
                if (z->kind == Z_RUNNER) zombieSpeed *= 1.75f;
                if (z->kind == Z_TANK) zombieSpeed *= 0.62f;
                if (z->kind == Z_SPITTER) zombieSpeed *= 0.78f;
                if(z->kind==Z_CRAWLER)zombieSpeed*=.62f;
                if(z->kind==Z_SCREAMER)zombieSpeed*=1.06f;
                if(z->kind==Z_ARMORED)zombieSpeed*=.72f;
                if(z->kind==Z_LEECH)zombieSpeed*=1.48f;
                if(z->kind==Z_HUSK)zombieSpeed*=.68f;
                if(hybrid)zombieSpeed*=hybrid->speed;
                if(z->prophet)zombieSpeed*=g.dungeon.phase==DUNGEON_FIGHT2?2.35f:1.5f;
                float step=zombieSpeed*dt;
                // Straight movement is the minimum-distance candidate;
                // only evaluate steering alternatives when a wall blocks it.
                float nx=z->x+cx*(step/cd),ny=z->y+cy*(step/cd);
                if(!mapBlockedBody(nx,ny,7.0f)){z->x=nx;z->y=ny;}
                else {
                    float desired=atan2f(cy,cx);
                    const float offsets[8]={.55f,-.55f,1.05f,-1.05f,1.57f,-1.57f,2.15f,-2.15f};
                    float bestScore=1.0e30f,bestX=z->x,bestY=z->y;
                    for(int k=0;k<8;k++){
                        float a=desired+offsets[k];
                        float x=z->x+cosf(a)*step,y=z->y+sinf(a)*step;
                        if(mapBlockedBody(x,y,7.0f))continue;
                        float score=dist2(x,y,tx,ty)+fabsf(offsets[k])*90.0f;
                        if(score<bestScore){bestScore=score;bestX=x;bestY=y;}
                    }
                    z->x=bestX;z->y=bestY;
                }
            }
        }

        float dx = g.px - z->x, dy = g.py - z->y;
        float d = sqrtf(dx * dx + dy * dy);
        z->groanCd -= dt;
        if (z->groanCd <= 0.0f && d < 112.0f) {
            int groan = z->boss ? SFX_ZOMBIE_BRUTE : (z->kind == Z_RUNNER||z->kind==Z_LEECH) ? SFX_ZOMBIE_RUNNER : (z->kind == Z_TANK||z->kind==Z_HUSK) ? SFX_ZOMBIE_TANK : z->kind == Z_SPITTER ? SFX_ZOMBIE_SPITTER : SFX_ZOMBIE_NORMAL;
            audioPlaySfx(groan);
            z->groanCd = 3.0f + frand() * 3.5f;
        } else if (z->groanCd <= 0.0f) z->groanCd = 0.5f;
        if (!z->prophet&&(z->kind==Z_SPITTER||z->cultRank==5||(fusionFlags&FF_SPIT))&&z->alerted&&chase>0&&g.confuse<=0&&d<125.0f&&d>38.0f&&lineOfSight(z->x,z->y,g.px,g.py)) {
            z->spitCd -= dt;
            bool custom=ordinarySpitter(z);
            if(custom)z->spitPose=spitterChargePose(z->spitCd);
            if (z->spitCd <= 0) {
                bool spawned=false;
                int count=(z->cultRank==5||(fusionFlags&FF_VOLLEY))?3:1;
                float angle=atan2f(dy,dx);
                for(int shot=0;shot<count;shot++){
                    float aim=angle+(shot-(count-1)*.5f)*.20f;
                    for(int k=0;k<MAX_BULLETS;k++)if(!g.bullets[k].active){
                        g.bullets[k]=(Bullet){.x=z->x,.y=z->y,.vx=cosf(aim)*155,.vy=sinf(aim)*155,.active=true,.hostile=true,.spitVisual=custom?SPITTER_ORB_LIFT_SECONDS:0};
                        spawned=true;break;
                    }
                }
                if(custom&&spawned){
                    z->spitFlash=SPITTER_RELEASE_SECONDS;
                    spitterEmit(&spitterEffects,z->x,z->y,dx/d,dy/d);
                    audioPlaySfx(SFX_SPORE_POP);
                }
                z->spitCd=z->cultRank==5?2.0f:hybrid?hybrid->cooldown:2.8f;
            }
        }
        if(hasShelter()&&safeBarricaded&&z->alerted&&dist2(z->x,z->y,safeCol()*20+10,safeRow()*20+10)<32*32&&chase>0){
            barricadeHp-=dt*(z->boss?28:z->kind==Z_TANK?15:7);
            if(barricadeHp<=0){safeBarricaded=false;pathDirty=true;notice(LOOT_BROKEN);}
        }
        if (g.invuln <= 0 && d < (z->boss ? 16.0f : (z->kind == Z_TANK||z->kind==Z_HUSK) ? 15.0f : 12.0f)&&lineOfSight(z->x,z->y,g.px,g.py)) {
            bool blocked = g.weapon == W_SHIELD && d > 0.01f &&
                           angDiff(atan2f(-dy, -dx), g.face) < 1.2f; // zombie is in front of the shield
            if (blocked) {
                float nx=z->x-dx/d*22.0f,ny=z->y-dy/d*22.0f;
                if(!mapBlockedBody(nx,ny,7)) {z->x=nx;z->y=ny;}
            } else if (g.shield) {
                g.shield = false;
                g.invuln = 1.0f;
            } else {
                loseLife();g.damageFlash=.6f;
                audioPlaySfx(SFX_HURT);
                g.combo = 0;
                g.invuln = 2.0f;
                if (g.lives <= 0) { endGame(); return; }
            }
        }
    }

    if(currentMap==2&&!stopped&&g.timer[PU_FREEZE]<=0)gzUpdateFusions(dt);
    // Auto-collect within reach; E / Up also collects from nearby.
    for(int i=0;i<MAX_PICKUPS;i++){
        Pickup *p=&g.pickups[i];if(!p->active)continue;
        if(!stopped)p->life-=dt;
        if(p->life<=0){p->active=false;continue;}
        if(pickupReachable(p,22)){collectPickup(p);if(g.state!=ST_PLAY)return;}
    }

    // Safehouse rest is limited to once per wave, and requires a clear room.
    if(hasShelter()&&safeBarricaded&&safeInterior((int)(g.px/20),(int)(g.py/20))&&g.safeRestWave!=g.wave){
        bool clear=true;for(int i=0;i<MAX_ZOMBIES;i++)if(g.zombies[i].active&&safeInterior((int)(g.zombies[i].x/20),(int)(g.zombies[i].y/20)))clear=false;
        if(clear&&!playerMoving&&g.fireCd<=0)g.safeRest+=dt;else g.safeRest=0;
        if(g.safeRest>=4){g.safeRest=0;g.safeRestWave=g.wave;if(g.lives<5)g.lives++;addAmmo(G_PISTOL,12);if(g.owned[G_SHOTGUN])addAmmo(G_SHOTGUN,3);if(g.owned[G_SMG])addAmmo(G_SMG,16);notice(LOOT_REST);}
    }
    // The wave-three police armory has a real door in the collision grid.
    if(currentMap<=2&&g.wave>=3&&!secretRoomOpen){secretRoomOpen=true;pathDirty=true;audioPlaySfx(SFX_LEVEL);}
    float armX=1010.0f,armY=110.0f;
    if (!routeIsTransit(currentMap) && secretRoomOpen && !g.secretClaimed && dist2(g.px,g.py,armX,armY) < 15.0f*15.0f) {
        g.secretClaimed=true; g.weapon=(Weapon)(1+rand()%W_SHIELD); g.weaponT=WEAPON_SECONDS*2.0f;
        g.score+=1500; audioPlaySfx(SFX_LEVEL);
    }

    // waves (spawning pauses while time is stopped)
    if (!stopped&&(currentMap!=DUNGEON_MAP||g.dungeon.phase==DUNGEON_DONE)) {
        int alive = 0;
        for (int i = 0; i < MAX_ZOMBIES; i++) if (g.zombies[i].active) alive++;
        if (g.toSpawn > 0) {
            g.spawnT -= dt;
            if (g.spawnT <= 0) {
                if(spawnZombie()){
                    g.toSpawn--;
                    float gap = 0.7f - g.wave * 0.03f;
                    g.spawnT = gap < 0.15f ? 0.15f : gap;
                }else g.spawnT=.15f; // retry blocked/full spawns without rescanning every frame
            }
        } else if (alive > 0 && alive <= 3 && !safeBarricaded) {
            // Last-infected safety net: never leave a wave behind impassable geometry.
            // Keep reachable zombies exactly where they are.
            refreshPaths(0);
            int pc=(int)(g.px/20),pr=(int)(g.py/20);
            if(pc>=0&&pc<mapCols()&&pr>=0&&pr<mapRows()&&pathDist[pr][pc]==0){
                for(int i=0;i<MAX_ZOMBIES;i++){
                    Zombie *z=&g.zombies[i];if(!z->active)continue;
                    int c=(int)(z->x/20),r=(int)(z->y/20);
                    if(c>=0&&c<mapCols()&&r>=0&&r<mapRows()&&pathDist[r][c]!=65535)continue;
                    // Prefer a reachable position out of sight and off camera.
                    float x=0,y=0;bool found=false;
                    for(int a=0;a<96&&!found;a++){
                        int nc=1+rand()%(mapCols()-2),nr=1+rand()%(mapRows()-2);
                        if(!validSpawnTile(nc,nr))continue;
                        float nx=nc*20+10,ny=nr*20+10;
                        if((nx<g.camX-20||nx>g.camX+TOP_W+20||ny<g.camY-20||ny>g.camY+TOP_H+20)&&!lineOfSight(g.px,g.py,nx,ny)){x=nx;y=ny;found=true;}
                    }
                    if(found||findSpawnPoint(&x,&y)){z->x=x;z->y=y;z->alerted=false;z->alertTimer=0;}
                }
            }
        } else if (alive == 0) {
            g.waveDelay -= dt;
            if (g.waveDelay <= 0) {
                if(g.wave>0){earnSkill(g.wave%5==0?2:1);rewardSelection=0;g.state=ST_WAVE_REWARD;audioPlaySfx(SFX_LEVEL);}
                else {setupWave(1);g.spawnT=0;}
            }
        }
    }
}

// ---------------------------------------------------------------- drawing
#include "render_layers.h"
#include "pixel_font.h"
static void drawText(const char *s, float x, float y, float scale, u32 color) {
#ifdef ZA_PC
    static const char *const hints[][2]={
        {"CIRCLE PAD: MOVE | ABXY: FIRE","WASD: MOVE | MOUSE: FIRE"},
        {"UP: SEARCH  DOWN: RELOAD","E: SEARCH  R: RELOAD"},
        {"LEFT: GUN  RIGHT: LIGHT  L/R: MELEE","Q: GUN  F: LIGHT  SPACE: MELEE"},
        {"D-PAD: SELECT / A: CONFIRM","ARROWS: SELECT / ENTER: CONFIRM"},
        {"START: RESUME","ESC: RESUME"},
        {"SELECT / A: TRY AGAIN","ENTER: TRY AGAIN"},
        {"UP: READ TERMINAL","E: READ TERMINAL"},{"UP: READ NOTE","E: READ NOTE"},{"UP: GO UPSTAIRS","E: GO UPSTAIRS"},{"UP: GO DOWNSTAIRS","E: GO DOWNSTAIRS"},
        {"UP: REMOVE BARRICADE","E: REMOVE BARRICADE"},{"UP: BARRICADE FROM INSIDE","E: BARRICADE FROM INSIDE"},{"UP: OPEN CONTAINER","E: OPEN CONTAINER"},
        {"A / B : RETURN","ENTER / ESC: RETURN"},
        {"L/R: MELEE   RIGHT: LIGHT","SPACE: MELEE   F: LIGHT"},
        {"LEFT: GUN   DOWN: RELOAD","Q: GUN   R: RELOAD"},
        {"A: CONTINUE","ENTER: CONTINUE"},
        {"A / B / START: CLOSE","ENTER / ESC: CLOSE"},
        {"B: BACK TO CONTEXT","ESC: BACK TO CONTEXT"},
        {"B: BACK TO MAIN MENU","ESC: BACK TO MAIN MENU"},
        {"UP / DOWN OR L / R: CHANGE TAB","UP / DOWN: CHANGE TAB"},
        {"X: FIRST","HOME: FIRST"},{"L: -10","PGUP: -10"},{"R: +10","PGDN: +10"},{"Y: LAST","END: LAST"},
        {"UP","E"},{"TAP: +2 LIFE","CLICK: +2 LIFE"},{"TAP: +1 LIFE","CLICK: +1 LIFE"},
    };
    for(unsigned i=0;i<sizeof hints/sizeof hints[0];i++)if(!strcmp(s,hints[i][0])){s=hints[i][1];break;}
#endif
    if(pixelFontReady){pixelText(s,x,y,scale,color);return;}
    C2D_Text t;
    C2D_TextParse(&t, textBuf, s);
    C2D_TextOptimize(&t);
    // World labels belong to the world plane, below darkness; HUD stays flat.
    float depth=fxWorld?.255f:.8f;
    C2D_DrawText(&t, C2D_WithColor, x+fxPlane(depth), y, depth, scale, scale, color);
}


// Official tex3ds texture, four lighting quadrants in one atlas (one texture bind).
#define ART_ATLAS_SIZE 512
static C3D_Tex artTexture, yardTexture;
static Tex3DS_SubTexture yardSub[4][16];
static bool yardArtReady=false;
static Tex3DS_SubTexture artSub[4][ART_COUNT];
static bool artReady = false;
static int lightA=1,lightB=1;
static float lightMix=0.0f,lightGlow=0.0f,sunShadow=0.0f;
static const float GLOW_AMOUNTS[4]={0.45f,0.0f,0.75f,1.0f};
static const float SUN_SHADOWS[4]={0.25f,0.7f,1.0f,0.0f};
static bool seasonOutdoorTile(int map,char tile);
static const char *weatherName(void){if(seasonActive==SEASON_CHRISTMAS&&!routeHasContamination(currentMap)){int c=(int)(g.px/20),r=(int)(g.py/20);if(c>=0&&r>=0&&c<mapCols()&&r<mapRows()&&seasonOutdoorTile(currentMap,MAPS[currentMap][r][c]))return "SNOW";}if(currentMap==1)return g.weatherClock>=84&&g.weatherClock<122?"HAZE":"CLEAR";if(routeHasContamination(currentMap))return "FALLOUT";if(currentMap==3||currentMap==DUNGEON_MAP)return "CANDLELIGHT";if(currentMap!=0)return "CLEAR";float t=g.weatherClock;return t<34||t>=130?"CLEAR":t<70?"RAIN":t<102?"STORM":"FOG";}
static bool powerOut(void){return (currentMap==0&&g.weatherClock>=82&&g.weatherClock<96)||(currentMap==1&&g.weatherClock>=66&&g.weatherClock<80)||(currentMap==2&&g.weatherClock>=46&&g.weatherClock<68);}
static const char *districtName(void){
    int c=(int)(g.px/20),r=(int)(g.py/20);
    if(currentMap==1){
        if(safeInterior(c,r))return "FOREMAN'S OFFICE";
        if(r<=13&&c<=20)return "RECEIVING WAREHOUSE";
        if(r<=13&&c>=34)return "DISPATCH DEPOT";
        if(r>=25&&c<=21)return "FABRICATION";
        if(r>=25&&c>=31&&c<=41)return "MAINTENANCE GARAGE";
        if(c>=24&&c<=30)return "FREIGHT AVENUE";
        return "CONTAINER YARD";
    }
    if(currentMap==2){
        if(c<=21&&r<=14)return "CONTAINMENT HALL";
        if(c>=34&&r<=14)return c>=46&&r<=7?"DIVINE ARCHIVE":"RESEARCH / CONTROL";
        if(c<=21&&r>=23)return "DECONTAMINATION";
        if(c>=34&&r>=23)return "SERVICE DEPOT";
        return "GROUND ZERO";
    }
    if(currentMap==DUNGEON_MAP)return r<12?"THRONE HALL":r<23?"RITUAL CHAMBER":"DUNGEON PASSAGE";
    if(currentMap==3){if(r>=30)return "HOLLOW COURTYARD";if(c<9)return "WEST CLOISTER";if(c>46)return "EAST CLOISTER";if(r<12)return "TWIN ALTAR";return "CATHEDRAL NAVE";}
    if(currentMap!=0)return LEVEL_NAMES[currentMap];
    if(playerUpper())return townUpperRoom(c,r)==0?"HOSPITAL - FLOOR 2":"RESIDENTIAL - FLOOR 2";
    if(hospitalInside(c,r))return "HOSPITAL - FLOOR 1";
    if(c>=55)return "HOSPITAL DISTRICT";
    if(safeInterior(c,r))return "SAFEHOUSE";
    if(r<15&&c>=32)return "POLICE DISTRICT";
    if(r>=22&&c>=44)return "GAS STATION";
    if(r>=22&&c>=32)return "MARKET DISTRICT";
    if(r<15&&c<24)return "NORTH RESIDENTIAL";
    if(r>=22&&c<24)return "SOUTH RESIDENTIAL";
    return "MAIN STREET";
}
static void prepareLight(void) {
    float t=g.lightClock, blend=0.0f;
    if(lightingMode!=LIGHT_CYCLE) {
        lightA=lightB=lightingMode==LIGHT_DAY?1:lightingMode==LIGHT_NORMAL?0:lightingMode==LIGHT_DUSK?2:3;
    } else if(t<40) lightA=lightB=1;
    else if(t<52) {lightA=1;lightB=2;blend=(t-40)/12.0f;}
    else if(t<70) lightA=lightB=2;
    else if(t<82) {lightA=2;lightB=3;blend=(t-70)/12.0f;}
    else if(t<128) lightA=lightB=3;
    else if(t<140) {lightA=3;lightB=0;blend=(t-128)/12.0f;}
    else if(t<150) lightA=lightB=0;
    else {lightA=0;lightB=1;blend=(t-150)/10.0f;}
    lightMix=blend*blend*(3.0f-2.0f*blend);
    lightGlow=GLOW_AMOUNTS[lightA]*(1-lightMix)+GLOW_AMOUNTS[lightB]*lightMix;
    sunShadow=SUN_SHADOWS[lightA]*(1-lightMix)+SUN_SHADOWS[lightB]*lightMix;
    if(powerOut())lightGlow*=.08f;
    fxNightAmount=(lightA==3?1-lightMix:0)+(lightB==3?lightMix:0);
    if(powerOut()&&fxNightAmount>.05f)fxNightAmount=fmaxf(fxNightAmount,.90f);
}
#include "render_lighting.h"
#include "render_atmosphere.h"
static bool initArt(void) {
    Tex3DS_Texture sheet=Tex3DS_TextureImport(artTextureData,sizeof(artTextureData),
                                              &artTexture,NULL,false);
    if (!sheet) return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if (!whole || whole->width!=ART_ATLAS_SIZE || whole->height!=ART_ATLAS_SIZE) {
        Tex3DS_TextureFree(sheet);
        C3D_TexDelete(&artTexture);
        return false;
    }
    const float du=whole->right-whole->left, dv=whole->bottom-whole->top;
    for(int grade=0;grade<4;grade++) for(int id=0;id<ART_COUNT;id++) {
        float ox=(float)((grade%2)*8+id%8)/16.0f;
        float oy=(float)((grade/2)*8+id/8)/16.0f;
        artSub[grade][id]=(Tex3DS_SubTexture){
            .width=32,.height=32,
            .left=whole->left+du*ox,.right=whole->left+du*(ox+0.0625f),
            .top=whole->top+dv*oy,.bottom=whole->top+dv*(oy+0.0625f)
        };
    }
    Tex3DS_TextureFree(sheet);
    C3D_TexSetFilter(&artTexture, GPU_NEAREST, GPU_NEAREST);
    C3D_TexSetWrap(&artTexture, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
    return true;
}
static bool initYardArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(yardTextureData,sizeof(yardTextureData),&yardTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=256||whole->height!=256){Tex3DS_TextureFree(sheet);C3D_TexDelete(&yardTexture);return false;}
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int grade=0;grade<4;grade++)for(int i=0;i<16;i++){
        float ox=(float)((grade%2)*4+i%4)/8.0f,oy=(float)((grade/2)*4+i/4)/8.0f;
        yardSub[grade][i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*ox,.right=whole->left+du*(ox+.125f),.top=whole->top+dv*oy,.bottom=whole->top+dv*(oy+.125f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&yardTexture,GPU_NEAREST,GPU_NEAREST);C3D_TexSetWrap(&yardTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
#include "easter_world_render.h"
#include "weapon_render.h"
static void yardGradeDraw(int grade,int id,float x,float y,const C2D_ImageTint *tint,float depth){
    C2D_Image im={.tex=&yardTexture,.subtex=&yardSub[fxGrade(grade)][id]};
    C2D_DrawImageAt(im,x,y,depth,tint,20.0f/32.0f,20.0f/32.0f);
}
static void yardDraw(int id,float x,float y){
    if(fxGrade(lightA)==fxGrade(lightB)||lightMix<.01f){yardGradeDraw(lightA,id,x,y,NULL,.10f);return;}
    if(lightMix>.99f){yardGradeDraw(lightB,id,x,y,NULL,.10f);return;}
    C2D_ImageTint tint;C2D_AlphaImageTint(&tint,lightMix);
    yardGradeDraw(lightA,id,x,y,NULL,.10f);yardGradeDraw(lightB,id,x,y,&tint,.1002f);
}
static int yardTile(int row,int col,char t){
    switch(t){
    case '#':return 5;case 'W':return 6;case 'q':return 2;case 'r':return 3;case 'v':return 4;
    case 'j':return ((row*19+col*7)%23==0)?15:1;case 'V':return 2;
    case 'R':return 1;case 'D':return 7;case 'M':return 14;
    case 'A':return secretRoomOpen?7:13;case 'E':return safeBarricaded?13:7;
    case 'U':return 8;case 'J':return 9;case 'K':return 10;case 'H':return 11;case 'L':return 12;case 'F':return 13;
    case 'C':case 'B':case 'S':return -1;
    default:return 0;
    }
}
static inline void artGradeDraw(int grade,int id,float x,float y,float z,float w,float h,const C2D_ImageTint *tint) {
    C2D_Image image={.tex=&artTexture,.subtex=&artSub[fxGrade(grade)][id]};
    C2D_DrawImageAt(image,x,y,z,tint,w/32.0f,h/32.0f);
}
static inline void artDraw(int id,float x,float y,float z,float w,float h,const C2D_ImageTint *tint) {
    // Preserve the existing glow texture and status-effect colors.
    if(id==ART_GLOW) {artGradeDraw(0,id,x,y,z,w,h,tint);return;}
    if(tint) {artGradeDraw(lightMix<0.5f?lightA:lightB,id,x,y,z,w,h,tint);return;}
    if(fxGrade(lightA)==fxGrade(lightB)||lightMix<0.01f) {artGradeDraw(lightA,id,x,y,z,w,h,NULL);return;}
    if(lightMix>0.99f) {artGradeDraw(lightB,id,x,y,z,w,h,NULL);return;}
    // During dawn/dusk both UVs come from the SAME GPU texture.
    C2D_ImageTint transition;
    C2D_AlphaImageTint(&transition,lightMix);
    artGradeDraw(lightA,id,x,y,z,w,h,NULL);
    artGradeDraw(lightB,id,x,y,z+0.0002f,w,h,&transition);
}
static void environmentGlow(float x,float y,float w,float h) {
    if(lightGlow<0.01f||x+w<g.camX-4||x>g.camX+TOP_W+4||y+h<g.camY-4||y>g.camY+TOP_H+4) return;
    fxLightSourceBloom(x+w*.5f,y+h*.5f,w);
    C2D_ImageTint tint;
    C2D_AlphaImageTint(&tint,lightGlow);
    artDraw(ART_GLOW,x,y,0.16f,w,h,&tint);
    // The balanced bloom already adds a soft centre; omit the redundant glow layer.
}
static inline bool onScreen(float x,float y,float margin) {
    return x>=g.camX-margin && x<=g.camX+TOP_W+margin &&
           y>=g.camY-margin && y<=g.camY+TOP_H+margin;
}
#include "divine_render.h"
#include "cathedral_render.h"
#include "sprite_extra_render.h"
#include "dungeon_render.h"

/* Brief abstract red/gold pixels and a fading defeat halo; floor marks use a separate bounded pool.
 * Use the same bounded geometry on both stereo eyes and never draw hidden enemies. */
static void drawKetchupFloor(void){
    if(!combatEffectsEnabled)return;
    for(unsigned i=0;i<KETCHUP_STAINS+KETCHUP_BOSS;i++){
        KetchupStain *s=i<KETCHUP_STAINS?&ketchupFX.stains[i]:&ketchupFX.boss[i-KETCHUP_STAINS];
        if(s->life<=0||!onScreen(s->x,s->y,12)||!fxActorVisible(s->x,s->y))continue;
        int a=(int)(155*ketchupAlpha(s));float r=s->size*.5f;
        C2D_DrawRectSolid(s->x-r,s->y-r*.5f,.23f,2*r,r,C2D_Color32(154,48,64,a));
        if(s->size>3)C2D_DrawRectSolid(s->x-r*.65f,s->y-r,.231f,1.4f*r,2*r,C2D_Color32(181,61,69,a));
        if(s->permanent)C2D_DrawRectSolid(s->x+2,s->y-2,.24f,3,3,C2D_Color32(202,141,226,220));
    }
    for(unsigned i=0;i<KETCHUP_PARTICLES;i++){
        KetchupPixel *p=&ketchupFX.pixels[i];if(!p->active||!onScreen(p->x,p->y,10)||!fxActorVisible(p->x,p->y))continue;
        C2D_DrawRectSolid(p->x,p->y-p->z,.46f,2,2,C2D_Color32(217,77,79,230));
    }
}
static void drawCombatBursts(void){
    if(!combatEffectsEnabled)return;
    for(unsigned i=0;i<COMBAT_BURST_CAP;i++){
        CombatBurst *b=&combatEffects.bursts[i];
        if(b->life<=0||!onScreen(b->x,b->y,24)||!fxActorVisible(b->x,b->y))continue;
        float t=clampf(b->life/combatDuration(b->defeat),0,1),p=1-t;
        u32 red=C2D_Color32(194,56,77,(int)(210*t));
        u32 gold=C2D_Color32(249,204,132,(int)(200*t));
        float d=4+p*(b->defeat?13:7),size=b->defeat?2.5f:2;
        C2D_DrawRectSolid(b->x-d,b->y-4-p*4,.46f,size,size,red);
        C2D_DrawRectSolid(b->x+d,b->y+2+p*3,.46f,size,size,red);
        C2D_DrawRectSolid(b->x+2,b->y-d,.46f,size,size,gold);
        C2D_DrawRectSolid(b->x-3,b->y+d,.46f,size,size,red);
        if(b->defeat){
            float r=5+12*p;
            C2D_DrawCircleSolid(b->x,b->y,.34f,r,C2D_Color32(164,110,100,(int)(40*t)));
            C2D_DrawRectSolid(b->x-r*.45f,b->y-1,.46f,r*.9f,2,gold);
        }
    }
}

static void drawSporeBursts(void){
    for(unsigned i=0;i<SPORE_BURST_CAP;i++){
        const SporeBurst *b=&spitterEffects.burst[i];
        if(b->life<=0||!onScreen(b->x,b->y,35)||!fxActorVisible(b->x,b->y))continue;
        for(int k=0;k<SPORE_PARTICLES;k++){
            SporeParticle p=spitterParticle(b,k);
            u32 c=C2D_Color32(115+k*20,226,82+k*9,(int)(220*p.alpha));
            C2D_DrawRectSolid(p.x,p.y,.46f,p.size,p.size,c);
        }
    }
}

#include "ground_zero_render.h"
#include "hospital_render.h"
#include "fusion_render.h"
#include "dirt_road_render.h"
#include "forest_render.h"
#include "route_render.h"
static int artTile(int row,int col,char t) {
    unsigned hash=(unsigned)(row*73+col*151+row*col*11+currentMap*19);
    int house=((row>=14?2:0)+(col>=24?1:0))%3;
    if(currentMap==HIGHWAY_MAP){
        if(t=='='||t=='V')return ART_ROAD0;
        if(t=='#'||t=='H'||t=='F')return ART_BARRICADE;
    }
    switch(t) {
    case 'k':case 'q':case 'r':case 'v':return ART_ROAD0;case 'j':case 'M':return ART_FLOOR1;
    case 'U':case 'J':case 'K':case 'H':case 'L':return ART_BARRICADE;
    case '#': return ART_WALL0+house;
    case 'W': return ART_WINDOW0+house;
    case 's': return ART_SIDE0+(hash%2);
    case '=':
        if ((row==5||row==10||row==17)&&col%2==0) return ART_ROAD1;
        if ((col==8||col==19||col==30)&&row%2==0) return ART_ROAD2;
        return hash%8==0?ART_ROAD3:ART_ROAD0;
    case 'p':return ART_FLOOR0+house;
    case 'h':case 'u':case 'w':return ART_FLOOR1;
    case 'b':case 'f':return ART_BED;case 'd':return ART_SHELF;
    case 'i':
        if (hash%17==0) return ART_FLOORBLOOD;
        if (house!=1 && hash%13==0) return ART_RUG;
        return ART_FLOOR0+house;
    case 'C': return g.openedCrates[row][col]?ART_CRATEOPEN:ART_CRATE;
    case 'D': return ART_FLOOR0+house;
    case 'N':case 'O':return ART_BARRICADE;
    case 'n':case 'l':case 'Y':return ART_FLOOR1;
    case 'A': return secretRoomOpen?ART_FLOOR1:ART_BARRICADE;
    case 'E': return safeBarricaded?ART_BARRICADE:ART_FLOOR0;
    case 'R': return hash%11==0?ART_RUG:ART_FLOOR0;
    case 'B': return ART_BED;
    case 'S': return ART_SHELF;
    case 'P': return ART_PUMP;
    case 'T': return ART_TREE;
    case 'F': return ART_BARRICADE;
    case 'V': return ART_ROAD0;
    default: return hash%23==0?ART_GRASS3:hash%13==0?ART_GRASS2:ART_GRASS0+(hash%2);
    }
}
static void drawArtTiles(int minCol,int maxCol,int minRow,int maxRow) {
    // The road wreck is exactly the pre-existing 4x2 blocked rectangle.
    for(int row=minRow;row<maxRow;row++) for(int col=minCol;col<maxCol;col++) {
        char t=MAPS[currentMap][row][col];
        if(t==EXIT_TILE){drawGateTile(col,row);continue;}
        if(currentMap==0&&t=='~'){C2D_DrawRectSolid(col*20,row*20,.10f,20,20,C2D_Color32(12,17,24,255));continue;}
        // Keep contiguous architecture coplanar; raise isolated props only.
        // This preserves stereo depth without redrawing a base under every pew/wall.
        if(fxEye!=0&&fxRaisedProp(t)&&mapTileBlocked(col,row)){
            C2D_DrawRectSolid(col*20,row*20,.099f,20,20,C2D_Color32(32,37,42,255));
            fxRaisedTile=true;
        }
        if(currentMap==DUNGEON_MAP){dunTile(col,row,t);fxRaisedTile=false;continue;}
        if(currentMap==3&&t=='t'){dunStairs(col*20.f,row*20.f,.11f,true);fxRaisedTile=false;continue;}
        int ci=currentMap==3&&catArtReady?catTile(t):-1;
        int gi=currentMap==2&&gzArtReady?gzTile(t):-1;
        int yi=currentMap==1&&yardArtReady?yardTile(row,col,t):-1;
        int hi=currentMap==0&&hospitalArtReady?hospitalTile(col,row,t):-1;
        if(currentMap==FOREST_MAP){
            drawForestTile(col,row,t);
            if(t=='T'||t=='#'||t=='C')artDraw(t=='C'?artTile(row,col,t):ART_TREE,col*20,row*20,.12f,20,20,NULL);
        }
        else if(currentMap==DIRT_ROAD_MAP&&(t==DIRT_TILE||t=='n'))drawDirtTile(col,row,t);
        else if(hi>=0)hospitalDraw(hi,col*20,row*20,.10f);
        else if(ci>=0)catDraw(ci,col*20,row*20,.10f,20,NULL);
        else if(gi>=0)gzDraw(gi,col*20,row*20,.10f,20,NULL);
        else if(yi>=0)yardDraw(yi,col*20,row*20);
        else artDraw(artTile(row,col,t),col*TILE_SIZE,row*TILE_SIZE,0.10f,20,20,NULL);
        if(t=='C'&&g.openedCrates[row][col])artDraw(ART_CRATEOPEN,col*20,row*20,.16f,20,20,NULL);
        if(currentMap==HIGHWAY_MAP)drawHighwayMark(col,row,t);
        if(currentMap==1&&(t=='U'||t=='J'||t=='K')){
            // Continuous cargo-container edge caps; every panel is a solid tile.
            float x=col*20,y=row*20;u32 rim=C2D_Color32(52,52,48,215);
            if(col==0||MAPS[1][row][col-1]!=t)C2D_DrawRectSolid(x,y,.13f,2,20,rim);
            if(col==mapCols()-1||MAPS[1][row][col+1]!=t)C2D_DrawRectSolid(x+18,y,.13f,2,20,rim);
            if(row==0||MAPS[1][row-1][col]!=t)C2D_DrawRectSolid(x,y,.13f,20,1,rim);
            if(row==mapRows()-1||MAPS[1][row+1][col]!=t)C2D_DrawRectSolid(x,y+18,.13f,20,2,rim);
        }
        if(currentMap==0&&t=='p')drawOutskirtsPaper(col*20,row*20);
        if(currentMap==0&&!hospitalArtReady&&(t=='u'||t=='w')){C2D_DrawRectSolid(col*20+2,row*20+2,.22f,16,16,C2D_Color32(67,116,122,255));for(int k=0;k<4;k++)C2D_DrawRectSolid(col*20+4,row*20+4+k*3,.23f,12,1,C2D_Color32(235,214,159,255));}
        if((currentMap==0||(currentMap==1&&!yardArtReady))&&(t=='D'||(t=='E'&&!safeBarricaded)||(t=='A'&&secretRoomOpen))){
            // A flat bright threshold, not a crate-shaped door sprite. Open tiles
            // are visibly empty and use the exact walkable collision geometry.
            float x=col*20.0f,y=row*20.0f;
            bool vertical=(col==33&&(row==6||row==7))||(col==53&&(row==9||row==10));
            u32 sill=C2D_Color32(221,182,112,185);
            if(vertical)C2D_DrawRectSolid(x+9,y,.13f,2,20,sill);
            else C2D_DrawRectSolid(x,y+9,.13f,20,2,sill);
        }
        fxRaisedTile=false;
    }
    const int wrecks[3][3]={{33,17,0},{18,17,0},{16,17,1}};
    for(int i=0;i<3;i++){if(routeIsTransit(currentMap)||currentMap==3||currentMap==DUNGEON_MAP||currentMap==1||(currentMap==0)!=(wrecks[i][2]==0))continue;float x=wrecks[i][0]*20,y=wrecks[i][1]*20;
        if(onScreen(x+40,y+20,58)){artDraw(ART_CARL,x,y,.18f,40,40,NULL);artDraw(ART_CARR,x+40,y,.18f,40,40,NULL);}
    }
    if(currentMap==HIGHWAY_MAP)for(unsigned i=0;i<HIGHWAY_WRECK_COUNT;i++){
        float x=highwayWrecks[i][0]*20.f,y=highwayWrecks[i][1]*20.f;
        if(onScreen(x+40,y+20,58)){artDraw(ART_CARL,x,y,.18f,40,40,NULL);artDraw(ART_CARR,x+40,y,.18f,40,40,NULL);}
    }
    if(currentMap==1&&onScreen(580,220,58)){
        artDraw(ART_CARL,540,200,.18f,40,40,NULL);artDraw(ART_CARR,580,200,.18f,40,40,NULL);
    }
    if(currentMap==2)gzDrawCore();if(currentMap==3)catDrawAltar();if(currentMap==DUNGEON_MAP)dunWorldProps();
    // Sunlight and long dusk shadows fall only across WALKABLE tiles.
    if(!enhancedGraphics&&sunShadow>0.02f) {
        float length=3.0f+5.0f*sunShadow;
        u32 color=C2D_Color32(25,24,48,(int)(65*sunShadow));
        for(int row=minRow;row<maxRow;row++) for(int col=minCol;col<maxCol;col++) {
            char tile=MAPS[currentMap][row][col];
            if(tile!='#'&&tile!='W') continue;
            float x=col*20.0f,y=row*20.0f;
            if(col+1<mapCols() && !mapTileBlocked(col+1,row)) C2D_DrawRectSolid(x+20,y+2,0.14f,length,18,color);
            if(row+1<mapRows() && !mapTileBlocked(col,row+1)) C2D_DrawRectSolid(x+2,y+20,0.14f,18,length,color);
        }
    }
    fxGroundShadows(minCol,maxCol,minRow,maxRow);
    fxWetGround(minCol,maxCol,minRow,maxRow);
    // Pools of amber light blend across adjacent tiles, after drawing the ground.
    int r0=minRow>2?minRow-2:0, c0=minCol>2?minCol-2:0;
    int r1=maxRow+2<mapRows()?maxRow+2:mapRows(), c1=maxCol+2<mapCols()?maxCol+2:mapCols();
    for(int row=r0;row<r1;row++) for(int col=c0;col<c1;col++) {
        if(MAPS[currentMap][row][col]=='W'||(currentMap==3&&MAPS[currentMap][row][col]=='H')) {
            environmentGlow(col*20-22,row*20-18,64,64);
        }
    }
    // Street lighting sits on existing solid boundary blocks, not in walk lanes.
    const int reactorLamps[8][2]={{2,4},{21,12},{34,3},{53,6},{2,25},{21,32},{34,24},{53,31}};
    const int townLamps[8][2]={{2,8},{23,8},{33,12},{53,12},{3,24},{13,24},{33,24},{53,25}};
    const int yardLamps[8][2]={{2,13},{20,13},{34,12},{53,12},{2,25},{21,25},{31,25},{53,25}};
    int lampsN=8;
    for(int i=0;i<lampsN;i++) {
        if(currentMap==3||currentMap==DUNGEON_MAP||routeIsTransit(currentMap))continue;
        int col=currentMap==0?townLamps[i][0]:currentMap==1?yardLamps[i][0]:reactorLamps[i][0];
        int row=currentMap==0?townLamps[i][1]:currentMap==1?yardLamps[i][1]:reactorLamps[i][1];
        if(MAPS[currentMap][row][col]!='#'||!onScreen(col*20+10,row*20+10,45)) continue;
        if(currentMap!=1||i%3!=1||fmodf(g.runTime+i*.73f,4.3f)>.46f)environmentGlow(col*20-30,row*20-30,80,80);
        artDraw(ART_LAMP,col*20,row*20-5,0.19f,20,25,NULL);
    }
}
static int zombieArt(int kind,bool boss){
    if(boss)return ART_BOSS0;
    switch(kind){
    case Z_RUNNER:return ART_RUNNER0;case Z_TANK:return ART_TANK0;case Z_SPITTER:return ART_SPITTER0;
    case Z_CRAWLER:return ART_CRAWLER;case Z_SCREAMER:return ART_SCREAMER;case Z_ARMORED:return ART_ARMORED;
    case Z_LEECH:return ART_RUNNER0;case Z_HUSK:return ART_TANK0;
    case Z_CONFLUX:return ART_ARMORED;case Z_TITAN:return ART_BOSS0;
    default:return ART_NORMAL0;}
}
static void drawWorldLabels(void){
    if(currentMap==2){gzDrawLabels();return;}if(currentMap==3||currentMap==DUNGEON_MAP||routeIsTransit(currentMap))return; // Cathedral sections remain in the HUD, not on the ground.
    if(currentMap==1){
        const struct{int x,y;const char *label;int width;} signs[]={
            {3,2,"RECEIVING / 01",109},{35,2,"DISPATCH / 02",107},{3,33,"FABRICATION",100},
            {31,33,"MAINTENANCE",106},{45,33,"FOREMAN",91},{48,7,"LOCKUP",65}};
        for(int i=0;i<6;i++){
            if(i==5&&secretRoomOpen)continue;
            float x=signs[i].x*20,y=signs[i].y*20+2;
            if(!onScreen(x+signs[i].width/2,y+8,60))continue;
            C2D_DrawRectSolid(x,y,.21f,signs[i].width,15,C2D_Color32(36,48,52,240));
            C2D_DrawRectSolid(x,y,.22f,signs[i].width,2,C2D_Color32(200,165,83,255));
            drawText(signs[i].label,x+4,y+2,.40f,C2D_Color32(237,216,168,255));
        }
        if(secretRoomOpen&&!g.secretClaimed&&onScreen(1010,110,20)){
            if(artReady)artDraw(ART_CRATE,1000,100,.3f,20,20,NULL);
            else C2D_DrawRectSolid(1001,101,.3f,18,18,C2D_Color32(218,168,65,255));
        }
        return;
    }
    const struct{int x,y;const char *label;int size;} signs[]={
        {35,2,"POLICE",64},{4,33,"SAFEHOUSE",91},{34,33,"MARKET",68},{46,33,"FUEL",60},{58,3,"GENERAL HOSPITAL",136}};
    for(int i=0;i<5;i++){
        float x=signs[i].x*20,y=signs[i].y*20+2;
        if(!onScreen(x+signs[i].size/2.0f,y+8,60))continue;
        C2D_DrawRectSolid(x,y,.23f,signs[i].size,15,C2D_Color32(29,36,42,240));
        C2D_DrawRectSolid(x,y,.24f,signs[i].size,2,C2D_Color32(185,137,82,255));
        drawText(signs[i].label,x+4,y+2,.43f,C2D_Color32(242,219,170,255));
    }
    if(secretRoomOpen&&!g.secretClaimed&&onScreen(1010,110,20)){
        if(artReady)artDraw(ART_CRATE,1000,100,.3f,20,20,NULL);
        else C2D_DrawRectSolid(1001,101,.3f,18,18,C2D_Color32(218,168,65,255));
    }
}
static void drawWeather(void){
    if(currentMap==3||currentMap==DUNGEON_MAP){C2D_DrawRectSolid(0,0,.62f,400,240,C2D_Color32(63,38,87,12));return;}
    if(routeHasContamination(currentMap)){
        if(enhancedGraphics)for(int i=0;i<5;i++){
            float x=fmodf(i*137.0f+g.runTime*6,570)-85+fxEye*.55f;
            float y=18+fmodf(i*61.0f,211);
            fxRadial(x,y,86,30,.61f,127,158,123,26);
        }
        C2D_DrawRectSolid(0,0,.62f,400,240,C2D_Color32(53,75,61,17));
        return;
    }
    if(currentMap==1){
        if(g.weatherClock>=84&&g.weatherClock<122){
            char tile=MAPS[1][(int)(g.py/20)][(int)(g.px/20)];
            if(tile!='j'&&tile!='R'&&tile!='M'){
                if(!enhancedGraphics)for(int i=0;i<5;i++){float x=fmodf(i*173.0f+g.runTime*18,530)-60,y=24+fmodf(i*49.0f,211);
                    C2D_DrawCircleSolid(x+fxEye*.55f,y,.61f,31,C2D_Color32(163,179,174,12));}
                C2D_DrawRectSolid(0,0,.62f,400,240,C2D_Color32(106,132,128,12));
            }
        }
        return;
    }
    if(currentMap!=0)return;
    float t=g.weatherClock;
    bool indoors=false;int col=(int)(g.px/20),row=(int)(g.py/20);
    if(row>=0&&row<mapRows()&&col>=0&&col<mapCols()){
        char tile=MAPS[0][row][col];indoors=tile=='i'||tile=='R'||hospitalInside(col,row);
    }
    if(t>=34&&t<102&&!indoors&&!(seasonActive==SEASON_CHRISTMAS&&col>=0&&row>=0&&col<mapCols()&&row<mapRows()&&seasonOutdoorTile(currentMap,MAPS[currentMap][row][col]))){
        bool storm=t>=70;
        int n=storm?52:28;if(fxEye!=0)n=(n+1)/2;
        for(int i=0;i<n;i++){float x=fmodf(i*93.71f+g.runTime*41,414)-7,y=fmodf(i*57.39f+g.runTime*(storm?185:130),258)-9;
            u32 a=C2D_Color32(143,189,215,storm?90:65),b=C2D_Color32(179,219,239,20);
            C2D_DrawLine(x+fxEye*2.4f,y,a,x-4+fxEye*2.4f,y+10,b,1.0f,.61f);
        }
        // One soft lightning pulse every 13 seconds, not a rapid strobe.
        if(storm){float pulse=fmodf(t-70,13.0f);if(pulse<.20f)C2D_DrawRectSolid(0,0,.63f,400,240,C2D_Color32(215,225,255,(int)(44*(1-pulse/.20f))));}
    }
    if(t>=102&&t<130&&!indoors){
        if(!enhancedGraphics)for(int i=0;i<7;i++){float x=fmodf(i*137.0f+g.runTime*10,510)-65,y=20+fmodf(i*53.0f,210);
            C2D_DrawCircleSolid(x+fxEye*.55f,y,.61f,43,C2D_Color32(164,186,202,17));}
        C2D_DrawRectSolid(0,0,.62f,400,240,C2D_Color32(118,150,168,18));
    }
}
#include "seasonal_render.h"
static int artFrame(float stride) {
    return stride>0.30f?1:stride<-0.30f?2:0;
}
static void drawArtActor(int id,float x,float y,float z,float size,const C2D_ImageTint *tint) {
    artDraw(id,x-size*0.5f,y-size*0.5f-2.0f,z,size,size,tint);
}

// ---------------------------------------------------------------- fallback pixel-art renderer
// Tiny hand-authored pixel sprites keep the visual style crisp and inexpensive
// on both Old and New 3DS. Each character is one square pixel.
static const char *PLAYER_PIXELS[12] = {
    "....DDDD....", "...DCCCCD...", "..DCCWWCCD..", "..DCCVVCCD..",
    "..DBBBBBBD..", ".DBBBBBBBBD.", ".DBBKKBBBKD.", ".DBBKKBBBKD.",
    "..DBBBBBBD..", "...DK..KD...", "...DK..KD...", "....DDDD...."
};
static const char *ZOMBIE_PIXELS[12] = {
    "....DDDD....", "...DGGGGD...", "..DGRGGGRD..", "..DGGOGGGD..",
    "..DRGGSGGD..", "..DGGGRGGD..", ".DBGGOGGGBD.", ".DBBGGGBBBD.",
    "..DDBRBDDD..", "...DK..KD...", "...DK..KD...", "....DDDD...."
};
static void drawPixelSprite(float cx, float cy, float z, float scale,
                            const char **pixels, int height, int palette) {
    int width = 12;
    float left = cx - (width * scale) * 0.5f;
    float top = cy - (height * scale) * 0.5f;
    for (int py = 0; py < height; py++) {
        for (int px = 0; px < width; px++) {
            char p = pixels[py][px];
            if (p == '.') continue;
            u32 color = C2D_Color32(0,0,0,0);
            switch (p) {
                case 'D': color = C2D_Color32(22, 29, 31, 255); break;
                case 'K': color = C2D_Color32(39, 43, 48, 255); break;
                case 'B': color = palette == 1 ? C2D_Color32(83, 57, 48, 255) :
                                  palette == 2 ? C2D_Color32(67, 49, 43, 255) :
                                  C2D_Color32(43, 76, 91, 255); break;
                case 'C': color = C2D_Color32(126, 91, 62, 255); break;
                case 'W': color = C2D_Color32(255, 197, 116, 255); break;
                case 'V': color = C2D_Color32(255, 220, 147, 255); break;
                case 'S': color = C2D_Color32(211, 180, 145, 255); break;
                case 'G':
                    color = palette == 1 ? C2D_Color32(116, 91, 66, 255) :
                            palette == 2 ? C2D_Color32(116, 163, 76, 255) :
                            C2D_Color32(77, 151, 89, 255); break;
                case 'R': color = C2D_Color32(150, 34, 39, 255); break;
                case 'O': color = C2D_Color32(35, 22, 22, 255); break;
            }
            C2D_DrawRectSolid(left + px * scale, top + py * scale, z,
                              scale, scale, color);
        }
    }
}
static void drawPixelCrate(float x, float y) {
    C2D_DrawRectSolid(x+1,y+2,0.18f,18,17,C2D_Color32(42,29,24,255));
    C2D_DrawRectSolid(x+2,y+1,0.19f,16,16,C2D_Color32(119,79,47,255));
    C2D_DrawRectSolid(x+4,y+3,0.20f,12,3,C2D_Color32(177,126,72,255));
    C2D_DrawRectSolid(x+4,y+14,0.20f,12,2,C2D_Color32(75,48,32,255));
    C2D_DrawLine(x+3,y+3,C2D_Color32(65,42,29,255),x+17,y+17,C2D_Color32(65,42,29,255),1.4f,0.21f);
    C2D_DrawLine(x+17,y+3,C2D_Color32(65,42,29,255),x+3,y+17,C2D_Color32(65,42,29,255),1.4f,0.21f);
    C2D_DrawRectSolid(x+2,y+2,0.22f,2,2,C2D_Color32(211,168,105,255));
    C2D_DrawRectSolid(x+16,y+2,0.22f,2,2,C2D_Color32(211,168,105,255));
    C2D_DrawRectSolid(x+2,y+16,0.22f,2,2,C2D_Color32(211,168,105,255));
    C2D_DrawRectSolid(x+16,y+16,0.22f,2,2,C2D_Color32(211,168,105,255));
}

static void drawArena(void) {
    prepareLight();fxPrepareBeam();fxWorld=true;fxRaisedTile=false;fxBloomCount=fxEnvBloomCount=0;fxEyeCount=0;
    bool stopped = g.timer[PU_TIMESTOP] > 0;
    C3D_Mtx cameraView;
    C2D_ViewSave(&cameraView);
    C2D_ViewTranslate(-g.camX,-g.camY);
    // Pixel-art industrial floor: concrete seams, grit, wall caps and timber crates.
    int minCol=(int)(g.camX/TILE_SIZE), maxCol=(int)((g.camX+TOP_W)/TILE_SIZE)+1;
    int minRow=(int)(g.camY/TILE_SIZE), maxRow=(int)((g.camY+TOP_H)/TILE_SIZE)+1;
    if(fxEye!=0){if(minCol>0)minCol--;if(minRow>0)minRow--;maxCol++;maxRow++;}
    if(maxCol>mapCols())maxCol=mapCols();
    if(maxRow>mapRows())maxRow=mapRows();
    if (artReady) drawArtTiles(minCol,maxCol,minRow,maxRow);
    else for (int row = minRow; row < maxRow; row++) for (int col = minCol; col < maxCol; col++) {
        char tile = MAPS[currentMap][row][col];
        float x = col * TILE_SIZE, y = row * TILE_SIZE;
        if(tile==EXIT_TILE){drawGateTile(col,row);continue;}
        if(currentMap==DUNGEON_MAP){dunTile(col,row,tile);continue;}
        if(currentMap==3&&tile=='t'){dunStairs(x,y,.11f,true);continue;}
        if(currentMap==FOREST_MAP){
            drawForestTile(col,row,tile);
            if(tile=='T'||tile=='#'){C2D_DrawCircleSolid(x+10,y+10,.12f,9,C2D_Color32(26,55,32,255));C2D_DrawCircleSolid(x+8,y+8,.13f,6,C2D_Color32(61,99,51,255));}
            else if(tile=='C')drawPixelCrate(x,y);
            continue;
        }
        if(currentMap==DIRT_ROAD_MAP&&(tile==DIRT_TILE||tile=='n')){drawDirtTile(col,row,tile);continue;}
        if(currentMap==0&&tile=='~'){C2D_DrawRectSolid(x,y,.1f,20,20,C2D_Color32(12,17,24,255));}
        else if(currentMap==0&&(tile=='h'||tile=='p'||tile=='u'||tile=='w'||tile=='b'||tile=='f'||tile=='d')){
            C2D_DrawRectSolid(x,y,.1f,20,20,C2D_Color32(124,150,142,255));
            if(tile=='b'||tile=='f'||tile=='d')C2D_DrawRectSolid(x+2,y+1,.12f,16,18,C2D_Color32(188,213,204,255));
            if(tile=='p')drawOutskirtsPaper(x,y);
            if(tile=='u'||tile=='w')for(int k=0;k<4;k++)C2D_DrawRectSolid(x+2,y+3+k*4,.13f,16,2,C2D_Color32(235,214,159,255));
        }else if(tile=='V'||tile=='B'||tile=='S'||tile=='P'||tile=='T'||tile=='F'||tile=='A'||tile=='E'||tile=='U'||tile=='J'||tile=='K'||tile=='H'||tile=='L'||tile=='N'||tile=='O'){
            bool closed=mapBlocked(x+10,y+10);C2D_DrawRectSolid(x,y,.1f,20,20,C2D_Color32(81,67,53,255));
            C2D_DrawRectSolid(x+2,y+2,.12f,16,16,closed?C2D_Color32(134,100,64,255):C2D_Color32(143,116,76,255));
            if(closed)C2D_DrawRectSolid(x+3,y+7,.13f,14,5,C2D_Color32(55,46,40,255));
        } else if (tile == '#' || tile == 'W') {
            C2D_DrawRectSolid(x,y,0.1f,20,20,C2D_Color32(49,39,37,255));
            C2D_DrawRectSolid(x+1,y+1,0.12f,18,3,C2D_Color32(139,91,66,255));
            C2D_DrawRectSolid(x+1,y+5,0.12f,18,13,C2D_Color32(91,65,56,255));
            C2D_DrawRectSolid(x+3,y+18,0.13f,14,1,C2D_Color32(35,27,27,255));
            if (((row*7+col*3)%4)==0) {
                C2D_DrawRectSolid(x+3,y+9,0.14f,5,2,C2D_Color32(126,83,63,255));
                C2D_DrawRectSolid(x+11,y+13,0.14f,6,1,C2D_Color32(49,35,34,255));
            }
            if (tile=='W') {
                C2D_DrawRectSolid(x+3,y+3,0.145f,14,14,C2D_Color32(255,174,83,38));
                C2D_DrawCircleSolid(x+10,y+10,0.146f,15.0f,C2D_Color32(255,166,78,30));
                C2D_DrawRectSolid(x+3,y+4,0.15f,14,12,C2D_Color32(39,30,29,255));
                C2D_DrawRectSolid(x+5,y+6,0.16f,10,8,C2D_Color32(255,183,103,255));
                C2D_DrawRectSolid(x+9.5f,y+6,0.17f,1,8,C2D_Color32(65,43,35,255));
                C2D_DrawRectSolid(x+5,y+9.5f,0.17f,10,1,C2D_Color32(65,43,35,255));
                C2D_DrawRectSolid(x+6,y+7,0.18f,2,2,C2D_Color32(255,226,158,255));
            }
        } else if (tile=='='||tile=='q'||tile=='k'||tile=='r'||tile=='v') {
            C2D_DrawRectSolid(x,y,0.1f,20,20,C2D_Color32(31,39,45,255));
            C2D_DrawRectSolid(x+1,y+1,0.12f,18,18,C2D_Color32(43,49,51,255));
            if ((row%4)==1) C2D_DrawRectSolid(x+2,y+9,0.13f,16,1,C2D_Color32(170,133,86,110));
            if ((col%7)==0) C2D_DrawRectSolid(x+9,y+3,0.13f,1,3,C2D_Color32(100,103,91,255));
            if ((col%13)==4 && (row%3)==1) {
                C2D_DrawRectSolid(x+3,y+3,0.14f,14,2,C2D_Color32(205,157,87,255));
                C2D_DrawRectSolid(x+8,y+5,0.14f,4,3,C2D_Color32(255,207,124,110));
            }
        } else if (tile=='i'||tile=='R'||tile=='j'||tile=='M') {
            C2D_DrawRectSolid(x,y,0.1f,20,20,C2D_Color32(75,48,38,255));
            C2D_DrawRectSolid(x+1,y+2,0.12f,18,16,C2D_Color32(139,91,57,255));
            C2D_DrawRectSolid(x+2,y+6,0.13f,16,1,C2D_Color32(91,54,39,255));
            C2D_DrawRectSolid(x+2,y+14,0.13f,16,1,C2D_Color32(91,54,39,255));
            if (((row*5+col*3)%7)==0) C2D_DrawRectSolid(x+4,y+3,0.14f,6,3,C2D_Color32(170,119,72,255));
            if (((row*3+col*11)%13)==0) {
                C2D_DrawRectSolid(x+3,y+9,0.145f,13,7,C2D_Color32(112,55,42,255));
                C2D_DrawRectSolid(x+6,y+10,0.15f,7,4,C2D_Color32(145,48,43,210));
                C2D_DrawRectSolid(x+11,y+12,0.151f,3,2,C2D_Color32(58,29,29,255));
            }
        } else if (tile=='s') {
            C2D_DrawRectSolid(x,y,0.1f,20,20,C2D_Color32(93,78,67,255));
            C2D_DrawRectSolid(x+1,y+1,0.12f,18,18,C2D_Color32(142,119,94,255));
            C2D_DrawRectSolid(x+1,y+19,0.13f,19,1,C2D_Color32(66,53,48,255));
            if (((row*9+col*5)%11)==0) C2D_DrawRectSolid(x+4,y+5,0.14f,8,2,C2D_Color32(180,148,108,255));
        } else {
            // Outdoor grass and garden plots: layered greens with tiny pixel tufts.
            C2D_DrawRectSolid(x,y,0.1f,20,20,C2D_Color32(27,48,34,255));
            C2D_DrawRectSolid(x+1,y+1,0.12f,18,18,C2D_Color32(((row+col)&1)?43:49,((row+col)&1)?68:76,((row+col)&1)?39:45,255));
            if (((row*11+col*5)%4)==0) {
                C2D_DrawRectSolid(x+4,y+6,0.13f,2,2,C2D_Color32(105,119,61,255));
                C2D_DrawRectSolid(x+12,y+13,0.13f,3,1,C2D_Color32(20,37,28,255));
            }
            if (((row*7+col*13)%19)==0) {
                C2D_DrawRectSolid(x+4,y+10,0.14f,11,6,C2D_Color32(91,35,35,255));
                C2D_DrawRectSolid(x+7,y+11,0.15f,5,3,C2D_Color32(139,43,39,220));
                C2D_DrawRectSolid(x+14,y+13,0.15f,2,2,C2D_Color32(50,27,27,255));
            }
            if (tile=='C') drawPixelCrate(x,y);
            if(tile=='D'&&currentMap<=1){
                C2D_DrawRectSolid(x,y,.14f,20,20,C2D_Color32(151,111,76,255));
                C2D_DrawRectSolid(x,y+9,.15f,20,2,C2D_Color32(235,195,127,255));
            } else if (tile=='D') {
                C2D_DrawRectSolid(x+2,y+1,0.14f,16,19,C2D_Color32(78,47,31,255));
                C2D_DrawRectSolid(x+4,y+3,0.15f,12,15,C2D_Color32(117,72,43,255));
                C2D_DrawRectSolid(x+13,y+10,0.16f,2,2,C2D_Color32(236,190,91,255));
            }
        }
    }
    seasonDrawWorld(minCol,maxCol,minRow,maxRow);
    if (stopped)
        C2D_DrawRectSolid(g.camX, g.camY, 0.2f, TOP_W, TOP_H, C2D_Color32(110, 90, 170, 110));

    drawKetchupFloor();
    if(hasShelter()&&safeBarricaded&&onScreen(safeCol()*20+10,safeRow()*20+10,20)){
        float x=safeCol()*20+10,y=safeRow()*20+10;
        if(fxActorVisible(x,y)){C2D_DrawRectSolid(x-10,y-12,.47f,20,3,C2D_Color32(40,29,25,255));C2D_DrawRectSolid(x-10,y-12,.48f,20*clampf(barricadeHp/barricadeCapacity(),0,1),3,C2D_Color32(222,166,87,255));}
    }
    drawWorldLabels();
    if(powerOut())C2D_DrawRectSolid(g.camX,g.camY,.25f,TOP_W,TOP_H,C2D_Color32(18,30,56,57));
    // Brief local muzzle lighting, masked by nighttime visibility below.
    if(enhancedGraphics&&artReady&&g.muzzleT>0&&!g.silencer&&g.swingT<=0&&g.gun!=G_RIFT){
        WeaponPose p=gunPose(0);
        if(!bulletHitsWall(g.px,g.py,p.tipx,p.tipy)){
            C2D_ImageTint tint;C2D_AlphaImageTint(&tint,.42f*clampf(g.muzzleT/.045f,0,1));
            artDraw(ART_GLOW,p.tipx-22,p.tipy-22,.27f,44,44,&tint);
            fxBloom(p.tipx,p.tipy,43,.51f,255,183,82,(int)(146*clampf(g.muzzleT/.045f,0,1)));
        }
    }
    for (int i = 0; i < MAX_PICKUPS; i++) {
        Pickup *p = &g.pickups[i];
        if (!p->active || !onScreen(p->x,p->y,18)||!fxActorVisible(p->x,p->y)) continue;
        if (p->life < 2.0f && ((int)(p->life * 8)) % 2) continue;
        if(p->ammoCount){
            const u32 color[]={C2D_Color32(230,199,120,255),C2D_Color32(211,111,86,255),C2D_Color32(102,191,200,255),C2D_Color32(140,244,175,255)};
            C2D_DrawRectSolid(p->x-7,p->y-5,.32f,14,10,C2D_Color32(38,40,43,255));
            C2D_DrawRectSolid(p->x-6,p->y-4,.33f,12,8,color[p->ammoGun]);
            for(int j=0;j<3;j++)C2D_DrawRectSolid(p->x-4+j*3,p->y-2,.34f,2,4,C2D_Color32(48,47,46,255));
            continue;
        }
        if(spriteExtraReady&&!p->rareWeapon){spritePickupDraw(p->type,p->x,p->y,.34f);continue;}
        u32 pc = p->rareWeapon ? C2D_Color32(255,205,60,255) : puColor(p->type,255);
        C2D_DrawRectSolid(p->x-7,p->y-5,0.30f,14,11,C2D_Color32(24,29,31,255));
        C2D_DrawRectSolid(p->x-6,p->y-6,0.31f,12,11,pc);
        C2D_DrawRectSolid(p->x-4,p->y-4,0.32f,8,2,C2D_Color32(255,255,255,210));
        C2D_DrawRectSolid(p->x-2,p->y-3,0.33f,4,7,C2D_Color32(28,35,39,255));
        C2D_DrawRectSolid(p->x-4,p->y-1,0.34f,8,3,C2D_Color32(28,35,39,255));
        if (p->rareWeapon&&weaponArtReady) {
            C2D_DrawRectSolid(p->x-12,p->y-10,.35f,24,20,C2D_Color32(38,45,46,250));
            C2D_DrawRectSolid(p->x-11,p->y+8,.36f,22,1,C2D_Color32(244,194,83,255));
            weaponWorldDraw(meleeSprite(p->dropWeapon,true),p->x,p->y,.37f,0,.73f,16,false,1);
        } else if (p->rareWeapon) {
            C2D_DrawRectSolid(p->x-1,p->y-9,0.35f,2,7,C2D_Color32(255,240,160,255));
            C2D_DrawRectSolid(p->x-4,p->y-8,0.35f,8,2,C2D_Color32(255,240,160,255));
        }
    }
    if(currentMap==2)gzDrawFusionWorld();
    bool frozen = g.timer[PU_FREEZE] > 0;
    int holidayHats=enhancedGraphics?10:6;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &g.zombies[i];
        // Always draw an alive on-screen body. The night mask shades it;
        // a binary sight ray must not make the sprite pop in and out at corners.
        // Eye glow, boss HUD and health indicators still use visibility tests.
        if (!z->active || !onScreen(z->x,z->y,40)) continue;
        u32 col = z->boss ? C2D_Color32(165, 65, 45, 255) : z->kind == Z_RUNNER ? C2D_Color32(80, 220, 100, 255) : z->kind == Z_TANK ? C2D_Color32(135, 95, 65, 255) : z->kind == Z_SPITTER ? C2D_Color32(170, 90, 205, 255) : C2D_Color32(70, 170, 70, 255);
        if (g.confuse > 0) col = C2D_Color32(150, 170, 70, 255);       // lost: sickly yellow-green
        if (frozen) col = C2D_Color32(140, 200, 255, 255);
        if (stopped) col = C2D_Color32(130, 130, 150, 255);            // time-stopped: grey
        if (z->burn > 0) col = ((int)(z->burn * 10)) % 2 ? C2D_Color32(255, 140, 30, 255)
                                                         : C2D_Color32(200, 50, 20, 255);
        // 12x12 pixel sprite; silhouettes and palette distinguish each infected class.
        float body=gzIsFusion(z)?fusionDef(z->fusionId)->body:z->boss?1.65f:z->kind==Z_TANK?1.30f:z->kind==Z_RUNNER?.88f:z->kind==Z_ARMORED?1.12f:z->kind==Z_HUSK?1.3f:z->kind==Z_LEECH?.95f:1.0f;
        int palette = z->boss ? 1 : z->kind == Z_TANK ? 2 : z->kind == Z_SPITTER ? 3 : 0;
        fxActorShadow(z->x,z->y,body,.36f);
        if(z->burn>0){fxHeatShimmer(z->x,z->y);fxBloom(z->x,z->y,23*body,.43f,255,115,38,95);}
        float stride = animClock * (z->kind == Z_RUNNER ? 17.0f : z->kind == Z_TANK || z->boss ? 6.5f : 10.5f) + i * 0.73f;
        float step = sinf(stride);
        float bob = fabsf(step) * (z->kind == Z_TANK || z->boss ? 1.0f : 1.7f);
        int spitPose=ordinarySpitter(z)&&artReady&&spriteExtraReady&&!frozen&&!stopped&&g.confuse<=0?
            (z->spitFlash>0?SPIT_RELEASE:z->spitPose):SPIT_WALK;
        if(spitPose!=SPIT_WALK)bob=0;
        if(!z->prophet)fxQueueZombieEyes(z,body,z->y-((frozen||stopped)?0:bob*.5f),!artReady,bob,spitPose);
        if(z->prophet){dunPerson(z->x,z->y+13-bob, g.dungeon.phase==DUNGEON_FIGHT2?42:34,.39f,g.dungeon.phase==DUNGEON_FIGHT2?5:1,false);}
        else if (artReady) {
            int base=zombieArt(z->kind,z->boss);
            C2D_ImageTint tint;
            bool effect=frozen||stopped||g.confuse>0||z->burn>0;
            if(effect) C2D_PlainImageTint(&tint,col,0.40f);
            int frame=(frozen||stopped||base>=ART_CRAWLER)?0:artFrame(step);
            if(fusionArtReady&&(z->kind==Z_CONFLUX||z->kind==Z_TITAN))fusionDraw(z->fusionId,z->x-25*body*.5f,z->y-25*body*.5f-2-((frozen||stopped)?0:bob*.5f),.39f,25*body,effect?&tint:NULL);
            else if(z->cultRank&&catArtReady)catDraw(10+z->cultRank,z->x-12.5f*body,z->y-12.5f*body-2-bob*.5f,.39f,25*body,effect?&tint:NULL);
            else if(gzArtReady&&!z->boss&&gzIsMutant(z->kind))gzDrawMutant(z->kind,z->x,z->y-((frozen||stopped)?0:bob*.5f),.39f,25*body,effect?&tint:NULL);
            else if(spitPose!=SPIT_WALK)spitterAttackDraw(spitPose,z->x,z->y,.39f,25.f*body,effect?&tint:NULL);
            else drawArtActor(base+frame,z->x,z->y-((frozen||stopped)?0:bob*0.5f),0.39f,25.0f*body,effect?&tint:NULL);
        } else {
        drawPixelSprite(z->x,z->y-1.0f*body-bob,0.39f,1.42f*body,ZOMBIE_PIXELS,12,palette);
        u32 limb = z->boss ? C2D_Color32(105,48,39,255) : z->kind == Z_RUNNER ? C2D_Color32(68,135,70,255) : z->kind == Z_TANK ? C2D_Color32(75,54,44,255) : C2D_Color32(48,105,57,255);
        C2D_DrawRectSolid(z->x-7.0f*body,z->y+1.5f*body+step*1.5f,0.40f,3.0f*body,5.0f*body,limb);
        C2D_DrawRectSolid(z->x+4.0f*body,z->y+1.5f*body-step*1.5f,0.40f,3.0f*body,5.0f*body,limb);
        C2D_DrawRectSolid(z->x-4.5f*body,z->y+7.5f*body+step*1.2f,0.41f,3.0f*body,2.0f*body,limb);
        C2D_DrawRectSolid(z->x+1.5f*body,z->y+7.5f*body-step*1.2f,0.41f,3.0f*body,2.0f*body,limb);
        if (z->kind == Z_SPITTER) {
            C2D_DrawRectSolid(z->x-2*body,z->y+2*body,0.43f,4*body,2*body,C2D_Color32(159,220,91,255));
        }
        }
        if(holidayHats>0&&!z->prophet&&!z->boss&&!z->cultRank&&spitPose==SPIT_WALK&&(seasonActive==SEASON_CHRISTMAS||seasonActive==SEASON_HALLOWEEN)){
            seasonDrawHat(z->x,z->y-(artReady?12.f:8.f)*body-((frozen||stopped)?0:bob*.5f),body);holidayHats--;
        }
        // Do not expose bright health indicators outside the player's beam.
        if(!fxActorVisible(z->x,z->y))continue;
        // Brief visible impact spark; never replace or fade the body texture.
        if(hasSkill(SK_SENSES)&&z->alerted&&dist2(z->x,z->y,g.px,g.py)<160*160)C2D_DrawRectSolid(z->x-1,z->y-19,.44f,2,3,C2D_Color32(251,201,98,220));
        if(z->hitT>0){
            float t=clampf(z->hitT/.12f,0,1),d=9+(1-t)*4;
            u32 spark=C2D_Color32(255,220,154,(int)(220*t));
            C2D_DrawRectSolid(z->x-d,z->y-3,.44f,2,2,spark);
            C2D_DrawRectSolid(z->x+d-2,z->y-5,.44f,2,2,spark);
        }
        if(z->screamFx>0){
            float rr=(1-z->screamFx)*34+10;
            int dots=fxEye!=0?6:12;
            for(int k=0;k<dots;k++){float a=k*2*PI_F/dots;C2D_DrawCircleSolid(z->x+cosf(a)*rr,z->y+sinf(a)*rr,.44f,1.5f,C2D_Color32(238,194,120,(int)(z->screamFx*180)));}
        }
        if(gzIsFusion(z)&&dist2(z->x,z->y,g.px,g.py)<150*150){
            const char *name=fusionDef(z->fusionId)->name;
            drawText(name,z->x-(pixelFontReady?pixelTextWidth(name,.34f)*.5f:25),z->y-25*body*.55f-14,.34f,C2D_Color32(226,226,149,255));
        }
        if(z->armor>0)C2D_DrawRectSolid(z->x-6,z->y-(z->kind==Z_TITAN?24:16),.45f,z->armor*4,2,C2D_Color32(133,195,216,255));
        if (!z->boss&&z->kind==Z_TANK) {
            C2D_DrawRectSolid(z->x-10,z->y-17,.45f,20,3,C2D_Color32(35,15,15,255));
            C2D_DrawRectSolid(z->x-10,z->y-17,.46f,20.f*clampf((float)z->hp/z->maxHp,0,1),3,C2D_Color32(245,142,82,255));
        } else if (!z->boss) {
            for (int hp = 0; hp < z->hp && hp < 8; hp++)
                C2D_DrawRectSolid(z->x - 6 + hp * 2, z->y - 13, 0.45f, 1.5f, 2, C2D_Color32(255, 90, 80, 230));
        } else if(z->kind!=Z_TITAN) {
            C2D_DrawRectSolid(z->x - 12, z->y - 20, 0.45f, 24, 3, C2D_Color32(35, 15, 15, 255));
            C2D_DrawRectSolid(z->x - 12, z->y - 20, 0.46f, 24.0f * z->hp / z->maxHp, 3, C2D_Color32(255, 65, 45, 255));
        }
    }
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g.bullets[i];
        if (!b->active || !onScreen(b->x,b->y,8)||!fxActorVisible(b->x,b->y)) continue;
        fxProjectileTrail(b);
        if (b->hostile) C2D_DrawCircleSolid(b->x, b->y-SPITTER_ORB_LIFT*b->spitVisual/SPITTER_ORB_LIFT_SECONDS, 0.45f, 4.0f, currentMap==DUNGEON_MAP&&g.dungeon.phase!=DUNGEON_DONE?dunCol(209,112,255):C2D_Color32(90, 255, 80, 255));
        else if (b->rift) {C2D_DrawCircleSolid(b->x,b->y,.45f,5,C2D_Color32(121,255,190,210));C2D_DrawCircleSolid(b->x,b->y,.46f,2,C2D_Color32(232,211,255,255));}
        else if (b->fire) C2D_DrawCircleSolid(b->x, b->y, 0.45f, 3.5f, C2D_Color32(255, 120, 30, 255));
        else C2D_DrawCircleSolid(b->x, b->y, 0.45f, 2.5f,
                b->pierce ? C2D_Color32(255, 255, 255, 255) : C2D_Color32(255, 230, 80, 255));
    }

    drawEggWorld();
    // melee weapon: held in front of the player, plus a sweeping arc while swinging
    if (!weaponArtReady && g.weapon != W_NONE) {
        const WeaponDef *w = &WEAPONS[g.weapon];
        float dx = cosf(g.face), dy = sinf(g.face);
        u32 wc = wColor(g.weapon, 255);
        float tx = g.px + dx * w->range * 0.55f, ty = g.py + dy * w->range * 0.55f;
        C2D_DrawLine(g.px + dx * 7, g.py + dy * 7, wc, tx, ty, wc, 2.0f, 0.55f);
        if (g.weapon == W_MACE) C2D_DrawCircleSolid(tx, ty, 0.56f, 4.5f, wc);
        if (g.weapon == W_SHIELD) C2D_DrawCircleSolid(g.px + dx * 11, g.py + dy * 11, 0.56f, 5.5f, wc);
        if (g.swingT > 0) {
            float prog = 1.0f - g.swingT / SWING_TIME;
            for (int i = 0; i <= 7; i++) {
                float f = i / 7.0f;
                if (f > prog) break;
                float a = g.face - w->half + 2.0f * w->half * f;
                C2D_DrawCircleSolid(g.px + cosf(a) * w->range, g.py + sinf(a) * w->range, 0.58f, 2.5f, wc);
            }
        }
    }

    if(g.gearFx>0){
        float r=g.gearRadius*(1-g.gearFx/.4f);
        for(int i=0;i<16;i++){float a=i*PI_F/8;C2D_DrawCircleSolid(g.gearX+cosf(a)*r,g.gearY+sinf(a)*r,.49f,3,C2D_Color32(129,210,255,190));}
    }
    bool flash = g.invuln > 0 && ((int)(g.invuln * 10)) % 2;
    if (g.shield) C2D_DrawCircleSolid(g.px, g.py, 0.48f, 12, C2D_Color32(90, 140, 255, 110));
    if (!flash) {
        // James uses the hand-designed 32px four-direction atlas.
        fxActorShadow(g.px,g.py,1.0f,.47f);
        float playerStride = playerMoving ? sinf(animClock * 13.0f) : 0.0f;
        float playerBob = playerMoving ? fabsf(playerStride) * 1.4f : sinf(animClock * 2.0f) * 0.25f;
        if (artReady) {
            float dx=cosf(g.face),dy=sinf(g.face);
            int dir=fabsf(dx)>fabsf(dy)?(dx>0?3:1):(dy>0?0:2);
            drawArtActor(ART_PLAYER0_0+dir*3+artFrame(playerStride),g.px,g.py-playerBob*0.4f,0.54f,28,NULL);
            // Only the fallback renderer uses the legacy flash.
            if (!weaponArtReady && g.muzzleT>0) {
                float tipx=g.px+dx*12,tipy=g.py+dy*12;
                artDraw(ART_GLOW,tipx-12,tipy-12,0.56f,24,24,NULL);
                C2D_DrawLine(tipx,tipy,C2D_Color32(255,234,173,255),tipx+dx*4,tipy+dy*4,C2D_Color32(255,156,60,255),3,0.57f);
            }
        } else {
        drawPixelSprite(g.px,g.py-1-playerBob,0.54f,1.55f,PLAYER_PIXELS,12,0);
        u32 boot = C2D_Color32(32,39,45,255);
        C2D_DrawRectSolid(g.px-5.5f+playerStride*2.0f,g.py+7.5f-playerBob,0.55f,4.0f,3.0f,boot);
        C2D_DrawRectSolid(g.px+1.5f-playerStride*2.0f,g.py+7.5f-playerBob,0.55f,4.0f,3.0f,boot);
        C2D_DrawRectSolid(g.px-9.0f,g.py-1.0f+playerBob*0.2f+playerStride,0.55f,3.0f,5.0f,C2D_Color32(36,79,105,255));
        C2D_DrawRectSolid(g.px+6.0f,g.py-1.0f+playerBob*0.2f-playerStride,0.55f,3.0f,5.0f,C2D_Color32(36,79,105,255));
    }
        drawSaiygenLook(playerBob);
        drawHeldWeapon(playerBob);
        }
    drawCombatBursts();drawSporeBursts();
    // Restore only after every world-space actor, including the survivor and melee,
    // has been drawn. Restoring earlier detached the player from the camera.
    if(currentMap==DUNGEON_MAP)dunDrawJoshMagic();
    C2D_ViewRestore(&cameraView);fxWorld=false;fxRaisedTile=false;
    drawWeather();seasonDrawAir();fxColorGrade();fxAtmosphere();fxOpticalVignette();fxDrawNightMask();fxDrawNightFog();fxDrawZombieEyes();fxDamageVignette();
    if(g.rushNotice>0){
        C2D_DrawRectSolid(89,12,.72f,222,30,C2D_Color32(51,30,31,235));
        drawText("RUSH WAVE - KEEP MOVING",101,20,.54f,C2D_Color32(255,159,105,255));
    }
    if(g.lootNotice>0&&g.lootResult>0&&g.lootResult<LOOT_COUNT) {
        C2D_DrawRectSolid(52,211,.72f,296,24,C2D_Color32(18,23,34,230));
        drawText(LOOT_MESSAGES[g.lootResult],62,216,.46f,C2D_Color32(255,221,127,255));
    } else if(nearestPickup(32)>=0){
        Pickup *p=&g.pickups[nearestPickup(32)];
        char hint[64];const char *item=p->ammoCount?(p->ammoGun==G_RIFT?"ENERGY CELLS":p->ammoGun==G_SHOTGUN?"SHELLS":p->ammoGun==G_SMG?"SMG AMMO":"PISTOL AMMO"):p->rareWeapon?WEAPONS[p->dropWeapon].name:PU_NAME[p->type];
#ifdef ZA_PC
        snprintf(hint,sizeof hint,"E: PICK UP %s",item);
#else
        snprintf(hint,sizeof hint,"UP: PICK UP %s",item);
#endif
        C2D_DrawRectSolid(52,211,.72f,296,24,C2D_Color32(18,23,34,225));
        drawText(hint,62,216,.46f,C2D_Color32(255,221,127,255));
    } else if(nearHospitalStair()){
        C2D_DrawRectSolid(92,211,.72f,216,24,C2D_Color32(18,23,34,225));
#ifdef ZA_PC
        drawText(playerUpper()?"E: GO DOWNSTAIRS":"E: GO UPSTAIRS",116,216,.48f,C2D_Color32(236,214,151,255));
#else
        drawText(playerUpper()?"UP: GO DOWNSTAIRS":"UP: GO UPSTAIRS",116,216,.48f,C2D_Color32(236,214,151,255));
#endif
    } else if(nearEgg()>=0){
        C2D_DrawRectSolid(92,211,.72f,216,24,C2D_Color32(18,23,34,225));
        drawText("INTERACT: INSPECT OBJECT",111,216,.46f,C2D_Color32(236,214,151,255));
    } else if(nearLore()>=0){
        C2D_DrawRectSolid(92,211,.72f,216,24,C2D_Color32(18,23,34,225));
#ifdef ZA_PC
        drawText(currentMap==0?"E: READ NOTE":"E: READ TERMINAL",122,216,.48f,C2D_Color32(236,214,151,255));
#else
        drawText(currentMap==0?"UP: READ NOTE":"UP: READ TERMINAL",122,216,.48f,C2D_Color32(236,214,151,255));
#endif
    } else if(nearSafeDoor()||nearestCrate(NULL,NULL)) {
        C2D_DrawRectSolid(91,211,.72f,218,24,C2D_Color32(18,23,34,225));
#ifdef ZA_PC
        drawText(nearSafeDoor()?(safeBarricaded?"E: REMOVE PLANKS":"E: BARRICADE FROM INSIDE"):"E: OPEN CONTAINER",101,216,.45f,C2D_Color32(255,221,127,255));
#else
        drawText(nearSafeDoor()?(safeBarricaded?"UP: REMOVE PLANKS":"UP: BARRICADE FROM INSIDE"):"UP: OPEN CONTAINER",101,216,.45f,C2D_Color32(255,221,127,255));
#endif
    }
    if(routeHasContamination(currentMap)&&g.exposure>.05f){
        float warningX=routeGateOpen?156:114;
        C2D_DrawRectSolid(warningX,7,.72f,172,19,C2D_Color32(12,23,29,230));
        C2D_DrawRectSolid(warningX+4,22,.73f,164*clampf(g.exposure/3,0,1),2,C2D_Color32(215,182,71,255));
        drawText("CONTAMINATION - MOVE!",warningX+13,10,.43f,C2D_Color32(248,209,97,255));
    }
    gzDrawBossHud();dunBossHud();
    drawRouteGuide();
}

#include "story_screens.h"
static void drawLeaderboard(void) {
    char buf[64];
    u32 gold = C2D_Color32(255, 210, 60, 255);
    drawText("HIGH SCORES", pixelFontReady?(TOP_W-pixelTextWidth("HIGH SCORES",.9f))*.5f:120, 18, 0.9f, gold);
    for (int i = 0; i < NUM_SCORES; i++) {
        float y = 66 + i * 28;
        const ScoreEntry *e = &save.entries[i];
        u32 col = (i == g.newRank) ? gold : C2D_Color32(235, 235, 235, 255);
        if (e->score > 0) {
            snprintf(buf, sizeof buf, "%d.  %s", i + 1, e->name);
            drawText(buf, 50, y, 0.65f, col);
            snprintf(buf, sizeof buf, "%d", e->score);
            drawText(buf, 290, y, 0.65f, col);
        } else {
            snprintf(buf, sizeof buf, "%d.  ---", i + 1);
            drawText(buf, 50, y, 0.65f, C2D_Color32(110, 110, 120, 255));
        }
    }
}

// ---------------------------------------------------------------- dual-screen field terminal
static u32 hudCol(int r,int g,int b){return C2D_Color32(r,g,b,255);}
static void hudRect(float x,float y,float w,float h,u32 c){if(w>0&&h>0)C2D_DrawRectSolid(x,y,.22f,w,h,c);}
static void hudPanel(float x,float y,float w,float h,bool lit) {
    C2D_DrawRectSolid(x,y,.10f,w,h,lit?hudCol(191,143,78):hudCol(69,80,83));
    C2D_DrawRectSolid(x+1,y+1,.11f,w-2,h-2,lit?hudCol(57,58,48):hudCol(24,35,42));
    C2D_DrawRectSolid(x+2,y+2,.12f,w-4,2,lit?hudCol(229,181,103):hudCol(55,75,77));
}
static void hudArt(int id,float x,float y,float size){
    if(artReady)artGradeDraw(0,id,x,y,.3f,size,size,NULL);
    else {C2D_DrawRectSolid(x+size*.2f,y+size*.15f,.3f,size*.6f,size*.7f,hudCol(112,121,104));}
}
static void hudGunIcon(int k,float x,float y,u32 c){
    if(k==G_RIFT){drawRiftWeapon(x+10,y+15,0,.36f);return;}
    if(weaponArtReady){
        weaponGradeDraw(0,gunSprite(k,g.silencer&&g.owned[k]),x+16,y+16,.36f,0,1.0f,16,16,false,g.owned[k]?1.0f:.42f);
        return;
    }
    int w=k==G_PISTOL?17:k==G_SHOTGUN?31:25;
    C2D_DrawRectSolid(x,y,.35f,w,5,c);
    C2D_DrawRectSolid(x+2,y+5,.35f,5,7,c);
    if(k==G_SMG)C2D_DrawRectSolid(x+10,y+5,.35f,5,8,c);
    if(k==G_SHOTGUN)C2D_DrawRectSolid(x+18,y+5,.35f,7,2,c);
}
static void terminalBg(void){
    C2D_DrawRectSolid(0,0,.01f,320,240,hudCol(12,23,30));
    for(int y=2;y<240;y+=6)C2D_DrawRectSolid(0,y,.02f,320,1,hudCol(17,31,37));
    C2D_DrawRectSolid(0,0,.03f,320,3,hudCol(179,137,77));
    C2D_DrawRectSolid(0,237,.03f,320,3,hudCol(96,76,49));
}
#include "menu_render.h"
#include "progression_render.h"
static void drawMenus(void){
    u32 white=hudCol(234,231,211),gold=hudCol(245,196,111);
    hudPanel(5,7,310,225,false);
    drawText("GAME OVER",14,15,.85f,hudCol(246,111,91));char buf[64];
    snprintf(buf,sizeof buf,"SCORE %d",g.score);drawText(buf,15,62,.72f,white);
    snprintf(buf,sizeof buf,"WAVE %d",g.wave);drawText(buf,15,92,.58f,gold);
    if(g.newRank>=0){snprintf(buf,sizeof buf,"HIGH SCORE: #%d",g.newRank+1);drawText(buf,15,119,.52f,gold);}
    snprintf(buf,sizeof buf,"TIME %u:%02u  ACCURACY %u%%",(unsigned)g.runTime/60,(unsigned)g.runTime%60,g.shots?(unsigned)((uint64_t)g.hits*100/g.shots):0);drawText(buf,15,143,.43f,white);
    snprintf(buf,sizeof buf,"DEFEATS %u  SUPPLIES %u",g.defeats,g.supplies);drawText(buf,15,164,.43f,white);
    hudArt(ART_NORMAL0,234,55,65);
    drawText("SELECT / A: TRY AGAIN",14,199,.53f,white);
}
static u32 mapColor(char t,int row,int col){
    if(t==EXIT_TILE)return routeGateOpen?hudCol(255,225,70):hudCol(154,98,61);
    if(currentMap==0){
        if(t=='~')return hudCol(13,21,29);
        if(t=='p')return hudCol(245,217,134);
        if(t=='u'||t=='w')return hudCol(101,213,206);
        if(t=='h')return hudCol(118,164,157);
        if(t=='b'||t=='f'||t=='d')return hudCol(103,124,121);
    }
    if(t=='a')return hudCol(127,77,151);if(t=='e')return hudCol(92,85,105);
    if(t=='C')return g.openedCrates[row][col]?hudCol(96,81,62):hudCol(235,171,72);
    if(t==DIRT_TILE)return hudCol(144,111,74);
    if(currentMap==FOREST_MAP)return t=='T'||t=='#'?hudCol(29,62,39):hudCol(78,112,65);
    if(t=='O')return hudCol(233,205,106);if(t=='n')return hudCol(100,160,75);if(t=='N')return hudCol(81,105,98);if(t=='l'||t=='Y')return hudCol(88,130,123);
    if(t=='E')return safeBarricaded?hudCol(209,133,72):hudCol(106,217,153);
    if(t=='A')return secretRoomOpen?hudCol(105,205,193):hudCol(223,103,76);
    if(t=='R')return hudCol(61,141,108);
    if(t=='U')return hudCol(153,87,69);if(t=='J')return hudCol(76,132,144);if(t=='K')return hudCol(162,146,84);
    if(t=='H'||t=='L')return hudCol(105,105,92);if(t=='M'||t=='j')return hudCol(79,96,107);
    if(t=='r'||t=='v')return hudCol(148,125,90);if(t=='q'||t=='k')return hudCol(53,66,67);
    if(t=='#'||t=='W'||t=='B'||t=='S'||t=='P'||t=='V'||t=='F'||t=='T')return hudCol(112,105,95);
    if(t=='D')return hudCol(125,194,155);
    if(t=='i')return hudCol(79,96,107);
    if(t=='=')return hudCol(57,69,85);
    if(t=='s')return hudCol(128,126,112);
    return hudCol(37,66,57);
}
static void drawMapPanel(void){
    bool upper=playerUpper();
    // The town and hospital ward have real separate views, so the backing
    // coordinates never show up as an artificial second building on the map.
    int room=townUpperRoom((int)(g.px/20),(int)(g.py/20));
    const TownStair *st=&townStairs[room>=0?room:0];
    int c0=upper?st->x0:0,r0=upper?st->y0+HOSP_OFFSET:0;
    int cols=upper?st->x1-st->x0+1:mapCols();
    int rows=upper?st->y1-st->y0+1:currentMap==0?TOWN_ROWS:mapRows();
    const float cell=fminf(192.0f/cols,108.0f/rows);
    float x0=10+((upper||currentMap==DIRT_ROAD_MAP)?(192-cols*cell)*.5f:0),y0=78;
    hudPanel(6,73,308,119,false);
    for(int row=r0;row<r0+rows;row++){
        int col=c0;
        while(col<c0+cols){
            u32 c=mapColor(MAPS[currentMap][row][col],row,col);int end=col+1;
            while(end<c0+cols&&mapColor(MAPS[currentMap][row][end],row,end)==c)end++;
            C2D_DrawRectSolid(x0+(col-c0)*cell,y0+(row-r0)*cell,.2f,(end-col)*cell,cell,c);col=end;
        }
    }
    if(currentMap==0&&!upper){
        const int loc[5][2]={{42,7},{8,29},{37,29},{49,29},{63,9}};
        const u32 colors[5]={0xffe5ae70,0xff79d5a0,0xff65c7e7,0xff63a8f0,0xffd2e5cb};
        for(int i=0;i<5;i++)C2D_DrawRectSolid(x0+loc[i][0]*cell-2,y0+loc[i][1]*cell-2,.23f,5,5,colors[i]);
    }
    int start=loreStartForMap(currentMap);
    if(start>=0)for(int i=start;i<start+loreCountForMap(currentMap);i++){
        if(loreLog(i)->archiveId==4&&!secretRoomOpen)continue;
        const GzLog *log=loreLog(i);
        if(log->r<r0||log->r>=r0+rows||log->c<c0||log->c>=c0+cols)continue;
        C2D_DrawRectSolid(x0+(log->c-c0+.5f)*cell-2,y0+(log->r-r0+.5f)*cell-2,.24f,4,4,archivedLog(i)?hudCol(115,191,143):hudCol(251,211,112));
    }
    if(currentMap==0)for(unsigned i=0;i<TOWN_STAIR_COUNT;i++){
        if(upper&&(int)i!=room)continue;
        int sr=townStairs[i].r+(upper?HOSP_OFFSET:0);
        C2D_DrawRectSolid(x0+(townStairs[i].c-c0+.5f)*cell-2,y0+(sr-r0+.5f)*cell-2,.25f,4,4,hudCol(101,213,206));
    }
    if(routeGateOpen&&routeNext(currentMap)>=0){
        int ec=upper?st->c:routeExitCol(currentMap),er=upper?st->r+HOSP_OFFSET:routeExitRow(currentMap);
        float ex=x0+(ec-c0+.5f)*cell,ey=y0+(er-r0+.5f)*cell;
        routeArrow(ex,ey,upper||routeExitNorth(currentMap)?0:1,upper?1:routeExitNorth(currentMap)?-1:0,7,hudCol(255,225,65),.29f);
    }
    int alive=0,otherFloor=0;
    for(int i=0;i<MAX_ZOMBIES;i++)if(g.zombies[i].active){
        alive++;if(currentMap==0&&townUpperRoom((int)(g.zombies[i].x/20),(int)(g.zombies[i].y/20))!=room)otherFloor++;
    }
    if(g.toSpawn==0&&alive>0&&alive<=3){
        for(int i=0;i<MAX_ZOMBIES;i++)if(g.zombies[i].active&&(currentMap!=0||townUpperRoom((int)(g.zombies[i].x/20),(int)(g.zombies[i].y/20))==room))
            C2D_DrawCircleSolid(x0+(g.zombies[i].x/20-c0)*cell,y0+(g.zombies[i].y/20-r0)*cell,.26f,2.6f,hudCol(241,82,75));
    }
    if(currentMap==DUNGEON_MAP&&g.dungeon.relicOnFloor)C2D_DrawCircleSolid(x0+(DUNGEON_RELIC_X/20-c0)*cell,y0+(DUNGEON_RELIC_Y/20-r0)*cell,.27f,2.5f,hudCol(207,132,250));
    C2D_DrawCircleSolid(x0+(g.px/20-c0)*cell,y0+(g.py/20-r0)*cell,.27f,2.9f,hudCol(255,246,223));
    int lx=207;u32 c=hudCol(211,221,211),gold=hudCol(244,192,98);
    drawText(currentMap==3?"CATHEDRAL":currentMap==1?"YARD MAP":currentMap==0?(upper?(room==0?"HOSPITAL F2":"HOUSE F2"):"TOWN MAP"):currentMap==HIGHWAY_MAP?"HIGHWAY":currentMap==DIRT_ROAD_MAP?"DIRT ROAD":currentMap==FOREST_MAP?"FOREST":currentMap==DUNGEON_MAP?"DUNGEON":"GROUND ZERO",lx,77,.50f,gold);
    drawText("WHITE: YOU",lx,92,.38f,c);
    if(currentMap==0){
        drawText(upper?"TEAL: STAIRS DOWN":"EAST: HOSPITAL",lx,104,.36f,hudCol(151,214,206));
        drawText("GOLD: NOTES",lx,116,.36f,gold);
        char buf[30];snprintf(buf,sizeof buf,"NOTES %d/5",archivedLevelCount(0));drawText(buf,lx,128,.36f,c);
        if(otherFloor&&g.toSpawn==0&&alive<=3){snprintf(buf,sizeof buf,"%s: %d",upper?"ELSEWHERE":"FLOOR 2",otherFloor);drawText(buf,lx,141,.36f,hudCol(241,116,105));}
        else drawText(upper?"TEAL: STAIRS":"TEAL: STAIRS",lx,141,.34f,hudCol(151,214,206));
    }else if(currentMap==1){
        drawText("RUST / BLUE: CARGO",lx,104,.33f,hudCol(190,129,105));
        drawText("GREEN: OFFICE",lx,116,.35f,hudCol(160,213,121));
        drawText("NORTH: DIRT ROAD",lx,128,.33f,hudCol(205,177,121));
    }else if(currentMap==2){
        drawText("GREEN: FALLOUT",lx,104,.34f,hudCol(160,213,121));drawText("YELLOW: LOGS",lx,116,.34f,gold);drawText(secretRoomOpen?"ARCHIVE OPEN":"WAVE 3: ARCHIVE",lx,128,.33f,c);
    }else if(currentMap==DUNGEON_MAP){drawText("THRONE / RITUAL",lx,104,.34f,gold);drawText("JOSH: PROPHET",lx,116,.34f,c);if(g.dungeon.relicOnFloor)drawText("VIOLET: RELIC",lx,128,.34f,hudCol(207,132,250));
    }else if(currentMap==3){drawText("PURPLE: NAVE",lx,104,.34f,hudCol(181,129,213));drawText("YELLOW: LOGS",lx,116,.34f,gold);drawText("WAVE 5: PRIEST",lx,128,.34f,c);}
    if(currentMap==HIGHWAY_MAP){drawText("EAST: YARD",lx,104,.36f,c);drawText("WAVE 3: EXIT",lx,116,.36f,gold);}
    if(currentMap==DIRT_ROAD_MAP){drawText("NORTH: GROUND ZERO",lx,104,.32f,c);drawText("GREEN: FALLOUT",lx,116,.34f,hudCol(160,213,121));drawText("TAN: DIRT TRACK",lx,128,.34f,gold);}
    if(currentMap==FOREST_MAP){drawText("EAST: CATHEDRAL",lx,104,.34f,c);drawText("GREEN: WOODS",lx,116,.34f,hudCol(160,213,121));drawText("TAN: TRAIL",lx,128,.34f,gold);}
    if(routeNext(currentMap)>=0)drawText(routeGateOpen?"YELLOW: EXIT":routeIsTransit(currentMap)?"EXIT: WAVE 3":"EXIT: WAVE 7",lx,141,.34f,gold);
    else if(currentMap!=0)drawText("GOLD  LOOT",lx,141,.39f,gold);
    drawText(g.toSpawn==0&&alive>0&&alive<=3?"RED: LAST INFECTED":currentMap==FOREST_MAP?"DARK: TREES":"GRAY  WALLS",lx,153,.34f,g.toSpawn==0&&alive>0&&alive<=3?hudCol(241,116,105):c);
    hudPanel(204,168,108,23,true);
    drawText("WORLD MAP >",211,175,.42f,gold);
}
static void drawInventory(void){
    char buf[64];u32 white=hudCol(237,235,215),gold=hudCol(244,194,109),muted=hudCol(152,171,170);
    int slots=g.owned[G_RIFT]?4:3,slotWidth=312/slots;
    for(int k=0;k<slots;k++){
        int x=6+k*slotWidth;hudPanel(x,73,slotWidth-3,44,k==(int)g.gun);
        hudGunIcon(k,x+21,78,g.owned[k]?gold:muted);
        drawText(GUNS[k].name,x+5,76,.33f,g.owned[k]?white:muted);
        if(g.owned[k])snprintf(buf,sizeof buf,"%d / %d",g.mag[k],g.ammo[k]);else snprintf(buf,sizeof buf,"LOCKED %d",g.ammo[k]);
        drawText(buf,x+5,105,.32f,g.owned[k]?white:muted);
    }
    hudPanel(6,121,151,32,false);hudArt(ART_MEDKIT,10,123,26);
    snprintf(buf,sizeof buf,"MEDKIT x%d",g.medkits);drawText(buf,45,126,.46f,white);drawText("TAP: +2 LIFE",45,140,.33f,gold);
    hudPanel(163,121,151,32,false);
    C2D_DrawRectSolid(173,130,.3f,24,15,hudCol(207,190,154));C2D_DrawRectSolid(181,130,.31f,8,15,hudCol(154,110,87));
    snprintf(buf,sizeof buf,"BANDAGE x%d",g.bandages);drawText(buf,203,126,.43f,white);drawText("TAP: +1 LIFE",203,140,.33f,gold);
    hudPanel(6,154,308,12,g.cultRelics>0);
    if(g.cultRelics){
        snprintf(buf,sizeof buf,"STORY: CURSED CULT RELIC x%u",g.cultRelics);
        drawText(buf,11,155,.33f,gold);dunRelicSymbol(301,160,.36f,0.50f);
    }else drawText("STORY ITEMS: NONE",11,155,.33f,muted);
    hudPanel(6,167,308,25,false);
    snprintf(buf,sizeof buf,"BAG %d/%d",g.medkits+g.bandages,bagCapacity());drawText(buf,11,168,.40f,gold);
    for(int i=0;i<bagCapacity();i++)hudRect(11+11*i,182,9,5,i<g.medkits+g.bandages?gold:hudCol(68,83,84));
    snprintf(buf,sizeof buf,"DMG +%d",g.damageUpgrade);drawText(buf,94,168,.40f,white);
    drawText(g.silencer?"SILENCER":"NO SILENCER",163,168,.36f,g.silencer?gold:muted);
    drawText(g.quietShoes?"QUIET SHOES":"NORMAL SHOES",232,168,.34f,g.quietShoes?gold:muted);
    if(weaponArtReady&&g.weapon!=W_NONE){
        weaponGradeDraw(0,meleeSprite(g.weapon,true),103,182,.36f,0,.58f,16,16,false,1);
        snprintf(buf,sizeof buf,"MELEE: %s",WEAPONS[g.weapon].name);
        drawText(buf,118,181,.31f,white);
    }
}
/* Page zero is the original index. Nine more pages contain all five
 * recipe slots per page, with parent pairs visible before discovery. */
/* Full-width field cards, two per screen. Tab switches retain independent
 * page positions and never touch the active run or fusion discoveries. */
static void indexCenter(const char *s,float x,float w,float y,float scale,u32 color){
    drawText(s,pixelFontReady?x+(w-pixelTextWidth(s,scale))*.5f:x+4,y,scale,color);
}
static void drawIndex(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169),green=hudCol(160,213,158);
    char buf[64];bool indexFusions=indexCategory==1,cult=indexCategory==2;
    int counts[3]={bestiaryFound(baseRecord,BESTIARY_BASE_COUNT),bestiaryFound(fusionRecord,FUSION_RECIPE_COUNT),bestiaryFound(cultRecord,CULT_COUNT)};
    int totals[3]={BESTIARY_BASE_COUNT,FUSION_RECIPE_COUNT,CULT_COUNT};
    int pages[3]={BESTIARY_BASE_PAGES,BESTIARY_FUSION_PAGES,CULT_PAGES};
    int cur[3]={indexBasePage,indexFusionPage,indexCultPage};
    const char *labels[3]={"INFECTED","FUSIONS","CULT"};
    hudPanel(5,73,28,18,false);hudPanel(287,73,28,18,false);
    indexCenter("<",5,28,75,.58f,gold);indexCenter(">",287,28,75,.58f,gold);
    for(int k=0;k<3;k++){int x=35+k*84;hudPanel(x,73,82,18,indexCategory==k);
        snprintf(buf,sizeof buf,"%s %d/%d",labels[k],cur[k]+1,pages[k]);indexCenter(buf,x,82,75,.34f,indexCategory==k?gold:muted);
        snprintf(buf,sizeof buf,"%d/%d FOUND",counts[k],totals[k]);indexCenter(buf,x,82,83,.31f,white);}
    int page=cur[indexCategory];
    float small=pixelFontReady?.36f:.27f,titleScale=pixelFontReady?.58f:.43f;
    for(int slot=0;slot<BESTIARY_PER_PAGE;slot++){
        int i=cult?page*BESTIARY_PER_PAGE+slot:bestiaryEntry(page,slot,indexFusions);
        if(cult&&i>=CULT_COUNT)continue;
        if(i<0)continue;
        int y=93+slot*51;
        int id=i==FUSION_PARENT_COUNT?Z_COUNT:i;
        const FusionDef *d=indexFusions?fusionDef(i):NULL;
        const BestiaryNotes *n=cult?&cultNotes[i]:indexFusions?&fusionNotes[i]:&baseNotes[i];
        int kills=cult?cultRecord[i]:indexFusions?fusionRecord[i]:baseRecord[i];
        bool found=kills>0;
        hudPanel(6,y,308,50,found);
        C2D_DrawRectSolid(10,y+5,.17f,42,42,hudCol(15,27,31));
        C2D_DrawRectSolid(53,y+5,.18f,1,42,hudCol(63,92,91));
        if(found){
            if(cult&&catArtReady)catGradeDraw(0,11+i,11,y+6,.3f,40,NULL);
            else if(indexFusions&&fusionArtReady)fusionGradeDraw(0,i,11,y+6,.3f,40,NULL);
            else if(indexFusions)hudArt(zombieArt(Z_CONFLUX,i==FUSION_TITAN_ID),11,y+6,40);
            else if(gzArtReady&&(id==Z_LEECH||id==Z_HUSK))gzGradeDraw(0,id==Z_LEECH?14:15,11,y+6,.3f,40,NULL);
            else hudArt(zombieArt(id==Z_COUNT?Z_NORMAL:id,id==Z_COUNT),11,y+6,40);
            drawText(cult?cultNames[i]:indexFusions?d->name:Z_NAMES[id],57,y+3,titleScale,gold);
            snprintf(buf,sizeof buf,"x%d",kills);
            drawText(buf,pixelFontReady?308-pixelTextWidth(buf,small):264,y+6,small,white);
        }else{
            indexCenter("?",10,42,y+14,1.0f,muted);
            drawText("UNDISCOVERED",57,y+3,titleScale,muted);
        }
        if(cult){snprintf(buf,sizeof buf,"RANK %d / PURPLE ORDER",i+1);drawText(buf,57,y+17,small,green);}
        else if(indexFusions){
            snprintf(buf,sizeof buf,"%s%s + %s",i==FUSION_TITAN_ID&&found?"BOSS: ":"",Z_NAMES[d->a],Z_NAMES[d->b]);
            drawText(buf,57,y+17,small,green);
        }else drawText(found?(id==Z_COUNT?"WAVE BOSS":"ORDINARY INFECTED"):"FIELD FILE SEALED",57,y+17,small,green);
        if(found){
            drawText(n->moves,57,y+25,small,white);
            drawText(n->lore1,57,y+33,small,muted);
            drawText(n->lore2,57,y+41,small,muted);
        }else{
            drawText("Defeat this infected to reveal",57,y+29,small,muted);
            drawText("its moves and field report.",57,y+39,small,muted);
        }
    }
}
static void drawIndexMenuBottom(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169);
    hudPanel(5,7,310,62,false);
    drawText("ZOMBIE INDEX",13,12,.79f,gold);
    drawText("LEFT / RIGHT: TURN PAGE",13,34,.39f,white);
    drawText("UP / DOWN OR L / R: CHANGE TAB",13,47,.36f,muted);
    drawIndex();
    hudPanel(5,197,310,36,true);
    indexCenter("B: BACK TO CONTEXT",5,310,210,.58f,gold);
}
static void drawIndexMenuTop(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169),green=hudCol(160,213,158);
    int base=bestiaryFound(baseRecord,BESTIARY_BASE_COUNT),fusion=bestiaryFound(fusionRecord,FUSION_RECIPE_COUNT),cult=bestiaryFound(cultRecord,CULT_COUNT);
    char buf[64];
    C2D_DrawRectSolid(0,0,.01f,400,240,hudCol(13,24,31));
    hudPanel(14,14,372,212,false);
    indexCenter("ZOMBIE ARCADE",14,372,27,.79f,gold);
    indexCenter("INFECTED ARCHIVE",14,372,51,.58f,white);
    snprintf(buf,sizeof buf,"%d / %d DISCOVERED",base+fusion+cult,BESTIARY_BASE_COUNT+FUSION_RECIPE_COUNT+CULT_COUNT);
    indexCenter(buf,14,372,79,.79f,green);
    snprintf(buf,sizeof buf,"ORDINARY INFECTED: %d/%d",base,BESTIARY_BASE_COUNT);
    drawText(buf,32,110,.45f,white);
    hudRect(32,125,336,10,hudCol(49,62,64));
    if(base)C2D_DrawRectSolid(32,125,.23f,336.f*base/BESTIARY_BASE_COUNT,10,gold);
    snprintf(buf,sizeof buf,"REACTOR FUSIONS: %d/%d",fusion,FUSION_RECIPE_COUNT);
    drawText(buf,32,151,.45f,white);
    hudRect(32,166,336,10,hudCol(49,62,64));
    if(fusion)C2D_DrawRectSolid(32,166,.23f,336.f*fusion/FUSION_RECIPE_COUNT,10,green);
    snprintf(buf,sizeof buf,"PURPLE ORDER: %d/%d",cult,CULT_COUNT);drawText(buf,32,184,.45f,white);hudRect(32,199,336,9,hudCol(49,62,64));if(cult)C2D_DrawRectSolid(32,199,.23f,336.f*cult/CULT_COUNT,9,gold);
}
/* Context hub is a menu-only state, never an active run. New lore sections
 * may be added as separate destinations without altering the bestiary. */
static void contextBackButton(const char *label){
    u32 gold=hudCol(244,194,109);
    hudPanel(5,197,310,36,true);
    indexCenter(label,5,310,210,.58f,gold);
}
#include "easter_menu_render.h"
static void drawContextBottom(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169);
    char buf[64];hudPanel(5,7,310,31,false);drawText("CONTEXT",13,14,.79f,gold);
    const char *names[CONTEXT_SECTION_COUNT]={"RECOVERED NOTES","ZOMBIE INDEX","CELESTIALS","LEGACY","TRAVELER'S MAP","EASTER EGGS"};
    for(int i=0;i<CONTEXT_SECTION_COUNT;i++){
        int y=CONTEXT_ROW_Y+i*CONTEXT_ROW_H;bool selected=contextSelection==i;
        hudPanel(5,y,310,CONTEXT_ROW_BOX,selected);hudPanel(12,y+2,32,21,false);
        if(i==0){C2D_DrawRectSolid(20,y+4,.3f,16,20,muted);C2D_DrawRectSolid(22,y+6,.31f,12,16,hudCol(32,47,50));for(int k=0;k<3;k++)C2D_DrawRectSolid(24,y+9+k*4,.32f,8,1,gold);}
        else if(i==1)hudArt(ART_NORMAL0,17,y+3,22);
        else if(i==2){if(divineArtReady&&divineFound(&loreArchive)>0)divineDraw(divineUnlocked(&loreArchive,0)?0:1,17,y+3,.3f,22,NULL);else indexCenter("?",12,32,y+5,.75f,muted);}
        else if(i==3){C2D_DrawRectSolid(17,y+4,.3f,22,20,muted);C2D_DrawRectSolid(19,y+6,.31f,18,16,hudCol(30,40,54));for(int k=0;k<3;k++)C2D_DrawRectSolid(21,y+9+k*4,.32f,k<2?14:9,1,gold);}
        else{C2D_DrawRectSolid(16,y+5,.3f,24,18,muted);C2D_DrawRectSolid(17,y+6,.31f,22,16,hudCol(46,66,49));C2D_DrawLine(20,y+19,gold,27,y+15,gold,1.6f,.32f);C2D_DrawLine(27,y+15,gold,35,y+9,gold,1.6f,.32f);C2D_DrawCircleSolid(35,y+9,.33f,2.5f,gold);}
        drawText(names[i],52,y+2,.49f,selected?gold:white);
        if(i==0)snprintf(buf,sizeof buf,"%d / %d RECORDS",archivedLogCount(),LORE_LOG_COUNT);
        else if(i==1)snprintf(buf,sizeof buf,"%d / %d PROFILES",bestiaryFound(baseRecord,BESTIARY_BASE_COUNT)+bestiaryFound(fusionRecord,FUSION_RECIPE_COUNT)+bestiaryFound(cultRecord,CULT_COUNT),BESTIARY_BASE_COUNT+FUSION_RECIPE_COUNT+CULT_COUNT);
        else if(i==2)snprintf(buf,sizeof buf,"%d / %d PROFILES",divineFound(&loreArchive),DIVINE_COUNT);
        else if(i==3)snprintf(buf,sizeof buf,"V0.0 - V%.1f  |  %d ENTRIES",legacyDisplayVersion(LEGACY_COUNT-1),LEGACY_COUNT);
        else if(i==5)snprintf(buf,sizeof buf,"%d / %d DISCOVERIES",eggCount(&eggs),E_COUNT);
        else snprintf(buf,sizeof buf,"%d / %u LOCATIONS VISITED",travelVisitedCount(&travelArchive),(unsigned)TRAVEL_PLACE_COUNT);
        drawText(buf,52,y+14,.34f,white);
        if(selected)drawText(">",294,y+7,.58f,gold);
    }
    contextBackButton("B: BACK TO MAIN MENU");
}
static void drawContextTop(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169),green=hudCol(160,213,158);
    int counts[3]={archivedLogCount(),bestiaryFound(baseRecord,BESTIARY_BASE_COUNT)+bestiaryFound(fusionRecord,FUSION_RECIPE_COUNT)+bestiaryFound(cultRecord,CULT_COUNT),divineFound(&loreArchive)};
    int totals[3]={LORE_LOG_COUNT,BESTIARY_BASE_COUNT+FUSION_RECIPE_COUNT+CULT_COUNT,DIVINE_COUNT};
    const char *names[3]={"RECOVERED NOTES","ZOMBIE INDEX","CELESTIALS"};
    char buf[64];C2D_DrawRectSolid(0,0,.01f,400,240,hudCol(13,24,31));hudPanel(14,14,372,212,false);
    indexCenter("ZOMBIE ARCADE",14,372,23,.79f,gold);indexCenter("CONTEXT ARCHIVE",14,372,44,.58f,white);
    for(int i=0;i<3;i++){
        int y=69+i*34;snprintf(buf,sizeof buf,"%s: %d / %d",names[i],counts[i],totals[i]);drawText(buf,32,y,.49f,white);
        hudRect(32,y+15,336,7,hudCol(49,62,64));
        if(counts[i])C2D_DrawRectSolid(32,y+15,.23f,336.f*counts[i]/totals[i],7,i==0?gold:green);
    }
    snprintf(buf,sizeof buf,"LEGACY: %d HISTORICAL ENTRIES",LEGACY_COUNT);drawText(buf,32,174,.49f,gold);
    snprintf(buf,sizeof buf,"TRAVELER'S MAP: %d / %u LOCATIONS",travelVisitedCount(&travelArchive),(unsigned)TRAVEL_PLACE_COUNT);drawText(buf,32,195,.42f,muted);
}
#include "legacy_render.h"
#include "traveler_map_render.h"
static void drawNotesBottom(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169),green=hudCol(160,213,158);
    char buf[96];
    int page=contextNoteSelection/CONTEXT_NOTE_PER_PAGE;
    int pages=(LORE_LOG_COUNT+CONTEXT_NOTE_PER_PAGE-1)/CONTEXT_NOTE_PER_PAGE;
    hudPanel(5,7,310,42,false);
    drawText("STORY TIMELINE",13,12,.79f,gold);
    hudPanel(247,9,30,25,page>0);indexCenter("<",247,30,13,.58f,page>0?gold:muted);
    hudPanel(280,9,30,25,page+1<pages);indexCenter(">",280,30,13,.58f,page+1<pages?gold:muted);
    snprintf(buf,sizeof buf,"%d/%d RECOVERED | PAGE %d/%d",archivedLogCount(),LORE_LOG_COUNT,page+1,pages);
    drawText(buf,13,34,.36f,white);
    for(int slot=0;slot<CONTEXT_NOTE_PER_PAGE;slot++){
        int pos=page*CONTEXT_NOTE_PER_PAGE+slot,y=54+slot*27;
        int i=loreTimelineIndex(pos);
        if(i<0)break;
        bool found=archivedLog(i),selected=pos==contextNoteSelection;
        hudPanel(5,y,310,25,selected);
        C2D_DrawRectSolid(12,y+7,.3f,12,12,found?green:muted);
        if(!found)C2D_DrawRectSolid(14,y+9,.31f,8,8,hudCol(32,47,50));
        snprintf(buf,sizeof buf,"%02d / %s",pos+1,found?loreLog(i)->title:"UNRECOVERED RECORD");
        float scale=pixelFontReady&&pixelTextWidth(buf,.58f)>268?.46f:.58f;
        drawText(buf,31,y+5,scale,selected?gold:found?white:muted);
    }
    contextBackButton("B: BACK TO CONTEXT");
}
static void drawNotesTop(void){
    int i=loreTimelineIndex(contextNoteSelection);
    if(i<0)return;
    char buf[96];
    if(archivedLog(i)){
        snprintf(buf,sizeof buf,"STORY %02d/%02d | UP/DOWN: NEXT NOTE",contextNoteSelection+1,LORE_LOG_COUNT);
        drawLoreRecord(i,buf);
        return;
    }
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169);
    C2D_DrawRectSolid(0,0,.01f,400,240,hudCol(13,24,31));
    hudPanel(14,14,372,212,false);
    snprintf(buf,sizeof buf,"STORY RECORD %02d/%02d",contextNoteSelection+1,LORE_LOG_COUNT);
    indexCenter(buf,14,372,28,.58f,white);
    indexCenter(loreMapName(loreMapForIndex(i)),14,372,53,.49f,muted);
    indexCenter("RECORD UNRECOVERED",14,372,99,.79f,gold);
    indexCenter(loreMapForIndex(i)==0?"Find and read its handwritten note":"Find and read its field terminal",14,372,136,.46f,muted);
    indexCenter("to unlock this record.",14,372,151,.46f,muted);
    indexCenter("UP/DOWN: NEXT NOTE",14,372,195,.46f,muted);
}
static void drawDivineBottom(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169);
    char buf[64];hudPanel(5,7,310,31,false);
    drawText("CELESTIALS",13,14,.79f,gold);
    snprintf(buf,sizeof buf,"%d/%d",divineFound(&loreArchive),DIVINE_COUNT);
    drawText(buf,275,15,.58f,white);
    for(int i=0;i<DIVINE_COUNT;i++){
        int y=45+i*70;bool found=divineUnlocked(&loreArchive,i);
        hudPanel(5,y,310,64,divineSelection==i);
        hudPanel(12,y+5,55,54,false);
        if(found&&divineArtReady)divineDraw(i,12,y+5,.3f,54,NULL);
        else indexCenter("?",12,55,y+18,1.f,muted);
        drawText(found?divineProfiles[i].name:"UNRECOVERED PROFILE",74,y+9,.58f,found?gold:muted);
        drawText(found?divineProfiles[i].role:"READ THE RELATED LORE RECORD",74,y+29,.36f,white);
        drawText(found?"SELECT TO VIEW PROFILE":"PROFILE LOCKED",74,y+44,.36f,muted);
    }
    contextBackButton("B: BACK TO CONTEXT");
}
static void drawDivineTop(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169);
    bool found=divineUnlocked(&loreArchive,divineSelection);
    const DivineProfile *p=&divineProfiles[divineSelection];
    C2D_DrawRectSolid(0,0,.01f,400,240,hudCol(13,24,31));
    hudPanel(14,14,372,212,false);
    if(!found){
        indexCenter("CELESTIAL ARCHIVE",14,372,30,.79f,gold);
        indexCenter("PROFILE UNRECOVERED",14,372,99,.79f,muted);
        indexCenter("Recover the related Ground Zero",14,372,143,.46f,white);
        indexCenter("lore record to unlock this profile.",14,372,159,.46f,white);
        return;
    }
    indexCenter(p->name,14,372,26,.79f,gold);
    indexCenter(p->role,14,372,49,.58f,white);
    hudPanel(22,72,155,142,false);
    if(divineArtReady)divineDraw(divineSelection,24,73,.3f,140,NULL);
    else indexCenter("?",22,155,122,1.3f,muted);
    for(int i=0;i<6&&p->lines[i];i++)drawText(p->lines[i],184,85+i*19,.46f,white);
    drawText("CONTEXT / CELESTIALS",184,196,.36f,muted);
}
static void drawStatusPanel(void){
    u32 white=hudCol(235,233,211),gold=hudCol(244,194,109),muted=hudCol(154,181,180),green=hudCol(115,207,157);
    char buf[64];hudPanel(6,73,90,119,false);
    if(hasSkill(SK_ASCENDED)){
        hudArt(ART_PLAYER0_0,25,75,52);
        if(g.saiygen.stage)drawSaiygenHair(51,105,52.f/28,0,1,g.saiygen.stage);
        drawSaiygenGauge();
    }else hudArt(ART_PLAYER0_0,14,77,73);
    drawText("SURVIVOR",15,151,.45f,gold);
    snprintf(buf,sizeof buf,"COMBO x%d",multiplier());drawText(buf,12,168,.38f,white);
    drawText(g.shield?"SHIELDED":WEAPONS[g.weapon].name,12,182,.33f,g.shield?green:muted);
    hudPanel(101,73,213,43,false);
    int alive=0,alert=0;for(int i=0;i<MAX_ZOMBIES;i++)if(g.zombies[i].active){alive++;if(g.zombies[i].alerted)alert++;}
    snprintf(buf,sizeof buf,"INFECTED: %d",alive+g.toSpawn);drawText(buf,108,77,.47f,white);
    drawText(g.toSpawn==0&&alive>0&&alive<=3?"LAST INFECTED: CHECK MAP":alert?"THREAT: ALERTED":"THREAT: QUIET",108,97,.40f,alert?hudCol(242,116,91):green);
    hudPanel(101,120,213,35,false);
    snprintf(buf,sizeof buf,"%s  /  %s",weatherName(),LIGHT_GRADES[lightMix<.5f?lightA:lightB]);
    drawText(buf,108,124,.43f,gold);
    drawText(g.flashlight?"LIGHT ON":"LIGHT OFF",108,141,.35f,g.flashlight?green:hudCol(242,116,91));
    if(routeGateOpen)drawText("EXIT OPEN",242,141,.35f,hudCol(255,224,58));
    else if(powerOut())drawText("BLACKOUT",242,141,.35f,hudCol(241,123,92));
    hudPanel(101,159,213,33,false);
    if(hasShelter()&&safeBarricaded){
        snprintf(buf,sizeof buf,"BARRICADE %d%%",(int)(100*barricadeHp/barricadeCapacity()));drawText(buf,108,161,.39f,green);
        if(safeInterior((int)(g.px/20),(int)(g.py/20))){snprintf(buf,sizeof buf,g.safeRestWave==g.wave?"RESTED":"REST %.0f/4s",g.safeRest);drawText(buf,232,162,.32f,green);}
        hudRect(108,179,190,6,hudCol(60,70,71));C2D_DrawRectSolid(108,179,.23f,190*clampf(barricadeHp/barricadeCapacity(),0,1),6,green);
    }else{
        int shown=0;
        for(int i=0;i<PU_COUNT&&shown<2;i++)if(isTimed(i)&&g.timer[i]>0){snprintf(buf,sizeof buf,"%s %ds",PU_NAME[i],(int)ceilf(g.timer[i]));drawText(buf,108,162+shown*13,.37f,puColor(i,255));shown++;}
        if(!shown) {
            if(currentMap==1){drawText(secretRoomOpen?"LOCKUP OPEN: DISPATCH":"LOCKUP OPENS WAVE 3",108,162,.36f,gold);drawText("RAILS: LOUD WITHOUT SHOES",108,178,.34f,muted);}
            else if(currentMap==HIGHWAY_MAP){drawText("HIGHWAY TO THE YARD",108,162,.39f,gold);drawText(routeGateOpen?"EXIT OPEN: EAST":"EXIT OPENS WAVE 3",108,178,.36f,muted);}
            else if(currentMap==FOREST_MAP){drawText("FOREST TO CATHEDRAL",108,162,.39f,gold);drawText(routeGateOpen?"EXIT OPEN: EAST":"EXIT OPENS WAVE 3",108,178,.36f,muted);}
            else if(currentMap==DIRT_ROAD_MAP){drawText("DIRT ROAD TO GROUND ZERO",108,162,.36f,gold);drawText(routeGateOpen?"EXIT OPEN: NORTH":"EXIT OPENS WAVE 3",108,178,.36f,muted);}
            else if(currentMap==DUNGEON_MAP){drawText(g.dungeon.phase==DUNGEON_DONE?"JOSH DEFEATED":"JOSH / THE PROPHET",108,162,.39f,gold);drawText(g.dungeon.rescued?"SCOTT: RESCUED":g.dungeon.phase==DUNGEON_FIGHT1?"SCOTT: NOT RESCUED":"DUNGEON ENCOUNTER",108,178,.34f,muted);}
            else if(currentMap>=2){snprintf(buf,sizeof buf,"LOGS: %d/5",archivedLevelCount(currentMap));drawText(buf,108,162,.39f,gold);drawText(currentMap==3?"PURPLE ORDER":secretRoomOpen?"ARCHIVE UNSEALED":"ARCHIVE OPENS WAVE 3",108,178,.34f,muted);}
            else{snprintf(buf,sizeof buf,"TOWN NOTES: %d/5",archivedLevelCount(0));drawText(buf,108,162,.39f,gold);drawText(playerUpper()?(townUpperRoom((int)(g.px/20),(int)(g.py/20))==0?"HOSPITAL / FLOOR 2":"HOUSE / FLOOR 2"):hospitalInside((int)(g.px/20),(int)(g.py/20))?"HOSPITAL / FLOOR 1":"HOSPITAL: EAST DISTRICT",108,178,.34f,muted);}
        }
    }
}
#include "boot_render.h"
#include "travel_render.h"
#include "dungeon_cinematic.h"
static int measuredFps=0;
static void drawBottom(void){
    if(g.state==ST_SKILLS){drawSkillsBottom();return;}
    if(g.state==ST_EGGS||g.state==ST_EGG_FOUND){drawEggBottom();return;}
    if(g.state==ST_WAVE_REWARD){drawRewardBottom();return;}
    if(g.state==ST_BOOT){drawBootBottom();return;}
    if(g.state==ST_LOADING){drawTravelBottom();return;}
    if(g.state==ST_DUNGEON_INTRO||g.state==ST_DUNGEON_CHOICE||g.state==ST_DUNGEON_SHIFT||g.state==ST_DUNGEON_MID||g.state==ST_DUNGEON_END){dunSceneBottom();return;}
    if(g.state==ST_DEATH||g.state==ST_LOG){drawStoryBottom();return;}
    if(g.state==ST_TITLE||g.state==ST_PAUSE||g.state==ST_SETTINGS||g.state==ST_CONFIRM_NEW){drawRusticMenuBottom();return;}
    terminalBg();
    if(g.state==ST_INDEX){drawIndexMenuBottom();return;}
    if(g.state==ST_CONTEXT){drawContextBottom();return;}
    if(g.state==ST_NOTES){drawNotesBottom();return;}
    if(g.state==ST_DIVINE){drawDivineBottom();return;}
    if(g.state==ST_LEGACY){drawLegacyBottom();return;}
    if(g.state==ST_WORLD_MAP){drawTravelerBottom();return;}
    if(g.state!=ST_PLAY){drawMenus();return;}
    char buf[64];u32 white=hudCol(235,233,211),gold=hudCol(245,195,105),muted=hudCol(151,176,177);
    hudPanel(5,5,310,30,false);
    drawText(districtName(),10,8,.45f,gold);
    int goal=routeUnlockWave(currentMap);
    if(!goal)goal=7; // dungeon: survival milestone, no onward exit
    bool unlocked=routeGateOpen;
    int shownWave=g.wave>0?g.wave:1;
    if(currentMap==DUNGEON_MAP&&g.dungeon.phase!=DUNGEON_DONE)snprintf(buf,sizeof buf,"BOSS FIGHT");
    else if(g.wave>goal)snprintf(buf,sizeof buf,"WAVE %d",shownWave);
    else snprintf(buf,sizeof buf,"WAVE %d/%d",shownWave,goal);
    u32 waveCol=rushWave(g.wave)?hudCol(250,121,85):unlocked?hudCol(115,207,157):gold;
    drawText(buf,312-pixelTextWidth(buf,.39f),7,.39f,waveCol);
    /* All HUD tabs retain the tracker, capped once the gate is available. */
    if(currentMap!=DUNGEON_MAP||g.dungeon.phase==DUNGEON_DONE){
        for(int i=0;i<goal;i++){float width=74.f/goal;hudRect(238+i*width,16,width-1,3,i<g.wave?waveCol:hudCol(65,58,63));}
        if(rushWave(g.wave))drawText(unlocked?"RUSH / EXIT OPEN":"RUSH WAVE",168,21,.32f,waveCol);else if(unlocked)drawText("EXIT UNLOCKED",175,21,.32f,waveCol);
    }
    snprintf(buf,sizeof buf,"SCORE %d  BEST %d",g.score,save.entries[0].score);drawText(buf,10,21,.39f,white);
    if(measuredFps>0){snprintf(buf,sizeof buf,"%d FPS",measuredFps);drawText(buf,263,21,.36f,muted);}
    hudPanel(5,38,116,31,false);drawText("LIFE",10,41,.37f,white);
    for(int i=0;i<5;i++){u32 c=i<g.lives?hudCol(213,83,76):hudCol(65,58,63);hudRect(10+21*i,55,18,9,c);if(i<g.lives)C2D_DrawRectSolid(11+21*i,56,.23f,16,2,hudCol(244,135,111));}
    hudPanel(125,38,107,31,g.reloadT>0);
    snprintf(buf,sizeof buf,"%s %d/%d",GUNS[g.gun].name,g.mag[g.gun],g.ammo[g.gun]);drawText(buf,130,41,.41f,white);
    hudRect(130,56,96,7,hudCol(68,75,75));if(g.mag[g.gun]>0)C2D_DrawRectSolid(130,56,.23f,96.0f*g.mag[g.gun]/GUNS[g.gun].mag,7,g.reloadT>0?hudCol(218,151,72):gold);
    int nearbyDrop=nearestPickup(32);
    bool interact=nearEgg()>=0||nearHospitalStair()||nearbyDrop>=0||nearLore()>=0||nearSafeDoor()||nearestCrate(NULL,NULL);
    hudPanel(236,38,79,31,interact);
#ifdef ZA_PC
    drawText("E",242,41,.46f,interact?gold:muted);
#else
    drawText("UP",242,41,.46f,interact?gold:muted);
#endif
    drawText(nearHospitalStair()?"STAIRS":nearbyDrop>=0?"PICK UP":nearEgg()>=0?"INSPECT":nearLore()>=0?"READ":nearSafeDoor()?"DOOR":"SEARCH",250,53,.35f,white);
    switch(bottomTab){case 1:drawInventory();break;case 2:drawMapPanel();break;case 3:drawIndex();break;case 4:drawGearPanel();break;default:drawStatusPanel();break;}
    const char *labels[5]={"STATUS","ITEMS","MAP","INDEX","GEAR"};
    for(int i=0;i<5;i++){int x=4+i*63;hudPanel(x,197,60,36,bottomTab==i);
        u32 c=bottomTab==i?gold:muted;
        if(i==0){C2D_DrawRectSolid(x+31,203,.3f,14,4,c);C2D_DrawRectSolid(x+36,198,.3f,4,14,c);}
        if(i==1){C2D_DrawRectSolid(x+29,201,.3f,16,11,c);C2D_DrawRectSolid(x+33,198,.3f,8,4,c);}
        if(i==2){C2D_DrawRectSolid(x+29,200,.3f,16,13,c);C2D_DrawRectSolid(x+32,203,.31f,10,7,hudCol(38,55,61));}
        if(i==3){C2D_DrawRectSolid(x+29,201,.3f,17,12,c);C2D_DrawRectSolid(x+32,204,.31f,4,6,hudCol(38,55,61));C2D_DrawRectSolid(x+39,204,.31f,4,6,hudCol(38,55,61));}
        if(i==4)C2D_DrawCircleSolid(x+30,206,.3f,6,c);
        drawText(labels[i],pixelFontReady?x+(60-pixelTextWidth(labels[i],.42f))*.5f:x+10,216,.42f,bottomTab==i?gold:white);
    }
}

static void drawTopScene(C3D_RenderTarget *target,float eye){
    fxWorld=false;fxRaisedTile=false;fxEye=eye;
    C2D_TargetClear(target,C2D_Color32(25,25,35,255));
    C2D_SceneBegin(target);
    if(g.state==ST_BOOT)drawBootTop();
    else if(g.state==ST_LOADING)drawTravelTop();
    else if(g.state==ST_DUNGEON_INTRO||g.state==ST_DUNGEON_CHOICE)dunIntroTop();
    else if(g.state==ST_DUNGEON_MID)dunMidTop();
    else if(g.state==ST_DUNGEON_SHIFT)dunShiftTop();
    else if(g.state==ST_DUNGEON_END)dunEndTop();
    else if(g.state==ST_SKILLS)drawSkillsTop();
    else if(g.state==ST_EGGS||g.state==ST_EGG_FOUND)drawEggTop();
    else if(g.state==ST_WAVE_REWARD)drawRewardTop();
    else if(g.state==ST_PLAY||g.state==ST_PAUSE)drawArena();
    else if(g.state==ST_DEATH)drawDeathScreen();
    else if(g.state==ST_LOG)drawLoreScreen();
    else if(g.state==ST_OVER)drawLeaderboard();
    else if(g.state==ST_INDEX)drawIndexMenuTop();
    else if(g.state==ST_CONTEXT)drawContextTop();
    else if(g.state==ST_NOTES)drawNotesTop();
    else if(g.state==ST_DIVINE)drawDivineTop();
    else if(g.state==ST_LEGACY)drawLegacyTop();
    else if(g.state==ST_WORLD_MAP)drawTravelerTop();
    else if(g.state==ST_SETTINGS)drawRusticSettingsTop();
    else drawRusticTitleTop();
}

static void openSettings(State from){settingsReturn=from;settingsSelection=0;g.state=ST_SETTINGS;}
static void closeSettings(void){g.state=settingsReturn;audioPlaySfx(SFX_MENU_CONFIRM);}
static void applySetting(int item){
    switch(item){
    case SET_MODE:survivalMode=!survivalMode;break;
    case SET_SOUND:toggleSound();break;
    case SET_LIGHT:lightingMode=(LightingMode)((lightingMode+1)%LIGHT_COUNT);break;
    case SET_GRAPHICS:enhancedGraphics=!enhancedGraphics;saveGraphicsPrefs();break;
    case SET_DISPLAY:
#ifdef ZA_PC
        pcToggleFullscreen();
#else
        stereoEnabled=!stereoEnabled;saveGraphicsPrefs();
#endif
        break;
    case SET_COMBAT:toggleCombatEffects();break;
    case SET_SEASON:stepSeason();break;
    case SET_DIFFICULTY:progression.difficulty=(progression.difficulty+1)%DIFF_COUNT;progressDirty=true;saveProgress();break;
    default:return;
    }
    audioPlaySfx(SFX_MENU_CONFIRM);
}
static void stepSelectedLevel(void){
    selectedLevel=selectedLevel==3?DUNGEON_MAP:selectedLevel==DUNGEON_MAP?0:selectedLevel+1;
}

int main(void) {
    gfxInitDefault();
    bool isNew=false;APT_CheckNew3DS(&isNew);loadGraphicsPrefs(isNew);
#ifndef ZA_PC
    // Use the New 3DS's normal enhanced CPU mode; Old 3DS is unchanged.
    if(isNew)osSetSpeedupEnable(true);
#endif
    // Two-eye rendering requires additional command/vertex budget. The
    // standard quality mode uses a smaller night mesh and no extra shadows.
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE*2);
    C2D_Init(8192);
    C2D_Prepare();
    fxInitLightMasks();
    artReady=initArt();
    yardArtReady=artReady&&initYardArt();
    gzArtReady=initGroundZeroArt();dirtArtReady=initDirtRoadArt();forestArtReady=initForestArt();catArtReady=initCathedralArt();hospitalArtReady=initHospitalArt();
    divineArtReady=initDivineArt();
    legacyArtReady=initLegacyArt();
    travelerMapReady=initTravelerMap();
    fusionArtReady=initFusionArt();
    weaponArtReady=initWeaponArt();
    spriteExtraReady=initSpriteExtra();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *right = NULL; // allocated only when actual stereoscopic output is needed
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(2048);
    pixelFontReady=initPixelFont();
    srand((unsigned)svcGetSystemTick());

    // C-Stick is provided by IRRST on New 3DS. Old 3DS returns failure;
    // keep ABXY shooting available there without reading an uninitialized handle.
    bool cstickAvailable = R_SUCCEEDED(irrstInit());

    buildMaps();
    loadSave();
    progressLoad(PROGRESS_PATH,&progression);
    eggLoad(EGG_SAVE_PATH,&eggs);
    hasCheckpoint=runLoad(RUN_SAVE_PATH,&checkpoint);
    loadFusionRecord();
    bestiaryBaseLoad(BASE_INDEX_SAVE_PATH,baseRecord);loadCultRecord();
    contextLoad(CONTEXT_SAVE_PATH,&loreArchive);
    travelLoad(TRAVEL_SAVE_PATH,&travelArchive);
    loadSoundPref();
    seasonMode=seasonPrefLoad(SEASON_PREF_PATH);refreshSeason();
    combatEffectsEnabled=combatPrefLoad(COMBAT_PREF_PATH);
    audioInit();
    audioSetMusic(MUSIC_BOOT);
    audioSetEnabled(soundEnabled);
    resetRunAt(selectedLevel); // setup only: do not record a visit until a player actually starts
    g.state = ST_BOOT;
    bootElapsed=0;

#ifdef ZA_PC
    if(pcSmokeRequested()){
        seasonMode=SEASON_DISABLED;seasonActive=SEASON_NONE;
        if(!artReady||!yardArtReady||!gzArtReady||!dirtArtReady||!forestArtReady||!catArtReady||!hospitalArtReady||!divineArtReady||!legacyArtReady||!travelerMapReady||!fusionArtReady||!weaponArtReady||!spriteExtraReady||!pixelFontReady||!fxMaskReady||!fxSoftReady){fprintf(stderr,"Atlas or light mask failed to load\n");return 2;}
        TravelArchive savedTravel=travelArchive;travelArchive=travelEmpty();
        progression=(Progression){.difficulty=DIFF_NORMAL,.points=20};
        if(!skillPurchase(&progression,SK_SPEED)||!skillPurchase(&progression,SK_PRECISION)||
           !skillPurchase(&progression,SK_RELOAD)||!skillPurchase(&progression,SK_ARSENAL)||
           !skillPurchase(&progression,SK_BLAST)||!skillPurchase(&progression,SK_FORTIFY))return 122;
        resetRunAt(0);if(!hasSkill(SK_SPEED)||!hasSkill(SK_ARSENAL)||barricadeCapacity()!=110)return 123;
        setupWave(4);g.toSpawn=0;g.waveDelay=0;unsigned pts=progression.points;
        update(1.f/60,0,(circlePosition){0,0},(circlePosition){0,0});
        if(g.state!=ST_WAVE_REWARD||progression.points!=pts+1)return 124;
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        chooseWaveReward(2);if(g.state!=ST_PLAY||g.wave!=5||!g.materials||g.timer[PU_SPEED]<=0)return 125;
        if(!spawnZombie()||!g.zombies[0].alerted)return 126;
        g.projectorEnergy=500;g.blastCharges=2;useGear(0);if(g.projectorEnergy!=495)return 127;
        RunCheckpoint gearSave=snapshotRun();restoreRun(&gearSave);
        if(g.projectorEnergy!=495||g.blastCharges!=2||g.materials!=1||g.wave!=5)return 128;
        bottomTab=4;
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        for(int branch=0;branch<3;branch++){skillBranch=branch;skillSelection=0;g.state=ST_SKILLS;
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);}
        // v82: exercise real map geometry and every new discovery screen.
        EasterArchive oldEggs=eggs;eggs=(EasterArchive){0};
        for(int id=0;id<E_COUNT;id++){
            if(eggDefs[id].col<0)continue;
            resetRunAt(eggDefs[id].map);setupWave(3);refreshPaths(0);
            int c,r;if(!eggPosition(id,&c,&r)||pathDist[r][c]==65535){fprintf(stderr,"Secret %d is unreachable\n",id);return 130;}
            g.px=c*20+10;g.py=r*20+10;updateCamera();
            if(nearEgg()!=id||!interactEgg()||!eggHas(&eggs,id)){fprintf(stderr,"Secret %d cannot be discovered\n",id);return 131;}
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        if(!eggOrbs(&eggs)||skillBranchCount()!=4||!eggHas(&eggs,E_EMBER))return 132;
        progression.points=100;for(int id=SK_SPIRIT;id<SK_COUNT;id++)if(!skillPurchase(&progression,id))return 133;
        resetRunAt(0);g.owned[G_RIFT]=true;g.mag[G_RIFT]=20;g.ammo[G_RIFT]=8;g.gun=G_RIFT;discoverEgg(E_RIFT);discoverEgg(E_HERO);eggs.skin=1;
        g.lives=5;loseLife();loseLife();if(g.saiygen.gauge!=100)return 134;
        for(int stage=1;stage<=3;stage++){
            eggs.mastery1=stage>=2?10:0;eggs.mastery2=stage>=3?25:0;
            g.saiygen=(SaiygenRun){.gauge=100};trySaiygen();if(g.saiygen.stage!=(unsigned)stage)return 135;
            g.fireCd=0;fireGun(0);if(!g.bullets[0].rift)return 136;
            memset(g.bullets,0,sizeof g.bullets);g.weapon=W_SHIELD;g.swingT=.1f;
            bottomTab=0;C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            g.swingT=0;bottomTab=1;C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        RunCheckpoint riftSave=snapshotRun();restoreRun(&riftSave);if(g.gun!=G_RIFT||g.mag[G_RIFT]!=17||g.ammo[G_RIFT]!=8)return 137;
        g.state=ST_SKILLS;skillBranch=3;skillSelection=5;C3D_FrameBegin(0);drawTopScene(top,0);C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        for(int i=0;i<E_COUNT;i++){eggSelection=i;g.state=ST_EGGS;C3D_FrameBegin(0);drawTopScene(top,0);C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);}
        eggs=oldEggs;eggsDirty=false;skillBranch=skillSelection=0;
        puts("v82: all map secrets reachable, 4th skill branch, 3 stages, Rift Ray state/shot, discovery and inventory screens passed.");
        progression=(Progression){.difficulty=DIFF_NORMAL};progressDirty=false;
        puts("v80: permanent skills, reward screen, Rush wave, gear inventory/checkpoint, all three skill branches rendered.");
        // Round checkpoint integration: never overwrite a real player save.
        RunCheckpoint originalSave=checkpoint;
        const char *testSave=pcSavePath("zombiearcade.smoke.run");
        char testRunPath[2048];snprintf(testRunPath,sizeof testRunPath,"%s",testSave);
        if(!runDelete(testRunPath))return 111;
        bool oldFx=combatEffectsEnabled;combatEffectsEnabled=true;
        for(int m=0;m<7;m++){
            resetRunAt(m);int target=routeUnlockWave(m);setupWave(target);
            g.owned[G_SHOTGUN]=true;g.gun=G_SHOTGUN;g.mag[G_SHOTGUN]=2;g.ammo[G_SHOTGUN]=13;
            g.medkits=2;g.bandages=3;g.damageUpgrade=2;g.quietShoes=true;g.cultRelics=1;
            g.toSpawn=1;g.zombies[0].active=true;g.bullets[0].active=true;g.lives=1;g.score=1234;
            RunCheckpoint snap=snapshotRun(),disk;
            if(!runStore(testRunPath,snap)||!runLoad(testRunPath,&disk))return 112;
            restoreRun(&disk);
            if(currentMap!=m||g.wave!=target||!routeGateOpen||g.toSpawn!=waveEnemyCount(target,g.level,g.survival)||
               g.zombies[0].active||g.bullets[0].active||g.score!=0||g.medkits!=2||g.bandages!=3||g.gun!=G_SHOTGUN||
               g.mag[G_SHOTGUN]!=2||g.ammo[G_SHOTGUN]!=13||g.damageUpgrade!=2||!g.quietShoes||g.cultRelics!=1)return 113;
            g.ammo[G_PISTOL]=10;g.ammo[G_SMG]=3;
            dropAmmo(g.px,g.py,G_SHOTGUN);int pick=nearestPickup(32);
            if(pick<0||!pickupReachable(&g.pickups[pick],22)||!collectPickup(&g.pickups[pick])||
               g.ammo[G_SHOTGUN]!=15||g.ammo[G_PISTOL]!=10||g.ammo[G_SMG]!=3||g.pickups[pick].active)return 114;
            dropRareWeapon(g.px,g.py);pick=nearestPickup(32);
            if(pick<0||!collectPickup(&g.pickups[pick])||g.pickups[pick].active)return 115;
            ketchupEmit(&ketchupFX,g.px,g.py,true,mapBlocked);ketchupTick(&ketchupFX,1.f/60,mapBlocked);
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            checkpoint=disk;hasCheckpoint=true;g.state=ST_PAUSE;pauseSelection=PAUSE_SAVE;
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            g.state=ST_TITLE;menuSelection=MENU_CONTINUE;
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            requestNewRun(m,ST_TITLE);if(g.state!=ST_CONFIRM_NEW||confirmYes)return 116;
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        resetRunAt(DUNGEON_MAP);dungeonBegin();dungeonOffer();dungeonSelectRescue(true);
        g.dungeonRelicClaimed=true;g.cultRelics=1;g.ammo[G_PISTOL]=7;
        RunCheckpoint bossSave=snapshotRun();restoreRun(&bossSave);
        if(g.dungeon.phase!=DUNGEON_FIGHT1||!g.dungeon.rescued||g.ammo[G_PISTOL]!=7||
           !g.dungeonRelicClaimed||g.cultRelics!=1||g.zombies[0].hp!=JOSH_FIRST_HP)return 117;
        dungeonStoryMid(&g.dungeon);dungeonFinishMid();if(g.dungeon.relicOnFloor)return 118;
        g.dungeon.phase=DUNGEON_DONE;setupWave(3);bossSave=snapshotRun();restoreRun(&bossSave);
        if(g.dungeon.phase!=DUNGEON_DONE||g.zombies[0].active||g.wave!=3||
           g.toSpawn!=waveEnemyCount(3,g.level,g.survival)||!ketchupFX.boss[0].permanent)return 119;
        enterStage(0,false);if(ketchupFX.boss[0].permanent)return 120;
        if(!runDelete(testRunPath))return 121;
        puts("v79: seven fresh-wave round trips, all three ammo pools, reachable pickup, menus, rescue/relic choice and persistent dungeon marks passed.");
        hasCheckpoint=false;checkpoint=originalSave;combatEffectsEnabled=oldFx;
        travelArchive=travelEmpty();selectedLevel=0;resetRunAt(0);g.state=ST_BOOT;menuSelection=pauseSelection=0;
        // Empty Context map before the first run: no fabricated current location.
        openTravelerMap(ST_CONTEXT);
        if(travelerMarkerMap()!=TRAVEL_NO_LOCATION||travelVisitedCount(&travelArchive)!=0){fprintf(stderr,"Empty map has false visit\n");return 24;}
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        closeTravelerMap();g.state=ST_BOOT;
        // Sample each animated card and the exact automatic/skip boundaries.
        pcSetSceneLabel("STARTUP");
        const float bootSamples[]={0,.8f,1.5f,2.45f,3.4f,4.85f,5.8f,7.4f,8.f};
        for(unsigned i=0;i<sizeof bootSamples/sizeof bootSamples[0];i++){
            bootElapsed=bootSamples[i];g.state=ST_BOOT;BootFrame f=bootFrame(bootElapsed);
            if(f.card<0||f.card>2||f.fade<0||f.fade>1){fprintf(stderr,"Boot timeline invalid\n");return 8;}
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        if(bootFinished(7.99f,false)||!bootFinished(8.f,false)||!bootFinished(0,true)){fprintf(stderr,"Boot transition invalid\n");return 9;}
        pcSetSceneLabel("ZOMBIE ARCADE");
        for(int map=0;map<4;map++){
            selectedLevel=map;resetGame();g.state=ST_PLAY;
            for(int tick=0;tick<180;tick++)update(1.f/60,0,(circlePosition){0,0},(circlePosition){0,0});
            if(g.wave<1){fprintf(stderr,"Wave failed to start on map %d\n",map);return 4;}
            for(int mode=LIGHT_DAY;mode<=LIGHT_NIGHT;mode+=2){
                lightingMode=(LightingMode)mode;g.flashlight=true;enhancedGraphics=true;
                for(int j=0;j<3;j++){update(1.f/60,0,(circlePosition){156,0},(circlePosition){0,0});if(j==1)g.face+=.5f;
                    C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);bottomTab=(map+j)%5;drawBottom();C3D_FrameEnd(0);}
            }
        }
        if(travelLegCount(&travelArchive)!=0){fprintf(stderr,"Level select marked a road\n");return 25;}
        travelArchive=travelEmpty();selectedLevel=0;resetGame();
        // Render all new James cells through the actual gameplay selector and
        // HUD in all fixed lighting modes. Simulation and anchors are unchanged.
        g.px=550;g.py=367;updateCamera();g.state=ST_PLAY;g.invuln=0;
        const float playerFacings[]={PI_F*.5f,PI_F,-PI_F*.5f,0};
        const float strideClock[]={0,PI_F*.5f/13.f,PI_F*1.5f/13.f};
        const LightingMode poseLights[]={LIGHT_NORMAL,LIGHT_DAY,LIGHT_DUSK,LIGHT_NIGHT};
        float savedAnimClock=animClock;bool savedPlayerMoving=playerMoving;
        for(int light=0;light<4;light++){
            lightingMode=poseLights[light];
            for(int dir=0;dir<4;dir++)for(int pose=0;pose<3;pose++){
                g.face=playerFacings[dir];animClock=strideClock[pose];playerMoving=pose!=0;
                if(artFrame(playerMoving?sinf(animClock*13):0)!=pose)return 110;
                C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            }
        }
        animClock=savedAnimClock;playerMoving=savedPlayerMoving;
        puts("James sprite: all four directions, three animation frames and four lighting grades rendered.");
        // Exercise the custom normal/fire atlas cells and suppressed fallback
        // in every direction and both lighting extremes. No shot simulation.
        g.gun=G_SHOTGUN;g.owned[G_SHOTGUN]=true;
        g.px=550;g.py=367;updateCamera();g.state=ST_PLAY;
        for(int mode=0;mode<2;mode++){
            lightingMode=mode?LIGHT_NIGHT:LIGHT_DAY;
            for(int facing=0;facing<8;facing++){
                g.face=facing*PI_F*.25f;
                for(int pose=0;pose<3;pose++){
                    g.silencer=pose==2;g.muzzleT=pose?.045f:0;g.gunKick=pose?.105f:0;
                    C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
                }
            }
        }
        puts("Custom shotgun: idle, firing and suppressed atlas paths, eight directions, day and night passed.");
        resetGame();
        // Travel must not reset the run, leak projectiles, auto-unlock early,
        // or alter Level Select. Drive the real edge check and loader.
        g.lives=2;g.score=12345;g.medkits=3;g.bandages=2;g.silencer=true;g.quietShoes=true;
        g.damageUpgrade=3;g.owned[G_SHOTGUN]=true;g.gun=G_SHOTGUN;g.mag[G_SHOTGUN]=4;g.ammo[G_SHOTGUN]=19;
        g.shield=true;g.fireAmmo=12;g.timer[PU_SPEED]=5;g.bullets[0].active=true;g.zombies[0].active=true;
        g.openedCrates[5][6]=true;
        const int trip[]={0,HIGHWAY_MAP,1,DIRT_ROAD_MAP,2,FOREST_MAP};
        for(unsigned leg=0;leg<sizeof trip/sizeof trip[0];leg++){
            int map=trip[leg],dest=routeNext(map),ec=routeExitCol(map),er=routeExitRow(map);
            if(currentMap!=map){fprintf(stderr,"Unexpected travel stage\n");return 10;}
            bool north=routeExitNorth(map);
            float edgeX=north?ec*20+10:(ec+1)*20-11,edgeY=north?11:er*20+10;
            g.wave=routeUnlockWave(map)-1;syncRouteGate();
            if(!mapBlockedBody(ec*20+10,er*20+10,7)||routeAtExit(map,edgeX,edgeY,north?0:1,north?-1:0)){fprintf(stderr,"Gate unlocked too early\n");return 11;}
            g.wave++;syncRouteGate();
            if(mapBlockedBody(ec*20+10,er*20+10,7)){fprintf(stderr,"Gate stayed blocked\n");return 12;}
            refreshRouteGuide();
            if(routeDist[(int)(g.py/20)][(int)(g.px/20)]==65535){fprintf(stderr,"Exit guide unreachable on map %d\n",map);return 13;}
            // Render the arrow/map, then move outward at the correct boundary.
            g.px=north?ec*20+10:(ec+1)*20-14;g.py=north?14:er*20+10;updateCamera();bottomTab=2;lightingMode=LIGHT_DAY;
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            update(1.f/60,0,(circlePosition){north?0:156,north?156:0},(circlePosition){0,0});
            if(g.state!=ST_LOADING||travelDestination!=dest){fprintf(stderr,"Edge failed to start travel\n");return 14;}
            for(int i=0;i<3;i++){advanceTravel(.8f);pcSetSceneLabel("TRAVEL");
                C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);}
            advanceTravel(.3f);
            if(g.state!=ST_PLAY||currentMap!=dest||g.wave!=0||routeGateOpen||selectedLevel!=0||
                g.lives!=2||g.score!=12345||g.medkits!=3||g.bandages!=2||!g.silencer||!g.quietShoes||g.damageUpgrade!=3||
                g.gun!=G_SHOTGUN||g.mag[G_SHOTGUN]!=4||g.ammo[G_SHOTGUN]!=19||!g.shield||g.fireAmmo!=12||
                g.bullets[0].active||g.zombies[0].active||g.openedCrates[5][6]||mapBlockedBody(g.px,g.py,7)){
                fprintf(stderr,"Travel lost run state or retained old stage state\n");return 15;
            }
            if(dest==HIGHWAY_MAP){
                if(g.px>80||g.py!=230||mapCols()!=72||mapRows()!=22){fprintf(stderr,"Highway entry failed\n");return 16;}
                for(int mode=LIGHT_DAY;mode<=LIGHT_NIGHT;mode+=2){
                    lightingMode=(LightingMode)mode;bottomTab=2;
                    C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
                }
            }
            if(dest==DIRT_ROAD_MAP){
                if(mapCols()!=DIRT_COLS||mapRows()!=DIRT_ROWS||g.py<(DIRT_ROWS-5)*20||g.level!=2){
                    fprintf(stderr,"Dirt road entry failed\n");return 18;
                }
                // Drive the shared, actual contamination logic on a wet tile.
                // Restore the carried run state before continuing the trip.
                float px=g.px,py=g.py,inv=g.invuln,flash=g.damageFlash;
                int lives=g.lives,combo=g.combo;bool shield=g.shield;
                g.px=dirtPuddles[0][0]*20+10;g.py=dirtPuddles[0][1]*20+10;
                g.invuln=0;g.exposure=0;
                if(updateContamination(1.f)||g.exposure<.99f||g.lives!=lives){fprintf(stderr,"Puddle warning failed\n");return 19;}
                g.px=px;g.py=py;updateContamination(.5f);
                if(g.exposure>.01f){fprintf(stderr,"Dry ground recovery failed\n");return 20;}
                g.px=dirtPuddles[0][0]*20+10;g.py=dirtPuddles[0][1]*20+10;
                if(updateContamination(3.f)||g.shield||g.lives!=lives){fprintf(stderr,"Puddle damage/shield failed\n");return 21;}
                g.px=px;g.py=py;g.invuln=inv;g.damageFlash=flash;g.exposure=0;
                g.lives=lives;g.combo=combo;g.shield=shield;updateCamera();
                for(int mode=LIGHT_DAY;mode<=LIGHT_NIGHT;mode+=2){
                    lightingMode=(LightingMode)mode;bottomTab=2;
                    C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
                }
            }
            if(dest==FOREST_MAP){
                if(g.px!=70||g.py!=(FOREST_ROWS/2+.5f)*20||g.level!=3||mapCols()!=FOREST_COLS||mapRows()!=FOREST_ROWS||routeHasContamination(currentMap)){
                    fprintf(stderr,"Forest entry failed\n");return 32;
                }
                for(int mode=LIGHT_DAY;mode<=LIGHT_NIGHT;mode+=2){
                    lightingMode=(LightingMode)mode;bottomTab=2;
                    C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
                }
            }
            if(dest==2&&(g.px!=550||g.py!=650)){
                fprintf(stderr,"Ground Zero south entry failed\n");return 22;
            }
            if(travelArchive.last!=dest||travelLegCount(&travelArchive)!=(int)leg+1||travelVisitedCount(&travelArchive)!=(int)leg+2){
                fprintf(stderr,"Travel history did not follow real transition\n");return 26;
            }
            float mapX=g.px,mapY=g.py,runT=g.runTime;int wave=g.wave;
            openTravelerMap(ST_PLAY);
            if(g.state!=ST_WORLD_MAP||travelerMarkerMap()!=dest){fprintf(stderr,"In-game world map state failed\n");return 27;}
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            closeTravelerMap();
            if(g.state!=ST_PLAY||g.px!=mapX||g.py!=mapY||g.runTime!=runT||g.wave!=wave){fprintf(stderr,"World map changed run state\n");return 28;}
        }
        if(currentMap!=3||!routeShouldOpen(3,10)||routeNext(3)!=DUNGEON_MAP){fprintf(stderr,"Dungeon route missing\n");return 17;}
        openTravelerMap(ST_CONTEXT);
        if(travelerMarkerMap()!=3){fprintf(stderr,"Context last-visited pin failed\n");return 29;}
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        closeTravelerMap();if(g.state!=ST_CONTEXT)return 30;
        g.state=ST_PLAY;g.wave=routeUnlockWave(currentMap)-1;syncRouteGate();
        if(routeGateOpen||!mapBlockedBody(550,110,7)){fprintf(stderr,"Dungeon gate open early\n");return 40;}
        g.wave=routeUnlockWave(currentMap);syncRouteGate();g.px=550;g.py=113;updateCamera();
        update(1.f/60,0,(circlePosition){0,156},(circlePosition){0,0});
        if(g.state!=ST_LOADING||travelDestination!=DUNGEON_MAP){fprintf(stderr,"Dungeon gate failed\n");return 41;}
        advanceTravel(3.f);
        if(currentMap!=DUNGEON_MAP||g.state!=ST_DUNGEON_INTRO||travelArchive.last!=DUNGEON_MAP||travelLegCount(&travelArchive)!=7){fprintf(stderr,"Dungeon travel failed\n");return 42;}
        int carryScore=g.score;
        const float dunSamples[]={0,4,6,9,12.4f,14,16,19,22,25,29};
        for(unsigned i=0;i<sizeof dunSamples/sizeof dunSamples[0];i++){
            g.dungeon.time=dunSamples[i];
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        dungeonOffer();
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        dungeonSelectRescue(true);
        if(!g.dungeon.rescued||g.dungeon.phase!=DUNGEON_FIGHT1||!g.zombies[0].active||g.score!=carryScore)return 43;
        g.px=DUNGEON_JOSH_X;g.py=DUNGEON_JOSH_Y+30;updateCamera();
        g.joshAttack.remaining=0;
        if(!joshCombatStep(&g.zombies[0],1.f/60,50)||g.joshAttack.stage!=JOSH_WARNING)return 71;
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        float locked=g.joshAttack.remaining;
        joshCombatStep(&g.zombies[0],1.f/60,0);
        if(g.joshAttack.remaining!=locked)return 72;
        joshCombatStep(&g.zombies[0],2.f,50);
        int hostile=0;for(int k=0;k<MAX_BULLETS;k++)if(g.bullets[k].active&&g.bullets[k].hostile)hostile++;
        if(hostile!=3)return 73;
        joshReset(&g.joshAttack,false);g.joshAttack.next=1;g.joshAttack.remaining=0;
        joshCombatStep(&g.zombies[0],1.f/60,50);
        if(g.joshAttack.move!=JOSH_PULSE)return 74;
        g.shield=true;g.invuln=0;int livesBefore=g.lives;
        joshCombatStep(&g.zombies[0],2.f,50);
        if(g.shield||g.lives!=livesBefore)return 75;
        g.zombies[0].hp=1;
        if(!dungeonDamageCheck(&g.zombies[0])||g.state!=ST_DUNGEON_MID||g.zombies[0].hp!=JOSH_FIRST_HP/2)return 44;
        const float midSamples[]={.2f,2.6f,3.5f,5.8f};
        for(unsigned i=0;i<sizeof midSamples/sizeof midSamples[0];i++){
            g.dungeon.time=midSamples[i];
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        dungeonFinishMid();
        if(!g.dungeon.relicOnFloor||g.state!=ST_PLAY)return 80;
        g.px=DUNGEON_RELIC_X;g.py=DUNGEON_RELIC_Y;updateCamera();
        if(!dungeonCollectRelic()||g.cultRelics!=1||dungeonCollectRelic())return 81;
        bottomTab=1;
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        g.zombies[0].hp=0;int beforeEnd=g.score;
        killZombie(&g.zombies[0],false);
        if(g.state!=ST_DUNGEON_END||g.dungeon.endAscended||g.score!=beforeEnd)return 82;
        const float endSamples[]={.5f,3.9f,7.f,10.4f,14.1f,17.8f,20.8f,23.2f,25.f};
        for(unsigned i=0;i<sizeof endSamples/sizeof endSamples[0];i++){
            g.dungeon.time=endSamples[i];
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        dungeonFinishEnd();dungeonFinishEnd();
        if(g.dungeon.phase!=DUNGEON_DONE||g.zombies[0].active||g.state!=ST_PLAY||g.joshAttack.stage!=JOSH_IDLE||g.score!=beforeEnd+2500||g.cultRelics!=1)return 45;
        for(int k=0;k<MAX_BULLETS;k++)if(g.bullets[k].active&&g.bullets[k].hostile)return 76;
        // Direct select and a large hit must not skip the midpoint or transformation.
        startRunAt(DUNGEON_MAP);dungeonOffer();dungeonSelectRescue(false);
        if(g.cultRelics!=0)return 83;
        g.zombies[0].hp=-20;killZombie(&g.zombies[0],false);
        if(g.state!=ST_DUNGEON_MID||g.dungeon.rescued)return 84;
        dungeonFinishMid();
        g.zombies[0].hp=-20;killZombie(&g.zombies[0],false);
        if(g.state!=ST_DUNGEON_SHIFT||g.dungeon.rescued||!g.zombies[0].active)return 46;
        const float shiftSamples[]={.4f,2.8f,4.1f,5.5f,6.8f,8.5f};
        for(unsigned i=0;i<sizeof shiftSamples/sizeof shiftSamples[0];i++){
            g.dungeon.time=shiftSamples[i];
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        dungeonFinishShift();
        if(g.dungeon.phase!=DUNGEON_FIGHT2||g.zombies[0].hp!=JOSH_SECOND_HP||g.state!=ST_PLAY||!g.joshAttack.ascended)return 47;
        g.px=DUNGEON_JOSH_X;g.py=DUNGEON_JOSH_Y+30;updateCamera();
        g.joshAttack.remaining=0;joshCombatStep(&g.zombies[0],1.f/60,50);
        if(g.joshAttack.move!=JOSH_CROWN)return 77;
        joshCombatStep(&g.zombies[0],2.f,50);
        hostile=0;for(int k=0;k<MAX_BULLETS;k++)if(g.bullets[k].active&&g.bullets[k].hostile)hostile++;
        if(hostile!=10)return 78;
        for(int i=0;i<3;i++){
            lightingMode=i==0?LIGHT_DAY:LIGHT_NIGHT;
            update(1.f/60,0,(circlePosition){0,0},(circlePosition){0,0});
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        if(g.wave!=0||!g.zombies[0].active)return 48;
        g.zombies[0].hp=0;killZombie(&g.zombies[0],false);
        if(g.state!=ST_DUNGEON_END||!g.dungeon.endAscended)return 85;
        for(unsigned i=0;i<sizeof endSamples/sizeof endSamples[0];i++){
            g.dungeon.time=endSamples[i];
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        dungeonFinishEnd();
        if(g.dungeon.phase!=DUNGEON_DONE||g.zombies[0].active||!g.dungeon.relicOnFloor)return 49;
        g.px=DUNGEON_RELIC_X;g.py=DUNGEON_RELIC_Y;
        if(!dungeonCollectRelic()||g.cultRelics!=1)return 86;
        g.waveDelay=0;update(1.f/60,0,(circlePosition){0,0},(circlePosition){0,0});
        if(g.wave!=1||g.toSpawn<=0)return 50;
        puts("Dungeon: route, rescue choice, midpoint collectible, ritual and ending scenes on both branches, score guard and post-boss waves passed.");
        travelArchive=savedTravel;
        pcSetSceneLabel("ZOMBIE ARCADE");
        selectedLevel=0;resetGame();lightingMode=LIGHT_NIGHT;
        g.px=HOSP_STAIR_C*20+10;g.py=HOSP_STAIR_R*20+10;updateCamera();
        if(!hospitalStairAction()||!playerUpper()||g.camY<HOSP_UPPER_ROW*20){fprintf(stderr,"Hospital stairs failed to ascend\n");return 5;}
        bottomTab=2;g.state=ST_PLAY;
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        if(!hospitalStairAction()||playerUpper()||g.camY+TOP_H>TOWN_ROWS*20){fprintf(stderr,"Hospital stairs failed to descend\n");return 6;}
        for(int i=loreStartForMap(0);i<loreStartForMap(0)+loreCountForMap(0);i++){
            const GzLog *log=loreLog(i);g.px=log->c*20+10;g.py=log->r*20+10;updateCamera();
            if(nearLore()!=i){fprintf(stderr,"Note %d unreachable\n",i);return 7;}
            g.loreSelected=i;g.state=ST_LOG;
            contextUnlock(&loreArchive,log->archiveId);
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        // Deliberately display every chronological position with an empty archive,
        // then unlock in reverse order to prove that discovery cannot reorder it.
        ContextArchive savedArchive=loreArchive;memset(&loreArchive,0,sizeof loreArchive);
        for(int pass=0;pass<2;pass++){
            for(int p=0;p<LORE_LOG_COUNT;p++){
                contextNoteSelection=p;g.state=ST_NOTES;
                int log=loreTimelineIndex(p);
                if(log<0||loreTimelinePosition(log)!=p||archivedLog(log)!=(pass!=0)){fprintf(stderr,"Story timeline mapping failed\n");return 23;}
                C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            }
            if(!pass)for(int p=LORE_LOG_COUNT-1;p>=0;p--)contextUnlock(&loreArchive,loreLog(loreTimelineIndex(p))->archiveId);
        }
        loreArchive=savedArchive;contextNoteSelection=0;
        State testStates[]={ST_TITLE,ST_PAUSE,ST_SETTINGS,ST_SKILLS,ST_WAVE_REWARD,ST_CONTEXT,ST_NOTES,ST_INDEX,ST_DIVINE,ST_LEGACY,ST_LOG,ST_DEATH,ST_OVER};
        for(unsigned i=0;i<sizeof testStates/sizeof testStates[0];i++){
            g.state=testStates[i];g.loreSelected=0;legacySelection=LEGACY_COUNT-1;
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        }
        // Settings must keep a paused run intact and restore the origin.
        int priorScore=g.score,priorWave=g.wave;
        for(int origin=0;origin<2;origin++){
            State from=origin?ST_PAUSE:ST_TITLE;g.state=from;openSettings(from);
            if(g.state!=ST_SETTINGS||settingsReturn!=from||settingsSelection!=0)return 100;
            for(int i=0;i<SETTINGS_COUNT;i++){
                settingsSelection=i;
                C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            }
            closeSettings();
            if(g.state!=from||g.score!=priorScore||g.wave!=priorWave)return 101;
        }
        bool prevMode=survivalMode,prevSound=soundEnabled,prevGraphics=enhancedGraphics,prevEffects=combatEffectsEnabled;
        LightingMode prevLight=lightingMode;
        applySetting(SET_MODE);if(survivalMode==prevMode)return 102;applySetting(SET_MODE);
        applySetting(SET_SOUND);if(soundEnabled==prevSound)return 103;applySetting(SET_SOUND);
        applySetting(SET_GRAPHICS);if(enhancedGraphics==prevGraphics)return 104;applySetting(SET_GRAPHICS);
        applySetting(SET_COMBAT);if(combatEffectsEnabled==prevEffects)return 105;applySetting(SET_COMBAT);
        for(int i=0;i<LIGHT_COUNT;i++)applySetting(SET_LIGHT);
        if(lightingMode!=prevLight||survivalMode!=prevMode||soundEnabled!=prevSound||enhancedGraphics!=prevGraphics||combatEffectsEnabled!=prevEffects)return 106;
        int priorLevel=selectedLevel;selectedLevel=0;
        for(int i=0;i<5;i++)stepSelectedLevel();
        if(selectedLevel!=0)return 107;
        selectedLevel=priorLevel;
        puts("Rustic menu: all six rows, settings return to title/pause, preference toggles, lighting and level cycling passed.");
        // Stress a dense cathedral scene, both eye positions, and real defeat
        // record updates. This is a draw-count regression, not a hardware FPS claim.
        resetRunAt(3);g.px=550;g.py=370;updateCamera();lightingMode=LIGHT_NIGHT;enhancedGraphics=true;g.wave=12;
        for(int i=0;i<MAX_ZOMBIES;i++){
            float x=360+(i%16)*23,y=276+(i/16)*32;
            if(mapBlockedBody(x,y,7))continue;
            g.zombies[i]=(Zombie){.x=x,.y=y,.active=true,.hp=8,.maxHp=8,.kind=Z_NORMAL,.cultRank=1+i%5,.hitT=.12f};
        }
        // The left and right eye use the same simulation and the cached beam.
        C3D_FrameBegin(0);drawTopScene(top,.85f);unsigned leftCount=pcFrameDrawCount(),revision=beamRevision;
        drawTopScene(top,-.85f);unsigned bothCount=pcFrameDrawCount();
        C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        if(beamRevision!=revision||leftCount==0||bothCount>3000||bothCount<=leftCount){
            fprintf(stderr,"Stereo cathedral draw budget/cache failed: %u/%u\n",leftCount,bothCount);return 33;
        }
        bool savedCombatEffects=combatEffectsEnabled;
        combatEffectsEnabled=true;combatClear(&combatEffects);
        for(int i=0;i<1000;i++)combatEmit(&combatEffects,true,g.px,g.py,i%2);
        C3D_FrameBegin(0);drawTopScene(top,.85f);drawTopScene(top,-.85f);
        unsigned fxCount=pcFrameDrawCount();C3D_FrameEnd(0);
        if(fxCount<bothCount||fxCount>bothCount+COMBAT_BURST_CAP*6*2)return 79;
        combatClear(&combatEffects);
        g.state=ST_PAUSE;pauseSelection=PAUSE_SETTINGS;
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        g.state=ST_TITLE;menuSelection=MENU_SETTINGS;
        C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
        g.state=ST_PLAY;menuSelection=pauseSelection=0;
        unsigned short previousCult=cultRecord[0];cultRecord[0]=0;
        Zombie testCult={.x=g.px,.y=g.py,.active=true,.hp=0,.kind=Z_NORMAL,.cultRank=1};
        killZombie(&testCult,false);int countAfter=cultRecord[0],scoreAfter=g.score;
        killZombie(&testCult,false);
        if(!cultDirty||countAfter!=1||cultRecord[0]!=1||g.score!=scoreAfter||combatEffects.next!=1||!combatEffects.bursts[0].defeat){
            fprintf(stderr,"Defeat count or duplicate-death guard failed\n");return 34;
        }
        combatClear(&combatEffects);combatEffectsEnabled=savedCombatEffects;
        cultRecord[0]=previousCult;cultDirty=false;
        fprintf(stderr,"Combat effects: bounded stereo draw budget, both menus and one defeat pulse passed.\n");
        fprintf(stderr,"Cathedral stereo stress: %u left-eye draw submissions, %u total, shared beam; duplicate kill guard passed.\n",leftCount,bothCount);
        /* Every preset across every map, both graphics modes and stereo eyes.
         * Compare with its own unseasonal baseline; rendering must not mutate
         * the simulation, consume gameplay RNG, or exceed the fixed extra budget. */
        static char beforeSeasonMaps[sizeof MAPS];
        memcpy(beforeSeasonMaps,MAPS,sizeof MAPS);
        unsigned worstHolidayExtra=0;
        for(int mode=0;mode<SEASON_MODE_COUNT;mode++){
            seasonMode=mode;seasonActive=seasonResolve(mode,SEASON_CHRISTMAS);
            int expect=(mode+1)%SEASON_MODE_COUNT;applySetting(SET_SEASON);
            if(seasonMode!=expect||seasonActive!=seasonResolve(expect,seasonCalendar))return 131;
        }
        for(int map=0;map<TOTAL_MAPS;map++){
            resetRunAt(map);g.state=ST_PLAY;g.runTime=17;
            for(int graphics=0;graphics<2;graphics++)for(int night=0;night<2;night++){
                enhancedGraphics=graphics;lightingMode=night?LIGHT_NIGHT:LIGHT_DAY;
                seasonActive=SEASON_NONE;
                C3D_FrameBegin(0);drawTopScene(top,.85f);drawTopScene(top,-.85f);
                unsigned baseline=pcFrameDrawCount();C3D_FrameEnd(0);
                for(int theme=1;theme<SEASON_THEME_COUNT;theme++){
                    seasonActive=(SeasonTheme)theme;
                    int score0=g.score,wave0=g.wave;float x0=g.px,y0=g.py;
                    srand(813);int nextRandom=rand();srand(813);
                    C3D_FrameBegin(0);drawTopScene(top,.85f);drawTopScene(top,-.85f);
                    unsigned themed=pcFrameDrawCount();C3D_FrameEnd(0);
                    if(themed>baseline+560||g.score!=score0||g.wave!=wave0||g.px!=x0||g.py!=y0||rand()!=nextRandom){
                        fprintf(stderr,"Holiday rendering invariant failed map=%d theme=%d baseline=%u themed=%u\n",map,theme,baseline,themed);return 132;
                    }
                    if(themed>baseline&&themed-baseline>worstHolidayExtra)worstHolidayExtra=themed-baseline;
                }
            }
        }
        if(memcmp(beforeSeasonMaps,MAPS,sizeof MAPS)!=0)return 133;
        g.state=ST_SETTINGS;settingsSelection=SET_SEASON;
        for(int mode=0;mode<SEASON_MODE_COUNT;mode++){
            seasonMode=mode;seasonActive=seasonResolve(mode,SEASON_CHRISTMAS);
            C3D_FrameBegin(0);drawTopScene(top,0);C2D_TargetClear(bot,C2D_Color32(15,15,20,255));C2D_SceneBegin(bot);drawBottom();C3D_FrameEnd(0);
            g.state=ST_TITLE;C3D_FrameBegin(0);drawTopScene(top,0);C3D_FrameEnd(0);g.state=ST_SETTINGS;
        }
        fprintf(stderr,"Holiday rendering: 8 themes x 8 maps x 2 graphics x 2 lighting modes, stereo; worst extra submissions %u; menu and RNG/map invariants passed.\n",worstHolidayExtra);
        int errors=pcRenderErrors();fprintf(stderr,"PC smoke: startup cards, 8 maps, all 7 route transitions, loading screens, carryover, two hospital floors, all five Outskirts notes, locked/unlocked story timeline, empty/partial/full traveler map and both entry points, day/night, 11 menus, atlases and lighting; render errors=%d\n",errors);
        audioFini();gfxExit();return errors?3:0;
    }
#endif
    u64 bootStart=osGetTime();
    u64 fpsStart=bootStart;unsigned fpsFrames=0;
    bool stereoOutput=false;
    u64 seasonChecked=bootStart;
    while (aptMainLoop()) {
        u64 seasonNow=osGetTime();if(seasonNow-seasonChecked>=60000){seasonChecked=seasonNow;refreshSeason();}
#ifdef ZA_PC
        pcSetPlaying(g.state==ST_PLAY);
#endif
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        if ((down & KEY_START) && g.state == ST_TITLE) break;

        State before=g.state;
        touchPosition touch; hidTouchRead(&touch);
        if(g.state==ST_PLAY && !(down&KEY_START)) {
            bool searchPressed=(down&KEY_DUP)!=0;
#ifdef ZA_PC
            if(pcPressed(SDL_SCANCODE_G))bottomTab=bottomTab==4?0:4;
            if(pcPressed(SDL_SCANCODE_4))useGear(0);
            if(pcPressed(SDL_SCANCODE_5))useGear(1);
            if(pcPressed(SDL_SCANCODE_6))useGear(2);
            if(pcPressed(SDL_SCANCODE_V))useGear(4);
            if(pcPressed(SDL_SCANCODE_B))useGear(3);
            if(pcPressed(SDL_SCANCODE_I))bottomTab=bottomTab==1?0:1;
            if(pcPressed(SDL_SCANCODE_M))bottomTab=bottomTab==2?0:2;
            if(pcPressed(SDL_SCANCODE_T)){bottomTab=2;openTravelerMap(ST_PLAY);}
            if(pcPressed(SDL_SCANCODE_J))bottomTab=bottomTab==3?0:3;
            if(pcPressed(SDL_SCANCODE_H)){if(g.medkits>0)useHeal(true);else useHeal(false);}
            if(pcPressed(SDL_SCANCODE_1))selectGun(0);
            if(pcPressed(SDL_SCANCODE_2))selectGun(1);
            if(pcPressed(SDL_SCANCODE_3))selectGun(2);
            if(pcPressed(SDL_SCANCODE_7))selectGun(G_RIFT);
            if(pcPressed(SDL_SCANCODE_C))trySaiygen();
#endif
            if(down&KEY_SELECT)useGear(4);
            if(g.state==ST_PLAY&&(down&KEY_DDOWN))startReload();
            if(down&KEY_DLEFT)cycleGun();
            if(down&KEY_DRIGHT){g.flashlight=!g.flashlight;audioPlaySfx(SFX_MENU_CONFIRM);}
            if(down&KEY_TOUCH){
                if(touch.py>=197&&touch.py<234){int k=(touch.px-4)/63;if(k<0)k=0;if(k>4)k=4;bottomTab=k;}
                else if(touch.py>=38&&touch.py<69&&touch.px>=236)searchPressed=true;
                else if(touch.py>=38&&touch.py<69&&touch.px>=125&&touch.px<232)startReload();
                else if(bottomTab==2&&touch.px>=204&&touch.px<312&&touch.py>=168&&touch.py<191)openTravelerMap(ST_PLAY);
                else if(bottomTab==4&&touch.py>=73&&touch.py<192){int item=(touch.py-73)/24;if(item<5)useGear(item);}
                else if(bottomTab==3)indexTouch(touch.px,touch.py);
                else if(bottomTab==1&&touch.py>=73&&touch.py<117){selectGun((touch.px-6)/(g.owned[G_RIFT]?78:104));}
                else if(bottomTab==0&&touch.px<101&&touch.py>=127&&touch.py<151&&hasSkill(SK_ASCENDED))trySaiygen();
                else if(bottomTab==1&&touch.py>=121&&touch.py<153)useHeal(touch.px<160);
            }
            if(searchPressed&&g.state==ST_PLAY)searchContainer();
        }
        circlePosition cp, cs;
        hidCircleRead(&cp);
        memset(&cs, 0, sizeof cs);
        if (cstickAvailable) {
            irrstScanInput();
            hidCstickRead(&cs);
        }

        if(g.state==ST_BOOT){
            bootElapsed=(float)(osGetTime()-bootStart)*.001f;
            bool skip=(down&(KEY_A|KEY_B|KEY_START|KEY_SELECT|KEY_TOUCH))!=0;
            if(bootFinished(bootElapsed,skip))g.state=ST_TITLE;
            // Consume this press: START must not quit and A must not start a run.
        } else if (g.state == ST_PLAY) {
            if(down & KEY_START){g.state=ST_PAUSE;pauseSelection=0;audioPlaySfx(SFX_MENU_CONFIRM);}
            else update(1.0f/60.0f,held|down,cp,cs);
        } else if(g.state==ST_LOADING){
            advanceTravel(1.f/60.f);
        } else if(g.state==ST_DUNGEON_INTRO){
            float before=g.dungeon.time;g.dungeon.time+=1.f/60.f;
            if(g.dungeon.time>=DUNGEON_INTRO_SECONDS||(g.dungeon.time>1.f&&(down&(KEY_A|KEY_START))))dungeonOffer();
            else{
                unsigned cues=dungeonIntroCues(before,g.dungeon.time);
                if(cues&DUN_CUE_SHOT1)audioPlaySfx(SFX_SHOOT);
                if(cues&DUN_CUE_SHOT2)audioPlaySfx(SFX_SHOOT);
                if(cues&(DUN_CUE_PORTAL|DUN_CUE_CAGE))audioPlaySfx(SFX_LEVEL);
                else if(cues&DUN_CUE_DIALOGUE)audioPlaySfx(SFX_MENU);
            }
        } else if(g.state==ST_DUNGEON_CHOICE){
            if(down&(KEY_DLEFT|KEY_DUP))g.dungeon.yes=true;
            if(down&(KEY_DRIGHT|KEY_DDOWN))g.dungeon.yes=false;
            if((down&KEY_TOUCH)&&touch.py>=98&&touch.py<162&&((touch.px>=8&&touch.px<152)||(touch.px>=168&&touch.px<312)))dungeonSelectRescue(touch.px<160);
            else if(down&KEY_A)dungeonSelectRescue(g.dungeon.yes);
        } else if(g.state==ST_DUNGEON_MID||g.state==ST_DUNGEON_SHIFT||g.state==ST_DUNGEON_END){
            float before=g.dungeon.time;g.dungeon.time+=1.f/60.f;
            unsigned cues=dungeonBossCues(g.dungeon.phase,before,g.dungeon.time);
            if(cues&DUN_BOSS_CUE_MAGIC)audioPlaySfx(g.state==ST_DUNGEON_END?SFX_MAGIC_BOOM:SFX_LEVEL);
            else if(cues&DUN_BOSS_CUE_DIALOGUE)audioPlaySfx(SFX_MENU);
            bool skip=g.dungeon.time>1.f&&(down&KEY_START);
            if(g.state==ST_DUNGEON_MID&&(skip||g.dungeon.time>=DUNGEON_MID_SECONDS))dungeonFinishMid();
            else if(g.state==ST_DUNGEON_SHIFT&&(skip||g.dungeon.time>=DUNGEON_SHIFT_SECONDS))dungeonFinishShift();
            else if(g.state==ST_DUNGEON_END&&(skip||g.dungeon.time>=DUNGEON_END_SECONDS))dungeonFinishEnd();
        } else if(g.state==ST_TITLE) {
            if(down&KEY_START)break;
            if(down&KEY_DUP){menuSelection=menuWrap(menuSelection,-1,MAIN_MENU_COUNT);audioPlaySfx(SFX_MENU);}
            if(down&KEY_DDOWN){menuSelection=menuWrap(menuSelection,1,MAIN_MENU_COUNT);audioPlaySfx(SFX_MENU);}
            int tapped=(down&KEY_TOUCH)?mainMenuRowAt(touch.px,touch.py):-1;
            if(tapped>=0)menuSelection=tapped;
            if((down&KEY_A)||tapped>=0){
                if(menuSelection==MENU_START)requestNewRun(selectedLevel,ST_TITLE);
                else if(menuSelection==MENU_CONTINUE){if(hasCheckpoint)continueRun();}
                else if(menuSelection==MENU_LEVEL)stepSelectedLevel();
                else if(menuSelection==MENU_CONTEXT)g.state=ST_CONTEXT;
                else if(menuSelection==MENU_SETTINGS)openSettings(ST_TITLE);
                else if(menuSelection==MENU_SKILLS){skillBranch=skillSelection=0;g.state=ST_SKILLS;}
                audioPlaySfx(SFX_MENU_CONFIRM);
            }
        } else if(g.state==ST_SKILLS){
            bool tap=down&KEY_TOUCH;
            if((down&(KEY_B|KEY_START))||(tap&&touch.py>=208&&touch.px<95)){g.state=ST_TITLE;}
            else{
                if(down&KEY_DLEFT){skillBranch=(skillBranch+skillBranchCount()-1)%skillBranchCount();skillSelection=0;}
                if(down&KEY_DRIGHT){skillBranch=(skillBranch+1)%skillBranchCount();skillSelection=0;}
                if(tap&&touch.py>=35&&touch.py<59){skillBranch=touch.px*skillBranchCount()/320;if(skillBranch>=skillBranchCount())skillBranch=skillBranchCount()-1;skillSelection=0;}
                int n=skillCounts[skillBranch];
                if(down&KEY_DUP)skillSelection=(skillSelection+n-1)%n;
                if(down&KEY_DDOWN)skillSelection=(skillSelection+1)%n;
                if(tap&&touch.py>=62&&touch.py<62+20*n)skillSelection=(touch.py-62)/20;
                if((down&KEY_A)||(tap&&touch.py>=208&&touch.px>=95)){
                    if(skillPurchase(&progression,skillStarts[skillBranch]+skillSelection)){progressDirty=true;saveProgress();audioPlaySfx(SFX_LEVEL);}
                    else audioPlaySfx(SFX_MENU);
                }
            }
        } else if(g.state==ST_WAVE_REWARD){
            if(down&KEY_DUP)rewardSelection=(rewardSelection+2)%3;
            if(down&KEY_DDOWN)rewardSelection=(rewardSelection+1)%3;
            int tapped=(down&KEY_TOUCH)&&touch.py>=66&&touch.py<192?(touch.py-66)/42:-1;
            if(tapped>=0)rewardSelection=tapped;
            if((down&KEY_A)||tapped>=0)chooseWaveReward(rewardSelection);
        } else if(g.state==ST_CONFIRM_NEW){
            if(down&(KEY_B|KEY_START)){g.state=confirmReturn;checkpointError=false;}
            else {
                if(down&(KEY_DUP|KEY_DDOWN|KEY_DLEFT|KEY_DRIGHT))confirmYes=!confirmYes;
                bool tap=(down&KEY_TOUCH)&&touch.py>=120&&touch.py<156&&touch.px>=12&&touch.px<308;
                if(tap)confirmYes=touch.px>=160;
                if((down&KEY_A)||tap){
                    if(!confirmYes){g.state=confirmReturn;checkpointError=false;}
                    else if(discardCheckpoint())startRunAt(confirmMap);
                }
            }
        } else if(g.state==ST_SETTINGS){
            if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&settingsBackAt(touch.px,touch.py))){
                closeSettings();
            }else{
                if(down&KEY_DUP){settingsSelection=menuWrap(settingsSelection,-1,SETTINGS_COUNT);audioPlaySfx(SFX_MENU);}
                if(down&KEY_DDOWN){settingsSelection=menuWrap(settingsSelection,1,SETTINGS_COUNT);audioPlaySfx(SFX_MENU);}
                int tapped=(down&KEY_TOUCH)?settingsRowAt(touch.px,touch.py):-1;
                if(tapped>=0)settingsSelection=tapped;
                if((down&(KEY_A|KEY_DRIGHT))||tapped>=0)applySetting(settingsSelection);
            }
        } else if(g.state==ST_CONTEXT){
            if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&touch.py>=197&&touch.py<234)){
                g.state=ST_TITLE;audioPlaySfx(SFX_MENU_CONFIRM);
            }else{
                if(down&KEY_DUP){contextSelection=(contextSelection+CONTEXT_SECTION_COUNT-1)%CONTEXT_SECTION_COUNT;audioPlaySfx(SFX_MENU);}
                if(down&KEY_DDOWN){contextSelection=(contextSelection+1)%CONTEXT_SECTION_COUNT;audioPlaySfx(SFX_MENU);}
                bool tapped=(down&KEY_TOUCH)&&touch.px>=5&&touch.px<315&&touch.py>=CONTEXT_ROW_Y&&touch.py<CONTEXT_ROW_Y+CONTEXT_ROW_H*CONTEXT_SECTION_COUNT&&(touch.py-CONTEXT_ROW_Y)%CONTEXT_ROW_H<CONTEXT_ROW_BOX;
                if(tapped)contextSelection=(touch.py-CONTEXT_ROW_Y)/CONTEXT_ROW_H;
                if((down&KEY_A)||tapped){
                    if(contextSelection==4)openTravelerMap(ST_CONTEXT);
                    else if(contextSelection==5){eggSelection=0;g.state=ST_EGGS;}
                    else{g.state=contextSelection==0?ST_NOTES:contextSelection==1?ST_INDEX:contextSelection==2?ST_DIVINE:ST_LEGACY;audioPlaySfx(SFX_MENU_CONFIRM);}
                }
            }
        } else if(g.state==ST_WORLD_MAP){
            if(before==ST_WORLD_MAP){
                bool back=(down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&touch.py>=197&&touch.py<234);
#ifdef ZA_PC
                back=back||pcPressed(SDL_SCANCODE_T);
#endif
                if(back)closeTravelerMap();
            }
        } else if(g.state==ST_LEGACY){
            if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&touch.py>=197&&touch.py<234)){g.state=ST_CONTEXT;audioPlaySfx(SFX_MENU_CONFIRM);}
            else {int old=legacySelection;
                if(down&(KEY_DLEFT|KEY_DUP))legacySelection=legacyStep(legacySelection,-1);
                if(down&(KEY_DRIGHT|KEY_DDOWN))legacySelection=legacyStep(legacySelection,1);
                if(down&KEY_L)legacySelection=legacyStep(legacySelection,-10);
                if(down&KEY_R)legacySelection=legacyStep(legacySelection,10);
                if(down&KEY_X)legacySelection=0;
                if(down&KEY_Y)legacySelection=LEGACY_COUNT-1;
                if(down&KEY_TOUCH){int x=touch.px,y=touch.py;
                    if(y>=126&&y<158)legacySelection=legacyStep(legacySelection,x<160?-1:1);
                    if(y>=162&&y<191){if(x<80)legacySelection=0;else if(x<160)legacySelection=legacyStep(legacySelection,-10);else if(x<240)legacySelection=legacyStep(legacySelection,10);else legacySelection=LEGACY_COUNT-1;}
                }
                if(old!=legacySelection)audioPlaySfx(SFX_MENU);
            }
        } else if(g.state==ST_DIVINE){
            if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&touch.py>=197&&touch.py<234)){
                g.state=ST_CONTEXT;audioPlaySfx(SFX_MENU_CONFIRM);
            }else{
                if(down&(KEY_DUP|KEY_DDOWN|KEY_DLEFT|KEY_DRIGHT)){divineSelection=(divineSelection+1)%DIVINE_COUNT;audioPlaySfx(SFX_MENU);}
                if((down&KEY_TOUCH)&&touch.px>=5&&touch.px<315&&touch.py>=45&&touch.py<179&&(touch.py-45)%70<64){
                    divineSelection=(touch.py-45)/70;audioPlaySfx(SFX_MENU);
                }
            }
        } else if(g.state==ST_NOTES){
            if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&touch.py>=197&&touch.py<234)){
                g.state=ST_CONTEXT;audioPlaySfx(SFX_MENU_CONFIRM);
            }else{
                if(down&KEY_DUP){contextNoteSelection=loreTimelineStep(contextNoteSelection,-1);audioPlaySfx(SFX_MENU);}
                if(down&KEY_DDOWN){contextNoteSelection=loreTimelineStep(contextNoteSelection,1);audioPlaySfx(SFX_MENU);}
                if((down&(KEY_DLEFT|KEY_L))||((down&KEY_TOUCH)&&touch.py>=9&&touch.py<34&&touch.px>=247&&touch.px<277)){
                    int page=contextNoteSelection/CONTEXT_NOTE_PER_PAGE;
                    if(page>0){contextNoteSelection=(page-1)*CONTEXT_NOTE_PER_PAGE;audioPlaySfx(SFX_MENU);}
                }
                if((down&(KEY_DRIGHT|KEY_R))||((down&KEY_TOUCH)&&touch.py>=9&&touch.py<34&&touch.px>=280&&touch.px<310)){
                    int next=(contextNoteSelection/CONTEXT_NOTE_PER_PAGE+1)*CONTEXT_NOTE_PER_PAGE;
                    if(next<LORE_LOG_COUNT){contextNoteSelection=next;audioPlaySfx(SFX_MENU);}
                }
                if((down&KEY_TOUCH)&&touch.px>=5&&touch.px<315&&touch.py>=54&&touch.py<54+CONTEXT_NOTE_PER_PAGE*27&&(touch.py-54)%27<25){
                    int i=(contextNoteSelection/CONTEXT_NOTE_PER_PAGE)*CONTEXT_NOTE_PER_PAGE+(touch.py-54)/27;
                    if(i<LORE_LOG_COUNT){contextNoteSelection=i;audioPlaySfx(SFX_MENU);}
                }
            }
        } else if(g.state==ST_INDEX){
            if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&touch.py>=197&&touch.py<234)){
                g.state=ST_CONTEXT;audioPlaySfx(SFX_MENU_CONFIRM);
            }else{
                if(down&KEY_DLEFT){indexStep(-1);audioPlaySfx(SFX_MENU);}
                if(down&KEY_DRIGHT){indexStep(1);audioPlaySfx(SFX_MENU);}
                if(down&(KEY_DUP|KEY_DDOWN)){indexCategory=(indexCategory+((down&KEY_DUP)?2:1))%3;audioPlaySfx(SFX_MENU);}
                if(down&KEY_L){indexCategory=(indexCategory+2)%3;audioPlaySfx(SFX_MENU);}
                if(down&KEY_R){indexCategory=(indexCategory+1)%3;audioPlaySfx(SFX_MENU);}
                if((down&KEY_TOUCH)&&indexTouch(touch.px,touch.py))audioPlaySfx(SFX_MENU);
            }
        } else if(g.state==ST_PAUSE) {
            if(down&(KEY_START|KEY_B))g.state=ST_PLAY;
            else{
                if(down&KEY_DUP){pauseSelection=menuWrap(pauseSelection,-1,PAUSE_MENU_COUNT);audioPlaySfx(SFX_MENU);}
                if(down&KEY_DDOWN){pauseSelection=menuWrap(pauseSelection,1,PAUSE_MENU_COUNT);audioPlaySfx(SFX_MENU);}
                int tapped=(down&KEY_TOUCH)?menuRowAt(touch.px,touch.py,MENU_Y,MENU_PITCH,MENU_H,PAUSE_MENU_COUNT):-1;
                if(tapped>=0)pauseSelection=tapped;
                if((down&KEY_A)||tapped>=0){
                    if(pauseSelection==PAUSE_RESUME)g.state=ST_PLAY;
                    else if(pauseSelection==PAUSE_RESTART)requestNewRun(currentMap,ST_PAUSE);
                    else if(pauseSelection==PAUSE_SAVE)saveRunAndQuit();
                    else if(pauseSelection==PAUSE_SETTINGS)openSettings(ST_PAUSE);
                    else g.state=ST_TITLE;
                    audioPlaySfx(SFX_MENU_CONFIRM);
                }
            }
        } else if(g.state==ST_DEATH){
            g.deathTime+=1.0f/60.0f;
            if(g.deathTime>=5.0f||(g.deathTime>=1.25f&&(down&KEY_A))){
                if(qualifies(g.score)){g.state=ST_NAME;recordScore();}
                else g.state=ST_OVER;
            }
        } else if(g.state==ST_EGGS){
            if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&touch.py>=197)){g.state=ST_CONTEXT;}
            else {
                if(down&KEY_DUP)eggSelection=(eggSelection+E_COUNT-1)%E_COUNT;
                if(down&KEY_DDOWN)eggSelection=(eggSelection+1)%E_COUNT;
                if(down&KEY_DLEFT)eggSelection=(eggSelection+E_COUNT-5)%E_COUNT;
                if(down&KEY_DRIGHT)eggSelection=(eggSelection+5)%E_COUNT;
                if((down&KEY_TOUCH)&&touch.py>=45&&touch.py<175){int i=eggSelection/5*5+(touch.py-45)/26;if(i<E_COUNT)eggSelection=i;}
                if((down&KEY_A)||(down&KEY_TOUCH&&touch.py>=175&&touch.py<197)){
                    if(eggSelection==E_HERO&&eggHas(&eggs,E_HERO)){eggs.skin=!eggs.skin;eggsDirty=true;saveEggs();}
                }
            }
        } else if(g.state==ST_EGG_FOUND){
            if((down&(KEY_A|KEY_B|KEY_START))||(down&KEY_TOUCH&&touch.py>=197))g.state=ST_PLAY;
        } else if(g.state==ST_LOG){
            if(down&(KEY_A|KEY_B|KEY_START)){g.state=ST_PLAY;audioPlaySfx(SFX_MENU_CONFIRM);}
        } else if(g.state==ST_OVER&&((down&KEY_A)||(down&KEY_SELECT))) requestNewRun(selectedLevel,ST_TITLE);

        if(before==ST_PLAY&&g.state!=ST_PLAY){flushDefeatRecords();saveProgress();saveEggs();}
        if(before==ST_LOG&&g.state!=ST_LOG)writeContextRecord();
        if(before==ST_EGG_FOUND&&g.state!=ST_EGG_FOUND)saveEggs();
        // Keep the soundtrack in sync with the final state of this frame.
        audioSetMusic(g.state==ST_BOOT?MUSIC_BOOT:g.state==ST_PLAY?(rushWave(g.wave)?MUSIC_RUSH:currentMap>=1?MUSIC_YARD:MUSIC_OUTSKIRTS):(g.state==ST_WAVE_REWARD||g.state==ST_PAUSE||(g.state==ST_SETTINGS&&settingsReturn==ST_PAUSE)||g.state==ST_NAME||g.state==ST_OVER||g.state==ST_DEATH||g.state==ST_LOG||g.state==ST_LOADING||g.state==ST_DUNGEON_INTRO||g.state==ST_DUNGEON_CHOICE||g.state==ST_DUNGEON_SHIFT||g.state==ST_DUNGEON_MID||g.state==ST_DUNGEON_END||(g.state==ST_WORLD_MAP&&travelerReturn==ST_PLAY))?MUSIC_PAUSE:MUSIC_MENU);
        audioUpdateMusic(1.0f/60.0f);

        // The physical slider controls depth; 2DS and slider-zero use only
        // the left target, and simulation still updates once per frame.
        float slider=clampf(osGet3DSliderState(),0,1);
        bool stereo=stereoEnabled&&slider>.01f&&(g.state==ST_PLAY||g.state==ST_PAUSE);
        if(stereo&&!right){
            gfxSet3D(true);stereoOutput=true;right=C2D_CreateScreenTarget(GFX_TOP,GFX_RIGHT);
            if(!right){stereo=false;stereoEnabled=false;saveGraphicsPrefs();}
        }
        if(stereoOutput!=stereo){gfxSet3D(stereo);stereoOutput=stereo;}
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(textBuf);
        drawTopScene(top,stereo?slider:0);
        if(stereo)drawTopScene(right,-slider);
        C2D_TargetClear(bot, C2D_Color32(15, 15, 20, 255));
        C2D_SceneBegin(bot);
        drawBottom();
#ifdef ZA_PC
        pcSetPlaying(g.state==ST_PLAY);
        pcSetSceneLabel(g.state==ST_BOOT?"STARTUP":g.state==ST_LOADING?"TRAVEL":g.state==ST_WORLD_MAP?"TRAVELER'S MAP":g.state==ST_PLAY||g.state==ST_PAUSE?LEVEL_NAMES[currentMap]:"ZOMBIE ARCADE");
#endif
        C3D_FrameEnd(0);
        fpsFrames++;
        u64 now=osGetTime(),elapsed=now-fpsStart;
        serviceDefeatRecords(now);
        if(elapsed>=1000){measuredFps=(int)((1000ull*fpsFrames+elapsed/2)/elapsed);fpsFrames=0;fpsStart=now;}
    }

    flushDefeatRecords();saveProgress();saveEggs();
    writeContextRecord();writeTravelArchive();
    audioFini();
    if (cstickAvailable) irrstExit();
    C2D_TextBufDelete(textBuf);
    if(pixelFontReady)C3D_TexDelete(&pixelFontTexture);
    C2D_Fini();
    fxDeleteLightMasks();
    if (weaponArtReady) C3D_TexDelete(&weaponTexture);
    if(spriteExtraReady)C3D_TexDelete(&spriteExtraTexture);
    if (yardArtReady) C3D_TexDelete(&yardTexture);
    if (gzArtReady) C3D_TexDelete(&gzTexture);
    if (dirtArtReady) C3D_TexDelete(&dirtTexture);
    if (forestArtReady) C3D_TexDelete(&forestTexture);
    if(catArtReady) C3D_TexDelete(&catTexture);
    if(hospitalArtReady) C3D_TexDelete(&hospitalTexture);
    if (divineArtReady) C3D_TexDelete(&divineTexture);
    freeLegacyArt();
    if(travelerMapReady)C3D_TexDelete(&travelerMapTexture);
    if (fusionArtReady) C3D_TexDelete(&fusionTexture);
    if (artReady) C3D_TexDelete(&artTexture);
    gfxSet3D(false);
    C3D_Fini();
    gfxExit();
    return 0;
}
