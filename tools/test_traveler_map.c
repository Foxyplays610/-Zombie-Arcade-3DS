/* Host test for stable route IDs, persistence and unvisited/visited semantics. */
#include <assert.h>
#include <stdlib.h>
#define HIGHWAY_MAP 4
#define DIRT_ROAD_MAP 5
#include "../source/traveler_map.h"
int main(void){
    const char *path="traveler_map_test.bin";
    remove(path);TravelArchive a=travelEmpty(),b=travelEmpty();
    assert(!travelLoad(path,&a)&&a.last==TRAVEL_NO_LOCATION);
    assert(travelVisitedCount(&a)==0&&travelLegCount(&a)==0);
    assert(!travelVisit(&a,-1)&&!travelVisit(&a,6)&&!travelVisit(&a,32));
    // Direct level select is a location visit, not travel along the roads.
    assert(travelVisit(&a,2)&&a.last==2&&travelVisitedCount(&a)==1&&travelLegCount(&a)==0);
    assert(!travelVisit(&a,2));assert(!travelTransition(&a,0,2));
    assert(travelWrite(path,&a)&&travelLoad(path,&b)&&b.visited==a.visited&&b.traversed==0&&b.last==2);
    // Every real transition adds exactly one travel leg. Midway markers
    // represent sublevels, rather than pretending the destination was reached.
    a=travelEmpty();assert(travelVisit(&a,0));
    const int trip[]={0,HIGHWAY_MAP,1,DIRT_ROAD_MAP,2,3};
    for(unsigned i=0;i<TRAVEL_LEG_COUNT;i++){
        assert(travelerLegs[i].id==(int)i&&travelerLegs[i].from==trip[i]&&travelerLegs[i].to==trip[i+1]);
        assert(travelTransition(&a,trip[i],trip[i+1]));
        assert(a.last==trip[i+1]&&travelLegCount(&a)==(int)i+1&&travelVisitedCount(&a)==(int)i+2);
        for(unsigned k=0;k<travelerLegs[i].count;k++){
            TravelPoint p=travelerLegs[i].points[k];assert(p.x>=0&&p.x<400&&p.y>=0&&p.y<240);
        }
        assert(!travelTransition(&a,trip[i+1],trip[i]));
    }
    assert(travelVisitedCount(&a)==6&&travelLegCount(&a)==5);
    assert(travelWrite(path,&a)&&travelLoad(path,&b)&&b.visited==a.visited&&b.traversed==a.traversed&&b.last==3);
    assert(travelVisit(&b,0)&&travelLegCount(&b)==5&&travelVisitedCount(&b)==6&&b.last==0);
    FILE *f=fopen(path,"wb");assert(f);fwrite("ZT01",1,4,f);fclose(f);
    assert(!travelLoad(path,&b)&&b.last==0&&travelLegCount(&b)==5);
    f=fopen(path,"wb");assert(f);unsigned char bad[13]={'Z','T','0','1',1,0,0,0,1,0,0,0,0};fwrite(bad,1,13,f);fclose(f);
    assert(!travelLoad(path,&b)&&travelLegCount(&b)==5);
    remove(path);puts("Traveler map: empty and corrupt saves, Level Select, five real route legs, both transit locations, persistence and bounds passed.");
}
