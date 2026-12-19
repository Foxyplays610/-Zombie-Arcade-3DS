#pragma once
/* Storage and map order are independent of story order. Never reuse an
 * archiveId: save files and celestial unlocks refer to that permanent ID.
 * New map sets are registered here; storyOrder describes the events in
 * the note, with gaps to insert earlier accounts or append later events. */
typedef struct {int map,count;const char *name;const GzLog *logs;} LoreSet;
// Add a future set in one place. Counts and total are derived from arrays.
#define LORE_SETS(X) \
    X(2,"GROUND ZERO",gzLogs) \
    X(3,"CATHEDRAL",cathedralLogs) \
    X(0,"OUTSKIRTS",outskirtsLogs)
#define LORE_COUNT_OF(notes) (sizeof(notes)/sizeof((notes)[0]))
#define LORE_SET_ENTRY(map,name,notes) {map,LORE_COUNT_OF(notes),name,notes},
static const LoreSet loreSets[]={LORE_SETS(LORE_SET_ENTRY)};
#undef LORE_SET_ENTRY
#define LORE_SET_SUM(map,name,notes) + LORE_COUNT_OF(notes)
enum {LORE_LOG_COUNT=0 LORE_SETS(LORE_SET_SUM)};
#undef LORE_SET_SUM
#define LORE_SET_COUNT (sizeof loreSets/sizeof loreSets[0])
static const GzLog *loreLog(int i){
    if(i<0)return NULL;
    for(unsigned s=0;s<LORE_SET_COUNT;s++){
        if(i<loreSets[s].count)return &loreSets[s].logs[i];
        i-=loreSets[s].count;
    }
    return NULL;
}
static int loreStartForMap(int map){
    int start=0;
    for(unsigned s=0;s<LORE_SET_COUNT;s++){
        if(loreSets[s].map==map)return start;
        start+=loreSets[s].count;
    }
    return -1;
}
static int loreCountForMap(int map){
    for(unsigned s=0;s<LORE_SET_COUNT;s++)if(loreSets[s].map==map)return loreSets[s].count;
    return 0;
}
static int loreMapForIndex(int i){
    if(i<0)return -1;
    for(unsigned s=0;s<LORE_SET_COUNT;s++){
        if(i<loreSets[s].count)return loreSets[s].map;
        i-=loreSets[s].count;
    }
    return -1;
}
static const char *loreMapName(int map){
    for(unsigned s=0;s<LORE_SET_COUNT;s++)if(loreSets[s].map==map)return loreSets[s].name;
    return "UNKNOWN LOCATION";
}
static int loreTimeline[LORE_LOG_COUNT];
static bool loreTimelineReady=false;
static void loreBuildTimeline(void){
    // Sort the tiny catalog once. Discovery never changes this array.
    for(int i=0;i<LORE_LOG_COUNT;i++){
        int j=i;
        const GzLog *note=loreLog(i);
        while(j>0){
            const GzLog *prev=loreLog(loreTimeline[j-1]);
            if(prev->storyOrder<note->storyOrder||
               (prev->storyOrder==note->storyOrder&&prev->archiveId<note->archiveId))break;
            loreTimeline[j]=loreTimeline[j-1];j--;
        }
        loreTimeline[j]=i;
    }
    loreTimelineReady=true;
}
static int loreTimelineIndex(int position){
    if(position<0||position>=LORE_LOG_COUNT)return -1;
    if(!loreTimelineReady)loreBuildTimeline();
    return loreTimeline[position];
}
static inline int loreTimelinePosition(int index){
    if(index<0||index>=LORE_LOG_COUNT)return -1;
    for(int p=0;p<LORE_LOG_COUNT;p++)if(loreTimelineIndex(p)==index)return p;
    return -1;
}
static int loreTimelineStep(int position,int delta){
    int next=position+delta;
    return next<0?0:next>=LORE_LOG_COUNT?LORE_LOG_COUNT-1:next;
}
