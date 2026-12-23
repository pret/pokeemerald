#ifdef DEBUG

#include "global.h"
#include "battle_main.h"
#include "bg.h"
#include "international_string_util.h"
#include "script.h"
#include "data.h"
#include "debug_message.h"
#include "decompress.h"
#include "event_object_lock.h"
#include "field_specials.h"
#include "gpu_regs.h"
#include "item.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "pokemon_storage_system.h"
#include "pokemon_summary_screen.h"
#include "random.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text_window.h"
#include "trainer_pokemon_sprites.h"
#include "window.h"
#include "constants/characters.h"
#include "constants/moves.h"
#include "constants/songs.h"
#include "constants/species.h"

#define STEP_BACK 0
#define STEP_FORWARD 1
#define GRAPHICS_CHECK_TRAINER_COUNT 148

static void SpriteCB_CursorStatic(struct Sprite *sprite)
{
}

static const struct SpriteSheet sGraphicsCheckSpriteSheet[];
static const struct SpritePalette sGraphicsCheckPalettes[];
static void PrintPaletteValues(u16 data, u8 x, u8 y, u8 len);
static void ClearMonMakerRect(s32 x, s32 y, s32 w, s32 h);
static void PrintMonMakerText(s32 font, const u8 *s, s32 x, s32 y);
static void PrintMonMakerColoredText(s32 font, const u8 *s, s32 x, s32 y);
static const struct BgTemplate sGraphicsCheckBgTemplates[] = {
    {.bg = 0, .charBaseIndex = 2, .mapBaseIndex = 15, .priority = 3},
};

#define WIN_GRAPHICS_TEST 0
static const struct WindowTemplate sGraphicsCheckWindowTemplates[] = {
    {
        0,
        0,
        0,
        30,
        20,
        15,
        8,
    },
    DUMMY_WIN_TEMPLATE,
};

static void MonMaker_InitScreen(void)
{
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DmaClear32(3, (void *)OAM, OAM_SIZE);
    DmaClear16(3, (void *)PLTT, PLTT_SIZE);
    ResetPaletteFade();
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();
    LoadSpriteSheets((struct SpriteSheet *)sGraphicsCheckSpriteSheet);
    LoadSpritePalettes((struct SpritePalette *)sGraphicsCheckPalettes);
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(DISPCNT_MODE_0, sGraphicsCheckBgTemplates, 1);
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    SetBgTilemapBuffer(0, (u16 *)AllocZeroed(0x800));
    InitWindows(sGraphicsCheckWindowTemplates);
    DeactivateAllTextPrinters();
    ClearGpuRegBits(REG_OFFSET_DISPCNT, (DISPCNT_WIN0_ON | DISPCNT_WIN1_ON));
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    FillWindowPixelBuffer(WIN_GRAPHICS_TEST, 0);
    PutWindowTilemap(WIN_GRAPHICS_TEST);
    CopyWindowToVram(WIN_GRAPHICS_TEST, COPYWIN_FULL);
    ShowBg(0);
    Menu_LoadStdPalAt(BG_PLTT_ID(15));
}

