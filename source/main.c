// Zombie Arcade 3DS - original top-down twin-stick shooter (homebrew)
// Controls: Circle Pad = move | ABXY = shoot (Y left, A right, X up, B down)
//           C-Stick (New 3DS) = shoot any direction | L/R (or ZL/ZR) = swing melee
//           D-pad Up = open nearby crate | SELECT = restart | START = pause
#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "audio.h"
#define ART32_IDS_ONLY
#include "art32.h"
#include "art32_texture.h"

#define TOP_W 400
#define TOP_H 240
#define MAX_BULLETS 96
#define MAX_ZOMBIES 80
#define MAX_PICKUPS 8

#define PLAYER_SPEED 110.0f
#define BULLET_SPEED 320.0f
#define PI_F 3.14159265f

#define MAG_SIZE 24            // one "magazine" = 24 trigger pulls
#define TIMESTOP_SECONDS 10.0f
#define CONFUSE_SECONDS 20.0f
#define WEAPON_SECONDS 25.0f
#define SWING_TIME 0.15f
#define MAP_COLS 40
#define MAP_ROWS 24
#define TILE_SIZE 20
static char MAPS[3][MAP_ROWS][MAP_COLS+1];
static void mapRect(int map,int x0,int y0,int x1,int y1,char tile) {
    for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++)
        if(x>=0&&x<MAP_COLS&&y>=0&&y<MAP_ROWS) MAPS[map][y][x]=tile;
}
static void buildMaps(void) {
    for(int m=0;m<3;m++) {
        for(int y=0;y<MAP_ROWS;y++) {
            for(int x=0;x<MAP_COLS;x++) MAPS[m][y][x]=(x==0||y==0||x==MAP_COLS-1||y==MAP_ROWS-1)?'#':'.';
            MAPS[m][y][MAP_COLS]=0;
        }
        mapRect(m,18,1,21,22,'=');
        mapRect(m,1,10,38,13,'=');
        mapRect(m,8,1,9,22,'=');
        mapRect(m,30,1,31,22,'=');
        mapRect(m,1,5,38,6,'=');
        mapRect(m,1,17,38,18,'=');
        const int hx[4]={2,24,2,24}, hy[4]={2,2,14,14};
        const int hw[4]={9,13,10,13};
        for(int h=0;h<4;h++) {
            int x=hx[h],y=hy[h],w=hw[h];
            mapRect(m,x,y,x+w,y+6,'#');
            mapRect(m,x+1,y+1,x+w-1,y+5,'i');
            MAPS[m][y+6][x+w/2]='D';
            MAPS[m][y+5][x+2]='C';
            MAPS[m][y+5][x+3]='C';
            if(h==1||h==3) MAPS[m][y+3][x+w-2]='C';
        }
        // Sidewalks frame the main streets; windows break up otherwise solid facades.
        mapRect(m,1,9,38,9,'s'); mapRect(m,1,13,38,13,'s');
        for(int h=0;h<4;h++) {
            int x=hx[h], y=hy[h], w=hw[h];
            MAPS[m][y][x+2]='W'; MAPS[m][y][x+w-2]='W';
            if(w>10) MAPS[m][y+2][x]='W';
        }
        mapRect(m,12,2,13,4,'#'); mapRect(m,34,10,37,11,'#');
        mapRect(m,3,21,6,21,'#'); mapRect(m,14,19,16,20,'#');
        for(int k=0;k<3;k++) {
            int x=14+k*8, y=8+(k%2)*8;
            MAPS[m][y][x]='C'; MAPS[m][y][x+1]='C';
        }
        if(m==1) { mapRect(m,14,2,16,4,'#'); mapRect(m,34,19,37,21,'#'); }
        if(m==2) { mapRect(m,12,14,15,16,'#'); mapRect(m,34,2,37,4,'#'); }
    }
}
static int currentMap=0, selectedLevel=0, menuSelection=0, pauseSelection=0;
static bool soundEnabled=true;
static bool secretRoomOpen=false;
static bool survivalMode=false;
static const char *LEVEL_NAMES[3]={"THE OUTSKIRTS","ABANDONED YARD","DEAD ZONE"};
static bool mapBlocked(float x, float y) {
    int col = (int)floorf(x / TILE_SIZE), row = (int)floorf(y / TILE_SIZE);
    if (col < 0 || col >= MAP_COLS || row < 0 || row >= MAP_ROWS) return true;
    char tile = MAPS[currentMap][row][col];
    return tile == '#' || tile == 'W' || tile == 'C';
}

// All moving bodies use the same tile geometry. No decorative/secret-room
// overlay is allowed to create collision that is absent from the map itself.
static bool mapBlockedBody(float x, float y, float radius) {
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
#define SAVE_PATH "sdmc:/3ds/zombiearcade.sav"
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
    mkdir("sdmc:/3ds", 0777); // harmless if it already exists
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
    "2X SCORE", "FIRE ROUNDS", "MELEE", "TIME STOP", "LIFE"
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
typedef enum { W_NONE, W_KNIFE, W_SWORD, W_MACE, W_SHIELD, W_COUNT } Weapon;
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
};

static u32 wColor(int w, int a) { return C2D_Color32(WEAPONS[w].rgb[0], WEAPONS[w].rgb[1], WEAPONS[w].rgb[2], a); }

// ---------------------------------------------------------------- game types
typedef enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_NAME, ST_OVER } State;
typedef enum { LIGHT_CYCLE, LIGHT_DAY, LIGHT_NORMAL, LIGHT_NIGHT, LIGHT_DUSK, LIGHT_COUNT } LightingMode;
static LightingMode lightingMode=LIGHT_CYCLE;
static const char *LIGHT_MODES[LIGHT_COUNT]={"CYCLE","DAY","NORMAL","NIGHT","DUSK"};
static const char *LIGHT_GRADES[4]={"NORMAL","DAY","DUSK","NIGHT"};

typedef enum { Z_NORMAL, Z_RUNNER, Z_TANK, Z_SPITTER } ZombieKind;
typedef struct { float x, y, vx, vy; bool active, pierce, fire, hostile; int hit[2]; } Bullet;
typedef struct { float x, y; int hp, maxHp; bool active, alerted; float wa, wt, burn, burnTick, spitCd, groanCd, alertTimer; bool boss; ZombieKind kind; } Zombie;
typedef struct { float x, y, life; PowerType type; bool active, rareWeapon; Weapon dropWeapon; } Pickup;

typedef struct {
    State state;
    float px, py, face, invuln, fireCd;
    float camX, camY;
    float lightClock,lootNotice;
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
    int zombieKills[4];
    bool openedCrates[MAP_ROWS][MAP_COLS];
} Game;

static Game g;
static C2D_TextBuf textBuf;
static float animClock = 0.0f;
static bool playerMoving = false;
static int bottomTab = 0;

