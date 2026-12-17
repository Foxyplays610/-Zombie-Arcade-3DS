/* Enhanced atmosphere. All of these passes use PICA200 vertex colors and
 * interpolated gradients, not a desktop fragment shader. No render targets,
 * texture uploads, random state, or gameplay changes. The night mask is last. */
static unsigned fxBloomCount,fxEnvBloomCount;
static const float fxRing[12][2]={
    {1,0},{.866f,.5f},{.5f,.866f},{0,1},{-.5f,.866f},{-.866f,.5f},
    {-1,0},{-.866f,-.5f},{-.5f,-.866f},{0,-1},{.5f,-.866f},{.866f,-.5f}
};
static void fxRadial(float x,float y,float rx,float ry,float z,int r,int g0,int b,int a){
    if(a<=0)return;
    x+=fxPlane(z);
    u32 center=C2D_Color32(r,g0,b,a),edge=C2D_Color32(r,g0,b,0);
    for(int k=0;k<12;k++){
        int n=(k+1)%12;
        C2D_DrawTriangle(x,y,center,x+fxRing[k][0]*rx,y+fxRing[k][1]*ry,edge,
            x+fxRing[n][0]*rx,y+fxRing[n][1]*ry,edge,z);
    }
}
static void fxBloom(float x,float y,float radius,float z,int r,int green,int b,int a){
    if(!enhancedGraphics||fxBloomCount>=18||a<=0)return;
    if(x<g.camX-radius||x>g.camX+TOP_W+radius||y<g.camY-radius||y>g.camY+TOP_H+radius)return;
    fxBloomCount++;
    fxRadial(x,y,radius,radius*.83f,z,r,green,b,a);
}
static void fxLightSourceBloom(float x,float y,float size){
    if(!enhancedGraphics||lightGlow<.10f||fxEnvBloomCount>=9)return;
    unsigned before=fxBloomCount;
    float pulse=.92f+.08f*sinf(g.runTime*2.5f+x*.09f+y*.05f);
    fxBloom(x,y,size*.71f,.205f,255,183,91,(int)(110*lightGlow*pulse));
    if(fxBloomCount!=before)fxEnvBloomCount++;
}
static bool fxInside(void){
    int c=(int)(g.px/20),r=(int)(g.py/20);
    if(c<0||c>=mapCols()||r<0||r>=mapRows())return false;
    char t=MAPS[currentMap][r][c];
    return t=='i'||t=='R'||t=='j'||t=='M';
}
static void fxProjectileTrail(const Bullet *b){
    if(!enhancedGraphics)return;
    float speed=sqrtf(b->vx*b->vx+b->vy*b->vy);
    if(speed<.01f)return;
    float dx=b->vx/speed,dy=b->vy/speed;
    float maxLen=b->hostile?13:b->fire?22:17;
    float len=0;
    for(float d=2;d<=maxLen;d+=2){
        float x=b->x-dx*d,y=b->y-dy*d;
        if(mapBlocked(x,y))break;
        if(fxNightAmount>.97f&&fxBeamLight(x,y)<.035f)break;
        len=d;
    }
    while(len>=2&&bulletHitsWall(b->x,b->y,b->x-dx*len,b->y-dy*len))len-=2;
    if(len<2)return;
    int r=b->hostile?100:255, green=b->hostile?245:b->fire?126:218, bl=b->hostile?98:60;
    float tx=b->x-dx*len,ty=b->y-dy*len;
    C2D_DrawLine(tx,ty,C2D_Color32(r,green,bl,0),b->x,b->y,C2D_Color32(r,green,bl,100),5,.445f);
    C2D_DrawLine(tx,ty,C2D_Color32(r,green,bl,0),b->x,b->y,C2D_Color32(255,244,b->hostile?180:145,235),1.5f,.446f);
    if(b->fire||b->hostile)fxBloom(b->x,b->y,b->fire?12:10,.447f,r,green,bl,82);
}
static void fxColorGrade(void){
    if(!enhancedGraphics)return;
    // Warm and cool corners, blended continuously with the actual day cycle.
    static const int hi[4][4]={{249,208,143,28},{255,232,175,49},{255,149,77,75},{182,194,218,13}};
    static const int low[4][4]={{38,75,94,26},{48,87,103,23},{63,49,104,58},{25,44,79,46}};
    int a[4],b[4];
    for(int i=0;i<4;i++){a[i]=(int)(hi[lightA][i]*(1-lightMix)+hi[lightB][i]*lightMix);
        b[i]=(int)(low[lightA][i]*(1-lightMix)+low[lightB][i]*lightMix);}
    if(fxInside()){a[3]/=2;b[3]/=2;}
    u32 warm=C2D_Color32(a[0],a[1],a[2],a[3]),cool=C2D_Color32(b[0],b[1],b[2],b[3]);
    u32 clear=C2D_Color32(0,0,0,0);
    C2D_DrawRectangle(0,0,.64f,TOP_W,TOP_H,warm,warm,clear,clear);
    C2D_DrawRectangle(0,0,.641f,TOP_W,TOP_H,clear,clear,cool,cool);
}
static void fxOpticalVignette(void){
    if(!enhancedGraphics)return;
    u32 clear=C2D_Color32(0,0,0,0);
    // A subtle optical vignette, HUD is painted after the effects.
    u32 edge=C2D_Color32(13,18,30,54);
    C2D_DrawRectangle(0,0,.665f,TOP_W,32,edge,edge,clear,clear);
    C2D_DrawRectangle(0,TOP_H-32,.665f,TOP_W,32,clear,clear,edge,edge);
    C2D_DrawRectangle(0,0,.666f,46,TOP_H,edge,clear,edge,clear);
    C2D_DrawRectangle(TOP_W-46,0,.666f,46,TOP_H,clear,edge,clear,edge);
}
static void fxSunShaft(float x,float width,float skew,int strength){
    // Two edge-faded triangles on each half of the soft diagonal light shaft.
    u32 t=C2D_Color32(255,231,173,strength),e=C2D_Color32(255,231,173,0);
    float m=x+width*.5f,b=x+skew,bm=b+width*.5f;
    C2D_DrawTriangle(x,0,e,m,0,t,b,TOP_H,e,.646f);
    C2D_DrawTriangle(m,0,t,bm,TOP_H,t,b,TOP_H,e,.646f);
    C2D_DrawTriangle(m,0,t,x+width,0,e,bm,TOP_H,t,.646f);
    C2D_DrawTriangle(x+width,0,e,b+width,TOP_H,e,bm,TOP_H,t,.646f);
}
static void fxAtmosphere(void){
    if(!enhancedGraphics)return;
    bool inside=fxInside();
    float day=(lightA==1?1-lightMix:0)+(lightB==1?lightMix:0);
    float dusk=(lightA==2?1-lightMix:0)+(lightB==2?lightMix:0);
    float sunlight=day*.85f+dusk;
    bool fog=(currentMap==0&&g.weatherClock>=102&&g.weatherClock<130)||
             (currentMap==1&&g.weatherClock>=84&&g.weatherClock<122);
    bool rain=currentMap==0&&g.weatherClock>=34&&g.weatherClock<102;
    if(!inside&&!rain&&!fog&&sunlight>.05f&&currentMap<=1){
        float drift=sinf(g.runTime*.16f)*17;
        for(int i=0;i<3;i++){
            float x=-138+i*154+drift+fxEye*.55f;
            fxSunShaft(x,70+i*9,182,(int)(44*sunlight));
        }
    }
    if(fog&&!inside){
        for(int i=0;i<6;i++){
            float x=fmodf(i*101.7f+g.runTime*(7+i%3*2),620)-110+fxEye*.55f;
            float y=12+fmodf(i*61.7f,216)+sinf(g.runTime*.4f+i)*12;
            fxRadial(x,y,115,36+(i%3)*11,.65f,169,202,211,75);
        }
    }
    // Floating dust and moisture are drawn before the night mask, and at full
    // night must pass the same collision-clipped beam test as actors.
    for(int i=0;i<28;i++){
        float x=fmodf(i*89.7f+g.runTime*(5+i%4),TOP_W-2)+fxEye*1.3f;
        float y=fmodf(i*53.3f+g.runTime*(3+i%3),TOP_H-2);
        float lit=fxNightAmount>.01f?fxBeamLight(g.camX+x,g.camY+y):1;
        if(fxNightAmount>.97f&&lit<.22f)continue;
        float strength=fxNightAmount>.01f?(1-fxNightAmount)+fxNightAmount*lit:sunlight;
        if(strength<.12f)continue;
        int a=(int)((30+35*(.5f+.5f*sinf(g.runTime*1.6f+i)))*strength);
        C2D_DrawRectSolid(x,y,.657f,i%5==0?2:1,i%5==0?2:1,C2D_Color32(255,230,176,a));
    }
}