static void CB2_MonMakerMain(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void Task_MonMakerFade(void)
{
    if (gPaletteFade.active == FALSE)
    {
        SetMainCallback2(CB2_MonMakerMain);
        return;
    }
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void Task_MonMakerExitScreen(void)
{
    FreeAllWindowBuffers();
    Free(GetBgTilemapBuffer(0));
    UnlockPlayerFieldControls();
    SetMainCallback2(CB2_ReturnToFieldFadeFromBlack);
}

static void VBlankCB_GraphicsTest(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void PrintGraphicsTestText(const u8 *msg, u8 x, u8 y)
{
    u16 pixelX, pixelY;
    u8 colors[3];
    pixelX = x * 8;
    pixelY = y * 8;
    colors[0] = TEXT_COLOR_WHITE;
    colors[1] = TEXT_COLOR_DARK_GRAY;
    colors[2] = TEXT_COLOR_LIGHT_GRAY;
    AddTextPrinterParameterized3(WIN_GRAPHICS_TEST, FONT_NORMAL, pixelX, pixelY, colors, 0, msg);
}

static void ClearGraphicsTestBox(u8 x1, u8 y1, u8 x2, u8 y2)
{
    FillWindowPixelRect(WIN_GRAPHICS_TEST, TEXT_COLOR_WHITE, x1 * 8, y1 * 8, (x2 - x1) * 8, (y2 - y1) * 8);
}

static void PrintGraphicsTestNumber(u16 num, u8 x, u8 y)
{
    u8 str[4];
    u8 i, digit, started;
    for (i = 0; i < 3; i++)
        str[i] = CHAR_SPACER;
    str[3] = EOS;
    started = 0;
    if ((digit = num / 100))
    {
        str[0] = CHAR_0 + digit;
        started = 1;
    }
    if ((digit = num % 100 / 10) || started)
        str[1] = CHAR_0 + digit;
    str[2] = CHAR_0 + (num % 100 % 10);
    PrintGraphicsTestText(str, x, y);
}

static void PrintMonName(u16 num, u8 x, u8 y)
{
    u8 str[6];
    u8 i;
    for (i = 0; i < 5; i++)
        str[i] = CHAR_SPACE;
    str[5] = EOS;
    i = 0;
    while ((gSpeciesNames[num][i] != EOS) && (i < 5))
    {
        str[i] = gSpeciesNames[num][i];
        i++;
    }
    PrintGraphicsTestText(str, x, y);
}

static u16 StepSpeciesId(u8 mode, u16 num)
{
    switch (mode)
    {
    default:
    case STEP_BACK:
        if (num > 1)
            num--;
        else
            num = 411;
        break;
    case STEP_FORWARD:
        if (num < 411)
            num++;
        else
            num = 1;
        break;
    }
    return num;
}

static u16 StepTrainerId(u8 mode, u16 num)
{
    switch (mode)
    {
    default:
    case STEP_BACK:
        if (num > 0)
            num--;
        else
            num = GRAPHICS_CHECK_TRAINER_COUNT - 1;
        break;
    case STEP_FORWARD:
        if (num < GRAPHICS_CHECK_TRAINER_COUNT - 1)
            num++;
        else
            num = 0;
        break;
    }
    return num;
}

extern void LoadBerryFixGraphics(int idx);

void CB2_DebugBerryFixGraphics(void)
{
    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
        DmaClear32(3, (void *)OAM, OAM_SIZE);
        DmaClear16(3, (void *)PLTT, PLTT_SIZE);
        ResetPaletteFade();
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        gMain.state++;
        break;
    case 1:
        LoadBerryFixGraphics(0);
        gMain.state++;
        break;
    case 2:
        if (!(gMain.newKeys & A_BUTTON))
            return;
        LoadBerryFixGraphics(1);
        gMain.state++;
        break;
    case 3:
        if (!(gMain.newKeys & A_BUTTON))
            return;
        LoadBerryFixGraphics(2);
        gMain.state++;
        break;
    case 4:
        if (!(gMain.newKeys & A_BUTTON))
            return;
        LoadBerryFixGraphics(3);
        gMain.state++;
        break;
    case 5:
        if (!(gMain.newKeys & A_BUTTON))
            return;
        SetMainCallback2(CB2_ReturnToFieldFadeFromBlack);
        break;
    }
}

static void Task_MonMakerStart(u8 id);
static u8 *MonMaker_CopyFormattedNumber(u8 *buf, u32 num, u8 cnt, u8 pal);
static u8 FormatMonMakerField(u8 *buf, u8 id, u8 pal);
static u32 ReadMonMakerField(u8 id);
static void WriteMonMakerField(u32 value, u8 id);
static void MonMaker_PrintPage(void);
static void MonMaker_PrintPageValues(void);
static void MonMaker_AdjustValue(u8 mode);
static void MonMaker_DrawCursor(u8 mode);
static void MonMaker_CalcStatsInit(void);
static void MonMaker_CalcExp(void);
static void MonMaker_CalcBattleStats(void);
static void MonMaker_CalcStatsEnd(void);
typedef struct
{
    struct Pokemon mon;
    u32 values[64];
    u32 previousValue;
    u8 pageIndex;
    u8 cursorIndex;
    u8 digitIndex;
    u8 str[0x100];
} MonMakerState;
typedef struct
{
    u32 min;
    u32 max;
    u8 mode;
    u8 count;
} MonMakerRange;
#define MON_MAKER_RANGE_NUMERIC 0
#define CURSOR_INIT 0
#define CURSOR_INCREMENT 1
#define CURSOR_DECREMENT 2
typedef struct
{
    const u8 *label;
    const MonMakerRange *range;
} MonMakerField;
typedef struct
{
    const u8 *fieldIds;
    u8 numFields;
} MonMakerPage;
typedef struct
{
    const u8 *name;
    u32 statusMask;
} MonMakerStatus;
EWRAM_DATA MonMakerState *gDebugMonMaker = NULL;
#define MON_MAKER_SPECIES 0
static const MonMakerRange sRangeSpecies = {1, 386, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_LEVEL 1
static const MonMakerRange sRangeLevel = {1, 100, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_EXPERIENCE 2
static const MonMakerRange sRangeExperience = {1, 2000000, MON_MAKER_RANGE_NUMERIC, 7};
#define MON_MAKER_TRAINER_ID 3
static const MonMakerRange sRangeTrainerId = {0, 0xffffffff, MON_MAKER_RANGE_NUMERIC, 10};
#define MON_MAKER_PERSONALITY 4
static const MonMakerRange sRangePersonality = {0, 0xffffffff, MON_MAKER_RANGE_NUMERIC, 10};
#define MON_MAKER_GENDER 5
static const MonMakerRange sRangeGender = {0, 2, MON_MAKER_RANGE_NUMERIC, 0xff};
#define MON_MAKER_NATURE 6
static const MonMakerRange sRangeNature = {0, 24, MON_MAKER_RANGE_NUMERIC, 0xff};
#define MON_MAKER_MOVE1 7
static const MonMakerRange sRangeMove1 = {0, (MOVES_COUNT - 1), MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_MOVE2 8
static const MonMakerRange sRangeMove2 = {0, (MOVES_COUNT - 1), MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_MOVE3 9
static const MonMakerRange sRangeMove3 = {0, (MOVES_COUNT - 1), MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_MOVE4 10
static const MonMakerRange sRangeMove4 = {0, (MOVES_COUNT - 1), MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_HELD_ITEM 11
static const MonMakerRange sRangeHeldItem = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_ABILITY 12
static const MonMakerRange sRangeAbility = {0, 1, MON_MAKER_RANGE_NUMERIC, 0xff};
#define MON_MAKER_HP_IV 13
static const MonMakerRange sRangeHpIV = {0, 0x1f, MON_MAKER_RANGE_NUMERIC, 2};
#define MON_MAKER_HP_EV 14
static const MonMakerRange sRangeHpEV = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_ATTACK_IV 15
static const MonMakerRange sRangeAttackIV = {0, 0x1f, MON_MAKER_RANGE_NUMERIC, 2};
#define MON_MAKER_ATTACK_EV 16
static const MonMakerRange sRangeAttackEV = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_DEFENSE_IV 17
static const MonMakerRange sRangeDefenseIV = {0, 0x1f, MON_MAKER_RANGE_NUMERIC, 2};
#define MON_MAKER_DEFENSE_EV 18
static const MonMakerRange sRangeDefenseEV = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_SPEED_IV 19
static const MonMakerRange sRangeSpeedIV = {0, 0x1f, MON_MAKER_RANGE_NUMERIC, 2};
#define MON_MAKER_SPEED_EV 20
static const MonMakerRange sRangeSpeedEV = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_SP_ATTACK_IV 21
static const MonMakerRange sRangeSpAttackIV = {0, 0x1f, MON_MAKER_RANGE_NUMERIC, 2};
#define MON_MAKER_SP_ATTACK_EV 22
static const MonMakerRange sRangeSpAttackEV = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_SP_DEFENSE_IV 23
static const MonMakerRange sRangeSpDefenseIV = {0, 0x1f, MON_MAKER_RANGE_NUMERIC, 2};
#define MON_MAKER_SP_DEFENSE_EV 24
static const MonMakerRange sRangeSpDefenseEV = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_COOL 25
static const MonMakerRange sRangeCool = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_BEAUTY 26
static const MonMakerRange sRangeBeauty = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_CUTE 27
static const MonMakerRange sRangeCute = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_SMART 28
static const MonMakerRange sRangeSmart = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_TOUGH 29
static const MonMakerRange sRangeTough = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_SHEEN 30
static const MonMakerRange sRangeSheen = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_FRIENDSHIP 31
static const MonMakerRange sRangeFriendship = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_POKERUS 32
static const MonMakerRange sRangePokerus = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_EGG 33
static const MonMakerRange sRangeEgg = {0, 1, MON_MAKER_RANGE_NUMERIC, 0xff};
#define MON_MAKER_STATUS 34
static const MonMakerRange sRangeStatus = {0, 6, MON_MAKER_RANGE_NUMERIC, 0xff};
#define MON_MAKER_HP 35
#define MON_MAKER_ATTACK 36
#define MON_MAKER_DEFENSE 37
#define MON_MAKER_SPEED 38
#define MON_MAKER_SP_ATTACK 39
#define MON_MAKER_SP_DEFENSE 40
#define MON_MAKER_FATEFUL_ENCOUNTER 41
static const MonMakerRange sRangeFatefulEncounter = {0, 1, MON_MAKER_RANGE_NUMERIC, 0xff};
#define MON_MAKER_MET_LOCATION 42
static const MonMakerRange sRangeMetLocation = {0, 255, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_MET_LEVEL 43
static const MonMakerRange sRangeMetLevel = {0, 100, MON_MAKER_RANGE_NUMERIC, 3};
#define MON_MAKER_ORIGIN_GAME 44
static const MonMakerRange sRangeOriginGame = {0, 15, MON_MAKER_RANGE_NUMERIC, 2};
#define MON_MAKER_POKE_BALL 45
static const MonMakerRange sRangePokeBall = {0, 15, MON_MAKER_RANGE_NUMERIC, 2};
#define MON_MAKER_BLOCK_BOX_RS 46
static const MonMakerRange sRangeBlockBoxRS = {0, 1, MON_MAKER_RANGE_NUMERIC, 0xff};
#define MON_MAKER_BATTLE_STATS_1 0xfe
#define MON_MAKER_BATTLE_STATS_2 0xfd
const u8 gDebugText_MonMakerBlockBoxRS[] = {CHAR_N, CHAR_O, CHAR_SPACE, CHAR_M, CHAR_O, CHAR_V, CHAR_E, EOS};
static const MonMakerField sMonMakerFields[] = {
    {gDebugText_MonMakerSpecies, &sRangeSpecies}, {gDebugText_MonMakerLevel, &sRangeLevel}, {gDebugText_MonMakerExperience, &sRangeExperience}, {gDebugText_MonMakerTrainerId, &sRangeTrainerId},
    {gDebugText_MonMakerPersonality, &sRangePersonality}, {gDebugText_MonMakerGender, &sRangeGender}, {gDebugText_MonMakerNature, &sRangeNature}, {gDebugText_MonMakerMove1, &sRangeMove1},
    {gDebugText_MonMakerMove2, &sRangeMove2}, {gDebugText_MonMakerMove3, &sRangeMove3}, {gDebugText_MonMakerMove4, &sRangeMove4}, {gDebugText_MonMakerHeldItem, &sRangeHeldItem},
    {gDebugText_MonMakerAbility, &sRangeAbility}, {gDebugText_MonMakerHpIV, &sRangeHpIV}, {gDebugText_MonMakerHpEV, &sRangeHpEV}, {gDebugText_MonMakerAttackIV, &sRangeAttackIV},
    {gDebugText_MonMakerAttackEV, &sRangeAttackEV}, {gDebugText_MonMakerDefenseIV, &sRangeDefenseIV}, {gDebugText_MonMakerDefenseEV, &sRangeDefenseEV}, {gDebugText_MonMakerSpeedIV, &sRangeSpeedIV},
    {gDebugText_MonMakerSpeedEV, &sRangeSpeedEV}, {gDebugText_MonMakerSpAttackIV, &sRangeSpAttackIV}, {gDebugText_MonMakerSpAttackEV, &sRangeSpAttackEV}, {gDebugText_MonMakerSpDefenseIV, &sRangeSpDefenseIV},
    {gDebugText_MonMakerSpDefenseEV, &sRangeSpDefenseEV}, {gDebugText_MonMakerCool, &sRangeCool}, {gDebugText_MonMakerBeauty, &sRangeBeauty}, {gDebugText_MonMakerCute, &sRangeCute},
    {gDebugText_MonMakerSmart, &sRangeSmart}, {gDebugText_MonMakerTough, &sRangeTough}, {gDebugText_MonMakerSheen, &sRangeSheen}, {gDebugText_MonMakerFriendship, &sRangeFriendship},
    {gDebugText_MonMakerPokerus, &sRangePokerus}, {gDebugText_MonMakerEgg, &sRangeEgg}, {gDebugText_MonMakerStatus, &sRangeStatus}, {gDebugText_MonMakerHp, &sRangeSpecies},
    {gDebugText_MonMakerAttack, &sRangeSpecies}, {gDebugText_MonMakerDefense, &sRangeSpecies}, {gDebugText_MonMakerSpeed, &sRangeSpecies}, {gDebugText_MonMakerSpAttack, &sRangeSpecies},
    {gDebugText_MonMakerSpDefense, &sRangeSpecies}, {gDebugText_MonMakerFatefulEncounter, &sRangeFatefulEncounter}, {gDebugText_MonMakerMetLocation, &sRangeMetLocation}, {gDebugText_MonMakerMetLevel, &sRangeMetLevel},
    {gDebugText_MonMakerOriginGame, &sRangeOriginGame}, {gDebugText_MonMakerPokeBall, &sRangePokeBall}, {gDebugText_MonMakerBlockBoxRS, &sRangeBlockBoxRS},
};

static const u8 sMonMakerPage1[] = {MON_MAKER_SPECIES, MON_MAKER_LEVEL, MON_MAKER_EXPERIENCE, MON_MAKER_TRAINER_ID, MON_MAKER_PERSONALITY, MON_MAKER_GENDER, MON_MAKER_NATURE, 0xff};
static const u8 sMonMakerPage2[] = {MON_MAKER_STATUS, MON_MAKER_FRIENDSHIP, MON_MAKER_POKERUS, MON_MAKER_EGG, MON_MAKER_FATEFUL_ENCOUNTER, 0xff};
static const u8 sMonMakerPage3[] = {MON_MAKER_MOVE1, MON_MAKER_MOVE2, MON_MAKER_MOVE3, MON_MAKER_MOVE4, MON_MAKER_HELD_ITEM, MON_MAKER_ABILITY, 0xff};
static const u8 sMonMakerPage4[] = {MON_MAKER_HP_IV,  MON_MAKER_HP_EV,  MON_MAKER_ATTACK_IV,      MON_MAKER_ATTACK_EV,
                           MON_MAKER_DEFENSE_IV, MON_MAKER_DEFENSE_EV, MON_MAKER_BATTLE_STATS_1, 0xff};
static const u8 sMonMakerPage5[] = {MON_MAKER_SPEED_IV,   MON_MAKER_SPEED_EV,   MON_MAKER_SP_ATTACK_IV,    MON_MAKER_SP_ATTACK_EV,
                           MON_MAKER_SP_DEFENSE_IV, MON_MAKER_SP_DEFENSE_EV, MON_MAKER_BATTLE_STATS_2, 0xff};
static const u8 sMonMakerPage6[] = {MON_MAKER_COOL, MON_MAKER_BEAUTY, MON_MAKER_CUTE, MON_MAKER_SMART, MON_MAKER_TOUGH, MON_MAKER_SHEEN, 0xff};
static const u8 sMonMakerPage7[] = {MON_MAKER_MET_LOCATION, MON_MAKER_MET_LEVEL, MON_MAKER_ORIGIN_GAME, MON_MAKER_POKE_BALL, MON_MAKER_BLOCK_BOX_RS, 0xff};
#define MON_MAKER_PAGE_COUNT 7
static const MonMakerPage sMonMakerPages[] = {{sMonMakerPage1, 5}, {sMonMakerPage2, 5}, {sMonMakerPage3, 6}, {sMonMakerPage4, 6}, {sMonMakerPage5, 6}, {sMonMakerPage6, 6}, {sMonMakerPage7, 5}};
static const MonMakerStatus sMonMakerStatuses[] = {
    {gDebugText_MonMakerHealthy, 0x00000000}, {gDebugText_MonMakerSleep, 0x00000001}, {gDebugText_MonMakerPoison, 0x00000008}, {gDebugText_MonMakerBurn, 0x00000010},
    {gDebugText_MonMakerFreeze, 0x00000020}, {gDebugText_MonMakerParalysis, 0x00000040}, {gDebugText_MonMakerToxic, 0x00000080},
};

static void MonMaker_InitWork(void)
{
    u16 i;
    for (i = 0; i < 64; i++)
        gDebugMonMaker->values[i] = 0;
    gDebugMonMaker->values[MON_MAKER_SPECIES] = 252;
    gDebugMonMaker->values[MON_MAKER_TRAINER_ID] = (gSaveBlock2Ptr->playerTrainerId[0] << 0) | (gSaveBlock2Ptr->playerTrainerId[1] << 8) |
                                    (gSaveBlock2Ptr->playerTrainerId[2] << 16) | (gSaveBlock2Ptr->playerTrainerId[3] << 24);
    gDebugMonMaker->values[MON_MAKER_PERSONALITY] = (Random() << 16) | (Random());
    gDebugMonMaker->values[MON_MAKER_LEVEL] = 1;
    gDebugMonMaker->values[MON_MAKER_EXPERIENCE] = 1;
    gDebugMonMaker->values[MON_MAKER_MET_LOCATION] = 0;
    gDebugMonMaker->values[MON_MAKER_MET_LEVEL] = 2;
    gDebugMonMaker->values[MON_MAKER_ORIGIN_GAME] = gGameVersion;
    gDebugMonMaker->values[MON_MAKER_POKE_BALL] = 1;
    MonMaker_CalcStatsInit();
}

static u8 MonMaker_SaveMon(struct Pokemon *data)
{
    u8 i;
    GetSetPokedexFlag(gDebugMonMaker->values[MON_MAKER_SPECIES], FLAG_SET_SEEN);
    GetSetPokedexFlag(gDebugMonMaker->values[MON_MAKER_SPECIES], FLAG_SET_CAUGHT);
    for (i = 0; i < 6; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, 0) == 0)
        {
            gPlayerParty[i] = *data;
            gPlayerPartyCount = i + 1;
            return 0;
        }
    }
    CopyMonToPC(&(gDebugMonMaker->mon));
    ShouldShowBoxWasFullMessage();
    return 1;
}

void DebugMonMaker_Init(void)
{
    u8 taskId;
    MonMaker_InitScreen();
    BeginNormalPaletteFade(0xffffffff, 0, 16, 0, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_GraphicsTest);
    SetMainCallback2(Task_MonMakerFade);
    ClearGraphicsTestBox(0, 0, 29, 3);
    {
        static const u8 col[3] = {TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
        s32 x;
        x = GetStringCenterAlignXOffset(FONT_NARROW, gDebugText_MonMakerControls, 232);
        AddTextPrinterParameterized3(WIN_GRAPHICS_TEST, FONT_NARROW, x, 5, col, 0, gDebugText_MonMakerControls);
    }
    gDebugMonMaker = (MonMakerState *)Alloc(sizeof(MonMakerState));
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_OBJ_ON);
    taskId = CreateTask(Task_MonMakerStart, 0);
    MonMaker_InitWork();
    gDebugMonMaker->pageIndex = 0;
    gDebugMonMaker->cursorIndex = 0;
}

static void Task_MonMakerDrawPage(u8 id);
static void Task_MonMakerBrowse(u8 id);
static void Task_MonMakerEditValue(u8 id);
static void Task_MonMakerExit(u8 id);
static void MonMaker_CloseTask(u8 id);

static void Task_MonMakerStart(u8 id)
{
    gTasks[id].func = Task_MonMakerDrawPage;
}

static void Task_MonMakerDrawPage(u8 id)
{
    MonMaker_PrintPage();
    MonMaker_DrawCursor(CURSOR_INIT);
    gTasks[id].func = Task_MonMakerBrowse;
}

static void Task_MonMakerBrowse(u8 id)
{
    u8 saved;
    if (gMain.newKeys & A_BUTTON)
    {
        gDebugMonMaker->previousValue = gDebugMonMaker->values[sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[gDebugMonMaker->cursorIndex]];
        gDebugMonMaker->digitIndex = 0;
        MonMaker_PrintPageValues();
        gTasks[id].func = Task_MonMakerEditValue;
        return;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        BeginNormalPaletteFade(0xffffffff, 0, 0, 16, 0);
        SetMainCallback2(Task_MonMakerFade);
        gTasks[id].func = MonMaker_CloseTask;
        return;
    }
    if (gMain.newKeys & START_BUTTON)
    {
        PlaySE(SE_SELECT);
        MonMaker_CalcStatsEnd();
        saved = MonMaker_SaveMon(&(gDebugMonMaker->mon));
        ClearGraphicsTestBox(3, 8, 26, 11);
        if (saved)
            PrintGraphicsTestText(gDebugText_MonMakerSentToBox, 4, 9);
        else
            PrintGraphicsTestText(gDebugText_MonMakerSentToParty, 4, 9);
        gTasks[id].func = Task_MonMakerExit;
        return;
    }
    if (gMain.newKeys & DPAD_UP)
    {
        MonMaker_DrawCursor(CURSOR_DECREMENT);
        return;
    }
    if (gMain.newKeys & DPAD_DOWN)
    {
        MonMaker_DrawCursor(CURSOR_INCREMENT);
        return;
    }
    if ((gMain.newKeys & L_BUTTON) && (gDebugMonMaker->pageIndex > 0))
    {
        gDebugMonMaker->pageIndex--;
        gDebugMonMaker->cursorIndex = 0;
        gTasks[id].func = Task_MonMakerDrawPage;
        return;
    }
    if ((gMain.newKeys & R_BUTTON) && (gDebugMonMaker->pageIndex < MON_MAKER_PAGE_COUNT - 1))
    {
        gDebugMonMaker->pageIndex++;
        gDebugMonMaker->cursorIndex = 0;
        gTasks[id].func = Task_MonMakerDrawPage;
        return;
    }
}

static void Task_MonMakerEditValue(u8 id)
{
    u8 fieldId;
    fieldId = sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[gDebugMonMaker->cursorIndex];
    if (gMain.newKeys & A_BUTTON)
    {
        gTasks[id].func = Task_MonMakerDrawPage;
        return;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        gDebugMonMaker->values[fieldId] = gDebugMonMaker->previousValue;
        gTasks[id].func = Task_MonMakerDrawPage;
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        MonMaker_AdjustValue(CURSOR_INCREMENT);
        MonMaker_PrintPageValues();
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        MonMaker_AdjustValue(CURSOR_DECREMENT);
        MonMaker_PrintPageValues();
        return;
    }
    if (sMonMakerFields[fieldId].range->count != 0xff)
    {
        if ((gMain.newKeys & DPAD_LEFT) && (gDebugMonMaker->digitIndex < sMonMakerFields[fieldId].range->count - 1))
        {
            gDebugMonMaker->digitIndex++;
            MonMaker_PrintPageValues();
            return;
        }
        if ((gMain.newKeys & DPAD_RIGHT) && (gDebugMonMaker->digitIndex > 0))
        {
            gDebugMonMaker->digitIndex--;
            MonMaker_PrintPageValues();
            return;
        }
    }
}

static void Task_MonMakerExit(u8 id)
{
    if (gMain.newKeys & A_BUTTON)
    {
        gTasks[id].func = Task_MonMakerDrawPage;
        return;
    }
}

static void MonMaker_CloseTask(u8 id)
{
    Free(gDebugMonMaker);
    DestroyTask(id);
    SetMainCallback2(Task_MonMakerExitScreen);
}

static u8 FormatMonMakerField(u8 *buf, u8 id, u8 pal)
{
    enum
    {
        VX = 104
    };
    u8 digitCount, digitsWidth, *p;
    if (id == MON_MAKER_BATTLE_STATS_1)
    {
        p = buf;
        p = StringCopy(p, gDebugText_MonMakerHp);
        *p++ = CHAR_COLON;
        *p++ = CHAR_SPACE;
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[MON_MAKER_HP], 3, TEXT_COLOR_WHITE);
        *p++ = CHAR_COMMA;
        *p++ = CHAR_SPACER;
        p = StringCopy(p, gDebugText_MonMakerAttack);
        *p++ = CHAR_COLON;
        *p++ = CHAR_SPACE;
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[MON_MAKER_ATTACK], 3, TEXT_COLOR_WHITE);
        *p++ = CHAR_COMMA;
        *p++ = CHAR_SPACER;
        p = StringCopy(p, gDebugText_MonMakerDefense);
        *p++ = CHAR_COLON;
        *p++ = CHAR_SPACE;
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[MON_MAKER_DEFENSE], 3, TEXT_COLOR_WHITE);
        return 0;
    }
    if (id == MON_MAKER_BATTLE_STATS_2)
    {
        p = buf;
        p = StringCopy(p, gDebugText_MonMakerSpeed);
        *p++ = CHAR_COLON;
        *p++ = CHAR_SPACE;
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[MON_MAKER_SPEED], 3, TEXT_COLOR_WHITE);
        *p++ = CHAR_COMMA;
        *p++ = CHAR_SPACER;
        p = StringCopy(p, gDebugText_MonMakerSpAttack);
        *p++ = CHAR_COLON;
        *p++ = CHAR_SPACE;
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[MON_MAKER_SP_ATTACK], 3, TEXT_COLOR_WHITE);
        *p++ = CHAR_COMMA;
        *p++ = CHAR_SPACER;
        p = StringCopy(p, gDebugText_MonMakerSpDefense);
        *p++ = CHAR_COLON;
        *p++ = CHAR_SPACE;
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[MON_MAKER_SP_DEFENSE], 3, TEXT_COLOR_WHITE);
        return 0;
    }
    p = buf;
    p = StringCopy(p, sMonMakerFields[id].label);
    *p++ = EXT_CTRL_CODE_BEGIN;
    *p++ = EXT_CTRL_CODE_SKIP_TO;
    *p++ = VX;
    *p = EOS;
    digitCount = sMonMakerFields[id].range->count;
    digitsWidth = digitCount * 4;
    switch (id)
    {
    default:
        buf[0] = EOS;
        break;
    case MON_MAKER_SPECIES:
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[id], digitCount, pal);
        *p++ = CHAR_SPACER;
        *p++ = EXT_CTRL_CODE_BEGIN;
        *p++ = EXT_CTRL_CODE_COLOR;
        *p++ = pal;
        p = StringCopy(p, gSpeciesNames[NationalPokedexNumToSpecies(gDebugMonMaker->values[id])]);
        break;
    case MON_MAKER_GENDER:
        switch (gDebugMonMaker->values[id])
        {
        case 0:
            p = StringCopy(p, gDebugText_MonMakerFemale);
            break;
        case 1:
            p = StringCopy(p, gDebugText_MonMakerNone);
            break;
        case 2:
            p = StringCopy(p, gDebugText_MonMakerMale);
            break;
        }
        break;
    case MON_MAKER_MOVE1:
    case MON_MAKER_MOVE2:
    case MON_MAKER_MOVE3:
    case MON_MAKER_MOVE4:
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[id], digitCount, pal);
        *p++ = CHAR_SPACER;
        *p++ = EXT_CTRL_CODE_BEGIN;
        *p++ = EXT_CTRL_CODE_COLOR;
        *p++ = pal;
        p = StringCopy(p, gMoveNames[gDebugMonMaker->values[id]]);
        break;
    case MON_MAKER_HELD_ITEM:
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[id], digitCount, pal);
        *p++ = CHAR_SPACER;
        *p++ = EXT_CTRL_CODE_BEGIN;
        *p++ = EXT_CTRL_CODE_COLOR;
        *p++ = pal;
        if (gDebugMonMaker->values[id])
            p = StringCopy(p, GetItemName(gDebugMonMaker->values[id]));
        else
            p = StringCopy(p, gDebugText_MonMakerNone);
        break;
    case MON_MAKER_ABILITY:
        p = StringCopy(p, gAbilityNames[GetAbilityBySpecies(NationalPokedexNumToSpecies(gDebugMonMaker->values[MON_MAKER_SPECIES]),
                                                            gDebugMonMaker->values[id])]);
        break;
    case MON_MAKER_STATUS:
        p = StringCopy(p, sMonMakerStatuses[gDebugMonMaker->values[id]].name);
        break;
    case MON_MAKER_TRAINER_ID:
    case MON_MAKER_PERSONALITY:
    case MON_MAKER_HP_IV:
    case MON_MAKER_ATTACK_IV:
    case MON_MAKER_DEFENSE_IV:
    case MON_MAKER_SPEED_IV:
    case MON_MAKER_SP_ATTACK_IV:
    case MON_MAKER_SP_DEFENSE_IV:
    case MON_MAKER_LEVEL:
    case MON_MAKER_HP_EV:
    case MON_MAKER_ATTACK_EV:
    case MON_MAKER_DEFENSE_EV:
    case MON_MAKER_SPEED_EV:
    case MON_MAKER_SP_ATTACK_EV:
    case MON_MAKER_SP_DEFENSE_EV:
    case MON_MAKER_COOL:
    case MON_MAKER_BEAUTY:
    case MON_MAKER_CUTE:
    case MON_MAKER_SMART:
    case MON_MAKER_TOUGH:
    case MON_MAKER_SHEEN:
    case MON_MAKER_FRIENDSHIP:
    case MON_MAKER_POKERUS:
    case MON_MAKER_EXPERIENCE:
    case MON_MAKER_MET_LOCATION:
    case MON_MAKER_MET_LEVEL:
    case MON_MAKER_ORIGIN_GAME:
    case MON_MAKER_POKE_BALL:
        p = MonMaker_CopyFormattedNumber(p, gDebugMonMaker->values[id], digitCount, pal);
        break;
    case MON_MAKER_EGG:
    case MON_MAKER_FATEFUL_ENCOUNTER:
        if (gDebugMonMaker->values[id])
            p = StringCopy(p, gDebugText_MonMakerOn);
        else
            p = StringCopy(p, gDebugText_MonMakerOff);
        break;
    case MON_MAKER_BLOCK_BOX_RS:
        if (gDebugMonMaker->values[id])
            p = StringCopy(p, gDebugText_MonMakerOn);
        else
            p = StringCopy(p, gDebugText_MonMakerOff);
        break;
    case MON_MAKER_NATURE:
        p = StringCopy(p, gNatureNamePointers[gDebugMonMaker->values[id]]);
        break;
    }
    return 0;
}

