#include "global.h"
#include "data.h"
#include "pokemon_icon.h"
#include "decoration.h"
#include "battle_main.h"
#include "item.h"
#include "pokeball.h"
#include "region_map.h"

// The purpose of this struct is for outside applications to be
// able to access parts of the ROM or its save file, like a public API.
// In vanilla, it was used by Colosseum and XD to access Pokémon graphics.
//
// If this struct is rearranged in any way, it defeats the purpose of
// having it at all. Applications like PKHex or streaming HUDs may find
// these values useful, so there's some potential benefit to keeping it.
// If there's a compilation problem below, just comment out the assignment
// instead of changing this struct.
struct GFRomHeaderDataLengths
{
    u8 playerName;
    u8 trainerName;
    u8 pokemonName;        // Buffer size
    u8 pokemonNameDisplay; // Displayed size
    u8 moveName;
    u8 itemName;
    u8 berryName;
    u8 abilityName;
    u8 typeName;
    u8 mapNameWidth;
    u8 mapNameMax;
    u8 trainerClassName;
    u8 decorationName;
    u8 pokedexCategory;
    u8 eos;
    u8 frontierTrainerName;
    u8 easyChatWord;
};

struct GFRomHeaderBagCounts
{
    u8 items;
    u8 keyItems;
    u8 pokeballs;
    u8 tmHms;
    u8 berries;
    u8 pcItems;
};

// Set to disable that software's link with this game
struct GFRomHeaderDisabledSoftware
{
    u32 pokemonBox:1;
    u32 colosseum:1;
    u32 unused:30;
};

struct GFRomHeader
{
    u32 version;
    u32 language;
    u8 gameName[32];
    const struct CompressedSpriteSheet *monFrontPics;
    const struct CompressedSpriteSheet *monBackPics;
    const struct CompressedSpritePalette *monNormalPalettes;
    const struct CompressedSpritePalette *monShinyPalettes;
    const u8 *const *monIcons;
    const u8 *monIconPaletteIds;
    const struct SpritePalette *monIconPalettes;
    const u8 (*monSpeciesNames)[];
    const u8 (*moveNames)[];
    const struct Decoration *decorations;
    u32 flagsOffset;
    u32 varsOffset;
    u32 pokedexOffset;
    u32 seen1Offset;
    u32 seen2Offset;
    u32 pokedexVar;
    u32 pokedexFlag;
    u32 mysteryEventFlag;
    u32 pokedexCount;
    struct GFRomHeaderDataLengths dataLengths;
    u32 saveBlock2Size;
    u32 saveBlock1Size;
    u32 partyCountOffset;
    u32 partyOffset;
    u32 warpFlagsOffset;
    u32 trainerIdOffset;
    u32 playerNameOffset;
    u32 playerGenderOffset;
    u32 frontierStatusOffset;
    u32 frontierStatusOffset2;
    u32 externalEventFlagsOffset;
    u32 externalEventDataOffset;
    struct GFRomHeaderDisabledSoftware disabledSoftware;
    const struct SpeciesInfo *speciesInfo;
    const u8 (*abilityNames)[];
    const u8 *const *abilityDescriptions;
    const struct Item *items;
    const struct BattleMove *moves;
    const struct CompressedSpriteSheet *ballGfx;
    const struct CompressedSpritePalette *ballPalettes;
    u32 gcnLinkFlagsOffset;
    u32 gameClearFlag;
    u32 ribbonFlag;
    struct GFRomHeaderBagCounts bagCounts;
    u32 pcItemsOffset;
    u32 giftRibbonsOffset;
    u32 enigmaBerryOffset;
    u32 enigmaBerrySize;
};

