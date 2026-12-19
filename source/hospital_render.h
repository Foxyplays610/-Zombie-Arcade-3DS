/* One compact atlas; the same footprint is used for hospital collision and art. */
static C3D_Tex hospitalTexture;
static Tex3DS_SubTexture hospitalSub[4][16];
static bool hospitalArtReady=false;
static bool initHospitalArt(void){
    Tex3DS_Texture sheet=Tex3DS_TextureImport(hospitalTextureData,sizeof(hospitalTextureData),&hospitalTexture,NULL,false);
    if(!sheet)return false;
    const Tex3DS_SubTexture *whole=Tex3DS_GetSubTexture(sheet,0);
    if(!whole||whole->width!=256||whole->height!=256){Tex3DS_TextureFree(sheet);C3D_TexDelete(&hospitalTexture);return false;}
    float du=whole->right-whole->left,dv=whole->bottom-whole->top;
    for(int grade=0;grade<4;grade++)for(int i=0;i<16;i++){
        float ox=((grade%2)*4+i%4)/8.f,oy=((grade/2)*4+i/4)/8.f;
        hospitalSub[grade][i]=(Tex3DS_SubTexture){.width=32,.height=32,.left=whole->left+du*ox,.right=whole->left+du*(ox+.125f),.top=whole->top+dv*oy,.bottom=whole->top+dv*(oy+.125f)};
    }
    Tex3DS_TextureFree(sheet);C3D_TexSetFilter(&hospitalTexture,GPU_NEAREST,GPU_NEAREST);C3D_TexSetWrap(&hospitalTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);return true;
}
static void hospitalGradeDraw(int grade,int id,float x,float y,float z,const C2D_ImageTint *tint){
    C2D_Image im={.tex=&hospitalTexture,.subtex=&hospitalSub[fxGrade(grade)][id]};
    C2D_DrawImageAt(im,x,y,z,tint,20.f/32,20.f/32);
}
static void hospitalDraw(int id,float x,float y,float z){
    if(fxGrade(lightA)==fxGrade(lightB)||lightMix<.01f){hospitalGradeDraw(lightA,id,x,y,z,NULL);return;}
    if(lightMix>.99f){hospitalGradeDraw(lightB,id,x,y,z,NULL);return;}
    C2D_ImageTint tint;C2D_AlphaImageTint(&tint,lightMix);
    hospitalGradeDraw(lightA,id,x,y,z,NULL);hospitalGradeDraw(lightB,id,x,y,z+.0002f,&tint);
}
static int hospitalTile(int c,int r,char t){
    if(!hospitalInside(c,r))return -1;
    int local=hospitalUpperRow(r)?r-HOSP_OFFSET:r;
    if(t=='#'&&c==63&&local==HOSP_Y0)return 11;
    switch(t){case 'h':case 'p':return (r+c)&1;case '#':return 2;case 'W':return 3;case 'b':return 4;case 'f':return 5;case 'd':return 6;case 'S':return 7;case 'u':return 8;case 'w':return 9;case 'D':return 10;default:return -1;}
}
static void drawOutskirtsPaper(float x,float y){
    if(hospitalArtReady)hospitalDraw(12,x,y,.25f);
    else{C2D_DrawRectSolid(x+5,y+4,.25f,10,13,C2D_Color32(233,218,169,255));C2D_DrawRectSolid(x+7,y+8,.26f,6,1,C2D_Color32(100,105,90,255));C2D_DrawRectSolid(x+7,y+11,.26f,6,1,C2D_Color32(100,105,90,255));}
}