static u32 ReadMonMakerField(u8 id)
{
    u32 value;
    switch (id)
    {
    default:
        value = gDebugMonMaker->values[id];
        break;
    }
    return value;
}

static void WriteMonMakerField(u32 value, u8 id)
{
    switch (id)
    {
    default:
        gDebugMonMaker->values[id] = value;
        break;
    case MON_MAKER_SPECIES:
    case MON_MAKER_PERSONALITY:
    case MON_MAKER_TRAINER_ID:
        gDebugMonMaker->values[id] = value;
        MonMaker_CalcStatsInit();
        break;
    case MON_MAKER_LEVEL:
        gDebugMonMaker->values[id] = value;
        gDebugMonMaker->values[MON_MAKER_EXPERIENCE] =
            gExperienceTables[gSpeciesInfo[NationalPokedexNumToSpecies(gDebugMonMaker->values[MON_MAKER_SPECIES])].growthRate][value];
        MonMaker_CalcStatsInit();
        break;
    case MON_MAKER_EXPERIENCE:
        gDebugMonMaker->values[id] = value;
        MonMaker_CalcExp();
        break;
    case MON_MAKER_HP_IV:
    case MON_MAKER_ATTACK_IV:
    case MON_MAKER_DEFENSE_IV:
    case MON_MAKER_SPEED_IV:
    case MON_MAKER_SP_ATTACK_IV:
    case MON_MAKER_SP_DEFENSE_IV:
    case MON_MAKER_HP_EV:
    case MON_MAKER_ATTACK_EV:
    case MON_MAKER_DEFENSE_EV:
    case MON_MAKER_SPEED_EV:
    case MON_MAKER_SP_ATTACK_EV:
    case MON_MAKER_SP_DEFENSE_EV:
        gDebugMonMaker->values[id] = value;
        MonMaker_CalcBattleStats();
        break;
    }
}

static void MonMaker_CalcStatsInit(void)
{
    u32 ivs;
    ivs =
        ((gDebugMonMaker->values[MON_MAKER_HP_IV] & 0x0000001f) << 0) | ((gDebugMonMaker->values[MON_MAKER_ATTACK_IV] & 0x0000001f) << 5) |
        ((gDebugMonMaker->values[MON_MAKER_DEFENSE_IV] & 0x0000001f) << 10) | ((gDebugMonMaker->values[MON_MAKER_SPEED_IV] & 0x0000001f) << 15) |
        ((gDebugMonMaker->values[MON_MAKER_SP_ATTACK_IV] & 0x0000001f) << 20) | ((gDebugMonMaker->values[MON_MAKER_SP_DEFENSE_IV] & 0x0000001f) << 25);
    CreateMon(&(gDebugMonMaker->mon), NationalPokedexNumToSpecies(gDebugMonMaker->values[MON_MAKER_SPECIES]),
              gDebugMonMaker->values[MON_MAKER_LEVEL], ivs, 1, gDebugMonMaker->values[MON_MAKER_PERSONALITY], 1, gDebugMonMaker->values[MON_MAKER_TRAINER_ID]);
    gDebugMonMaker->values[MON_MAKER_GENDER] = ((u8)(GetMonGender(&(gDebugMonMaker->mon)) + 2));
    gDebugMonMaker->values[MON_MAKER_NATURE] = GetNature(&(gDebugMonMaker->mon));
    gDebugMonMaker->values[MON_MAKER_MOVE1] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE1);
    gDebugMonMaker->values[MON_MAKER_MOVE2] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE2);
    gDebugMonMaker->values[MON_MAKER_MOVE3] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE3);
    gDebugMonMaker->values[MON_MAKER_MOVE4] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE4);
    gDebugMonMaker->values[MON_MAKER_EXPERIENCE] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_EXP);
    gDebugMonMaker->values[MON_MAKER_HP] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MAX_HP);
    gDebugMonMaker->values[MON_MAKER_ATTACK] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_ATK);
    gDebugMonMaker->values[MON_MAKER_DEFENSE] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_DEF);
    gDebugMonMaker->values[MON_MAKER_SPEED] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPEED);
    gDebugMonMaker->values[MON_MAKER_SP_ATTACK] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPATK);
    gDebugMonMaker->values[MON_MAKER_SP_DEFENSE] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPDEF);
}

static void MonMaker_CalcExp(void)
{
    u32 unused;
    unused = 0;
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_EXP, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_EXPERIENCE])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE1, (u8 *)&unused);
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE2, (u8 *)&unused);
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE3, (u8 *)&unused);
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE4, (u8 *)&unused);
    CalculateMonStats(&(gDebugMonMaker->mon));
    GiveMonInitialMoveset(&(gDebugMonMaker->mon));
    gDebugMonMaker->values[MON_MAKER_LEVEL] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_LEVEL);
    gDebugMonMaker->values[MON_MAKER_MOVE1] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE1);
    gDebugMonMaker->values[MON_MAKER_MOVE2] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE2);
    gDebugMonMaker->values[MON_MAKER_MOVE3] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE3);
    gDebugMonMaker->values[MON_MAKER_MOVE4] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MOVE4);
    gDebugMonMaker->values[MON_MAKER_HP] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MAX_HP);
    gDebugMonMaker->values[MON_MAKER_ATTACK] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_ATK);
    gDebugMonMaker->values[MON_MAKER_DEFENSE] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_DEF);
    gDebugMonMaker->values[MON_MAKER_SPEED] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPEED);
    gDebugMonMaker->values[MON_MAKER_SP_ATTACK] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPATK);
    gDebugMonMaker->values[MON_MAKER_SP_DEFENSE] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPDEF);
}

static void MonMaker_CalcBattleStats(void)
{
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_HP_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_HP_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_HP_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_HP_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_ATK_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_ATTACK_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_ATK_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_ATTACK_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_DEF_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_DEFENSE_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_DEF_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_DEFENSE_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPEED_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SPEED_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPEED_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SPEED_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPATK_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SP_ATTACK_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPATK_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SP_ATTACK_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPDEF_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SP_DEFENSE_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPDEF_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SP_DEFENSE_EV])));
    CalculateMonStats(&(gDebugMonMaker->mon));
    gDebugMonMaker->values[MON_MAKER_HP] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_MAX_HP);
    gDebugMonMaker->values[MON_MAKER_ATTACK] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_ATK);
    gDebugMonMaker->values[MON_MAKER_DEFENSE] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_DEF);
    gDebugMonMaker->values[MON_MAKER_SPEED] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPEED);
    gDebugMonMaker->values[MON_MAKER_SP_ATTACK] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPATK);
    gDebugMonMaker->values[MON_MAKER_SP_DEFENSE] = GetMonData(&(gDebugMonMaker->mon), MON_DATA_SPDEF);
}

