#include <assert.h>
#include <stdio.h>
#include "../source/seasonal.h"
int main(int argc,char **argv){
    assert(argc==2);
    assert(seasonForDate(2026,12,23)==SEASON_CHRISTMAS);
    assert(seasonForDate(2026,12,30)==SEASON_CHRISTMAS);
    assert(seasonForDate(2026,12,31)==SEASON_NEW_YEAR);
    assert(seasonForDate(2027,1,2)==SEASON_NEW_YEAR);
    assert(seasonForDate(2027,1,3)==SEASON_NONE);
    assert(seasonForDate(2027,2,6)==SEASON_NONE);
    assert(seasonForDate(2027,2,7)==SEASON_VALENTINE);
    assert(seasonForDate(2027,2,14)==SEASON_VALENTINE);
    assert(seasonForDate(2027,2,15)==SEASON_NONE);
    assert(seasonForDate(2027,3,17)==SEASON_ST_PATRICK);
    assert(seasonForDate(2027,3,20)==SEASON_NONE);
    assert(seasonForDate(2027,3,21)==SEASON_EASTER);
    assert(seasonForDate(2027,3,29)==SEASON_EASTER);
    assert(seasonForDate(2027,3,30)==SEASON_NONE);
    assert(seasonForDate(2026,3,29)==SEASON_EASTER);
    assert(seasonForDate(2026,4,6)==SEASON_EASTER);
    assert(seasonForDate(2026,4,7)==SEASON_NONE);
    assert(seasonForDate(2026,7,4)==SEASON_INDEPENDENCE);
    assert(seasonForDate(2026,7,5)==SEASON_NONE);
    assert(seasonForDate(2026,10,1)==SEASON_HALLOWEEN);
    assert(seasonForDate(2026,10,31)==SEASON_HALLOWEEN);
    assert(seasonForDate(2026,11,1)==SEASON_NONE);
    assert(seasonForDate(2026,11,18)==SEASON_NONE);
    assert(seasonForDate(2026,11,19)==SEASON_THANKSGIVING);
    assert(seasonForDate(2026,11,26)==SEASON_THANKSGIVING);
    assert(seasonForDate(2026,11,27)==SEASON_NONE);
    assert(seasonForDate(2027,11,25)==SEASON_THANKSGIVING);
    assert(seasonForDate(2100,2,29)==SEASON_NONE);
    assert(seasonMonthDays(2000,2)==29);
    assert(seasonForDate(2026,13,1)==SEASON_NONE);
    assert(seasonForDate(2026,3,0)==SEASON_NONE);
    for(int y=1900;y<=2400;y++){
        int e=seasonEaster(y);
        assert(e>=seasonOrdinal(y,3,22)&&e<=seasonOrdinal(y,4,25));
        int thanksgiving=0;
        for(int d=22;d<=28;d++)if(seasonForDate(y,11,d)==SEASON_THANKSGIVING)thanksgiving=d;
        assert(thanksgiving>=22&&seasonWeekday(y,11,thanksgiving)==4);
        for(int m=1;m<=12;m++)for(int d=1;d<=seasonMonthDays(y,m);d++){
            SeasonTheme t=seasonForDate(y,m,d);assert(t>=SEASON_NONE&&t<SEASON_THEME_COUNT);
        }
    }
    remove(argv[1]);assert(seasonPrefLoad(argv[1])==SEASON_AUTO);
    for(int mode=0;mode<SEASON_MODE_COUNT;mode++){
        assert(seasonPrefSave(argv[1],mode)&&seasonPrefLoad(argv[1])==mode);
        assert(seasonModeName(mode)[0]);
        for(int t=0;t<SEASON_THEME_COUNT;t++)assert((int)seasonResolve(mode,t)==(mode==0?t:mode-1));
    }
    FILE *f=fopen(argv[1],"wb");assert(f);fputc(255,f);fclose(f);assert(seasonPrefLoad(argv[1])==SEASON_AUTO);
    f=fopen(argv[1],"wb");assert(f);fputc(2,f);fputc(3,f);fclose(f);assert(seasonPrefLoad(argv[1])==SEASON_AUTO);
    remove(argv[1]);
    puts("Holiday tests passed: date boundaries, 501 calendar years, manual modes, disabled, preference round trip and malformed saves.");
}
