#ifdef DEBUG

#include "global.h"
#include "debug_menu.h"
#include "bg.h"
#include "battle_main.h"
#include "dma3.h"
#include "gpu_regs.h"
#include "item.h"
#include "malloc.h"
#include "palette.h"
#include "pokemon_summary_screen.h"
#include "scanline_effect.h"
#include "script.h"
#include "event_object_lock.h"
#include "sound.h"
#include "sprite.h"
#include "constants/songs.h"

#include "debug_message.h"
#include "event_data.h"
#include "frontier_pass.h"
#include "hall_of_fame.h"
#include "list_menu.h"
#include "link.h"
#include "main.h"
#include "data.h"
#include "menu.h"
#include "task.h"
#include "window.h"
#include "walda_phrase.h"
#include "string_util.h"
#include "strings.h"
#include "constants/moves.h"
#include "pokemon_storage_system.h"

#include "overworld.h"
#include "pokemon.h"
#include "pokedex.h"
#include "roulette.h"
#include "trainer_card.h"
#include "constants/battle_frontier.h"
#include "constants/species.h"

extern const u8 Roulette_EventScript_Table1[];
extern const u8 Roulette_EventScript_Table2[];
extern void CableCar(void);

struct CardToolsMenu
{
    u8 count;
    u8 state;
    u8 page;
    u8 taskId;
    u8 windowId;
    MainCallback callback;
    u8 userWindowId;
    u8 listTaskId;
    u16 scrollOffset;
    u16 selectedRow;
    struct ListMenuTemplate listTemplate;
};
static EWRAM_DATA struct CardToolsMenu *sCardToolsMenu = NULL;
static void Task_CardToolsMenu(u8 taskId);
static void CloseCardToolsMenu(u8 taskId);
#define CARD_MENU_WIN (0)
#define CARD_MENU_BASE_BLOCK (1)
#define CARD_MENU_WIDTH (10)
#define CARD_MENU_HEIGHT (18)
#define CARD_MENU_NUM_TILES (CARD_MENU_WIDTH * CARD_MENU_HEIGHT)
static const struct WindowTemplate sCardMenuWindowTemplate[] = {
    {0, 1, 1, CARD_MENU_WIDTH, CARD_MENU_HEIGHT, 15, CARD_MENU_BASE_BLOCK},
    DUMMY_WIN_TEMPLATE,
};

static void OpenDebugRoulette1(u8 taskId)
{
    gRouletteDebugMode = 1;
    ScriptContext_SetupScript(Roulette_EventScript_Table1);
    gTasks[taskId].data[15] = 0;
    CloseCardToolsMenu(taskId);
}

static void OpenDebugRoulette3(u8 taskId)
{
    gRouletteDebugMode = 1;
    ScriptContext_SetupScript(Roulette_EventScript_Table2);
    gTasks[taskId].data[15] = 0;
    CloseCardToolsMenu(taskId);
}

static void OpenDebugCableCarUp(u8 taskId)
{
    gSpecialVar_0x8004 = 0;
    CableCar();
    CloseCardToolsMenu(taskId);
    return;
}

static void OpenDebugCableCarDown(u8 taskId)
{
    gSpecialVar_0x8004 = 1;
    CableCar();
    CloseCardToolsMenu(taskId);
    return;
}

extern u8 GameClear(void);

void OpenDebugHallOfFame(u8 taskId)
{
    gSpecialVar_0x8004 = 0x1234;
    gSpecialVar_0x8005 = 0x5678;
    SetMainCallback2((MainCallback)GameClear);
    gTasks[taskId].data[15] = 1;
    CloseCardToolsMenu(taskId);
}

void PlayDebugConfetti(u8 taskId)
{
    DoDomeConfetti();
    gTasks[taskId].data[15] = 0;
    CloseCardToolsMenu(taskId);
}

void DebugAction_BoxPassword(u8 taskId)
{
    DoWaldaNamingScreen();
    gTasks[taskId].data[15] = 1;
    CloseCardToolsMenu(taskId);
}

static void OpenPartyParameters(u8 taskId);
static const struct ListMenuItem sCardToolsListTemplate[] = {
    {gDebugText_CardMonCreator, LIST_HEADER},
    {gDebugText_EditParty, (u32)OpenPartyParameters},
    {gDebugText_OpenFrontierPass, (u32)DebugCallFPass},
    {gDebugText_OpenTrainerCard, (u32)DebugCallTrainerCard},
    {gDebugText_CableCarUp, (u32)OpenDebugCableCarUp},
    {gDebugText_CableCarDown, (u32)OpenDebugCableCarDown},
    {gDebugText_RouletteOne, (u32)OpenDebugRoulette1},
    {gDebugText_RouletteThree, (u32)OpenDebugRoulette3},
    {gDebugText_HallOfFame, (u32)OpenDebugHallOfFame},
    {gDebugText_Confetti, (u32)PlayDebugConfetti},
    {gDebugText_FriendCards, LIST_HEADER},
    {gDebugText_OpenTrainerCard, (u32)DebugCallTrainerCardEMFriend},
    {gDebugText_OpenTrainerCard, (u32)DebugCallTrainerCardRSFriend},
    {gDebugText_OpenTrainerCard, (u32)DebugCallTrainerCardRGFriend},
};

#define CARD_TOOLS_ITEM_COUNT ARRAY_COUNT(sCardToolsListTemplate)

static void CardTools_ItemPrintCallback(u8 index, u32 param, u8 y)
{
    if (param == LIST_HEADER)
    {
        ListMenuOverrideSetColors(TEXT_COLOR_LIGHT_BLUE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_BLUE);
    }
    else
    {
        ListMenuOverrideSetColors(TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY);
    }
}

static const struct ListMenuTemplate sCardToolsMenuActions = {
    sCardToolsListTemplate,
    NULL,
    CardTools_ItemPrintCallback,
    CARD_TOOLS_ITEM_COUNT,
    8,
    0,
    2,
    10,
    1,
    2,
    TEXT_COLOR_WHITE,
    TEXT_COLOR_DARK_GRAY,
    TEXT_COLOR_LIGHT_GRAY,
    0,
    0,
    LIST_MULTIPLE_SCROLL_DPAD,
    FONT_NORMAL,
    0,
};

void DebugMenu_OpenCardTools(void)
{
    LoadMessageBoxAndBorderGfx();
    sCardToolsMenu = AllocZeroed(sizeof(struct CardToolsMenu));
    sCardToolsMenu->windowId = 0xFF;
    memcpy(&sCardToolsMenu->listTemplate, &sCardToolsMenuActions, sizeof(struct ListMenuTemplate));
    gSpecialVar_0x8004 = 0;
    gSpecialVar_0x8005 = 0;
    gSpecialVar_0x8006 = 0;
    sCardToolsMenu->taskId = CreateTask(Task_CardToolsMenu, 0xff);
    sCardToolsMenu->windowId = (u8)AddWindow(&sCardMenuWindowTemplate[CARD_MENU_WIN]);
    sCardToolsMenu->listTemplate.windowId = sCardToolsMenu->windowId;
    sCardToolsMenu->selectedRow = 1;
    SetStandardWindowBorderStyle(sCardToolsMenu->windowId, FALSE);
    sCardToolsMenu->listTaskId = ListMenuInit(&(sCardToolsMenu->listTemplate), sCardToolsMenu->scrollOffset, sCardToolsMenu->selectedRow);
    PutWindowTilemap(sCardToolsMenu->windowId);
    CopyWindowToVram(sCardToolsMenu->windowId, COPYWIN_FULL);
    return;
}

