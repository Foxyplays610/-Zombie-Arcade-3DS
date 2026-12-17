/* 3DS-friendly lighting: collision-aware ray fan + shaded screen-space mesh.
 * No render-to-texture allocation, texture uploads, or gameplay mutations. */
#define BEAM_MAX_RAYS 81
#define BEAM_HALF .72f
#define BEAM_RANGE 158.0f
typedef struct {
    int n;
    float dx,dy,ray[BEAM_MAX_RAYS];
    bool on;
} FxBeam;
static FxBeam beam;
static float fxSmooth(float lo,float hi,float v){
    float p=clampf((v-lo)/(hi-lo),0,1);return p*p*(3-2*p);
}
static void fxPrepareBeam(void){
    beam.on=g.flashlight;beam.n=enhancedGraphics?81:41;
    beam.dx=cosf(g.face);beam.dy=sinf(g.face);
    if(!beam.on||fxNightAmount<=.001f)return;
    for(int i=0;i<beam.n;i++){
        float a=g.face-BEAM_HALF+2*BEAM_HALF*i/(beam.n-1);
        float dx=cosf(a),dy=sinf(a),d;
        for(d=3;d<BEAM_RANGE;d+=3)if(mapBlocked(g.px+dx*d,g.py+dy*d))break;
        beam.ray[i]=fminf(BEAM_RANGE,d+1.5f); // reveal wall face, never the room beyond
    }
}
static float fxBeamLight(float x,float y){
    if(!beam.on)return 0;
    float rx=x-g.px,ry=y-g.py,d2=rx*rx+ry*ry;
    if(d2>BEAM_RANGE*BEAM_RANGE)return 0;
    float d=sqrtf(d2);
    // A tiny spill around the survivor's feet, only while the light is on.
    float spill=d<15.0f?1.0f-fxSmooth(7,15,d):0;
    if(spill>0&&bulletHitsWall(g.px,g.py,x,y))spill=0;
    float along=rx*beam.dx+ry*beam.dy;
    if(along<=0)return spill;
    float side=-rx*beam.dy+ry*beam.dx;
    if(fabsf(side)>along*0.89f)return spill;
    float a=atan2f(side,along);
    if(fabsf(a)>=BEAM_HALF)return spill;
    float f=(a+BEAM_HALF)*(beam.n-1)/(2*BEAM_HALF);
    int k=(int)f;if(k<0)k=0;if(k>=beam.n-1)k=beam.n-2;
    // Conservative ray interpolation prevents light leaking through corners.
    float reach=fminf(beam.ray[k],beam.ray[k+1]);
    if(d>reach)return spill;
    float lit=(1-fxSmooth(BEAM_HALF*.78f,BEAM_HALF,fabsf(a)))*
              (1-fxSmooth(BEAM_RANGE*.62f,BEAM_RANGE,d))*
              (1-fxSmooth(fmaxf(0,reach-5),reach,d));
    return fmaxf(spill,lit);
}
static bool fxActorVisible(float x,float y){
    // At full night even a partially interpolated mesh boundary cannot reveal
    // an infected/loot marker behind a wall. During dusk the fade is gradual.
    return fxNightAmount<.97f||fxBeamLight(x,y)>.015f;
}
static unsigned char fxDark[31][51],fxWarm[31][51];
static void fxDrawNightMask(void){
    if(fxNightAmount<=.001f)return;
    int base=(int)roundf(clampf(fxNightAmount,0,1)*255);
    if(!beam.on){
        C2D_DrawRectSolid(0,0,.69f,TOP_W,TOP_H,C2D_Color32(0,0,0,base));
        return;
    }
    int step=enhancedGraphics?8:16;
    int nx=TOP_W/step,ny=TOP_H/step;
    // Sample the floor plane for each eye; no offset is applied to the mask
    // itself. Each small eye separation uses exactly the same world ray fan.
    float groundShift=-1.25f*fxEye;
    for(int y=0;y<=ny;y++)for(int x=0;x<=nx;x++){
        float lit=fxBeamLight(g.camX+x*step-groundShift,g.camY+y*step);
        fxDark[y][x]=(unsigned char)roundf(base*(1-clampf(lit,0,1)));
        fxWarm[y][x]=(unsigned char)roundf((enhancedGraphics?34:15)*fxNightAmount*lit);
    }
    for(int y=0;y<ny;y++){
        int x=0;
        while(x<nx){
            int a=fxDark[y][x],b=fxDark[y][x+1],c=fxDark[y+1][x],d=fxDark[y+1][x+1];
            if(a==base&&b==base&&c==base&&d==base){
                int end=x+1;
                while(end<nx&&fxDark[y][end+1]==base&&fxDark[y+1][end+1]==base)end++;
                C2D_DrawRectSolid(x*step,y*step,.69f,(end-x)*step,step,C2D_Color32(0,0,0,base));
                x=end;continue;
            }
            if(a||b||c||d)C2D_DrawRectangle(x*step,y*step,.69f,step,step,
                C2D_Color32(0,0,0,a),C2D_Color32(0,0,0,b),C2D_Color32(0,0,0,c),C2D_Color32(0,0,0,d));
            if(enhancedGraphics){
                a=fxWarm[y][x];b=fxWarm[y][x+1];c=fxWarm[y+1][x];d=fxWarm[y+1][x+1];
                if(a||b||c||d)C2D_DrawRectangle(x*step,y*step,.691f,step,step,
                    C2D_Color32(244,217,159,a),C2D_Color32(244,217,159,b),
                    C2D_Color32(244,217,159,c),C2D_Color32(244,217,159,d));
            }
            x++;
        }
    }
}
static void fxGroundShadows(int c0,int c1,int r0,int r1){
    if(!enhancedGraphics)return;
    float len=4+sunShadow*9;int strength=(int)(45+sunShadow*42);
    u32 dark=C2D_Color32(11,17,25,strength),clear=C2D_Color32(11,17,25,0);
    for(int r=r0;r<r1;r++)for(int c=c0;c<c1;c++){
        float x=c*20.0f,y=r*20.0f;
        if(!mapBlocked(x+10,y+10))continue;
        if(c+1<mapCols()&&!mapBlocked(x+30,y+10))C2D_DrawRectangle(x+20,y,.143f,len,20,dark,clear,dark,clear);
        if(r+1<mapRows()&&!mapBlocked(x+10,y+30))C2D_DrawRectangle(x,y+20,.143f,20,len,dark,dark,clear,clear);
        if(c>0&&!mapBlocked(x-10,y+10))C2D_DrawRectangle(x-3,y,.142f,3,20,clear,dark,clear,dark);
    }
}
static void fxActorShadow(float x,float y,float body,float z){
    if(!enhancedGraphics){
        C2D_DrawRectSolid(x-8*body,y+7*body,z,16*body,3*body,C2D_Color32(10,14,13,135));return;
    }
    float size=body*(18+6*sunShadow);
    C2D_DrawEllipseSolid(x-size*.5f+sunShadow*3,y+4*body,z,size,9*body,C2D_Color32(8,13,20,48));
    C2D_DrawEllipseSolid(x-8*body,y+5*body,z+.0001f,16*body,6*body,C2D_Color32(6,10,15,100));
    C2D_DrawEllipseSolid(x-6*body,y+6*body,z+.0002f,12*body,3*body,C2D_Color32(4,8,12,120));
}
static void fxWetGround(int c0,int c1,int r0,int r1){
    if(!enhancedGraphics||currentMap!=0||g.weatherClock<34||g.weatherClock>=122)return;
    float wet=1.0f-fxSmooth(103,122,g.weatherClock);
    for(int r=r0;r<r1;r++)for(int c=c0;c<c1;c++){
        char t=MAPS[currentMap][r][c];if(t!='='&&t!='s')continue;
        if((c*7+r*13)%5!=0)continue;
        float x=c*20.0f,y=r*20.0f;
        int alpha=(int)((78+28*sinf(g.runTime*2.7f+c*.8f+r))*wet);
        // Pixel-edged shallow puddle, a cool reflected sky, and animated ripples.
        C2D_DrawRectSolid(x+2,y+8,.146f,16,9,C2D_Color32(15,27,40,(int)(132*wet)));
        C2D_DrawRectSolid(x+4,y+7,.146f,12,11,C2D_Color32(15,27,40,(int)(132*wet)));
        C2D_DrawRectangle(x+3,y+9,.147f,14,7,C2D_Color32(113,173,218,alpha),
            C2D_Color32(149,202,228,alpha),C2D_Color32(77,116,167,22),C2D_Color32(77,116,167,22));
        float ripple=fmodf(g.runTime*1.8f+c*.31f+r*.49f,1.0f);
        float w=3+ripple*10;int shine=(int)(105*(1-ripple)*wet);
        C2D_DrawRectSolid(x+10-w*.5f,y+12+ripple*2,.148f,w,1,C2D_Color32(198,235,255,shine));
        C2D_DrawRectSolid(x+6,y+10,.149f,6,1,C2D_Color32(220,238,255,alpha));
    }
}
static void fxHeatShimmer(float x,float y){
    if(!enhancedGraphics)return;
    for(int i=0;i<3;i++){
        float sx=x-10+sinf(g.runTime*8+i*1.7f)*3,sy=y-12+i*5;
        C2D_DrawRectangle(sx,sy,.61f,20,2,C2D_Color32(244,151,64,0),
            C2D_Color32(244,151,64,18),C2D_Color32(244,151,64,10),C2D_Color32(244,151,64,0));
    }
}
static void fxDamageVignette(void){
    if(!enhancedGraphics||g.damageFlash<=0)return;
    int alpha=(int)(clampf(g.damageFlash/.6f,0,1)*122);
    u32 red=C2D_Color32(142,14,23,alpha),clear=C2D_Color32(142,14,23,0);
    C2D_DrawRectangle(0,0,.70f,TOP_W,26,red,red,clear,clear);
    C2D_DrawRectangle(0,TOP_H-26,.70f,TOP_W,26,clear,clear,red,red);
    C2D_DrawRectangle(0,26,.70f,32,TOP_H-52,red,clear,red,clear);
    C2D_DrawRectangle(TOP_W-32,26,.70f,32,TOP_H-52,clear,red,clear,red);
}
