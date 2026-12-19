/* One compact preview texture per 64 versions. */
static C3D_Tex legacyTexture[LEGACY_ATLAS_COUNT];
static Tex3DS_SubTexture legacySub[LEGACY_COUNT];
static bool legacyPageReady[LEGACY_ATLAS_COUNT],legacyArtReady=false;
static bool initLegacyArt(void){
    bool any=false;
    for(int page=0;page<LEGACY_ATLAS_COUNT;page++){
        const int width=legacyAtlasData[page].width,height=legacyAtlasData[page].height;
        Tex3DS_Texture sheet=Tex3DS_TextureImport(legacyAtlasData[page].data,legacyAtlasData[page].size,&legacyTexture[page],NULL,false);
        if(!sheet)continue;
        const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
        if(!whole||whole->width!=width||whole->height!=height){
            Tex3DS_TextureFree(sheet);C3D_TexDelete(&legacyTexture[page]);continue;
        }
        int cols=width/128,rows=height/64;
        float du=whole->right-whole->left,dv=whole->bottom-whole->top,stepX=1.f/cols,stepY=1.f/rows;
        for(int i=0;i<legacyAtlasData[page].count&&page*64+i<LEGACY_COUNT;i++){
            float x=(i%cols)*stepX,y=(i/cols)*stepY;
            legacySub[page*64+i]=(Tex3DS_SubTexture){.width=128,.height=64,.left=whole->left+du*x,.right=whole->left+du*(x+stepX),.top=whole->top+dv*y,.bottom=whole->top+dv*(y+stepY)};
        }
        Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&legacyTexture[page],GPU_NEAREST,GPU_NEAREST);
        C3D_TexSetWrap(&legacyTexture[page],GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
        legacyPageReady[page]=true;any=true;
    }
    return any;
}
static void freeLegacyArt(void){
    for(int i=0;i<LEGACY_ATLAS_COUNT;i++)if(legacyPageReady[i])C3D_TexDelete(&legacyTexture[i]);
}
static void drawLegacyTop(void){
    const LegacyEntry *e=&legacyEntries[legacySelection];
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169);
    char buf[64];C2D_DrawRectSolid(0,0,.01f,400,240,hudCol(13,24,31));
    snprintf(buf,sizeof buf,"VERSION %.1f",legacyDisplayVersion(legacySelection));
    indexCenter(buf,5,390,7,.79f,gold);
    indexCenter(e->title,5,390,26,.46f,white);
    hudPanel(7,42,386,178,false);
    int page=legacySelection/64;
    if(legacyArtReady&&page<LEGACY_ATLAS_COUNT&&legacyPageReady[page]){
        C2D_Image im={.tex=&legacyTexture[page],.subtex=&legacySub[legacySelection]};
        C2D_DrawImageAt(im,24,43,.35f,NULL,2.75f,2.75f);
    }else indexCenter("PREVIEW UNAVAILABLE",7,386,119,.58f,muted);
    indexCenter("HISTORICAL RECONSTRUCTION",5,390,224,.36f,muted);
}
static void drawLegacyBottom(void){
    const LegacyEntry *e=&legacyEntries[legacySelection];
    u32 gold=hudCol(244,194,109),white=hudCol(220,225,208),muted=hudCol(147,169,169);
    char buf[96];
    hudPanel(5,7,310,31,false);drawText("LEGACY",13,14,.79f,gold);
    snprintf(buf,sizeof buf,"%d / %d",legacySelection+1,LEGACY_COUNT);drawText(buf,244,16,.46f,white);
    hudPanel(5,42,310,80,true);snprintf(buf,sizeof buf,"V%.1f / %s",legacyDisplayVersion(legacySelection),e->title);
    drawText(buf,13,47,.49f,gold);
    // Wrap at measured native font width instead of relying on character count.
    char desc[256],line[128]="",next[128];snprintf(desc,sizeof desc,"%s",e->description);
    float scale=pixelFontReady?.46f:.40f;int row=0;
    for(char *word=strtok(desc," ");word;word=strtok(NULL," ")){
        snprintf(next,sizeof next,"%s%s%s",line,*line?" ":"",word);
        float width=pixelFontReady?pixelTextWidth(next,scale):strlen(next)*6.f;
        if(*line&&width>286){drawText(line,13,64+row++*12,scale,white);snprintf(line,sizeof line,"%s",word);}
        else snprintf(line,sizeof line,"%s",next);
    }
    if(*line)drawText(line,13,64+row*12,scale,white);
    snprintf(buf,sizeof buf,"CHANGE: %s",e->commit);drawText(buf,13,110,.31f,muted);
    hudPanel(5,126,153,30,legacySelection>0);hudPanel(162,126,153,30,legacySelection<LEGACY_COUNT-1);
    snprintf(buf,sizeof buf,"< V%.1f",legacyDisplayVersion(legacyStep(legacySelection,-1)));indexCenter(legacySelection>0?buf:"FIRST VERSION",5,153,134,.49f,legacySelection>0?gold:muted);
    snprintf(buf,sizeof buf,"V%.1f >",legacyDisplayVersion(legacyStep(legacySelection,1)));indexCenter(legacySelection<LEGACY_COUNT-1?buf:"LATEST VERSION",162,153,134,.49f,legacySelection<LEGACY_COUNT-1?gold:muted);
    const char *labels[4]={"X: FIRST","L: -10","R: +10","Y: LAST"};
    for(int k=0;k<4;k++){hudPanel(5+k*78,162,75,28,false);indexCenter(labels[k],5+k*78,75,170,.36f,white);}
    contextBackButton("B: BACK TO CONTEXT");
}
