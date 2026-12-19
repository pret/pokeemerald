// Test-only fixture: validate_lineage.py builds an isolated copy of pokemon.c
// with the existing Magmar syntax error removed and test evolution rows.
// Actual encrypted getter/setter and evolution selection functions are used.
#include <assert.h>
#include <stdio.h>
#include "constants/daycare.h"
#include "lineage_pokemon_fixture.c"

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

static void MakeTestMon(struct Pokemon *mon, u32 personality, u16 species, u16 filler)
{
    union PokemonSubstruct *growth;
    ZeroMonData(mon);
    mon->box.personality = personality;
    mon->box.otId = 0x12345678;
    mon->box.hasSpecies = TRUE;
    growth = GetSubstruct(&mon->box, personality, 0);
    growth->type0.species = species;
    growth->type0.filler = filler;
    growth->type0.friendship = 50;
    mon->box.checksum = CalculateBoxMonChecksum(&mon->box);
    EncryptBoxMon(&mon->box);
}
// Model CreateMon's fresh allocation; use the real hatch transfer routine
// and real encrypted MonData paths for every field it copies.
static void MockCreateMon(struct Pokemon *mon, u16 species, u8 level, u8 fixedIV,
                          u8 fixed, u32 personality, u8 otType, u32 ot)
{
    (void)fixedIV; (void)fixed; (void)otType; (void)ot;
    MakeTestMon(mon, personality, species, 0);
    mon->level = level;
}
#define CreateMon MockCreateMon
#include "hatch_fixture.h"
#undef CreateMon

int main(void)
{
    struct Pokemon mon, copied;
    unsigned personality, type;
    u16 heldItem = ITEM_EVERSTONE;
    for (personality=0;personality<24;personality++)
    {
        MakeTestMon(&mon, personality, SPECIES_SNORLAX, 0);
        assert(GetMonLineageType(&mon)==TYPE_NONE);
        for(type=0;type<NUMBER_OF_MON_TYPES;type++)
        {
            if(type==TYPE_MYSTERY) continue;
            SetMonLineageType(&mon,type);
            copied=mon;
            assert(GetMonLineageType(&copied)==type);
            assert(GetMonData(&copied,MON_DATA_FRIENDSHIP)==50);
            assert(GetMonData(&copied,MON_DATA_SPECIES)==SPECIES_SNORLAX);
            assert(!GetMonData(&copied,MON_DATA_SANITY_IS_BAD_EGG));
            DecryptBoxMon(&copied.box);
            assert(copied.box.checksum==CalculateBoxMonChecksum(&copied.box));
            assert(GetSubstruct(&copied.box,personality,0)->type0.filler==(LINEAGE_TAG|(type+1)));
            EncryptBoxMon(&copied.box);
        }
        SetMonLineageType(&mon,TYPE_NONE);
        assert(GetMonLineageType(&mon)==TYPE_NONE);
    }
    for(type=0;type<=65535;type++)
    {
        u8 decoded = DecodeLineageType(type);
        if (decoded != TYPE_NONE)
            assert(IsValidLineageType(decoded) && type == (LINEAGE_TAG | (decoded+1)));
    }
    MakeTestMon(&mon, 12, SPECIES_SNORLAX, 0xFFFF);
    assert(GetMonLineageType(&mon)==TYPE_NONE);
    MakeTestMon(&mon, 12, SPECIES_SNORLAX, LINEAGE_TAG | 31);
    assert(GetMonLineageType(&mon)==TYPE_NONE);
    MakeTestMon(&mon, 12, SPECIES_SNORLAX, LINEAGE_TAG | (TYPE_MYSTERY+1));
    assert(GetMonLineageType(&mon)==TYPE_NONE);
    MakeTestMon(&mon, 9, SPECIES_SNORLAX, 0);
    mon.level=20;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_SLAKING);
    SetMonLineageType(&mon,TYPE_FIRE);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    mon.level=30;
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_ARCANINE);
    SetMonLineageType(&mon,TYPE_ELECTRIC);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_RAICHU);
    SetMonLineageType(&mon,TYPE_WATER);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_SLAKING);
    SetMonLineageType(&mon,TYPE_MYSTERY);
    assert(GetMonLineageType(&mon)==TYPE_WATER);
    SetMonData(&mon,MON_DATA_HELD_ITEM,&heldItem);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    MakeTestMon(&mon,12,SPECIES_EGG,0);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    MakeTestMon(&mon,12,SPECIES_NONE,0);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_NONE);
    MakeTestMon(&mon,11,SPECIES_BULBASAUR,0);
    SetMonLineageType(&mon,TYPE_FIRE);
    CreateHatchedMon(&mon,&copied);
    assert(GetMonLineageType(&mon)==TYPE_FIRE);
    assert(GetMonData(&mon,MON_DATA_SPECIES)==SPECIES_BULBASAUR);
    assert(GetMonData(&mon,MON_DATA_FRIENDSHIP)==120);
    MakeTestMon(&mon,11,SPECIES_BULBASAUR,0);
    CreateHatchedMon(&mon,&copied);
    assert(GetMonLineageType(&mon)==TYPE_NONE);
    MakeTestMon(&mon,12,SPECIES_KADABRA,0);
    mon.level=37;
    SetMonLineageType(&mon,TYPE_FIRE);
    assert(GetEvolutionTargetSpecies(&mon,EVO_MODE_NORMAL,0)==SPECIES_ALAKAZAM);
    MakeTestMon(&mon,12,SPECIES_SNORLAX,0);
    SetMonLineageType(&mon,TYPE_FIRE);
    mon.box.secure.raw[0]^=1;
    assert(GetMonLineageType(&mon)==TYPE_NONE && mon.box.isBadEgg);
    puts("Lineage crypto/checksum, all 24 permutations, neutral encoding, hatch transfer, evolution priority and Everstone passed.");
    return 0;
}