static float frand(void) { return rand() / (float)RAND_MAX; }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float dist2(float ax, float ay, float bx, float by) {
    float dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}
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
static bool nearestCrate(int *bestCol,int *bestRow) {
    int c=(int)(g.px/TILE_SIZE),r=(int)(g.py/TILE_SIZE),bc=-1,br=-1;
    float best=30.0f*30.0f;
    for(int row=r-2;row<=r+2;row++) for(int col=c-2;col<=c+2;col++) {
        if(row<1||row>=MAP_ROWS-1||col<1||col>=MAP_COLS-1) continue;
        if(MAPS[currentMap][row][col]!='C'||g.openedCrates[row][col]) continue;
        float distance=dist2(col*TILE_SIZE+10,row*TILE_SIZE+10,g.px,g.py);
        if(distance<best && crateReachable(col,row)) {best=distance;bc=col;br=row;}
    }
    if(bc<0) return false;
    if(bestCol) *bestCol=bc;
    if(bestRow) *bestRow=br;
    return true;
}
static void searchContainer(void) {
    int col,row;
    g.lootNotice=2.2f;
    if(!nearestCrate(&col,&row)) {g.lootResult=1;return;}
    g.openedCrates[row][col]=true;
    int reward=rand()%4;
    // Keep loot run-based; a duplicate equipment roll becomes a medkit.
    if((reward==0&&g.silencer)||(reward==1&&g.quietShoes)) reward=3;
    if(reward==0) g.silencer=true;
    else if(reward==1) g.quietShoes=true;
    else if(reward==2) g.damageUpgrade++;
    else g.medkits++;
    g.lootResult=2+reward;
    bottomTab=1;
    audioPlaySfx(SFX_LEVEL);
}

static void resetGame(void) {
    memset(&g, 0, sizeof g);
    g.state = ST_PLAY;
    g.level = selectedLevel;
    g.survival = survivalMode;
    secretRoomOpen = false;
    currentMap = selectedLevel;
    g.px = 19.5f * TILE_SIZE;
    g.py = 11.5f * TILE_SIZE;
    if (mapBlocked(g.px, g.py)) {
        for (int row=1; row<MAP_ROWS-1; row++) for (int col=1; col<MAP_COLS-1; col++) {
            if ((MAPS[currentMap][row][col] == '.' || MAPS[currentMap][row][col] == 's' || MAPS[currentMap][row][col] == '=')) { g.px=col*TILE_SIZE+10; g.py=row*TILE_SIZE+10; row=MAP_ROWS; break; }
        }
    }
    g.camX=clampf(g.px-TOP_W*0.5f,0,MAP_COLS*TILE_SIZE-TOP_W);
    g.camY=clampf(g.py-TOP_H*0.5f,0,MAP_ROWS*TILE_SIZE-TOP_H);
    g.lives = g.survival ? 1 : 3;
    g.newRank = -1;
    g.waveDelay = 1.0f;
    g.medkits = 1;
    bottomTab = 0;
}

static int multiplier(void) { return 1 + (g.combo / 10 > 9 ? 9 : g.combo / 10); }

static void shoot(float angle) {
    audioPlaySfx(SFX_SHOOT);
    float noiseRadius = g.silencer ? 58.0f : 190.0f;
    for (int zi=0; zi<MAX_ZOMBIES; zi++) if (g.zombies[zi].active && dist2(g.zombies[zi].x,g.zombies[zi].y,g.px,g.py) < noiseRadius*noiseRadius) { g.zombies[zi].alerted=true; g.zombies[zi].alertTimer=9.0f; }
    bool fire = g.fireAmmo > 0;
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!g.bullets[i].active) {
            g.bullets[i] = (Bullet){ .x = g.px, .y = g.py,
                .vx = cosf(angle) * BULLET_SPEED, .vy = sinf(angle) * BULLET_SPEED,
                .active = true, .fire = fire, .pierce = fire || g.timer[PU_PIERCE] > 0,
                .hit = { -1, -1 } };
            return;
        }
    }
}

static bool spawnZombie(void) {
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        if (g.zombies[i].active) continue;

        // Pick a genuinely walkable tile anywhere on the current map. This
        // prevents edge spawns inside border walls and avoids spawning on crates.
        float x=0.0f, y=0.0f;
        bool found=false;
        for (int attempt=0; attempt<160; attempt++) {
            int col=1+rand()%(MAP_COLS-2);
            int row=1+rand()%(MAP_ROWS-2);
            if (MAPS[currentMap][row][col] != '.' && MAPS[currentMap][row][col] != 's' && MAPS[currentMap][row][col] != '=' && MAPS[currentMap][row][col] != 'i') continue;
            float tx=col*TILE_SIZE+TILE_SIZE*0.5f;
            float ty=row*TILE_SIZE+TILE_SIZE*0.5f;
            if (mapBlockedBody(tx,ty,7.0f)) continue;
            if (dist2(tx,ty,g.px,g.py) < 105.0f*105.0f) continue;
            x=tx; y=ty; found=true; break;
        }
        if (!found) return false;

        bool boss = (g.wave > 0 && g.wave % 5 == 0 && g.toSpawn == 1);
        ZombieKind kind = Z_NORMAL;
        if (!boss) { int roll = rand() % 100; if (roll < 14) kind = Z_RUNNER; else if (roll < 25) kind = Z_TANK; else if (roll < 39) kind = Z_SPITTER; }
        int hp = boss ? (18 + g.wave * 3 + g.level * 4) : (3 + g.wave / 4 + g.level * 2);
        if (kind == Z_RUNNER) hp = hp > 2 ? hp - 1 : hp;
        if (kind == Z_TANK) hp *= 3;
        if (kind == Z_SPITTER) hp += 2;
        g.zombies[i] = (Zombie){ .x=x, .y=y, .hp=hp, .maxHp=hp, .active=true, .boss=boss, .kind=kind, .spitCd=1.0f + frand() * 1.5f, .groanCd=0.8f + frand() * 2.0f };
        return true;
    }
    return false;
}

static PowerType randomPower(void) {
    PowerType t = (PowerType)(rand() % PU_COUNT);
    // Time Stop and Extra Life are rare: usually reroll into a common powerup.
    if ((t == PU_LIFE || t == PU_TIMESTOP) && frand() > 0.4f) t = (PowerType)(rand() % PU_TIMESTOP);
    return t;
}

static void dropPickup(float x, float y) {
    for (int i = 0; i < MAX_PICKUPS; i++) {
        if (!g.pickups[i].active) {
            g.pickups[i] = (Pickup){ .x=x, .y=y, .life=8.0f, .type=randomPower(), .active=true };
            return;
        }
    }
}

static void dropRareWeapon(float x, float y) {
    for (int i = 0; i < MAX_PICKUPS; i++) if (!g.pickups[i].active) {
        g.pickups[i] = (Pickup){ .x=x, .y=y, .life=14.0f, .type=PU_MELEE, .active=true,
            .rareWeapon=true, .dropWeapon=(Weapon)(1 + rand() % (W_COUNT - 1)) };
        return;
    }
}

static void killZombie(Zombie *z, bool canDrop) {
    z->active = false;
    if ((unsigned)z->kind < 4) g.zombieKills[z->kind]++;
    g.combo++;
    g.score += (z->boss ? (1000 + g.wave * 100) : 100) * multiplier() * (g.timer[PU_DOUBLE] > 0 ? 2 : 1) * (g.survival ? 2 : 1);
    audioPlaySfx(SFX_KILL);
    if (z->boss && canDrop) { dropPickup(z->x, z->y); dropRareWeapon(z->x + 12, z->y); }
    else if (canDrop && frand() < 0.025f) dropRareWeapon(z->x, z->y);
    else if (canDrop && frand() < (0.08f + (g.wave < 20 ? g.wave : 20) * 0.006f)) dropPickup(z->x, z->y);
}

static void endGame(void) {
    g.state = qualifies(g.score) ? ST_NAME : ST_OVER;
}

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
    g.swingCd = w->cooldown;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &g.zombies[i];
        if (!z->active) continue;
        float dx = z->x - g.px, dy = z->y - g.py;
        float d = sqrtf(dx * dx + dy * dy);
        // A melee swing hits reliably in close range, including enemies beside/behind the survivor.
        if (d > w->range + 16.0f) continue;
        if (d > 0.01f) {
            float kx=z->x+dx/d*w->knock, ky=z->y+dy/d*w->knock;
            if (!mapBlockedBody(kx,ky,7.0f)) { z->x=kx; z->y=ky; }
        }
        z->hp -= (w->damage + 1);
        if (z->hp <= 0) killZombie(z, true);
    }
}

