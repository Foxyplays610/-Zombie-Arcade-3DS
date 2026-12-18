/* Collision-aware flashlight plus moonlit ambient fog. No gameplay mutation.
 * Rays end on the first solid tile; only its front surface receives reflected
 * light. The same visibility test hides actors and eye glows behind obstacles. */
#define BEAM_MAX_RAYS 57
#define BEAM_HALF .72f
#define BEAM_RANGE 158.0f
#define NIGHT_SIGHT 185.0f
typedef struct {
    int n;
    float dx,dy,ray[BEAM_MAX_RAYS];
    int col[BEAM_MAX_RAYS],row[BEAM_MAX_RAYS];
    int face[BEAM_MAX_RAYS]; // 0 left, 1 right, 2 top, 3 bottom
    bool on;
} FxBeam;
static FxBeam beam;
static unsigned beamRevision;
static struct {
    bool valid,door,archive;
    int map,rays;
    float x,y,face;
} beamKey;
/* Render-only exact tile traversal, avoiding dozens of 3-pixel segment
 * samples for every light texel. Starts in the player's open tile. */
static bool fxRayBlocked(float x0,float y0,float x1,float y1){
    int c=(int)floorf(x0/TILE_SIZE),r=(int)floorf(y0/TILE_SIZE);
    int ec=(int)floorf(x1/TILE_SIZE),er=(int)floorf(y1/TILE_SIZE);
    if(mapTileBlocked(ec,er))return true;
    if(c==ec&&r==er)return false;
    float dx=x1-x0,dy=y1-y0;
    int sx=dx>=0?1:-1,sy=dy>=0?1:-1;
    float tx=fabsf(dx)>.00001f?((sx>0?(c+1)*TILE_SIZE:c*TILE_SIZE)-x0)/dx:1e9f;
    float ty=fabsf(dy)>.00001f?((sy>0?(r+1)*TILE_SIZE:r*TILE_SIZE)-y0)/dy:1e9f;
    float ix=fabsf(dx)>.00001f?TILE_SIZE/fabsf(dx):1e9f;
    float iy=fabsf(dy)>.00001f?TILE_SIZE/fabsf(dy):1e9f;
    // Only inspect each crossed cell once; the loop bounds cover the map.
    for(int i=0;i<MAP_COLS+MAP_ROWS+4;i++){
        if(c==ec&&r==er)return false;
        // Stop crossing an axis once its destination cell is reached.
        if(c==ec){r+=sy;ty+=iy;}
        else if(r==er){c+=sx;tx+=ix;}
        else if(fabsf(tx-ty)<.000001f){
            if(mapTileBlocked(c+sx,r)||mapTileBlocked(c,r+sy))return true;
            c+=sx;r+=sy;tx+=ix;ty+=iy;
        }else if(tx<ty){c+=sx;tx+=ix;}
        else{r+=sy;ty+=iy;}
        if(mapTileBlocked(c,r))return true;
    }
    return true;
}
static float fxSmooth(float lo,float hi,float v){
    float p=clampf((v-lo)/(hi-lo),0,1);return p*p*(3-2*p);
}
static void fxPrepareBeam(void){
    beam.on=g.flashlight;beam.n=enhancedGraphics?57:33;
    if(!beam.on||fxNightAmount<=.001f)return;
    if(beamKey.valid&&beamKey.x==g.px&&beamKey.y==g.py&&beamKey.face==g.face&&
       beamKey.map==currentMap&&beamKey.rays==beam.n&&beamKey.door==safeBarricaded&&
       beamKey.archive==secretRoomOpen)return;
    beamKey.valid=true;beamKey.x=g.px;beamKey.y=g.py;beamKey.face=g.face;
    beamKey.map=currentMap;beamKey.rays=beam.n;beamKey.door=safeBarricaded;beamKey.archive=secretRoomOpen;
    beamRevision++;
    beam.dx=cosf(g.face);beam.dy=sinf(g.face);
    for(int i=0;i<beam.n;i++){
        float a=g.face-BEAM_HALF+2*BEAM_HALF*i/(beam.n-1);
        float dx=cosf(a),dy=sinf(a);
        // Exact grid-boundary crossings, instead of quantizing the impact
        // position in two-pixel increments as the player turns.
        int c=(int)floorf(g.px/TILE_SIZE),r=(int)floorf(g.py/TILE_SIZE);
        int sx=dx>=0?1:-1,sy=dy>=0?1:-1;
        float nx=fabsf(dx)>.00001f?((sx>0?(c+1)*TILE_SIZE:c*TILE_SIZE)-g.px)/dx:1e9f;
        float ny=fabsf(dy)>.00001f?((sy>0?(r+1)*TILE_SIZE:r*TILE_SIZE)-g.py)/dy:1e9f;
        float ix=fabsf(dx)>.00001f?TILE_SIZE/fabsf(dx):1e9f;
        float iy=fabsf(dy)>.00001f?TILE_SIZE/fabsf(dy):1e9f;
        beam.col[i]=beam.row[i]=-1;beam.face[i]=-1;beam.ray[i]=BEAM_RANGE;
        for(int crossing=0;crossing<32;crossing++){
            float d;int face;
            if(nx<ny){d=nx;nx+=ix;c+=sx;face=sx>0?0:1;}
            else {d=ny;ny+=iy;r+=sy;face=sy>0?2:3;}
            if(d>BEAM_RANGE)break;
            if(mapTileBlocked(c,r)){
                beam.ray[i]=fmaxf(0,d);
                if(c>=0&&c<mapCols()&&r>=0&&r<mapRows()){
                    beam.col[i]=c;beam.row[i]=r;beam.face[i]=face;
                }
                break;
            }
        }
    }
}
static float fxBeamEdge(float a){
    // Wide, smoothly feathered shoulder, without a flat white cone.
    return 1-fxSmooth(BEAM_HALF*.28f,BEAM_HALF,fabsf(a));
}
static float fxBeamRange(float d){
    return 1-fxSmooth(24,BEAM_RANGE,d);
}
static float fxRayLight(int i,float d,float range,int c,int r){
    float reach=beam.ray[i];
    if(beam.face[i]<0)return d<=reach?range:0;
    // Seamless illumination at the wall's first-hit surface, with a gradual
    // diffuse falloff into that tile. No bright rectangular edge decals.
    float incident=fmaxf(fxBeamRange(reach)*.94f,.18f*(1-fxSmooth(98,BEAM_RANGE,reach)));
    if(d<=reach){
        float bounce=incident*.18f*fxSmooth(fmaxf(0,reach-18),reach+.01f,d);
        return fminf(1,range+bounce);
    }
    if(beam.col[i]!=c||beam.row[i]!=r)return 0;
    float depth=d-reach;
    return incident*(1-fxSmooth(2,22,depth));
}
static float fxBeamLight(float x,float y){
    if(!beam.on||fxNightAmount<=.001f)return 0;
    float rx=x-g.px,ry=y-g.py,d2=rx*rx+ry*ry;
    if(d2>(BEAM_RANGE+22)*(BEAM_RANGE+22))return 0;
    float along=rx*beam.dx+ry*beam.dy,side=-rx*beam.dy+ry*beam.dx;
    if(d2>=22*22&&(along<=0||fabsf(side)>along*.89f))return 0;
    float d=sqrtf(d2);
    float spill=d<22?.76f*(1-fxSmooth(2,22,d)):0;
    if(spill>0&&fxRayBlocked(g.px,g.py,x,y))spill=0;
    if(along<=0||fabsf(side)>along*.89f)return spill;
    float a=atan2f(side,along);
    if(fabsf(a)>=BEAM_HALF)return spill;
    float f=(a+BEAM_HALF)*(beam.n-1)/(2*BEAM_HALF);
    int k=(int)f;if(k<0)k=0;if(k>=beam.n-1)k=beam.n-2;
    float blend=clampf(f-k,0,1);
    float range=fxBeamRange(d);
    int c=-2,r=-2;
    float first=fminf(beam.ray[k],beam.ray[k+1]);
    if(d>=first-1){c=(int)floorf(x/TILE_SIZE);r=(int)floorf(y/TILE_SIZE);}
    float l0=fxRayLight(k,d,range,c,r),l1=fxRayLight(k+1,d,range,c,r);
    float lit=fxBeamEdge(a)*(l0+(l1-l0)*blend);
    // A ray on either side of a corner may see different geometry. Interpolate
    // its brightness but never light a free floor THROUGH the intervening wall.
    if(lit>0&&d>first+.5f&&
       !((beam.col[k]==c&&beam.row[k]==r)||(beam.col[k+1]==c&&beam.row[k+1]==r))&&
       fxRayBlocked(g.px,g.py,x,y))lit=0;
    return fmaxf(spill,lit);
}
static bool fxActorVisible(float x,float y){
    // Loot and projectiles still require flashlight visibility at full night.
    return fxNightAmount<.97f||(fxBeamLight(x,y)>.015f&&!fxRayBlocked(g.px,g.py,x,y));
}
static float fxNightZombieSight(float x,float y){
    float dx=x-g.px,dy=y-g.py,d2=dx*dx+dy*dy;
    if(d2>NIGHT_SIGHT*NIGHT_SIGHT||fxRayBlocked(g.px,g.py,x,y))return 0;
    return 1-fxSmooth(103,NIGHT_SIGHT,sqrtf(d2));
}
static bool fxZombieVisible(float x,float y){
    return fxNightAmount<.97f||fxNightZombieSight(x,y)>.01f;
}
/* The entire night treatment uses one small, linearly filtered texture.
 * Four-pixel overscan lets both eyes share it at their own ground offset.
 * Cache it while the player, camera and collision geometry are unchanged. */
