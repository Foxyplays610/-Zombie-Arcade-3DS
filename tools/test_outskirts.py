"""Host regression using the actual live map, collision, stair, flow-field and spawn code."""
import pathlib,re,subprocess,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
src=(ROOT/'source/main.c').read_text()
def function(name):
    m=re.search(r'^static [^\n]*\b'+name+r'\([^;\n]*\)\s*\{',src,re.M)
    if not m:raise ValueError(name)
    pos=m.end();depth=1
    while depth:
        depth+=(src[pos]=='{')-(src[pos]=='}');pos+=1
    return src[m.start():pos]+'\n'
maps=src[src.index('#define BASE_MAP_COLS'):src.index('static bool soundEnabled')]
# The map-builder block follows constants used by the actual game, while
# graphics/audio are deliberately excluded from this headless regression.
header=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define TOP_W 400
#define TOP_H 240
#define MAX_ZOMBIES 80
#define PI_F 3.14159265f
#define PLAYER_RADIUS 5.5f
'''
stubs=r'''
static bool secretRoomOpen=false;
static struct{float px,py,camX,camY,flowTimer;} g;
typedef struct{float x,y;} Zombie;
static unsigned short pathDist[MAP_ROWS][MAP_COLS];
static int pathPlayerCol=-1,pathPlayerRow=-1;
static bool pathDirty=true;
'''
functions=''.join(function(n) for n in ('mapTileBlocked','mapBlocked','mapBlockedBody','lineOfSight','bulletHitsWall','clampf','playerUpper','updateCamera','dist2','crateReachable','nearTownStair','nearHospitalStair','refreshPaths','chaseTarget','validSpawnTile','findSpawnPoint'))
functions+='\n#include "route_guide.h"\n#include "context_archive.h"\n#include "divine_profiles.h"\n'
test=r'''
static bool referenceBody(float x,float y,float radius){
    const float d=radius*.70710678f;
    return mapBlocked(x,y)||mapBlocked(x-radius,y)||mapBlocked(x+radius,y)||
        mapBlocked(x,y-radius)||mapBlocked(x,y+radius)||mapBlocked(x-d,y-d)||
        mapBlocked(x+d,y-d)||mapBlocked(x-d,y+d)||mapBlocked(x+d,y+d);
}
int main(int argc,char **argv){
 buildMaps();
 // Fast body test must match the original collision samples even at corners,
 // boundary gates, and dynamic door geometry.
 unsigned bodyChecks=0;
 for(int m=0;m<TOTAL_MAPS;m++){
    currentMap=m;
    for(int mode=0;mode<2;mode++){
       routeGateOpen=mode;secretRoomOpen=mode;safeBarricaded=mode;
       for(int r=0;r<mapRows();r++)for(int c=0;c<mapCols();c++){
          for(int d=0;d<5;d++){
            float x=c*20+2+d*4,y=r*20+18-d*4;
            float radius=d==0?12:7;
            assert(mapBlockedBody(x,y,radius)==referenceBody(x,y,radius));bodyChecks++;
          }
       }
    }
 }
 routeGateOpen=secretRoomOpen=safeBarricaded=false;
 printf("Collision fast path: %u original-predicate comparisons passed.\n",bodyChecks);
currentMap=0;g.px=550;g.py=370;updateCamera();refreshPaths(0);
 assert(mapCols()==72&&mapRows()==54);
 int n=0;for(int r=0;r<MAP_ROWS;r++)for(int c=0;c<MAP_COLS;c++){
    if(!mapBlockedBody(c*20+10,r*20+10,7)){
        // Only the intentionally wave-locked police armory is disconnected.
        if(c>=46&&c<=52&&r>=3&&r<=6)continue;
        if(pathDist[r][c]==65535){fprintf(stderr,"unreachable %d,%d tile %c\n",c,r,MAPS[0][r][c]);return 2;}
        n++;
    }
 }
 for(int i=0;i<OUT_LOG_COUNT;i++){
    const GzLog *l=&outskirtsLogs[i];
    assert(l->archiveId==10+i&&loreLog(loreStartForMap(0)+i)==l);
    assert(MAPS[0][l->r][l->c]=='p'&&pathDist[l->r][l->c]!=65535);
    g.px=l->c*20+10;g.py=l->r*20+10;assert(crateReachable(l->c,l->r));
 }
 // The archive stores stable IDs, never chronology ranks. All current
 // notes occur once, sorted by their explicit narrative order.
 const int story[]={4,0,10,1,2,3,11,12,13,14,5,6,8,7,9};
 assert(LORE_LOG_COUNT==sizeof story/sizeof story[0]);
 bool ids[CONTEXT_ARCHIVE_CAPACITY]={0};int previous=0,registryCount=0;
 for(unsigned set=0;set<LORE_SET_COUNT;set++)registryCount+=loreSets[set].count;
 assert(registryCount==LORE_LOG_COUNT);
 ContextArchive read={0},loaded={0};
 assert(loreCountForMap(0)==5&&loreCountForMap(1)==0&&loreCountForMap(2)==5&&loreCountForMap(3)==5);
 assert(loreTimelineIndex(-1)==-1&&loreTimelineIndex(LORE_LOG_COUNT)==-1);
 assert(loreTimelineStep(0,-1)==0&&loreTimelineStep(LORE_LOG_COUNT-1,1)==LORE_LOG_COUNT-1);
 for(int p=0;p<LORE_LOG_COUNT;p++){
    int i=loreTimelineIndex(p);const GzLog *log=loreLog(i);
    assert(log&&log->archiveId==story[p]&&loreTimelinePosition(i)==p);
    assert(log->archiveId>=0&&log->archiveId<CONTEXT_ARCHIVE_CAPACITY&&!ids[log->archiveId]);
    assert(log->storyOrder>previous);
    ids[log->archiveId]=true;previous=log->storyOrder;
    int map=loreMapForIndex(i);
    assert(i>=loreStartForMap(map)&&i<loreStartForMap(map)+loreCountForMap(map));
    assert(MAPS[map][log->r][log->c]==(map==0?'p':'O'));
    assert(!contextHas(&read,log->archiveId));
 }
 // A preexisting save with three discovered records and both celestial
 // profiles still unlocks precisely those IDs at their new timeline slots.
 assert(contextUnlock(&read,3)&&contextUnlock(&read,4)&&contextUnlock(&read,12));
 assert(divineFound(&read)==2);
 for(int p=0;p<LORE_LOG_COUNT;p++){
     int id=loreLog(loreTimelineIndex(p))->archiveId;
     assert(contextHas(&read,id)==(id==3||id==4||id==12));
 }
 for(int p=LORE_LOG_COUNT-1;p>=0;p--){
     int i=loreTimelineIndex(p);
     assert(loreLog(i)->archiveId==story[p]);contextUnlock(&loaded,story[p]);
 }
 for(int p=0;p<LORE_LOG_COUNT;p++)assert(contextHas(&loaded,loreLog(loreTimelineIndex(p))->archiveId));
 puts("Story timeline: all 15 notes in chronological order, unchanged map positions and IDs, reverse discovery, existing unlocks, celestial compatibility and bounds passed.");
 int c,r;assert(hospitalStairLink(HOSP_STAIR_C,HOSP_STAIR_R,&c,&r)&&r==HOSP_STAIR_R+HOSP_OFFSET);
 assert(hospitalStairLink(c,r,&c,&r)&&c==HOSP_STAIR_C&&r==HOSP_STAIR_R);
 float sx=c*20+10,sy=r*20+10,uy=(r+HOSP_OFFSET)*20+10;
 g.px=sx;g.py=sy;assert(nearHospitalStair()&&!playerUpper());
 assert(bulletHitsWall(sx,sy,sx,uy)&&!lineOfSight(sx,sy,sx,uy));
 g.py=uy;assert(nearHospitalStair()&&playerUpper());updateCamera();assert(g.camY>=HOSP_UPPER_ROW*20);
 pathDirty=true;refreshPaths(0);assert(pathDist[HOSP_STAIR_R][HOSP_STAIR_C]==1);
 Zombie z={sx,sy};float tx,ty;chaseTarget(&z,&tx,&ty);assert(z.y==uy&&z.x==sx);
 for(int i=0;i<400;i++){float x,y;assert(findSpawnPoint(&x,&y));assert(!mapBlockedBody(x,y,7));assert(dist2(x,y,g.px,g.py)>=105*105);}
 g.py=sy;updateCamera();assert(g.camY+TOP_H<=TOWN_ROWS*20);
 pathDirty=true;refreshPaths(0);z=(Zombie){sx,uy};chaseTarget(&z,&tx,&ty);assert(z.y==sy);
 int upstairs=0;for(int i=0;i<400;i++){float x,y;assert(findSpawnPoint(&x,&y));assert(!mapBlockedBody(x,y,7));if(y>=TOWN_ROWS*20)upstairs++;}assert(upstairs>0);
 for(unsigned i=1;i<TOWN_STAIR_COUNT;i++){const TownStair *t=&townStairs[i];g.px=t->c*20+10;g.py=t->r*20+10;pathDirty=true;refreshPaths(0);assert(pathDist[t->r+HOSP_OFFSET][t->c]==1);z=(Zombie){g.px,g.py+HOSP_OFFSET*20};chaseTarget(&z,&tx,&ty);assert(z.y==g.py);g.py+=HOSP_OFFSET*20;pathDirty=true;refreshPaths(0);z=(Zombie){g.px,g.py-HOSP_OFFSET*20};chaseTarget(&z,&tx,&ty);assert(z.y==g.py);}
 g.px=sx;g.py=sy;
 for(int map=1;map<4;map++){currentMap=map;assert(mapRows()==36&&mapCols()==56);}
 // Route gates retain physical walls until the specified opening wave.
 const int routeMaps[]={0,HIGHWAY_MAP,1,DIRT_ROAD_MAP,2,FOREST_MAP,3}, routeGoals[]={HIGHWAY_MAP,1,DIRT_ROAD_MAP,2,FOREST_MAP,3,DUNGEON_MAP};
 int roadConnected=0,dirtConnected=0,forestConnected=0;
 for(int i=0;i<7;i++){
    currentMap=routeMaps[i];int c=routeExitCol(currentMap),r=routeExitRow(currentMap);
    assert(routeNext(currentMap)==routeGoals[i]);
    assert(!routeShouldOpen(currentMap,routeUnlockWave(currentMap)-1));
    assert(routeShouldOpen(currentMap,routeUnlockWave(currentMap)));
    bool north=routeExitNorth(currentMap);
    float x=north?c*20+10:(c+1)*20-11,y=currentMap==3?110:north?11:r*20+10;
    assert(routeUnlockWave(currentMap)==(routeIsTransit(currentMap)?3:7));
    assert(north==(currentMap==1||currentMap==DIRT_ROAD_MAP||currentMap==3));
    routeGateOpen=false;assert(mapBlockedBody(c*20+10,r*20+10,7));
    assert(!routeAtExit(currentMap,x,y,north?0:1,north?-1:0));
    routeGateOpen=true;assert(!mapBlockedBody(c*20+10,r*20+10,7));
    assert(routeAtExit(currentMap,x,y,north?0:1,north?-1:0));
    assert(!routeAtExit(currentMap,x,y,north?0:-1,north?1:0));
    assert(!routeAtExit(currentMap,x+(north?60:0),y+(north?0:60),north?0:1,north?-1:0));
    assert(bulletHitsWall(x,y,north?x:x+40,-20*(north?1:0)+(north?0:y)));
    secretRoomOpen=true;
    g.px=currentMap==0?550:(currentMap==HIGHWAY_MAP||currentMap==FOREST_MAP)?70:currentMap==DIRT_ROAD_MAP?330:50;
    g.py=currentMap==0?370:currentMap==HIGHWAY_MAP?230:currentMap==FOREST_MAP?FOREST_ROWS/2*20+10:currentMap==DIRT_ROAD_MAP?850:370;
    refreshRouteGuide();assert(routeDist[(int)(g.py/20)][(int)(g.px/20)]!=65535);
    float tx,ty;routeGuideTarget(&tx,&ty);assert(isfinite(tx)&&isfinite(ty));
    if(currentMap==0){
       g.px=sx;g.py=uy;assert(routeDist[(int)(g.py/20)][(int)(g.px/20)]!=65535);
       assert(routeGuideTarget(&tx,&ty)==1);
    }
    if(currentMap==HIGHWAY_MAP){
       assert(mapCols()==72&&mapRows()==22&&routeUnlockWave(currentMap)==3);
       pathDirty=true;refreshPaths(0);
       for(int rr=0;rr<mapRows();rr++)for(int cc=0;cc<mapCols();cc++){
          if(mapBlockedBody(cc*20+10,rr*20+10,7))continue;
          assert(pathDist[rr][cc]!=65535&&routeDist[rr][cc]!=65535);roadConnected++;
       }
       for(int j=0;j<400;j++){float x,y;assert(findSpawnPoint(&x,&y));assert(!mapBlockedBody(x,y,7));assert(dist2(x,y,g.px,g.py)>=105*105);}
       for(unsigned k=0;k<HIGHWAY_WRECK_COUNT;k++)for(int rr=0;rr<2;rr++)for(int cc=0;cc<4;cc++)
           assert(mapTileBlocked(highwayWrecks[k][0]+cc,highwayWrecks[k][1]+rr));
    }
    if(currentMap==FOREST_MAP){
       assert(mapCols()==FOREST_COLS&&mapRows()==FOREST_ROWS&&!routeHasContamination(currentMap));
       assert(MAPS[currentMap][(int)(g.py/20)][(int)(g.px/20)]==DIRT_TILE);
       pathDirty=true;refreshPaths(0);
       int trees=0,crates=0;
       for(int rr=0;rr<mapRows();rr++)for(int cc=0;cc<mapCols();cc++){
          char tile=MAPS[currentMap][rr][cc];assert(tile!='n');
          if(tile=='T'){assert(mapTileBlocked(cc,rr));trees++;}
          if(tile=='C'){
             assert(mapTileBlocked(cc,rr));crates++;
             assert(pathDist[rr][cc-1]!=65535||pathDist[rr][cc+1]!=65535);
          }
          if(mapBlockedBody(cc*20+10,rr*20+10,7))continue;
          assert(pathDist[rr][cc]!=65535&&routeDist[rr][cc]!=65535);forestConnected++;
       }
       assert(trees>80&&crates==4);
       for(int j=0;j<400;j++){float x,y;assert(findSpawnPoint(&x,&y));assert(!mapBlockedBody(x,y,7));assert(dist2(x,y,g.px,g.py)>=105*105);}
    }
    if(currentMap==DIRT_ROAD_MAP){
       assert(mapCols()==32&&mapRows()==46&&routeHasContamination(currentMap));
       assert(!mapBlockedBody(g.px,g.py,7)&&MAPS[currentMap][(int)(g.py/20)][(int)(g.px/20)]==DIRT_TILE);
       pathDirty=true;refreshPaths(0);
       int hazard=0;
       for(int rr=0;rr<mapRows();rr++)for(int cc=0;cc<mapCols();cc++){
          if(mapBlockedBody(cc*20+10,rr*20+10,7))continue;
          assert(pathDist[rr][cc]!=65535&&routeDist[rr][cc]!=65535);dirtConnected++;
          if(MAPS[currentMap][rr][cc]=='n'){hazard++;assert(!validSpawnTile(cc,rr));}
       }
       assert(hazard>=20);
       for(int j=0;j<400;j++){float x,y;assert(findSpawnPoint(&x,&y));assert(!mapBlockedBody(x,y,7));assert(MAPS[currentMap][(int)(y/20)][(int)(x/20)]!='n');assert(dist2(x,y,g.px,g.py)>=105*105);}
       // A dry path connects the south spawn to the north gate, no puddle crossing required.
       bool seen[MAP_ROWS][MAP_COLS]={0};int q[MAP_ROWS*MAP_COLS],head=0,tail=0;
       int sc=(int)(g.px/20),sr=(int)(g.py/20);seen[sr][sc]=true;q[tail++]=sr*MAP_COLS+sc;
       while(head<tail){
          int v=q[head++],cc=v%MAP_COLS,rr=v/MAP_COLS;
          const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
          for(int k=0;k<4;k++){int nc=cc+dx[k],nr=rr+dy[k];
             if(nc<0||nc>=mapCols()||nr<0||nr>=mapRows()||seen[nr][nc]||MAPS[currentMap][nr][nc]=='n'||mapBlockedBody(nc*20+10,nr*20+10,7))continue;
             seen[nr][nc]=true;q[tail++]=nr*MAP_COLS+nc;
          }
       }
       assert(seen[0][routeExitCol(currentMap)]);
    }
 }
 // Every world-map leg is exactly one real campaign transition, not an
 // invented transit or a direct Level Select shortcut.
 for(unsigned i=0;i<TRAVEL_LEG_COUNT;i++){
    const TravelLeg *leg=&travelerLegs[i];assert(routeNext(leg->from)==leg->to);
 }
 for(int m=0;m<TOTAL_MAPS;m++){
    assert(travelPlace(m));
    int n=0;for(unsigned i=0;i<TRAVEL_LEG_COUNT;i++)n+=travelerLegs[i].from==m;
    assert(n==(routeNext(m)>=0?1:0));
 }
 assert(routeNext(DUNGEON_MAP)==-1&&!routeShouldOpen(DUNGEON_MAP,100));
 currentMap=3;routeGateOpen=false;assert(!mapBlockedBody(550,150,7)&&mapBlockedBody(550,110,7));
 routeGateOpen=true;assert(!mapBlockedBody(550,110,7));
 currentMap=DUNGEON_MAP;g.px=DUNGEON_PLAYER_X;g.py=DUNGEON_PLAYER_Y;updateCamera();
 pathDirty=true;refreshPaths(1);
 assert(!mapBlockedBody(DUNGEON_JOSH_X,DUNGEON_JOSH_Y,7));
 assert(!mapBlockedBody(DUNGEON_RELIC_X,DUNGEON_RELIC_Y,7));
 assert(pathDist[(int)(DUNGEON_RELIC_Y/20)][(int)(DUNGEON_RELIC_X/20)]!=65535);
 assert(pathDist[(int)(DUNGEON_JOSH_Y/20)][(int)(DUNGEON_JOSH_X/20)]!=65535);
 // Altar is flush to the left wall. The old cage is gone, all six slab
 // tiles block moving actors, and the rescue side remains reachable.
 for(int r=DUNGEON_ALTAR_R;r<DUNGEON_ALTAR_R+DUNGEON_ALTAR_ROWS;r++){
   assert(MAPS[DUNGEON_MAP][r][DUNGEON_ALTAR_C-1]=='#');
   for(int c=DUNGEON_ALTAR_C;c<DUNGEON_ALTAR_C+DUNGEON_ALTAR_COLS;c++)
     assert(MAPS[DUNGEON_MAP][r][c]=='N'&&mapTileBlocked(c,r));
   assert(!mapTileBlocked(DUNGEON_ALTAR_C+DUNGEON_ALTAR_COLS,r));
   assert(pathDist[r][DUNGEON_ALTAR_C+DUNGEON_ALTAR_COLS]!=65535);
 }
 for(int r=15;r<=19;r++)for(int c=35;c<=39;c++)assert(MAPS[DUNGEON_MAP][r][c]!='F');

 for(int i=0;i<400;i++){float x,y;assert(findSpawnPoint(&x,&y));assert(!mapBlockedBody(x,y,7));}
 for(int r=1;r<mapRows()-1;r++)for(int c=1;c<mapCols()-1;c++)if(MAPS[currentMap][r][c]=='C'){
   assert(pathDist[r][c-1]!=65535||pathDist[r][c+1]!=65535||pathDist[r-1][c]!=65535||pathDist[r+1][c]!=65535);
 }
 puts("Dungeon: hidden wave-seven entrance, reachable ritual chamber, west-wall altar, six supplies and 400 safe spawns passed.");
 routeGateOpen=false;currentMap=0;
 printf("Routes: seven gated links, all three transit waves 3, north gates, %d connected highway tiles, %d connected dirt tiles, %d connected forest tiles; 1200 transit spawns and dry bypass passed.\n",roadConnected,dirtConnected,forestConnected);
 printf("Outskirts: %d connected walkable tiles, all five notes, all stair links, zombie transfers, collision, 800 spawns and camera bounds passed.\n",n);
 if(argc>1){FILE *f=fopen(argv[1],"w");assert(f);for(int y=0;y<MAP_ROWS;y++)fprintf(f,"%s\n",MAPS[0][y]);fclose(f);}
 if(argc>2){FILE *f=fopen(argv[2],"w");assert(f);for(int y=0;y<HIGHWAY_ROWS;y++)fprintf(f,"%s\n",MAPS[HIGHWAY_MAP][y]);fclose(f);}
 if(argc>3){FILE *f=fopen(argv[3],"w");assert(f);for(int y=0;y<DIRT_ROWS;y++)fprintf(f,"%.*s\n",DIRT_COLS,MAPS[DIRT_ROAD_MAP][y]);fclose(f);}
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);c=d/'test.c';exe=d/'test'
    c.write_text(header+maps+stubs+functions+test)
    subprocess.run(['cc','-std=gnu11','-O2','-I'+str(ROOT/'source'),str(c),'-lm','-o',str(exe)],check=True)
    import sys
    subprocess.run([str(exe)]+sys.argv[1:],check=True)