// ---------------------------------------------------------------- simulation
static void update(float dt, u32 held, circlePosition cp, circlePosition cs) {
    animClock += dt;
    g.lightClock += dt;
    if(g.lightClock>=160.0f) g.lightClock-=160.0f;
    if(g.lootNotice>0) g.lootNotice-=dt;
    // movement (circle pad dy is up-positive, screen y is down-positive)
    float speed = PLAYER_SPEED * (g.quietShoes ? 1.12f : 1.0f) * (g.timer[PU_SPEED] > 0 ? 1.6f : 1.0f);
    float mx = cp.dx, my = -cp.dy;
    if (fabsf(mx) < 15) mx = 0;
    if (fabsf(my) < 15) my = 0;
    playerMoving = (mx != 0.0f || my != 0.0f);
    float nextX = clampf(g.px + mx / 156.0f * speed * dt, 10, MAP_COLS*TILE_SIZE - 10);
    float nextY = clampf(g.py + my / 156.0f * speed * dt, 10, MAP_ROWS*TILE_SIZE - 10);
    if (!mapBlockedBody(nextX, g.py, 7.0f)) g.px = nextX;
    if (!mapBlockedBody(g.px, nextY, 7.0f)) g.py = nextY;

    g.camX=clampf(g.px-TOP_W*0.5f,0,MAP_COLS*TILE_SIZE-TOP_W);
    g.camY=clampf(g.py-TOP_H*0.5f,0,MAP_ROWS*TILE_SIZE-TOP_H);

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

    // facing (used by melee): aim direction wins, otherwise movement direction
    if (ax != 0 || ay != 0) g.face = atan2f(ay, ax);
    else if (mx != 0 || my != 0) g.face = atan2f(my, mx);

    // gun
    g.fireCd -= dt;
    if ((ax != 0 || ay != 0) && g.fireCd <= 0) {
        float a = atan2f(ay, ax);
        shoot(a);
        if (g.timer[PU_SPREAD] > 0) { shoot(a - 0.3f); shoot(a + 0.3f); }
        if (g.fireAmmo > 0) g.fireAmmo--;
        g.fireCd = g.timer[PU_RAPID] > 0 ? 0.08f : 0.18f;
    }

    // melee
    if (g.swingT > 0) g.swingT -= dt;
    if (g.swingCd > 0) g.swingCd -= dt;
    if (g.weapon != W_NONE) {
        g.weaponT -= dt;
        if (g.weaponT <= 0) g.weapon = W_NONE;
    }
    if (g.weapon != W_NONE && (held & (KEY_L | KEY_R | KEY_ZL | KEY_ZR)) && g.swingCd <= 0) swingMelee();

    // timers. When Time Stop runs out, the zombies lose track of the player.
    bool wasStopped = g.timer[PU_TIMESTOP] > 0;
    for (int t = 0; t < PU_COUNT; t++) if (g.timer[t] > 0) g.timer[t] -= dt;
    if (wasStopped && g.timer[PU_TIMESTOP] <= 0) g.confuse = CONFUSE_SECONDS;
    else if (!wasStopped && g.confuse > 0) g.confuse -= dt;
    bool stopped = g.timer[PU_TIMESTOP] > 0;
    if (g.invuln > 0) g.invuln -= dt;

    // bullets (keep flying during a time stop, and zombies still take damage)
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g.bullets[i];
        if (!b->active) continue;
        float oldX=b->x, oldY=b->y;
        float nextX=b->x+b->vx*dt, nextY=b->y+b->vy*dt;
        if (bulletHitsWall(oldX,oldY,nextX,nextY)) { b->active=false; continue; }
        b->x=nextX; b->y=nextY;
        if (b->x < -5 || b->x > MAP_COLS*TILE_SIZE + 5 || b->y < -5 || b->y > MAP_ROWS*TILE_SIZE + 5) { b->active = false; continue; }
        if (b->hostile) {
            if (dist2(b->x,b->y,g.px,g.py) < 11.0f*11.0f && g.invuln <= 0) {
                b->active=false;
                if (g.shield) { g.shield=false; g.invuln=0.8f; }
                else { g.lives--; g.combo=0; g.invuln=1.5f; audioPlaySfx(SFX_HURT); if (g.lives<=0) { endGame(); return; } }
            }
            continue;
        }
        for (int j = 0; j < MAX_ZOMBIES; j++) {
            Zombie *z = &g.zombies[j];
            if (!z->active || dist2(b->x, b->y, z->x, z->y) > 9.0f * 9.0f) continue;
            if (b->pierce) {
                if (b->hit[0] == j || b->hit[1] == j) continue; // don't re-hit the same zombie
                b->hit[1] = b->hit[0];
                b->hit[0] = j;
            } else {
                b->active = false;
            }
            z->hp -= (1 + g.damageUpgrade);
            if (z->hp <= 0) {
                killZombie(z, true);
            } else if (b->fire) {            // fire rounds set the target burning
                if (z->burn <= 0) z->burnTick = 0.5f;
                z->burn = 3.0f;
            }
            if (!b->pierce) break;
        }
    }

    // zombies
    float base = 28.0f + (g.wave < 20 ? g.wave : 20) * 3.0f + g.level * 5.0f;
    float chase = g.timer[PU_FREEZE] > 0 ? 0.0f : base;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &g.zombies[i];
        if (!z->active) continue;
        if (stopped) continue; // time stopped: frozen in place and harmless (but still damageable)

        if (z->burn > 0) {
            z->burn -= dt;
            z->burnTick -= dt;
            if (z->burnTick <= 0) {
                z->burnTick += 0.5f;
                if (--z->hp <= 0) { killZombie(z, true); continue; }
            }
        }

        float sightRange = 112.0f;
        if (dist2(z->x,z->y,g.px,g.py) < sightRange*sightRange && lineOfSight(z->x,z->y,g.px,g.py)) {
            z->alerted=true; z->alertTimer=5.0f;
        }
        if (z->alerted) { z->alertTimer-=dt; if(z->alertTimer<=0) z->alerted=false; }
        if (g.confuse > 0 || !z->alerted) {
            z->wt -= dt;
            if (z->wt <= 0) { z->wa = frand() * 2.0f * PI_F; z->wt = 0.8f + frand() * 1.8f; }
            float ws = chase * (g.confuse > 0 ? 0.6f : 0.22f);
            float nx=z->x+cosf(z->wa)*ws*dt, ny=z->y+sinf(z->wa)*ws*dt;
            if(!mapBlockedBody(nx,z->y,7.0f)) z->x=nx;
            if(!mapBlockedBody(z->x,ny,7.0f)) z->y=ny;
            if(mapBlockedBody(z->x+cosf(z->wa)*8.0f,z->y+sinf(z->wa)*8.0f,7.0f))
                z->wa += (frand()<0.5f ? 1.35f : -1.35f);
        } else {
            float cx = g.px - z->x, cy = g.py - z->y;
            float cd = sqrtf(cx * cx + cy * cy);
            if (cd > 0.01f) {
                float zombieSpeed = chase * (z->boss ? 0.72f : 1.0f);
                if (z->kind == Z_RUNNER) zombieSpeed *= 1.75f;
                if (z->kind == Z_TANK) zombieSpeed *= 0.62f;
                if (z->kind == Z_SPITTER) zombieSpeed *= 0.78f;
                float step=zombieSpeed*dt;
                float desired=atan2f(cy,cx);
                // Try direct movement first, then progressively wider steering angles.
                // This makes infected go around corners instead of pressing through walls.
                const float offsets[9]={0.0f,0.55f,-0.55f,1.05f,-1.05f,1.57f,-1.57f,2.15f,-2.15f};
                float bestScore=1.0e30f, bestX=z->x, bestY=z->y;
                for(int k=0;k<9;k++) {
                    float a=desired+offsets[k];
                    float nx=z->x+cosf(a)*step, ny=z->y+sinf(a)*step;
                    if(mapBlockedBody(nx,ny,7.0f)) continue;
                    float score=dist2(nx,ny,g.px,g.py)+fabsf(offsets[k])*90.0f;
                    if(score<bestScore){bestScore=score;bestX=nx;bestY=ny;}
                }
                z->x=bestX; z->y=bestY;
            }
        }

        float dx = g.px - z->x, dy = g.py - z->y;
        float d = sqrtf(dx * dx + dy * dy);
        z->groanCd -= dt;
        if (z->groanCd <= 0.0f && d < 112.0f) {
            int groan = z->boss ? SFX_ZOMBIE_BRUTE : z->kind == Z_RUNNER ? SFX_ZOMBIE_RUNNER : z->kind == Z_TANK ? SFX_ZOMBIE_TANK : z->kind == Z_SPITTER ? SFX_ZOMBIE_SPITTER : SFX_ZOMBIE_NORMAL;
            audioPlaySfx(groan);
            z->groanCd = 3.0f + frand() * 3.5f;
        } else if (z->groanCd <= 0.0f) z->groanCd = 0.5f;
        if (z->kind == Z_SPITTER && d < 125.0f && d > 38.0f) {
            z->spitCd -= dt;
            if (z->spitCd <= 0) {
                for (int k=0;k<MAX_BULLETS;k++) if (!g.bullets[k].active) {
                    float inv = d > 0.01f ? 1.0f/d : 0.0f;
                    g.bullets[k] = (Bullet){ .x=z->x, .y=z->y, .vx=dx*inv*155.0f, .vy=dy*inv*155.0f, .active=true, .hostile=true, .hit={-1,-1} };
                    break;
                }
                z->spitCd = 2.8f;
            }
        }
        if (g.invuln <= 0 && d < (z->boss ? 16.0f : z->kind == Z_TANK ? 15.0f : 12.0f)) {
            bool blocked = g.weapon == W_SHIELD && d > 0.01f &&
                           angDiff(atan2f(-dy, -dx), g.face) < 1.2f; // zombie is in front of the shield
            if (blocked) {
                z->x -= dx / d * 22.0f; // shove it back, no damage
                z->y -= dy / d * 22.0f;
            } else if (g.shield) {
                g.shield = false;
                g.invuln = 1.0f;
            } else {
                g.lives--;
                audioPlaySfx(SFX_HURT);
                g.combo = 0;
                g.invuln = 2.0f;
                if (g.lives <= 0) { endGame(); return; }
            }
        }
    }

    // pickups
    for (int i = 0; i < MAX_PICKUPS; i++) {
        Pickup *p = &g.pickups[i];
        if (!p->active) continue;
        if (!stopped) p->life -= dt;
        if (p->life <= 0) { p->active = false; continue; }
        if (dist2(p->x, p->y, g.px, g.py) < 14.0f * 14.0f) {
            p->active = false;
            if (p->rareWeapon) {
                g.weapon = p->dropWeapon; g.weaponT = WEAPON_SECONDS * 1.5f; g.score += 500;
                audioPlaySfx(SFX_LEVEL);
                continue;
            }
            switch (p->type) {
                case PU_BOMB:
                    for (int j = 0; j < MAX_ZOMBIES; j++)
                        if (g.zombies[j].active) killZombie(&g.zombies[j], false);
                    break;
                case PU_SHIELD: g.shield = true; break;
                case PU_LIFE:
                    if (g.lives < 5) g.lives++;
                    else g.score += 500;
                    break;
                case PU_FIRE: g.fireAmmo = 2 * MAG_SIZE; break; // next two magazines
                case PU_MELEE:
                    g.weapon = (Weapon)(1 + rand() % (W_COUNT - 1));
                    g.weaponT = WEAPON_SECONDS;
                    break;
                case PU_TIMESTOP: g.timer[PU_TIMESTOP] = TIMESTOP_SECONDS; break;
                default:
                    g.timer[p->type] = (p->type == PU_FREEZE) ? 5.0f : 10.0f;
                    break;
            }
        }
    }

    // Hidden armory: after wave three, the sealed side-room door opens.
    if (g.wave >= 3 && !secretRoomOpen) { secretRoomOpen = true; audioPlaySfx(SFX_LEVEL); }
    if (secretRoomOpen && !g.secretClaimed && dist2(g.px,g.py,338,55) < 15.0f*15.0f) {
        g.secretClaimed=true; g.weapon=(Weapon)(1+rand()%(W_COUNT-1)); g.weaponT=WEAPON_SECONDS*2.0f;
        g.score+=1500; audioPlaySfx(SFX_LEVEL);
    }

    // waves (spawning pauses while time is stopped)
    if (!stopped) {
        int alive = 0;
        for (int i = 0; i < MAX_ZOMBIES; i++) if (g.zombies[i].active) alive++;
        if (g.toSpawn > 0) {
            g.spawnT -= dt;
            if (g.spawnT <= 0 && spawnZombie()) {
                g.toSpawn--;
                float gap = 0.7f - g.wave * 0.03f;
                g.spawnT = gap < 0.15f ? 0.15f : gap;
            }
        } else if (alive == 0) {
            g.waveDelay -= dt;
            if (g.waveDelay <= 0) {
                g.wave++;
                g.toSpawn = 6 + g.wave * 3 + g.level * 2 + (g.survival ? 4 : 0);
                if (g.wave % 5 == 0 && g.level < 2) { g.level++; currentMap=g.level; audioPlaySfx(SFX_LEVEL); }
                g.waveDelay = 2.0f;
            }
        }
    }
}

