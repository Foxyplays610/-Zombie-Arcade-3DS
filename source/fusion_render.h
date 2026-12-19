/* Lightweight original fusion sprites, warning markers and boss UI.
 * Same cameras, light grades and depth planes as the other actors. */
static C3D_Tex fusionTexture;
static Tex3DS_SubTexture fusionSub[4][FUSION_RECIPE_COUNT];
static bool fusionArtReady=false;
static bool initFusionArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(fusionTextureData,sizeof(fusionTextureData),&fusionTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=512||whole->height!=512){Tex3DS_TextureFree(sheet);C3D_TexDelete(&fusionTexture);return false;}
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int g0=0;g0<4;g0++)for(int i=0;i<FUSION_RECIPE_COUNT;i++){
        float x=(g0%2)*.5f+(i%8)*.0625f,y=(g0/2)*.5f+(i/8)*.0625f;
        fusionSub[g0][i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*x,.right=whole->left+du*(x+.0625f),.top=whole->top+dv*y,.bottom=whole->top+dv*(y+.0625f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&fusionTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&fusionTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
static void fusionGradeDraw(int grade,int i,float x,float y,float z,float size,const C2D_ImageTint *tint){
    C2D_Image image={.tex=&fusionTexture,.subtex=&fusionSub[fxGrade(grade)][i]};
    C2D_DrawImageAt(image,x,y,z,tint,size/32,size/32);
}
static void fusionDraw(int recipe,float x,float y,float z,float size,const C2D_ImageTint *tint){
    int i=recipe>=0&&recipe<FUSION_RECIPE_COUNT?recipe:0;
    if(tint){fusionGradeDraw(lightMix<.5f?lightA:lightB,i,x,y,z,size,tint);return;}
    if(fxGrade(lightA)==fxGrade(lightB)||lightMix<.01f){fusionGradeDraw(lightA,i,x,y,z,size,NULL);return;}
    if(lightMix>.99f){fusionGradeDraw(lightB,i,x,y,z,size,NULL);return;}
    C2D_ImageTint tr;C2D_AlphaImageTint(&tr,lightMix);
    fusionGradeDraw(lightA,i,x,y,z,size,NULL);fusionGradeDraw(lightB,i,x,y,z+.0002f,size,&tr);
}
static const float gzRing[12][2]={
    {1,0},{.866f,.5f},{.5f,.866f},{0,1},{-.5f,.866f},{-.866f,.5f},
    {-1,0},{-.866f,-.5f},{-.5f,-.866f},{0,-1},{.5f,-.866f},{.866f,-.5f}
};
static void gzWarningRing(float x,float y,float radius,u32 color,float z){
    for(int i=0;i<12;i++){
        int j=(i+1)%12;
        float ax=x+radius*gzRing[i][0],ay=y+radius*gzRing[i][1];
        float bx=x+radius*gzRing[j][0],by=y+radius*gzRing[j][1];
        // Don't paint threat markers through a solid enclosure.
        if(lineOfSight(x,y,ax,ay)&&lineOfSight(x,y,bx,by)&&!bulletHitsWall(ax,ay,bx,by))
            C2D_DrawLine(ax,ay,color,bx,by,color,1.6f,z);
    }
}
static void gzDrawFusionWorld(void){
    for(int p=0;p<GZ_POOL_COUNT;p++){
        FusionPool *f=&g.fusionPools[p];
        if(f->elapsed<=0&&f->flash<=0)continue;
        float x,y;gzPoolCenter(p,&x,&y);
        if(!onScreen(x,y,50)||!lineOfSight(g.px,g.py,x,y))continue;
        float charge=clampf(f->elapsed/GZ_FUSION_DELAY,0,1);
        int alpha=(int)(80+120*fmaxf(charge,f->flash/.85f));
        u32 color=C2D_Color32(154,235,95,alpha);
        fxRadial(x,y,22+charge*10,17+charge*8,.24f,144,228,89,alpha/2);
        gzWarningRing(x,y,15+charge*12,color,.26f);
        if(f->elapsed>0)drawText("FUSING",x-18,y-29,.35f,C2D_Color32(201,243,127,255));
    }
    for(int i=0;i<MAX_ZOMBIES;i++){
        Zombie *z=&g.zombies[i];
        if(!z->active||!gzIsFusion(z)||z->special==TITAN_IDLE||!onScreen(z->x,z->y,95)||!fxZombieVisible(z->x,z->y))continue;
        u32 color=C2D_Color32(243,183,82,210);
        if(z->special==TITAN_PULSE_WARN||z->special==TITAN_PULSE_RECOVER){
            float radius=gzPulseRadius(z);
            float r=z->special==TITAN_PULSE_WARN?radius:radius*(1-clampf(z->specialT/.60f,0,1));
            gzWarningRing(z->x,z->y,fmaxf(6,r),color,.295f);
            if(z->special==TITAN_PULSE_WARN)gzWarningRing(z->x,z->y,10+(radius-10)*(1-clampf(z->specialT/gzPulseWarn(z),0,1)),C2D_Color32(222,240,141,160),.296f);
        }else if(z->special==TITAN_DASH_WARN){
            float dx=cosf(z->specialAngle),dy=sinf(z->specialAngle);
            float reach=0;
            for(float d=4;d<=gzDashSpeed(z)*gzDashTime(z);d+=4){
                if(mapBlockedBody(z->x+dx*d,z->y+dy*d,7))break;
                reach=d;
            }
            for(float d=6;d<reach;d+=12){
                float e=fminf(d+7,reach);
                C2D_DrawLine(z->x+dx*d,z->y+dy*d,color,z->x+dx*e,z->y+dy*e,color,3,.296f);
            }
        }else if(z->special==TITAN_DASH){
            float dx=cosf(z->specialAngle),dy=sinf(z->specialAngle);
            float tx=z->x-dx*13,ty=z->y-dy*13;
            if(!bulletHitsWall(z->x,z->y,tx,ty))C2D_DrawLine(tx,ty,C2D_Color32(164,222,87,0),z->x,z->y,C2D_Color32(164,222,87,190),7,.295f);
        }
    }
}
static void gzDrawBossHud(void){
    if(currentMap==2&&g.fusionNotice>0){
        char notice[64];snprintf(notice,sizeof notice,"FUSION: %s",fusionDef(g.fusionNoticeRecipe)->name);
        C2D_DrawRectSolid(83,34,.72f,234,15,C2D_Color32(18,30,29,222));
        drawText(notice,pixelFontReady?(TOP_W-pixelTextWidth(notice,.42f))*.5f:94,38,.42f,C2D_Color32(209,238,131,255));
    }
    Zombie *target=NULL;float best=1e30f;
    for(int i=0;i<MAX_ZOMBIES;i++){
        Zombie *z=&g.zombies[i];
        if(!z->active||!z->boss||!onScreen(z->x,z->y,35)||!fxZombieVisible(z->x,z->y))continue;
        float d=dist2(z->x,z->y,g.px,g.py);
        if(!target||(z->kind==Z_TITAN&&target->kind!=Z_TITAN)||
           ((z->kind==Z_TITAN)==(target->kind==Z_TITAN)&&d<best)){target=z;best=d;}
    }
    if(!target)return;
    const bool titan=target->kind==Z_TITAN;
    const char *name=target->cultRank==5?"HIGH PRIEST":titan?"REACTOR TITAN":"BRUTE";
    const char *move=target->special==TITAN_PULSE_WARN?"PULSE":target->special==TITAN_DASH_WARN?"CHARGE":target->special==TITAN_DASH?"SURGE":NULL;
    float fraction=clampf((float)target->hp/fmaxf(1,target->maxHp),0,1);
    // Distinct industrial bar with containment-stripe terminals, segmented
    // dark interior, large boss name and numeric HP.
    C2D_DrawRectSolid(27,174,.72f,346,32,C2D_Color32(13,21,27,232));
    drawText(name,34,178,.60f,C2D_Color32(239,224,167,255));
    char hp[28];snprintf(hp,sizeof hp,"%d / %d HP",target->hp,target->maxHp);
    drawText(hp,pixelFontReady?365-pixelTextWidth(hp,.42f):285,181,.42f,C2D_Color32(232,230,210,255));
    if(titan&&move)drawText(move,217,181,.40f,C2D_Color32(242,184,95,255));
    C2D_DrawRectSolid(34,194,.73f,332,8,C2D_Color32(102,115,99,255));
    C2D_DrawRectSolid(36,196,.74f,328,4,C2D_Color32(45,51,54,255));
    if(fraction>0)C2D_DrawRectSolid(36,196,.75f,328*fraction,4,C2D_Color32(titan?170:205,titan?205:84,titan?80:72,255));
    for(int i=1;i<8;i++)C2D_DrawRectSolid(36+i*41,196,.76f,1,4,C2D_Color32(20,27,29,145));
}
