/* Top-down cinematic: game tiles, character sprites and an original brass-
 * framed field-terminal dialogue panel. The scene uses no injury artwork. */
static float dunEase(float value){
    float v=clampf(value,0,1);return v*v*(3-2*v);
}
static void dunActor(float x,float y,float size,int id,bool kneel){
    C2D_DrawCircleSolid(x,y-3,.32f,size*.23f,dunCol(45,34,56));
    dunPerson(x,y+size*.10f,size,.40f,id,kneel);
}
static void dunFallen(float x,float y,float onset,float t){
    float f=dunEase((t-onset)/.30f);
    if(f<.5f){dunActor(x,y,40-12*f,2,true);return;}
    if(spriteExtraReady)spriteCastDraw(8,x-22,y-22,.36f,44);
    else dunRect(x-13,y-4,.36f,26,8,dunCol(93,56,123));
}
static void dunDialogue(int avatar,const char *speaker,const char *one,const char *two,float elapsed){
    // The relief frame, speaker plate and left portrait slot are our own
    // design, using the same brass/steel tones as the field terminal.
    dunRect(5,176,.72f,390,60,dunCol(15,13,22));
    dunRect(6,177,.73f,388,58,dunCol(141,105,69));
    dunRect(8,179,.74f,384,54,dunCol(28,23,39));
    dunRect(10,181,.75f,380,50,dunCol(35,29,47));
    dunRect(10,181,.76f,42,50,dunCol(19,18,30));
    dunRect(51,181,.77f,1,50,dunCol(124,88,68));
    for(int n=0;n<2;n++){
        float x=n?386:10;
        dunRect(x,179,.78f,4,2,dunCol(239,184,97));
        dunRect(x,231,.78f,4,2,dunCol(239,184,97));
    }
    if(avatar==9&&divineArtReady)divineDraw(1,12,185,.79f,39,NULL);
    else if(avatar==10&&artReady)artGradeDraw(0,ART_PLAYER0_0,12,185,.79f,38,38,NULL);
    else if(avatar>=0&&avatar<8&&spriteExtraReady)spriteCastDraw(avatar,12,185,.79f,39);
    else{
        dunRect(25,194,.79f,12,21,dunCol(107,72,125));
        dunRect(28,197,.791f,6,15,dunCol(201,157,81));
    }
    drawText(speaker,59,184,.42f,dunCol(240,188,99));
    dunRect(58,195,.77f,326,1,dunCol(92,69,84));
    // At 30 letters/sec both lines remain readable before the next beat.
    int reveal=(int)(clampf(elapsed,0,10)*30.f),remain=reveal;
    char a[96]={0},b[96]={0};
    int n=one?(int)strlen(one):0,m=two?(int)strlen(two):0;
    int l=remain<n?remain:n;if(l>95)l=95;if(l>0)memcpy(a,one,l);
    remain=remain>n?remain-n:0;l=remain<m?remain:m;if(l>95)l=95;if(l>0)memcpy(b,two,l);
    drawText(a,59,201,.48f,dunCol(237,231,219));
    drawText(b,59,214,.48f,dunCol(237,231,219));
    if(reveal>=n+m){dunRect(378,221,.79f,6,2,dunCol(213,162,87));dunRect(380,223,.79f,2,2,dunCol(213,162,87));}
}
static void dunSceneTile(int id,float x,float y){
    if(y< -20||y>=176)return;
    if(catArtReady)catGradeDraw(0,id,x,y,.12f,20,NULL);
    else dunRect(x,y,.12f,20,20,id==3?dunCol(72,63,84):dunCol(99,89,109));
}
static void dunRoom(float cam,bool ritual,bool occupied){
    dunRect(0,0,.10f,400,240,dunCol(36,29,47));
    /* North-facing room, overhead 20-pixel grid, centered ceremonial aisle.
     * The same remastered Cathedral tiles are used in playable rooms. */
    for(int r=0;r<12;r++)for(int c=0;c<20;c++){
        int id=(r==0||c==0||c==19||r==11)?3:((r==1&&(c==3||c==16))?4:0);
        if((c==4||c==15)&&(r==4||r==8)&&!(c==4&&r==4))id=5;
        if((c==5||c==14)&&(r==2||r==6||r==10))id=9;
        dunSceneTile(id,c*20,r*20-cam);
    }
    float y=20-cam;
    dunRect(156,y,.14f,88,200,dunCol(53,28,73));
    dunRect(160,y,.15f,80,200,dunCol(79,40,100));
    dunRect(160,y,.16f,2,200,dunCol(161,113,87));
    dunRect(238,y,.16f,2,200,dunCol(161,113,87));
    for(int r=0;r<10;r++){
        float py=30+r*20-cam;u32 ink=dunCol(137,85,123);
        C2D_DrawLine(189,py,ink,200,py-6,ink,1,.17f);
        C2D_DrawLine(200,py-6,ink,211,py,ink,1,.17f);
        C2D_DrawLine(211,py,ink,200,py+6,ink,1,.17f);
        C2D_DrawLine(200,py+6,ink,189,py,ink,1,.17f);
    }
    if(!ritual){
        dunRect(151,22-cam,.18f,98,43,dunCol(49,35,59));
        dunRect(157,25-cam,.19f,86,34,dunCol(127,96,75));
        dunRect(154,60-cam,.20f,92,4,dunCol(78,62,83));
        dunRect(159,65-cam,.21f,82,3,dunCol(153,118,90));
        dunThrone(179,27-cam,42,35,.23f);
    }else{
        for(int k=0;k<8;k++){
            float a=k*PI_F/4,b=(k+1)*PI_F/4;u32 col=dunCol(170,105,208);
            C2D_DrawLine(200+cosf(a)*42,100+sinf(a)*32,col,200+cosf(b)*42,100+sinf(b)*32,col,2,.24f);
        }
    }
    // Scott and his altar are present throughout both introduction views.
    // Apply the camera offset in the throne room just like other furniture.
    dunAltar(20,81-cam,66,40,.28f,occupied);
}
static void dunIntroTop(void){
    float t=g.dungeon.time;bool choice=g.state==ST_DUNGEON_CHOICE;
    if(choice||t>=DUN_RITUAL){
        float local=choice?7.f:t-DUN_RITUAL;
        dunRoom(0,true,true);
        float jy=160-30*dunEase(local/2.5f);
        int walk=local<2.5f?(int)(local*7)%3:0;
        if(artReady)artGradeDraw(0,ART_PLAYER0_0+6+walk,182,jy-30,.40f,36,36,NULL);
        else dunActor(200,jy,38,4,false);
        dunActor(200,88,47,1,false);
        if(choice)dunDialogue(10,"JAMES","Scott is in danger.","Will you rescue him before facing Josh?",10);
        else if(local<3.4f)dunDialogue(-1,"DUNGEON","James enters the ritual chamber.","Scott is bound to the ritual altar.",local);
        else dunDialogue(10,"JAMES","Scott is still alive.","I have to make a choice.",local-3.4f);
        return;
    }
    float pan=1-dunEase((t-6.3f)/3.1f),cam=45*pan;
    dunRoom(cam,false,true);
    float walk=dunEase(t/3.6f),py=185-66*walk;
    float zY=py+29-cam;
    if(t<DUN_SHOT_ONE)dunActor(154,zY,40,2,t>=3.6f);
    else dunFallen(154,zY,DUN_SHOT_ONE,t);
    if(t<DUN_SHOT_TWO)dunActor(246,zY,40,2,t>=3.6f);
    else dunFallen(246,zY,DUN_SHOT_TWO,t);
    dunActor(200,py-cam,47,t<4.8f?0:1,t>=6.0f&&t<17.4f);
    float leave=dunEase((t-23.3f)/3.0f);
    float dx=200+143*leave,dy=53-cam-23*leave;
    if(t>=DUN_PORTAL){
        C2D_DrawCircleSolid(344,29-cam,.19f,24,dunCol(81,40,118));
        C2D_DrawCircleSolid(344,29-cam,.20f,19,dunCol(154,82,197));
        C2D_DrawCircleSolid(344,29-cam,.21f,13,dunCol(40,23,63));
    }
    float cageX=304+14*leave,cageY=78-cam-43*leave;
    if(t<26.3f){
        if(divineArtReady)divineDraw(1,dx-25,dy-42,.40f,50,NULL);
        else dunActor(dx,dy,42,1,false);
        /* The partner walks away before the brief, stylized firing cue. */
        float step=dunEase((t-10.5f)/1.45f),join=dunEase((t-15.25f)/1.9f);
        float px=210+53*step+41*join+14*leave,partnerY=51+28*step-cam-43*leave;
        dunActor(px,partnerY,36,3,false);
        dunCage(cageX-16,cageY-34,34,39,.47f);
        if(t>=9.8f&&t<11.f)drawText("!",217,19-cam,.70f,dunCol(245,209,119));
        if(t>=12.2f&&t<15.25f){
            // Tiny stylized prop and one brief amber flash for each shot.
            dunRect(dx+13,dy-12,.43f,8,4,dunCol(28,27,38));
            dunRect(dx+14,dy-12,.431f,6,1,dunCol(148,145,158));
            dunRect(dx+15,dy-8,.431f,3,5,dunCol(89,90,105));
            if((t>=DUN_SHOT_ONE&&t<DUN_SHOT_ONE+.10f)||(t>=DUN_SHOT_TWO&&t<DUN_SHOT_TWO+.10f)){
                C2D_DrawCircleSolid(dx+21,dy-7,.45f,7,dunCol(255,181,79));
                C2D_DrawCircleSolid(dx+21,dy-7,.46f,3,dunCol(255,241,188));
            }
        }
    }
    if(t<3.6f)dunDialogue(-1,"DUNGEON","The prophet approaches the throne.","Two zealots follow behind him.",t);
    else if(t<6.3f)dunDialogue(0,"DUNGEON","The zealots kneel.","Josh lowers his hood.",t-3.6f);
    else if(t<9.8f)dunDialogue(1,"JOSH","My lord.",NULL,t-6.3f);
    else if(t<12.2f)dunDialogue(9,"DRAKE","!",NULL,t-9.8f);
    else if(t<15.25f)dunDialogue(9,"DRAKE","No witnesses.",NULL,t-12.2f);
    else if(t<17.4f)dunDialogue(-1,"DUNGEON","His partner pretends to be a prisoner.",NULL,t-15.25f);
    else if(t<20.f)dunDialogue(1,"JOSH","My lord, Drake. A warning,","James has made it into the dungeon",t-17.4f);
    else if(t<22.1f)dunDialogue(1,"JOSH","and will be arriving shortly.",NULL,t-20.f);
    else dunDialogue(-1,"DUNGEON","Drake leaves through a hidden portal.","Josh remains behind.",t-22.1f);
}
static void dunJames(float x,float y){
    if(artReady)artGradeDraw(0,ART_PLAYER0_0+6,x-18,y-30,.40f,36,36,NULL);
    else dunActor(x,y,38,4,false);
}
static void dunMidTop(void){
    float t=g.dungeon.time;
    dunRoom(0,true,!g.dungeon.rescued);
    dunActor(200,89,47,1,t<1.25f);dunJames(200,158);
    if(t>=1.85f){
        float k=dunEase((t-2.65f)/.7f);
        dunRelicSymbol(210-10*k,84+44*k-12*sinf(k*PI_F),.51f,1.15f);
        if(k>=.98f)C2D_DrawCircleSolid(200,128,.50f,9,C2D_Color32(175,92,230,45));
    }
    if(t<2.2f)dunDialogue(1,"JOSH","A relic of the faithful...",NULL,t);
    else if(t<4.3f)dunDialogue(1,"JOSH","Its power is gone!","How can this be?",t-2.2f);
    else dunDialogue(10,"JAMES","He dropped a cult relic.","I should pick it up.",t-4.3f);
}
static void dunShiftTop(void){
    float t=g.dungeon.time;bool revealed=t>=DUNGEON_RITUAL_REVEAL;
    dunRoom(0,true,!revealed);dunJames(200,158);
    if(!revealed){
        float k=dunEase(t/2.4f),x=200-113*k,y=94+16*k;
        dunActor(x,y,47,1,false);
        if(t>=2.4f){
            u32 eye=dunCol(241,205,255);
            C2D_DrawCircleSolid(x-4,y-30,.57f,2,eye);C2D_DrawCircleSolid(x+4,y-30,.57f,2,eye);
            for(int i=0;i<8;i++){
                float a=i*PI_F/4+t*.9f;
                C2D_DrawCircleSolid(53+cosf(a)*34,102+sinf(a)*20,.53f,2,dunCol(190,118,242));
            }
        }
    }else{
        for(int i=0;i<8;i++){
            float a=i*PI_F/4+t*.6f,r=39+6*sinf(t*5+i);
            C2D_DrawCircleSolid(200+cosf(a)*r,96+sinf(a)*r,.35f,4,dunCol(170,89,228));
        }
        C2D_DrawCircleSolid(200,96,.28f,37,dunCol(55,25,85));
        dunActor(200,110,85,5,false);
    }
    if(t<2.4f)dunDialogue(1,"JOSH","The ritual is not yet complete.",NULL,t);
    else if(t<5.1f)dunDialogue(1,"JOSH","Give thy soul unto me.",NULL,t-2.4f);
    else if(t>=6.2f)dunDialogue(5,"JOSH","A forbidden power awakens.","PHASE TWO - ASCENDED PROPHET",t-6.2f);
    // The ritual itself is implied by a brief, dark violet transition.
    if(t>=5.1f&&t<6.2f){
        float opacity=t<5.5f?dunEase((t-5.1f)/.4f):1-dunEase((t-5.5f)/.7f);
        dunRect(0,0,.90f,400,240,C2D_Color32(24,11,38,(int)(255*opacity)));
    }
}
/* Afterglow of the discharged curse: crystalline particles and luminous
 * magical energy, deliberately distinct from biological material. Bounded,
 * deterministic geometry with no allocations or gameplay consequences. */