static void CloseCardToolsMenu(u8 taskId)
{
    DestroyListMenuTask(sCardToolsMenu->listTaskId, &(sCardToolsMenu->scrollOffset), &(sCardToolsMenu->selectedRow));
    if (sCardToolsMenu->windowId != 0xFF)
    {
        ClearStdWindowAndFrameToTransparent(sCardToolsMenu->windowId, TRUE);
        ClearWindowTilemap(sCardToolsMenu->windowId);
        RemoveWindow(sCardToolsMenu->windowId);
    }
    FREE_AND_SET_NULL(sCardToolsMenu);
    DestroyTask(taskId);
    if (!(gTasks[taskId].data[15]))
    {
        ScriptUnfreezeObjectEvents();
        UnlockPlayerFieldControls();
    }
}

static void Task_CardToolsMenu(u8 taskId)
{
    u32 choice;
    void (*func)(u8 taskId);
    choice = ListMenu_ProcessInput(sCardToolsMenu->listTaskId);
    if (gMain.newKeys & A_BUTTON)
    {
        if (choice)
        {
            func = (void *)choice;
            func(taskId);
        }
        return;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        CloseCardToolsMenu(taskId);
        return;
    }
}

static void CB2_MonCreatorMain(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void Task_MonCreatorFade(void)
{
    if (gPaletteFade.active == FALSE)
    {
        SetMainCallback2(CB2_MonCreatorMain);
        return;
    }
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCB_MonCreator(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void Task_MonCreatorWait(u8 taskId);
static void MonCreator_CopyFormattedNumber(u8 *buf, u32 num, u8 length, u8 color);
static void MonCreator_CopyText(u8 *buf, u8 *str, u8 length);
static u8 MonCreator_FormatField(u8 *buf, u8 fieldId, u8 color);
static u32 MonCreator_ReadField(u8 fieldId);
static void MonCreator_WriteField(u32 value, u8 fieldId);
static void MonCreator_DrawPage(void);
static void MonCreator_DrawPageValues(void);
static void MonCreator_HandleValueInput(u8 input);
static void MonCreator_DrawCursor(u8 input);
static void MonCreator_CalcStatsInit(void);
static void MonCreator_CalcExp(void);
static void MonCreator_CalcBattleStats(void);
static void MonCreator_CalcStatsEnd(u8 addNew);
struct MonCreator
{
    struct Pokemon mon;
    struct Pokemon origMon;
    u32 values[64];
    u32 savedValue;
    u8 windowId;
    u8 pageIndex;
    u8 cursorIndex;
    u8 digitIndex;
    u8 partySlot;
    u8 text[0x200];
    u16 tilemapBuffers[2][0x800];
};
struct MonCreatorLimits
{
    u32 min;
    u32 max;
    u8 mode;
    u8 numDigits;
};
#define MON_CREATOR_LIMIT_INCDEC (0)
#define MON_CREATOR_INPUT_INIT (0)
#define MON_CREATOR_INPUT_INC (1)
#define MON_CREATOR_INPUT_DEC (2)
struct MonCreatorField
{
    const u8 *label;
    const struct MonCreatorLimits *limits;
};
struct MonCreatorPage
{
    const u8 *fields;
    u8 count;
};
struct MonCreatorStatus
{
    const u8 *name;
    u32 status;
};
static EWRAM_DATA struct MonCreator *sMonCreatorWork = NULL;
#define MON_CREATOR_SPECIES (0)
static const struct MonCreatorLimits sSpeciesLimits = {1, 386, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_LEVEL (1)
static const struct MonCreatorLimits sLevelLimits = {1, 100, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_EXP (2)
static const struct MonCreatorLimits sExpLimits = {1, 2000000, MON_CREATOR_LIMIT_INCDEC, 7};
#define MON_CREATOR_ID (3)
static const struct MonCreatorLimits sOtIdLimits = {0, 0xffffffff, MON_CREATOR_LIMIT_INCDEC, 10};
#define MON_CREATOR_PERSONALITY (4)
static const struct MonCreatorLimits sPersonalityLimits = {0, 0xffffffff, MON_CREATOR_LIMIT_INCDEC, 10};
#define MON_CREATOR_GENDER (5)
static const struct MonCreatorLimits sGenderLimits = {0, 2, MON_CREATOR_LIMIT_INCDEC, 0xff};
#define MON_CREATOR_NATURE (6)
static const struct MonCreatorLimits sNatureLimits = {0, 24, MON_CREATOR_LIMIT_INCDEC, 0xff};
#define MON_CREATOR_MOVE1 (7)
static const struct MonCreatorLimits sMove1Limits = {0, (MOVES_COUNT - 1), MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_MOVE2 (8)
static const struct MonCreatorLimits sMove2Limits = {0, (MOVES_COUNT - 1), MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_MOVE3 (9)
static const struct MonCreatorLimits sMove3Limits = {0, (MOVES_COUNT - 1), MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_MOVE4 (10)
static const struct MonCreatorLimits sMove4Limits = {0, (MOVES_COUNT - 1), MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_ITEM (11)
static const struct MonCreatorLimits sItemLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_ABILITY (12)
static const struct MonCreatorLimits sAbilityLimits = {0, 1, MON_CREATOR_LIMIT_INCDEC, 0xff};
#define MON_CREATOR_HP_IV (13)
static const struct MonCreatorLimits sHpIvLimits = {0, 0x1f, MON_CREATOR_LIMIT_INCDEC, 2};
#define MON_CREATOR_HP_EV (14)
static const struct MonCreatorLimits sHpEvLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_ATK_IV (15)
static const struct MonCreatorLimits sAtkIvLimits = {0, 0x1f, MON_CREATOR_LIMIT_INCDEC, 2};
#define MON_CREATOR_ATK_EV (16)
static const struct MonCreatorLimits sAtkEvLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_DEF_IV (17)
static const struct MonCreatorLimits sDefIvLimits = {0, 0x1f, MON_CREATOR_LIMIT_INCDEC, 2};
#define MON_CREATOR_DEF_EV (18)
static const struct MonCreatorLimits sDefEvLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_SPD_IV (19)
static const struct MonCreatorLimits sSpeedIvLimits = {0, 0x1f, MON_CREATOR_LIMIT_INCDEC, 2};
#define MON_CREATOR_SPD_EV (20)
static const struct MonCreatorLimits sSpeedEvLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_SPATK_IV (21)
static const struct MonCreatorLimits sSpAtkIvLimits = {0, 0x1f, MON_CREATOR_LIMIT_INCDEC, 2};
#define MON_CREATOR_SPATK_EV (22)
static const struct MonCreatorLimits sSpAtkEvLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_SPDEF_IV (23)
static const struct MonCreatorLimits sSpDefIvLimits = {0, 0x1f, MON_CREATOR_LIMIT_INCDEC, 2};
#define MON_CREATOR_SPDEF_EV (24)
static const struct MonCreatorLimits sSpDefEvLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_COOL (25)
static const struct MonCreatorLimits sCoolLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_BEAUTY (26)
static const struct MonCreatorLimits sBeautyLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_CUTE (27)
static const struct MonCreatorLimits sCuteLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_SMART (28)
static const struct MonCreatorLimits sSmartLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_TOUGH (29)
static const struct MonCreatorLimits sToughLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_SHEEN (30)
static const struct MonCreatorLimits sSheenLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_FRIENDSHIP (31)
static const struct MonCreatorLimits sFriendshipLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_POKERUS (32)
static const struct MonCreatorLimits sPokerusLimits = {0, 255, MON_CREATOR_LIMIT_INCDEC, 3};
#define MON_CREATOR_EGG (33)
static const struct MonCreatorLimits sEggLimits = {0, 1, MON_CREATOR_LIMIT_INCDEC, 0xff};
#define MON_CREATOR_STATUS (34)
static const struct MonCreatorLimits sStatusLimits = {0, 6, MON_CREATOR_LIMIT_INCDEC, 0xff};
#define MON_CREATOR_BALL (35)
static const struct MonCreatorLimits sBallLimits = {1, 12, MON_CREATOR_LIMIT_INCDEC, 0xff};
#define MON_CREATOR_HP (36)
#define MON_CREATOR_ATK (37)
#define MON_CREATOR_DEF (38)
#define MON_CREATOR_SPD (39)
#define MON_CREATOR_SPATK (40)
#define MON_CREATOR_SPDEF (41)
#define MON_CREATOR_BATTLE_STATS_1 (0xfe)
#define MON_CREATOR_BATTLE_STATS_2 (0xfd)
static const struct MonCreatorField sMonCreatorFields[] = {
    {gDebugText_MonCreatorType, &sSpeciesLimits}, {gDebugText_MonCreatorLevel, &sLevelLimits}, {gDebugText_MonCreatorExp, &sExpLimits},
    {gDebugText_MonCreatorId, &sOtIdLimits}, {gDebugText_MonCreatorRandomNo, &sPersonalityLimits}, {gDebugText_MonCreatorGender, &sGenderLimits},
    {gDebugText_MonCreatorNature, &sNatureLimits}, {gDebugText_MonCreatorMove1, &sMove1Limits}, {gDebugText_MonCreatorMove2, &sMove2Limits},
    {gDebugText_MonCreatorMove3, &sMove3Limits}, {gDebugText_MonCreatorMove4, &sMove4Limits}, {gDebugText_MonCreatorHeldItem, &sItemLimits},
    {gDebugText_MonCreatorAbility, &sAbilityLimits}, {gDebugText_MonCreatorHpIv, &sHpIvLimits}, {gDebugText_MonCreatorHpEv, &sHpEvLimits},
    {gDebugText_MonCreatorAtkIv, &sAtkIvLimits}, {gDebugText_MonCreatorAtkEv, &sAtkEvLimits}, {gDebugText_MonCreatorDefIv, &sDefIvLimits},
    {gDebugText_MonCreatorDefEv, &sDefEvLimits}, {gDebugText_MonCreatorSpdIv, &sSpeedIvLimits}, {gDebugText_MonCreatorSpdEv, &sSpeedEvLimits},
    {gDebugText_MonCreatorSpAtkIv, &sSpAtkIvLimits}, {gDebugText_MonCreatorSpAtkEv, &sSpAtkEvLimits}, {gDebugText_MonCreatorSpDefIv, &sSpDefIvLimits},
    {gDebugText_MonCreatorSpDefEv, &sSpDefEvLimits}, {gDebugText_MonCreatorCool, &sCoolLimits}, {gDebugText_MonCreatorBeauty, &sBeautyLimits},
    {gDebugText_MonCreatorCute, &sCuteLimits}, {gDebugText_MonCreatorSmart, &sSmartLimits}, {gDebugText_MonCreatorTough, &sToughLimits},
    {gDebugText_MonCreatorSheen, &sSheenLimits}, {gDebugText_MonCreatorFriendship, &sFriendshipLimits}, {gDebugText_MonCreatorPokerus, &sPokerusLimits},
    {gText_EggNickname, &sEggLimits},     {gDebugText_MonCreatorStatus, &sStatusLimits}, {gText_PokeBalls, &sBallLimits},
};

static const u8 sMonCreatorPage1[] = {MON_CREATOR_SPECIES, MON_CREATOR_LEVEL, MON_CREATOR_EXP, MON_CREATOR_ID, MON_CREATOR_PERSONALITY, MON_CREATOR_GENDER, MON_CREATOR_NATURE, 0xff};
static const u8 sMonCreatorPage2[] = {MON_CREATOR_STATUS, MON_CREATOR_FRIENDSHIP, MON_CREATOR_POKERUS, MON_CREATOR_EGG, MON_CREATOR_BALL, 0xff};
static const u8 sMonCreatorPage3[] = {MON_CREATOR_MOVE1, MON_CREATOR_MOVE2, MON_CREATOR_MOVE3, MON_CREATOR_MOVE4, MON_CREATOR_ITEM, MON_CREATOR_ABILITY, 0xff};
static const u8 sMonCreatorPage4[] = {MON_CREATOR_HP_IV,  MON_CREATOR_HP_EV,  MON_CREATOR_ATK_IV,      MON_CREATOR_ATK_EV,
                           MON_CREATOR_DEF_IV, MON_CREATOR_DEF_EV, MON_CREATOR_BATTLE_STATS_1, 0xff};
static const u8 sMonCreatorPage5[] = {MON_CREATOR_SPD_IV,   MON_CREATOR_SPD_EV,   MON_CREATOR_SPATK_IV,    MON_CREATOR_SPATK_EV,
                           MON_CREATOR_SPDEF_IV, MON_CREATOR_SPDEF_EV, MON_CREATOR_BATTLE_STATS_2, 0xff};
static const u8 sMonCreatorPage6[] = {MON_CREATOR_COOL, MON_CREATOR_BEAUTY, MON_CREATOR_CUTE, MON_CREATOR_SMART, MON_CREATOR_TOUGH, MON_CREATOR_SHEEN, 0xff};
static const struct MonCreatorPage sMonCreatorPages[] = {{sMonCreatorPage1, 5}, {sMonCreatorPage2, 5}, {sMonCreatorPage3, 6}, {sMonCreatorPage4, 6}, {sMonCreatorPage5, 6}, {sMonCreatorPage6, 6}};
static const struct MonCreatorStatus sMonCreatorStatuses[] = {
    {gText_Ok3, 0x00000000}, {gText_Slp, 0x00000001}, {gText_Psn, 0x00000008},   {gText_Brn, 0x00000010},
    {gText_Frz, 0x00000020}, {gText_Par, 0x00000040}, {gText_Toxic, 0x00000080},
};

static const u8 ALIGNED(4) sMonCreatorTextColor[4] = {TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY, TEXT_COLOR_TRANSPARENT};
static const struct BgTemplate sMonCreatorBgTemplates[] = {
    {.bg = 0, .charBaseIndex = 2, .mapBaseIndex = 30, .priority = 0},
    {.bg = 1, .charBaseIndex = 0, .mapBaseIndex = 29, .priority = 1},
};

#define MON_CREATOR_WIN_WIDTH (28)
#define MON_CREATOR_WIN_HEIGHT (16)
static const struct WindowTemplate sMonCreatorWindowTemplate = {1, 1, 3, MON_CREATOR_WIN_WIDTH, MON_CREATOR_WIN_HEIGHT, 15, 1};
#define MON_CREATOR_PRINT(msg, px, py)                                                                                                   \
    {                                                                                                                            \
        AddTextPrinterParameterized3(sMonCreatorWork->windowId, FONT_SMALL, (px) * 8, (py) * 8, (const u8 *)sMonCreatorTextColor, 0, (msg));               \
    }
static void MonCreator_ExitTask(u8 fieldId)
{
    UnsetBgTilemapBuffer(1);
    UnsetBgTilemapBuffer(0);
    HofPCTopBar_Clear();
    HofPCTopBar_RemoveWindow();
    FreeAllWindowBuffers();
    if (sMonCreatorWork != NULL)
    {
        FREE_AND_SET_NULL(sMonCreatorWork);
    }
    DestroyTask(fieldId);
    UnlockPlayerFieldControls();
    SetMainCallback2(CB2_ReturnToFieldFadeFromBlack);
}

static void MonCreator_InitRegisters(void)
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
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DmaClear32(3, (void *)OAM, OAM_SIZE);
    DmaClear16(3, (void *)PLTT, PLTT_SIZE);
    ResetPaletteFade();
    ScanlineEffect_Clear();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();
    DeactivateAllTextPrinters();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(DISPCNT_MODE_0, sMonCreatorBgTemplates, 2);
    SetBgTilemapBuffer(0, sMonCreatorWork->tilemapBuffers[0]);
    SetBgTilemapBuffer(1, sMonCreatorWork->tilemapBuffers[1]);
    FillBgTilemapBufferRect_Palette0(0, 0x0000, 0, 0, 32, 32);
    FillBgTilemapBufferRect_Palette0(1, 0x0000, 0, 0, 32, 32);
    InitStandardTextBoxWindows();
    LoadMessageBoxAndBorderGfx();
    sMonCreatorWork->windowId = AddWindow(&sMonCreatorWindowTemplate);
    PutWindowTilemap(sMonCreatorWork->windowId);
    FillWindowPixelBuffer(sMonCreatorWork->windowId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    CopyWindowToVram(sMonCreatorWork->windowId, COPYWIN_FULL);
}

static void MonCreator_InitWork(void)
{
    u16 i;
    sMonCreatorWork->partySlot = gSpecialVar_0x8004;
    memcpy(&(sMonCreatorWork->origMon), &(gPlayerParty[sMonCreatorWork->partySlot]), sizeof(struct Pokemon));
    memcpy(&(sMonCreatorWork->mon), &(gPlayerParty[sMonCreatorWork->partySlot]), sizeof(struct Pokemon));
    for (i = 0; i < 64; i++)
    {
        sMonCreatorWork->values[i] = 0;
    }
    sMonCreatorWork->values[MON_CREATOR_SPECIES] = SpeciesToNationalPokedexNum(GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPECIES));
    sMonCreatorWork->values[MON_CREATOR_ID] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_OT_ID);
    sMonCreatorWork->values[MON_CREATOR_PERSONALITY] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_PERSONALITY);
    sMonCreatorWork->values[MON_CREATOR_LEVEL] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_LEVEL);
    sMonCreatorWork->values[MON_CREATOR_EXP] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_EXP);
    sMonCreatorWork->values[MON_CREATOR_GENDER] = ((u8)(GetMonGender(&(sMonCreatorWork->origMon)) + 2));
    sMonCreatorWork->values[MON_CREATOR_NATURE] = GetNature(&(sMonCreatorWork->mon));
    for (i = 0; i < 7; i++)
    {
        sMonCreatorWork->values[MON_CREATOR_STATUS] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_STATUS);
        if (sMonCreatorStatuses[i].status & sMonCreatorWork->values[MON_CREATOR_STATUS])
        {
            sMonCreatorWork->values[MON_CREATOR_STATUS] = i;
            break;
        }
    }
    sMonCreatorWork->values[MON_CREATOR_FRIENDSHIP] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_FRIENDSHIP);
    sMonCreatorWork->values[MON_CREATOR_POKERUS] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_POKERUS);
    sMonCreatorWork->values[MON_CREATOR_EGG] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_IS_EGG);
    sMonCreatorWork->values[MON_CREATOR_BALL] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_POKEBALL);
    sMonCreatorWork->values[MON_CREATOR_MOVE1] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_MOVE1);
    sMonCreatorWork->values[MON_CREATOR_MOVE2] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_MOVE2);
    sMonCreatorWork->values[MON_CREATOR_MOVE3] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_MOVE3);
    sMonCreatorWork->values[MON_CREATOR_MOVE4] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_MOVE4);
    sMonCreatorWork->values[MON_CREATOR_ITEM] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_HELD_ITEM);
    sMonCreatorWork->values[MON_CREATOR_ABILITY] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_ABILITY_NUM);
    sMonCreatorWork->values[MON_CREATOR_HP_IV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_HP_IV);
    sMonCreatorWork->values[MON_CREATOR_ATK_IV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_ATK_IV);
    sMonCreatorWork->values[MON_CREATOR_DEF_IV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_DEF_IV);
    sMonCreatorWork->values[MON_CREATOR_HP_EV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_HP_EV);
    sMonCreatorWork->values[MON_CREATOR_ATK_EV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_ATK_EV);
    sMonCreatorWork->values[MON_CREATOR_DEF_EV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_DEF_EV);
    sMonCreatorWork->values[MON_CREATOR_HP] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_MAX_HP);
    sMonCreatorWork->values[MON_CREATOR_ATK] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_ATK);
    sMonCreatorWork->values[MON_CREATOR_DEF] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_DEF);
    sMonCreatorWork->values[MON_CREATOR_SPD_IV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPEED_IV);
    sMonCreatorWork->values[MON_CREATOR_SPATK_IV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPATK_IV);
    sMonCreatorWork->values[MON_CREATOR_SPDEF_IV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPDEF_IV);
    sMonCreatorWork->values[MON_CREATOR_SPD_EV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPEED_EV);
    sMonCreatorWork->values[MON_CREATOR_SPATK_EV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPATK_EV);
    sMonCreatorWork->values[MON_CREATOR_SPDEF_EV] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPDEF_EV);
    sMonCreatorWork->values[MON_CREATOR_SPD] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPEED);
    sMonCreatorWork->values[MON_CREATOR_SPATK] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPATK);
    sMonCreatorWork->values[MON_CREATOR_SPDEF] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SPDEF);
    sMonCreatorWork->values[MON_CREATOR_COOL] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_COOL);
    sMonCreatorWork->values[MON_CREATOR_BEAUTY] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_BEAUTY);
    sMonCreatorWork->values[MON_CREATOR_CUTE] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_CUTE);
    sMonCreatorWork->values[MON_CREATOR_SMART] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SMART);
    sMonCreatorWork->values[MON_CREATOR_TOUGH] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_TOUGH);
    sMonCreatorWork->values[MON_CREATOR_SHEEN] = GetMonData(&(sMonCreatorWork->origMon), MON_DATA_SHEEN);
}

