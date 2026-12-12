#include "global.h"
#include "battle.h"
#include "battle_gfx_sfx_util.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "berry.h"
#include "data.h"
#include "daycare.h"
#include "decompress.h"
#include "event_data.h"
#include "field_message_box.h"
#include "fldeff_misc.h"
#include "frontier_util.h"
#include "international_string_util.h"
#include "link.h"
#include "link_rfu.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokenav.h"
#include "random.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "trainer_hill.h"
#include "tv.h"
#include "constants/battle_frontier.h"
#include "constants/field_poison.h"
#include "constants/items.h"
#include "constants/party_menu.h"
#include "constants/pokemon_size_record.h"

static void CB2_ReturnFromChooseHalfParty(void);
static void CB2_ReturnFromChooseBattleFrontierParty(void);

// Restores HP and PP and cures status for every mon in the party.
void HealPlayerParty(void)
{
    u8 i, j;
    u8 ppBonuses;
    u8 arg[4];

    // restore HP.
    for(i = 0; i < gPlayerPartyCount; i++)
    {
        u16 maxHP = GetMonData(&gPlayerParty[i], MON_DATA_MAX_HP);
        arg[0] = maxHP;
        arg[1] = maxHP >> 8;
        SetMonData(&gPlayerParty[i], MON_DATA_HP, arg);
        ppBonuses = GetMonData(&gPlayerParty[i], MON_DATA_PP_BONUSES);

        // restore PP.
        for(j = 0; j < MAX_MON_MOVES; j++)
        {
            arg[0] = CalculatePPWithBonus(GetMonData(&gPlayerParty[i], MON_DATA_MOVE1 + j), ppBonuses, j);
            SetMonData(&gPlayerParty[i], MON_DATA_PP1 + j, arg);
        }

        // Status is a u32, so all 4 bytes of arg are cleared.
        arg[0] = 0;
        arg[1] = 0;
        arg[2] = 0;
        arg[3] = 0;
        SetMonData(&gPlayerParty[i], MON_DATA_STATUS, arg);
    }
}

// Gives the player a new mon, sending it to the PC if the party is full.
// Returns MON_GIVEN_TO_PARTY, MON_GIVEN_TO_PC or MON_CANT_GIVE.
u8 ScriptGiveMon(u16 species, u8 level, u16 item, u32 unused1, u32 unused2, u8 unused3)
{
    u16 nationalDexNum;
    int sentToPc;
    u8 heldItem[2];
    struct Pokemon mon;

    CreateMon(&mon, species, level, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    heldItem[0] = item;
    heldItem[1] = item >> 8;
    SetMonData(&mon, MON_DATA_HELD_ITEM, heldItem);
    sentToPc = GiveMonToPlayer(&mon);
    nationalDexNum = SpeciesToNationalPokedexNum(species);

    // Don't set Pokédex flag for MON_CANT_GIVE
    switch(sentToPc)
    {
    case MON_GIVEN_TO_PARTY:
    case MON_GIVEN_TO_PC:
        GetSetPokedexFlag(nationalDexNum, FLAG_SET_SEEN);
        GetSetPokedexFlag(nationalDexNum, FLAG_SET_CAUGHT);
        break;
    }
    return sentToPc;
}

// Gives the player an egg of the given species, sending it to the PC if the party is full.
u8 ScriptGiveEgg(u16 species)
{
    struct Pokemon mon;
    u8 isEgg;

    CreateEgg(&mon, species, TRUE);
    isEgg = TRUE;
    SetMonData(&mon, MON_DATA_IS_EGG, &isEgg);

    return GiveMonToPlayer(&mon);
}

void HasEnoughMonsForDoubleBattle(void)
{
    switch (GetMonsStateToDoubles())
    {
    case PLAYER_HAS_TWO_USABLE_MONS:
        gSpecialVar_Result = PLAYER_HAS_TWO_USABLE_MONS;
        break;
    case PLAYER_HAS_ONE_MON:
        gSpecialVar_Result = PLAYER_HAS_ONE_MON;
        break;
    case PLAYER_HAS_ONE_USABLE_MON:
        gSpecialVar_Result = PLAYER_HAS_ONE_USABLE_MON;
        break;
    }
}

static bool8 CheckPartyMonHasHeldItem(u16 item)
{
    int i;

    u16 species;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG);
        if (species == SPECIES_NONE || species == SPECIES_EGG)
            continue;
        if (GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM) == item)
            return TRUE;
    }
    return FALSE;
}

