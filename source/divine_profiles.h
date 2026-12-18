#pragma once
/* Stable lore IDs, not list positions. The archive's existing file
 * supplies these unlocks, so no new save format or reset is needed. */
#define DIVINE_COUNT 2
typedef struct {int noteId;const char *name,*role;const char *lines[6];} DivineProfile;
static const DivineProfile divineProfiles[DIVINE_COUNT]={
    {3,"TUNG TUNG","ANGEL OF WORTHY SOULS",{
        "A guiding light for those","worthy of entering heaven.","He gathers their souls,","while remembering the","world left behind.",NULL}},
    {4,"DRAKE BERRY","GOD OF THE UNIVERSE",{
        "The creator of this universe.","Bored with humanity, he","caused the reactor disaster","to make things interesting.","His angel is Tung Tung.",NULL}}
};
static inline bool divineUnlocked(const ContextArchive *a,int id){
    return id>=0&&id<DIVINE_COUNT&&contextHas(a,divineProfiles[id].noteId);
}
static inline int divineFound(const ContextArchive *a){
    int count=0;for(int i=0;i<DIVINE_COUNT;i++)count+=divineUnlocked(a,i);return count;
}