static u8 MonCreator_LoadMonParams(struct Pokemon *data, u8 addNew)
{
    u8 i;
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(GetMonData(data, MON_DATA_SPECIES)), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(GetMonData(data, MON_DATA_SPECIES)), FLAG_SET_CAUGHT);
    if (addNew)
    {
        for (i = 0; i < 6; i++)
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, 0) == 0)
            {
                gPlayerParty[i] = *data;
                gPlayerPartyCount = i + 1;
                return 0;
            }
        }
        CopyMonToPC(&(sMonCreatorWork->mon));
        return 1;
    }
    else
    {
        memcpy(&(gPlayerParty[sMonCreatorWork->partySlot]), data, sizeof(struct Pokemon));
        return 2;
    }
}

static void OpenPartyParameters(u8 taskId)
{
    gTasks[taskId].data[15] = 1;
    CloseCardToolsMenu(taskId);
    gSpecialVar_0x8004 = 0;
    sMonCreatorWork = AllocZeroed(sizeof(struct MonCreator));
    if (sMonCreatorWork == NULL)
    {
        return;
    }
    MonCreator_InitRegisters();
    BeginNormalPaletteFade(0xffffffff, 0, 16, 0, 0);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_MonCreator);
    HofPCTopBar_AddWindow(0, 30, 0, 15, 1023 - 60);
    HofPCTopBar_Print(gDebugText_MonCreatorControls, 48, TRUE);
    CopyBgTilemapBufferToVram(0);
    CopyBgTilemapBufferToVram(1);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);
    ShowBg(0);
    ShowBg(1);
    SetMainCallback2(Task_MonCreatorFade);
    CreateTask(Task_MonCreatorWait, 0);
    MonCreator_InitWork();
    sMonCreatorWork->pageIndex = 0;
    sMonCreatorWork->cursorIndex = 0;
    return;
}

