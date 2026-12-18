/* Hollow Cathedral: all traversable architecture is encoded in this grid. */
#define CAT_LOG_COUNT 5
#define LORE_LOG_COUNT (GZ_LOG_COUNT+CAT_LOG_COUNT)
static const GzLog cathedralLogs[CAT_LOG_COUNT]={
 {5,7,"06 / THE PURPLE ORDER",{"We found an order hidden in the town.","They call Drake Berry Scary Berry.","Fear, not love, binds their followers.","Purple robes echo their distant god.","The infected still wear those robes.",NULL},5},
 {17,5,"07 / THE RANKS",{"Initiates wear plain purple hoods.","Silver marks a Disciple. Crimson","marks a Zealot. Gold marks a Warden.","Only the High Priest bears a crown.","The ranks survive even the infection.",NULL},6},
 {50,6,"08 / SCARY BERRY",{"The order calls the disaster a sign","of Scary Berry's terrible power.","Its records insist no one is safe.","But I suspect their god never cared.","Their fear became their doctrine.",NULL},7},
 {25,9,"09 / THE TWIN ALTAR",{"Two figures stand above the altar.","Drake Berry rules; Tung Tung guides","souls judged worthy of heaven.","The order left offerings here.","Yet the angel never answered them.",NULL},8},
 {50,26,"10 / THE LAST WARDEN",{"Most of the order is infected.","The High Priest still calls the others.","They answer as if they remember him.","The doors are open. Leave while","there is still a way out.",NULL},9}
};
static const GzLog *loreLog(int i){return i<GZ_LOG_COUNT?&gzLogs[i]:&cathedralLogs[i-GZ_LOG_COUNT];}
static void catRoom(int x0,int y0,int x1,int y1){
    mapRect(3,x0,y0,x1,y1,'#');mapRect(3,x0+1,y0+1,x1-1,y1-1,'e');
}
static void buildCathedral(void){
    mapRect(3,1,1,54,34,'q');
    mapRect(3,9,3,46,29,'#');mapRect(3,10,4,45,28,'e');
    mapRect(3,25,4,30,34,'a');
    mapRect(3,25,3,30,3,'#');mapRect(3,25,29,30,29,'D');
    mapRect(3,9,16,9,18,'D');mapRect(3,46,16,46,18,'D');
    for(int y=6;y<29;y+=5){MAPS[3][y][9]='W';MAPS[3][y][46]='W';}
    for(int x=12;x<45;x+=5)MAPS[3][3][x]='W';
    // Nave and aisles, with genuine open side entrances.
    for(int y=14;y<=25;y+=3){mapRect(3,15,y,23,y,'B');mapRect(3,32,y,40,y,'B');}
    mapRect(3,12,11,43,11,'#');mapRect(3,24,11,31,11,'D');
    mapRect(3,10,11,11,11,'D');mapRect(3,44,11,45,11,'D');
    mapRect(3,24,5,31,7,'N'); // twin shrine on visible altar footprint
    MAPS[3][5][13]='H';MAPS[3][5][42]='H';
    MAPS[3][9][20]='C';MAPS[3][9][35]='C';
    // Detached west and east cloisters, each with two entrances.
    catRoom(2,4,7,12);mapRect(3,4,12,5,12,'D');mapRect(3,7,8,7,9,'D');
    catRoom(48,4,53,12);mapRect(3,50,12,51,12,'D');mapRect(3,48,8,48,9,'D');
    catRoom(2,22,7,32);mapRect(3,4,22,5,22,'D');mapRect(3,7,26,7,27,'D');
    catRoom(48,22,53,32);mapRect(3,50,22,51,22,'D');mapRect(3,48,26,48,27,'D');
    for(int y=14;y<=20;y+=6){MAPS[3][y][5]='H';MAPS[3][y][50]='H';}
    MAPS[3][10][3]='C';MAPS[3][10][52]='C';MAPS[3][30][3]='C';MAPS[3][30][52]='C';
    MAPS[3][27][13]='C';MAPS[3][27][42]='C';MAPS[3][32][20]='C';MAPS[3][32][35]='C';
    // Accessible papers on lecterns, never hidden behind other solid geometry.
    for(int i=0;i<CAT_LOG_COUNT;i++)MAPS[3][cathedralLogs[i].r][cathedralLogs[i].c]='O';
}
