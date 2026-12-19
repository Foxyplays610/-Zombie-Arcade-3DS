/* Ground Zero — fictional reactor campus. Every visible solid prop is a
 * blocking tile; every door and walk lane is part of the same collision grid. */
typedef struct {int c,r;const char *title;const char *line[6];int archiveId;int storyOrder;} GzLog;
#define GZ_LOG_COUNT 5
static const GzLog gzLogs[GZ_LOG_COUNT]={
 {28,28,"INCIDENT REPORT",{"A blast shook the station.","The sky turned ash-green.","Emergency calls from the hospital","stopped shortly after the disaster.","Someone knew this would happen.",NULL},0,200},
 {6,10,"HOSPITAL RECORD",{"An elderly patient died of the flu.","Fallout reached the hospital.","Something impossible awakened.","The illness fused with her blood","and became a hungry parasite.",NULL},1,400},
 {39,5,"INFECTION NOTES",{"The parasite hungers for blood.","The infected no longer act human.","Bites and scratches spread it.","Keep away from their hands and jaws.","The dead are not truly resting.",NULL},2,500},
 {14,27,"THE FERRYMAN",{"The last nurse wrote of a figure","standing beside the dying.","His name was Tung Tung.","He gathers the souls of those","worthy of entering heaven.",NULL},3,600},
 {49,4,"THE DIVINE ARCHIVE",{"This was never an accident.","Drake Berry, god of our universe,","grew bored of humanity.","He caused the reactor disaster","to make things interesting.","Tung Tung remembers every soul."},4,100},
};
typedef struct {int c0,r0,c1,r1;} GzPoolRegion;
#define GZ_POOL_COUNT 4
static const GzPoolRegion gzPools[GZ_POOL_COUNT]={
    {8,5,8,6},{14,10,15,11},{5,17,7,18},{46,17,48,18}
};
static int gzPoolAt(float x,float y){
    int c=(int)floorf(x/TILE_SIZE),r=(int)floorf(y/TILE_SIZE);
    if(c<0||c>=MAP_COLS||r<0||r>=MAP_ROWS||MAPS[2][r][c]!='n')return -1;
    for(int p=0;p<GZ_POOL_COUNT;p++){
        const GzPoolRegion *a=&gzPools[p];
        if(c>=a->c0&&c<=a->c1&&r>=a->r0&&r<=a->r1)return p;
    }
    return -1;
}
static void gzPoolCenter(int p,float *x,float *y){
    const GzPoolRegion *a=&gzPools[p];
    *x=(a->c0+a->c1+1)*TILE_SIZE*.5f;*y=(a->r0+a->r1+1)*TILE_SIZE*.5f;
}
static void gzBuilding(int x0,int y0,int x1,int y1,char floor){
    mapRect(2,x0,y0,x1,y1,'#');
    mapRect(2,x0+1,y0+1,x1-1,y1-1,floor);
    for(int c=x0+3;c<x1-1;c+=5)MAPS[2][y0][c]='W';
}
static void buildGroundZero(void){
    mapRect(2,1,1,54,34,'k');
    // Broad interconnected service lanes; no single mandatory hazard route.
    mapRect(2,24,1,30,34,'q');mapRect(2,1,16,54,20,'q');
    mapRect(2,23,1,23,34,'s');mapRect(2,31,1,31,34,'s');
    mapRect(2,1,15,22,15,'s');mapRect(2,32,15,54,15,'s');
    mapRect(2,1,21,22,21,'s');mapRect(2,32,21,54,21,'s');
    // Northwest containment hall: sealed fictional core, catwalks and cover.
    gzBuilding(2,2,21,14,'j');
    mapRect(2,9,14,12,14,'D');mapRect(2,21,7,21,10,'D');
    mapRect(2,8,4,15,11,'M');mapRect(2,10,6,13,9,'N');

    mapRect(2,3,4,5,4,'H');mapRect(2,17,5,19,5,'H');
    mapRect(2,17,11,19,11,'L');MAPS[2][12][4]='C';MAPS[2][12][18]='C';
    // Northeast research and control building. Archive has one real locked
    // entrance and no access until wave 3; other rooms are freely explorable.
    gzBuilding(34,2,53,14,'l');
    mapRect(2,41,14,44,14,'D');mapRect(2,34,7,34,10,'D');mapRect(2,53,10,53,11,'D');
    mapRect(2,45,3,45,8,'#');mapRect(2,45,8,52,8,'#');MAPS[2][8][49]='A';
    mapRect(2,36,4,38,4,'H');mapRect(2,36,11,39,11,'H');
    MAPS[2][5][42]='C';MAPS[2][12][36]='C';MAPS[2][11][50]='C';MAPS[2][4][51]='C';
    MAPS[2][6][48]='Y'; // apparition: walkable, never a zombie spawn point
    // Southwest medical and decontamination wing; multiple ways in.
    gzBuilding(2,23,21,33,'l');
    mapRect(2,9,23,12,23,'D');mapRect(2,21,27,21,29,'D');
    mapRect(2,6,25,6,27,'B');mapRect(2,9,25,9,27,'B');
    mapRect(2,4,30,7,30,'H');mapRect(2,17,25,19,25,'H');
    MAPS[2][31][5]='C';MAPS[2][31][11]='C';MAPS[2][30][18]='C';
    // Southeast service depot: sealed drums, machines, supply crates.
    gzBuilding(34,23,53,33,'j');
    mapRect(2,41,23,44,23,'D');mapRect(2,34,27,34,29,'D');
    mapRect(2,37,25,39,25,'H');mapRect(2,48,25,51,25,'H');
    mapRect(2,37,30,39,31,'L');mapRect(2,48,30,49,31,'L');
    MAPS[2][28][37]='C';MAPS[2][31][44]='C';MAPS[2][27][51]='C';
    // Outdoor contamination pools, barriers and visible cover; all have bypass lanes.
    for(int p=0;p<GZ_POOL_COUNT;p++){
        const GzPoolRegion *a=&gzPools[p];mapRect(2,a->c0,a->r0,a->c1,a->r1,'n');
    }
    mapRect(2,22,5,22,9,'F');mapRect(2,33,5,33,9,'F');
    MAPS[2][19][12]='L';MAPS[2][17][40]='L';MAPS[2][22][25]='C';MAPS[2][22][30]='C';
    mapRect(2,16,17,19,18,'V'); // visible wreck, exact 4x2 footprint
    for(int i=0;i<GZ_LOG_COUNT;i++)MAPS[2][gzLogs[i].r][gzLogs[i].c]='O';
}