static void MonMaker_CalcStatsEnd(void)
{
    u32 ivs;
    ivs =
        ((gDebugMonMaker->values[MON_MAKER_HP_IV] & 0x0000001f) << 0) | ((gDebugMonMaker->values[MON_MAKER_ATTACK_IV] & 0x0000001f) << 5) |
        ((gDebugMonMaker->values[MON_MAKER_DEFENSE_IV] & 0x0000001f) << 10) | ((gDebugMonMaker->values[MON_MAKER_SPEED_IV] & 0x0000001f) << 15) |
        ((gDebugMonMaker->values[MON_MAKER_SP_ATTACK_IV] & 0x0000001f) << 20) | ((gDebugMonMaker->values[MON_MAKER_SP_DEFENSE_IV] & 0x0000001f) << 25);
    CreateMon(&(gDebugMonMaker->mon), NationalPokedexNumToSpecies(gDebugMonMaker->values[MON_MAKER_SPECIES]),
              gDebugMonMaker->values[MON_MAKER_LEVEL], ivs, 1, gDebugMonMaker->values[MON_MAKER_PERSONALITY], 1, gDebugMonMaker->values[MON_MAKER_TRAINER_ID]);
    if (gDebugMonMaker->values[MON_MAKER_MOVE1])
    {
        SetMonMoveSlot(&(gDebugMonMaker->mon), gDebugMonMaker->values[MON_MAKER_MOVE1], 0);
    }
    if (gDebugMonMaker->values[MON_MAKER_MOVE2])
    {
        SetMonMoveSlot(&(gDebugMonMaker->mon), gDebugMonMaker->values[MON_MAKER_MOVE2], 1);
    }
    if (gDebugMonMaker->values[MON_MAKER_MOVE3])
    {
        SetMonMoveSlot(&(gDebugMonMaker->mon), gDebugMonMaker->values[MON_MAKER_MOVE3], 2);
    }
    if (gDebugMonMaker->values[MON_MAKER_MOVE4])
    {
        SetMonMoveSlot(&(gDebugMonMaker->mon), gDebugMonMaker->values[MON_MAKER_MOVE4], 3);
    }
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_EXP, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_EXPERIENCE])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_HP_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_HP_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_HP_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_HP_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_ATK_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_ATTACK_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_ATK_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_ATTACK_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_DEF_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_DEFENSE_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_DEF_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_DEFENSE_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPEED_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SPEED_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPEED_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SPEED_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPATK_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SP_ATTACK_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPATK_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SP_ATTACK_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPDEF_IV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SP_DEFENSE_IV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SPDEF_EV, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SP_DEFENSE_EV])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_COOL, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_COOL])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_BEAUTY, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_BEAUTY])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_CUTE, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_CUTE])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SMART, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SMART])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_TOUGH, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_TOUGH])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_SHEEN, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_SHEEN])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_FRIENDSHIP, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_FRIENDSHIP])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_POKERUS, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_POKERUS])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_HELD_ITEM, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_HELD_ITEM])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_ABILITY_NUM, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_ABILITY])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_MODERN_FATEFUL_ENCOUNTER, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_FATEFUL_ENCOUNTER])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_MET_LOCATION, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_MET_LOCATION])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_MET_LEVEL, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_MET_LEVEL])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_MET_GAME, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_ORIGIN_GAME])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_POKEBALL, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_POKE_BALL])));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_STATUS,
               (u8 *)(&(sMonMakerStatuses[gDebugMonMaker->values[MON_MAKER_STATUS]].statusMask)));
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_IS_EGG, (u8 *)(&(gDebugMonMaker->values[MON_MAKER_EGG])));
    {
        struct BoxPokemon *PPP;
        PPP = &gDebugMonMaker->mon.box;
        PPP->blockBoxRS = gDebugMonMaker->values[MON_MAKER_BLOCK_BOX_RS];
    }
    if (gDebugMonMaker->values[MON_MAKER_EGG])
    {
        u8 tmp;
        SetMonData(&(gDebugMonMaker->mon), MON_DATA_NICKNAME, (u8 *)gDebugText_MonMakerEggName);
        tmp = LANGUAGE_JAPANESE;
        SetMonData(&(gDebugMonMaker->mon), MON_DATA_LANGUAGE, &tmp);
    }
    SetMonData(&(gDebugMonMaker->mon), MON_DATA_OT_NAME, (u8 *)gDebugText_MonMakerTrainerName);
    CalculateMonStats(&(gDebugMonMaker->mon));
}

static void MonMaker_DrawCursor(u8 mode)
{
    u8 cursorStr[] = {CHAR_BLACK_TRIANGLE, EOS};
    u8 spaceStr[] = {EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_CLEAR, 8, EOS};
    switch (mode)
    {
    case CURSOR_INIT:
        PrintGraphicsTestText(cursorStr, 1, 5 + gDebugMonMaker->cursorIndex * 2);
        break;
    case CURSOR_INCREMENT:
        if (gDebugMonMaker->cursorIndex < (sMonMakerPages[gDebugMonMaker->pageIndex].numFields - 1))
        {
            PrintGraphicsTestText(spaceStr, 1, 5 + gDebugMonMaker->cursorIndex * 2);
            gDebugMonMaker->cursorIndex++;
            PrintGraphicsTestText(cursorStr, 1, 5 + gDebugMonMaker->cursorIndex * 2);
        }
        break;
    case CURSOR_DECREMENT:
        if (gDebugMonMaker->cursorIndex > 0)
        {
            PrintGraphicsTestText(spaceStr, 1, 5 + gDebugMonMaker->cursorIndex * 2);
            gDebugMonMaker->cursorIndex--;
            PrintGraphicsTestText(cursorStr, 1, 5 + gDebugMonMaker->cursorIndex * 2);
        }
        break;
    }
}

static void MonMaker_PrintPage(void)
{
    u16 i;
    ClearMonMakerRect(0, 4, 29, 15);
    i = 0;
    while (sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[i] != 0xff)
    {
        gDebugMonMaker->str[0] = EXT_CTRL_CODE_BEGIN;
        gDebugMonMaker->str[1] = EXT_CTRL_CODE_COLOR;
        gDebugMonMaker->str[2] = TEXT_COLOR_WHITE;
        FormatMonMakerField(&gDebugMonMaker->str[3], sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[i], TEXT_COLOR_WHITE);
        PrintMonMakerText(FONT_NORMAL, gDebugMonMaker->str, 2, 5 + i * 2);
        i++;
    }
    CopyWindowToVram(WIN_GRAPHICS_TEST, COPYWIN_FULL);
}

static void MonMaker_PrintPageValues(void)
{
    u16 i;
    ClearMonMakerRect(1, 4, 27, 15);
    i = 0;
    while (sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[i] != 0xff)
    {
        gDebugMonMaker->str[0] = EXT_CTRL_CODE_BEGIN;
        gDebugMonMaker->str[1] = EXT_CTRL_CODE_COLOR;
        if (i == gDebugMonMaker->cursorIndex)
        {
            gDebugMonMaker->str[2] = TEXT_COLOR_RED;
            FormatMonMakerField(&gDebugMonMaker->str[3], sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[i], TEXT_COLOR_RED);
        }
        else
        {
            gDebugMonMaker->str[2] = TEXT_COLOR_WHITE;
            FormatMonMakerField(&gDebugMonMaker->str[3], sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[i], TEXT_COLOR_WHITE);
        }
        PrintMonMakerText(FONT_NORMAL, gDebugMonMaker->str, 2, 5 + i * 2);
        i++;
    }
    CopyWindowToVram(WIN_GRAPHICS_TEST, COPYWIN_FULL);
}

static const u32 sMonMakerStepValues[] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000};

static void MonMaker_AdjustValue(u8 mode)
{
    u32 data, dataMin, dataMax, value;
    data = ReadMonMakerField(sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[gDebugMonMaker->cursorIndex]);
    dataMin = sMonMakerFields[sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[gDebugMonMaker->cursorIndex]].range->min;
    dataMax = sMonMakerFields[sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[gDebugMonMaker->cursorIndex]].range->max;
    value = sMonMakerStepValues[gDebugMonMaker->digitIndex];
    switch (sMonMakerFields[sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[gDebugMonMaker->cursorIndex]].range->mode)
    {
    case MON_MAKER_RANGE_NUMERIC:
        switch (mode)
        {
        case CURSOR_INCREMENT:
            if (data < dataMax - value)
                data += value;
            else
            {
                if (data < dataMax)
                    data = dataMax;
                else
                    data = dataMin;
            }
            break;
        case CURSOR_DECREMENT:
            if (data > dataMin + value)
                data -= value;
            else
            {
                if (data > dataMin)
                    data = dataMin;
                else
                    data = dataMax;
            }
            break;
        }
        break;
    }
    WriteMonMakerField(data, sMonMakerPages[gDebugMonMaker->pageIndex].fieldIds[gDebugMonMaker->cursorIndex]);
}

static void MonMaker_SetNumericField(u8 *buf, u8 num, u8 pal, u8 cp)
{
    *buf = EXT_CTRL_CODE_BEGIN;
    buf++;
    *buf = EXT_CTRL_CODE_COLOR;
    buf++;
    if (pal == TEXT_COLOR_RED)
    {
        if (cp == gDebugMonMaker->digitIndex)
            *buf = TEXT_COLOR_LIGHT_GREEN;
        else
            *buf = TEXT_COLOR_RED;
    }
    else
    {
        *buf = TEXT_COLOR_WHITE;
    }
    buf++;
    *buf = CHAR_0 + num;
}

static u8 *MonMaker_CopyFormattedNumber(u8 *buf, u32 num, u8 cnt, u8 pal)
{
    u8 i;
    i = 0;
    switch (cnt)
    {
    default:
    case 10:
        MonMaker_SetNumericField(&buf[i], num / 1000000000, pal, 9);
        num = num % 1000000000;
        i += 4;
    case 9:
        MonMaker_SetNumericField(&buf[i], num / 100000000, pal, 8);
        num = num % 100000000;
        i += 4;
    case 8:
        MonMaker_SetNumericField(&buf[i], num / 10000000, pal, 7);
        num = num % 10000000;
        i += 4;
    case 7:
        MonMaker_SetNumericField(&buf[i], num / 1000000, pal, 6);
        num = num % 1000000;
        i += 4;
    case 6:
        MonMaker_SetNumericField(&buf[i], num / 100000, pal, 5);
        num = num % 100000;
        i += 4;
    case 5:
        MonMaker_SetNumericField(&buf[i], num / 10000, pal, 4);
        num = num % 10000;
        i += 4;
    case 4:
        MonMaker_SetNumericField(&buf[i], num / 1000, pal, 3);
        num = num % 1000;
        i += 4;
    case 3:
        MonMaker_SetNumericField(&buf[i], num / 100, pal, 2);
        num = num % 100;
        i += 4;
    case 2:
        MonMaker_SetNumericField(&buf[i], num / 10, pal, 1);
        num = num % 10;
        i += 4;
    case 1:
        MonMaker_SetNumericField(&buf[i], num, pal, 0);
        i += 4;
    }
    buf[i] = EOS;
    return buf + i;
}

static void Task_MonGfxCheck_Init(u8 id);
static void Task_MonGfxCheck_FadeIn(u8 id);
static void Task_MonGfxCheck_Draw(u8 id);
static void Task_MonGfxCheck_Input(u8 id);
static void Task_MonGfxCheck_WaitFadeNext(u8 id);
static void Task_MonGfxCheck_ViewTiles(u8 id);
static void Task_MonGfxCheck_ExitTiles(u8 id);
static void Task_MonGfxCheck_Exit(u8 id);
static const u16 sGraphicsCheckPalette[16 * 3];
static const ALIGNED(4) u8 sGraphicsCheckTiles[2048];
static const struct SpriteTemplate sGraphicsCheckSpriteTemplate;
static const u16 sGraphicsCheckCursorPalette[32] = {
    0x0000, 0x0002, 0x0004, 0x0006, 0x0008, 0x000a, 0x000c, 0x000e, 0x0010, 0x0012, 0x0014,
    0x0016, 0x0018, 0x001a, 0x001c, 0x001e, 0x001f, 0x001e, 0x001c, 0x001a, 0x0018, 0x0016,
    0x0014, 0x0012, 0x0010, 0x000e, 0x000c, 0x000a, 0x0008, 0x0006, 0x0004, 0x0002,
};

typedef struct
{
    u16 r : 5;
    u16 g : 5;
    u16 b : 5;
    u16 unused : 1;
} GraphicsCheckColor;
typedef struct
{
    u16 picId;
    u8 frontSpriteId;
    u8 backSpriteId;
    u8 iconSpriteId;
    u8 mode;
    u8 spritePalette;
    u8 colorIndex;
    u8 cursorTimer;
    u8 paletteMode;
    u8 channelIndex;
    GraphicsCheckColor color;
    u16 savedPalette[16];
    u8 deoxysForm;
    void *frontPic;
    void *backPic;
    u8 background;
} GraphicsCheckState;
EWRAM_DATA GraphicsCheckState *gDebugGraphicsCheck = NULL;