// Enigma Berries can't be traded, so trade scripts check for them. The berry's name is put in gStringVar1.
bool8 DoesPartyHaveEnigmaBerry(void)
{
    bool8 hasItem = CheckPartyMonHasHeldItem(ITEM_ENIGMA_BERRY);
    if (hasItem == TRUE)
        GetBerryNameByBerryType(ItemIdToBerryType(ITEM_ENIGMA_BERRY), gStringVar1);

    return hasItem;
}

// Sets up the first enemy party slot for a scripted wild battle.
void CreateScriptedWildMon(u16 species, u8 level, u16 item)
{
    u8 heldItem[2];

    ZeroEnemyPartyMons();
    CreateMon(&gEnemyParty[0], species, level, USE_RANDOM_IVS, 0, 0, OT_ID_PLAYER_ID, 0);
    if (item)
    {
        heldItem[0] = item;
        heldItem[1] = item >> 8;
        SetMonData(&gEnemyParty[0], MON_DATA_HELD_ITEM, heldItem);
    }
}

void ScriptSetMonMoveSlot(u8 monIndex, u16 move, u8 slot)
{
// UB: Allows monIndex to go out of bounds of gPlayerParty. Doesn't occur in vanilla
#ifdef UBFIX
    if (monIndex >= PARTY_SIZE)
#else
    if (monIndex > PARTY_SIZE)
#endif
        monIndex = gPlayerPartyCount - 1;

    SetMonMoveSlot(&gPlayerParty[monIndex], move, slot);
}

// Note: When control returns to the event script, gSpecialVar_Result will be
// TRUE if the party selection was successful.
void ChooseHalfPartyForBattle(void)
{
    gMain.savedCallback = CB2_ReturnFromChooseHalfParty;
    VarSet(VAR_FRONTIER_FACILITY, FACILITY_MULTI_OR_EREADER);
    InitChooseHalfPartyForBattle(0);
}

