/* Four original forest terrain cells in each lighting quadrant. */
static C3D_Tex forestTexture;
static Tex3DS_SubTexture forestSub[4][4];
static bool forestArtReady=false;
static bool initForestArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(forestTextureData,sizeof(forestTextureData),&forestTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=128||whole->height!=128){
        Tex3DS_TextureFree(sheet);C3D_TexDelete(&forestTexture);return false;
    }
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int grade=0;grade<4;grade++)for(int i=0;i<4;i++){
        float ox=(float)((grade%2)*2+i%2)/4,oy=(float)((grade/2)*2+i/2)/4;
        forestSub[grade][i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*ox,.right=whole->left+du*(ox+.25f),.top=whole->top+dv*oy,.bottom=whole->top+dv*(oy+.25f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&forestTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&forestTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
static void forestGradeDraw(int grade,int id,float x,float y,float z,const C2D_ImageTint *tint){
    C2D_Image im={.tex=&forestTexture,.subtex=&forestSub[fxGrade(grade)][id]};
    C2D_DrawImageAt(im,x,y,z,tint,20.f/32,20.f/32);
}
static void drawForestTile(int col,int row,char tile){
    float x=col*20.f,y=row*20.f;
    int id=(tile==DIRT_TILE?2:0)+((col*31u+row*17u+col*row)%7>3);
    if(forestArtReady){
        if(fxGrade(lightA)==fxGrade(lightB)||lightMix<.01f)forestGradeDraw(lightA,id,x,y,.10f,NULL);
        else if(lightMix>.99f)forestGradeDraw(lightB,id,x,y,.10f,NULL);
        else {C2D_ImageTint tint;C2D_AlphaImageTint(&tint,lightMix);
            forestGradeDraw(lightA,id,x,y,.10f,NULL);forestGradeDraw(lightB,id,x,y,.1002f,&tint);}
    }else C2D_DrawRectSolid(x,y,.10f,20,20,id>=2?C2D_Color32(124,94,60,255):C2D_Color32(59,79,45,255));
}
