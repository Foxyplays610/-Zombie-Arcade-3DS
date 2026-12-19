/* Scripted, non-graphic story scenes shared by both platform targets. */
static void dunCaption(const char *speaker,const char *one,const char *two){
    dunRect(0,185,.74f,400,55,dunCol(17,13,26));
    dunRect(0,185,.75f,400,1,dunCol(151,111,75));
    if(speaker)drawText(speaker,12,190,.42f,dunCol(239,191,103));
    if(one)indexCenter(one,4,392,204,.48f,dunCol(239,235,221));
    if(two)indexCenter(two,4,392,219,.48f,dunCol(239,235,221));
}
static void dunHall(float offset,bool ritual){
    dunRect(0,0,.10f,400,240,dunCol(45,37,54));
    // Broad stone blocks and columns slide with the camera. The actors remain
    // above the floor and below the letterbox/dialogue.
    for(int r=0;r<6;r++)for(int c=0;c<17;c++){
        float x=c*40-offset+(r%2)*20,y=r*28+10;
        if(x<-40||x>400)continue;
        u32 col=r<3?dunCol(56+(c+r)%3*5,48+(c+r)%3*4,67+(c+r)%3*4):dunCol(72+(c+r)%3*5,63+(c+r)%3*4,82+(c+r)%3*4);
        dunRect(x,y,.11f,39,27,col);
    }
    for(int i=0;i<5;i++){
        float x=35+i*135-offset;
        if(x<-22||x>400)continue;
        dunRect(x,12,.14f,18,114,dunCol(84,74,99));dunRect(x+2,12,.15f,3,114,dunCol(118,107,134));
        dunRect(x-5,119,.16f,28,8,dunCol(52,44,67));dunRect(x-5,14,.16f,28,6,dunCol(126,107,122));
        dunRect(x+6,58,.17f,5,9,dunCol(223,145,76));dunRect(x+7,56,.18f,3,6,dunCol(255,205,113));
    }
    if(!ritual){dunRect(105-offset,137,.16f,430,36,dunCol(89,40,94));dunRect(105-offset,136,.17f,430,2,dunCol(174,125,77));dunRect(105-offset,173,.17f,430,2,dunCol(174,125,77));}
    else{
        for(int k=0;k<8;k++){float a=k*PI_F/4,b=(k+1)*PI_F/4;u32 col=dunCol(146,91,183);
            C2D_DrawLine(200+cosf(a)*56,145+sinf(a)*29,col,200+cosf(b)*56,145+sinf(b)*29,col,2,.17f);}
        dunCage(306,73,55,82,.25f);
    }
}
static void dunIntroTop(void){
    float t=g.dungeon.time;
    if(g.state==ST_DUNGEON_CHOICE||t>=24.f){
        dunHall(0,true);
        float jx=61+clampf((t-24.f)/3.f,0,1)*39;
        if(g.state==ST_DUNGEON_CHOICE)jx=100;
        if(artReady)artGradeDraw(0,ART_PLAYER0_0,jx-27,97,.4f,54,54,NULL);
        else dunPerson(jx,151,60,.4f,4,false);
        dunPerson(200,145,66,.40f,1,false);dunPerson(333,146,57,.42f,4,false);
        dunCaption("JAMES",g.state==ST_DUNGEON_CHOICE?"Scott is in danger.":"Josh is preparing a forbidden ritual.",g.state==ST_DUNGEON_CHOICE?"Will you rescue him before facing Josh?":"The prophet stands in your way.");
        return;
    }
    float pan=clampf((t-7.5f)/3.f,0,1);pan=pan*pan*(3-2*pan);
    float offset=pan*170;
    if(t>=13.25f&&t<20.0f)offset=170-100*clampf((t-13.25f)/1.2f,0,1);
    if(t>=20)offset=70+100*clampf((t-20)/1.4f,0,1);
    dunHall(offset,false);
    float walk=clampf(t/3.f,0,1)*48;
    if(t<12.1f){
        float zx=136+walk-offset;
        if(t<3.5f){if(spriteExtraReady){dunPerson(zx-40,147,58,.4f,2,false);dunPerson(zx+75,147,58,.4f,2,false);}
            else if(catArtReady){catGradeDraw(0,13,zx-65,93,.40f,53,NULL);catGradeDraw(0,13,zx+49,93,.40f,53,NULL);}
            else {dunPerson(zx-40,147,58,.4f,2,false);dunPerson(zx+75,147,58,.4f,2,false);}}
        else{dunPerson(zx-40,147,56,.4f,2,true);dunPerson(zx+75,147,56,.4f,2,true);}
    }
    float prophetX=177+walk-offset;
    dunPerson(prophetX,154,70,.43f,t<4.8f?0:1,t>=6.f&&t<14.f);
    float throneX=440-offset,cageX=530-offset;
    float depart=clampf((t-21.5f)/2.2f,0,1);
    dunThrone(throneX-35,64,104,89,.24f);
    if(t>=20.5f){
        C2D_DrawCircleSolid(560-offset,89,.20f,45,dunCol(81,40,118));
        C2D_DrawCircleSolid(560-offset,89,.21f,36,dunCol(142,70,185));
        C2D_DrawCircleSolid(560-offset,89,.22f,27,dunCol(38,20,65));
    }
    if(t<23.6f){
        float dx=throneX+depart*111,dy=67-depart*12;
        if(divineArtReady)divineDraw(1,dx-19,dy,.40f,75,NULL);
        else dunPerson(dx+17,135-depart*12,68,.40f,1,false);
        if(t>=10.3f&&t<12.0f){drawText("!",dx+47,59,.8f,dunCol(255,216,108));}
        float partnerMove=clampf((t-13.0f)/1.3f,0,1);
        float px=throneX+28+(cageX-throneX-4)*partnerMove+depart*20;
        float py=119+partnerMove*25-depart*26;
        dunPerson(px,py,49,.43f,3,false);
        dunCage(cageX-3+depart*20,84-depart*26,50,64,.46f);
    }
    // The two deaths are implied by the cutaway and Drake's line, never shown.
    if(t>=12.0f&&t<13.0f){
        dunRect(0,0,.77f,400,185,dunCol(12,9,20));
        dunCaption("DRAKE","No witnesses.",NULL);return;
    }
    if(t<4.8f)dunCaption(NULL,"The prophet approaches the throne.",NULL);
    else if(t<7.5f)dunCaption(NULL,"Josh lowers his hood and kneels.",NULL);
    else if(t<12.f)dunCaption(NULL,"Drake looks startled.",NULL);
    else if(t<14.5f)dunCaption(NULL,"The witnesses are gone.","His partner pretends to be a prisoner.");
    else if(t<17.f)dunCaption("JOSH","My lord, Drake. A warning, James has made","it into the dungeon");
    else if(t<20.f)dunCaption("JOSH","and will be arriving shortly.",NULL);
    else dunCaption(NULL,"Drake vanishes through a hidden portal.","Josh remains behind.");
}
static void dunShiftTop(void){
    float t=g.dungeon.time;
    // The ritual happens entirely off screen. The transformation is a magical
    // silhouette and a brief aura, not an injury animation.
    dunRect(0,0,.10f,400,240,dunCol(19,12,32));
    if(t>=.8f){
        for(int i=0;i<8;i++){
            float a=i*PI_F/4+t*.6f;float r=45+11*sinf(t*5+i);
            C2D_DrawCircleSolid(200+cosf(a)*r,95+sinf(a)*r,.25f,5,dunCol(170,89,228));
        }
        C2D_DrawCircleSolid(200,105,.20f,57,dunCol(55,25,85));
        dunPerson(200,155,108,.4f,5,false);
    }
    dunCaption("JOSH",t<.8f?"The chamber falls into darkness.":"A forbidden power awakens.",t<.8f?"Scott could not be saved.":"PHASE TWO - ASCENDED PROPHET");
}
static void dunSceneBottom(void){
    terminalBg();
    u32 gold=dunCol(245,194,104),white=dunCol(226,226,214),muted=dunCol(162,168,176);
    hudPanel(5,5,310,47,false);indexCenter("THE DUNGEON",5,310,14,.78f,gold);
    if(g.state==ST_DUNGEON_CHOICE){
        indexCenter("RESCUE SCOTT?",5,310,66,.75f,white);
        hudPanel(8,98,144,64,g.dungeon.yes);hudPanel(168,98,144,64,!g.dungeon.yes);
        indexCenter("YES",8,144,109,.82f,gold);indexCenter("SAVE SCOTT",8,144,138,.42f,white);
        indexCenter("NO",168,144,109,.82f,gold);indexCenter("FACE JOSH",168,144,138,.42f,white);
        indexCenter("The choice cannot be undone.",5,310,176,.44f,muted);
        indexCenter("D-PAD / A  OR  TAP A CHOICE",5,310,208,.44f,gold);
    }else{
        indexCenter(g.state==ST_DUNGEON_SHIFT?"THE FORBIDDEN RITUAL":"BENEATH HOLLOW CATHEDRAL",5,310,92,.53f,white);
        float max=g.state==ST_DUNGEON_SHIFT?DUNGEON_SHIFT_SECONDS:DUNGEON_INTRO_SECONDS;
        dunRect(30,135,.5f,260,5,dunCol(70,60,81));dunRect(30,135,.51f,260*clampf(g.dungeon.time/max,0,1),5,gold);
        if(g.state==ST_DUNGEON_INTRO)indexCenter("A / START: SKIP TO RESCUE CHOICE",5,310,200,.43f,muted);
    }
}
