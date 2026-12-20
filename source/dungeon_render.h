/* A pre-baked 64px cast sheet replaces the old rectangle characters;
 * the original geometry remains a texture-failure fallback. */
static u32 dunCol(int r,int g,int b){return C2D_Color32(r,g,b,255);}
static void dunRect(float x,float y,float z,float w,float h,u32 c){C2D_DrawRectSolid(x,y,z,w,h,c);}
static void dunPixel(float x,float y,float scale,float depth,int xx,int yy,int w,int h,u32 c){
    dunRect(x+xx*scale,y+yy*scale,depth,w*scale,h*scale,c);
}
static void dunPerson(float cx,float feet,float size,float z,int actor,bool kneel){
    if(spriteExtraReady){
        int id=kneel?(actor==2?7:6):actor;
        spriteCastDraw(id,cx-size*.5f,feet-size,z,size);return;
    }
    // 16x24 pixel characters. Josh is an adult prophet; Scott is an adult
    // civilian; Drake's partner has an original, modest costume.
    float s=size/24.f,x=cx-8*s,y=feet-24*s+(kneel?5*s:0);
    u32 ink=dunCol(31,25,42),white=dunCol(233,228,215),gray=dunCol(151,151,157);
    u32 purple=dunCol(111,57,153),gold=dunCol(230,183,83),skin=dunCol(223,180,153);
    u32 hair=dunCol(103,65,45),black=dunCol(42,37,51);
    bool hood=actor==0||actor==2,shift=actor==5,partner=actor==3,scott=actor==4;
    if(partner){hair=dunCol(215,111,163);skin=dunCol(239,197,171);}
    if(scott){white=dunCol(112,123,105);purple=dunCol(79,88,80);gold=dunCol(142,126,105);}
    if(actor==2){white=dunCol(102,64,137);gray=dunCol(65,40,90);purple=dunCol(155,71,99);}
    if(shift){white=dunCol(69,35,105);gray=dunCol(43,21,68);purple=dunCol(177,82,235);gold=dunCol(251,202,108);}
    #define D(x0,y0,w,h,c) dunPixel(x,y,s,z,x0,y0,w,h,c)
    if(shift){
        D(0,0,4,3,purple);D(12,0,4,3,purple);D(1,3,4,4,ink);D(11,3,4,4,ink);
        D(0,8,3,10,purple);D(13,8,3,10,purple);
    }
    D(4,2,8,9,ink);D(3,9,10,12,ink);D(1,11,3,8,ink);D(12,11,3,8,ink);
    D(4,10,8,10,white);D(2,12,2,5,gray);D(12,12,2,5,gray);
    D(4,16,2,4,gray);D(10,10,1,10,gray);
    if(!scott&&!partner){D(5,10,2,10,purple);D(9,10,2,10,purple);D(7,11,2,8,gold);D(4,19,8,1,gold);}
    else if(partner){D(4,10,8,10,black);D(6,12,4,6,white);D(5,18,6,2,white);D(4,10,8,1,white);}
    else{D(4,10,8,7,white);D(6,11,4,6,gray);D(4,18,8,2,black);}
    if(hood){
        D(5,1,6,2,gray);D(4,3,8,7,white);D(6,4,4,5,ink);D(6,5,4,1,gray);
        if(actor==2){D(6,5,4,1,gold);D(7,7,2,1,dunCol(164,80,102));}
    }else if(shift){
        D(5,2,6,8,ink);D(5,5,2,1,gold);D(9,5,2,1,gold);D(7,8,2,1,purple);
        D(5,1,6,1,gold);
    }else{
        D(5,3,6,7,skin);D(4,2,8,3,hair);D(5,1,2,2,hair);D(8,1,3,2,hair);
        if(partner){D(4,4,1,7,hair);D(11,4,1,7,hair);D(5,1,6,1,white);}
        if(scott){D(5,7,6,3,hair);D(6,5,1,1,ink);D(9,5,1,1,ink);}
        else if(!partner){D(5,5,3,2,ink);D(9,5,2,2,ink);D(6,5,1,1,white);D(9,5,1,1,white);D(8,6,1,1,ink);}
        else{D(6,5,1,1,ink);D(9,5,1,1,ink);}
    }
    if(kneel){D(4,19,4,2,gray);D(8,18,4,2,white);D(10,20,4,1,ink);}
    else{D(4,20,3,3,ink);D(9,20,3,3,ink);}
    #undef D
}
static void dunStairs(float x,float y,float z,bool opened){
    dunRect(x,y,z,20,20,opened?dunCol(36,24,45):dunCol(71,63,84));
    for(int i=0;i<4;i++){
        dunRect(x,y+i*5,z+.001f,20,2,dunCol(106-i*8,93-i*7,118-i*9));
        dunRect(x,y+i*5+3,z+.002f,20,2,dunCol(48,41,61));
    }
}
static void dunThrone(float x,float y,float w,float h,float z){
    u32 brass=dunCol(193,151,80),dark=dunCol(75,49,65),purple=dunCol(101,43,105);
    dunRect(x,y,z,w,h,dark);dunRect(x+w*.12f,y,z+.001f,w*.76f,h*.73f,brass);
    dunRect(x+w*.19f,y+h*.07f,z+.002f,w*.62f,h*.65f,purple);
    dunRect(x+w*.06f,y+h*.58f,z+.003f,w*.88f,h*.28f,brass);
    dunRect(x+w*.19f,y+h*.65f,z+.004f,w*.62f,h*.15f,dunCol(152,65,131));
    dunRect(x+w*.11f,y+h*.85f,z+.005f,w*.15f,h*.15f,brass);dunRect(x+w*.74f,y+h*.85f,z+.005f,w*.15f,h*.15f,brass);
}
static void dunCage(float x,float y,float w,float h,float z){
    u32 iron=dunCol(155,147,166),shadow=dunCol(46,39,57);
    dunRect(x,y,z,w,4,shadow);dunRect(x,y+h-3,z,w,3,shadow);
    for(int i=0;i<=5;i++){dunRect(x+(w-2)*i/5.f,y,z+.001f,2,h,iron);}
    dunRect(x,y+h-5,z+.002f,w,2,iron);
}
/* Reused by the playable room and cinematic. The whole slab occupies the
 * exact marked collision footprint; Scott is visible only while still captive. */