static void CB2_ReturnFromChooseHalfParty(void)
{
    // The first selected slot is 0 if the player canceled.
    if (gSelectedOrderFromParty[0] == 0)
        gSpecialVar_Result = FALSE;
    else
        gSpecialVar_Result = TRUE;

    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

void ChoosePartyForBattleFrontier(void)
{
    gMain.savedCallback = CB2_ReturnFromChooseBattleFrontierParty;
    InitChooseHalfPartyForBattle(gSpecialVar_0x8004 + 1);
}

static void CB2_ReturnFromChooseBattleFrontierParty(void)
{
    // The first selected slot is 0 if the player canceled.
    if (gSelectedOrderFromParty[0] == 0)
        gSpecialVar_Result = FALSE;
    else
        gSpecialVar_Result = TRUE;

    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

// Replaces the party with only the mons picked for a Battle Frontier challenge, in the chosen order.
void ReducePlayerPartyToSelectedMons(void)
{
    struct Pokemon party[MAX_FRONTIER_PARTY_SIZE];
    int i;

    CpuFill32(0, party, sizeof party);

    // gSelectedOrderFromParty holds 1-based party slots in the order chosen (0 = empty).
    for (i = 0; i < MAX_FRONTIER_PARTY_SIZE; i++)
        if (gSelectedOrderFromParty[i])
            party[i] = gPlayerParty[gSelectedOrderFromParty[i] - 1];

    CpuFill32(0, gPlayerParty, sizeof gPlayerParty);

    // The chosen mons become the start of the party; the rest is left empty.
    for (i = 0; i < MAX_FRONTIER_PARTY_SIZE; i++)
        gPlayerParty[i] = party[i];

    CalculatePlayerPartyCount();
}

static bool32 IsMonValidSpecies(struct Pokemon *pokemon)
{
    u16 species = GetMonData(pokemon, MON_DATA_SPECIES_OR_EGG);
    if (species == SPECIES_NONE || species == SPECIES_EGG)
        return FALSE;

    return TRUE;
}

static bool32 AllMonsFainted(void)
{
    int i;
    struct Pokemon *pokemon = gPlayerParty;

    for (i = 0; i < PARTY_SIZE; i++, pokemon++)
    {
        if (IsMonValidSpecies(pokemon) && GetMonData(pokemon, MON_DATA_HP) != 0)
            return FALSE;
    }
    return TRUE;
}

static void FaintFromFieldPoison(u8 partyIdx)
{
    struct Pokemon *pokemon = &gPlayerParty[partyIdx];
    u32 status = STATUS1_NONE;

    AdjustFriendship(pokemon, FRIENDSHIP_EVENT_FAINT_FIELD_PSN);
    SetMonData(pokemon, MON_DATA_STATUS, &status);
    GetMonData(pokemon, MON_DATA_NICKNAME, gStringVar1);
    StringGet_Nickname(gStringVar1);
}

static bool32 MonFaintedFromPoison(u8 partyIdx)
{
    struct Pokemon *pokemon = &gPlayerParty[partyIdx];

    if (IsMonValidSpecies(pokemon) == FALSE)
        return FALSE;
    if (GetMonData(pokemon, MON_DATA_HP) != 0)
        return FALSE;
    if (GetAilmentFromStatus(GetMonData(pokemon, MON_DATA_STATUS)) != AILMENT_PSN)
        return FALSE;
    return TRUE;
}

#define tState    data[0]
#define tPartyIdx data[1]

static void Task_TryFieldPoisonWhiteOut(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    switch (tState)
    {
    case 0:
        while (tPartyIdx < PARTY_SIZE)
        {
            if (MonFaintedFromPoison(tPartyIdx))
            {
                FaintFromFieldPoison(tPartyIdx);
                ShowFieldMessage(gText_PkmnFainted_FldPsn);
                tState++;
                return;
            }
            tPartyIdx++;
        }
        tState = 2; // Finished checking party
        break;
    case 1:
        // Wait for "{mon} fainted" message, then return to party loop
        if (IsFieldMessageBoxHidden())
            tState--;
        break;
    case 2:
        if (AllMonsFainted())
        {
            // Battle facilities have their own white out script to handle the challenge loss
#ifdef BUGFIX
            if (CurrentBattlePyramidLocation() || InBattlePike() || InTrainerHillChallenge())
#else
            if (CurrentBattlePyramidLocation() | InBattlePike() || InTrainerHillChallenge())
#endif
                gSpecialVar_Result = FLDPSN_FRONTIER_WHITEOUT;
            else
                gSpecialVar_Result = FLDPSN_WHITEOUT;
        }
        else
        {
            gSpecialVar_Result = FLDPSN_NO_WHITEOUT;
        }
        ScriptContext_Enable();
        DestroyTask(taskId);
        break;
    }
}

#undef tState
#undef tPartyIdx

// Shows a message for each party mon that fainted from poison, then sets gSpecialVar_Result
// to one of the FLDPSN_*WHITEOUT values for the script.
void TryFieldPoisonWhiteOut(void)
{
    CreateTask(Task_TryFieldPoisonWhiteOut, 80);
    ScriptContext_Stop();
}

// Called every few steps: takes 1 HP from each poisoned party mon.
// Returns FLDPSN_FNT if any mon is left at 0 HP, FLDPSN_PSN if any are poisoned, else FLDPSN_NONE.
s32 DoPoisonFieldEffect(void)
{
    int i;
    u32 hp;
    struct Pokemon *pokemon = gPlayerParty;
    u32 numPoisoned = 0;
    u32 numFainted = 0;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(pokemon, MON_DATA_SANITY_HAS_SPECIES) && GetAilmentFromStatus(GetMonData(pokemon, MON_DATA_STATUS)) == AILMENT_PSN)
        {
            // Apply poison damage
            hp = GetMonData(pokemon, MON_DATA_HP);
            if (hp > 0)
                hp--;
            if (hp == 0)
                numFainted++;

            SetMonData(pokemon, MON_DATA_HP, &hp);
            numPoisoned++;
        }
        pokemon++;
    }

    // Do screen flash effect
    if (numFainted != 0 || numPoisoned != 0)
        FldEffPoison_Start();

    if (numFainted != 0)
        return FLDPSN_FNT;

    if (numPoisoned != 0)
        return FLDPSN_PSN;

    return FLDPSN_NONE;
}

#define DEFAULT_MAX_SIZE 0x8000 // was 0x8100 in Ruby/Sapphire

// A mon's size value (0-65535) falls into one of these bands, which maps it onto a scale
// relative to the species' Pokédex height (1000 = exactly the Pokédex height).
struct MonSizeBand
{
    u16 baseScale;  // Scale at the start of the band
    u8 divisor;     // Size values per scale point within the band
    u16 startValue; // First size value in the band
};

