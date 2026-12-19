/* Campaign overlays appear after night shading, so the exit stays legible. */
static void routeArrow(float x,float y,float dx,float dy,float size,u32 color,float depth){
    float len=sqrtf(dx*dx+dy*dy);if(len<.01f){dx=1;dy=0;}else{dx/=len;dy/=len;}
    float nx=-dy,ny=dx;
    float ax=x-dx*size*.50f,ay=y-dy*size*.50f,bx=x+dx*size*.1f,by=y+dy*size*.1f;
    C2D_DrawLine(ax,ay,color,bx,by,color,size*.30f,depth);
    C2D_DrawTriangle(x+dx*size*.58f,y+dy*size*.58f,color,
       bx+nx*size*.42f,by+ny*size*.42f,color,bx-nx*size*.42f,by-ny*size*.42f,color,depth);
}
static void drawRouteGuide(void){
    if(!routeGateOpen||routeNext(currentMap)<0)return;
    float tx,ty;int action=routeGuideTarget(&tx,&ty);
    float dx=tx-g.px,dy=ty-g.py;
    C2D_DrawRectSolid(5,5,.75f,145,32,C2D_Color32(16,25,31,230));
    C2D_DrawRectSolid(5,5,.76f,145,1,C2D_Color32(233,188,72,255));
    routeArrow(20,21,dx,dy,22,C2D_Color32(37,28,12,255),.79f);
    routeArrow(20,21,dx,dy,19,C2D_Color32(255,224,58,255),.80f);
    drawText(action==1?"UP: STAIRS DOWN":action==2?"OPEN SAFEHOUSE":"EXIT OPEN",38,9,.42f,C2D_Color32(255,224,76,255));
    drawText(action?routeExitNorth(currentMap)?"TO NORTH EXIT":"TO EAST EXIT":LEVEL_NAMES[routeNext(currentMap)],38,23,.32f,C2D_Color32(238,235,212,255));
}
static void drawGateTile(int col,int row){
    float x=col*20.f,y=row*20.f;
    bool north=routeExitNorth(currentMap);
    if(currentMap==3){
        if(routeGateOpen){dunStairs(x,y,.13f,true);routeArrow(x+10,y+10,0,-1,12,dunCol(245,207,62),.16f);}
        else if(catArtReady)catDraw(8,x,y,.10f,20,NULL);else dunStairs(x,y,.1f,false);
        return;
    }
    // Preserve the road surface and rotate both gate panels and arrows.
    if(currentMap==DIRT_ROAD_MAP)drawDirtTile(col,row,DIRT_TILE);
    else if(currentMap==FOREST_MAP)drawForestTile(col,row,DIRT_TILE);
    else if(artReady)artDraw(ART_ROAD0,x,y,.10f,20,20,NULL);
    else C2D_DrawRectSolid(x,y,.1f,20,20,C2D_Color32(53,64,72,255));
    if(!routeGateOpen){
        C2D_DrawRectSolid(x,y,.18f,20,20,C2D_Color32(56,59,63,255));
        C2D_DrawRectSolid(x+(north?0:3),y+(north?3:0),.19f,north?20:14,north?14:20,C2D_Color32(185,138,53,255));
        for(int i=0;i<3;i++)C2D_DrawRectSolid(x+(north?i*7:3),y+(north?3:i*7),.20f,north?3:14,north?14:3,C2D_Color32(51,47,39,255));
    }else{
        C2D_DrawRectSolid(x+(north?1:2),y+(north?16:1),.13f,north?18:2,north?2:18,C2D_Color32(222,180,80,255));
        routeArrow(x+10,y+10,north?0:1,north?-1:0,13,C2D_Color32(245,207,62,255),.14f);
    }
}
static void drawHighwayMark(int c,int r,char t){
    if(t!='=')return;
    float x=c*20.f,y=r*20.f;u32 white=C2D_Color32(206,205,177,215),gold=C2D_Color32(217,172,73,225);
    if(r==6)C2D_DrawRectSolid(x,y+2,.125f,20,1.4f,white);
    if(r==15)C2D_DrawRectSolid(x,y+17,.125f,20,1.4f,white);
    if(r==10){C2D_DrawRectSolid(x,y+17,.125f,20,1,gold);C2D_DrawRectSolid(x,y+19,.125f,20,1,gold);}
    if((r==8||r==13)&&c%3!=2)C2D_DrawRectSolid(x,y+10,.125f,20,1.4f,white);
}