static void dunCurseAfterglow(float t){
    static const float wells[][3]={{116,83,9},{145,128,12},{174,57,8},
        {201,101,17},{244,134,10},{269,66,11},{285,110,7},{99,145,6}};
    float life=dunEase((t-DUNGEON_END_REVEAL)/.5f);
    for(unsigned i=0;i<sizeof wells/sizeof wells[0];i++){
        float x=wells[i][0],y=wells[i][1],r=wells[i][2]*life;
        if(r<.5f)continue;
        C2D_DrawCircleSolid(x,y,.25f,r,C2D_Color32(156,54,113,94));
        C2D_DrawCircleSolid(x+r*.35f,y-2,.251f,r*.7f,C2D_Color32(216,63,103,115));
        C2D_DrawCircleSolid(x,y,.252f,r*.45f,C2D_Color32(251,116,125,155));
        u32 rim=C2D_Color32(255,188,141,(int)(150*life));
        for(int a=0;a<4;a++){
            float a1=a*PI_F/2,a2=(a+1)*PI_F/2;
            C2D_DrawLine(x+cosf(a1)*r,y+sinf(a1)*r*.63f,rim,
                x+cosf(a2)*r,y+sinf(a2)*r*.63f,rim,1,.254f);
        }
        // An angular gold/violet crystal shard hovers above each energy well.
        float cy=y-5-2*sinf(t*3+i);
        u32 gold=dunCol(243,184,101),purple=dunCol(195,95,237);
        C2D_DrawLine(x,cy-4,gold,x+3,cy,gold,2,.29f);
        C2D_DrawLine(x+3,cy,gold,x,cy+3,purple,2,.29f);
        C2D_DrawLine(x,cy+3,purple,x-3,cy,purple,2,.29f);
        C2D_DrawLine(x-3,cy,purple,x,cy-4,gold,2,.29f);
    }
    for(int i=0;i<20;i++){
        float a=i*2.399963f,r=32+(i%5)*13;
        float x=200+cosf(a)*r,y=101+sinf(a)*r*.62f;
        float alpha=life*(.55f+.45f*sinf(t*4+i));
        dunRect(x,y,.30f,2,2,C2D_Color32(255,145,180,(int)(220*alpha)));
    }
}
static void dunEndTop(void){
    float t=g.dungeon.time;
    dunRoom(0,true,false);
    if(t>=DUNGEON_END_REVEAL){
        dunCurseAfterglow(t);
        if(combatEffectsEnabled)for(int i=0;i<8;i++){
            float a=i*2.399963f,r=9+(i%4)*5,x=200+cosf(a)*r,y=101+sinf(a)*r;
            dunRect(x-4,y-2,.256f,8,4,C2D_Color32(154,48,64,155));
            dunRect(x+2,y-3,.27f,3,3,C2D_Color32(202,141,226,220));
        }
    }
    float approach=dunEase((t-19.8f)/1.4f),retreat=dunEase((t-DUNGEON_END_CHARGE)/1.15f);
    dunJames(200,158-12*approach+12*retreat);
    if(t<DUNGEON_END_BOOM){
        if(g.dungeon.endAscended&&t<.65f)dunActor(200,98,54-7*dunEase(t/.65f),5,false);
        else dunActor(200,98,47,1,true);
    }
    if(t<3.f)dunDialogue(1,"JOSH","Please... spare me.",NULL,t);
    else if(t<6.f)dunDialogue(1,"JOSH","I know where Drake is hiding.",NULL,t-3.f);
    else if(t<9.f)dunDialogue(10,"JAMES","I will listen. Tell me where he is.",NULL,t-6.f);
    else if(t<12.6f)dunDialogue(1,"JOSH","He's hiding in a big city","just north of here.",t-9.f);
    else if(t<16.6f)dunDialogue(1,"JOSH","The cult gathered there in secret.","Our records are hidden in the city.",t-12.6f);
    else if(t<19.8f)dunDialogue(1,"JOSH","Drake considers it sacred ground.","His sanctuary lies somewhere within.",t-16.6f);
    else if(t<DUNGEON_END_DARK)dunDialogue(10,"JAMES","Then that's where I'm headed.",NULL,t-19.8f);
    else if(t>=24.4f)dunDialogue(-1,"DUNGEON","The curse has been discharged.","Drake's trail leads north.",t-24.4f);
    if(t>=DUNGEON_END_CHARGE&&t<DUNGEON_END_BOOM){
        float k=dunEase((t-DUNGEON_END_CHARGE)/1.0f);
        float x=200,y=128-20*k;
        C2D_DrawCircleSolid(x,y,.51f,7+17*k,C2D_Color32(219,63,145,78));
        C2D_DrawCircleSolid(x,y,.52f,4+5*k,C2D_Color32(255,135,163,155));
        dunRelicSymbol(x,y,.53f,1.25f);
    }
    // James closes his eyes. The muted boom plays only once, during full
    // blackout; the room then reappears with the curse's magical residue.
    if(t>=DUNGEON_END_DARK&&t<24.4f){
        float opacity=t<23.f?dunEase((t-DUNGEON_END_DARK)/.5f):
            t<DUNGEON_END_REVEAL?1:1-dunEase((t-DUNGEON_END_REVEAL)/.4f);
        dunRect(0,0,.90f,400,240,C2D_Color32(0,0,0,(int)(255*opacity)));
    }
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
        indexCenter(g.state==ST_DUNGEON_SHIFT?"THE FORBIDDEN RITUAL":g.state==ST_DUNGEON_MID?"THE CURSED RELIC":g.state==ST_DUNGEON_END?"THE PROPHET'S LAST WORDS":"BENEATH HOLLOW CATHEDRAL",5,310,92,.53f,white);
        float max=g.state==ST_DUNGEON_SHIFT?DUNGEON_SHIFT_SECONDS:g.state==ST_DUNGEON_MID?DUNGEON_MID_SECONDS:g.state==ST_DUNGEON_END?DUNGEON_END_SECONDS:DUNGEON_INTRO_SECONDS;
        dunRect(30,135,.5f,260,5,dunCol(70,60,81));dunRect(30,135,.51f,260*clampf(g.dungeon.time/max,0,1),5,gold);
        if(g.state==ST_DUNGEON_INTRO)indexCenter("A / START: SKIP TO RESCUE CHOICE",5,310,200,.43f,muted);
        else indexCenter("START: SKIP SCENE",5,310,200,.43f,muted);
    }
}
