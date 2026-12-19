/* Four original dirt/puddle pixels cells in each lighting quadrant. */
static C3D_Tex dirtTexture;
static Tex3DS_SubTexture dirtSub[4][4];
static bool dirtArtReady=false;
static bool initDirtRoadArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(dirtRoadTextureData,sizeof(dirtRoadTextureData),&dirtTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=128||whole->height!=128){
        Tex3DS_TextureFree(sheet);C3D_TexDelete(&dirtTexture);return false;
    }
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int grade=0;grade<4;grade++)for(int i=0;i<4;i++){
        float ox=(float)((grade%2)*2+i%2)/4,oy=(float)((grade/2)*2+i/2)/4;
        dirtSub[grade][i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*ox,.right=whole->left+du*(ox+.25f),.top=whole->top+dv*oy,.bottom=whole->top+dv*(oy+.25f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&dirtTexture,GPU_NEAREST,GPU_NEAREST);
    C3D_TexSetWrap(&dirtTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
static void dirtGradeDraw(int grade,int id,float x,float y,float z,const C2D_ImageTint *tint){
    C2D_Image im={.tex=&dirtTexture,.subtex=&dirtSub[fxGrade(grade)][id]};
    C2D_DrawImageAt(im,x,y,z,tint,20.f/32,20.f/32);
}
static void drawDirtTile(int col,int row,char tile){
    float x=col*20.f,y=row*20.f;
    int delta=abs(col-dirtCenter(row));
    // Worn wheel tracks and scattered stones make the winding path distinct.
    int id=tile=='n'?3:delta==2?1:delta>=4?2:0;
    if(dirtArtReady){
        if(fxGrade(lightA)==fxGrade(lightB)||lightMix<.01f)dirtGradeDraw(lightA,id,x,y,.10f,NULL);
        else if(lightMix>.99f)dirtGradeDraw(lightB,id,x,y,.10f,NULL);
        else {C2D_ImageTint tint;C2D_AlphaImageTint(&tint,lightMix);
            dirtGradeDraw(lightA,id,x,y,.10f,NULL);dirtGradeDraw(lightB,id,x,y,.1002f,&tint);}
    }else {
        C2D_DrawRectSolid(x,y,.10f,20,20,C2D_Color32(126,93,62,255));
        if(tile=='n'){C2D_DrawRectSolid(x+1,y+1,.11f,18,18,C2D_Color32(54,113,65,255));
            C2D_DrawRectSolid(x+5,y+6,.12f,10,9,C2D_Color32(131,193,75,255));}
        else if(id==1)C2D_DrawRectSolid(x+7,y,.11f,5,20,C2D_Color32(90,67,48,255));
    }
    // A small luminous sheen identifies contaminated ground even in dim light.
    if(tile=='n')C2D_DrawRectSolid(x+5,y+7,.14f,4,1,C2D_Color32(185,223,102,150));
}