static void Task_MonCreatorDrawPage(u8 taskId);
static void Task_MonCreatorBrowse(u8 taskId);
static void Task_MonCreatorEditValue(u8 taskId);
static void Task_MonCreatorExit(u8 taskId);

static void Task_MonCreatorWait(u8 taskId)
{
    gTasks[taskId].func = Task_MonCreatorDrawPage;
}

static void Task_MonCreatorDrawPage(u8 taskId)
{
    MonCreator_DrawPage();
    MonCreator_DrawCursor(MON_CREATOR_INPUT_INIT);
    gTasks[taskId].func = Task_MonCreatorBrowse;
}

static void Task_MonCreatorBrowse(u8 taskId)
{
    u8 result;
    if (gMain.newKeys & A_BUTTON)
    {
        sMonCreatorWork->savedValue = sMonCreatorWork->values[sMonCreatorPages[sMonCreatorWork->pageIndex].fields[sMonCreatorWork->cursorIndex]];
        sMonCreatorWork->digitIndex = 0;
        MonCreator_DrawPageValues();
        gTasks[taskId].func = Task_MonCreatorEditValue;
        return;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        BeginNormalPaletteFade(0xffffffff, 0, 0, 16, 0);
        SetMainCallback2(Task_MonCreatorFade);
        gTasks[taskId].func = MonCreator_ExitTask;
        return;
    }
    if (gMain.newKeys & SELECT_BUTTON)
    {
        PlaySE(SE_SELECT);
        MonCreator_CalcStatsEnd(1);
        result = MonCreator_LoadMonParams(&(sMonCreatorWork->mon), 1);
        DrawDialogueFrame(0, FALSE);
        if (result)
        {
            AddTextPrinterParameterized2(0, FONT_NORMAL, gDebugText_MonCreatorAddedBox, 0, NULL, TEXT_COLOR_DARK_GRAY,
                                         TEXT_COLOR_WHITE, TEXT_COLOR_LIGHT_GRAY);
        }
        else
        {
            AddTextPrinterParameterized2(0, FONT_NORMAL, gDebugText_MonCreatorAddedParty, 0, NULL, TEXT_COLOR_DARK_GRAY,
                                         TEXT_COLOR_WHITE, TEXT_COLOR_LIGHT_GRAY);
        }
        CopyWindowToVram(0, COPYWIN_FULL);
        gTasks[taskId].func = Task_MonCreatorExit;
        return;
    }
    if (gMain.newKeys & START_BUTTON)
    {
        PlaySE(SE_SELECT);
        MonCreator_CalcStatsEnd(0);
        result = MonCreator_LoadMonParams(&(sMonCreatorWork->mon), 0);
        DrawDialogueFrame(0, FALSE);
        AddTextPrinterParameterized2(0, FONT_NORMAL, gDebugText_MonCreatorModified, 0, NULL, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_WHITE,
                                     TEXT_COLOR_LIGHT_GRAY);
        CopyWindowToVram(0, COPYWIN_FULL);
        gTasks[taskId].func = Task_MonCreatorExit;
        return;
    }
    if (gMain.newKeys & DPAD_UP)
    {
        MonCreator_DrawCursor(MON_CREATOR_INPUT_DEC);
        return;
    }
    if (gMain.newKeys & DPAD_DOWN)
    {
        MonCreator_DrawCursor(MON_CREATOR_INPUT_INC);
        return;
    }
    if ((gMain.newKeys & L_BUTTON) && (sMonCreatorWork->pageIndex > 0))
    {
        sMonCreatorWork->pageIndex--;
        sMonCreatorWork->cursorIndex = 0;
        gTasks[taskId].func = Task_MonCreatorDrawPage;
        return;
    }
    if ((gMain.newKeys & R_BUTTON) && (sMonCreatorWork->pageIndex < 5))
    {
        sMonCreatorWork->pageIndex++;
        sMonCreatorWork->cursorIndex = 0;
        gTasks[taskId].func = Task_MonCreatorDrawPage;
        return;
    }
}