static void PrintPaletteValues(u16 data, u8 x, u8 y, u8 len)
{
    u8 i, offs;
    u8 numstr[5];
    for (i = 0; i < 4; i++)
        numstr[i] = CHAR_SPACE;
    numstr[4] = EOS;
    switch (len)
    {
    default:
    case 4:
        numstr[0] = (data & 0xf000) >> 12;
    case 3:
        numstr[1] = (data & 0x0f00) >> 8;
    case 2:
        numstr[2] = (data & 0x00f0) >> 4;
    case 1:
        numstr[3] = (data & 0x000f) >> 0;
    }
    for (i = 0; i < 4; i++)
    {
        if (numstr[i] <= 9)
        {
            numstr[i] += CHAR_0;
        }
        else
        {
            numstr[i] += (CHAR_A - 10);
        }
    }
    offs = 4 - len;
    PrintGraphicsTestText(&numstr[offs], x, y);
}

const u8 sText_Colon[] = {CHAR_COLON, EOS};

static void GraphicsCheck_SetBackground(u8 num)
{
    u16 pal;
    pal = 0x7fff;
    if (num & 0x01)
    {
        pal &= 0x001f ^ 0xffff;
    }
    if (num & 0x02)
    {
        pal &= 0x03e0 ^ 0xffff;
    }
    if (num & 0x04)
    {
        pal &= 0x7c00 ^ 0xffff;
    }
    LoadPalette(&pal, BG_PLTT_ID(15) + 1, 0x02);
    LoadPalette(&pal, BG_PLTT_ID(0), 0x02);
}

void DebugMonGraphics_Init(void)
{
    u8 taskId, spriteId;
    u16 pal;
    MonMaker_InitScreen();
    gReservedSpritePaletteCount = 8;
    DmaCopyLarge16(3, sGraphicsCheckTiles, (void *)(BG_VRAM + 0xe000), 0x800, 0x1000);
    LoadPalette(sGraphicsCheckPalette, BG_PLTT_ID(4), 0x60);
    pal = 0x7fff;
    LoadPalette(&pal, BG_PLTT_ID(0), 0x02);
    BeginNormalPaletteFade(0xffffffff, 0, 16, 0, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0x003f);
    SetGpuReg(REG_OFFSET_WINOUT, 0x001f);
    SetGpuReg(REG_OFFSET_BLDCNT, 0x00f1);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 7);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_GraphicsTest);
    SetMainCallback2(Task_MonMakerFade);
    LoadMonIconPalettes();
    SetGpuReg(REG_OFFSET_BG1CNT, BGCNT_16COLOR | BGCNT_TXT256x256 | BGCNT_PRIORITY(2) | 30 << 8 | 2 << 2);
    SetGpuReg(REG_OFFSET_DISPCNT,
              DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_WIN0_ON | DISPCNT_OBJ_ON);
    taskId = CreateTask(Task_MonGfxCheck_Init, 0);
    gDebugGraphicsCheck = (GraphicsCheckState *)AllocZeroed(sizeof(GraphicsCheckState));
    gDebugGraphicsCheck->picId = 1;
    gDebugGraphicsCheck->frontSpriteId = 0;
    gDebugGraphicsCheck->backSpriteId = 0;
    gDebugGraphicsCheck->mode = 0;
    gDebugGraphicsCheck->colorIndex = 0;
    gDebugGraphicsCheck->channelIndex = 0;
    gDebugGraphicsCheck->cursorTimer = 0;
    gDebugGraphicsCheck->paletteMode = 0;
#if GAME_VERSION == VERSION_RUBY
    gDebugGraphicsCheck->deoxysForm = 1;
#else
    gDebugGraphicsCheck->deoxysForm = 2;
#endif
    spriteId = CreateSprite(&sGraphicsCheckSpriteTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 0;
    StartSpriteAnim(&gSprites[spriteId], 0);
    spriteId = CreateSprite(&sGraphicsCheckSpriteTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 1;
    StartSpriteAnim(&gSprites[spriteId], 1);
    spriteId = CreateSprite(&sGraphicsCheckSpriteTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 2;
    StartSpriteAnim(&gSprites[spriteId], 2);
}

static void Task_MonGfxCheck_Init(u8 id)
{
    u8 i;
    u8 rgbChars[] = {0, 0x10, 0x20, 0x20, 0x20, 0x21, 0x20, 0x20, 0x20, 0x21, 0x20, 0x20, 0x20, 0x21, 0x20, 0x20, 0x20, 0x21};
    FillWindowPixelBuffer(WIN_GRAPHICS_TEST, 0x11);
    PrintMonMakerColoredText(FONT_NORMAL, gDebugText_GraphicsPrevious, 16 * 8, 1 * 8);
    PrintMonMakerColoredText(FONT_NORMAL, gDebugText_GraphicsNext, 27 * 8, 1 * 8);
    PrintMonMakerColoredText(FONT_NARROW, gDebugText_GraphicsSpeciesId, 16 * 8, 5 * 8);
    for (i = 0; i < 15; i++)
    {
        *(u16 *)(BG_VRAM + 0xf800 + 9 * 64 + (11 + i) * 2) = (0x300 + 0x11 + i) + 0x6000;
    }
    for (i = 0; i < 15; i++)
    {
        *(u16 *)(BG_VRAM + 0xf000 + 9 * 64 + (11 + i) * 2) = (0x300 + 0x01 + i) + 0x4000;
    }
    PrintMonMakerColoredText(FONT_NARROW, gDebugText_GraphicsSetColor, 18 * 8, 10 * 8);
    rgbChars[0] = 0x23;
    for (i = 0; i < 18; i++)
    {
        *(u16 *)(BG_VRAM + 0xf000 + 14 * 64 + (11 + i) * 2) = (0x300 + rgbChars[i]) + 0x5000;
    }
    rgbChars[0] = 0x24;
    for (i = 0; i < 18; i++)
    {
        *(u16 *)(BG_VRAM + 0xf000 + 15 * 64 + (11 + i) * 2) = (0x300 + rgbChars[i]) + 0x5000;
    }
    rgbChars[0] = 0x25;
    for (i = 0; i < 18; i++)
    {
        *(u16 *)(BG_VRAM + 0xf000 + 16 * 64 + (11 + i) * 2) = (0x300 + rgbChars[i]) + 0x5000;
    }
    PrintMonMakerColoredText(FONT_NARROW, gDebugText_GraphicsConfirmCancel, 10 * 8 + 1, 17 * 8);
    SetGpuReg(REG_OFFSET_WIN0H, (81 * 0x100) + 239);
    SetGpuReg(REG_OFFSET_WIN0V, (105 * 0x100) + 159);
    gTasks[id].func = Task_MonGfxCheck_FadeIn;
}

static void Task_MonGfxCheck_FadeIn(u8 id)
{
    gDebugGraphicsCheck->frontSpriteId =
        CreateMonPicSprite_HandleDeoxys(gDebugGraphicsCheck->picId, 0, 0x8000, TRUE, 32 + 8, 32 + 8, 1, TAG_NONE);
    gDebugGraphicsCheck->frontPic = (void *)gSprites[gDebugGraphicsCheck->frontSpriteId].template->images->data;
    gDebugGraphicsCheck->backSpriteId =
        CreateMonPicSprite_HandleDeoxys(gDebugGraphicsCheck->picId, 0, 0x8000, FALSE, 32 + 8, 80 + 32 + 8, 1, TAG_NONE);
    gDebugGraphicsCheck->backPic = (void *)gSprites[gDebugGraphicsCheck->backSpriteId].template->images->data;
    gDebugGraphicsCheck->iconSpriteId = CreateMonIcon(gDebugGraphicsCheck->picId, SpriteCB_MonIcon, 104, 44, 0, 0, 1);
    *(u16 *)(BG_VRAM + 31 * 0x0800 + (1 + 0) * 64 + (12 + 0) * 2) = 0xf000 + 0x3fc + 0;
    *(u16 *)(BG_VRAM + 31 * 0x0800 + (1 + 0) * 64 + (12 + 1) * 2) = 0xf000 + 0x3fc + 1;
    *(u16 *)(BG_VRAM + 31 * 0x0800 + (1 + 1) * 64 + (12 + 0) * 2) = 0xf000 + 0x3fc + 2;
    *(u16 *)(BG_VRAM + 31 * 0x0800 + (1 + 1) * 64 + (12 + 1) * 2) = 0xf000 + 0x3fc + 3;
    PrintMonName(gDebugGraphicsCheck->picId, 16, 3);
    PrintGraphicsTestNumber(gDebugGraphicsCheck->picId, 26, 5);
    gDebugGraphicsCheck->spritePalette = gSprites[gDebugGraphicsCheck->frontSpriteId].oam.paletteNum;
    if (gDebugGraphicsCheck->paletteMode)
    {
        LoadCompressedPalette((void *)GetMonSpritePalFromSpeciesAndPersonality(gDebugGraphicsCheck->picId, 0, 0),
                              OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16, 0x20);
    }
    else
    {
        LoadCompressedPalette((void *)GetMonSpritePalFromSpeciesAndPersonality(gDebugGraphicsCheck->picId, 0, 9),
                              OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16, 0x20);
    }
    CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16], &gPlttBufferUnfaded[BG_PLTT_ID(4)],
              0x20);
    CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16], &gPlttBufferFaded[BG_PLTT_ID(4)],
              0x20);
    gTasks[id].func = Task_MonGfxCheck_Draw;
    StopCryAndClearCrySongs();
    PlayCry_Normal(gDebugGraphicsCheck->picId, 0);
}

static void Task_MonGfxCheck_Draw(u8 id)
{
    u16 col;
    CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(4)], &gDebugGraphicsCheck->savedPalette[0], 0x20);
    col = gPlttBufferUnfaded[BG_PLTT_ID(4) + (gDebugGraphicsCheck->colorIndex + 1)];
    gDebugGraphicsCheck->color.r = (col & 0x001f) >> 0;
    gDebugGraphicsCheck->color.g = (col & 0x03e0) >> 5;
    gDebugGraphicsCheck->color.b = (col & 0x7c00) >> 10;
    gDebugGraphicsCheck->color.unused = 0;
    PrintPaletteValues(gDebugGraphicsCheck->colorIndex + 1, 11, 10, 2);
    PrintGraphicsTestText(sText_Colon, 13, 10);
    PrintPaletteValues(col, 14, 10, 4);
    gTasks[id].func = Task_MonGfxCheck_Input;
}

static void Task_MonGfxCheck_Input(u8 id)
{
    void *picBuffer;
    u32 iconAddr;
    if (gMain.newKeys & B_BUTTON)
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(0xffffffff, 0, 0, 16, 0);
        SetMainCallback2(Task_MonMakerFade);
        gTasks[id].func = Task_MonGfxCheck_Exit;
        return;
    }
    if (gMain.newAndRepeatedKeys & R_BUTTON)
    {
        gDebugGraphicsCheck->picId = StepSpeciesId(STEP_BACK, gDebugGraphicsCheck->picId);
        gTasks[id].func = Task_MonGfxCheck_WaitFadeNext;
        return;
    }
    if (gMain.newAndRepeatedKeys & L_BUTTON)
    {
        gDebugGraphicsCheck->picId = StepSpeciesId(STEP_FORWARD, gDebugGraphicsCheck->picId);
        gTasks[id].func = Task_MonGfxCheck_WaitFadeNext;
        return;
    }
    if (gMain.newKeys & A_BUTTON)
    {
        gDebugGraphicsCheck->mode = 1;
        SetGpuReg(REG_OFFSET_WIN0H, (81 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN0V, (65 * 0x100) + 103);
        gTasks[id].func = Task_MonGfxCheck_ViewTiles;
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_RIGHT) && (gDebugGraphicsCheck->colorIndex < 15 - 1))
    {
        *(u16 *)(BG_PLTT + (8 * 0x20) + (gDebugGraphicsCheck->colorIndex + 1) * 2) = 0x0000;
        gDebugGraphicsCheck->colorIndex++;
        gTasks[id].func = Task_MonGfxCheck_Draw;
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_LEFT) && (gDebugGraphicsCheck->colorIndex > 0))
    {
        *(u16 *)(BG_PLTT + (8 * 0x20) + (gDebugGraphicsCheck->colorIndex + 1) * 2) = 0x0000;
        gDebugGraphicsCheck->colorIndex--;
        gTasks[id].func = Task_MonGfxCheck_Draw;
        return;
    }
    if (gMain.newKeys & START_BUTTON)
    {
        gDebugGraphicsCheck->paletteMode ^= 1;
        if (gDebugGraphicsCheck->paletteMode)
        {
            LoadCompressedPalette((void *)GetMonSpritePalFromSpeciesAndPersonality(gDebugGraphicsCheck->picId, 0, 0),
                                  OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16, 0x20);
        }
        else
        {
            LoadCompressedPalette((void *)GetMonSpritePalFromSpeciesAndPersonality(gDebugGraphicsCheck->picId, 0, 9),
                                  OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16, 0x20);
        }
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16], &gPlttBufferUnfaded[BG_PLTT_ID(4)],
                  0x20);
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16], &gPlttBufferFaded[BG_PLTT_ID(4)],
                  0x20);
        gTasks[id].func = Task_MonGfxCheck_Draw;
        return;
    }
    if (gMain.newKeys & SELECT_BUTTON)
    {
        StopCryAndClearCrySongs();
        PlayCry_Normal(gDebugGraphicsCheck->picId, 0);
        GraphicsCheck_SetBackground(gDebugGraphicsCheck->background);
        gDebugGraphicsCheck->background++;
        return;
    }
    if ((gMain.newKeys & DPAD_UP) && (gDebugGraphicsCheck->picId == SPECIES_DEOXYS))
    {
        if (gDebugGraphicsCheck->deoxysForm != 0)
        {
            gDebugGraphicsCheck->deoxysForm--;
        }
        else
        {
            gDebugGraphicsCheck->deoxysForm = 2;
        }
        picBuffer = (void *)Alloc(0x2000);
        DecompressPicFromTable_DontHandleDeoxys(&gMonFrontPicTable[gDebugGraphicsCheck->picId], picBuffer,
                                                gDebugGraphicsCheck->picId);
        CpuCopy32(picBuffer + 0x800 * gDebugGraphicsCheck->deoxysForm, gDebugGraphicsCheck->frontPic, 0x800);
        DecompressPicFromTable_DontHandleDeoxys(&gMonBackPicTable[gDebugGraphicsCheck->picId], picBuffer,
                                                gDebugGraphicsCheck->picId);
        CpuCopy32(picBuffer + 0x800 * gDebugGraphicsCheck->deoxysForm, gDebugGraphicsCheck->backPic, 0x800);
        StartSpriteAnim(&gSprites[gDebugGraphicsCheck->frontSpriteId], 0);
        StartSpriteAnim(&gSprites[gDebugGraphicsCheck->backSpriteId], 0);
        Free(picBuffer);
        iconAddr = (u32)GetMonIconPtr(gDebugGraphicsCheck->picId, 0, 0);
        gSprites[gDebugGraphicsCheck->iconSpriteId].images = (void *)iconAddr + 0x400 * gDebugGraphicsCheck->deoxysForm;
    }
    if ((gMain.newKeys & DPAD_DOWN) && (gDebugGraphicsCheck->picId == SPECIES_DEOXYS))
    {
        if (gDebugGraphicsCheck->deoxysForm != 2)
        {
            gDebugGraphicsCheck->deoxysForm++;
        }
        else
        {
            gDebugGraphicsCheck->deoxysForm = 0;
        }
        picBuffer = (void *)Alloc(0x2000);
        DecompressPicFromTable_DontHandleDeoxys(&gMonFrontPicTable[gDebugGraphicsCheck->picId], picBuffer,
                                                gDebugGraphicsCheck->picId);
        CpuCopy32(picBuffer + 0x800 * gDebugGraphicsCheck->deoxysForm, gDebugGraphicsCheck->frontPic, 0x800);
        DecompressPicFromTable_DontHandleDeoxys(&gMonBackPicTable[gDebugGraphicsCheck->picId], picBuffer,
                                                gDebugGraphicsCheck->picId);
        CpuCopy32(picBuffer + 0x800 * gDebugGraphicsCheck->deoxysForm, gDebugGraphicsCheck->backPic, 0x800);
        StartSpriteAnim(&gSprites[gDebugGraphicsCheck->frontSpriteId], 0);
        StartSpriteAnim(&gSprites[gDebugGraphicsCheck->backSpriteId], 0);
        Free(picBuffer);
        iconAddr = (u32)GetMonIconPtr(gDebugGraphicsCheck->picId, 0, 0);
        gSprites[gDebugGraphicsCheck->iconSpriteId].images = (void *)iconAddr + 0x400 * gDebugGraphicsCheck->deoxysForm;
    }
    gDebugGraphicsCheck->cursorTimer += 4;
    gDebugGraphicsCheck->cursorTimer &= 0x001f;
    *(u16 *)(BG_PLTT + (10 * 0x20) + (gDebugGraphicsCheck->colorIndex + 1) * 2) = sGraphicsCheckCursorPalette[gDebugGraphicsCheck->cursorTimer];
}

