/* Draw the approved world overview as one texture, with live route geometry.
 * No expensive local-world lighting, simulation, or per-tile draws here. */
static C3D_Tex travelerMapTexture;
static Tex3DS_SubTexture travelerMapSub;
static bool travelerMapReady=false;
static bool initTravelerMap(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(travelerMapTextureData,sizeof travelerMapTextureData,&travelerMapTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=512||whole->height!=256){
        Tex3DS_TextureFree(sheet);C3D_TexDelete(&travelerMapTexture);return false;
    }
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    travelerMapSub=(Tex3DS_SubTexture){.width=400,.height=240,.left=whole->left,.top=whole->top,
        .right=whole->left+du*400.f/512,.bottom=whole->top+dv*240.f/256};
    Tex3DS_TextureFree(sheet);
    C3D_TexSetFilter(&travelerMapTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&travelerMapTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    return true;
}
static void travelerPlate(float x,float y,float w,float h,u32 border){
    C2D_DrawRectSolid(x,y,.51f,w,h,hudCol(20,26,18));
    C2D_DrawRectSolid(x,y,.52f,w,1,border);C2D_DrawRectSolid(x,y+h-1,.52f,w,1,border);
    C2D_DrawRectSolid(x,y+1,.52f,1,h-2,border);C2D_DrawRectSolid(x+w-1,y+1,.52f,1,h-2,border);
}
static void travelerLabel(const char *label,int cx,int y,bool visited){
    float scale=.46f;int width=pixelFontReady?pixelTextWidth(label,scale):(int)(strlen(label)*5.f);
    float x=clampf(cx-(width+8)*.5f,3,397-width-8);
    u32 col=visited?hudCol(255,222,141):hudCol(217,216,195),border=visited?hudCol(184,150,77):hudCol(116,120,103);
    travelerPlate(x,y,width+8,13,border);
    indexCenter(label,x,width+8,y+3,scale,col);
}
static void travelerLine(const TravelLeg *leg,bool done){
    const u32 gold=hudCol(255,214,86),warm=hudCol(126,73,30),gray=hudCol(188,189,174);
    float spacing=0;
    for(unsigned i=1;i<leg->count;i++){
        float x=leg->points[i-1].x,y=leg->points[i-1].y,dx=leg->points[i].x-x,dy=leg->points[i].y-y;
        float len=sqrtf(dx*dx+dy*dy);if(len<=.01f)continue;
        if(done){
            C2D_DrawLine(x,y,warm,x+dx,y+dy,warm,3.5f,.21f);
            C2D_DrawLine(x,y,gold,x+dx,y+dy,gold,1.8f,.22f);
            C2D_DrawCircleSolid(x,y,.22f,.9f,gold);
        }else{
            for(;spacing<len;spacing+=5.5f){
                float t=spacing/len;C2D_DrawCircleSolid(x+dx*t,y+dy*t,.22f,1.15f,gray);
            }
            spacing-=len;
        }
    }
}
static void travelerPin(float x,float y){
    u32 gold=hudCol(255,214,86),dark=hudCol(43,38,18),white=hudCol(255,246,184);
    C2D_DrawCircleSolid(x,y-5,.33f,6.0f,dark);
    C2D_DrawTriangle(x-5,y-3,dark,x+5,y-3,dark,x,y+3,dark,.33f);
    C2D_DrawCircleSolid(x,y-5,.34f,4.9f,gold);
    C2D_DrawTriangle(x-4,y-3,gold,x+4,y-3,gold,x,y+2,gold,.34f);
    C2D_DrawCircleSolid(x,y-5,.35f,2.5f,dark);
    C2D_DrawCircleSolid(x,y-5,.36f,1.0f,white);
}
static int travelerMarkerMap(void){return travelerReturn==ST_PLAY?currentMap:travelArchive.last;}
static void drawTravelerTop(void){
    u32 gold=hudCol(255,224,146),muted=hudCol(202,203,184),border=hudCol(167,143,89);
    if(travelerMapReady){C2D_Image im={.tex=&travelerMapTexture,.subtex=&travelerMapSub};C2D_DrawImageAt(im,0,0,.1f,NULL,1,1);}
    else C2D_DrawRectSolid(0,0,.1f,400,240,hudCol(39,54,43));
    for(unsigned i=0;i<TRAVEL_LEG_COUNT;i++)travelerLine(&travelerLegs[i],travelTraversed(&travelArchive,travelerLegs[i].id));
    C2D_DrawRectSolid(350,99,.25f,16,18,hudCol(60,46,65));
    C2D_DrawRectSolid(354,103,.26f,8,14,hudCol(154,134,150));
    C2D_DrawRectSolid(356,107,.27f,4,10,hudCol(27,19,34));
    travelerLabel("DUNGEON",358,122,travelVisited(&travelArchive,DUNGEON_MAP));
    // Compact native-resolution labels avoid covering the main landmark art.
    travelerLabel("OUTSKIRTS",49,179,travelVisited(&travelArchive,0));
    travelerLabel("THE HIGHWAY",141,185,travelVisited(&travelArchive,HIGHWAY_MAP));
    travelerLabel("ABANDONED YARD",248,185,travelVisited(&travelArchive,1));
    travelerLabel("THE DIRT ROAD",278,105,travelVisited(&travelArchive,DIRT_ROAD_MAP));
    travelerLabel("GROUND ZERO",237,62,travelVisited(&travelArchive,2));
    travelerLabel("THE FOREST",304,34,travelVisited(&travelArchive,FOREST_MAP));
    travelerLabel("HOLLOW CATHEDRAL",352,66,travelVisited(&travelArchive,3));
    const TravelPlace *active=travelPlace(travelerMarkerMap());
    if(active)travelerPin(active->marker.x,active->marker.y);
    travelerPlate(8,8,164,23,border);indexCenter("TRAVELER'S MAP",8,164,13,.63f,gold);
    // Small compass rose and legend, consistent with the approved preview.
    C2D_DrawLine(381,190,gold,381,207,gold,1.0f,.4f);
    C2D_DrawLine(374,200,gold,388,200,gold,1.0f,.4f);
    C2D_DrawTriangle(381,188,gold,378,195,gold,384,195,gold,.42f);
    drawText("N",379,179,.44f,gold);
    travelerPlate(21,215,358,19,border);
    C2D_DrawLine(31,224,gold,49,224,gold,2,.53f);drawText("TRAVELED",55,221,.46f,gold);
    C2D_DrawCircleSolid(151,224,.54f,4,gold);C2D_DrawCircleSolid(151,224,.55f,2,hudCol(20,26,18));drawText(travelerReturn==ST_PLAY?"YOU ARE HERE":"LAST LOCATION",160,221,.46f,gold);
    for(int k=0;k<4;k++)C2D_DrawCircleSolid(272+k*5,224,.54f,1,muted);
    drawText("UNTRAVELED",292,221,.46f,muted);
}
static void drawTravelerBottom(void){
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169),green=hudCol(160,213,158);
    char buf[64];hudPanel(5,7,310,31,false);drawText("TRAVELER'S MAP",13,14,.79f,gold);
    hudPanel(5,43,310,58,true);
    const TravelPlace *loc=travelPlace(travelerMarkerMap());
    drawText(travelerReturn==ST_PLAY?"CURRENT LOCATION":"LAST VISITED LOCATION",13,48,.40f,muted);
    drawText(loc?loc->name:"NO JOURNEY RECORDED",13,62,.58f,gold);
    if(travelerReturn==ST_PLAY){
        int next=routeNext(currentMap);const TravelPlace *destination=travelPlace(next);
        if(destination)snprintf(buf,sizeof buf,"NEXT: %s  / WAVE %d",destination->name,routeUnlockWave(currentMap));
        else snprintf(buf,sizeof buf,"END OF CURRENT CAMPAIGN");
        drawText(buf,13,85,.36f,white);
    }else drawText("HISTORY IS SAVED ACROSS RUNS",13,85,.36f,white);
    hudPanel(5,107,310,82,false);
    snprintf(buf,sizeof buf,"LOCATIONS VISITED  %d/%u",travelVisitedCount(&travelArchive),(unsigned)TRAVEL_PLACE_COUNT);
    drawText(buf,13,112,.46f,white);
    hudRect(13,124,294,7,hudCol(49,62,64));
    if(travelVisitedCount(&travelArchive))C2D_DrawRectSolid(13,124,.23f,294.f*travelVisitedCount(&travelArchive)/TRAVEL_PLACE_COUNT,7,green);
    snprintf(buf,sizeof buf,"ROUTE LEGS TRAVELED  %d/%u",travelLegCount(&travelArchive),(unsigned)TRAVEL_LEG_COUNT);
    drawText(buf,13,139,.46f,white);
    hudRect(13,151,294,7,hudCol(49,62,64));
    if(travelLegCount(&travelArchive))C2D_DrawRectSolid(13,151,.23f,294.f*travelLegCount(&travelArchive)/TRAVEL_LEG_COUNT,7,gold);
    drawText(travelerReturn==ST_PLAY?"GAME PAUSED WHILE VIEWING MAP":"LEVEL SELECT DOES NOT MARK ROADS",13,166,.36f,muted);
    if(travelTraversed(&travelArchive,TRAVEL_RETIRED_DIRECT_LEG))drawText("EARLIER DIRECT TRIP RECORDED",13,178,.36f,muted);
    contextBackButton(travelerReturn==ST_PLAY?"B: BACK TO GAME":"B: BACK TO CONTEXT");
}
