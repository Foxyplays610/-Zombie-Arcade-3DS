/* Transit card is displayed on both screens before and during stage reset.
 * The progress meter indicates the transition animation, with the actual
 * stage initialization completed before the runner can reach the end. */
static float travelProgress(void){
    float p=clampf(travelElapsed/TRAVEL_SECONDS,0,1);
    return travelPrepared?p:fminf(p,.23f);
}
static const char *const travelTips[7][2]={
    {"Sneak past infected when you can.","Quiet shoes reduce your footsteps."},
    {"Search roadside supply crates.","Run upgrades travel with you."},
    {"Flashlights reveal the road ahead.","Use the minimap to find the exit."},
    {"Reload before leaving a quiet area.","Walls and wrecks block projectiles."},
    {"The exit opens at the target wave.","You can stay longer or move on."},
    {"Green pools build contamination.","Step onto dry ground to recover."},
    {"Tree trunks block line of sight.","Search clearings for supplies."}
};
static void drawTravelTop(void){
    float p=travelProgress();u32 white=hudCol(233,235,217),gold=hudCol(255,217,88),muted=hudCol(141,170,174);
    C2D_DrawRectSolid(0,0,.04f,400,240,hudCol(12,21,29));
    for(int i=0;i<12;i++)C2D_DrawRectSolid(0,i*20,.05f,400,20,hudCol(12+i,20+i,29+i));
    C2D_DrawRectSolid(12,14,.09f,376,1,hudCol(68,91,96));
    bootCenter("TRAVELING TO",400,25,.54f,muted);
    bootCenter(LEVEL_NAMES[travelDestination],400,45,1.06f,gold);
    hudPanel(27,88,346,58,false);
    drawText("FIELD TIP",38,96,.43f,gold);
    const char *const *tip=travelTips[travelDestination==FOREST_MAP?6:travelDestination==DIRT_ROAD_MAP?5:travelTip<0?0:travelTip%5];
    drawText(tip[0],38,113,.44f,white);drawText(tip[1],38,126,.44f,muted);
    const float left=43,right=357,y=188;
    hudPanel(left-3,y-3,right-left+6,17,false);
    C2D_DrawRectSolid(left,y,.22f,right-left,11,hudCol(39,57,65));
    if(p>0)C2D_DrawRectSolid(left,y,.23f,(right-left)*p,11,gold);
    for(int i=1;i<8;i++)C2D_DrawRectSolid(left+(right-left)*i/8,y,.24f,1,11,hudCol(23,37,43));
    // Animated runner is perched ON TOP of the moving progress bar.
    float runnerX=left+(right-left)*p;
    hudArt(ART_RUNNER0+((int)(travelElapsed*10)%3),runnerX-16,y-32,32);
    char buf[40];snprintf(buf,sizeof buf,"LOADING %d%%",(int)(100*p));
    bootCenter(buf,400,212,.48f,white);
}
static void drawTravelBottom(void){
    float p=travelProgress();u32 gold=hudCol(246,197,110),white=hudCol(226,232,216),muted=hudCol(145,174,178);
    C2D_DrawRectSolid(0,0,.08f,320,240,hudCol(11,21,29));
    hudPanel(10,12,300,216,false);
    bootCenter("ROUTE IN PROGRESS",320,24,.70f,gold);
    bootCenter(LEVEL_NAMES[travelOrigin],320,66,.56f,white);
    routeArrow(160,100,0,1,22,gold,.3f);
    bootCenter(LEVEL_NAMES[travelDestination],320,125,.64f,white);
    C2D_DrawRectSolid(38,153,.22f,244,5,hudCol(51,68,73));
    if(p>0)C2D_DrawRectSolid(38,153,.23f,244*p,5,gold);
    bootCenter("SAME RUN. SAME SUPPLIES.",320,175,.43f,muted);
    bootCenter("HEALTH / UPGRADES / SCORE KEPT",320,192,.36f,muted);
}