static const struct MonSizeBand sMonSizeBands[] =
{
    {  290,   1,     0 },
    {  300,   1,    10 },
    {  400,   2,   110 },
    {  500,   4,   310 },
    {  600,  20,   710 },
    {  700,  50,  2710 },
    {  800, 100,  7710 },
    {  900, 150, 17710 },
    { 1000, 150, 32710 },
    { 1100, 100, 47710 },
    { 1200,  50, 57710 },
    { 1300,  20, 62710 },
    { 1400,   5, 64710 },
    { 1500,   2, 65210 },
    { 1600,   1, 65410 },
    { 1700,   1, 65510 },
};

extern const u8 gText_DecimalPoint[];
extern const u8 gText_Marco[];

#define CM_PER_INCH 2.54

// Builds a mon's 16-bit size value from its IVs and personality.
static u32 GetMonSizeHash(struct Pokemon *pkmn)
{
    u16 personality;
    u16 hpIV, attackIV, defenseIV;
    u16 speedIV, spAtkIV, spDefIV;
    u16 hibyte, lobyte;

    personality = GetMonData(pkmn, MON_DATA_PERSONALITY) & 0xFFFF;
    hpIV = GetMonData(pkmn, MON_DATA_HP_IV) & 0xF;
    attackIV = GetMonData(pkmn, MON_DATA_ATK_IV) & 0xF;
    defenseIV = GetMonData(pkmn, MON_DATA_DEF_IV) & 0xF;
    speedIV = GetMonData(pkmn, MON_DATA_SPEED_IV) & 0xF;
    spAtkIV = GetMonData(pkmn, MON_DATA_SPATK_IV) & 0xF;
    spDefIV = GetMonData(pkmn, MON_DATA_SPDEF_IV) & 0xF;
    hibyte = ((attackIV ^ defenseIV) * hpIV) ^ (personality & 0xFF);
    lobyte = ((spAtkIV ^ spDefIV) * speedIV) ^ (personality >> 8);
    return hibyte * 256 + lobyte;
}

static u8 GetMonSizeBand(u16 sizeValue)
{
    u8 band;

    // BUG: The loop stops before checking the last band's start, so values 65410-65509 are put in
    // the last band instead of the one before it. Since they're below that band's startValue,
    // GetMonSize then underflows and calculates a nonsensical size.
#ifdef BUGFIX
    for (band = 1; band < ARRAY_COUNT(sMonSizeBands); band++)
#else
    for (band = 1; band < ARRAY_COUNT(sMonSizeBands) - 1; band++)
#endif
    {
        if (sizeValue < sMonSizeBands[band].startValue)
            return band - 1;
    }
#ifdef BUGFIX
    return band - 1;
#else
    return band;
#endif
}

// Returns the mon's size in tenths of the Pokédex height unit (i.e. in mm, as heights are in decimeters).
static u32 GetMonSize(u16 species, u16 sizeValue)
{
    u64 baseScale, divisor, startValue;
    u32 height;
    u64 scale;
    u8 band;

    height = GetPokedexHeightWeight(SpeciesToNationalPokedexNum(species), 0);
    band = GetMonSizeBand(sizeValue);
    baseScale = sMonSizeBands[band].baseScale;
    divisor = sMonSizeBands[band].divisor;
    startValue = sMonSizeBands[band].startValue;
    scale = baseScale + (sizeValue - startValue) / divisor;
    return height * scale / 10;
}

static void FormatMonSizeRecord(u8 *string, u32 size)
{
#ifdef UNITS_IMPERIAL
    //Convert size from centimeters to inches
    size = (f64)(size * 10) / (CM_PER_INCH * 10);
#endif

    string = ConvertIntToDecimalStringN(string, size / 10, STR_CONV_MODE_LEFT_ALIGN, 8);
    string = StringAppend(string, gText_DecimalPoint);
    ConvertIntToDecimalStringN(string, size % 10, STR_CONV_MODE_LEFT_ALIGN, 1);
}