// ---------------------------------------------------------------- drawing
static void drawText(const char *s, float x, float y, float scale, u32 color) {
    C2D_Text t;
    C2D_TextParse(&t, textBuf, s);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.8f, scale, scale, color);
}


// Official tex3ds texture, four lighting quadrants in one atlas (one texture bind).
#define ART_ATLAS_SIZE 512
static C3D_Tex artTexture;
static Tex3DS_SubTexture artSub[4][ART_COUNT];
static bool artReady = false;
static int lightA=1,lightB=1;
static float lightMix=0.0f,lightGlow=0.0f,sunShadow=0.0f;
static const float GLOW_AMOUNTS[4]={0.45f,0.0f,0.75f,1.0f};
static const float SUN_SHADOWS[4]={0.25f,0.7f,1.0f,0.0f};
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
}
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
static inline void artGradeDraw(int grade,int id,float x,float y,float z,float w,float h,const C2D_ImageTint *tint) {
    C2D_Image image={.tex=&artTexture,.subtex=&artSub[grade][id]};
    C2D_DrawImageAt(image,x,y,z,tint,w/32.0f,h/32.0f);
}
static inline void artDraw(int id,float x,float y,float z,float w,float h,const C2D_ImageTint *tint) {
    // Preserve the existing glow texture and status-effect colors.
    if(id==ART_GLOW) {artGradeDraw(0,id,x,y,z,w,h,tint);return;}
    if(tint) {artGradeDraw(lightMix<0.5f?lightA:lightB,id,x,y,z,w,h,tint);return;}
    if(lightA==lightB||lightMix<0.01f) {artGradeDraw(lightA,id,x,y,z,w,h,NULL);return;}
    if(lightMix>0.99f) {artGradeDraw(lightB,id,x,y,z,w,h,NULL);return;}
    // During dawn/dusk both UVs come from the SAME GPU texture.
    C2D_ImageTint transition;
    C2D_AlphaImageTint(&transition,lightMix);
    artGradeDraw(lightA,id,x,y,z,w,h,NULL);
    artGradeDraw(lightB,id,x,y,z+0.0002f,w,h,&transition);
}
static void environmentGlow(float x,float y,float w,float h) {
    if(lightGlow<0.01f) return;
    C2D_ImageTint tint;
    C2D_AlphaImageTint(&tint,lightGlow);
    artDraw(ART_GLOW,x,y,0.16f,w,h,&tint);
}
static inline bool onScreen(float x,float y,float margin) {
    return x>=g.camX-margin && x<=g.camX+TOP_W+margin &&
           y>=g.camY-margin && y<=g.camY+TOP_H+margin;
}
static int artTile(int row,int col,char t) {
    unsigned hash=(unsigned)(row*73+col*151+row*col*11+currentMap*19);
    int house=((row>=14?2:0)+(col>=24?1:0))%3;
    switch(t) {
    case '#': return ART_WALL0+house;
    case 'W': return ART_WINDOW0+house;
    case 's': return ART_SIDE0+(hash%2);
    case '=':
        if ((row==5||row==10||row==17)&&col%2==0) return ART_ROAD1;
        if ((col==8||col==19||col==30)&&row%2==0) return ART_ROAD2;
        return hash%8==0?ART_ROAD3:ART_ROAD0;
    case 'i':
        if (hash%17==0) return ART_FLOORBLOOD;
        if (house!=1 && hash%13==0) return ART_RUG;
        return ART_FLOOR0+house;
    case 'C': return g.openedCrates[row][col]?ART_CRATEOPEN:ART_CRATE;
    case 'D': return ART_DOOR;
    default: return hash%23==0?ART_GRASS3:hash%13==0?ART_GRASS2:ART_GRASS0+(hash%2);
    }
}
static void drawArtTiles(int minCol,int maxCol,int minRow,int maxRow) {
    // The road wreck is exactly the pre-existing 4x2 blocked rectangle.
    for(int row=minRow;row<maxRow;row++) for(int col=minCol;col<maxCol;col++) {
        char t=MAPS[currentMap][row][col];
        if(row>=10&&row<=11&&col>=34&&col<=37&&t=='#') {
            artDraw(ART_ROAD0,col*TILE_SIZE,row*TILE_SIZE,0.10f,20,20,NULL);
            continue;
        }
        artDraw(artTile(row,col,t),col*TILE_SIZE,row*TILE_SIZE,0.10f,20,20,NULL);
    }
    if(onScreen(720,220,55)) {
        artDraw(ART_CARL,680,200,0.15f,40,40,NULL);
        artDraw(ART_CARR,720,200,0.15f,40,40,NULL);
    }
    // Sunlight and long dusk shadows fall only across WALKABLE tiles.
    if(sunShadow>0.02f) {
        float length=3.0f+5.0f*sunShadow;
        u32 color=C2D_Color32(25,24,48,(int)(65*sunShadow));
        for(int row=minRow;row<maxRow;row++) for(int col=minCol;col<maxCol;col++) {
            char tile=MAPS[currentMap][row][col];
            if(tile!='#'&&tile!='W') continue;
            float x=col*20.0f,y=row*20.0f;
            if(col+1<MAP_COLS && !mapBlocked(x+30,y+10)) C2D_DrawRectSolid(x+20,y+2,0.14f,length,18,color);
            if(row+1<MAP_ROWS && !mapBlocked(x+10,y+30)) C2D_DrawRectSolid(x+2,y+20,0.14f,18,length,color);
        }
    }
    // Pools of amber light blend across adjacent tiles, after drawing the ground.
    int r0=minRow>2?minRow-2:0, c0=minCol>2?minCol-2:0;
    int r1=maxRow+2<MAP_ROWS?maxRow+2:MAP_ROWS, c1=maxCol+2<MAP_COLS?maxCol+2:MAP_COLS;
    for(int row=r0;row<r1;row++) for(int col=c0;col<c1;col++) {
        if(MAPS[currentMap][row][col]=='W') {
            environmentGlow(col*20-22,row*20-18,64,64);
        }
    }
    // Street lighting sits on existing solid boundary blocks, not in walk lanes.
    const int lamps[4][2]={{12,4},{14,19},{3,21},{6,21}};
    for(int i=0;i<4;i++) {
        int col=lamps[i][0],row=lamps[i][1];
        if(MAPS[currentMap][row][col]!='#'||!onScreen(col*20+10,row*20+10,45)) continue;
        environmentGlow(col*20-30,row*20-30,80,80);
        artDraw(ART_LAMP,col*20,row*20-5,0.19f,20,25,NULL);
    }
}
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
    prepareLight();
    bool stopped = g.timer[PU_TIMESTOP] > 0;
    C3D_Mtx cameraView;
    C2D_ViewSave(&cameraView);
    C2D_ViewTranslate(-g.camX,-g.camY);
    // Pixel-art industrial floor: concrete seams, grit, wall caps and timber crates.
    int minCol=(int)(g.camX/TILE_SIZE), maxCol=(int)((g.camX+TOP_W)/TILE_SIZE)+1;
    int minRow=(int)(g.camY/TILE_SIZE), maxRow=(int)((g.camY+TOP_H)/TILE_SIZE)+1;
    if(maxCol>MAP_COLS)maxCol=MAP_COLS;
    if(maxRow>MAP_ROWS)maxRow=MAP_ROWS;
    if (artReady) drawArtTiles(minCol,maxCol,minRow,maxRow);
    else for (int row = minRow; row < maxRow; row++) for (int col = minCol; col < maxCol; col++) {
        char tile = MAPS[currentMap][row][col];
        float x = col * TILE_SIZE, y = row * TILE_SIZE;
        if (tile == '#' || tile == 'W') {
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
        } else if (tile=='=') {
            C2D_DrawRectSolid(x,y,0.1f,20,20,C2D_Color32(31,39,45,255));
            C2D_DrawRectSolid(x+1,y+1,0.12f,18,18,C2D_Color32(43,49,51,255));
            if ((row%4)==1) C2D_DrawRectSolid(x+2,y+9,0.13f,16,1,C2D_Color32(170,133,86,110));
            if ((col%7)==0) C2D_DrawRectSolid(x+9,y+3,0.13f,1,3,C2D_Color32(100,103,91,255));
            if ((col%13)==4 && (row%3)==1) {
                C2D_DrawRectSolid(x+3,y+3,0.14f,14,2,C2D_Color32(205,157,87,255));
                C2D_DrawRectSolid(x+8,y+5,0.14f,4,3,C2D_Color32(255,207,124,110));
            }
        } else if (tile=='i') {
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
            if (tile=='D') {
                C2D_DrawRectSolid(x+2,y+1,0.14f,16,19,C2D_Color32(78,47,31,255));
                C2D_DrawRectSolid(x+4,y+3,0.15f,12,15,C2D_Color32(117,72,43,255));
                C2D_DrawRectSolid(x+13,y+10,0.16f,2,2,C2D_Color32(236,190,91,255));
            }
        }
    }
    if (stopped)
        C2D_DrawRectSolid(g.camX, g.camY, 0.2f, TOP_W, TOP_H, C2D_Color32(110, 90, 170, 110));

    if (secretRoomOpen) {
        C2D_DrawRectSolid(308,33,0.22f,54,44,C2D_Color32(55,45,30,255));
        C2D_DrawRectSolid(300,25,0.23f,70,8,C2D_Color32(130,105,70,255));
        C2D_DrawRectSolid(300,77,0.23f,70,8,C2D_Color32(130,105,70,255));
        C2D_DrawRectSolid(300,25,0.23f,8,22,C2D_Color32(130,105,70,255));
        C2D_DrawRectSolid(300,63,0.23f,8,22,C2D_Color32(130,105,70,255));
        C2D_DrawRectSolid(362,25,0.23f,8,60,C2D_Color32(130,105,70,255));
        if (!g.secretClaimed) { C2D_DrawRectSolid(330,47,0.3f,16,16,C2D_Color32(245,190,55,255)); drawText("!",335,48,0.65f,C2D_Color32(35,25,10,255)); }
    }
    for (int i = 0; i < MAX_PICKUPS; i++) {
        Pickup *p = &g.pickups[i];
        if (!p->active || !onScreen(p->x,p->y,18)) continue;
        if (p->life < 2.0f && ((int)(p->life * 8)) % 2) continue;
        u32 pc = p->rareWeapon ? C2D_Color32(255,205,60,255) : puColor(p->type,255);
        C2D_DrawRectSolid(p->x-7,p->y-5,0.30f,14,11,C2D_Color32(24,29,31,255));
        C2D_DrawRectSolid(p->x-6,p->y-6,0.31f,12,11,pc);
        C2D_DrawRectSolid(p->x-4,p->y-4,0.32f,8,2,C2D_Color32(255,255,255,210));
        C2D_DrawRectSolid(p->x-2,p->y-3,0.33f,4,7,C2D_Color32(28,35,39,255));
        C2D_DrawRectSolid(p->x-4,p->y-1,0.34f,8,3,C2D_Color32(28,35,39,255));
        if (p->rareWeapon) {
            C2D_DrawRectSolid(p->x-1,p->y-9,0.35f,2,7,C2D_Color32(255,240,160,255));
            C2D_DrawRectSolid(p->x-4,p->y-8,0.35f,8,2,C2D_Color32(255,240,160,255));
        }
    }
    bool frozen = g.timer[PU_FREEZE] > 0;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &g.zombies[i];
        if (!z->active || !onScreen(z->x,z->y,40)) continue;
        u32 col = z->boss ? C2D_Color32(165, 65, 45, 255) : z->kind == Z_RUNNER ? C2D_Color32(80, 220, 100, 255) : z->kind == Z_TANK ? C2D_Color32(135, 95, 65, 255) : z->kind == Z_SPITTER ? C2D_Color32(170, 90, 205, 255) : C2D_Color32(70, 170, 70, 255);
        if (g.confuse > 0) col = C2D_Color32(150, 170, 70, 255);       // lost: sickly yellow-green
        if (frozen) col = C2D_Color32(140, 200, 255, 255);
        if (stopped) col = C2D_Color32(130, 130, 150, 255);            // time-stopped: grey
        if (z->burn > 0) col = ((int)(z->burn * 10)) % 2 ? C2D_Color32(255, 140, 30, 255)
                                                         : C2D_Color32(200, 50, 20, 255);
        // 12x12 pixel sprite; silhouettes and palette distinguish each infected class.
        float body = z->boss ? 1.65f : z->kind == Z_TANK ? 1.30f : z->kind == Z_RUNNER ? 0.88f : 1.0f;
        int palette = z->boss ? 1 : z->kind == Z_TANK ? 2 : z->kind == Z_SPITTER ? 3 : 0;
        C2D_DrawRectSolid(z->x-8*body,z->y+7*body,0.36f,16*body,3*body,C2D_Color32(10,14,13,135));
        float stride = animClock * (z->kind == Z_RUNNER ? 17.0f : z->kind == Z_TANK || z->boss ? 6.5f : 10.5f) + i * 0.73f;
        float step = sinf(stride);
        float bob = fabsf(sinf(stride)) * (z->kind == Z_TANK || z->boss ? 1.0f : 1.7f);
        if (artReady) {
            int base=z->boss?ART_BOSS0:z->kind==Z_TANK?ART_TANK0:z->kind==Z_RUNNER?ART_RUNNER0:z->kind==Z_SPITTER?ART_SPITTER0:ART_NORMAL0;
            C2D_ImageTint tint;
            bool effect=frozen||stopped||g.confuse>0||z->burn>0;
            if(effect) C2D_PlainImageTint(&tint,col,0.40f);
            int frame=(frozen||stopped)?0:artFrame(step);
            drawArtActor(base+frame,z->x,z->y-((frozen||stopped)?0:bob*0.5f),0.39f,25.0f*body,effect?&tint:NULL);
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
        if (!z->boss) {
            for (int hp = 0; hp < z->hp && hp < 8; hp++)
                C2D_DrawRectSolid(z->x - 6 + hp * 2, z->y - 13, 0.45f, 1.5f, 2, C2D_Color32(255, 90, 80, 230));
        } else {
            C2D_DrawRectSolid(z->x - 12, z->y - 20, 0.45f, 24, 3, C2D_Color32(35, 15, 15, 255));
            C2D_DrawRectSolid(z->x - 12, z->y - 20, 0.46f, 24.0f * z->hp / z->maxHp, 3, C2D_Color32(255, 65, 45, 255));
        }
    }
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g.bullets[i];
        if (!b->active || !onScreen(b->x,b->y,8)) continue;
        if (b->hostile) C2D_DrawCircleSolid(b->x, b->y, 0.45f, 4.0f, C2D_Color32(90, 255, 80, 255));
        else if (b->fire) C2D_DrawCircleSolid(b->x, b->y, 0.45f, 3.5f, C2D_Color32(255, 120, 30, 255));
        else C2D_DrawCircleSolid(b->x, b->y, 0.45f, 2.5f,
                b->pierce ? C2D_Color32(255, 255, 255, 255) : C2D_Color32(255, 230, 80, 255));
    }

    // melee weapon: held in front of the player, plus a sweeping arc while swinging
    if (g.weapon != W_NONE) {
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

    bool flash = g.invuln > 0 && ((int)(g.invuln * 10)) % 2;
    if (g.shield) C2D_DrawCircleSolid(g.px, g.py, 0.48f, 12, C2D_Color32(90, 140, 255, 110));
    if (!flash) {
        // Survivor now uses a crisp, detailed 12x12 pixel-art ranger sprite.
        C2D_DrawRectSolid(g.px-9,g.py+8,0.47f,18,3,C2D_Color32(7,12,18,145));
        float playerStride = playerMoving ? sinf(animClock * 13.0f) : 0.0f;
        float playerBob = playerMoving ? fabsf(playerStride) * 1.4f : sinf(animClock * 2.0f) * 0.25f;
        if (artReady) {
            float dx=cosf(g.face),dy=sinf(g.face);
            int dir=fabsf(dx)>fabsf(dy)?(dx>0?3:1):(dy>0?0:2);
            drawArtActor(ART_PLAYER0_0+dir*3+artFrame(playerStride),g.px,g.py-playerBob*0.4f,0.54f,28,NULL);
            // Brief muzzle flash, driven by existing shot cooldown (visual only).
            float interval=g.timer[PU_RAPID]>0?0.08f:0.18f;
            if (g.fireCd>interval-0.035f) {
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
        }
    // Restore only after every world-space actor, including the survivor and melee,
    // has been drawn. Restoring earlier detached the player from the camera.
    C2D_ViewRestore(&cameraView);
    if(g.lootNotice>0 && g.lootResult>0) {
        const char *messages[]={"","NO UNOPENED CRATE IN REACH","FOUND: SILENCER","FOUND: QUIET SHOES","FOUND: DAMAGE UPGRADE","FOUND: MEDKIT"};
        C2D_DrawRectSolid(78,215,0.72f,244,21,C2D_Color32(18,23,34,220));
        drawText(messages[g.lootResult],88,218,0.49f,g.lootResult==1?C2D_Color32(219,219,222,255):C2D_Color32(255,221,127,255));
    } else if(nearestCrate(NULL,NULL)) {
        C2D_DrawRectSolid(123,215,0.72f,154,21,C2D_Color32(18,23,34,220));
        drawText("D-PAD UP: OPEN CRATE",130,218,0.47f,C2D_Color32(255,221,127,255));
    }
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        if (g.zombies[i].active && g.zombies[i].boss) {
            drawText("BRUTE BOSS", 155, 7, 0.55f, C2D_Color32(255, 90, 65, 255)); break;
        }
    }
}

static void drawLeaderboard(void) {
    char buf[64];
    u32 gold = C2D_Color32(255, 210, 60, 255);
    drawText("HIGH SCORES", 120, 18, 0.9f, gold);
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

// Status lines on the bottom screen, laid out in two columns.
static void hudLine(int *n, const char *s, u32 col) {
    drawText(s, 12 + (*n % 2) * 150, 82 + (*n / 2) * 15, 0.42f, col);
    (*n)++;
}

static void drawBottom(void) {
    char buf[64];
    u32 white = C2D_Color32(255, 255, 255, 255);
    u32 grey = C2D_Color32(180, 180, 180, 255);

    if (g.state == ST_TITLE) {
        drawText("ZOMBIE ARCADE", 12, 6, 0.9f, C2D_Color32(80,220,255,255));
        char lightOption[32];snprintf(lightOption,sizeof(lightOption),"LIGHTING: %s",LIGHT_MODES[lightingMode]);
        const char *items[5]={"START GAME",survivalMode?"SURVIVAL: ON":"SURVIVAL: OFF","SELECT LEVEL",soundEnabled?"SOUND: ON":"SOUND: OFF",lightOption};
        for(int i=0;i<5;i++) drawText(items[i],20,32+i*20,0.54f,i==menuSelection?C2D_Color32(255,210,70,255):white);
        drawText(LEVEL_NAMES[selectedLevel],180,73,0.40f,C2D_Color32(100,220,255,255));
        drawText("D-PAD: SELECT   A: CONFIRM",12,137,0.45f,grey);
        drawText("CIRCLE PAD: MOVE   ABXY: SHOOT",12,158,0.42f,grey);
        drawText("L/R: MELEE   START: PAUSE",12,178,0.42f,grey);
        drawText("D-PAD UP: OPEN CRATES",12,197,0.42f,grey);
        drawText("BOSSES  /  SECRET ARMORY  /  SURVIVE",12,218,0.43f,C2D_Color32(255,90,80,255));
        return;
    }
    if (g.state == ST_PAUSE) {
        drawText("PAUSED",12,8,0.9f,C2D_Color32(255,210,70,255));
        char lightOption[32];snprintf(lightOption,sizeof(lightOption),"LIGHTING: %s",LIGHT_MODES[lightingMode]);
        const char *items[5]={"RESUME","RESTART LEVEL",soundEnabled?"SOUND: ON":"SOUND: OFF",lightOption,"MAIN MENU"};
        for(int i=0;i<5;i++) drawText(items[i],20,39+i*25,0.60f,i==pauseSelection?C2D_Color32(80,220,255,255):white);
        drawText("D-PAD: SELECT   A: CONFIRM",12,190,0.45f,grey);
        drawText("START: RESUME",12,214,0.42f,grey);
        return;
    }

    if (g.state == ST_OVER) {
        drawText("GAME OVER", 12, 12, 0.9f, C2D_Color32(255, 80, 80, 255));
        snprintf(buf, sizeof buf, "SCORE  %d", g.score);
        drawText(buf, 12, 50, 0.7f, white);
        if (g.newRank >= 0) {
            snprintf(buf, sizeof buf, "NEW HIGH SCORE!  Rank #%d", g.newRank + 1);
            drawText(buf, 12, 82, 0.55f, C2D_Color32(255, 210, 60, 255));
        }
        drawText("Press SELECT to play again", 12, 200, 0.5f, grey);
        return;
    }

    int best = save.entries[0].score > g.score ? save.entries[0].score : g.score;
    snprintf(buf, sizeof buf, "SCORE  %d", g.score);                       drawText(buf, 12, 8, 0.7f, white);
    snprintf(buf, sizeof buf, "%s  LIVES %d  WAVE %d  COMBO x%d", g.survival?"SURVIVAL":"ARCADE",g.lives,g.wave,multiplier());
    drawText(buf, 12, 36, 0.5f, white);
    snprintf(buf, sizeof buf, "BEST  %d", best);                           drawText(buf, 12, 56, 0.45f, grey);
    snprintf(buf,sizeof buf,"LIGHT: %s",LIGHT_GRADES[lightMix<0.5f?lightA:lightB]);
    drawText(buf,208,11,0.43f,C2D_Color32(235,206,138,255));
    bool crateNear=nearestCrate(NULL,NULL);
    C2D_DrawRectSolid(222,49,0.12f,90,25,crateNear?C2D_Color32(139,93,48,255):C2D_Color32(53,58,68,255));
    drawText("UP: SEARCH",231,55,0.45f,white);

    int n = 0;
    if (g.shield) hudLine(&n, "SHIELD ready", puColor(PU_SHIELD, 255));
    for (int t = 0; t < PU_COUNT; t++) {
        if (!isTimed(t) || g.timer[t] <= 0) continue;
        snprintf(buf, sizeof buf, "%s  %ds", PU_NAME[t], (int)ceilf(g.timer[t]));
        hudLine(&n, buf, puColor(t, 255));
    }
    if (g.confuse > 0) {
        snprintf(buf, sizeof buf, "ZOMBIES LOST  %ds", (int)ceilf(g.confuse));
        hudLine(&n, buf, puColor(PU_TIMESTOP, 255));
    }
    if (secretRoomOpen && !g.secretClaimed) hudLine(&n,"SECRET ARMORY OPEN!",C2D_Color32(255,205,60,255));
    if (g.survival) hudLine(&n,"1 LIFE  /  BONUS SCORE",C2D_Color32(255,90,80,255));
    if (g.fireAmmo > 0) {
        snprintf(buf, sizeof buf, "FIRE ROUNDS  %d", g.fireAmmo);
        hudLine(&n, buf, puColor(PU_FIRE, 255));
    }
    if (g.weapon != W_NONE) {
        snprintf(buf, sizeof buf, "%s  %ds", WEAPONS[g.weapon].name, (int)ceilf(g.weaponT));
        hudLine(&n, buf, wColor(g.weapon, 255));
    }
    if (bottomTab == 1) {
        drawText("RUN INVENTORY",12,82,0.62f,C2D_Color32(100,220,255,255));
        snprintf(buf,sizeof buf,"MEDKITS: %d",g.medkits); drawText(buf,12,112,0.52f,white);
        drawText("TAP MEDKIT AREA TO HEAL",12,136,0.40f,grey);
        drawText(g.silencer?"SILENCER INSTALLED":"NO SILENCER",12,158,0.42f,grey);
        drawText(g.quietShoes?"QUIET SHOES INSTALLED":"STANDARD SHOES",160,158,0.42f,grey);
        snprintf(buf,sizeof buf,"DAMAGE UPGRADE +%d",g.damageUpgrade);drawText(buf,12,178,0.42f,grey);
    } else if (bottomTab == 2) {
        drawText("OUTSKIRTS MAP",12,82,0.58f,C2D_Color32(100,220,255,255));
        for(int r=0;r<MAP_ROWS;r++) for(int c=0;c<MAP_COLS;c++) {
            char t=MAPS[currentMap][r][c];
            u32 mc=t=='#'?C2D_Color32(95,105,112,255):t=='C'?C2D_Color32(180,120,55,255):t=='D'?C2D_Color32(210,155,75,255):(t=='='?C2D_Color32(95,88,65,255):(t=='s'?C2D_Color32(120,115,100,255):(t=='i'?C2D_Color32(135,90,55,255):C2D_Color32(45,70,55,255))));
            C2D_DrawRectSolid(22+c*8.5f,105+r*4.4f,0.1f,7.5f,3.5f,mc);
        }
        C2D_DrawRectSolid(22+(int)(g.px/TILE_SIZE)*8.5f,105+(int)(g.py/TILE_SIZE)*4.4f,0.2f,4,4,C2D_Color32(255,70,70,255));
    } else if (bottomTab == 3) {
        drawText("ZOMBIE INDEX",12,82,0.62f,C2D_Color32(100,220,255,255));
        const char *zn[4]={"WALKER","RUNNER","TANK","SPITTER"};
        for(int k=0;k<4;k++){snprintf(buf,sizeof buf,"%s: %d",zn[k],g.zombieKills[k]);drawText(buf,18,111+k*22,0.5f,g.zombieKills[k]?white:grey);}
    } else {
        drawText("Stand beside a crate and press D-PAD UP",12,174,0.40f,grey);
    }
    C2D_DrawRectSolid(8,198,0.1f,76,34,C2D_Color32(35,65,75,255)); drawText("STATUS",17,208,0.38f,white);
    C2D_DrawRectSolid(88,198,0.1f,76,34,C2D_Color32(35,65,75,255)); drawText("ITEMS",107,208,0.38f,white);
    C2D_DrawRectSolid(168,198,0.1f,62,34,C2D_Color32(35,65,75,255)); drawText("MAP",183,208,0.38f,white);
    C2D_DrawRectSolid(234,198,0.1f,78,34,C2D_Color32(35,65,75,255)); drawText("INDEX",250,208,0.38f,white);
    drawText("Pad: move  ABXY: shoot  L/R: melee  UP: loot", 10, 232, 0.32f, grey);
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    artReady=initArt();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(1024);
    srand((unsigned)svcGetSystemTick());

    // C-Stick is provided by IRRST on New 3DS. Old 3DS returns failure;
    // keep ABXY shooting available there without reading an uninitialized handle.
    bool cstickAvailable = R_SUCCEEDED(irrstInit());

    buildMaps();
    loadSave();
    audioInit();
    audioSetEnabled(soundEnabled);
    resetGame();
    g.state = ST_TITLE;

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        if ((down & KEY_START) && g.state == ST_TITLE) break;

        touchPosition touch; hidTouchRead(&touch);
        if(g.state==ST_PLAY && !(down&KEY_START)) {
            bool searchPressed=(down&KEY_DUP)!=0;
            if(down&KEY_TOUCH) {
                if(touch.py>=198) {
                    if(touch.px<86) bottomTab=0;
                    else if(touch.px<164) bottomTab=1;
                    else if(touch.px<232) bottomTab=2;
                    else bottomTab=3;
                } else if(touch.py>=49 && touch.py<74 && touch.px>=222 && touch.px<312) {
                    searchPressed=true;
                } else if(bottomTab==1 && touch.py>=105 && touch.py<153 && g.medkits>0 && g.lives<5) {
                    g.medkits--;g.lives++;audioPlaySfx(SFX_LEVEL);
                }
            }
            // Press, rather than hold, prevents accidental chaining across crates.
            if(searchPressed) searchContainer();
        }
        circlePosition cp, cs;
        hidCircleRead(&cp);
        memset(&cs, 0, sizeof cs);
        if (cstickAvailable) {
            irrstScanInput();
            hidCstickRead(&cs);
        }

        if (g.state == ST_PLAY) {
            if(down & KEY_START){g.state=ST_PAUSE;pauseSelection=0;audioPlaySfx(SFX_MENU_CONFIRM);}
            else {update(1.0f/60.0f,held,cp,cs);if(g.state==ST_NAME)recordScore();}
        } else if(g.state==ST_TITLE) {
            if(down&KEY_START)break;
            if(down&KEY_DUP){menuSelection=(menuSelection+4)%5;audioPlaySfx(SFX_MENU);}
            if(down&KEY_DDOWN){menuSelection=(menuSelection+1)%5;audioPlaySfx(SFX_MENU);}
            if(down&KEY_A){
                if(menuSelection==0){resetGame();audioPlaySfx(SFX_MENU_CONFIRM);}
                else if(menuSelection==1){survivalMode=!survivalMode;audioPlaySfx(SFX_MENU_CONFIRM);}
                else if(menuSelection==2){selectedLevel=(selectedLevel+1)%3;audioPlaySfx(SFX_MENU_CONFIRM);}
                else if(menuSelection==3){soundEnabled=!soundEnabled;audioSetEnabled(soundEnabled);}
                else {lightingMode=(LightingMode)((lightingMode+1)%LIGHT_COUNT);audioPlaySfx(SFX_MENU_CONFIRM);}
            }
        } else if(g.state==ST_PAUSE) {
            if(down&KEY_START)g.state=ST_PLAY;
            if(down&KEY_DUP){pauseSelection=(pauseSelection+4)%5;audioPlaySfx(SFX_MENU);}
            if(down&KEY_DDOWN){pauseSelection=(pauseSelection+1)%5;audioPlaySfx(SFX_MENU);}
            if(down&KEY_A){
                if(pauseSelection==0)g.state=ST_PLAY;
                else if(pauseSelection==1)resetGame();
                else if(pauseSelection==2){soundEnabled=!soundEnabled;audioSetEnabled(soundEnabled);}
                else if(pauseSelection==3)lightingMode=(LightingMode)((lightingMode+1)%LIGHT_COUNT);
                else g.state=ST_TITLE;
                audioPlaySfx(SFX_MENU_CONFIRM);
            }
        } else if((down&KEY_A)||(down&KEY_SELECT)) resetGame();

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(textBuf);
        C2D_TargetClear(top, C2D_Color32(25, 25, 35, 255));
        C2D_SceneBegin(top);
        if(g.state==ST_PLAY||g.state==ST_PAUSE)drawArena();
        else if(g.state==ST_OVER)drawLeaderboard();
        else {
            C2D_DrawRectSolid(0,0,0.1f,TOP_W,TOP_H,C2D_Color32(12,18,28,255));
            C2D_DrawRectSolid(0,170,0.2f,TOP_W,70,C2D_Color32(65,18,25,255));
            drawText("ZOMBIE",72,46,1.5f,C2D_Color32(90,220,245,255));
            drawText("ARCADE",102,94,1.5f,C2D_Color32(255,85,75,255));
            drawText("3DS SURVIVAL",120,145,0.55f,C2D_Color32(230,230,230,255));
            for(int i=0;i<5;i++)C2D_DrawCircleSolid(45+i*75,205,0.3f,5,C2D_Color32(80+i*22,160,75,255));
        }
        C2D_TargetClear(bot, C2D_Color32(15, 15, 20, 255));
        C2D_SceneBegin(bot);
        drawBottom();
        C3D_FrameEnd(0);
    }

    audioFini();
    if (cstickAvailable) irrstExit();
    C2D_TextBufDelete(textBuf);
    C2D_Fini();
    if (artReady) C3D_TexDelete(&artTexture);
    C3D_Fini();
    gfxExit();
    return 0;
}
