/* Host regression: cc tools/test_fusion.c -lm -o /tmp/za-fusion-test && /tmp/za-fusion-test */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>
#define TILE_SIZE 20
#define MAP_COLS 56
#define MAP_ROWS 36
#define MAX_ZOMBIES 80
static char MAPS[3][MAP_ROWS][MAP_COLS+1];
static void mapRect(int m,int x0,int y0,int x1,int y1,char c){
 assert(x0>=0&&y0>=0&&x1<MAP_COLS&&y1<MAP_ROWS);
 for(int r=y0;r<=y1;r++)for(int x=x0;x<=x1;x++)MAPS[m][r][x]=c;
}
#include "../source/ground_zero_map.h"
typedef enum {Z_NORMAL,Z_RUNNER,Z_TANK,Z_SPITTER,Z_CRAWLER,Z_SCREAMER,Z_ARMORED,Z_LEECH,Z_HUSK,Z_CONFLUX,Z_TITAN,Z_COUNT} ZombieKind;
#include "../source/fusion_recipes.h"
typedef struct{float x,y;int hp,maxHp;bool active,alerted;float wa,wt,burn,burnTick,spitCd,groanCd,alertTimer,screamCd,screamFx;int armor;bool boss;ZombieKind kind;unsigned special,specialNext;float specialT,specialCd,specialAngle,regenCd;int fusionId;} Zombie;
typedef struct{int a,b;float elapsed,flash;}FusionPool;
static struct{Zombie zombies[MAX_ZOMBIES];FusionPool fusionPools[GZ_POOL_COUNT];float px,py,face,invuln,damageFlash,fusionNotice,confuse;int wave,lives,combo,weapon,fusionSeedPool,fusionPairRemaining,toSpawn,fusionNoticeRecipe;bool shield,fusionBossNotice;}g;
enum{W_NONE,W_SHIELD,SFX_LEVEL,SFX_HURT,SFX_ZOMBIE_BRUTE,SFX_MELEE,SFX_ZOMBIE_RUNNER};
static int deaths,sounds;
static void audioPlaySfx(int v){(void)v;sounds++;}
static void endGame(void){deaths++;}
static float dist2(float a,float b,float c,float d){a-=c;b-=d;return a*a+b*b;}
static float angDiff(float a,float b){return fabsf(atan2f(sinf(a-b),cosf(a-b)));}
static bool mapBlocked(float x,float y){
 int c=(int)floorf(x/20),r=(int)floorf(y/20);if(c<0||r<0||c>=56||r>=36)return true;
 return strchr("#WCBSPTFVUJKHLNOA",MAPS[2][r][c])!=NULL;
}
static bool mapBlockedBody(float x,float y,float r){
 return mapBlocked(x,y)||mapBlocked(x+r,y)||mapBlocked(x-r,y)||mapBlocked(x,y+r)||mapBlocked(x,y-r);
}
static bool bulletHitsWall(float x,float y,float xx,float yy){
 int n=(int)(sqrtf(dist2(x,y,xx,yy))/2)+1;
 for(int i=1;i<=n;i++){float t=(float)i/n;if(mapBlocked(x+(xx-x)*t,y+(yy-y)*t))return true;}return false;
}
static bool lineOfSight(float x,float y,float xx,float yy){return !bulletHitsWall(x,y,xx,yy);}
static void refreshPaths(float dt){(void)dt;}
static bool validSpawnTile(int c,int r){
 float x=c*20+10,y=r*20+10;return c>0&&r>0&&c<55&&r<35&&MAPS[2][r][c]!='n'&&!mapBlockedBody(x,y,7)&&dist2(x,y,g.px,g.py)>=105*105;
}
static void loseLife(void){g.lives--;}
#include "../source/fusion_logic.h"
static void clear(void){memset(&g,0,sizeof g);g.wave=3;g.lives=3;g.toSpawn=7;g.fusionSeedPool=-1;for(int p=0;p<GZ_POOL_COUNT;p++)g.fusionPools[p].a=g.fusionPools[p].b=-1;g.px=270;g.py=310;}
static void put(int i,ZombieKind kind,float x,float y,int hp,int max){g.zombies[i]=(Zombie){.active=true,.x=x,.y=y,.kind=kind,.hp=hp,.maxHp=max};}
static void ticks(int n){for(int i=0;i<n;i++)gzUpdateFusions(1.f/60);}
int main(void){
 for(int r=0;r<MAP_ROWS;r++)for(int c=0;c<MAP_COLS;c++)MAPS[2][r][c]=(c==0||r==0||c==55||r==35)?'#':'.';
 buildGroundZero();
 int counts[4]={0};
 for(int r=0;r<36;r++)for(int c=0;c<56;c++)if(MAPS[2][r][c]=='n'){int p=gzPoolAt(c*20+10,r*20+10);assert(p>=0);counts[p]++;}
 assert(counts[0]==2&&counts[1]==4&&counts[2]==6&&counts[3]==6);
 clear();put(0,Z_TANK,110,350,16,21);put(1,Z_TANK,150,370,11,21);
 ticks(20);assert(g.zombies[0].kind==Z_TANK&&g.zombies[1].active);
 ticks(20);assert(g.zombies[0].kind==Z_TITAN&&g.zombies[0].boss&&!g.zombies[1].active);
 assert(g.zombies[0].maxHp==69&&g.zombies[0].hp==54&&g.toSpawn==7);
 put(2,Z_NORMAL,130,350,7,7);ticks(60);assert(g.zombies[2].active); // no recursive/one-sided merging
 clear();put(0,Z_NORMAL,110,350,7,7);put(1,Z_RUNNER,930,350,5,5);ticks(60);assert(g.zombies[0].kind==Z_NORMAL&&g.zombies[1].active);
 g.zombies[1].x=150;g.zombies[1].y=370;ticks(40);assert(g.zombies[0].kind==Z_CONFLUX&&!g.zombies[1].active);
 clear();put(0,Z_TANK,110,350,21,21);put(1,Z_TANK,150,370,21,21);put(2,Z_NORMAL,130,350,7,7);ticks(20);
 g.zombies[1].x=180;ticks(40);assert(g.zombies[0].kind==Z_CONFLUX&&g.zombies[1].active);
 // Tank seed positions are outside the pool, collision-free and distant.
 clear();float x,y;assert(gzFindTankSpawn(&x,&y));int p=g.fusionSeedPool;assert(p>=2&&gzPoolAt(x,y)<0&&!mapBlockedBody(x,y,7));
 put(0,Z_TANK,x,y,21,21);assert(gzFindTankSpawn(&x,&y)&&g.fusionSeedPool==p);
 assert(dist2(x,y,g.zombies[0].x,g.zombies[0].y)>=18*18);
 // Verify telegraph, pulse radius and cooldown, plus wall-clipped pulse.
 clear();put(0,Z_TITAN,530,350,60,60);Zombie *z=&g.zombies[0];z->boss=z->alerted=true;g.px=560;g.py=350;
 assert(gzTitanStep(z,1.f/60,50)&&z->special==TITAN_PULSE_WARN);
 for(int i=0;i<62;i++){gzTitanStep(z,1.f/60,50);}assert(g.lives==3);
 for(int i=0;i<3;i++){gzTitanStep(z,1.f/60,50);}assert(g.lives==2);
 clear();put(0,Z_TITAN,530,350,60,60);z=&g.zombies[0];z->boss=z->alerted=true;z->special=TITAN_PULSE_WARN;z->specialT=.01f;g.px=570;g.py=350;MAPS[2][17][27]='#';
 gzTitanStep(z,1.f/60,50);assert(g.lives==3);
 // Dash stops with body clearance at the same wall, never tunnels.
 z->special=TITAN_DASH;z->specialT=.6f;z->specialAngle=0;
 for(int i=0;i<50;i++){gzTitanStep(z,1.f/60,50);assert(!mapBlockedBody(z->x,z->y,7));}
 assert(z->x<540&&g.lives==3);
 // Invulnerability/shields, no hit when stopped/frozen.
 clear();put(0,Z_TITAN,530,350,60,60);z=&g.zombies[0];g.px=531;g.py=350;g.shield=true;
 gzTitanHit(z);assert(!g.shield&&g.lives==3);
 z->special=TITAN_PULSE_WARN;z->specialT=.1f;assert(gzTitanStep(z,.2f,0)&&z->specialT==.1f);
 // Every unordered pairing is distinct, reverse-order invariant, and merges with correct stats.
 bool seen[FUSION_RECIPE_COUNT]={0};
 for(int a=0;a<FUSION_PARENT_COUNT;a++)for(int b=a;b<FUSION_PARENT_COUNT;b++){
   int id=fusionRecipeIndex(a,b);
   assert(id>=0&&id<FUSION_RECIPE_COUNT&&!seen[id]&&id==fusionRecipeIndex(b,a));seen[id]=true;
   const FusionDef *d=fusionDef(id);assert(d->a==a&&d->b==b&&d->speed>0&&d->body>0&&d->cooldown>0);
   for(int j=0;j<id;j++)assert(strcmp(fusionDef(j)->name,d->name));
   clear();put(0,(ZombieKind)b,110,350,18,20);put(1,(ZombieKind)a,150,370,17,20);ticks(40);
   z=&g.zombies[0];assert(z->fusionId==id&&z->active&&!g.zombies[1].active&&z->armor==d->armor&&z->maxHp-z->hp==5);
   assert(z->boss==(id==FUSION_TITAN_ID));
   assert(z->kind==(id==FUSION_TITAN_ID?Z_TITAN:Z_CONFLUX));
   assert(!gzFusionEligible(z));
 }
 for(int i=0;i<FUSION_RECIPE_COUNT;i++)assert(seen[i]);
 assert(fusionRecipeIndex(-1,0)==-1&&fusionRecipeIndex(0,Z_CONFLUX)==-1);
 clear();put(0,Z_CONFLUX,110,350,9,20);z=&g.zombies[0];z->fusionId=fusionRecipeIndex(Z_LEECH,Z_LEECH);
 for(int i=0;i<120;i++){gzFusionRegen(z,1.f/60);}assert(z->hp==11);
 z->alerted=true;for(int i=0;i<180;i++)gzFusionRegen(z,1.f/60);assert(z->hp==11);
 z->alerted=false;z->hp=19;for(int i=0;i<120;i++)gzFusionRegen(z,1.f/60);assert(z->hp==20);
 clear();put(0,Z_CONFLUX,530,350,20,20);z=&g.zombies[0];z->fusionId=fusionRecipeIndex(Z_RUNNER,Z_RUNNER);z->alerted=true;g.px=530;g.py=380;
 assert(gzTitanStep(z,1.f/60,50)&&z->special==TITAN_DASH_WARN);
 clear();put(0,Z_CONFLUX,530,350,20,20);z=&g.zombies[0];z->fusionId=fusionRecipeIndex(Z_SCREAMER,Z_SCREAMER);z->alerted=true;g.px=530;g.py=380;
 assert(gzTitanStep(z,1.f/60,50)&&z->special==TITAN_PULSE_WARN);
 clear();g.wave=4;assert(gzFindTankSpawn(&x,&y));
 printf("Validated 45 unique recipes, reverse pairings, hybrid regeneration, hybrid telegraphs and seeded pairing.\n");
 printf("Validated all four pool identities, stable simultaneous fusion, damage carryover, Tank boss, no recursion, spawn accounting, Tank pair spawn, timed pulse, dash wall clearance and shield.\n");
}
