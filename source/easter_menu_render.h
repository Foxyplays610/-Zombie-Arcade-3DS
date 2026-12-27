static void drawEggTop(void){
    bool found=eggHas(&eggs,eggSelection);const EggDef *e=&eggDefs[eggSelection];
    rusticSky();rusticPlate(14,12,372,216,true);
    rusticCenter(g.state==ST_EGG_FOUND?"SECRET DISCOVERED":"EASTER EGG ARCHIVE",14,372,23,.78f,rusticGold());
    if(found&&eggSelection==E_GARDEN){
        rusticCenter("A LETTER FROM THE UNDED",14,372,58,.63f,rusticGold());
        const char *lines[]={"DEER GARDEN HOOMAN,","PLEEZ STOP GROWING ANGRY VEGETABLES.","WE TRYED VISITING YESTERDAY BUT YOUR PLANTS","WERE VERY ROOD.","WE WILL RETURN TOMORROW FOR A FRIENDLY DINNER.","YOU ARE DINNER.","SINCERELY, THE UNDED NEIGHBORHOOD ASSOCIATION","P.S. NICE LAWN."};
        for(int i=0;i<8;i++)rusticCenter(lines[i],14,372,82+i*15,.39f,rusticCream());
    }else if(found){
        drawEggObject(eggSelection,200,77,.4f);
        rusticCenter(e->title,14,372,102,.60f,rusticCream());
        rusticCenter(e->line1,14,372,127,.43f,rusticCream());
        rusticCenter(e->line2,14,372,145,.43f,rusticCream());
        rusticCenter(e->line3,14,372,163,.43f,rusticMuted());

    }else{
        rusticCenter("?",14,372,72,1.5f,rusticMuted());
        rusticCenter("UNDISCOVERED",14,372,145,.75f,rusticCream());
        rusticCenter("EXPLORE THE WORLD TO FIND THIS SECRET",14,372,174,.43f,rusticMuted());
    }
    if(eggSelection<7&&eggOrbs(&eggs))rusticCenter("SAIYGEN SKILL PATH UNLOCKED!",14,372,200,.53f,rusticGold());
    else if(eggsError)rusticCenter("SAVE ERROR - TRY AGAIN",14,372,205,.48f,rusticGold());
}
static void drawEggBottom(void){
    rusticWood(320,240);
    if(g.state==ST_EGG_FOUND){rusticCenter("SECRET RECORDED",0,320,35,.85f,rusticGold());rusticCenter("RETURN TO SURVIVAL",0,320,111,.6f,rusticCream());contextBackButton("A / B: CONTINUE");return;}
    char b[80];snprintf(b,sizeof b,"EASTER EGGS   %d/%d",eggCount(&eggs),E_COUNT);
    rusticCenter(b,0,320,9,.67f,rusticGold());
    int orbs=0;for(int i=0;i<7;i++){orbs+=eggHas(&eggs,i);if(eggHas(&eggs,i))eggOrb(29+i*21,32,.4f,i);else C2D_DrawCircleSolid(29+i*21,32,.4f,5,rusticMuted());}
    snprintf(b,sizeof b,"AMBER ECHOES %d/7",orbs);drawText(b,184,27,.35f,rusticCream());
    int start=eggSelection/5*5;
    for(int i=0;i<5&&start+i<E_COUNT;i++){
        int id=start+i,y=45+i*26;rusticPlate(6,y,308,24,id==eggSelection);
        drawText(eggHas(&eggs,id)?eggDefs[id].title:"UNDISCOVERED",16,y+7,.43f,eggHas(&eggs,id)?rusticCream():rusticMuted());
        snprintf(b,sizeof b,"%02d",id+1);drawText(b,287,y+8,.35f,rusticGold());
    }
    if(eggSelection==E_HERO&&eggHas(&eggs,E_HERO))rusticCenter(eggs.skin?"A / TAP: ORIGINAL SKIN":"A / TAP: HERO SKIN",0,320,181,.43f,rusticGold());
    else{snprintf(b,sizeof b,"LEFT/RIGHT: PAGE %d/%d",start/5+1,(E_COUNT+4)/5);rusticCenter(b,0,320,181,.39f,rusticMuted());}
    contextBackButton("B: BACK");
}
static void drawSaiygenGauge(void){
    char b[40];u32 gold=eggColor(244,194,83);
    hudPanel(9,127,84,23,g.saiygen.gauge>=100||g.saiygen.stage);
    if(g.saiygen.stage)snprintf(b,sizeof b,"FORM %u: %ds",g.saiygen.stage,(int)ceilf(g.saiygen.remaining));
    else if(g.saiygen.gauge>=100)snprintf(b,sizeof b,"TAP: FORM %u",saiygenStage(&eggs));
    else snprintf(b,sizeof b,"CHARGE %.0f%%",g.saiygen.gauge);
    drawText(b,13,131,.34f,gold);hudRect(13,142,75,4,eggColor(64,68,64));
    float ratio=g.saiygen.stage?g.saiygen.remaining/(g.saiygen.stage==1?30:g.saiygen.stage==2?25:20):g.saiygen.gauge/100;
    if(ratio>0)C2D_DrawRectSolid(13,142,.25f,75*ratio,4,gold);
}