static void Task_MonGfxCheck_Exit(u8 id)
{
    Free(gDebugGraphicsCheck);
    DestroyTask(id);
    SetMainCallback2(Task_MonMakerExitScreen);
}

static void Task_MonGfxCheck_WaitFadeNext(u8 id)
{
    FreeAndDestroyMonPicSprite(gDebugGraphicsCheck->frontSpriteId);
    FreeAndDestroyMonPicSprite(gDebugGraphicsCheck->backSpriteId);
    FreeAndDestroyMonIconSprite(&gSprites[gDebugGraphicsCheck->iconSpriteId]);
    gTasks[id].func = Task_MonGfxCheck_FadeIn;
}

static void Task_MonGfxCheck_ViewTiles(u8 id)
{
    if (gMain.newKeys & A_BUTTON)
    {
        gDebugGraphicsCheck->mode = 0;
        SetGpuReg(REG_OFFSET_WIN0H, (81 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN0V, (105 * 0x100) + 159);
        gTasks[id].func = Task_MonGfxCheck_Draw;
        return;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        gDebugGraphicsCheck->mode = 0;
        SetGpuReg(REG_OFFSET_WIN0H, (81 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN0V, (105 * 0x100) + 159);
        CpuCopy16(&gDebugGraphicsCheck->savedPalette[0], &gPlttBufferUnfaded[BG_PLTT_ID(4)], 0x20);
        CpuCopy16(&gDebugGraphicsCheck->savedPalette[0], &gPlttBufferFaded[BG_PLTT_ID(4)], 0x20);
        CpuCopy16(&gDebugGraphicsCheck->savedPalette[0], &gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16],
                  0x20);
        CpuCopy16(&gDebugGraphicsCheck->savedPalette[0], &gPlttBufferFaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16],
                  0x20);
        gTasks[id].func = Task_MonGfxCheck_Draw;
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_DOWN) && (gDebugGraphicsCheck->channelIndex < 2))
    {
        gDebugGraphicsCheck->channelIndex++;
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_UP) && (gDebugGraphicsCheck->channelIndex > 0))
    {
        gDebugGraphicsCheck->channelIndex--;
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_RIGHT)
    {
        switch (gDebugGraphicsCheck->channelIndex)
        {
        case 0:
            if (gDebugGraphicsCheck->color.r < 31)
                gDebugGraphicsCheck->color.r++;
            gTasks[id].func = Task_MonGfxCheck_ExitTiles;
            break;
        case 1:
            if (gDebugGraphicsCheck->color.g < 31)
                gDebugGraphicsCheck->color.g++;
            gTasks[id].func = Task_MonGfxCheck_ExitTiles;
            break;
        case 2:
            if (gDebugGraphicsCheck->color.b < 31)
                gDebugGraphicsCheck->color.b++;
            gTasks[id].func = Task_MonGfxCheck_ExitTiles;
            break;
        }
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_LEFT)
    {
        switch (gDebugGraphicsCheck->channelIndex)
        {
        case 0:
            if (gDebugGraphicsCheck->color.r > 0)
                gDebugGraphicsCheck->color.r--;
            gTasks[id].func = Task_MonGfxCheck_ExitTiles;
            break;
        case 1:
            if (gDebugGraphicsCheck->color.g > 0)
                gDebugGraphicsCheck->color.g--;
            gTasks[id].func = Task_MonGfxCheck_ExitTiles;
            break;
        case 2:
            if (gDebugGraphicsCheck->color.b > 0)
                gDebugGraphicsCheck->color.b--;
            gTasks[id].func = Task_MonGfxCheck_ExitTiles;
            break;
        }
        return;
    }
}

static void Task_MonGfxCheck_ExitTiles(u8 id)
{
    u16 col;
    col = (gDebugGraphicsCheck->color.r) + (gDebugGraphicsCheck->color.g << 5) + (gDebugGraphicsCheck->color.b << 10);
    gPlttBufferUnfaded[BG_PLTT_ID(4) + (gDebugGraphicsCheck->colorIndex + 1)] = col;
    gPlttBufferFaded[BG_PLTT_ID(4) + (gDebugGraphicsCheck->colorIndex + 1)] = col;
    gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16 + (gDebugGraphicsCheck->colorIndex + 1)] = col;
    gPlttBufferFaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16 + (gDebugGraphicsCheck->colorIndex + 1)] = col;
    PrintPaletteValues(col, 14, 10, 4);
    gTasks[id].func = Task_MonGfxCheck_ViewTiles;
}

#define TAG_GRAPHICS_CHECK 0x1000
#define TAG_GRAPHICS_CHECK_PAL 0x1000
static const struct SpriteSheet sGraphicsCheckSpriteSheet[] = {{sGraphicsCheckTiles, sizeof(sGraphicsCheckTiles), TAG_GRAPHICS_CHECK}, {NULL, 0, 0}};
static const struct SpritePalette sGraphicsCheckPalettes[] = {
    {sGraphicsCheckPalette, TAG_GRAPHICS_CHECK_PAL},
    {NULL, 0},
};

static const struct OamData sGraphicsCheckOamData = {.y = 160};
static const union AnimCmd sAnim_GraphicsCheckBarRed[] = {ANIMCMD_FRAME(0x26, 30), ANIMCMD_END};
static const union AnimCmd sAnim_GraphicsCheckBarGreen[] = {ANIMCMD_FRAME(0x27, 30), ANIMCMD_END};
static const union AnimCmd sAnim_GraphicsCheckBarBlue[] = {ANIMCMD_FRAME(0x28, 30), ANIMCMD_END};
static const union AnimCmd *const sAnims_GraphicsCheckBar[] = {sAnim_GraphicsCheckBarRed, sAnim_GraphicsCheckBarGreen, sAnim_GraphicsCheckBarBlue};

static void SpriteCB_GraphicsCheckBar(struct Sprite *sprite)
{
    u8 xpos;
    if (!gDebugGraphicsCheck->mode)
    {
        sprite->invisible = 1;
        return;
    }
    switch (sprite->data[0])
    {
    default:
    case 0:
        xpos = gDebugGraphicsCheck->color.r;
        break;
    case 1:
        xpos = gDebugGraphicsCheck->color.g;
        break;
    case 2:
        xpos = gDebugGraphicsCheck->color.b;
        break;
    }
    sprite->x2 = xpos * 4;
    sprite->y2 = sprite->data[0] * 8;
    sprite->data[1]++;
    if ((sprite->data[0] == gDebugGraphicsCheck->channelIndex) && (!(sprite->data[1] & 0x0008)))
    {
        sprite->invisible = 1;
    }
    else
    {
        sprite->invisible = 0;
    }
}

static const struct SpriteTemplate sGraphicsCheckSpriteTemplate = {
    TAG_GRAPHICS_CHECK, TAG_GRAPHICS_CHECK_PAL, &sGraphicsCheckOamData, sAnims_GraphicsCheckBar, NULL, gDummySpriteAffineAnimTable, SpriteCB_GraphicsCheckBar,
};

static void Task_TrainerGfxCheck_Init(u8 id);
static void Task_TrainerGfxCheck_FadeIn(u8 id);
static void Task_TrainerGfxCheck_Draw(u8 id);
static void Task_TrainerGfxCheck_Input(u8 id);
static void Task_TrainerGfxCheck_WaitFadeNext(u8 id);
static void Task_TrainerGfxCheck_ViewTiles(u8 id);
static void Task_TrainerGfxCheck_ExitTiles(u8 id);
static void Task_TrainerGfxCheck_Exit(u8 id);

void DebugTrainerGraphics_Init(void)
{
    u8 taskId, spriteId;
    MonMaker_InitScreen();
    DmaCopyLarge16(3, sGraphicsCheckTiles, (void *)(BG_VRAM + 0xe000), 0x800, 0x1000);
    LoadPalette(sGraphicsCheckPalette, BG_PLTT_ID(8), 0x60);
    BeginNormalPaletteFade(0xffffffff, 0, 16, 0, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0x003f);
    SetGpuReg(REG_OFFSET_WINOUT, 0x001f);
    SetGpuReg(REG_OFFSET_BLDCNT, 0x00f1);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 7);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_GraphicsTest);
    SetMainCallback2(Task_MonMakerFade);
    SetGpuReg(REG_OFFSET_BG1CNT, BGCNT_16COLOR | BGCNT_TXT256x256 | BGCNT_PRIORITY(2) | 30 << 8 | 2 << 2);
    SetGpuReg(REG_OFFSET_DISPCNT,
              DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_WIN0_ON | DISPCNT_OBJ_ON);
    taskId = CreateTask(Task_TrainerGfxCheck_Init, 0);
    gDebugGraphicsCheck = (GraphicsCheckState *)AllocZeroed(sizeof(GraphicsCheckState));
    gDebugGraphicsCheck->picId = 0;
    gDebugGraphicsCheck->frontSpriteId = 0;
    gDebugGraphicsCheck->backSpriteId = 0;
    gDebugGraphicsCheck->mode = 0;
    gDebugGraphicsCheck->colorIndex = 0;
    gDebugGraphicsCheck->channelIndex = 0;
    gDebugGraphicsCheck->cursorTimer = 0;
    spriteId = CreateSprite(&sGraphicsCheckSpriteTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 0;
    StartSpriteAnim(&gSprites[spriteId], 0);
    spriteId = CreateSprite(&sGraphicsCheckSpriteTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 1;
    StartSpriteAnim(&gSprites[spriteId], 1);
    spriteId = CreateSprite(&sGraphicsCheckSpriteTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 2;
    StartSpriteAnim(&gSprites[spriteId], 2);
}

static void Task_TrainerGfxCheck_Init(u8 id)
{
    u8 i;
    u8 rgbChars[] = {0, 0x10, 0x20, 0x20, 0x20, 0x21, 0x20, 0x20, 0x20, 0x21, 0x20, 0x20, 0x20, 0x21, 0x20, 0x20, 0x20, 0x21};
    FillWindowPixelBuffer(WIN_GRAPHICS_TEST, 0x11);
    PrintGraphicsTestText(gDebugText_GraphicsPrevious, 15, 1);
    PrintGraphicsTestText(gDebugText_GraphicsNext, 25, 1);
    PrintGraphicsTestText(gDebugText_GraphicsSpeciesId, 14, 5);
    for (i = 0; i < 15; i++)
    {
        *(u16 *)(BG_VRAM + 0xf800 + 9 * 64 + (11 + i) * 2) = (0x300 + 0x11 + i) + 0xa000;
    }
    for (i = 0; i < 15; i++)
    {
        *(u16 *)(BG_VRAM + 0xf000 + 9 * 64 + (11 + i) * 2) = (0x300 + 0x01 + i) + 0x8000;
    }
    PrintMonMakerColoredText(FONT_NARROW, gDebugText_GraphicsSetColor, 18 * 8, 10 * 8);
    ClearGraphicsTestBox(10, 13, 29, 19);
    rgbChars[0] = 0x23;
    for (i = 0; i < 18; i++)
    {
        *(u16 *)(BG_VRAM + 0xf000 + 14 * 64 + (11 + i) * 2) = (0x300 + rgbChars[i]) + 0x9000;
    }
    rgbChars[0] = 0x24;
    for (i = 0; i < 18; i++)
    {
        *(u16 *)(BG_VRAM + 0xf000 + 15 * 64 + (11 + i) * 2) = (0x300 + rgbChars[i]) + 0x9000;
    }
    rgbChars[0] = 0x25;
    for (i = 0; i < 18; i++)
    {
        *(u16 *)(BG_VRAM + 0xf000 + 16 * 64 + (11 + i) * 2) = (0x300 + rgbChars[i]) + 0x9000;
    }
    PrintMonMakerColoredText(FONT_NARROW, gDebugText_GraphicsConfirmCancel, 10 * 8 + 1, 17 * 8);
    SetGpuReg(REG_OFFSET_WIN0H, (81 * 0x100) + 239);
    SetGpuReg(REG_OFFSET_WIN0V, (105 * 0x100) + 159);
    gTasks[id].func = Task_TrainerGfxCheck_FadeIn;
}

static void Task_TrainerGfxCheck_FadeIn(u8 id)
{
    gDebugGraphicsCheck->frontSpriteId = CreateTrainerPicSprite(gDebugGraphicsCheck->picId, TRUE, 32 + 8, 32 + 8, 1, TAG_NONE);
    gSprites[gDebugGraphicsCheck->frontSpriteId].callback = SpriteCB_CursorStatic;
    gSprites[gDebugGraphicsCheck->frontSpriteId].oam.priority = 0;
    PrintGraphicsTestNumber(gDebugGraphicsCheck->picId, 26, 5);
    gDebugGraphicsCheck->spritePalette = gSprites[gDebugGraphicsCheck->frontSpriteId].oam.paletteNum;
    CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16], &gPlttBufferUnfaded[BG_PLTT_ID(8)],
              0x20);
    CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16], &gPlttBufferFaded[BG_PLTT_ID(8)],
              0x20);
    gTasks[id].func = Task_TrainerGfxCheck_Draw;
    gDebugGraphicsCheck->paletteMode = 0;
}