static void Task_MonCreatorEditValue(u8 taskId)
{
    u8 paramId;
    paramId = sMonCreatorPages[sMonCreatorWork->pageIndex].fields[sMonCreatorWork->cursorIndex];
    if (gMain.newKeys & A_BUTTON)
    {
        gTasks[taskId].func = Task_MonCreatorDrawPage;
        return;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        sMonCreatorWork->values[paramId] = sMonCreatorWork->savedValue;
        gTasks[taskId].func = Task_MonCreatorDrawPage;
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        MonCreator_HandleValueInput(MON_CREATOR_INPUT_INC);
        MonCreator_DrawPageValues();
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        MonCreator_HandleValueInput(MON_CREATOR_INPUT_DEC);
        MonCreator_DrawPageValues();
        return;
    }
    if (sMonCreatorFields[paramId].limits->numDigits != 0xff)
    {
        if ((gMain.newKeys & DPAD_LEFT) && (sMonCreatorWork->digitIndex < sMonCreatorFields[paramId].limits->numDigits - 1))
        {
            sMonCreatorWork->digitIndex++;
            MonCreator_DrawPageValues();
            return;
        }
        if ((gMain.newKeys & DPAD_RIGHT) && (sMonCreatorWork->digitIndex > 0))
        {
            sMonCreatorWork->digitIndex--;
            MonCreator_DrawPageValues();
            return;
        }
    }
}

static void Task_MonCreatorExit(u8 taskId)
{
    if (gMain.newKeys & A_BUTTON)
    {
        gTasks[taskId].func = Task_MonCreatorDrawPage;
        return;
    }
}

