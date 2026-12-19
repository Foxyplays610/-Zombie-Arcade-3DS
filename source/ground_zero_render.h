/* Original Ground Zero atlas: 16 tiles/sprites in each of four lighting
 * quadrants. Like the yard atlas, all artwork uses the actual collision tiles. */
static C3D_Tex gzTexture;
static Tex3DS_SubTexture gzSub[4][16];
static bool gzArtReady=false;
static bool initGroundZeroArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(groundZeroTextureData,sizeof(groundZeroTextureData),&gzTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=256||whole->height!=256){
        Tex3DS_TextureFree(sheet);C3D_TexDelete(&gzTexture);return false;
    }
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int grade=0;grade<4;grade++)for(int i=0;i<16;i++){
        float ox=(float)((grade%2)*4+i%4)/8,oy=(float)((grade/2)*4+i/4)/8;
        gzSub[grade][i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*ox,.right=whole->left+du*(ox+.125f),.top=whole->top+dv*oy,.bottom=whole->top+dv*(oy+.125f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&gzTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&gzTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
static void gzGradeDraw(int grade,int id,float x,float y,float z,float size,const C2D_ImageTint *tint){
    C2D_Image im={.tex=&gzTexture,.subtex=&gzSub[fxGrade(grade)][id]};
    C2D_DrawImageAt(im,x,y,z,tint,size/32,size/32);
}
static void gzDraw(int id,float x,float y,float z,float size,const C2D_ImageTint *tint){
    if(tint){gzGradeDraw(lightMix<.5f?lightA:lightB,id,x,y,z,size,tint);return;}
    if(fxGrade(lightA)==fxGrade(lightB)||lightMix<.01f){gzGradeDraw(lightA,id,x,y,z,size,NULL);return;}
    if(lightMix>.99f){gzGradeDraw(lightB,id,x,y,z,size,NULL);return;}
    C2D_ImageTint tr;C2D_AlphaImageTint(&tr,lightMix);
    gzGradeDraw(lightA,id,x,y,z,size,NULL);gzGradeDraw(lightB,id,x,y,z+.0002f,size,&tr);
}
static int gzTile(char t){
    switch(t){
    case 'k':case '.':return 0;case 'j':return 1;case 'l':return 2;case 'q':case 'V':return 3;
    case '#':return 4;case 'W':return 5;case 'M':return 6;case 'n':return 7;case 'N':return 8;
    case 'O':return 9;case 'H':case 'S':return 10;case 'L':return 11;case 'F':return 12;
    case 'D':return 13;case 'A':return secretRoomOpen?13:4;case 'Y':return 2;
    default:return -1;
    }
}
static bool gzIsMutant(ZombieKind k){return k==Z_LEECH||k==Z_HUSK;}
static void gzDrawMutant(ZombieKind k,float x,float y,float z,float size,const C2D_ImageTint *tint){
    gzDraw(k==Z_LEECH?14:15,x-size*.5f,y-size*.5f-2,z,size,tint);
}
static void gzDrawCore(void){
    if(!onScreen(240,160,75))return;
    // Decorative, fictional sealed core silhouette entirely within the 4x4
    // solid N footprint (200..280,120..200). No new collision primitives.
    float x=240,y=160;
    C2D_DrawCircleSolid(x,y,.183f,37,C2D_Color32(23,34,40,255));
    C2D_DrawCircleSolid(x,y,.184f,34,C2D_Color32(117,139,132,255));
    C2D_DrawCircleSolid(x,y,.185f,31,C2D_Color32(46,63,69,255));
    C2D_DrawCircleSolid(x,y,.186f,26,C2D_Color32(86,110,104,255));
    C2D_DrawCircleSolid(x,y,.187f,21,C2D_Color32(28,46,43,255));
    C2D_DrawCircleSolid(x,y,.188f,17,C2D_Color32(58,101,74,255));
    C2D_DrawCircleSolid(x,y,.189f,12,C2D_Color32(98,152,91,255));
    C2D_DrawCircleSolid(x,y,.190f,7,C2D_Color32(151,185,110,255));
    for(int i=0;i<12;i++){
        float a=i*PI_F/6,dx=cosf(a),dy=sinf(a);
        C2D_DrawLine(x+dx*28,y+dy*28,C2D_Color32(37,50,55,255),x+dx*34,y+dy*34,C2D_Color32(178,184,151,255),2,.191f);
        if(i%3==0)C2D_DrawRectSolid(x+dx*24-1,y+dy*24-1,.192f,3,3,C2D_Color32(224,157,62,255));
    }
    // Slowly pulsing panel lights, dim during blackout.
    int a=powerOut()?25:100+(int)(45*sinf(g.runTime*2.5f));
    C2D_DrawCircleSolid(x,y,.193f,9,C2D_Color32(164,211,126,a));
}
static void gzDrawApparition(void){
    if(!secretRoomOpen||!onScreen(970,130,35)||fxNightZombieSight(970,130)<.015f)return;
    float x=970,y=130+sinf(g.runTime*1.8f)*2;
    // Render the approved Tung Tung sprite without changing the archive gate,
    // collision, or visibility logic. Retain the old silhouette if art fails.
    if(divineArtReady){
        if(enhancedGraphics)fxRadial(x,y,25,25,.31f,181,214,183,45);
        C2D_ImageTint tint;C2D_AlphaImageTint(&tint,.76f+.08f*sinf(g.runTime*1.2f));
        divineDraw(0,x-20,y-25,.33f,40,&tint);
        return;
    }
    int pulse=125+(int)(24*sinf(g.runTime*1.2f));u32 pale=C2D_Color32(205,222,193,pulse);
    if(enhancedGraphics)fxRadial(x,y,25,25,.31f,181,214,183,50);
    for(int side=-1;side<=1;side+=2){
        for(int k=0;k<5;k++){
            float wx=x+side*(6+k*2);
            C2D_DrawRectSolid(wx-1,y-9+k*1.5f,.32f,2,13-k*1.4f,pale);
        }
    }
    C2D_DrawRectSolid(x-3,y-7,.33f,6,7,pale);
    C2D_DrawRectSolid(x-4,y,.33f,8,12,pale);
    C2D_DrawRectSolid(x-6,y+10,.33f,12,3,C2D_Color32(174,199,170,pulse));
    C2D_DrawLine(x-5,y-10,C2D_Color32(245,218,138,pulse),x+5,y-10,C2D_Color32(245,218,138,pulse),1.5f,.34f);
}
static void gzDrawLabels(void){
    const struct {int c,r,w;const char *name;} signs[]={
        {3,2,121,"CONTAINMENT"},{35,2,127,"RESEARCH / CONTROL"},{3,33,145,"DECONTAMINATION"},
        {35,33,111,"SERVICE DEPOT"},{46,8,103,"ARCHIVE / LOCK"},{25,27,93,"INCIDENT LOG"}};
    for(int i=0;i<6;i++){
        if(i==4&&secretRoomOpen)continue;
        float x=signs[i].c*20,y=signs[i].r*20+2;
        if(!onScreen(x+signs[i].w*.5f,y+7,70))continue;
        C2D_DrawRectSolid(x,y,.22f,signs[i].w,15,C2D_Color32(29,44,47,245));
        C2D_DrawRectSolid(x,y,.23f,signs[i].w,2,C2D_Color32(194,166,79,255));
        drawText(signs[i].name,x+4,y+2,.38f,C2D_Color32(230,216,169,255));
    }
    for(int i=0;i<GZ_LOG_COUNT;i++){
        if(gzLogs[i].archiveId==4&&!secretRoomOpen)continue;
        float x=gzLogs[i].c*20+10,y=gzLogs[i].r*20+10;
        if(onScreen(x,y,25)){
            u32 c=contextHas(&g.loreRead,gzLogs[i].archiveId)?C2D_Color32(104,173,153,255):C2D_Color32(247,205,102,255);
            C2D_DrawRectSolid(x-3,y-9,.25f,6,3,c);
            C2D_DrawRectSolid(x-1,y-10,.26f,2,1,c);
        }
    }
    if(secretRoomOpen&&!g.secretClaimed&&onScreen(1010,110,30)){
        if(artReady)artDraw(ART_CRATE,1000,100,.3f,20,20,NULL);
        else C2D_DrawRectSolid(1001,101,.3f,18,18,C2D_Color32(218,168,65,255));
    }
    gzDrawApparition();
}
