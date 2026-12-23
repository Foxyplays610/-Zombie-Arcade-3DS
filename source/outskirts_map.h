/* Outskirts: eastern hospital district and a true, linked upper story.
 * Floor two lives in a sealed backing region, not behind a fake doorway.
 * The same tiles drive collision, rendering, spawning, maps and pathfinding. */
#define TOWN_COLS 72
#define TOWN_ROWS 36
#define HOSP_UPPER_ROW 36
#define HOSP_X0 57
#define HOSP_X1 69
#define HOSP_Y0 3
#define HOSP_Y1 15
#define HOSP_OFFSET 36
#define HOSP_STAIR_C 67
#define HOSP_STAIR_R 12
#define OUT_LOG_COUNT 5
static const GzLog outskirtsLogs[OUT_LOG_COUNT]={
 {60,42,"NURSE ELLIS",{"Elderly Mrs. Vale died of the flu.","After the reactor alarm, ash drifted past.","Her eyes opened. She stood up and lunged.","I ran. The whole ward was screaming.","She was the first. I know she was.",NULL},10,300},
 {6,4,"MRS. HART",{"I heard the sirens from my kitchen.","My neighbor knocked, but he wasn't himself.","I hid in my room until the street fell quiet.","If anyone reads this, survive.","Please, for humanity's sake.",NULL},11,700},
 {20,5,"MR. REYES",{"I delivered supplies to the hospital.","People were running from the entrance.","By dusk the whole town was changed.","I've locked the door. My radio is silent.","I hope someone makes it out.",NULL},12,800},
 {19,28,"JONAH'S LETTER",{"We waited for the rescue trucks.","None came. The power went out.","I can hear footsteps in the garden.","If you find this, keep going. Survive.","There must be a tomorrow.",NULL},13,900},
 {9,28,"ADA'S LAST LOG",{"I boarded up the windows at dawn.","The streets are empty, but I'm not alone.","I left some supplies for whoever comes next.","Please survive, for humanity's sake.","Don't let this be the end of us.",NULL},14,1000},
};
static bool hospitalUpperRow(int row){return row>=HOSP_UPPER_ROW;}
static bool hospitalInside(int c,int r){
    if(hospitalUpperRow(r))r-=HOSP_OFFSET;
    return c>=HOSP_X0&&c<=HOSP_X1&&r>=HOSP_Y0&&r<=HOSP_Y1;
}
typedef struct {int c,r,x0,y0,x1,y1;} TownStair;
static const TownStair townStairs[]={
 {HOSP_STAIR_C,HOSP_STAIR_R,HOSP_X0,HOSP_Y0,HOSP_X1,HOSP_Y1},
 {7,4,2,2,11,8},
 {19,4,16,2,23,8}
};
#define TOWN_STAIR_COUNT (sizeof townStairs/sizeof townStairs[0])
static int townUpperRoom(int col,int row){
    if(!hospitalUpperRow(row))return -1;
    row-=HOSP_OFFSET;
    for(unsigned i=0;i<TOWN_STAIR_COUNT;i++){
        const TownStair *t=&townStairs[i];if(col>=t->x0&&col<=t->x1&&row>=t->y0&&row<=t->y1)return i;
    }
    return -1;
}
static bool hospitalStairLink(int c,int r,int *nc,int *nr){
    for(unsigned i=0;i<TOWN_STAIR_COUNT;i++){
        const TownStair *t=&townStairs[i];
        if(c==t->c&&(r==t->r||r==t->r+HOSP_OFFSET)){*nc=c;*nr=r==t->r?r+HOSP_OFFSET:r-HOSP_OFFSET;return true;}
    }
    return false;
}
static void buildResidentialUpper(void){
    for(unsigned i=1;i<TOWN_STAIR_COUNT;i++){
        const TownStair *t=&townStairs[i];int y=t->y0+HOSP_OFFSET;
        mapRect(0,t->x0,y,t->x1,t->y1+HOSP_OFFSET,'#');
        mapRect(0,t->x0+1,y+1,t->x1-1,t->y1+HOSP_OFFSET-1,'i');
        MAPS[0][t->r][t->c]='u';MAPS[0][t->r+HOSP_OFFSET][t->c]='w';
        MAPS[0][y+1][t->x0+1]='B';MAPS[0][y+1][t->x1-1]='S';
        MAPS[0][y+5][t->x1-1]='C';MAPS[0][y][t->x0+2]='W';
    }
}
static void hospitalRoom(int offset){
    mapRect(0,HOSP_X0,HOSP_Y0+offset,HOSP_X1,HOSP_Y1+offset,'#');
    mapRect(0,HOSP_X0+1,HOSP_Y0+offset+1,HOSP_X1-1,HOSP_Y1+offset-1,'h');
    for(int c=59;c<=67;c+=4)MAPS[0][HOSP_Y0+offset][c]='W';
    // A broad central corridor serves four rooms, with real doorways.
    mapRect(0,61,4+offset,61,10+offset,'#');
    mapRect(0,65,4+offset,65,10+offset,'#');
    MAPS[0][6+offset][61]='D';MAPS[0][9+offset][61]='D';
    MAPS[0][6+offset][65]='D';MAPS[0][9+offset][65]='D';
    mapRect(0,58,7+offset,60,7+offset,'#');
    mapRect(0,66,7+offset,68,7+offset,'#');
    MAPS[0][12+offset][HOSP_STAIR_C]=offset?'w':'u';
}
static void buildHospital(void){
    // Extend the east/west main street into a small forecourt.
    mapRect(0,55,16,70,20,'=');mapRect(0,55,15,70,15,'s');mapRect(0,55,21,70,21,'s');
    mapRect(0,62,13,64,16,'s');
    mapRect(0,55,22,70,24,'s');
    MAPS[0][23][59]='T';MAPS[0][23][67]='T';
    hospitalRoom(0);hospitalRoom(HOSP_OFFSET);
    // Ground floor: reception, waiting area, exam rooms and supply cabinets.
    mapRect(0,62,15,64,15,'D');mapRect(0,57,9,57,10,'D');
    MAPS[0][4][59]='b';MAPS[0][5][59]='f';
    MAPS[0][4][68]='S';MAPS[0][5][68]='C';
    MAPS[0][8][59]='b';MAPS[0][9][59]='f';
    MAPS[0][8][68]='d';MAPS[0][9][68]='C';
    mapRect(0,58,12,60,12,'d');MAPS[0][13][66]='S';
    // Upstairs: patient rooms, bedside tables and a nursing station.
    MAPS[0][40][59]='b';MAPS[0][41][59]='f';MAPS[0][42][60]='p';
    MAPS[0][40][67]='b';MAPS[0][41][67]='f';MAPS[0][40][66]='S';
    MAPS[0][44][59]='b';MAPS[0][45][59]='f';MAPS[0][47][58]='C';
    MAPS[0][44][67]='b';MAPS[0][45][67]='f';MAPS[0][47][68]='C';
    mapRect(0,59,48,60,48,'d');MAPS[0][49][64]='S';
    for(int i=0;i<OUT_LOG_COUNT;i++)MAPS[0][outskirtsLogs[i].r][outskirtsLogs[i].c]='p';
}