// GF linked this at 0x08000100, right after the cartridge header, padded to 0x100 bytes.
// To avoid a changed section attributes warning it's put in a special .text.consts section.
__attribute__((section(".text.consts")))
static const struct GFRomHeader sGFRomHeader = {
    .version = GAME_VERSION,
    .language = GAME_LANGUAGE,
    .gameName = "pokemon emerald version",
    .monFrontPics = gMonFrontPicTable,
    .monBackPics = gMonBackPicTable,
    .monNormalPalettes = gMonPaletteTable,
    .monShinyPalettes = gMonShinyPaletteTable,
    .monIcons = gMonIconTable,
    .monIconPaletteIds = gMonIconPaletteIndices,
    .monIconPalettes = gMonIconPaletteTable,
    .monSpeciesNames = gSpeciesNames,
    .moveNames = gMoveNames,
    .decorations = gDecorations,
    .flagsOffset = offsetof(struct SaveBlock1, flags),
    .varsOffset = offsetof(struct SaveBlock1, vars),
    .pokedexOffset = offsetof(struct SaveBlock2, pokedex),
    .seen1Offset = offsetof(struct SaveBlock1, seen1),
    .seen2Offset = offsetof(struct SaveBlock1, seen2),
    .pokedexVar = VAR_NATIONAL_DEX - VARS_START,
    .pokedexFlag = FLAG_RECEIVED_POKEDEX_FROM_BIRCH,
    .mysteryEventFlag = FLAG_SYS_MYSTERY_EVENT_ENABLE,
    .pokedexCount = NATIONAL_DEX_COUNT,
    .dataLengths = {
        .playerName = PLAYER_NAME_LENGTH,
        .trainerName = TRAINER_NAME_LENGTH,
        .pokemonName = POKEMON_NAME_LENGTH,
        .pokemonNameDisplay = POKEMON_NAME_LENGTH,
        .moveName = MOVE_NAME_LENGTH,
        .itemName = 12, // ITEM_NAME_LENGTH is the padded buffer size
        .berryName = BERRY_NAME_LENGTH,
        .abilityName = ABILITY_NAME_LENGTH,
        .typeName = TYPE_NAME_LENGTH,
        .mapNameWidth = MAP_NAME_LENGTH,
        .mapNameMax = MAP_NAME_MAX_LENGTH,
        .trainerClassName = TRAINER_CLASS_NAME_LENGTH,
        .decorationName = DECORATION_NAME_LENGTH,
        .pokedexCategory = POKEDEX_CATEGORY_NAME_LENGTH,
        .eos = 1,
        .frontierTrainerName = PLAYER_NAME_LENGTH + 1,
        .easyChatWord = EASY_CHAT_WORD_LENGTH,
    },
    .saveBlock2Size = sizeof(struct SaveBlock2),
    .saveBlock1Size = sizeof(struct SaveBlock1),
    .partyCountOffset = offsetof(struct SaveBlock1, playerPartyCount),
    .partyOffset = offsetof(struct SaveBlock1, playerParty),
    .warpFlagsOffset = offsetof(struct SaveBlock2, specialSaveWarpFlags),
    .trainerIdOffset = offsetof(struct SaveBlock2, playerTrainerId),
    .playerNameOffset = offsetof(struct SaveBlock2, playerName),
    .playerGenderOffset = offsetof(struct SaveBlock2, playerGender),
    .frontierStatusOffset = offsetof(struct SaveBlock2, frontier.challengeStatus),
    .frontierStatusOffset2 = offsetof(struct SaveBlock2, frontier.challengeStatus),
    .externalEventFlagsOffset = offsetof(struct SaveBlock1, externalEventFlags),
    .externalEventDataOffset = offsetof(struct SaveBlock1, externalEventData),
    .disabledSoftware = {
        .pokemonBox = FALSE,
        .colosseum = FALSE,
    },
    .speciesInfo = gSpeciesInfo,
    .abilityNames = gAbilityNames,
    .abilityDescriptions = gAbilityDescriptionPointers,
    .items = gItems,
    .moves = gBattleMoves,
    .ballGfx = gBallSpriteSheets,
    .ballPalettes = gBallSpritePalettes,
    .gcnLinkFlagsOffset = offsetof(struct SaveBlock2, gcnLinkFlags),
    .gameClearFlag = FLAG_SYS_GAME_CLEAR,
    .ribbonFlag = FLAG_SYS_RIBBON_GET,
    .bagCounts = {
        .items = BAG_ITEMS_COUNT,
        .keyItems = BAG_KEYITEMS_COUNT,
        .pokeballs = BAG_POKEBALLS_COUNT,
        .tmHms = BAG_TMHM_COUNT,
        .berries = BAG_BERRIES_COUNT,
        .pcItems = PC_ITEMS_COUNT,
    },
    .pcItemsOffset = offsetof(struct SaveBlock1, pcItems),
    .giftRibbonsOffset = offsetof(struct SaveBlock1, giftRibbons),
    .enigmaBerryOffset = offsetof(struct SaveBlock1, enigmaBerry),
    .enigmaBerrySize = sizeof(struct EnigmaBerry),
};

__attribute__((section(".text.consts")))
static const u8 sGFRomHeaderPadding[0x100 - sizeof(struct GFRomHeader)] = {0};
