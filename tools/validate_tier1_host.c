// Actual integrated Pokémon functions, including the unmodified corrected TM/HM header.
// Day Care selection, compatibility and reverse lineage functions are copied
// verbatim into the test fixture to exercise real newly-added table rows.
#include <assert.h>
#include <stdio.h>
#include "constants/daycare.h"
#include "pokemon.c"
#include "tier1_daycare_fixture.h"

u32 gBattleTypeFlags;
struct Time gLocalTime;
struct SaveBlock1 *gSaveBlock1Ptr;
void RtcCalcLocalTime(void) {}
u8 GetItemHoldEffect(u16 item) { return item == ITEM_EVERSTONE ? HOLD_EFFECT_PREVENT_EVOLVE : 0; }
const u8 gText_BadEgg[] = {EOS};
const u8 gText_EggNickname[] = {EOS};
const u32 gBitTable[32] = {0};
u8 *StringCopy(u8 *dest,const u8 *src) { while(*src!=EOS) *dest++=*src++; *dest=EOS;return dest; }
u16 StringLength(const u8 *s) {u16 n=0;while(*s++!=EOS)n++;return n;}

static void MakeTestMon(struct Pokemon *mon, u16 species, u32 personality, u32 otId)
{
    union PokemonSubstruct *growth;
    ZeroMonData(mon);
    mon->box.personality = personality;
    mon->box.otId = otId;
    mon->box.hasSpecies = TRUE;
    growth = GetSubstruct(&mon->box, personality, 0);
    growth->type0.species = species;
    growth->type0.friendship = 255;
    mon->box.checksum = CalculateBoxMonChecksum(&mon->box);
    EncryptBoxMon(&mon->box);
}

static void CheckVariant(u16 source, u16 expected, u16 base, u8 level, u8 spark,
                         u16 eggRoot, u16 mother, u16 father)
{
    struct Pokemon mon, female, male;
    struct DayCare dc = {0};
    u16 item = ITEM_EVERSTONE;
    u16 learned[MAX_LEVEL_UP_MOVES];
    MakeTestMon(&mon, source, 255, 123);
    if (expected >= 463)
    {
        mon.level = level;
        assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==base);
        SetMonLineageType(&mon,TYPE_NORMAL);
        assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==base);
    }
    SetMonLineageType(&mon, spark);
    mon.level = level - 1;
    gLocalTime.hours = 12;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    mon.level = level;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==expected);
    SetMonData(&mon,MON_DATA_HELD_ITEM,&item);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    MakeTestMon(&mon, expected, 7, 321);
    SetMonLineageType(&mon, spark);
    assert(GetMonLineageType(&mon)==spark);
    assert(!GetMonData(&mon,MON_DATA_SANITY_IS_BAD_EGG));
    assert(SpeciesToNationalPokedexNum(expected)==SpeciesToNationalPokedexNum(base));
    assert(SpeciesToHoennPokedexNum(expected)==SpeciesToHoennPokedexNum(base));
    assert(NationalPokedexNumToSpecies(SpeciesToNationalPokedexNum(expected))==base);
    assert(SpeciesToCryId(expected)==SpeciesToCryId(base));
    assert(GetEggSpecies(expected)==eggRoot);
    assert(GetLevelUpMovesBySpecies(expected,learned)>0);
    assert(GetLevelUpMovesBySpecies(expected,learned)<=MAX_LEVEL_UP_MOVES);
    MakeTestMon(&female, mother, 0, 11);
    MakeTestMon(&male, father, 255, 22);
    dc.mons[0].mon=female.box;
    dc.mons[1].mon=male.box;
    assert(GetDaycareCompatibilityScore(&dc)>PARENTS_INCOMPATIBLE);
    assert(GetDaycareLineageType(&dc)==spark);
    if (expected >= 463) assert(GetEggSpecies(mother)==eggRoot);
    dc.mons[1].mon=female.box;
    dc.mons[0].mon=male.box;
    assert(GetDaycareCompatibilityScore(&dc)>PARENTS_INCOMPATIBLE);
    assert(GetDaycareLineageType(&dc)==spark);
}

int main(void)
{
    struct Pokemon mon;
    #include "magmar_checks.h"
    puts("All 58 real Magmar TM/HM compatibility checks passed.");
    #include "tier1_test_cases.h"
    MakeTestMon(&mon,SPECIES_GROVYLE,0,1);mon.level=36;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_SCEPTILE);
    SetMonLineageType(&mon,TYPE_ICE);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_SCEPTILE);
    MakeTestMon(&mon,SPECIES_EEVEE,0,1);mon.level=30;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_ITEM_USE,ITEM_FIRE_STONE)==SPECIES_FLAREON);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_ESPEON);
    SetMonLineageType(&mon,TYPE_GRASS);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_ITEM_USE,ITEM_FIRE_STONE)==SPECIES_FLAREON);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_VERDVEON);
    MakeTestMon(&mon,SPECIES_POLIWHIRL,0,1);mon.level=37;
    SetMonLineageType(&mon,TYPE_ICE);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_ITEM_USE,ITEM_KINGS_ROCK)==SPECIES_POLITOED);
    MakeTestMon(&mon,SPECIES_SLOWPOKE,0,1);mon.level=37;
    SetMonLineageType(&mon,TYPE_GRASS);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_ITEM_USE,ITEM_KINGS_ROCK)==SPECIES_SLOWKING);
    MakeTestMon(&mon,SPECIES_KADABRA,0,1);mon.level=37;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_ALAKAZAM);
    MakeTestMon(&mon,SPECIES_EGG,0,1);mon.level=100;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    MakeTestMon(&mon,SPECIES_UNOWN_B,0,1);mon.level=100;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    assert(GetMonLineageType(&mon)==TYPE_NONE);
    assert(SpeciesToNationalPokedexNum(SPECIES_UNOWN_B)==0);
    assert(SpeciesToNationalPokedexNum(SPECIES_EGG)==0);
    puts("All real variant evolutions, both parent orders, reverse egg roots, dex aliases, cry aliases, Everstone, and legacy/default evolution passed.");
    return 0;
}
