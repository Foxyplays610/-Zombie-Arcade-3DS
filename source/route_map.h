#pragma once
/* Campaign topology is independent of the selectable main chapters. */
#define EXIT_TILE '>'
#define DIRT_TILE 'm'
static bool routeGateOpen=false;
static bool routeIsTransit(int map){return map==HIGHWAY_MAP||map==DIRT_ROAD_MAP||map==FOREST_MAP;}
static bool routeHasContamination(int map){return map==2||map==DIRT_ROAD_MAP;}
static bool routeExitNorth(int map){return map==1||map==DIRT_ROAD_MAP||map==3;}
static int routeNext(int map){
    switch(map){case 0:return HIGHWAY_MAP;case HIGHWAY_MAP:return 1;case 1:return DIRT_ROAD_MAP;case DIRT_ROAD_MAP:return 2;case 2:return FOREST_MAP;case FOREST_MAP:return 3;case 3:return DUNGEON_MAP;default:return -1;}
}
static int routeUnlockWave(int map){return routeNext(map)<0?0:routeIsTransit(map)?5:10;}
static int routeExitRow(int map){return map==3?5:routeExitNorth(map)?0:map==HIGHWAY_MAP?11:map==FOREST_MAP?FOREST_ROWS/2:18;}
static int routeExitCol(int map){
    if(map==3)return 27;
    if(map==1)return 27; // end of freight avenue
    if(map==DIRT_ROAD_MAP)return DIRT_COLS/2;
    if(map==FOREST_MAP)return FOREST_COLS-1;
    return (map==0?TOWN_COLS:map==HIGHWAY_MAP?HIGHWAY_COLS:BASE_MAP_COLS)-1;
}
static bool routeShouldOpen(int map,int wave){return routeNext(map)>=0&&wave>=routeUnlockWave(map);}
static bool routeAtExit(int map,float x,float y,float moveX,float moveY){
    if(!routeGateOpen||routeNext(map)<0)return false;
    int c=routeExitCol(map),r=routeExitRow(map);
    if(map==3)return moveY<0&&y>=100&&y<=112&&x>=547&&x<=573;
    if(routeExitNorth(map))return moveY<0&&y<=13&&x>=(c-1)*TILE_SIZE+7&&x<=(c+2)*TILE_SIZE-7;
    return moveX>0&&x>=(c+1)*TILE_SIZE-13&&y>=(r-1)*TILE_SIZE+7&&y<=(r+2)*TILE_SIZE-7;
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
/* The dirt road travels from the southern industrial outskirts to the
 * northern reactor approach. All puddles are walkable, avoidable hazards. */
static int dirtCenter(int row){
    if(row<9)return DIRT_COLS/2;
    if(row<19)return DIRT_COLS/2+(row-9)/3;
    if(row<31)return DIRT_COLS/2+3-(row-19)/3;
    return DIRT_COLS/2;
}
static const int dirtPuddles[][4]={
    {13,36,15,37},{19,31,21,32},{14,25,16,26},
    {21,18,23,19},{15,12,16,14},{18,6,20,7}
};
#define DIRT_PUDDLE_COUNT (sizeof dirtPuddles/sizeof dirtPuddles[0])
static void buildDirtRoad(void){
    const int m=DIRT_ROAD_MAP;
    for(int r=1;r<DIRT_ROWS-1;r++){
        int c=dirtCenter(r);
        mapRect(m,c-5,r,c+5,r,DIRT_TILE);
        // Scattered treelines and short fence segments, never a closed ring.
        if(r%5==2){MAPS[m][r][3+(r%3)]='T';MAPS[m][r][DIRT_COLS-5-(r%3)]='T';}
        if(r%7==3){MAPS[m][r][c-7]='T';MAPS[m][r][c+7]='T';}
    }
    mapRect(m,7,8,7,12,'F');mapRect(m,25,23,25,28,'F');
    mapRect(m,6,32,9,32,'F');mapRect(m,22,39,25,39,'F');
    // Roadside supply pull-offs, with dirt approaches and reachable crates.
    mapRect(m,7,16,11,20,DIRT_TILE);MAPS[m][18][8]='C';
    mapRect(m,22,34,26,37,DIRT_TILE);MAPS[m][35][25]='C';
    MAPS[m][5][10]='C';MAPS[m][42][22]='C';
    for(unsigned i=0;i<DIRT_PUDDLE_COUNT;i++)
        mapRect(m,dirtPuddles[i][0],dirtPuddles[i][1],dirtPuddles[i][2],dirtPuddles[i][3],'n');
}
/* A gently curving east-west forest trail, with wide bypass lanes and
 * open supply clearings. No radiation or map-specific enemies. */
static int forestCenter(int col){
    if(col<8)return FOREST_ROWS/2;
    if(col<20)return FOREST_ROWS/2-(col-8)/3;
    if(col<32)return FOREST_ROWS/2-4+(col-20)/2;
    if(col<44)return FOREST_ROWS/2+2;
    if(col<56)return FOREST_ROWS/2+2-(col-44)/5;
    return FOREST_ROWS/2;
}
static const int forestClearings[][2]={{13,21},{24,5},{40,24},{53,8}};
static void buildForest(void){
    const int m=FOREST_MAP;
    for(int c=1;c<FOREST_COLS-1;c++){
        int r=forestCenter(c);
        mapRect(m,c,r-3,c,r+3,DIRT_TILE);
    }
    // Stagger tree trunks, leaving at least one walkable tile between them.
    for(int r=2;r<FOREST_ROWS-2;r+=3)for(int c=2;c<FOREST_COLS-2;c+=3){
        int x=c+((r+c)%2),y=r+((r*3+c)%2);
        if(MAPS[m][y][x]=='.'&&abs(y-forestCenter(x))>4)
            MAPS[m][y][x]='T';
    }
    for(unsigned i=0;i<sizeof forestClearings/sizeof forestClearings[0];i++){
        int c=forestClearings[i][0],r=forestClearings[i][1];
        mapRect(m,c-2,r-2,c+2,r+2,DIRT_TILE);
        MAPS[m][r][c]='C';
    }
    // Boundary is a continuous treeline, with the east gate cut into it.
}
static void buildRouteGates(void){
    for(int m=0;m<TOTAL_MAPS;m++)if(routeNext(m)>=0){
        int c=routeExitCol(m),r=routeExitRow(m);
        if(m==3){MAPS[3][r][c]=MAPS[3][r][c+1]=EXIT_TILE;continue;}
        // Three-wide gates on the actual boundary; orientation is map-specific.
        for(int i=-1;i<=1;i++)MAPS[m][r+(routeExitNorth(m)?0:i)][c+(routeExitNorth(m)?i:0)]=EXIT_TILE;
    }
}