// Compares the size of the party mon chosen in gSpecialVar_Result against the record,
// storing the new record if it's larger. The chosen mon's size is put in gStringVar2.
static u8 CompareMonSize(u16 species, u16 *sizeRecord)
{
    struct Pokemon *pkmn;
    vu16 sizeValue;
    u32 newSize;
    u32 oldSize;

    if (gSpecialVar_Result == PARTY_NOTHING_CHOSEN)
        return COMPARE_SIZE_NONE;

    pkmn = &gPlayerParty[gSpecialVar_Result];
    if (GetMonData(pkmn, MON_DATA_IS_EGG) == TRUE)
        return COMPARE_SIZE_INCORRECT_SPECIES;
    if (GetMonData(pkmn, MON_DATA_SPECIES) != species)
        return COMPARE_SIZE_INCORRECT_SPECIES;

    sizeValue = GetMonSizeHash(pkmn);
    newSize = GetMonSize(species, sizeValue);
    oldSize = GetMonSize(species, *sizeRecord);
    FormatMonSizeRecord(gStringVar2, newSize);
    if (newSize <= oldSize)
    {
        return COMPARE_SIZE_SMALLER;
    }
    else
    {
        *sizeRecord = sizeValue;
        return COMPARE_SIZE_LARGER;
    }
}

// Stores species name in gStringVar1, trainer's name in gStringVar2, and size in gStringVar3
static void GetMonSizeRecordInfo(u16 species, u16 *sizeRecord)
{
    u32 size = GetMonSize(species, *sizeRecord);

    FormatMonSizeRecord(gStringVar3, size);
    StringCopy(gStringVar1, gSpeciesNames[species]);
    if (*sizeRecord == DEFAULT_MAX_SIZE)
        StringCopy(gStringVar2, gText_Marco);
    else
        StringCopy(gStringVar2, gSaveBlock2Ptr->playerName);
}

void InitSeedotSizeRecord(void)
{
    VarSet(VAR_SEEDOT_SIZE_RECORD, DEFAULT_MAX_SIZE);
}

void GetSeedotSizeRecordInfo(void)
{
    u16 *sizeRecord = GetVarPointer(VAR_SEEDOT_SIZE_RECORD);

    GetMonSizeRecordInfo(SPECIES_SEEDOT, sizeRecord);
}

void CompareSeedotSize(void)
{
    u16 *sizeRecord = GetVarPointer(VAR_SEEDOT_SIZE_RECORD);

    gSpecialVar_Result = CompareMonSize(SPECIES_SEEDOT, sizeRecord);
}

void InitLotadSizeRecord(void)
{
    VarSet(VAR_LOTAD_SIZE_RECORD, DEFAULT_MAX_SIZE);
}

void GetLotadSizeRecordInfo(void)
{
    u16 *sizeRecord = GetVarPointer(VAR_LOTAD_SIZE_RECORD);

    GetMonSizeRecordInfo(SPECIES_LOTAD, sizeRecord);
}

void CompareLotadSize(void)
{
    u16 *sizeRecord = GetVarPointer(VAR_LOTAD_SIZE_RECORD);

    gSpecialVar_Result = CompareMonSize(SPECIES_LOTAD, sizeRecord);
}

// - 4 for unused gift ribbon bits in MON_DATA_UNUSED_RIBBONS
static const u8 sGiftRibbonsMonDataIds[GIFT_RIBBONS_COUNT - 4] =
{
    MON_DATA_MARINE_RIBBON, MON_DATA_LAND_RIBBON, MON_DATA_SKY_RIBBON,
    MON_DATA_COUNTRY_RIBBON, MON_DATA_NATIONAL_RIBBON, MON_DATA_EARTH_RIBBON,
    MON_DATA_WORLD_RIBBON
};

// Records gift ribbon ribbonId in slot index and gives that slot's ribbon to every non-egg party mon.
void GiveGiftRibbonToParty(u8 index, u8 ribbonId)
{
    s32 i;
    bool32 gotRibbon = FALSE;
    u8 data = 1;
    u8 array[ARRAY_COUNT(sGiftRibbonsMonDataIds)];
    memcpy(array, sGiftRibbonsMonDataIds, sizeof(sGiftRibbonsMonDataIds));

    // UB: There are GIFT_RIBBONS_COUNT slots but only 7 ribbons, so indexes 7-10 read past the end of array.
#ifdef UBFIX
    if (index >= ARRAY_COUNT(array))
        return;
#else
    if (index >= GIFT_RIBBONS_COUNT)
        return;
#endif
    if (ribbonId > MAX_GIFT_RIBBON)
        return;

    gSaveBlock1Ptr->giftRibbons[index] = ribbonId;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        if (GetMonData(&gPlayerParty[i], MON_DATA_SANITY_IS_EGG))
            continue;
        SetMonData(&gPlayerParty[i], array[index], &data);
        gotRibbon = TRUE;
    }
    if (gotRibbon)
        FlagSet(FLAG_SYS_RIBBON_GET);
}
