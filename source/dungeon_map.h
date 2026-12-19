#pragma once
/* All stone walls, columns and furnishings use the shared collision grid.
 * Open central corridor links the entry, ritual chamber and throne room. */
#define DUNGEON_PLAYER_X 550.f
#define DUNGEON_PLAYER_Y 510.f
#define DUNGEON_JOSH_X 550.f
#define DUNGEON_JOSH_Y 350.f
#define DUNGEON_SCOTT_X 710.f
#define DUNGEON_SCOTT_Y 350.f
static void buildDungeon(void){
    int m=DUNGEON_MAP;
    mapRect(m,1,1,54,34,'e');
    mapRect(m,24,1,31,34,'a');
    mapRect(m,12,3,12,29,'#');mapRect(m,43,3,43,29,'#');
    mapRect(m,12,8,12,10,'e');mapRect(m,43,8,43,10,'e');
    mapRect(m,12,19,12,21,'e');mapRect(m,43,19,43,21,'e');
    mapRect(m,13,12,42,12,'#');mapRect(m,24,12,31,12,'D');
    for(int r=6;r<=29;r+=6){MAPS[m][r][18]='P';MAPS[m][r][37]='P';}
    mapRect(m,25,3,30,5,'N');
    mapRect(m,22,6,33,6,'a');
    mapRect(m,23,16,32,21,'a');
    mapRect(m,35,15,39,15,'F');mapRect(m,39,16,39,19,'F');mapRect(m,35,19,39,19,'F');
    for(int r=4;r<=30;r+=5){MAPS[m][r][1]='W';MAPS[m][r][54]='W';}
    MAPS[m][6][10]='C';MAPS[m][6][45]='C';MAPS[m][26][8]='C';MAPS[m][26][47]='C';
    MAPS[m][32][21]='C';MAPS[m][32][34]='C';
}
