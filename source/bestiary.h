#pragma once
/* Original Ground Zero field reports. These are flavor text only:
 * mechanics remain defined by main.c and fusion_recipes.h.
 * Each line is capped at 41 characters for the native 320px LCD. */
#define BESTIARY_PER_PAGE 2
#define BESTIARY_BASE_COUNT (FUSION_PARENT_COUNT+1)
#define BESTIARY_BASE_PAGES ((BESTIARY_BASE_COUNT+BESTIARY_PER_PAGE-1)/BESTIARY_PER_PAGE)
#define BESTIARY_FUSION_PAGES ((FUSION_RECIPE_COUNT+BESTIARY_PER_PAGE-1)/BESTIARY_PER_PAGE)
typedef struct {const char *moves,*lore1,*lore2;} BestiaryNotes;
static const BestiaryNotes baseNotes[]={
    {"CLOSE CONTACT / WANDERING","The earliest form of the parasite.","It roams until sound or sight wakes it."},
    {"FAST PURSUIT / CLOSE CONTACT","Its host's reflexes remain active.","It reacts to movement with sudden speed."},
    {"HEAVY CONTACT / TRIPLE HEALTH","The parasite favors dense hosts.","Its bulk shields weaker tissue."},
    {"RANGED ORB / CLOSE CONTACT","The infection forms luminous spores.","It releases them when a target appears."},
    {"LOW PROFILE / SLOW CONTACT","Some hosts never stand upright again.","They travel close to the ground."},
    {"RALLY CALL / CLOSE CONTACT","A single call alerts nearby infected.","Field teams called them living alarms."},
    {"ARMOR / CLOSE CONTACT","Hard plates form over the host.","The outer shell absorbs early damage."},
    {"FAST PURSUIT / CLOSE CONTACT","A strain found near the reactor.","Its quick movements unsettle patrols."},
    {"ARMOR / HEAVY CONTACT","An unusually resilient reactor strain.","Its rigid shell makes it slow but sturdy."},
    {"BOSS / HEAVY CONTACT","A rare enlarged form of the parasite.","Its arrival signals a dangerous wave."},
};
static const BestiaryNotes fusionNotes[]={
    {"ARMOR / STURDY CONTACT","Two common hosts share one instinct.","The simplest stable reactor mutation."},
    {"QUICK LUNGE / CONTACT","An unstable reflex loop drives it.","It seems unable to remain still."},
    {"HEAVY ARMOR / CONTACT","The walker strain anchors the bulk.","Its hardened shell creaks as it moves."},
    {"RANGED ORB / CONTACT","Glowing spores collect in its core.","The merged host trails a faint shimmer."},
    {"LOW PROFILE / CONTACT","The walker adapts to a lower stance.","It is easy to miss in dark corridors."},
    {"RALLY CALL / CONTACT","Its call echoes the original host.","Other infected respond to the signal."},
    {"ARMOR / CONTACT","The parasite forms a protective shell.","Faint green seams mark the armor."},
    {"POOL REGEN / CONTACT","Reactor residue sustains its core.","It recovers in pools when unalerted."},
    {"SHORT PULSE / ARMOR","A rigid shell contains excess energy.","The core releases short energy waves."},
    {"FAST LUNGE / CONTACT","Two reflexive hosts synchronize.","The result moves in bursts of speed."},
    {"HEAVY CHARGE / ARMOR","The runner instinct drives a heavy host.","Its energy gathers before a charge."},
    {"QUICK ORB / FAST CONTACT","A runner's reflex guides its spores.","It remains quick between releases."},
    {"LOW LUNGE / FAST CONTACT","The fused host stays near the ground.","Its low silhouette is hard to notice."},
    {"RALLY CALL / FAST CONTACT","A mobile strain carries its call far.","Its signals keep other infected alert."},
    {"ARMORED DASH / CONTACT","Hard plates protect a rapid host.","The seams glow just before a dash."},
    {"POOL REGEN / FAST CONTACT","A quick strain fed by reactor residue.","It rests in pools when unalerted."},
    {"ARMORED DASH / CONTACT","Stored energy drives its rigid shell.","The plates brighten before a dash."},
    {"BOSS: SHOCKWAVE / CHARGE","Two tanks stabilize a massive core.","The reactor's largest stable fusion."},
    {"TRIPLE ORB / ARMOR","A dense core supports three spores.","The outer shell stays unusually firm."},
    {"LOW PROFILE / HEAVY ARMOR","A heavy host learns a low stance.","Its core stays shielded by thick plates."},
    {"RALLY CALL / SHOCKWAVE","Its core resonates with a loud call.","The vibration builds into a pulse."},
    {"HEAVY ARMOR / CONTACT","Two protective strains interlock.","Its shell is slow but hard to break."},
    {"SHOCKWAVE / POOL REGEN","Its core stores energy from pools.","It recovers when undisturbed."},
    {"HEAVY PULSE / ARMOR","The dense host holds a volatile core.","Excess energy escapes as a shockwave."},
    {"TRIPLE ORB / CONTACT","Two spore strains form a single host.","It releases three glowing orbs at once."},
    {"LOW PROFILE / RANGED ORB","Its spores gather close to the floor.","The small silhouette hides in dim halls."},
    {"RANGED ORB / RALLY CALL","The core produces spores and calls.","Other infected respond to its signal."},
    {"ARMORED ORB / CONTACT","A protective shell surrounds its core.","Spores glow through gaps in the plates."},
    {"RANGED ORB / POOL REGEN","Reactor energy replenishes its core.","Quiet pools sustain its spore strain."},
    {"TRIPLE ORB / ARMOR","The husk's shell holds three spores.","The fused core flashes as they release."},
    {"LOW PROFILE / FAST CONTACT","Two low strains merge into one host.","Its silhouette blends into shadows."},
    {"LOW PROFILE / RALLY CALL","Its call comes from near the floor.","The signal travels beyond the host."},
    {"LOW PROFILE / ARMOR","Heavy plates cover the low host.","It resembles fallen reactor debris."},
    {"LOW PROFILE / POOL REGEN","A low strain thrives near residue.","Quiet pools restore its depleted core."},
    {"LOW PROFILE / SHOCKWAVE","A compact shell holds unstable energy.","Its core flashes before a short pulse."},
    {"RALLY CALL / SHOCKWAVE","Two calls resonate in a single core.","Their combined energy forms a pulse."},
    {"RALLY CALL / ARMOR","A hardened shell surrounds the caller.","Its signal remains clear through armor."},
    {"RALLY CALL / POOL REGEN","Its signal persists near reactor pools.","The core recovers while undisturbed."},
    {"RALLY CALL / SHOCKWAVE","Energy echoes inside its rigid shell.","The resonance builds into a pulse."},
    {"MAX ARMOR / CLOSE CONTACT","Two armored strains form dense plates.","The slow host has the thickest armor."},
    {"ARMOR / POOL REGEN","A protective shell guards its core.","It repairs itself in quiet pools."},
    {"ARMOR / SHOCKWAVE","Layers of armor contain a bright core.","The shell vibrates before a pulse."},
    {"DOUBLE POOL REGEN / CONTACT","Two reactor strains sustain one core.","Quiet pools restore twice the energy."},
    {"ARMOR / POOL REGEN","The husk protects a regenerative core.","It repairs its host in quiet pools."},
    {"HEAVY PULSE / ARMOR","Two rigid shells enclose one core.","Stored energy escapes in heavy pulses."},
};
_Static_assert(sizeof baseNotes/sizeof baseNotes[0]==BESTIARY_BASE_COUNT,"base notes order");
_Static_assert(sizeof fusionNotes/sizeof fusionNotes[0]==FUSION_RECIPE_COUNT,"fusion notes order");

static inline int bestiaryPageCount(int fusions){
    return fusions?BESTIARY_FUSION_PAGES:BESTIARY_BASE_PAGES;
}
static inline int bestiaryPageStep(int page,int fusions,int direction){
    int count=bestiaryPageCount(fusions);
    return (page+direction+count)%count;
}
static inline int bestiaryEntry(int page,int slot,int fusions){
    int i=page*BESTIARY_PER_PAGE+slot;
    return i>=0&&i<(fusions?FUSION_RECIPE_COUNT:BESTIARY_BASE_COUNT)?i:-1;
}