static void dunAltar(float x,float y,float w,float h,float z,bool occupied){
    dunRect(x,y,z,w,h,dunCol(45,36,51));
    dunRect(x+1,y+1,z+.001f,w-2,h-5,dunCol(126,117,133));
    dunRect(x+3,y+3,z+.002f,w-6,h-8,dunCol(91,82,103));
    dunRect(x+3,y+3,z+.003f,w-6,2,dunCol(172,149,129));
    dunRect(x+3,y+h-8,z+.003f,w-6,2,dunCol(57,47,70));
    dunRect(x+5,y+8,z+.004f,w-10,h-17,dunCol(63,40,81));
    dunRect(x+5,y+8,z+.005f,w-10,1,dunCol(159,113,80));
    dunRect(x+5,y+h-10,z+.005f,w-10,1,dunCol(159,113,80));
    if(occupied){
        float size=fminf(w-7,h*1.5f);
        if(spriteExtraReady)spriteCastDraw(9,x+(w-size)*.5f,y+(h-size)*.5f-1,z+.02f,size);
        else{
            dunRect(x+w*.25f,y+h*.36f,z+.02f,w*.55f,h*.27f,dunCol(98,119,104));
            dunRect(x+w*.15f,y+h*.37f,z+.021f,w*.13f,h*.24f,dunCol(221,177,146));
            dunRect(x+w*.46f,y+h*.34f,z+.022f,3,h*.30f,dunCol(160,132,91));
        }
    }
}
static void dunTile(int c,int r,char t){
    float x=c*20.f,y=r*20.f;
    int id=t=='#'?3:t=='W'?4:t=='a'?1:t=='D'?7:t=='N'?8:t=='P'?9:t=='F'?0:0;
    if(c>=DUNGEON_ALTAR_C&&c<DUNGEON_ALTAR_C+DUNGEON_ALTAR_COLS&&r>=DUNGEON_ALTAR_R&&r<DUNGEON_ALTAR_R+DUNGEON_ALTAR_ROWS)id=0;
    if(catArtReady)catDraw(id,x,y,.10f,20,NULL);
    else dunRect(x,y,.1f,20,20,t=='#'?dunCol(75,68,83):dunCol(48,44,60));
    if(t=='F')dunCage(x,y,20,20,.14f);
    if(t=='P'){dunRect(x+3,y+2,.15f,14,16,dunCol(85,78,100));dunRect(x+4,y+2,.16f,2,15,dunCol(139,128,145));}
    if(t=='C'&&artReady)artDraw(g.openedCrates[r][c]?ART_CRATEOPEN:ART_CRATE,x,y,.15f,20,20,NULL);
}
/* Original story-item icon, a violet crystal bound in a gold setting. */
static void dunRelicSymbol(float x,float y,float z,float scale){
    u32 gold=dunCol(226,181,99),dark=dunCol(76,37,113),violet=dunCol(185,111,238);
    dunRect(x-3*scale,y-7*scale,z,6*scale,14*scale,gold);
    dunRect(x-6*scale,y-4*scale,z+.001f,12*scale,8*scale,gold);
    dunRect(x-3*scale,y-4*scale,z+.002f,6*scale,8*scale,dark);
    dunRect(x-2*scale,y-3*scale,z+.003f,4*scale,6*scale,violet);
    dunRect(x-1*scale,y-3*scale,z+.004f,1*scale,3*scale,dunCol(248,218,255));
}
static void dunWorldProps(void){
    if(onScreen(560,93,90))dunThrone(523,60,75,60,.24f);
    if(onScreen(550,350,45)){
        u32 rune=C2D_Color32(147,84,200,110);
        for(int i=0;i<8;i++){
            float a=i*PI_F/4,b=(i+1)*PI_F/4;
            C2D_DrawLine(550+cosf(a)*40,350+sinf(a)*40,rune,550+cosf(b)*40,350+sinf(b)*40,rune,2,.18f);
        }
    }
    if(g.dungeon.relicOnFloor&&onScreen(DUNGEON_RELIC_X,DUNGEON_RELIC_Y,24)){
        C2D_DrawCircleSolid(DUNGEON_RELIC_X,DUNGEON_RELIC_Y,.25f,11,C2D_Color32(166,90,224,92));
        dunRelicSymbol(DUNGEON_RELIC_X,DUNGEON_RELIC_Y,.27f,1.05f);
    }
    if(onScreen(DUNGEON_SCOTT_X,DUNGEON_SCOTT_Y,40))
        dunAltar(DUNGEON_ALTAR_C*20.f,DUNGEON_ALTAR_R*20.f,DUNGEON_ALTAR_COLS*20.f,DUNGEON_ALTAR_ROWS*20.f,.24f,
            g.dungeon.phase==DUNGEON_FIGHT1&&!g.dungeon.rescued);
}
/* Outlines use a fixed, small segment budget on both stereo eyes. */
static void dunMagicRing(float x,float y,float r,u32 color,float width){
    for(int i=0;i<20;i++){
        float a=2*PI_F*i/20,b=2*PI_F*(i+1)/20;
        C2D_DrawLine(x+cosf(a)*r,y+sinf(a)*r,color,x+cosf(b)*r,y+sinf(b)*r,color,width,.66f);
    }
}
static void dunDrawJoshMagic(void){
    JoshAttack *a=&g.joshAttack;
    if(!g.zombies[0].active||!g.zombies[0].prophet||a->stage==JOSH_IDLE)return;
    JoshMoveDef d=joshProfile(a->move,a->ascended);
    if(!onScreen(a->x,a->y,160))return;
    float progress=1-clampf(a->remaining/a->total,0,1);
    bool charging=a->stage==JOSH_WARNING;
    u32 gold=C2D_Color32(255,214,122,charging?240:180);
    u32 violet=C2D_Color32(203,115,255,charging?230:150);
    if(d.radius){
        if(d.inner<=0)C2D_DrawCircleSolid(a->x,a->y,.64f,d.radius,C2D_Color32(157,58,223,charging?40:65));
        dunMagicRing(a->x,a->y,d.radius,gold,2.4f);
        if(d.inner>0)dunMagicRing(a->x,a->y,d.inner,gold,2.4f);
        float r=d.inner+(d.radius-d.inner)*progress;
        dunMagicRing(a->x,a->y,charging?r:d.radius,violet,1.4f);
        if(d.inner<=0){
            C2D_DrawLine(a->x-6,a->y,violet,a->x+6,a->y,violet,2,.66f);
            C2D_DrawLine(a->x,a->y-6,violet,a->x,a->y+6,violet,2,.66f);
        }
    }else if(charging){
        for(int i=0;i<d.bolts;i++){
            float angle=joshBoltAngle(a,i),vx=cosf(angle),vy=sinf(angle);
            for(int k=1;k<5;k++){
                float start=k*12.f;
                if(!lineOfSight(a->x,a->y,a->x+vx*(start+6),a->y+vy*(start+6)))break;
                C2D_DrawLine(a->x+vx*start,a->y+vy*start,violet,a->x+vx*(start+6),a->y+vy*(start+6),gold,1.5f,.66f);
            }
        }
        dunMagicRing(a->x,a->y,14+progress*5,gold,2);
    }
}
static void dunBossHud(void){
    if(currentMap!=DUNGEON_MAP||!g.zombies[0].active||!g.zombies[0].prophet)return;
    Zombie *z=&g.zombies[0];bool second=g.dungeon.phase==DUNGEON_FIGHT2;
    dunRect(58,5,.78f,284,29,C2D_Color32(27,21,39,240));
    dunRect(64,26,.79f,272,4,dunCol(66,43,77));
    dunRect(64,26,.80f,272*clampf((float)z->hp/z->maxHp,0,1),4,second?dunCol(183,79,238):dunCol(224,177,96));
    drawText(second?"JOSH - ASCENDED PROPHET":"JOSH - THE PROPHET",69,9,.52f,dunCol(242,223,166));
    JoshAttack *a=&g.joshAttack;
    if(a->stage==JOSH_WARNING){
        dunRect(83,37,.78f,234,19,C2D_Color32(27,21,39,230));
        drawText(joshMoveName(a->move),89,39,.42f,dunCol(255,213,135));
        dunRect(89,52,.80f,222*clampf(1-a->remaining/a->total,0,1),2,dunCol(220,110,255));
    }
}
