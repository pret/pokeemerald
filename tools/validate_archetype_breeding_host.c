// Host-only smoke tests for the actual Day Care functions. Pokémon access,
// RNG, flags and the ability-driven hatch rate are mocked; this does not
// validate encrypted save contents, field scripts or GBA runtime behavior.
#include <assert.h>
#include <stdio.h>
#include "global.h"
#include "constants/abilities.h"
#include "daycare.c"
#include "data/pokemon/species_info.h"

struct Main gMain;
struct Pokemon gPlayerParty[PARTY_SIZE];
u8 gPlayerPartyCount;
u16 gSpecialVar_0x8004;
static u8 hatchRate = 1;
bool8 IsValidLineageType(u8 type) { return type < NUMBER_OF_MON_TYPES && type != TYPE_MYSTERY; }
static unsigned flagCount;
u8 GetEggCyclesToSubtract(void) { return hatchRate; }
u8 FlagSet(u16 id) { assert(id == FLAG_PENDING_DAYCARE_EGG); flagCount++; return TRUE; }
void SeedRng2(u16 seed) {(void)seed;}
u16 Random(void) {return 123;}
u16 Random2(void) {return 123;}
u8 GetNatureFromPersonality(u32 p) {return p % 25;}
u8 GetGenderFromSpeciesAndPersonality(u16 s,u32 p) {
 if (gSpeciesInfo[s].genderRatio == MON_GENDERLESS) return MON_GENDERLESS;
 return p & 1 ? MON_FEMALE : MON_MALE;
}
u8 GetBoxMonGender(struct BoxPokemon *m) {
 return GetGenderFromSpeciesAndPersonality(m->secure.substructs[0].type0.species,m->personality);
}
u32 GetBoxMonData3(struct BoxPokemon *m, s32 field,u8 *data) {
 (void)data;
 switch(field) {
 case MON_DATA_SANITY_HAS_SPECIES: return m->hasSpecies;
 case MON_DATA_SANITY_IS_BAD_EGG: return m->isBadEgg;
 case MON_DATA_SANITY_IS_EGG: case MON_DATA_IS_EGG: return m->isEgg;
 case MON_DATA_SPECIES: return m->isBadEgg ? SPECIES_EGG : m->secure.substructs[0].type0.species;
 case MON_DATA_PERSONALITY: return m->personality;
 case MON_DATA_OT_ID: return m->otId;
 case MON_DATA_HELD_ITEM: return m->secure.substructs[0].type0.heldItem;
 case MON_DATA_FRIENDSHIP: return m->secure.substructs[0].type0.friendship;
 default: assert(0); return 0;
 }
}
u32 GetBoxMonData2(struct BoxPokemon *m,s32 field) {return GetBoxMonData3(m,field,NULL);}
u32 GetMonData2(struct Pokemon *m,s32 field) {return GetBoxMonData2(&m->box,field);}
void SetMonData(struct Pokemon *m,s32 field,const void *data) {
 assert(field==MON_DATA_FRIENDSHIP);
 m->box.secure.substructs[0].type0.friendship=*(const u8*)data;
}
static void mon(struct BoxPokemon *m, u16 species, unsigned female, u32 ot) {
 memset(m,0,sizeof(*m)); m->hasSpecies=1; m->personality=female; m->otId=ot;
 m->secure.substructs[0].type0.species=species;
}
static void gen(u16 a,u16 b,u32 otB,int expectedScore,int wait) {
 struct DayCare dc={0}; int i; unsigned before=flagCount;
 mon(&dc.mons[0].mon,a,1,1); mon(&dc.mons[1].mon,b,0,otB);
 assert(GetDaycareCompatibilityScore(&dc)==expectedScore);
 for(i=1;i<=wait;i++) {
  assert(!TryProduceOrHatchEgg(&dc));
  assert((dc.offspringPersonality!=0)==(expectedScore!=0&&i==wait));
 }
 assert(flagCount==before+(expectedScore!=0));
 assert(dc.mons[0].steps==(u32)wait && dc.mons[1].steps==(u32)wait);
 if(expectedScore) {
  u8 clock=dc.stepCounter;
  RemoveEggFromDayCare(&dc);
  assert(dc.eggGenerationSteps==0 && dc.stepCounter==clock);
  for(i=1;i<=wait;i++) {TryProduceOrHatchEgg(&dc);assert((dc.offspringPersonality!=0)==(i==wait));}
 }
}
int main(void) {
 struct DayCare dc={0}; int i; u16 moves[EGG_MOVES_ARRAY_COUNT]; struct Pokemon egg={0};
 gen(SPECIES_BULBASAUR,SPECIES_BULBASAUR,2,PARENTS_MAX_COMPATIBILITY,128);
 gen(SPECIES_BULBASAUR,SPECIES_PIKACHU,2,PARENTS_MED_COMPATIBILITY,192);
 gen(SPECIES_SQUIRTLE,SPECIES_GASTLY,1,PARENTS_LOW_COMPATIBILITY,256);
 gen(SPECIES_SQUIRTLE,SPECIES_PIDGEY,1,PARENTS_INCOMPATIBLE,768);
 gen(SPECIES_DITTO,SPECIES_BELDUM,1,PARENTS_LOW_COMPATIBILITY,256);
 gen(SPECIES_DITTO,SPECIES_DITTO,2,PARENTS_INCOMPATIBLE,512);
 gen(SPECIES_DITTO,SPECIES_MEWTWO,2,PARENTS_INCOMPATIBLE,512);
 mon(&dc.mons[0].mon,SPECIES_BULBASAUR,1,1);
 mon(&dc.mons[1].mon,SPECIES_BULBASAUR,1,2);
 assert(GetDaycareCompatibilityScore(&dc)==0);
 dc.mons[1].mon.isBadEgg=1; assert(GetDaycareCompatibilityScore(&dc)==0);
 dc.mons[1].mon.isBadEgg=0; dc.mons[1].mon.secure.substructs[0].type0.species=65535;
 assert(GetDaycareCompatibilityScore(&dc)==0);
 memset(&dc,0,sizeof(dc)); gPlayerPartyCount=2;
 for(i=0;i<2;i++) {mon(&gPlayerParty[i].box,SPECIES_BULBASAUR,0,1);gPlayerParty[i].box.isEgg=1;gPlayerParty[i].box.secure.substructs[0].type0.friendship=1;}
 for(i=1;i<256;i++) assert(!TryProduceOrHatchEgg(&dc));
 assert(TryProduceOrHatchEgg(&dc)&&gSpecialVar_0x8004==0);
 assert(GetMonData2(&gPlayerParty[1],MON_DATA_FRIENDSHIP)==0);
 gPlayerParty[0].box.isEgg=0;
 assert(TryProduceOrHatchEgg(&dc)&&gSpecialVar_0x8004==1);
 gPlayerParty[1].box.isEgg=0;
 gPlayerParty[0].box.isEgg=1;gPlayerParty[0].box.secure.substructs[0].type0.friendship=4;
 dc.stepCounter=0; hatchRate=2;
 for(i=1;i<512;i++) assert(!TryProduceOrHatchEgg(&dc));
 assert(TryProduceOrHatchEgg(&dc));
 gPlayerParty[0].box.secure.substructs[0].type0.friendship=20;dc.stepCounter=255;
 assert(!TryProduceOrHatchEgg(&dc));assert(GetMonData2(&gPlayerParty[0],MON_DATA_FRIENDSHIP)==14);
 mon(&egg.box,SPECIES_SCYTHER,0,0);assert(GetEggMoves(&egg,moves)==22);
 mon(&egg.box,SPECIES_MEWTWO,0,0);assert(GetEggMoves(&egg,moves)==0);
 mon(&egg.box,SPECIES_CHIMECHO,0,0);assert(GetEggMoves(&egg,moves)>0);
 // Legacy DayCare bytes: zero, random untagged, and every possible
 // coincidentally tagged timer byte. The collision is bounded, not detectable.
 for(i=0;i<256;i++) {
  unsigned j;
  memset(&dc,0,sizeof(dc));
  mon(&dc.mons[0].mon,SPECIES_BULBASAUR,1,1);
  mon(&dc.mons[1].mon,SPECIES_BULBASAUR,0,2);
  dc.eggGenerationTag=0xFFFF; dc.eggGenerationSteps=i;
  TryProduceOrHatchEgg(&dc);
  assert(dc.eggGenerationTag==DAYCARE_EGG_GENERATION_TAG && dc.eggGenerationSteps==1 && !dc.offspringPersonality);
  dc.eggGenerationTag=DAYCARE_EGG_GENERATION_TAG; dc.eggGenerationSteps=i;
  for(j=0;j<256 && !dc.offspringPersonality;j++) TryProduceOrHatchEgg(&dc);
  assert(dc.offspringPersonality && j<=256);
 }
 memset(&dc,0,sizeof(dc));
 mon(&dc.mons[0].mon,SPECIES_BULBASAUR,1,1);
 mon(&dc.mons[1].mon,SPECIES_BULBASAUR,0,2);
 TryProduceOrHatchEgg(&dc);
 assert(dc.eggGenerationSteps==1 && dc.eggGenerationTag==DAYCARE_EGG_GENERATION_TAG);
 // Check actual parent-type selection with both deposit orders.
 mon(&dc.mons[0].mon,SPECIES_BULBASAUR,1,1);
 mon(&dc.mons[1].mon,SPECIES_BULBASAUR,0,2);
 assert(GetDaycareLineageType(&dc)==TYPE_POISON);
 mon(&dc.mons[0].mon,SPECIES_CHARMANDER,0,1);
 mon(&dc.mons[1].mon,SPECIES_BULBASAUR,1,2);
 assert(GetDaycareLineageType(&dc)==TYPE_FIRE);
 mon(&dc.mons[0].mon,SPECIES_DITTO,0,1);
 mon(&dc.mons[1].mon,SPECIES_BULBASAUR,1,2);
 assert(GetDaycareLineageType(&dc)==TYPE_POISON);
 mon(&dc.mons[0].mon,SPECIES_CHARMANDER,0,1);
 mon(&dc.mons[1].mon,SPECIES_DITTO,1,2);
 assert(GetDaycareLineageType(&dc)==TYPE_NONE);
 dc.mons[0].mon.isBadEgg=1;
 assert(GetDaycareLineageType(&dc)==TYPE_NONE);
 puts("Host mocked Day Care: generation intervals, parent rules, same-tick hatching, ability scaling, legacy progress, and egg-list boundaries passed.");
 return 0;
}