static u8 MonCreator_FormatField(u8 *buf, u8 fieldId, u8 color)
{
    u16 i;
    u8 numDigits, digitsWidth;
    if (fieldId == MON_CREATOR_BATTLE_STATS_1)
    {
        MonCreator_CopyText(buf, (u8 *)gDebugText_MonCreatorStatHp, 7);
        MonCreator_CopyFormattedNumber(buf + 7, sMonCreatorWork->values[MON_CREATOR_HP], 3, 1);
        buf[19] = CHAR_SPACE;
        buf[20] = CHAR_SPACE;
        MonCreator_CopyText(buf + 21, (u8 *)gDebugText_MonCreatorStatAtk, 7);
        MonCreator_CopyFormattedNumber(buf + 21 + 7, sMonCreatorWork->values[MON_CREATOR_ATK], 3, 1);
        buf[40] = CHAR_SPACE;
        buf[41] = CHAR_SPACE;
        MonCreator_CopyText(buf + 42, (u8 *)gDebugText_MonCreatorStatDef, 9);
        MonCreator_CopyFormattedNumber(buf + 42 + 7, sMonCreatorWork->values[MON_CREATOR_DEF], 3, 1);
        return 0;
    }
    if (fieldId == MON_CREATOR_BATTLE_STATS_2)
    {
        MonCreator_CopyText(buf, (u8 *)gDebugText_MonCreatorStatSpeed, 7);
        MonCreator_CopyFormattedNumber(buf + 7, sMonCreatorWork->values[MON_CREATOR_SPD], 3, 1);
        buf[19] = CHAR_SPACE;
        buf[20] = CHAR_SPACE;
        MonCreator_CopyText(buf + 21, (u8 *)gDebugText_MonCreatorStatSpAtk, 7);
        MonCreator_CopyFormattedNumber(buf + 21 + 7, sMonCreatorWork->values[MON_CREATOR_SPATK], 3, 1);
        buf[40] = CHAR_SPACE;
        buf[41] = CHAR_SPACE;
        MonCreator_CopyText(buf + 42, (u8 *)gDebugText_MonCreatorStatSpDef, 9);
        MonCreator_CopyFormattedNumber(buf + 42 + 7, sMonCreatorWork->values[MON_CREATOR_SPDEF], 3, 1);
        return 0;
    }
    for (i = 0; i < 10; i++)
        buf[i] = CHAR_SPACE;
    MonCreator_CopyText(buf, (u8 *)sMonCreatorFields[fieldId].label, 9);
    for (i = 10; i < 0x100; i++)
        buf[i] = EOS;
    numDigits = sMonCreatorFields[fieldId].limits->numDigits;
    digitsWidth = numDigits * 4;
    switch (fieldId)
    {
    default:
        buf[0] = EOS;
        break;
    case MON_CREATOR_SPECIES:
        MonCreator_CopyFormattedNumber(buf + 10, sMonCreatorWork->values[fieldId], numDigits, color);
        buf[10 + digitsWidth] = CHAR_SPACE;
        buf[11 + digitsWidth] = EXT_CTRL_CODE_BEGIN;
        buf[12 + digitsWidth] = EXT_CTRL_CODE_COLOR;
        buf[13 + digitsWidth] = color;
        MonCreator_CopyText(buf + 14 + digitsWidth, (u8 *)gSpeciesNames[NationalPokedexNumToSpecies(sMonCreatorWork->values[fieldId])], 5);
        break;
    case MON_CREATOR_GENDER:
        switch (sMonCreatorWork->values[fieldId])
        {
        case 0:
            MonCreator_CopyText(buf + 10, (u8 *)gText_FemaleSymbol, 2);
            break;
        case 1:
            MonCreator_CopyText(buf + 10, (u8 *)gText_None, 2);
            break;
        case 2:
            MonCreator_CopyText(buf + 10, (u8 *)gText_MaleSymbol, 2);
            break;
        }
        break;
    case MON_CREATOR_MOVE1:
    case MON_CREATOR_MOVE2:
    case MON_CREATOR_MOVE3:
    case MON_CREATOR_MOVE4:
        MonCreator_CopyFormattedNumber(buf + 10, sMonCreatorWork->values[fieldId], numDigits, color);
        buf[10 + digitsWidth] = CHAR_SPACE;
        buf[11 + digitsWidth] = EXT_CTRL_CODE_BEGIN;
        buf[12 + digitsWidth] = EXT_CTRL_CODE_COLOR;
        buf[13 + digitsWidth] = color;
        MonCreator_CopyText(buf + 14 + digitsWidth, (u8 *)gMoveNames[sMonCreatorWork->values[fieldId]], 10);
        break;
    case MON_CREATOR_ITEM:
        MonCreator_CopyFormattedNumber(buf + 10, sMonCreatorWork->values[fieldId], numDigits, color);
        buf[10 + digitsWidth] = CHAR_SPACE;
        buf[11 + digitsWidth] = EXT_CTRL_CODE_BEGIN;
        buf[12 + digitsWidth] = EXT_CTRL_CODE_COLOR;
        buf[13 + digitsWidth] = color;
        if (sMonCreatorWork->values[fieldId])
        {
            MonCreator_CopyText(buf + 14 + digitsWidth, (u8 *)GetItemName(sMonCreatorWork->values[fieldId]), 9);
        }
        else
        {
            MonCreator_CopyText(buf + 14 + digitsWidth, (u8 *)gText_None, 9);
        }
        break;
    case MON_CREATOR_ABILITY:
        MonCreator_CopyText(buf + 10,
                      (u8 *)gAbilityNames[GetAbilityBySpecies(NationalPokedexNumToSpecies(sMonCreatorWork->values[MON_CREATOR_SPECIES]), sMonCreatorWork->values[fieldId])],
                      8);
        break;
    case MON_CREATOR_STATUS:
        MonCreator_CopyText(buf + 10, (u8 *)sMonCreatorStatuses[sMonCreatorWork->values[fieldId]].name, 4);
        break;
    case MON_CREATOR_BALL:
        MonCreator_CopyText(buf + 10, (u8 *)GetItemName(sMonCreatorWork->values[fieldId]), 9);
        break;
    case MON_CREATOR_ID:
    case MON_CREATOR_PERSONALITY:
    case MON_CREATOR_HP_IV:
    case MON_CREATOR_ATK_IV:
    case MON_CREATOR_DEF_IV:
    case MON_CREATOR_SPD_IV:
    case MON_CREATOR_SPATK_IV:
    case MON_CREATOR_SPDEF_IV:
    case MON_CREATOR_LEVEL:
    case MON_CREATOR_HP_EV:
    case MON_CREATOR_ATK_EV:
    case MON_CREATOR_DEF_EV:
    case MON_CREATOR_SPD_EV:
    case MON_CREATOR_SPATK_EV:
    case MON_CREATOR_SPDEF_EV:
    case MON_CREATOR_COOL:
    case MON_CREATOR_BEAUTY:
    case MON_CREATOR_CUTE:
    case MON_CREATOR_SMART:
    case MON_CREATOR_TOUGH:
    case MON_CREATOR_SHEEN:
    case MON_CREATOR_FRIENDSHIP:
    case MON_CREATOR_POKERUS:
    case MON_CREATOR_EXP:
        MonCreator_CopyFormattedNumber(buf + 10, sMonCreatorWork->values[fieldId], numDigits, color);
        break;
    case MON_CREATOR_EGG:
        if (sMonCreatorWork->values[fieldId])
            MonCreator_CopyText(buf + 10, (u8 *)gDebugText_MonCreatorOn, 4);
        else
            MonCreator_CopyText(buf + 10, (u8 *)gDebugText_MonCreatorOff, 4);
        break;
    case MON_CREATOR_NATURE:
        MonCreator_CopyText(buf + 10, (u8 *)gNatureNamePointers[sMonCreatorWork->values[fieldId]], 5);
        break;
    }
    return 0;
}

static u32 MonCreator_ReadField(u8 fieldId)
{
    u32 value;
    switch (fieldId)
    {
    default:
        value = sMonCreatorWork->values[fieldId];
        break;
    }
    return value;
}

static void MonCreator_WriteField(u32 value, u8 fieldId)
{
    switch (fieldId)
    {
    default:
        sMonCreatorWork->values[fieldId] = value;
        break;
    case MON_CREATOR_SPECIES:
    case MON_CREATOR_PERSONALITY:
    case MON_CREATOR_ID:
        sMonCreatorWork->values[fieldId] = value;
        MonCreator_CalcStatsInit();
        break;
    case MON_CREATOR_LEVEL:
        sMonCreatorWork->values[fieldId] = value;
        sMonCreatorWork->values[MON_CREATOR_EXP] = gExperienceTables[gSpeciesInfo[NationalPokedexNumToSpecies(sMonCreatorWork->values[MON_CREATOR_SPECIES])].growthRate][value];
        MonCreator_CalcStatsInit();
        break;
    case MON_CREATOR_EXP:
        sMonCreatorWork->values[fieldId] = value;
        MonCreator_CalcExp();
        break;
    case MON_CREATOR_HP_IV:
    case MON_CREATOR_ATK_IV:
    case MON_CREATOR_DEF_IV:
    case MON_CREATOR_SPD_IV:
    case MON_CREATOR_SPATK_IV:
    case MON_CREATOR_SPDEF_IV:
    case MON_CREATOR_HP_EV:
    case MON_CREATOR_ATK_EV:
    case MON_CREATOR_DEF_EV:
    case MON_CREATOR_SPD_EV:
    case MON_CREATOR_SPATK_EV:
    case MON_CREATOR_SPDEF_EV:
        sMonCreatorWork->values[fieldId] = value;
        MonCreator_CalcBattleStats();
        break;
    }
}

