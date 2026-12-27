/* Original pixel decorations; limited to nearby objects, no new atlas or map. */
static u32 eggColor(int r,int g,int b){return C2D_Color32(r,g,b,255);}
static void eggRect(float x,float y,float w,float h,u32 c,float z){C2D_DrawRectSolid(x,y,z,w,h,c);}
static void eggOrb(float x,float y,float z,int i){
    C2D_DrawCircleSolid(x,y,z,6,eggColor(120,71,36));
    C2D_DrawCircleSolid(x,y,z+.001f,5,eggColor(240,155,49));
    eggRect(x-3,y-4,3,2,eggColor(255,226,142),z+.002f);
    /* Unequal etched bars rather than borrowed franchise symbols. */
    for(int n=0;n<=i;n++)eggRect(x-3+(n%4)*2,y-1+(n/4)*2,1,1,eggColor(131,58,37),z+.002f);
}
static void drawRiftWeapon(float x,float y,float angle,float z){
    float dx=cosf(angle),dy=sinf(angle);u32 dark=eggColor(67,46,66),shell=eggColor(155,76,103),mint=eggColor(137,240,182);
    C2D_DrawLine(x-dx*5,y-dy*5,dark,x+dx*13,y+dy*13,dark,9,z);
    C2D_DrawLine(x-dx*4,y-dy*4,shell,x+dx*10,y+dy*10,shell,6,z+.001f);
    C2D_DrawLine(x-dy*2,y+dx*2,dark,x-dy*8,y+dx*8,dark,4,z+.002f);
    C2D_DrawCircleSolid(x+dx*4,y+dy*4,z+.003f,3.6f,mint);
    C2D_DrawLine(x+dx*12-dy*4,y+dy*12+dx*4,mint,x+dx*12+dy*4,y+dy*12-dx*4,mint,2,z+.004f);
}
static void drawEggObject(int id,float x,float y,float z){
    u32 wood=eggColor(114,82,52),steel=eggColor(106,126,133),dark=eggColor(37,41,43),paper=eggColor(211,196,153),gold=eggColor(248,195,79),green=eggColor(99,155,83);
    if(id<7){eggOrb(x,y,z,id);return;}
    switch(id){
    case E_TYPEWRITER:
        eggRect(x-8,y-4,16,8,dark,z);eggRect(x-5,y-10,10,8,paper,z+.001f);
        for(int k=0;k<6;k++)eggRect(x-6+k*2,y+1,1,2,steel,z+.002f);break;
    case E_SAFEHOUSE:
        eggRect(x-8,y-8,16,13,wood,z);for(int k=0;k<3;k++)eggRect(x-6,y-5+k*3,10-k,1,paper,z+.001f);break;
    case E_FUNGUS:
        for(int i=0;i<6;i++){float a=i*1.7f;C2D_DrawCircleSolid(x+cosf(a)*6,y+sinf(a)*5,z,3,eggColor(186-8*i,135,77));}break;
    case E_TV:case E_ARCADE:
        eggRect(x-9,y-10,18,19,dark,z);eggRect(x-7,y-8,14,10,eggColor(58,91,75),z+.001f);
        if(id==E_ARCADE){eggRect(x-1,y-4,2,2,eggColor(80,140,255),z+.002f);eggRect(x-5,y-6,2,2,green,z+.002f);eggRect(x+4,y-1,2,2,green,z+.002f);}
        else for(int i=0;i<3;i++)eggRect(x-5,y-6+i*3,10,1,steel,z+.002f);
        eggRect(x-5,y+5,3,2,gold,z+.002f);break;
    case E_EQUIPMENT:
        eggRect(x-9,y+2,17,5,wood,z);C2D_DrawLine(x-8,y-8,wood,x+7,y+7,wood,2,z+.001f);
        C2D_DrawCircleSolid(x+4,y-3,z+.002f,4,steel);eggRect(x-9,y-6,5,5,gold,z+.001f);break;
    case E_HAT:
        eggRect(x-8,y,16,9,wood,z);eggRect(x-7,y+1,14,2,gold,z+.001f);
        C2D_DrawCircleSolid(x,y-5,z+.002f,7,eggColor(177,146,79));C2D_DrawCircleSolid(x,y-6,z+.003f,3,eggColor(226,195,115));break;
    case E_GARDEN:
        eggRect(x-10,y-8,20,16,wood,z);
        for(int i=0;i<3;i++){eggRect(x-8+i*7,y-2,2,8,green,z+.001f);C2D_DrawCircleSolid(x-7+i*7,y-4,z+.002f,4,i==0?gold:green);}
        eggRect(x+4,y-1,6,3,eggColor(84,167,112),z+.003f);
        eggRect(x-9,y+6,7,4,paper,z+.002f);break;
    case E_REAPERS:case E_EMBER:
        if(id==E_REAPERS){
            eggRect(x-21,y-8,10,14,eggColor(32,55,73),z);eggRect(x-23,y-6,3,10,eggColor(40,64,78),z);
            eggRect(x-12,y-6,3,10,eggColor(40,64,78),z);
            eggRect(x-21,y,10,2,eggColor(91,180,206),z+.001f);
            eggRect(x+13,y-9,11,16,steel,z);eggRect(x+15,y-5,7,7,dark,z+.001f);
            eggRect(x+16,y-1,4,3,eggColor(221,98,53),z+.002f);
        }
        eggRect(x-9,y-9,18,18,dark,z);C2D_DrawCircleSolid(x-3,y-3,z+.001f,5,gold);C2D_DrawCircleSolid(x-1,y-5,z+.002f,4,dark);
        C2D_DrawLine(x+3,y+8,wood,x+3,y-7,wood,2,z+.002f);C2D_DrawLine(x+3,y-7,steel,x+10,y-4,steel,3,z+.003f);
        eggRect(x+7,y-5,2,2,eggColor(255,119,68),z+.004f);break;
    case E_RIFT:drawRiftWeapon(x,y,0,z);break;
    case E_HERO:
        eggRect(x-6,y-7,12,14,steel,z);eggRect(x-5,y-6,10,12,eggColor(35,62,106),z+.001f);
        C2D_DrawTriangle(x,y-4,gold,x-4,y+3,gold,x+4,y+3,gold,z+.002f);break;
    default:break;
    }
}
static void drawEggWorld(void){
    for(int i=0;i<E_COUNT;i++){
        if(i<7&&eggHas(&eggs,i))continue;
        int c,r;if(!eggPosition(i,&c,&r))continue;float x=c*20+10,y=r*20+10;
        if(x<g.camX-15||x>g.camX+415||y<g.camY-15||y>g.camY+255||!fxActorVisible(x,y))continue;
        drawEggObject(i,x,y,.36f);
        if(i==E_GARDEN&&g.gardenShotT>0){
            float t=1-g.gardenShotT/.24f;
            C2D_DrawCircleSolid(x+(g.gardenTargetX-x)*t,y+(g.gardenTargetY-y)*t,.43f,2.5f,eggColor(147,232,102));
        }
    }
}
static void drawSaiygenHair(float x,float y,float scale,float dx,float dy,unsigned stage){
    u32 gold=eggColor(240,189,51),light=eggColor(255,231,125),shadow=eggColor(177,113,35),eye=eggColor(89,225,201);
    bool side=fabsf(dx)>fabsf(dy),back=!side&&dy<0;float hx=x+scale*(side?(dx>0?.9f:-.9f):0);
    #define HAIR(rx,ry,w,h,c,z) eggRect(hx+(rx)*scale,y+(ry)*scale,(w)*scale,(h)*scale,c,z)
    if(stage==3){
        HAIR(-6,-12,3,13,shadow,.548f);HAIR(4,-12,3,13,shadow,.548f);
        HAIR(-5,-9,2,13,gold,.549f);HAIR(4,-9,2,12,gold,.549f);
        HAIR(-6,-2,2,4,light,.550f);HAIR(5,-3,2,5,light,.550f);
    }
    HAIR(-4.5f,-13.5f,9,4,gold,.552f);
    HAIR(-5,-11,2,back?6:3,shadow,.552f);
    if(back)HAIR(-3,-10,7,5,gold,.552f);
    if(!back&&side){HAIR(dx>0?1.4f:-3.5f,-10.7f,1.7f,1.7f,eye,.554f);}
    else if(!back){HAIR(-2.6f,-9.9f,1.7f,.9f,eye,.554f);HAIR(1.8f,-9.9f,1.7f,.9f,eye,.554f);}
    if(stage==1){
        HAIR(-5,-14,2,3,shadow,.553f);HAIR(-3,-16,3,5,gold,.553f);HAIR(-1,-18,2,5,light,.553f);
        HAIR(1,-16,3,4,gold,.553f);HAIR(3,-14,2,3,light,.553f);
    }else{
        HAIR(-6,-16,2,4,shadow,.553f);HAIR(-4,-18,2,6,gold,.553f);HAIR(-2,-20,2,8,light,.553f);
        HAIR(0,-18,2,7,gold,.553f);HAIR(2,-19,2,6,light,.553f);HAIR(4,-16,2,5,gold,.553f);
    }
    #undef HAIR
}
static void drawSaiygenLook(float bob){
    unsigned stage=g.saiygen.stage;if(!stage)return;
    float x=g.px,y=g.py-bob*.4f;u32 gold=eggColor(240,189,51),light=eggColor(255,231,125),eye=eggColor(89,225,201);
    drawSaiygenHair(x,y,1,cosf(g.face),sinf(g.face),stage);
    int sparks=stage==1?6:stage==2?8:10;
    for(int k=0;k<sparks;k++){
        float a=k*2*PI_F/sparks+animClock*2,r=13+stage+sinf(animClock*5+k)*2;
        eggRect(x+cosf(a)*r,y+sinf(a)*r,2,stage==3?5:3,k%2?gold:light,.56f);
    }
    if(stage>1){float r=17+stage;u32 c=eye;C2D_DrawLine(x-r,y-7,c,x-r+4,y-3,c,1,.57f);C2D_DrawLine(x-r+4,y-3,c,x-r+1,y+1,c,1,.57f);}
}