static void Task_TrainerGfxCheck_Draw(u8 id)
{
    u16 col;
    CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(8)], &gDebugGraphicsCheck->savedPalette[0], 0x20);
    col = gPlttBufferUnfaded[BG_PLTT_ID(8) + (gDebugGraphicsCheck->colorIndex + 1)];
    gDebugGraphicsCheck->color.r = (col & 0x001f) >> 0;
    gDebugGraphicsCheck->color.g = (col & 0x03e0) >> 5;
    gDebugGraphicsCheck->color.b = (col & 0x7c00) >> 10;
    gDebugGraphicsCheck->color.unused = 0;
    PrintPaletteValues(gDebugGraphicsCheck->colorIndex + 1, 11, 10, 2);
    PrintGraphicsTestText(sText_Colon, 13, 10);
    PrintPaletteValues(col, 14, 10, 4);
    gTasks[id].func = Task_TrainerGfxCheck_Input;
}

static void Task_TrainerGfxCheck_Input(u8 id)
{
    if (gMain.newKeys & B_BUTTON)
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(0xffffffff, 0, 0, 16, 0);
        SetMainCallback2(Task_MonMakerFade);
        gTasks[id].func = Task_TrainerGfxCheck_Exit;
        return;
    }
    if (gMain.newAndRepeatedKeys & R_BUTTON)
    {
        gDebugGraphicsCheck->picId = StepTrainerId(STEP_BACK, gDebugGraphicsCheck->picId);
        gTasks[id].func = Task_TrainerGfxCheck_WaitFadeNext;
        return;
    }
    if (gMain.newAndRepeatedKeys & L_BUTTON)
    {
        gDebugGraphicsCheck->picId = StepTrainerId(STEP_FORWARD, gDebugGraphicsCheck->picId);
        gTasks[id].func = Task_TrainerGfxCheck_WaitFadeNext;
        return;
    }
    if (gMain.newKeys & A_BUTTON)
    {
        gDebugGraphicsCheck->mode = 1;
        SetGpuReg(REG_OFFSET_WIN0H, (81 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN0V, (65 * 0x100) + 103);
        gTasks[id].func = Task_TrainerGfxCheck_ViewTiles;
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_RIGHT) && (gDebugGraphicsCheck->colorIndex < 15 - 1))
    {
        *(u16 *)(BG_PLTT + (8 * 0x20) + (gDebugGraphicsCheck->colorIndex + 1) * 2) = 0x0000;
        gDebugGraphicsCheck->colorIndex++;
        gTasks[id].func = Task_TrainerGfxCheck_Draw;
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_LEFT) && (gDebugGraphicsCheck->colorIndex > 0))
    {
        *(u16 *)(BG_PLTT + (8 * 0x20) + (gDebugGraphicsCheck->colorIndex + 1) * 2) = 0x0000;
        gDebugGraphicsCheck->colorIndex--;
        gTasks[id].func = Task_TrainerGfxCheck_Draw;
        return;
    }
    if (gMain.newKeys & START_BUTTON)
    {
        gDebugGraphicsCheck->paletteMode ^= 1;
        if (gDebugGraphicsCheck->paletteMode)
        {
            LoadCompressedPalette((void *)GetMonSpritePalFromSpeciesAndPersonality(gDebugGraphicsCheck->picId, 0, 0),
                                  OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16, 0x20);
        }
        else
        {
            LoadCompressedPalette((void *)GetMonSpritePalFromSpeciesAndPersonality(gDebugGraphicsCheck->picId, 0, 9),
                                  OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16, 0x20);
        }
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16], &gPlttBufferUnfaded[BG_PLTT_ID(8)],
                  0x20);
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16], &gPlttBufferFaded[BG_PLTT_ID(8)],
                  0x20);
        gTasks[id].func = Task_TrainerGfxCheck_Draw;
        return;
    }
    if (gMain.newKeys & SELECT_BUTTON)
    {
        GraphicsCheck_SetBackground(gDebugGraphicsCheck->background);
        gDebugGraphicsCheck->background++;
        return;
    }
    gDebugGraphicsCheck->cursorTimer += 4;
    gDebugGraphicsCheck->cursorTimer &= 0x001f;
    *(u16 *)(BG_PLTT + (10 * 0x20) + (gDebugGraphicsCheck->colorIndex + 1) * 2) = sGraphicsCheckCursorPalette[gDebugGraphicsCheck->cursorTimer];
}

static void Task_TrainerGfxCheck_Exit(u8 id)
{
    Free(gDebugGraphicsCheck);
    DestroyTask(id);
    SetMainCallback2(Task_MonMakerExitScreen);
}

static void Task_TrainerGfxCheck_WaitFadeNext(u8 id)
{
    FreeAndDestroyTrainerPicSprite(gDebugGraphicsCheck->frontSpriteId);
#if 0
    FreeSpritePaletteByTag( GetSpritePaletteTagByPaletteNum(gSprites[gDebugGraphicsCheck->frontSpriteId].oam.paletteNum) );
    DestroySprite( &gSprites[gDebugGraphicsCheck->frontSpriteId] );
    FreeSpritePaletteByTag( GetSpritePaletteTagByPaletteNum(gSprites[gDebugGraphicsCheck->backSpriteId].oam.paletteNum) );
    DestroySprite( &gSprites[gDebugGraphicsCheck->backSpriteId] );
    FreeAndDestroyMonIconSprite( &gSprites[gDebugGraphicsCheck->iconSpriteId] );
#endif
    gTasks[id].func = Task_TrainerGfxCheck_FadeIn;
}

static void Task_TrainerGfxCheck_ViewTiles(u8 id)
{
    if (gMain.newKeys & A_BUTTON)
    {
        gDebugGraphicsCheck->mode = 0;
        SetGpuReg(REG_OFFSET_WIN0H, (81 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN0V, (105 * 0x100) + 159);
        gTasks[id].func = Task_TrainerGfxCheck_Draw;
        return;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        gDebugGraphicsCheck->mode = 0;
        SetGpuReg(REG_OFFSET_WIN0H, (81 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN0V, (105 * 0x100) + 159);
        CpuCopy16(&gDebugGraphicsCheck->savedPalette[0], &gPlttBufferUnfaded[BG_PLTT_ID(8)], 0x20);
        CpuCopy16(&gDebugGraphicsCheck->savedPalette[0], &gPlttBufferFaded[BG_PLTT_ID(8)], 0x20);
        CpuCopy16(&gDebugGraphicsCheck->savedPalette[0], &gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16],
                  0x20);
        CpuCopy16(&gDebugGraphicsCheck->savedPalette[0], &gPlttBufferFaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16],
                  0x20);
        gTasks[id].func = Task_TrainerGfxCheck_Draw;
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_DOWN) && (gDebugGraphicsCheck->channelIndex < 2))
    {
        gDebugGraphicsCheck->channelIndex++;
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_UP) && (gDebugGraphicsCheck->channelIndex > 0))
    {
        gDebugGraphicsCheck->channelIndex--;
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_RIGHT)
    {
        switch (gDebugGraphicsCheck->channelIndex)
        {
        case 0:
            if (gDebugGraphicsCheck->color.r < 31)
                gDebugGraphicsCheck->color.r++;
            gTasks[id].func = Task_TrainerGfxCheck_ExitTiles;
            break;
        case 1:
            if (gDebugGraphicsCheck->color.g < 31)
                gDebugGraphicsCheck->color.g++;
            gTasks[id].func = Task_TrainerGfxCheck_ExitTiles;
            break;
        case 2:
            if (gDebugGraphicsCheck->color.b < 31)
                gDebugGraphicsCheck->color.b++;
            gTasks[id].func = Task_TrainerGfxCheck_ExitTiles;
            break;
        }
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_LEFT)
    {
        switch (gDebugGraphicsCheck->channelIndex)
        {
        case 0:
            if (gDebugGraphicsCheck->color.r > 0)
                gDebugGraphicsCheck->color.r--;
            gTasks[id].func = Task_TrainerGfxCheck_ExitTiles;
            break;
        case 1:
            if (gDebugGraphicsCheck->color.g > 0)
                gDebugGraphicsCheck->color.g--;
            gTasks[id].func = Task_TrainerGfxCheck_ExitTiles;
            break;
        case 2:
            if (gDebugGraphicsCheck->color.b > 0)
                gDebugGraphicsCheck->color.b--;
            gTasks[id].func = Task_TrainerGfxCheck_ExitTiles;
            break;
        }
        return;
    }
}

static void Task_TrainerGfxCheck_ExitTiles(u8 id)
{
    u16 col;
    col = (gDebugGraphicsCheck->color.r) + (gDebugGraphicsCheck->color.g << 5) + (gDebugGraphicsCheck->color.b << 10);
    gPlttBufferUnfaded[BG_PLTT_ID(8) + (gDebugGraphicsCheck->colorIndex + 1)] = col;
    gPlttBufferFaded[BG_PLTT_ID(8) + (gDebugGraphicsCheck->colorIndex + 1)] = col;
    gPlttBufferUnfaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16 + (gDebugGraphicsCheck->colorIndex + 1)] = col;
    gPlttBufferFaded[OBJ_PLTT_OFFSET + gDebugGraphicsCheck->spritePalette * 16 + (gDebugGraphicsCheck->colorIndex + 1)] = col;
    PrintPaletteValues(col, 14, 10, 4);
    gTasks[id].func = Task_TrainerGfxCheck_ViewTiles;
}

static const u16 sGraphicsCheckPalette[16 * 3] = {
    0x222E, 0x001F, 0x01FF, 0x03FF, 0x03EF, 0x03E0, 0x43E0, 0x7FE0, 0x7DE0, 0x7C00, 0x7C0F, 0x7C1F,
    0x3C1F, 0x0000, 0x3DEF, 0x7FFF, 0x222E, 0x001F, 0x01FF, 0x03FF, 0x03EF, 0x03E0, 0x43E0, 0x7FE0,
    0x7DE0, 0x7C00, 0x7C0F, 0x7C1F, 0x3C1F, 0x0000, 0x3DEF, 0x7FFF, 0x222E, 0x18C6, 0x18C6, 0x18C6,
    0x18C6, 0x18C6, 0x18C6, 0x18C6, 0x18C6, 0x18C6, 0x18C6, 0x18C6, 0x18C6, 0x18C6, 0x18C6, 0x18C6,
};

