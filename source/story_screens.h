/* Story terminals and original blood-red pixel lettering.
 * The death screen is always rendered before any score-entry keyboard. */
static const struct {char ch;unsigned char r[7];} deathGlyphs[]={
 {'A',{14,17,17,31,17,17,17}}, {'E',{31,16,16,30,16,16,31}},
 {'G',{14,17,16,23,17,17,14}}, {'H',{17,17,17,31,17,17,17}},
 {'I',{31,4,4,4,4,4,31}}, {'M',{17,27,21,21,17,17,17}},
 {'N',{17,25,21,19,17,17,17}}, {'O',{14,17,17,17,17,17,14}},
 {'R',{30,17,17,30,20,18,17}}, {'S',{15,16,16,14,1,1,30}},
 {'T',{31,4,4,4,4,4,4}}, {'U',{17,17,17,17,17,17,14}},
 {'W',{17,17,17,21,21,27,17}}, {'Y',{17,17,10,4,4,4,4}}
};
static const unsigned char *deathGlyph(char ch){
    for(unsigned i=0;i<sizeof deathGlyphs/sizeof deathGlyphs[0];i++)
        if(deathGlyphs[i].ch==ch)return deathGlyphs[i].r;
    return NULL;
}
static void deathLine(const char *s,float y,float scale,float reveal){
    int n=(int)strlen(s);float x=(TOP_W-(n*6-1)*scale)*.5f;
    int red=(int)(201*reveal),green=(int)(28*reveal),blue=(int)(34*reveal);
    for(int i=0;i<n;i++){
        const unsigned char *glyph=deathGlyph(s[i]);if(!glyph)continue;
        float gx=x+i*6*scale;
        for(int row=0;row<7;row++){
            int col=0;
            while(col<5){
                if(!(glyph[row]&(16>>col))){col++;continue;}
                int start=col;while(col<5&&(glyph[row]&(16>>col)))col++;
                C2D_DrawRectSolid(gx+start*scale+1,y+row*scale+2,.2f,(col-start)*scale,scale,C2D_Color32((int)(65*reveal),0,5,255));
                C2D_DrawRectSolid(gx+start*scale,y+row*scale,.3f,(col-start)*scale,scale,
                    C2D_Color32(red-(int)(row*3*reveal),green,blue,255));
                if(row==0||row==1)C2D_DrawRectSolid(gx+start*scale,y+row*scale,.31f,(col-start)*scale,1,
                    C2D_Color32((int)(238*reveal),(int)(53*reveal),(int)(50*reveal),255));
            }
        }
        if(!combatEffectsEnabled)continue;
        // A few attached, tapered blood drips, deterministic per letter. The
        // wording remains legible, and the black background stays uncluttered.
        for(int col=0;col<5;col++){
            if((i*11+col*7)%9>2)continue;
            int last=-1;for(int row=0;row<7;row++)if(glyph[row]&(16>>col))last=row;
            if(last<0)continue;
            float drip=(2+((i*17+col*3)%7))*clampf((g.deathTime-.35f)/1.2f,0,1);
            if(drip<.5f)continue;
            float dx=gx+col*scale+scale*.3f,dy=y+(last+1)*scale-.5f;
            C2D_DrawRectangle(dx,dy,.32f,scale*.42f,drip,C2D_Color32(red,10,14,255),C2D_Color32(red,10,14,255),
                C2D_Color32(54,3,8,(int)(190*reveal)),C2D_Color32(54,3,8,(int)(190*reveal)));
        }
    }
}
static void drawDeathScreen(void){
    C2D_DrawRectSolid(0,0,.1f,TOP_W,TOP_H,C2D_Color32(0,0,0,255));
    float reveal=clampf(g.deathTime/.65f,0,1);
    deathLine("MAY YOU REST",83,4.0f,reveal);
    deathLine("WITH TUNG TUNG",128,4.0f,reveal);
}
static void drawLoreRecord(int i,const char *footer){
    if(i<0||i>=LORE_LOG_COUNT)return;
    const GzLog *log=loreLog(i);
    C2D_DrawRectSolid(0,0,.1f,TOP_W,TOP_H,C2D_Color32(9,18,20,255));
    C2D_DrawRectSolid(12,14,.15f,376,212,C2D_Color32(22,38,39,255));
    C2D_DrawRectSolid(14,16,.16f,372,26,C2D_Color32(47,67,62,255));
    C2D_DrawRectSolid(14,42,.17f,372,2,C2D_Color32(164,175,105,255));
    char source[80];int map=loreMapForIndex(i);snprintf(source,sizeof source,"%s / RECOVERED %s",loreMapName(map),map==0?"NOTE":"RECORD");
    drawText(source,23,21,pixelFontReady?.60f:.53f,C2D_Color32(205,217,168,255));
    drawText(log->title,27,54,.60f,C2D_Color32(238,199,113,255));
    if(pixelFontReady){
        // Reflow the original notes at crisp 2x pixel size, without losing
        // any text. Seven 17-pixel rows fit above the return prompt.
        char paragraph[400]="",line[80]="",next[80];
        for(int n=0;n<6&&log->line[n];n++){
            size_t used=strlen(paragraph);
            snprintf(paragraph+used,sizeof paragraph-used,"%s%s",n?" ":"",log->line[n]);
        }
        int row=0;
        for(char *word=strtok(paragraph," ");word;word=strtok(NULL," ")){
            snprintf(next,sizeof next,"%s%s%s",line,*line?" ":"",word);
            if(*line&&pixelTextWidth(next,.60f)>348){
                drawText(line,26,80+row++*17,.60f,C2D_Color32(210,228,204,255));
                snprintf(line,sizeof line,"%s",word);
            }else snprintf(line,sizeof line,"%s",next);
        }
        if(*line)drawText(line,26,80+row*17,.60f,C2D_Color32(210,228,204,255));
    }else for(int n=0;n<6&&log->line[n];n++)
        drawText(log->line[n],26,82+n*20,.52f,C2D_Color32(210,228,204,255));
    drawText(footer,28,210,.42f,C2D_Color32(160,188,160,255));
}
static void drawLoreScreen(void){drawLoreRecord(g.loreSelected,"A / B : RETURN");}
static void drawStoryBottom(void){
    C2D_DrawRectSolid(0,0,.1f,320,240,C2D_Color32(0,0,0,255));
    if(g.state==ST_DEATH){
        if(g.deathTime>=1.25f)drawText("A: CONTINUE",112,212,.42f,C2D_Color32(133,75,76,255));
        return;
    }
    C2D_DrawRectSolid(10,12,.2f,300,215,C2D_Color32(17,31,34,255));
    int noteMap=loreMapForIndex(g.loreSelected);
    drawText(noteMap==0?"RECOVERED NOTES":"FIELD TERMINAL",24,22,.75f,C2D_Color32(201,220,194,255));
    int start=loreStartForMap(noteMap);
    int read=archivedLevelCount(noteMap),count=loreCountForMap(noteMap);
    char status[32];snprintf(status,sizeof status,"RECOVERED %d / %d",read,count);
    drawText(status,25,58,.6f,C2D_Color32(237,196,110,255));
    int first=(g.loreSelected-start)/5*5;
    for(int i=first;i<first+5&&i<count;i++){
        int row=i-first;
        bool found=archivedLog(start+i);
        C2D_DrawRectSolid(25,88+row*21,.25f,12,12,found?C2D_Color32(115,191,143,255):C2D_Color32(58,74,71,255));
        drawText(found?loreLog(start+i)->title:"UNRECOVERED RECORD",43,86+row*21,pixelFontReady?.60f:.41f,C2D_Color32(190,209,182,255));
    }
    drawText("A / B / START: CLOSE",25,206,.44f,C2D_Color32(236,193,109,255));
}
