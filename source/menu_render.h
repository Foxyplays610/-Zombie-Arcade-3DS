/* Original rustic menu art. Bounded, deterministic pixel geometry; no new
 * texture allocations or per-frame random numbers. Shared by PC and 3DS. */
static u32 rusticCream(void){return hudCol(241,218,176);}
static u32 rusticGold(void){return hudCol(227,169,97);}
static u32 rusticMuted(void){return hudCol(169,151,124);}
static void rusticRect(int x,int y,int w,int h,float z,u32 c){C2D_DrawRectSolid(x,y,z,w,h,c);}
static void rusticCenter(const char *s,int x,int w,int y,float scale,u32 c){
    float textW=pixelFontReady?pixelTextWidth(s,scale):strlen(s)*scale*8;
    drawText(s,x+(w-textW)*.5f,y,scale,c);
}
static void rusticRivet(int x,int y){
    rusticRect(x,y,5,5,.45f,hudCol(41,30,23));
    rusticRect(x+1,y+1,3,3,.46f,hudCol(156,117,71));
    rusticRect(x+1,y+1,2,1,.47f,hudCol(219,179,112));
}
static void rusticWood(int w,int h){
    rusticRect(0,0,w,h,.01f,hudCol(37,29,24));
    for(int y=0;y<h;y+=24){
        int hh=h-y<24?h-y:24;
        rusticRect(0,y,w,hh,.02f,(y/24)%2?hudCol(57,42,32):hudCol(65,47,35));
        rusticRect(0,y,w,1,.03f,hudCol(105,77,52));
        if(hh>2)rusticRect(0,y+hh-2,w,2,.03f,hudCol(29,24,22));
        for(int j=0;j<7;j++){
            int x=(y*17+j*53+11)%w,len=12+(j*13+y)%43,gy=y+4+(j*7)%15;
            if(x+len>w)len=w-x;
            if(gy<y+hh-2)rusticRect(x,gy,len,1,.04f,j%2?hudCol(76,54,39):hudCol(49,36,30));
        }
    }
    rusticRect(0,0,w,4,.05f,hudCol(35,30,27));rusticRect(0,h-5,w,5,.05f,hudCol(27,24,22));
}
static void rusticPlate(int x,int y,int w,int h,bool selected){
    rusticRect(x+2,y+3,w,h,.10f,hudCol(27,23,20));
    rusticRect(x,y,w,h,.11f,selected?hudCol(180,124,65):hudCol(107,83,60));
    rusticRect(x+1,y+1,w-2,h-2,.12f,selected?hudCol(78,50,32):hudCol(42,37,32));
    rusticRect(x+2,y+2,w-4,1,.13f,selected?hudCol(239,188,110):hudCol(136,104,68));
    rusticRect(x+2,y+h-3,w-4,1,.13f,hudCol(26,23,20));
    if(selected)rusticRect(x+3,y+5,3,h-10,.14f,rusticGold());
    rusticRivet(x+w-9,y+4);rusticRivet(x+w-9,y+h-9);
}
static void rusticSky(void){
    C2D_DrawRectangle(0,0,.01f,400,240,hudCol(30,42,43),hudCol(28,34,36),hudCol(132,94,60),hudCol(93,61,41));
    // Distant silhouettes and low, hazy sunlight.
    C2D_DrawCircleSolid(321,59,.02f,36,hudCol(165,120,76));
    C2D_DrawCircleSolid(321,59,.03f,30,hudCol(185,139,87));
    for(int i=0;i<12;i++){
        int x=i*38, y=127+(i*19)%35;
        rusticRect(x,y,38,240-y,.05f,hudCol(53,53,45));
        rusticRect(x+6,y-7,25,7,.05f,hudCol(53,53,45));
        for(int k=0;k<3;k++)rusticRect(x+6+k*10,y+8,3,8,.06f,hudCol(96,78,53));
    }
    for(int i=0;i<7;i++){
        int x=i*65-18,y=153+(i*13)%27;
        rusticRect(x,y,54,240-y,.07f,hudCol(30,37,35));
        rusticRect(x+5,y-9,34,9,.07f,hudCol(30,37,35));
        rusticRect(x+9,y+8,6,11,.08f,hudCol(77,65,45));
        rusticRect(x+28,y+8,6,11,.08f,hudCol(57,53,41));
    }
    rusticRect(0,208,400,32,.09f,hudCol(22,27,27));
    for(int i=0;i<18;i++){int x=i*24,y=212+(i*11)%12;rusticRect(x,y,14+(i%4)*3,1,.10f,hudCol(63,56,40));}
}
static const char *const rusticSettingsNames[SETTINGS_COUNT]={
    "SURVIVAL MODE","SOUND","DAY / NIGHT","GRAPHICS",
#ifdef ZA_PC
    "DISPLAY",
#else
    "3D MODE",
#endif
    "COMBAT EFFECTS","DIFFICULTY","HOLIDAYS"
};
static const char *rusticSettingValue(int item){
    switch(item){
    case SET_MODE:return survivalMode?"ON":"OFF";
    case SET_SOUND:return soundEnabled?"ON":"OFF";
    case SET_LIGHT:return LIGHT_MODES[lightingMode];
    case SET_GRAPHICS:return enhancedGraphics?"BALANCED":"STANDARD";
    case SET_DISPLAY:
#ifdef ZA_PC
        return pcFullScreen()?"FULLSCREEN":"WINDOWED";
#else
        return stereoEnabled?"SLIDER":"OFF";
#endif
    case SET_SEASON:return seasonModeName(seasonMode);
    case SET_DIFFICULTY:return difficultyNames[progression.difficulty];
    default:return combatEffectsEnabled?"ON":"OFF";
    }
}
static void drawRusticTitleTop(void){
    rusticSky();
    // Old plank sign with a riveted iron perimeter and a stamped title.
    rusticRect(39,25,326,143,.14f,hudCol(22,23,20));
    rusticRect(35,20,330,145,.15f,hudCol(131,92,54));
    rusticRect(38,23,324,139,.16f,hudCol(51,36,28));
    for(int i=0;i<5;i++){
        int y=25+i*27;
        rusticRect(40,y,320,25,.17f,i%2?hudCol(79,52,34):hudCol(88,59,37));
        rusticRect(40,y,320,1,.18f,hudCol(126,87,52));
        for(int j=0;j<5;j++)rusticRect(43+(i*47+j*73)%265,y+4+(j*7)%18,16+(j*7)%34,1,.19f,hudCol(104,69,42));
    }
    rusticRect(42,27,316,3,.20f,hudCol(160,115,65));rusticRect(42,155,316,3,.20f,hudCol(125,88,50));
    rusticRivet(44,32);rusticRivet(351,32);rusticRivet(44,146);rusticRivet(351,146);
    rusticCenter("ZOMBIE",36,330,40,2.5f,hudCol(33,25,22));
    rusticCenter("ZOMBIE",35,330,37,2.5f,rusticCream());
    rusticCenter("ARCADE",36,330,94,2.5f,hudCol(33,25,22));
    rusticCenter("ARCADE",35,330,91,2.5f,hudCol(215,140,77));
    rusticCenter("V81.0",35,330,147,.4f,rusticCream());
    if(seasonActive!=SEASON_NONE){
        seasonMotif(seasonActive,46,130,.24f,1.4f,0);
        seasonMotif(seasonActive,337,130,.24f,1.4f,1);
        rusticCenter(seasonNames[seasonActive],35,330,166,.4f,rusticGold());
    }
#ifdef ZA_PC
    rusticRect(17,181,366,44,.21f,hudCol(28,27,24));
    rusticRect(18,182,364,1,.22f,hudCol(160,118,72));
    rusticCenter(LEVEL_NAMES[selectedLevel],17,366,190,.79f,rusticCream());
    rusticCenter(survivalMode?"SURVIVAL MODE":"ARCADE MODE",17,366,211,.4f,rusticGold());
#else
    rusticRect(17,174,366,61,.21f,hudCol(28,27,24));
    rusticRect(18,175,364,1,.22f,hudCol(160,118,72));
    char info[64];snprintf(info,sizeof info,"%s / %s",LEVEL_NAMES[selectedLevel],survivalMode?"SURVIVAL":"ARCADE");
    rusticCenter(info,17,366,181,.4f,rusticGold());
    rusticCenter("CIRCLE PAD: MOVE | ABXY: FIRE",17,366,195,.4f,rusticCream());
    rusticCenter("UP: SEARCH  DOWN: RELOAD",17,366,207,.4f,rusticCream());
    rusticCenter("LEFT: GUN  RIGHT: LIGHT  L/R: MELEE",17,366,219,.4f,rusticCream());
#endif
}
static void drawRusticSettingsTop(void){
    rusticSky();
    rusticPlate(20,20,360,194,false);
    rusticCenter("SETTINGS",20,360,33,1.3f,rusticCream());
    rusticRect(40,63,320,1,.32f,hudCol(127,97,63));
    rusticCenter(rusticSettingsNames[settingsSelection],20,360,81,.78f,rusticGold());
    rusticCenter(rusticSettingValue(settingsSelection),20,360,106,1.15f,rusticCream());
    static const char *const help[SETTINGS_COUNT][2]={
        {"MORE INFECTED EACH WAVE.","APPLIES TO THE NEXT RUN."},
        {"MUSIC AND SOUND EFFECTS.","PREFERENCE SAVED."},
        {"CYCLE OR CHOOSE FIXED LIGHTING.","CHANGES THE WORLD'S LIGHT."},
        {"STANDARD FOR LOWER GPU LOAD.","BALANCED FOR EXTRA DETAIL."},
#ifdef ZA_PC
        {"SWITCH WINDOW OR FULLSCREEN.","F11 ALSO TOGGLES DISPLAY."},
#else
        {"ENABLE STEREO WITH THE SLIDER.","OFF USES ONE FLAT VIEW."},
#endif
        {"OPTIONAL STYLIZED HIT EFFECTS.","NO CHANGE TO DAMAGE OR RULES."},
        {"EASY / NORMAL / HARD.","APPLIES TO THE NEXT RUN."},
        {"USE TODAY'S DATE OR PICK A THEME.","COSMETIC ONLY. PREFERENCE SAVED."}
    };
    if(settingsSelection==SET_SEASON)rusticCenter(seasonActive==SEASON_NONE?"NO ACTIVE EVENT":seasonNames[seasonActive],20,360,133,.4f,rusticGold());
    rusticCenter(help[settingsSelection][0],20,360,155,.4f,rusticMuted());
    rusticCenter(help[settingsSelection][1],20,360,171,.4f,rusticMuted());
    rusticCenter(settingsReturn==ST_PAUSE?"RUN PAUSED":"MAIN MENU",20,360,193,.4f,rusticGold());
}
static void drawRusticMenuBottom(void){
    rusticWood(320,240);
    bool paused=g.state==ST_PAUSE,settings=g.state==ST_SETTINGS;
    const char *heading=settings?"SETTINGS":paused?"PAUSED":"MAIN MENU";
    drawText(heading,14,13,.8f,rusticCream());
    rusticRect(12,33,296,2,.06f,hudCol(157,111,62));
    if(settings){
#ifdef ZA_PC
        drawText("ENTER / CLICK: CHANGE",182,20,.4f,rusticMuted());
#else
        drawText("A / TAP: CHANGE",211,20,.4f,rusticMuted());
#endif
        for(int i=0;i<SETTINGS_COUNT;i++){
            int y=SETTINGS_Y+i*SETTINGS_PITCH;
            rusticPlate(MENU_X,y,MENU_W,SETTINGS_H,i==settingsSelection);
            if(i==settingsSelection)drawText(">",22,y+5,.4f,rusticGold());
            drawText(rusticSettingsNames[i],36,y+3,.65f,rusticCream());
            const char *v=rusticSettingValue(i);
            int tw=pixelFontReady?pixelTextWidth(v,.65f):(int)strlen(v)*7;
            drawText(v,284-tw,y+3,.65f,i==settingsSelection?rusticGold():rusticMuted());
        }
        rusticPlate(MENU_X,SETTINGS_BACK_Y,MENU_W,SETTINGS_BACK_H,false);
#ifdef ZA_PC
        rusticCenter("ESC / CLICK: BACK",MENU_X,MENU_W,213,.4f,rusticCream());
#else
        rusticCenter("B / TAP: BACK",MENU_X,MENU_W,213,.4f,rusticCream());
#endif
        return;
    }
    if(g.state==ST_CONFIRM_NEW){
        rusticCenter("REPLACE SAVED RUN?",12,296,54,.79f,rusticGold());
        rusticCenter("STARTING OVER DELETES THE SAVE.",12,296,84,.4f,rusticCream());
        rusticPlate(12,120,142,36,!confirmYes);rusticPlate(166,120,142,36,confirmYes);
        rusticCenter("CANCEL",12,142,130,.79f,rusticCream());
        rusticCenter("NEW RUN",166,142,130,.79f,rusticCream());
        if(checkpointError)rusticCenter("COULD NOT DELETE SAVE",12,296,181,.4f,rusticGold());
        return;
    }
    static const char *const titleItems[MAIN_MENU_COUNT]={"START GAME","CONTINUE RUN","SELECT LEVEL","CONTEXT","SKILL TREE","SETTINGS"};
    static const char *const pauseItems[PAUSE_MENU_COUNT]={"RESUME","SAVE & QUIT","RESTART LEVEL","SETTINGS","MAIN MENU"};
    for(int i=0;i<(paused?PAUSE_MENU_COUNT:MAIN_MENU_COUNT);i++){
        int y=MENU_Y+i*MENU_PITCH;bool sel=i==(paused?pauseSelection:menuSelection);
        rusticPlate(MENU_X,y,MENU_W,MENU_H,sel);
        if(sel)drawText(">",23,y+9,.4f,rusticGold());
        bool unavailable=!paused&&i==MENU_CONTINUE&&!hasCheckpoint;
        drawText(paused?pauseItems[i]:titleItems[i],38,y+3,.79f,unavailable?rusticMuted():sel?rusticGold():rusticCream());
        char savedRun[64];snprintf(savedRun,sizeof savedRun,"%s / WAVE %u",LEVEL_NAMES[hasCheckpoint?checkpoint.map:0],checkpoint.wave);
        const char *sub=paused?(i==PAUSE_SETTINGS?"AUDIO / DISPLAY / GAMEPLAY":i==PAUSE_SAVE?"RESTART THIS WAVE LATER":i==PAUSE_RESTART?"RESET CURRENT RUN":i==PAUSE_TITLE?"LEAVE WITHOUT SAVING":"CONTINUE CURRENT RUN"):
            (i==MENU_CONTINUE?(hasCheckpoint?savedRun:"NO SAVED RUN"):i==MENU_LEVEL?LEVEL_NAMES[selectedLevel]:i==MENU_CONTEXT?"NOTES / INDEX / MAP / LEGACY":i==MENU_SKILLS?"PERMANENT UPGRADES":i==MENU_SETTINGS?"AUDIO / DISPLAY / GAMEPLAY":survivalMode?"SURVIVAL MODE":"ARCADE MODE");
        drawText(sub,39,y+17,.30f,rusticMuted());
    }
    if(checkpointError){rusticCenter("SAVE ERROR - TRY AGAIN",0,320,220,.4f,rusticGold());return;}
#ifdef ZA_PC
    rusticCenter("ARROWS / ENTER OR CLICK",0,320,219,.4f,rusticCream());
#else
    rusticCenter("D-PAD / A OR TAP",0,320,219,.4f,rusticCream());
#endif
}
