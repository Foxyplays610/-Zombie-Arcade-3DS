#pragma once
/* Permanent campaign map/route IDs. Keep these IDs stable when adding locations.
 * Artwork coordinates are native 400x240 screen coordinates, independent of
 * the local gameplay/collision grids. Level-select visits do NOT mark routes. */
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#define TRAVEL_MAP_CAPACITY 32
#define TRAVEL_NO_LOCATION 255
// Preserve the earlier v72 direct journey without claiming new forest travel.
#define TRAVEL_RETIRED_DIRECT_LEG 4
typedef struct {uint32_t visited,traversed;unsigned char last;} TravelArchive;
typedef struct {short x,y;} TravelPoint;
typedef struct {int map;TravelPoint marker;const char *name;} TravelPlace;
typedef struct {int id,from,to;const TravelPoint *points;unsigned count;} TravelLeg;
static const TravelPlace travelerPlaces[]={
    {0,{52,161},"OUTSKIRTS"},
    {HIGHWAY_MAP,{145,174},"THE HIGHWAY"},
    {1,{249,161},"ABANDONED YARD"},
    {DIRT_ROAD_MAP,{235,111},"THE DIRT ROAD"},
    {2,{236,55},"GROUND ZERO"},
    {FOREST_MAP,{304,59},"THE FOREST"},
    {3,{356,55},"HOLLOW CATHEDRAL"},
    {DUNGEON_MAP,{358,109},"THE DUNGEON"}
};
/* Split each physical transit road into separately traveled halves. */
static const TravelPoint highwayWest[]={{74,171},{81,169},{90,165},{98,164},{106,166},{115,170},{124,174},{135,175},{145,174}};
static const TravelPoint highwayEast[]={{145,174},{156,175},{168,177},{176,177},{183,174},{190,170},{198,168},{205,169},{214,170}};
static const TravelPoint dirtSouth[]={{214,170},{216,164},{216,158},{221,155},{227,152},{231,147},{232,141},{229,136},{223,132},{220,127},{222,121},{228,118},{234,115},{235,111}};
static const TravelPoint dirtNorth[]={{235,111},{232,107},{226,103},{225,98},{229,94},{237,90},{240,86},{238,81},{234,76},{234,73},{238,66},{237,62},{236,59}};
static const TravelPoint forestWest[]={{269,54},{279,54},{287,56},{295,59},{304,59}};
static const TravelPoint forestEast[]={{304,59},{313,55},{321,54},{328,56},{338,57},{348,57}};
static const TravelPoint dungeonPassage[]={{356,62},{356,82},{358,109}};
#define TRAVEL_LEG(id,a,b,p) {id,a,b,p,sizeof(p)/sizeof((p)[0])}
static const TravelLeg travelerLegs[]={
    TRAVEL_LEG(0,0,HIGHWAY_MAP,highwayWest),
    TRAVEL_LEG(1,HIGHWAY_MAP,1,highwayEast),
    TRAVEL_LEG(2,1,DIRT_ROAD_MAP,dirtSouth),
    TRAVEL_LEG(3,DIRT_ROAD_MAP,2,dirtNorth),
    TRAVEL_LEG(5,2,FOREST_MAP,forestWest),
    TRAVEL_LEG(6,FOREST_MAP,3,forestEast),
    TRAVEL_LEG(7,3,DUNGEON_MAP,dungeonPassage)
};
#undef TRAVEL_LEG
#define TRAVEL_PLACE_COUNT (sizeof travelerPlaces/sizeof travelerPlaces[0])
#define TRAVEL_LEG_COUNT (sizeof travelerLegs/sizeof travelerLegs[0])
static inline TravelArchive travelEmpty(void){return (TravelArchive){0,0,TRAVEL_NO_LOCATION};}
static inline const TravelPlace *travelPlace(int map){
    for(unsigned i=0;i<TRAVEL_PLACE_COUNT;i++)if(travelerPlaces[i].map==map)return &travelerPlaces[i];
    return NULL;
}
static inline bool travelVisited(const TravelArchive *a,int map){return map>=0&&map<TRAVEL_MAP_CAPACITY&&(a->visited&(UINT32_C(1)<<map))!=0;}
static inline bool travelTraversed(const TravelArchive *a,int id){return id>=0&&id<TRAVEL_MAP_CAPACITY&&(a->traversed&(UINT32_C(1)<<id))!=0;}
static inline int travelVisitedCount(const TravelArchive *a){
    int n=0;for(unsigned i=0;i<TRAVEL_PLACE_COUNT;i++)n+=travelVisited(a,travelerPlaces[i].map);return n;
}
static inline int travelLegCount(const TravelArchive *a){
    int n=0;for(unsigned i=0;i<TRAVEL_LEG_COUNT;i++)n+=travelTraversed(a,travelerLegs[i].id);return n;
}
static inline bool travelVisit(TravelArchive *a,int map){
    if(map<0||map>=TRAVEL_MAP_CAPACITY||!travelPlace(map))return false;
    bool changed=!travelVisited(a,map)||a->last!=map;
    a->visited|=UINT32_C(1)<<map;a->last=(unsigned char)map;return changed;
}
static inline bool travelTransition(TravelArchive *a,int from,int to){
    for(unsigned i=0;i<TRAVEL_LEG_COUNT;i++){
        const TravelLeg *l=&travelerLegs[i];
        if(l->from!=from||l->to!=to)continue;
        (void)travelVisit(a,from);(void)travelVisit(a,to);
        a->traversed|=UINT32_C(1)<<l->id;return true;
    }
    return false;
}
/* Separate little-endian file, keeping all existing saves intact. */
static inline bool travelLoad(const char *path,TravelArchive *a){
    FILE *f=fopen(path,"rb");if(!f)return false;
    unsigned char data[13];bool ok=fread(data,1,sizeof data,f)==sizeof data&&fgetc(f)==EOF&&!memcmp(data,"ZT01",4);fclose(f);
    if(!ok)return false;
    TravelArchive n=travelEmpty();
    for(int k=0;k<4;k++){n.visited|=(uint32_t)data[4+k]<<(8*k);n.traversed|=(uint32_t)data[8+k]<<(8*k);}
    n.last=data[12];
    if(n.last!=TRAVEL_NO_LOCATION&&!travelVisited(&n,n.last))return false;
    if(n.last==TRAVEL_NO_LOCATION&&(n.visited||n.traversed))return false;
    for(unsigned i=0;i<TRAVEL_LEG_COUNT;i++)if(travelTraversed(&n,travelerLegs[i].id)&&
        (!travelVisited(&n,travelerLegs[i].from)||!travelVisited(&n,travelerLegs[i].to)))return false;
    if(travelTraversed(&n,TRAVEL_RETIRED_DIRECT_LEG)&&(!travelVisited(&n,2)||!travelVisited(&n,3)))return false;
    *a=n;return true;
}
static inline bool travelWrite(const char *path,const TravelArchive *a){
    unsigned char data[13]={'Z','T','0','1'};
    for(int k=0;k<4;k++){data[4+k]=(unsigned char)(a->visited>>(k*8));data[8+k]=(unsigned char)(a->traversed>>(k*8));}
    data[12]=a->last;
    FILE *f=fopen(path,"wb");if(!f)return false;
    bool ok=fwrite(data,1,sizeof data,f)==sizeof data;
    if(fclose(f)!=0)ok=false;
    return ok;
}
