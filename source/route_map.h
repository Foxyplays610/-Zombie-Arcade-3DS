#pragma once
/* Campaign topology is independent of Level Select. Only the Highway is a
 * transit sub-level; it is not a fifth selectable chapter. */
#define EXIT_TILE '>'
static bool routeGateOpen=false;
static int routeNext(int map){
    switch(map){case 0:return HIGHWAY_MAP;case HIGHWAY_MAP:return 1;case 1:return 2;case 2:return 3;default:return -1;}
}
static int routeUnlockWave(int map){return map==HIGHWAY_MAP?5:routeNext(map)>=0?10:0;}
static int routeExitRow(int map){return map==HIGHWAY_MAP?11:18;}
static int routeExitCol(int map){return (map==0?TOWN_COLS:map==HIGHWAY_MAP?HIGHWAY_COLS:BASE_MAP_COLS)-1;}
static bool routeShouldOpen(int map,int wave){return routeNext(map)>=0&&wave>=routeUnlockWave(map);}
static bool routeAtExit(int map,float x,float y,float moveX){
    if(!routeGateOpen||routeNext(map)<0||moveX<=0)return false;
    int c=routeExitCol(map),r=routeExitRow(map);
    return x>=(c+1)*TILE_SIZE-13 && y>=(r-1)*TILE_SIZE+7 && y<=(r+2)*TILE_SIZE-7;
}
static const int highwayWrecks[][2]={{13,7},{26,12},{42,7},{54,12},{63,8}};
#define HIGHWAY_WRECK_COUNT (sizeof highwayWrecks/sizeof highwayWrecks[0])
static void buildHighway(void){
    const int m=HIGHWAY_MAP;
    // Two carriageways, shoulders, forest verge and pull-offs.
    mapRect(m,1,1,HIGHWAY_COLS-2,HIGHWAY_ROWS-2,'.');
    mapRect(m,1,6,HIGHWAY_COLS-2,15,'=');
    mapRect(m,1,5,HIGHWAY_COLS-2,5,'s');mapRect(m,1,16,HIGHWAY_COLS-2,16,'s');
    // Interrupted guardrails are actual collision geometry. Wide gaps lead
    // to both supply areas, and all wrecks have multiple bypass lanes.
    mapRect(m,7,4,21,4,'F');mapRect(m,39,4,56,4,'F');mapRect(m,60,4,68,4,'F');
    mapRect(m,6,17,16,17,'F');mapRect(m,22,17,40,17,'F');mapRect(m,63,17,69,17,'F');
    mapRect(m,24,2,36,5,'s');mapRect(m,46,16,60,20,'s');
    MAPS[m][3][27]='C';MAPS[m][3][34]='C';MAPS[m][19][48]='C';MAPS[m][19][58]='C';
    for(int c=4;c<HIGHWAY_COLS-2;c+=5){
        if(c<24||c>36)MAPS[m][2+(c%2)][c]='T';
        if(c<46||c>60)MAPS[m][19+(c%2)][c]='T';
    }
    for(unsigned i=0;i<HIGHWAY_WRECK_COUNT;i++){
        int c=highwayWrecks[i][0],r=highwayWrecks[i][1];
        mapRect(m,c,r,c+3,r+1,'V');
    }
    // Small concrete road dividers: no continuous wall across the road.
    mapRect(m,18,10,19,10,'H');mapRect(m,46,10,47,10,'H');
}
static void buildRouteGates(void){
    for(int m=0;m<TOTAL_MAPS;m++)if(routeNext(m)>=0){
        int c=routeExitCol(m),r=routeExitRow(m);
        // Keep the three-wide boundary exit marked in the same grid as walls.
        for(int y=r-1;y<=r+1;y++)MAPS[m][y][c]=EXIT_TILE;
    }
}
