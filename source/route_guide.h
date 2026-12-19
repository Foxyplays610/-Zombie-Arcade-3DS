/* The arrow follows a cached reverse distance field, not a line through walls.
 * Hospital stairs are graph edges, just as in the infected pathfinder. */
static unsigned short routeDist[MAP_ROWS][MAP_COLS];
static int routeCacheMap=-1;
static bool routeCacheBarricade=false,routeCacheArchive=false;
static void refreshRouteGuide(void){
    if(!routeGateOpen)return;
    if(routeCacheMap==currentMap&&routeCacheBarricade==safeBarricaded&&routeCacheArchive==secretRoomOpen)return;
    routeCacheMap=currentMap;routeCacheBarricade=safeBarricaded;routeCacheArchive=secretRoomOpen;
    memset(routeDist,0xff,sizeof routeDist);
    static unsigned short queue[MAP_ROWS*MAP_COLS];int head=0,tail=0;
    int ec=routeExitCol(currentMap),er=routeExitRow(currentMap);
    routeDist[er][ec]=0;queue[tail++]=er*MAP_COLS+ec;
    const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
    while(head<tail){
        int v=queue[head++],c=v%MAP_COLS,r=v/MAP_COLS,sc,sr;
        if(currentMap==0&&hospitalStairLink(c,r,&sc,&sr)&&routeDist[sr][sc]==65535&&!mapBlockedBody(sc*20+10,sr*20+10,7)){
            routeDist[sr][sc]=routeDist[r][c]+1;queue[tail++]=sr*MAP_COLS+sc;
        }
        for(int j=0;j<4;j++){
            int nc=c+dx[j],nr=r+dy[j];
            if(nc<0||nr<0||nc>=mapCols()||nr>=mapRows()||routeDist[nr][nc]!=65535)continue;
            if(mapBlockedBody(nc*20+10,nr*20+10,7)||mapBlockedBody((c+nc)*10+10,(r+nr)*10+10,7))continue;
            routeDist[nr][nc]=routeDist[r][c]+1;queue[tail++]=nr*MAP_COLS+nc;
        }
    }
}
// Return 1 when the player is at a staircase and needs to interact, 2
// when the player has sealed the safehouse, otherwise a movement vector.
static int routeGuideTarget(float *tx,float *ty){
    refreshRouteGuide();
    int c=(int)(g.px/20),r=(int)(g.py/20),ec=routeExitCol(currentMap),er=routeExitRow(currentMap);
    *tx=ec*20+(routeExitNorth(currentMap)?10:19);*ty=er*20+(routeExitNorth(currentMap)?1:10);
    if(c<0||c>=mapCols()||r<0||r>=mapRows())return 0;
    if(currentMap==0&&playerUpper()&&c==HOSP_STAIR_C&&r==HOSP_STAIR_R+HOSP_OFFSET){*tx=g.px;*ty=g.py+20;return 1;}
    if(safeBarricaded&&safeInterior(c,r)&&routeDist[r][c]==65535){*tx=safeCol()*20+10;*ty=safeRow()*20+10;return 2;}
    unsigned short best=routeDist[r][c];if(best==0||best==65535)return 0;
    const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
    for(int i=0;i<4;i++){
        int nc=c+dx[i],nr=r+dy[i];
        if(nc<0||nc>=mapCols()||nr<0||nr>=mapRows())continue;
        if(routeDist[nr][nc]<best){best=routeDist[nr][nc];*tx=nc*20+10;*ty=nr*20+10;}
    }
    return 0;
}