static const ALIGNED(4) u8 sGraphicsCheckTiles[2048] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x11, 0x11, 0x01, 0x10, 0x11,
    0x11, 0x01, 0x10, 0x11, 0x11, 0x01, 0x10, 0x11, 0x11, 0x01, 0x10, 0x11, 0x11, 0x01, 0x10, 0x11, 0x11, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x22, 0x22, 0x02, 0x20, 0x22, 0x22, 0x02, 0x20, 0x22, 0x22, 0x02, 0x20, 0x22, 0x22, 0x02,
    0x20, 0x22, 0x22, 0x02, 0x20, 0x22, 0x22, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x33, 0x33, 0x03, 0x30,
    0x33, 0x33, 0x03, 0x30, 0x33, 0x33, 0x03, 0x30, 0x33, 0x33, 0x03, 0x30, 0x33, 0x33, 0x03, 0x30, 0x33, 0x33, 0x03, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x44, 0x44, 0x04, 0x40, 0x44, 0x44, 0x04, 0x40, 0x44, 0x44, 0x04, 0x40, 0x44, 0x44,
    0x04, 0x40, 0x44, 0x44, 0x04, 0x40, 0x44, 0x44, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x50, 0x55, 0x55, 0x05,
    0x50, 0x55, 0x55, 0x05, 0x50, 0x55, 0x55, 0x05, 0x50, 0x55, 0x55, 0x05, 0x50, 0x55, 0x55, 0x05, 0x50, 0x55, 0x55, 0x05, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x66, 0x66, 0x06, 0x60, 0x66, 0x66, 0x06, 0x60, 0x66, 0x66, 0x06, 0x60, 0x66,
    0x66, 0x06, 0x60, 0x66, 0x66, 0x06, 0x60, 0x66, 0x66, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x77, 0x77,
    0x07, 0x70, 0x77, 0x77, 0x07, 0x70, 0x77, 0x77, 0x07, 0x70, 0x77, 0x77, 0x07, 0x70, 0x77, 0x77, 0x07, 0x70, 0x77, 0x77, 0x07,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x88, 0x88, 0x08, 0x80, 0x88, 0x88, 0x08, 0x80, 0x88, 0x88, 0x08, 0x80,
    0x88, 0x88, 0x08, 0x80, 0x88, 0x88, 0x08, 0x80, 0x88, 0x88, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x90, 0x99,
    0x99, 0x09, 0x90, 0x99, 0x99, 0x09, 0x90, 0x99, 0x99, 0x09, 0x90, 0x99, 0x99, 0x09, 0x90, 0x99, 0x99, 0x09, 0x90, 0x99, 0x99,
    0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xA0, 0xAA, 0xAA, 0x0A, 0xA0, 0xAA, 0xAA, 0x0A, 0xA0, 0xAA, 0xAA, 0x0A,
    0xA0, 0xAA, 0xAA, 0x0A, 0xA0, 0xAA, 0xAA, 0x0A, 0xA0, 0xAA, 0xAA, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB0,
    0xBB, 0xBB, 0x0B, 0xB0, 0xBB, 0xBB, 0x0B, 0xB0, 0xBB, 0xBB, 0x0B, 0xB0, 0xBB, 0xBB, 0x0B, 0xB0, 0xBB, 0xBB, 0x0B, 0xB0, 0xBB,
    0xBB, 0x0B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC0, 0xCC, 0xCC, 0x0C, 0xC0, 0xCC, 0xCC, 0x0C, 0xC0, 0xCC, 0xCC,
    0x0C, 0xC0, 0xCC, 0xCC, 0x0C, 0xC0, 0xCC, 0xCC, 0x0C, 0xC0, 0xCC, 0xCC, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xD0, 0xDD, 0xDD, 0x0D, 0xD0, 0xDD, 0xDD, 0x0D, 0xD0, 0xDD, 0xDD, 0x0D, 0xD0, 0xDD, 0xDD, 0x0D, 0xD0, 0xDD, 0xDD, 0x0D, 0xD0,
    0xDD, 0xDD, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xE0, 0xEE, 0xEE, 0x0E, 0xE0, 0xEE, 0xEE, 0x0E, 0xE0, 0xEE,
    0xEE, 0x0E, 0xE0, 0xEE, 0xEE, 0x0E, 0xE0, 0xEE, 0xEE, 0x0E, 0xE0, 0xEE, 0xEE, 0x0E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xF0, 0xFF, 0xFF, 0x0F, 0xF0, 0xFF, 0xFF, 0x0F, 0xF0, 0xFF, 0xFF, 0x0F, 0xF0, 0xFF, 0xFF, 0x0F, 0xF0, 0xFF, 0xFF, 0x0F,
    0xF0, 0xFF, 0xFF, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0D, 0x00, 0x00, 0x00, 0xDD, 0x00, 0x00, 0x00, 0xDD,
    0x0D, 0x00, 0x00, 0xDD, 0xDD, 0x00, 0x00, 0xDD, 0xDD, 0x0D, 0x00, 0xDD, 0xDD, 0xDD, 0x00, 0xDD, 0xDD, 0xDD, 0xDD, 0x11, 0x11,
    0x11, 0x11, 0x01, 0x00, 0x00, 0x10, 0x01, 0x00, 0x00, 0x10, 0x01, 0x00, 0x00, 0x10, 0x01, 0x00, 0x00, 0x10, 0x01, 0x00, 0x00,
    0x10, 0x01, 0x00, 0x00, 0x10, 0x11, 0x11, 0x11, 0x11, 0x22, 0x22, 0x22, 0x22, 0x02, 0x00, 0x00, 0x20, 0x02, 0x00, 0x00, 0x20,
    0x02, 0x00, 0x00, 0x20, 0x02, 0x00, 0x00, 0x20, 0x02, 0x00, 0x00, 0x20, 0x02, 0x00, 0x00, 0x20, 0x22, 0x22, 0x22, 0x22, 0x33,
    0x33, 0x33, 0x33, 0x03, 0x00, 0x00, 0x30, 0x03, 0x00, 0x00, 0x30, 0x03, 0x00, 0x00, 0x30, 0x03, 0x00, 0x00, 0x30, 0x03, 0x00,
    0x00, 0x30, 0x03, 0x00, 0x00, 0x30, 0x33, 0x33, 0x33, 0x33, 0x44, 0x44, 0x44, 0x44, 0x04, 0x00, 0x00, 0x40, 0x04, 0x00, 0x00,
    0x40, 0x04, 0x00, 0x00, 0x40, 0x04, 0x00, 0x00, 0x40, 0x04, 0x00, 0x00, 0x40, 0x04, 0x00, 0x00, 0x40, 0x44, 0x44, 0x44, 0x44,
    0x55, 0x55, 0x55, 0x55, 0x05, 0x00, 0x00, 0x50, 0x05, 0x00, 0x00, 0x50, 0x05, 0x00, 0x00, 0x50, 0x05, 0x00, 0x00, 0x50, 0x05,
    0x00, 0x00, 0x50, 0x05, 0x00, 0x00, 0x50, 0x55, 0x55, 0x55, 0x55, 0x66, 0x66, 0x66, 0x66, 0x06, 0x00, 0x00, 0x60, 0x06, 0x00,
    0x00, 0x60, 0x06, 0x00, 0x00, 0x60, 0x06, 0x00, 0x00, 0x60, 0x06, 0x00, 0x00, 0x60, 0x06, 0x00, 0x00, 0x60, 0x66, 0x66, 0x66,
    0x66, 0x77, 0x77, 0x77, 0x77, 0x07, 0x00, 0x00, 0x70, 0x07, 0x00, 0x00, 0x70, 0x07, 0x00, 0x00, 0x70, 0x07, 0x00, 0x00, 0x70,
    0x07, 0x00, 0x00, 0x70, 0x07, 0x00, 0x00, 0x70, 0x77, 0x77, 0x77, 0x77, 0x88, 0x88, 0x88, 0x88, 0x08, 0x00, 0x00, 0x80, 0x08,
    0x00, 0x00, 0x80, 0x08, 0x00, 0x00, 0x80, 0x08, 0x00, 0x00, 0x80, 0x08, 0x00, 0x00, 0x80, 0x08, 0x00, 0x00, 0x80, 0x88, 0x88,
    0x88, 0x88, 0x99, 0x99, 0x99, 0x99, 0x09, 0x00, 0x00, 0x90, 0x09, 0x00, 0x00, 0x90, 0x09, 0x00, 0x00, 0x90, 0x09, 0x00, 0x00,
    0x90, 0x09, 0x00, 0x00, 0x90, 0x09, 0x00, 0x00, 0x90, 0x99, 0x99, 0x99, 0x99, 0xAA, 0xAA, 0xAA, 0xAA, 0x0A, 0x00, 0x00, 0xA0,
    0x0A, 0x00, 0x00, 0xA0, 0x0A, 0x00, 0x00, 0xA0, 0x0A, 0x00, 0x00, 0xA0, 0x0A, 0x00, 0x00, 0xA0, 0x0A, 0x00, 0x00, 0xA0, 0xAA,
    0xAA, 0xAA, 0xAA, 0xBB, 0xBB, 0xBB, 0xBB, 0x0B, 0x00, 0x00, 0xB0, 0x0B, 0x00, 0x00, 0xB0, 0x0B, 0x00, 0x00, 0xB0, 0x0B, 0x00,
    0x00, 0xB0, 0x0B, 0x00, 0x00, 0xB0, 0x0B, 0x00, 0x00, 0xB0, 0xBB, 0xBB, 0xBB, 0xBB, 0xCC, 0xCC, 0xCC, 0xCC, 0x0C, 0x00, 0x00,
    0xC0, 0x0C, 0x00, 0x00, 0xC0, 0x0C, 0x00, 0x00, 0xC0, 0x0C, 0x00, 0x00, 0xC0, 0x0C, 0x00, 0x00, 0xC0, 0x0C, 0x00, 0x00, 0xC0,
    0xCC, 0xCC, 0xCC, 0xCC, 0xDD, 0xDD, 0xDD, 0xDD, 0x0D, 0x00, 0x00, 0xD0, 0x0D, 0x00, 0x00, 0xD0, 0x0D, 0x00, 0x00, 0xD0, 0x0D,
    0x00, 0x00, 0xD0, 0x0D, 0x00, 0x00, 0xD0, 0x0D, 0x00, 0x00, 0xD0, 0xDD, 0xDD, 0xDD, 0xDD, 0xEE, 0xEE, 0xEE, 0xEE, 0x0E, 0x00,
    0x00, 0xE0, 0x0E, 0x00, 0x00, 0xE0, 0x0E, 0x00, 0x00, 0xE0, 0x0E, 0x00, 0x00, 0xE0, 0x0E, 0x00, 0x00, 0xE0, 0x0E, 0x00, 0x00,
    0xE0, 0xEE, 0xEE, 0xEE, 0xEE, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F, 0x00, 0x00, 0xF0, 0x0F, 0x00, 0x00, 0xF0, 0x0F, 0x00, 0x00, 0xF0,
    0x0F, 0x00, 0x00, 0xF0, 0x0F, 0x00, 0x00, 0xF0, 0x0F, 0x00, 0x00, 0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xD0, 0x00, 0xD0, 0x00, 0xD0,
    0x00, 0xD0, 0xDD, 0xDD, 0xDD, 0xDD, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xD0, 0x00, 0x00, 0x00, 0xD0, 0x00, 0xD0, 0x00, 0xD0, 0x00, 0xD0, 0x00, 0xD0, 0xDD, 0xDD, 0xDD, 0xDD, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xD0, 0x00, 0x00, 0x00, 0xD0, 0x00, 0x00, 0x00, 0xD0, 0x00, 0xD0, 0x00,
    0xD0, 0x00, 0xD0, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0x1D, 0x11, 0x11, 0xD1, 0x1D, 0xD1, 0x1D, 0xD1, 0x1D, 0x11,
    0x11, 0xD1, 0x1D, 0xD1, 0x1D, 0xDD, 0x1D, 0xD1, 0x1D, 0xD1, 0x1D, 0xD1, 0x1D, 0xD1, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD,
    0xDD, 0x5D, 0x55, 0x55, 0xD5, 0x5D, 0xD5, 0xDD, 0xDD, 0x5D, 0xD5, 0x55, 0xD5, 0x5D, 0xD5, 0x5D, 0xD5, 0x5D, 0xD5, 0x5D, 0xD5,
    0x5D, 0x55, 0x55, 0xD5, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0x8D, 0x88, 0x88, 0xD8, 0x8D, 0xD8, 0x8D, 0xD8, 0x8D,
    0x88, 0x88, 0xDD, 0x8D, 0xD8, 0x8D, 0xD8, 0x8D, 0xD8, 0x8D, 0xD8, 0x8D, 0x88, 0x88, 0xD8, 0xDD, 0xDD, 0xDD, 0xDD, 0x00, 0x00,
    0x00, 0x00, 0xDD, 0xDD, 0xDD, 0x0D, 0x1D, 0x11, 0x11, 0x0D, 0xD0, 0x11, 0xD1, 0x00, 0x00, 0x1D, 0x0D, 0x00, 0x00, 0xD0, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xDD, 0xDD, 0xDD, 0x0D, 0x5D, 0x55, 0x55, 0x0D,
    0xD0, 0x55, 0xD5, 0x00, 0x00, 0x5D, 0x0D, 0x00, 0x00, 0xD0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0xDD, 0xDD, 0xDD, 0x0D, 0x8D, 0x88, 0x88, 0x0D, 0xD0, 0x88, 0xD8, 0x00, 0x00, 0x8D, 0x0D, 0x00, 0x00, 0xD0,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static void ClearMonMakerRect(s32 x, s32 y, s32 w, s32 h)
{
    struct Window *bmp;
    s32 i, clearSize, lineSize;
    u8 *p;
    bmp = &gWindows[WIN_GRAPHICS_TEST];
    clearSize = w * TILE_SIZE_4BPP;
    lineSize = bmp->window.width * TILE_SIZE_4BPP;
    p = (u8 *)bmp->tileData + y * lineSize + x * TILE_SIZE_4BPP;
    for (i = 0; i < h; i++)
    {
        CpuFastFill(0x11111111, p, clearSize);
        p += lineSize;
    }
}

static void PrintMonMakerText(s32 font, const u8 *s, s32 x, s32 y)
{
    static const u8 col[3] = {TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
    AddTextPrinterParameterized3(WIN_GRAPHICS_TEST, font, x * 8, y * 8, col, TEXT_SKIP_DRAW, s);
}

static void PrintMonMakerColoredText(s32 font, const u8 *s, s32 x, s32 y)
{
    static const u8 col[3] = {TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
    AddTextPrinterParameterized3(WIN_GRAPHICS_TEST, font, x, y, col, TEXT_SKIP_DRAW, s);
}

#endif