static void MonCreator_CalcStatsInit(void)
{
    u32 ivs;
    ivs = ((sMonCreatorWork->values[MON_CREATOR_HP_IV] & 0x0000001f) << 0) | ((sMonCreatorWork->values[MON_CREATOR_ATK_IV] & 0x0000001f) << 5) |
              ((sMonCreatorWork->values[MON_CREATOR_DEF_IV] & 0x0000001f) << 10) | ((sMonCreatorWork->values[MON_CREATOR_SPD_IV] & 0x0000001f) << 15) |
              ((sMonCreatorWork->values[MON_CREATOR_SPATK_IV] & 0x0000001f) << 20) | ((sMonCreatorWork->values[MON_CREATOR_SPDEF_IV] & 0x0000001f) << 25);
    CreateMon(&(sMonCreatorWork->mon), NationalPokedexNumToSpecies(sMonCreatorWork->values[MON_CREATOR_SPECIES]), sMonCreatorWork->values[MON_CREATOR_LEVEL], ivs, 1,
              sMonCreatorWork->values[MON_CREATOR_PERSONALITY], 1, sMonCreatorWork->values[MON_CREATOR_ID]);
    sMonCreatorWork->values[MON_CREATOR_GENDER] = ((u8)(GetMonGender(&(sMonCreatorWork->mon)) + 2));
    sMonCreatorWork->values[MON_CREATOR_NATURE] = GetNature(&(sMonCreatorWork->mon));
    sMonCreatorWork->values[MON_CREATOR_MOVE1] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE1);
    sMonCreatorWork->values[MON_CREATOR_MOVE2] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE2);
    sMonCreatorWork->values[MON_CREATOR_MOVE3] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE3);
    sMonCreatorWork->values[MON_CREATOR_MOVE4] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE4);
    sMonCreatorWork->values[MON_CREATOR_EXP] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_EXP);
    sMonCreatorWork->values[MON_CREATOR_HP] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MAX_HP);
    sMonCreatorWork->values[MON_CREATOR_ATK] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_ATK);
    sMonCreatorWork->values[MON_CREATOR_DEF] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_DEF);
    sMonCreatorWork->values[MON_CREATOR_SPD] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPEED);
    sMonCreatorWork->values[MON_CREATOR_SPATK] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPATK);
    sMonCreatorWork->values[MON_CREATOR_SPDEF] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPDEF);
}

static void MonCreator_CalcExp(void)
{
    u32 zero;
    zero = 0;
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_EXP, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_EXP])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE1, (u8 *)&zero);
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE2, (u8 *)&zero);
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE3, (u8 *)&zero);
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE4, (u8 *)&zero);
    CalculateMonStats(&(sMonCreatorWork->mon));
    GiveMonInitialMoveset(&(sMonCreatorWork->mon));
    sMonCreatorWork->values[MON_CREATOR_LEVEL] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_LEVEL);
    sMonCreatorWork->values[MON_CREATOR_MOVE1] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE1);
    sMonCreatorWork->values[MON_CREATOR_MOVE2] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE2);
    sMonCreatorWork->values[MON_CREATOR_MOVE3] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE3);
    sMonCreatorWork->values[MON_CREATOR_MOVE4] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MOVE4);
    sMonCreatorWork->values[MON_CREATOR_HP] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MAX_HP);
    sMonCreatorWork->values[MON_CREATOR_ATK] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_ATK);
    sMonCreatorWork->values[MON_CREATOR_DEF] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_DEF);
    sMonCreatorWork->values[MON_CREATOR_SPD] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPEED);
    sMonCreatorWork->values[MON_CREATOR_SPATK] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPATK);
    sMonCreatorWork->values[MON_CREATOR_SPDEF] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPDEF);
}

static void MonCreator_CalcBattleStats(void)
{
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_HP_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_HP_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_HP_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_HP_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_ATK_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_ATK_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_ATK_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_ATK_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_DEF_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_DEF_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_DEF_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_DEF_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPEED_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPD_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPEED_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPD_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPATK_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPATK_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPATK_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPATK_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPDEF_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPDEF_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPDEF_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPDEF_EV])));
    CalculateMonStats(&(sMonCreatorWork->mon));
    sMonCreatorWork->values[MON_CREATOR_HP] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_MAX_HP);
    sMonCreatorWork->values[MON_CREATOR_ATK] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_ATK);
    sMonCreatorWork->values[MON_CREATOR_DEF] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_DEF);
    sMonCreatorWork->values[MON_CREATOR_SPD] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPEED);
    sMonCreatorWork->values[MON_CREATOR_SPATK] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPATK);
    sMonCreatorWork->values[MON_CREATOR_SPDEF] = GetMonData(&(sMonCreatorWork->mon), MON_DATA_SPDEF);
}

static void MonCreator_CalcStatsEnd(u8 addNew)
{
    u32 ivs;
    u16 i;
    ivs = ((sMonCreatorWork->values[MON_CREATOR_HP_IV] & 0x0000001f) << 0) | ((sMonCreatorWork->values[MON_CREATOR_ATK_IV] & 0x0000001f) << 5) |
              ((sMonCreatorWork->values[MON_CREATOR_DEF_IV] & 0x0000001f) << 10) | ((sMonCreatorWork->values[MON_CREATOR_SPD_IV] & 0x0000001f) << 15) |
              ((sMonCreatorWork->values[MON_CREATOR_SPATK_IV] & 0x0000001f) << 20) | ((sMonCreatorWork->values[MON_CREATOR_SPDEF_IV] & 0x0000001f) << 25);
    CreateMon(&(sMonCreatorWork->mon), NationalPokedexNumToSpecies(sMonCreatorWork->values[MON_CREATOR_SPECIES]), sMonCreatorWork->values[MON_CREATOR_LEVEL], ivs, 1,
              sMonCreatorWork->values[MON_CREATOR_PERSONALITY], 1, sMonCreatorWork->values[MON_CREATOR_ID]);
    if (sMonCreatorWork->values[MON_CREATOR_MOVE1])
    {
        SetMonMoveSlot(&(sMonCreatorWork->mon), sMonCreatorWork->values[MON_CREATOR_MOVE1], 0);
    }
    if (sMonCreatorWork->values[MON_CREATOR_MOVE2])
    {
        SetMonMoveSlot(&(sMonCreatorWork->mon), sMonCreatorWork->values[MON_CREATOR_MOVE2], 1);
    }
    if (sMonCreatorWork->values[MON_CREATOR_MOVE3])
    {
        SetMonMoveSlot(&(sMonCreatorWork->mon), sMonCreatorWork->values[MON_CREATOR_MOVE3], 2);
    }
    if (sMonCreatorWork->values[MON_CREATOR_MOVE4])
    {
        SetMonMoveSlot(&(sMonCreatorWork->mon), sMonCreatorWork->values[MON_CREATOR_MOVE4], 3);
    }
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_EXP, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_EXP])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_HP_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_HP_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_HP_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_HP_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_ATK_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_ATK_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_ATK_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_ATK_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_DEF_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_DEF_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_DEF_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_DEF_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPEED_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPD_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPEED_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPD_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPATK_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPATK_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPATK_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPATK_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPDEF_IV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPDEF_IV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SPDEF_EV, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SPDEF_EV])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_COOL, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_COOL])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_BEAUTY, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_BEAUTY])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_CUTE, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_CUTE])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SMART, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SMART])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_TOUGH, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_TOUGH])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_SHEEN, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_SHEEN])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_FRIENDSHIP, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_FRIENDSHIP])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_POKERUS, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_POKERUS])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_HELD_ITEM, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_ITEM])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_ABILITY_NUM, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_ABILITY])));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_STATUS, (u8 *)(&(sMonCreatorStatuses[sMonCreatorWork->values[MON_CREATOR_STATUS]].status)));
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_IS_EGG, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_EGG])));
    if (sMonCreatorWork->values[MON_CREATOR_EGG])
    {
        SetMonData(&(sMonCreatorWork->mon), MON_DATA_NICKNAME, gText_EggNickname);
    }
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_POKEBALL, (u8 *)(&(sMonCreatorWork->values[MON_CREATOR_BALL])));
#if 1
    SetMonData(&(sMonCreatorWork->mon), MON_DATA_OT_NAME, (u8 *)gDebugText_MonCreatorDefaultName);
    if (addNew)
    {
        i = 255;
        SetMonData(&(sMonCreatorWork->mon), MON_DATA_MET_LOCATION, (u8 *)&i);
    }