#define FX_MASK_W 128
#define FX_MASK_H 64
#define FX_MASK_PAD 4
#define FX_MASK_SCREEN_W (TOP_W+2*FX_MASK_PAD)
#define FX_MASK_SCREEN_H (TOP_H+2*FX_MASK_PAD)
static C3D_Tex fxMaskTex,fxSoftTex;
static bool fxMaskReady=false,fxSoftReady=false;
static Tex3DS_SubTexture fxMaskSub={.width=FX_MASK_W,.height=FX_MASK_H,.left=0,.right=1,.top=1,.bottom=0};
static Tex3DS_SubTexture fxSoftSub={.width=32,.height=32,.left=0,.right=1,.top=1,.bottom=0};
static struct {bool valid,high;unsigned revision;int night;float camX,camY;} maskKey;
/* PICA200 row-major 8x8 blocks, Morton order within blocks, native RGBA8. */
static unsigned fxTexelIndex(unsigned x,unsigned y,unsigned w){
    unsigned block=((y>>3)*(w>>3)+(x>>3))*64;
    unsigned z=(x&1)|((y&1)<<1)|((x&2)<<1)|((y&2)<<2)|((x&4)<<2)|((y&4)<<3);
    return block+z;
}
static void fxInitLightMasks(void){
    fxMaskReady=C3D_TexInit(&fxMaskTex,FX_MASK_W,FX_MASK_H,GPU_RGBA8);
    if(fxMaskReady){C3D_TexSetFilter(&fxMaskTex,GPU_LINEAR,GPU_LINEAR);C3D_TexSetWrap(&fxMaskTex,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);}
    fxSoftReady=C3D_TexInit(&fxSoftTex,32,32,GPU_RGBA8);
    if(fxSoftReady){
        u32 *dst=(u32 *)fxSoftTex.data;
        for(unsigned y=0;y<32;y++)for(unsigned x=0;x<32;x++){
            float dx=(x+0.5f)/16-1,dy=(y+0.5f)/16-1;
            float radius=sqrtf(dx*dx+dy*dy);
            float alpha=1-fxSmooth(0,1,radius);
            dst[fxTexelIndex(x,y,32)]=0xffffff00u|(u32)(alpha*255+.5f);
        }
        C3D_TexFlush(&fxSoftTex);
        C3D_TexSetFilter(&fxSoftTex,GPU_LINEAR,GPU_LINEAR);C3D_TexSetWrap(&fxSoftTex,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
    }
}
static void fxDeleteLightMasks(void){
    if(fxMaskReady){C3D_TexDelete(&fxMaskTex);fxMaskReady=false;}
    if(fxSoftReady){C3D_TexDelete(&fxSoftTex);fxSoftReady=false;}
}
/* Glow, fog and contact shadows are one soft textured quad each instead of
 * a twelve-triangle overlay. Vertex-gradient fallback if allocation fails. */
static const float fxRing[8][2]={{1,0},{.707f,.707f},{0,1},{-.707f,.707f},{-1,0},{-.707f,-.707f},{0,-1},{.707f,-.707f}};
static void fxRadial(float x,float y,float rx,float ry,float z,int r,int g0,int b,int a){
    if(a<=0||rx<=0||ry<=0)return;
    if(fxSoftReady){
        C2D_Image im={.tex=&fxSoftTex,.subtex=&fxSoftSub};
        C2D_ImageTint tint;C2D_PlainImageTint(&tint,C2D_Color32(r,g0,b,a),1.0f);
        C2D_DrawImageAt(im,x-rx,y-ry,z,&tint,rx/16,ry/16);
        return;
    }
    x+=fxPlane(z);
    u32 center=C2D_Color32(r,g0,b,a),edge=C2D_Color32(r,g0,b,0);
    for(int k=0;k<8;k++){
        int n=(k+1)&7;
        C2D_DrawTriangle(x,y,center,x+fxRing[k][0]*rx,y+fxRing[k][1]*ry,edge,x+fxRing[n][0]*rx,y+fxRing[n][1]*ry,edge,z);
    }
}
static u32 fxMaskColor(float l,float night,bool high){
    // Combine moonlight occlusion with a very subtle warm optical tint.
    float warm=(high?24:16)*night*l,shade=220*night*(1-l)*(1-warm/255);
    float a=shade+warm;
    if(a<.5f)return 0;
    unsigned red=(unsigned)((8*shade+244*warm)/a+.5f);
    unsigned green=(unsigned)((13*shade+217*warm)/a+.5f);
    unsigned blue=(unsigned)((23*shade+159*warm)/a+.5f);
    return (red<<24)|(green<<16)|(blue<<8)|(unsigned)(a+.5f);
}
static unsigned char fxDark[31][51],fxWarm[31][51];
static void fxDrawNightMesh(void){
    if(fxNightAmount<=.001f)return;
    // A cold moonlit floor remains barely visible even with the flashlight off.
    int base=(int)roundf(clampf(fxNightAmount,0,1)*220);
    if(!beam.on){
        C2D_DrawRectSolid(0,0,.69f,TOP_W,TOP_H,C2D_Color32(8,13,23,base));
        return;
    }
    int step=16;
    int nx=TOP_W/step,ny=TOP_H/step;
    float groundShift=-1.25f*fxEye;
    for(int y=0;y<=ny;y++)for(int x=0;x<=nx;x++){
        float wx=g.camX+x*step-groundShift,wy=g.camY+y*step;
        float lit=fxBeamLight(wx,wy);
        fxDark[y][x]=(unsigned char)roundf(base*(1-clampf(lit,0,1)));
        fxWarm[y][x]=(unsigned char)roundf((enhancedGraphics?24:16)*fxNightAmount*lit);
    }
    for(int y=0;y<ny;y++){
        int x=0;
        while(x<nx){
            int a=fxDark[y][x],b=fxDark[y][x+1],c=fxDark[y+1][x],d=fxDark[y+1][x+1];
            if(a==base&&b==base&&c==base&&d==base){
                int end=x+1;
                while(end<nx&&fxDark[y][end+1]==base&&fxDark[y+1][end+1]==base)end++;
                C2D_DrawRectSolid(x*step,y*step,.69f,(end-x)*step,step,C2D_Color32(8,13,23,base));
                x=end;continue;
            }
            if(a||b||c||d)C2D_DrawRectangle(x*step,y*step,.69f,step,step,
                C2D_Color32(8,13,23,a),C2D_Color32(8,13,23,b),C2D_Color32(8,13,23,c),C2D_Color32(8,13,23,d));
            a=fxWarm[y][x];b=fxWarm[y][x+1];c=fxWarm[y+1][x];d=fxWarm[y+1][x+1];
            if(a||b||c||d)C2D_DrawRectangle(x*step,y*step,.691f,step,step,
                C2D_Color32(244,217,159,a),C2D_Color32(244,217,159,b),
                C2D_Color32(244,217,159,c),C2D_Color32(244,217,159,d));
            x++;
        }
    }
}

static void fxDrawNightMask(void){
    if(fxNightAmount<=.001f)return;
    if(!beam.on){
        C2D_DrawRectSolid(0,0,.69f,TOP_W,TOP_H,C2D_Color32(8,13,23,(int)(220*fxNightAmount+.5f)));
        return;
    }
    if(!fxMaskReady){fxDrawNightMesh();return;}
    int night=(int)(clampf(fxNightAmount,0,1)*255+.5f);
    if(!maskKey.valid||maskKey.revision!=beamRevision||maskKey.night!=night||
       maskKey.camX!=g.camX||maskKey.camY!=g.camY||maskKey.high!=enhancedGraphics){
        maskKey.valid=true;maskKey.revision=beamRevision;maskKey.night=night;
        maskKey.camX=g.camX;maskKey.camY=g.camY;maskKey.high=enhancedGraphics;
        const unsigned w=FX_MASK_W,h=FX_MASK_H;
        u32 *dst=(u32 *)fxMaskTex.data;
        u32 lut[256];
        for(int i=0;i<256;i++)lut[i]=fxMaskColor(i/255.0f,night/255.0f,enhancedGraphics);
        const float sx=(float)FX_MASK_SCREEN_W/w,sy=(float)FX_MASK_SCREEN_H/h;
        const float px=g.px-g.camX+FX_MASK_PAD,py=g.py-g.camY+FX_MASK_PAD;
        const float extent=BEAM_RANGE+22;
        for(unsigned by=0;by<h;by+=8)for(unsigned bx=0;bx<w;bx+=8){
            unsigned off=fxTexelIndex(bx,by,w);
            // Skip entire blocks outside the cone's conservative bounds.
            float cx=(bx+4)*sx-px,cy=(by+4)*sy-py;
            float radius=4*(sx+sy);
            float along=cx*beam.dx+cy*beam.dy,side=-cx*beam.dy+cy*beam.dx;
            bool spill=fabsf(cx)<=22+radius&&fabsf(cy)<=22+radius;
            if((fabsf(cx)>extent+radius||fabsf(cy)>extent+radius)||
               (!spill&&(along+radius<=0||fabsf(side)-radius>(along+radius)*.89f))){
                for(unsigned k=0;k<64;k++)dst[off+k]=lut[0];
                continue;
            }
            for(unsigned y=by;y<by+8;y++)for(unsigned x=bx;x<bx+8;x++){
                float wx=g.camX+(x+.5f)*sx-FX_MASK_PAD,wy=g.camY+(y+.5f)*sy-FX_MASK_PAD;
                float lit=fxBeamLight(wx,wy);
                dst[fxTexelIndex(x,y,w)]=lut[(int)(clampf(lit,0,1)*255+.5f)];
            }
        }
        C3D_TexFlush(&fxMaskTex);
    }
    const float groundShift=-1.25f*fxEye;
    C2D_Image im={.tex=&fxMaskTex,.subtex=&fxMaskSub};
    C2D_DrawImageAt(im,-FX_MASK_PAD+groundShift,-FX_MASK_PAD,.69f,NULL,(float)FX_MASK_SCREEN_W/FX_MASK_W,(float)FX_MASK_SCREEN_H/FX_MASK_H);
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
    fxRadial(x+sunShadow*3,y+8*body,size*.54f,5.5f*body,z,8,13,20,82);
    fxRadial(x,y+8*body,8*body,3.2f*body,z+.0001f,4,8,12,150);
}
// Spatial hash: fixed irregular placements, no dependence on game RNG or a
// modular row/column pattern (which previously lined puddles up diagonally).
static u32 fxMixHash(u32 x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return x;
}
static u32 fxPuddleSeed(int c,int r){
    return fxMixHash((u32)c*0x9e3779b1u^(u32)r*0x85ebca77u^0xc7a82d35u);
}
static float fxUnit(u32 a){return (float)(a&65535u)/65535.0f;}
static const float fxPuddleRing[8][2]={
    {1,0},{.707f,.707f},{0,1},{-.707f,.707f},{-1,0},{-.707f,-.707f},{0,-1},{.707f,-.707f}
};
static void fxWetGround(int c0,int c1,int r0,int r1){
    if(!enhancedGraphics||currentMap!=0||g.weatherClock<34||g.weatherClock>=122)return;
    float wet=1.0f-fxSmooth(103,122,g.weatherClock);
    for(int r=r0;r<r1;r++)for(int c=c0;c<c1;c++){
        char t=MAPS[currentMap][r][c];if(t!='='&&t!='s')continue;
        u32 seed=fxPuddleSeed(c,r);
        if((seed&255)>43)continue;
        u32 shape=fxMixHash(seed^0xce81a35du),offset=fxMixHash(seed^0x66f9e2bdu);
        float rx=3.0f+fxUnit(shape)*5.1f,ry=2.0f+fxUnit(shape>>16)*4.4f;
        if(t=='s'){rx*=.78f;ry*=.87f;}
        float cx=c*20+rx+1+fxUnit(offset)*(18-2*rx),cy=r*20+ry+1+fxUnit(offset>>16)*(18-2*ry);
        float a=fxUnit(fxMixHash(seed^0xa7348b9du))*PI_F,cs=cosf(a),sn=sinf(a);
        // Limit the rotated outline to its own road tile, even at arbitrary
        // orientations, so puddles cannot appear across walls or in interiors.
        float vx[8],vy[8],shift=fxPlane(.146f);
        for(int k=0;k<8;k++){
            float scale=.69f+.31f*fxUnit(fxMixHash(shape+(u32)k*0x9e3779b1u));
            float x=fxPuddleRing[k][0]*rx*scale,y=fxPuddleRing[k][1]*ry*scale;
            vx[k]=clampf(cx+x*cs-y*sn,c*20+1,c*20+19)+shift;
            vy[k]=clampf(cy+x*sn+y*cs,r*20+1,r*20+19);
        }
        u32 center=C2D_Color32(71,112,146,(int)(116*wet));
        u32 rim=C2D_Color32(17,32,48,(int)(84*wet));
        for(int k=0;k<8;k++)C2D_DrawTriangle(cx+shift,cy,center,vx[k],vy[k],rim,vx[(k+1)&7],vy[(k+1)&7],rim,.146f);
        // Shimmering specular glints vary in offset, direction and length.
        float phase=fmodf(g.runTime*(.8f+.9f*fxUnit(seed>>16))+fxUnit(seed),1.0f);
        float sh=(.5f+.5f*sinf(phase*2*PI_F))*wet;
        float len=1.3f+rx*.42f,ox=(fxUnit(offset>>7)-.5f)*rx*.55f,oy=(fxUnit(shape>>6)-.5f)*ry*.55f;
        u32 sheen=C2D_Color32(193,222,232,(int)(65+58*sh)*wet),fade=C2D_Color32(193,222,232,0);
        C2D_DrawLine(cx+ox-len*cs,cy+oy-len*sn,fade,cx+ox,cy+oy,sheen,1,.147f);
        C2D_DrawLine(cx+ox,cy+oy,sheen,cx+ox+len*cs,cy+oy+len*sn,fade,1,.147f);
        // A broken, expanding ring, only on some puddles and during rain.
        if(g.weatherClock<102&&((seed>>8)&3)==0){
            float radius=fminf(rx,ry)*(.22f+.6f*phase);
            u32 rain=C2D_Color32(186,220,234,(int)(72*(1-phase)*wet));
            for(int k=0;k<8;k+=2)
                C2D_DrawLine(cx+radius*fxPuddleRing[k][0],cy+radius*.7f*fxPuddleRing[k][1],rain,
                    cx+radius*fxPuddleRing[(k+1)&7][0],cy+radius*.7f*fxPuddleRing[(k+1)&7][1],rain,.65f,.148f);
        }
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
