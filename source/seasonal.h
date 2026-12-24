/* Calendar-only cosmetic events. No dependency on simulation or RNG. */
#pragma once
#include <stdio.h>
typedef enum { SEASON_NONE, SEASON_CHRISTMAS, SEASON_NEW_YEAR, SEASON_VALENTINE,
    SEASON_ST_PATRICK, SEASON_EASTER, SEASON_INDEPENDENCE, SEASON_HALLOWEEN,
    SEASON_THANKSGIVING, SEASON_THEME_COUNT } SeasonTheme;
enum { SEASON_AUTO=0, SEASON_DISABLED=1, SEASON_MODE_COUNT=SEASON_THEME_COUNT+1 };
static const char *const seasonNames[SEASON_THEME_COUNT]={
    "NONE","CHRISTMAS","NEW YEAR","VALENTINE","ST. PATRICK","EASTER","INDEPENDENCE","HALLOWEEN","THANKSGIVING"
};
static int seasonLeap(int y){return y%4==0&&(y%100!=0||y%400==0);}
static int seasonMonthDays(int y,int m){
    static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return m>=1&&m<=12?days[m-1]+(m==2&&seasonLeap(y)):0;
}
static int seasonOrdinal(int y,int m,int d){
    for(int i=1;i<m;i++)d+=seasonMonthDays(y,i);
    return d;
}
static int seasonWeekday(int y,int m,int d){
    static const int offsets[]={0,3,2,5,0,3,5,1,4,6,2,4};
    if(m<3)y--;
    return (y+y/4-y/100+y/400+offsets[m-1]+d)%7;
}
static int seasonEaster(int y){
    /* Gregorian computus, Western Easter. */
    int a=y%19,b=y/100,c=y%100,d=b/4,e=b%4,f=(b+8)/25,g=(b-f+1)/3;
    int h=(19*a+b-d-g+15)%30,i=c/4,k=c%4,l=(32+2*e+2*i-h-k)%7,m=(a+11*h+22*l)/451;
    int n=h+l-7*m+114;
    return seasonOrdinal(y,n/31,n%31+1);
}
static inline SeasonTheme seasonForDate(int y,int m,int d){
    if(y<1900||y>9999||d<1||d>seasonMonthDays(y,m))return SEASON_NONE;
    if((m==12&&d==31)||(m==1&&d<=2))return SEASON_NEW_YEAR;
    if(m==12)return SEASON_CHRISTMAS;
    if(m==2&&d>=7&&d<=14)return SEASON_VALENTINE;
    if(m==3&&d>=10&&d<=17)return SEASON_ST_PATRICK;
    int easter=seasonEaster(y),today=seasonOrdinal(y,m,d);
    if(today>=easter-7&&today<=easter+1)return SEASON_EASTER;
    if(m==7&&d<=4)return SEASON_INDEPENDENCE;
    if(m==10)return SEASON_HALLOWEEN;
    if(m==11){int thanksgiving=22+(4-seasonWeekday(y,11,22)+7)%7;
        if(d>=thanksgiving-7&&d<=thanksgiving)return SEASON_THANKSGIVING;}
    return SEASON_NONE;
}
static inline SeasonTheme seasonResolve(int mode,SeasonTheme calendar){
    if(mode==SEASON_AUTO)return calendar>=SEASON_NONE&&calendar<SEASON_THEME_COUNT?calendar:SEASON_NONE;
    return mode>=2&&mode<SEASON_MODE_COUNT?(SeasonTheme)(mode-1):SEASON_NONE;
}
static inline const char *seasonModeName(int mode){
    return mode==SEASON_AUTO?"AUTOMATIC":mode==SEASON_DISABLED?"DISABLED":seasonNames[seasonResolve(mode,SEASON_NONE)];
}
static inline int seasonPrefLoad(const char *path){
    FILE *f=fopen(path,"rb");if(!f)return SEASON_AUTO;
    int v=fgetc(f),extra=fgetc(f);fclose(f);
    return v>=0&&v<SEASON_MODE_COUNT&&extra==EOF?v:SEASON_AUTO;
}
static inline int seasonPrefSave(const char *path,int mode){
    if(mode<0||mode>=SEASON_MODE_COUNT)return 0;
    FILE *f=fopen(path,"wb");if(!f)return 0;
    int ok=fputc(mode,f)!=EOF;return fclose(f)==0&&ok;
}
