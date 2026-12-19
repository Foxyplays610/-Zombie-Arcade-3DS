/* Host test for stable route IDs, persistence and unvisited/visited semantics. */
#include <assert.h>
#include <stdlib.h>
#define HIGHWAY_MAP 4
#define DIRT_ROAD_MAP 5
#define FOREST_MAP 6
#define DUNGEON_MAP 7
#include "../source/traveler_map.h"
int main(void){
    const char *path="traveler_map_test.bin";
    remove(path);TravelArchive a=travelEmpty(),b=travelEmpty();
    assert(!travelLoad(path,&a)&&a.last==TRAVEL_NO_LOCATION);
    assert(travelVisitedCount(&a)==0&&travelLegCount(&a)==0);
    assert(!travelVisit(&a,-1)&&!travelVisit(&a,8)&&!travelVisit(&a,32));
    // Direct level select is a location visit, not travel along the roads.
    assert(travelVisit(&a,2)&&a.last==2&&travelVisitedCount(&a)==1&&travelLegCount(&a)==0);
    assert(!travelVisit(&a,2));assert(!travelTransition(&a,0,2));
    assert(travelWrite(path,&a)&&travelLoad(path,&b)&&b.visited==a.visited&&b.traversed==0&&b.last==2);
    // Every real transition adds exactly one travel leg. Midway markers
    // represent sublevels, rather than pretending the destination was reached.
    a=travelEmpty();assert(travelVisit(&a,0));
    const int trip[]={0,HIGHWAY_MAP,1,DIRT_ROAD_MAP,2,FOREST_MAP,3,DUNGEON_MAP};
    for(unsigned i=0;i<TRAVEL_LEG_COUNT;i++){
        assert(travelerLegs[i].id==(int)(i<4?i:i+1)&&travelerLegs[i].from==trip[i]&&travelerLegs[i].to==trip[i+1]);
        assert(travelTransition(&a,trip[i],trip[i+1]));
        assert(a.last==trip[i+1]&&travelLegCount(&a)==(int)i+1&&travelVisitedCount(&a)==(int)i+2);
        for(unsigned k=0;k<travelerLegs[i].count;k++){
            TravelPoint p=travelerLegs[i].points[k];assert(p.x>=0&&p.x<400&&p.y>=0&&p.y<240);
        }
        assert(!travelTransition(&a,trip[i+1],trip[i]));
    }
    assert(travelVisitedCount(&a)==8&&travelLegCount(&a)==7);
    assert(travelWrite(path,&a)&&travelLoad(path,&b)&&b.visited==a.visited&&b.traversed==a.traversed&&b.last==DUNGEON_MAP);
    assert(travelVisit(&b,0)&&travelLegCount(&b)==7&&travelVisitedCount(&b)==8&&b.last==0);
    FILE *f=fopen(path,"wb");assert(f);fwrite("ZT01",1,4,f);fclose(f);
    assert(!travelLoad(path,&b)&&b.last==0&&travelLegCount(&b)==7);
    f=fopen(path,"wb");assert(f);unsigned char bad[13]={'Z','T','0','1',1,0,0,0,1,0,0,0,0};fwrite(bad,1,13,f);fclose(f);
    assert(!travelLoad(path,&b)&&travelLegCount(&b)==7);
    // Old v72 saves retain proof of the former direct connection but never
    // award the forest location or either of its newly playable routes.
    a=travelEmpty();travelVisit(&a,2);travelVisit(&a,3);
    a.traversed|=UINT32_C(1)<<TRAVEL_RETIRED_DIRECT_LEG;
    assert(travelWrite(path,&a)&&travelLoad(path,&b)&&b.last==3);
    assert(travelTraversed(&b,TRAVEL_RETIRED_DIRECT_LEG)&&!travelVisited(&b,FOREST_MAP));
    assert(!travelTraversed(&b,5)&&!travelTraversed(&b,6)&&travelLegCount(&b)==0);
    assert(!travelTransition(&b,2,3)&&travelTransition(&b,2,FOREST_MAP)&&travelTransition(&b,FOREST_MAP,3));
    assert(travelWrite(path,&b)&&travelLoad(path,&a)&&travelTraversed(&a,TRAVEL_RETIRED_DIRECT_LEG)&&travelLegCount(&a)==2);
    remove(path);puts("Traveler map: empty and corrupt saves, Level Select, seven real route legs, three transit locations, old direct-trip compatibility, persistence and bounds passed.");
}