#else
    if (addNew)
    {
        i = 255;
        SetMonData(&(sMonCreatorWork->mon), MON_DATA_OT_NAME, (u8 *)gDebugText_MonCreatorDefaultName);
        SetMonData(&(sMonCreatorWork->mon), MON_DATA_MET_LOCATION, (u8 *)&i);
    }
#endif
    CalculateMonStats(&(sMonCreatorWork->mon));
}

static void MonCreator_DrawCursor(u8 input)
{
    u8 cursorStr[] = {CHAR_BLACK_TRIANGLE, EOS};
    u8 spaceStr[] = {CHAR_SPACE, EOS};
    switch (input)
    {
    case MON_CREATOR_INPUT_INIT:
        MON_CREATOR_PRINT(cursorStr, 1, 1 + sMonCreatorWork->cursorIndex * 2);
        break;
    case MON_CREATOR_INPUT_INC:
        if (sMonCreatorWork->cursorIndex < (sMonCreatorPages[sMonCreatorWork->pageIndex].count - 1))
        {
            MON_CREATOR_PRINT(spaceStr, 1, 1 + sMonCreatorWork->cursorIndex * 2);
            sMonCreatorWork->cursorIndex++;
            MON_CREATOR_PRINT(cursorStr, 1, 1 + sMonCreatorWork->cursorIndex * 2);
        }
        break;
    case MON_CREATOR_INPUT_DEC:
        if (sMonCreatorWork->cursorIndex > 0)
        {
            MON_CREATOR_PRINT(spaceStr, 1, 1 + sMonCreatorWork->cursorIndex * 2);
            sMonCreatorWork->cursorIndex--;
            MON_CREATOR_PRINT(cursorStr, 1, 1 + sMonCreatorWork->cursorIndex * 2);
        }
        break;
    }
}

static void MonCreator_DrawPage(void)
{
    u16 i;
    ClearDialogWindowAndFrameToTransparent(0, TRUE);
    FillWindowPixelBuffer(sMonCreatorWork->windowId, PIXEL_FILL(TEXT_COLOR_WHITE));
    i = 0;
    while (sMonCreatorPages[sMonCreatorWork->pageIndex].fields[i] != 0xff)
    {
        sMonCreatorWork->text[0] = EXT_CTRL_CODE_BEGIN;
        sMonCreatorWork->text[1] = EXT_CTRL_CODE_COLOR;
        sMonCreatorWork->text[2] = TEXT_COLOR_BLUE;
        MonCreator_FormatField(&sMonCreatorWork->text[3], sMonCreatorPages[sMonCreatorWork->pageIndex].fields[i], TEXT_COLOR_BLUE);
        MON_CREATOR_PRINT(sMonCreatorWork->text, 2, 1 + i * 2);
        i++;
    }
    CopyBgTilemapBufferToVram(0);
    CopyBgTilemapBufferToVram(1);
}

static void MonCreator_DrawPageValues(void)
{
    u16 i;
    FillWindowPixelBuffer(sMonCreatorWork->windowId, PIXEL_FILL(TEXT_COLOR_WHITE));
    i = 0;
    while (sMonCreatorPages[sMonCreatorWork->pageIndex].fields[i] != 0xff)
    {
        sMonCreatorWork->text[0] = EXT_CTRL_CODE_BEGIN;
        sMonCreatorWork->text[1] = EXT_CTRL_CODE_COLOR;
        if (i == sMonCreatorWork->cursorIndex)
        {
            sMonCreatorWork->text[2] = TEXT_COLOR_DARK_GRAY;
            MonCreator_FormatField(&sMonCreatorWork->text[3], sMonCreatorPages[sMonCreatorWork->pageIndex].fields[i], TEXT_COLOR_DARK_GRAY);
        }
        else
        {
            sMonCreatorWork->text[2] = TEXT_COLOR_BLUE;
            MonCreator_FormatField(&sMonCreatorWork->text[3], sMonCreatorPages[sMonCreatorWork->pageIndex].fields[i], TEXT_COLOR_BLUE);
        }
        MON_CREATOR_PRINT(sMonCreatorWork->text, 2, 1 + i * 2);
        i++;
    }
    CopyBgTilemapBufferToVram(0);
    CopyBgTilemapBufferToVram(1);
}

static const u32 sMonCreatorValueFields[] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000};

static void MonCreator_HandleValueInput(u8 input)
{
    u32 data, dataMin, dataMax, value;
    data = MonCreator_ReadField(sMonCreatorPages[sMonCreatorWork->pageIndex].fields[sMonCreatorWork->cursorIndex]);
    dataMin = sMonCreatorFields[sMonCreatorPages[sMonCreatorWork->pageIndex].fields[sMonCreatorWork->cursorIndex]].limits->min;
    dataMax = sMonCreatorFields[sMonCreatorPages[sMonCreatorWork->pageIndex].fields[sMonCreatorWork->cursorIndex]].limits->max;
    value = sMonCreatorValueFields[sMonCreatorWork->digitIndex];
    switch (sMonCreatorFields[sMonCreatorPages[sMonCreatorWork->pageIndex].fields[sMonCreatorWork->cursorIndex]].limits->mode)
    {
    case MON_CREATOR_LIMIT_INCDEC:
        switch (input)
        {
        case MON_CREATOR_INPUT_INC:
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
        case MON_CREATOR_INPUT_DEC:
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
    MonCreator_WriteField(data, sMonCreatorPages[sMonCreatorWork->pageIndex].fields[sMonCreatorWork->cursorIndex]);
}

static void MonCreator_SetNumericField(u8 *buf, u8 num, u8 color, u8 digit)
{
    *buf = EXT_CTRL_CODE_BEGIN;
    buf++;
    *buf = EXT_CTRL_CODE_COLOR;
    buf++;
    if (color == 2)
    {
        if (digit == sMonCreatorWork->digitIndex)
            *buf = TEXT_COLOR_RED;
        else
            *buf = TEXT_COLOR_GREEN;
    }
    else
    {
        *buf = TEXT_COLOR_BLUE;
    }
    buf++;
    *buf = CHAR_0 + num;
}

static void MonCreator_CopyFormattedNumber(u8 *buf, u32 num, u8 length, u8 color)
{
    u8 i;
    i = 0;
    switch (length)
    {
    default:
    case 10:
        MonCreator_SetNumericField(&buf[i], num / 1000000000, color, 9);
        num = num % 1000000000;
        i += 4;
    case 9:
        MonCreator_SetNumericField(&buf[i], num / 100000000, color, 8);
        num = num % 100000000;
        i += 4;
    case 8:
        MonCreator_SetNumericField(&buf[i], num / 10000000, color, 7);
        num = num % 10000000;
        i += 4;
    case 7:
        MonCreator_SetNumericField(&buf[i], num / 1000000, color, 6);
        num = num % 1000000;
        i += 4;
    case 6:
        MonCreator_SetNumericField(&buf[i], num / 100000, color, 5);
        num = num % 100000;
        i += 4;
    case 5:
        MonCreator_SetNumericField(&buf[i], num / 10000, color, 4);
        num = num % 10000;
        i += 4;
    case 4:
        MonCreator_SetNumericField(&buf[i], num / 1000, color, 3);
        num = num % 1000;
        i += 4;
    case 3:
        MonCreator_SetNumericField(&buf[i], num / 100, color, 2);
        num = num % 100;
        i += 4;
    case 2:
        MonCreator_SetNumericField(&buf[i], num / 10, color, 1);
        num = num % 10;
        i += 4;
    case 1:
        MonCreator_SetNumericField(&buf[i], num, color, 0);
    }
}

static void MonCreator_CopyText(u8 *buf, u8 *str, u8 length)
{
    u8 i;
    i = 0;
    while ((str[i] != EOS) && (i < length))
    {
        buf[i] = str[i];
        i++;
    }
}

#endif // DEBUG