/* Cold nighttime mist and emissive, pixel-accurate zombie eyes.
 * Darkness and reflections are composited before fog, eyes, and HUD. */
typedef struct {float x1,x2,y,w,h;int alpha;} FxEyePair;
static FxEyePair fxEyes[MAX_ZOMBIES];
static int fxEyeCount;
static void fxQueueZombieEyes(const Zombie *z,float body,float centerY,bool fallback,float bob){
    if(fxNightAmount<.26f||fxEyeCount>=MAX_ZOMBIES)return;
    float sight=fxNightZombieSight(z->x,z->y);
    if(sight<=.015f)return;
    float x1,x2,y,w,h;
    if(!fallback){
        // Correspond to the actual 32px art eyes: both standard walker frames
        // have the same head position; crawler and armored have different eyes.
        float p=25*body/32.0f;
        int left=13,right=17,row=8,n=2,rows=1;
        if(z->boss||z->kind==Z_TANK||z->kind==Z_HUSK){left=11;right=19;}
        else if(z->kind==Z_CRAWLER){left=19;right=24;row=13;rows=2;}
        else if(z->kind==Z_SCREAMER){row=7;rows=2;}
        else if(z->kind==Z_ARMORED){left=12;right=18;row=9;n=3;rows=2;}
        x1=z->x-16*p+left*p;x2=z->x-16*p+right*p;
        y=centerY-16*p-2+row*p;w=n*p;h=rows*p;
    }else{
        float p=1.42f*body;x1=z->x-6*p+4*p;x2=z->x-6*p+8*p;
        y=z->y-body-bob-6*p+2*p;w=h=p;
    }
    // Same disparity as the zombie sprite; world positions never change.
    float shift=1.9f*fxEye-g.camX;
    float alpha=fxSmooth(.26f,.95f,fxNightAmount)*sight;
    // At low illumination the eyes remain readable; bright flashlight light
    // makes the emissive halo less conspicuous without extinguishing it.
    float lit=fxBeamLight(z->x,z->y);
    int power=(int)(240*alpha*(1-.22f*lit));
    fxEyes[fxEyeCount++]=(FxEyePair){x1+shift,x2+shift,y-g.camY,fmaxf(1,w),fmaxf(1,h),power};
}
static void fxDrawNightFog(void){
    if(fxNightAmount<.05f)return;
    // A restrained blue-grey haze remains present at all night phases, in both
    // graphics modes. The flashlight's bright centre still reads through it.
    int base=(int)(14*fxNightAmount);
    C2D_DrawRectangle(0,0,.693f,TOP_W,TOP_H,C2D_Color32(42,55,77,0),
        C2D_Color32(42,55,77,base),C2D_Color32(42,55,77,base),C2D_Color32(42,55,77,base));
    if(enhancedGraphics){
        for(int i=0;i<5;i++){
            float x=fmodf(i*127.0f+g.runTime*(6+i%3),600)-100+fxEye*.55f;
            float y=15+fmodf(i*61.0f,213)+sinf(g.runTime*.36f+i)*9;
            float lit=fxBeamLight(g.camX+x,g.camY+y);
            fxRadial(x,y,121,36+(i%3)*12,.694f,71,93,119,(int)((21+lit*18)*fxNightAmount));
        }
    }else{
        for(int i=0;i<3;i++){
            float y=fmodf(i*89.0f+g.runTime*4,TOP_H+55)-25;
            u32 c=C2D_Color32(64,85,108,(int)(14*fxNightAmount)),e=C2D_Color32(64,85,108,0);
            C2D_DrawRectangle(0,y,.694f,TOP_W,16,e,e,c,c);
            C2D_DrawRectangle(0,y+16,.694f,TOP_W,19,c,c,e,e);
        }
    }
}
static void fxDrawZombieEyes(void){
    for(int i=0;i<fxEyeCount;i++){
        FxEyePair *e=&fxEyes[i];if(e->alpha<5)continue;
        for(int k=0;k<2;k++){
            float x=k?e->x2:e->x1;
            // Two faint, small red halos and the actual luminous eye pixels.
            C2D_DrawRectSolid(x-1,e->y-1,.696f,e->w+2,e->h+2,C2D_Color32(172,12,22,e->alpha/4));
            C2D_DrawRectSolid(x,e->y,.697f,e->w,e->h,C2D_Color32(255,42,44,e->alpha));
        }
    }
}
