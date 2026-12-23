#ifdef DEBUG

#include "global.h"
#include "battle.h"
#include "bg.h"
#include "decompress.h"
#include "dma3.h"
#include "gpu_regs.h"
#include "scanline_effect.h"
#include "sprite.h"
#include "text.h"
#include "contest.h"
#include "contest_link.h"
#include "debug_menu.h"
#include "debug_message.h"
#include "debug_menu_bmp.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "field_screen_effect.h"
#include "link.h"
#include "main.h"
#include "task.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "start_menu.h"
#include "window.h"

#include "contest_util.h"
#include "constants/characters.h"
#include "tv.h"
#include "data.h"
#include "pokemon.h"
#include "script.h"
#include "sound.h"
#include "strings.h"
#include "string_util.h"
#include "constants/moves.h"
#include "constants/rgb.h"
#include "constants/species.h"
#include "constants/songs.h"
#include "constants/flags.h"
#include "constants/contest.h"

EWRAM_DATA u8 gDebugSkipContestJudging = 0;
static u8 sContestWindowId;

static void CloseContestDebugWindow(void);

#define tTimer data[0]
// The link task and its B-button watcher each store the other task's ID here.
#define tPartnerTaskId data[10]

static u8 StartContestLink(void);
static void Task_SendContestMon(u8 taskId);
static void SendRng(u8 taskId);
static void SendLeaderIds(u8 taskId);
static void WaitForDisconnect(u8 taskId);
static void StartDisconnect(u8 taskId);
static void SelectLeader(u8 taskId);
static void SendTurnOrder(u8 taskId);
static void FinishSetup(u8 taskId);
static void WatchForCancel(u8 watcherId);
static void Task_InitContestLink(u8 taskId);
static void WaitForCable(u8 taskId);
static void ConfirmPlayers(u8 taskId);
static void WaitForPlayers(u8 taskId);
static void OpenContestEditor(void);
static void OpenContestTvEditor(void);
static void CB2_DebugResourceOverflow(void);

static u8 OpenContestParameters(void);
static u8 OpenLinkContestParameters(void);
static u8 OpenContestResults(void);
static u8 SetHighScores(void);
static u8 ResetScores(void);
static u8 FillMuseum(void);
static u8 OpenContestTvParameters(void);
static u8 HandleContestDebugInput(void);

static const struct MenuAction sContestDebugActions[] =
{
    {gDebugText_ContestContestCustom, {.u8_void = OpenContestParameters}},
    {gDebugText_ContestContestResults, {.u8_void = OpenContestResults}},
    {gDebugText_ContestContestLink, {.u8_void = OpenLinkContestParameters}},
    {gDebugText_ContestContestLinkInit, {.u8_void = StartContestLink}},
    {gDebugText_ContestContestHighScoreFlag, {.u8_void = SetHighScores}},
    {gDebugText_ContestResetScores, {.u8_void = ResetScores}},
    {gDebugText_ContestFillMuseum, {.u8_void = FillMuseum}},
    {gDebugText_ContestContestTvData, {.u8_void = OpenContestTvParameters}},
};

static const struct WindowTemplate sContestWindowTemplate = {0, 1, 1, 17, 17, 15, 8};

u8 DebugAction_ContestTest(void)
{
    sContestWindowId = AddWindow(&sContestWindowTemplate);
    DrawStdWindowFrame(sContestWindowId, FALSE);
    PrintMenuTable(sContestWindowId, ARRAY_COUNT(sContestDebugActions), sContestDebugActions);
    InitMenuInUpperLeftCornerNormal(sContestWindowId, ARRAY_COUNT(sContestDebugActions), 0);
    PutWindowTilemap(sContestWindowId);
    CopyWindowToVram(sContestWindowId, COPYWIN_FULL);
    gMenuCallback = HandleContestDebugInput;
    return FALSE;
}

static u8 HandleContestDebugInput(void)
{
    s8 choice = Menu_ProcessInput();

    if (choice == MENU_NOTHING_CHOSEN)
        return FALSE;
    if (choice == MENU_B_PRESSED)
    {
        CloseContestDebugWindow();
        HideStartMenu();
        return TRUE;
    }
    gMenuCallback = sContestDebugActions[choice].func.u8_void;
    return FALSE;
}

static void CloseContestDebugWindow(void)
{
    ClearStdWindowAndFrameToTransparent(sContestWindowId, TRUE);
    RemoveWindow(sContestWindowId);
}

static void Task_WaitForContestResultsFade(u8 taskId);

static u8 OpenContestResults(void)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    CreateTask(Task_WaitForContestResultsFade, 0xFF);
    return TRUE;
}

static void Task_WaitForContestResultsFade(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        DestroyTask(taskId);
        if (!(gLinkContestFlags & LINK_CONTEST_FLAG_IS_LINK))
            DebugCalculateContestFinalScores();
        CB2_StartShowContestResults();
    }
}

static u8 OpenContestParameters(void)
{
    gLinkContestFlags = 0;
    OpenContestEditor();
    return FALSE;
}

static u8 OpenLinkContestParameters(void)
{
    OpenContestEditor();
    return FALSE;
}

static u8 StartContestLink(void)
{
    u8 linkTask;
    u8 cancelTask;

    linkTask = CreateTask(Task_InitContestLink, 0);
    SetTaskFuncWithFollowupFunc(linkTask, Task_InitContestLink, Task_SendContestMon);
    cancelTask = CreateTask(WatchForCancel, 1);
    gTasks[cancelTask].tPartnerTaskId = linkTask;
    gTasks[linkTask].tPartnerTaskId = cancelTask;
    return TRUE;
}

static void Task_SendContestMon(u8 taskId)
{
    CreateContestMonFromParty(0);
    SetTaskFuncWithFollowupFunc(taskId, Task_LinkContest_CommunicateMonsRS, SendRng);
}

static void SendRng(u8 taskId)
{
    SetTaskFuncWithFollowupFunc(taskId, Task_LinkContest_CommunicateRngRS, SendLeaderIds);
}

static void SendLeaderIds(u8 taskId)
{
    SetTaskFuncWithFollowupFunc(taskId, Task_LinkContest_CommunicateLeaderIdsRS, SelectLeader);
}

static void WaitForDisconnect(u8 taskId)
{
    if (!gReceivedRemoteLinkPlayers)
    {
        DestroyTask(gTasks[taskId].tPartnerTaskId);
        DestroyTask(taskId);
        CloseContestDebugWindow();
        HideStartMenu();
    }
}

static void StartDisconnect(u8 taskId)
{
    SetCloseLinkCallback();
    gTasks[taskId].func = WaitForDisconnect;
}

static void SelectLeader(u8 taskId)
{
    int i;
    u8 ids[CONTESTANT_COUNT];

    for (i = 0; i < CONTESTANT_COUNT; i++)
        ids[i] = gTasks[taskId].data[5 + i];
    gContestLinkLeaderIndex = LinkContest_GetLeaderIndex(ids);
    CalculateRound1Points(gSpecialVar_ContestCategory);
    SortContestants(FALSE);
    SetTaskFuncWithFollowupFunc(taskId, Task_LinkContest_CommunicateRound1Points, SendTurnOrder);
}

static void SendTurnOrder(u8 taskId)
{
    SetTaskFuncWithFollowupFunc(taskId, Task_LinkContest_CommunicateTurnOrder, FinishSetup);
}

static void FinishSetup(u8 taskId)
{
    DestroyTask(gTasks[taskId].tPartnerTaskId);
    DestroyTask(taskId);
    CloseContestDebugWindow();
    HideStartMenu();
}

static void WatchForCancel(u8 watcherId)
{
    if (gMain.newKeys == B_BUTTON)
        gTasks[gTasks[watcherId].tPartnerTaskId].func = StartDisconnect;
}

static void Task_InitContestLink(u8 taskId)
{
    u8 i;

    OpenLink();
    for (i = 0; i < MAX_LINK_PLAYERS; i++)
        gBlockRecvBuffer[i][0] = 0xFF;
    gTasks[taskId].tTimer = 0;
    gTasks[taskId].func = WaitForCable;
}

static void WaitForCable(u8 taskId)
{
    if (gTasks[taskId].tTimer < 10)
    {
        gTasks[taskId].tTimer++;
        return;
    }
    if (GetLinkPlayerCount_2() < CONTESTANT_COUNT)
        return;
    gTasks[taskId].tTimer = 0;
    if (IsLinkMaster())
        gTasks[taskId].func = ConfirmPlayers;
    else
        gTasks[taskId].func = WaitForPlayers;
}

static void ConfirmPlayers(u8 taskId)
{
    if (gTasks[taskId].tTimer++ == 100)
    {
        CheckShouldAdvanceLinkState();
        gTasks[taskId].tTimer = 0;
        gTasks[taskId].func = WaitForPlayers;
    }
}

static void WaitForPlayers(u8 taskId)
{
    if (!gReceivedRemoteLinkPlayers)
        return;

    gContestPlayerMonIndex = GetMultiplayerId();
    if (GetLinkPlayerCount() == CONTESTANT_COUNT)
    {
        gLinkContestFlags = LINK_CONTEST_FLAG_IS_LINK;
        SwitchTaskToFollowupFunc(taskId);
    }
}

static const struct BgTemplate sContestEditorBg[] = {{.bg = 0, .charBaseIndex = 2, .mapBaseIndex = 31}};
static const u16 sEditorPalette[16] = {0,      0x2529, 0x001F, 0x03E0, 0x7C00, 0x03FF, 0x7FE0, 0x7C1F,
                                       0x675A, 0,      0,      0x779C, 0x7FFF, 0x7F33, 0x72EF, 0x7FFF};
static void InitContestEditorDisplay(void);
static void ClearContestEditorVram(void);
static void CB2_ContestEditor(void);
static void VBlankCB_ContestEditor(void);
static void PrintEditorText(int windowId, const u8 *text);
static void OpenContestEditor(void);
static void PrintContestantNames(u8 selected);
static void PrintCool(u8 contestant);
static void PrintCute(u8 contestant);
static void PrintBeauty(u8 contestant);
static void PrintSmart(u8 contestant);
static void PrintTough(u8 contestant);
static void PrintSheen(u8 contestant);
static void PrintMove(u8 contestant, u8 slot);
static void PrintCategory(u8 category);
static void PrintRank(u8 rank);
static void PrintConditionPoints(u8 contestant, u8 category);
static void PrintContestantFields(u8 contestant);
static void ApplyLeadMonEdits(void);
static void SpriteCB_ContestCursor(struct Sprite *cursor);
static void SelectContestant(struct Sprite *cursor, s8 data, u8 contestant);
static void SelectContestant1(struct Sprite *cursor, s8 data);
static void SelectContestant2(struct Sprite *cursor, s8 data);
static void SelectContestant3(struct Sprite *cursor, s8 data);
static void SelectContestant4(struct Sprite *cursor, s8 data);
static u8 AdjustCondition(u8 contestant, u8 value, s8 data);
static void AdjustCool(struct Sprite *cursor, s8 data);
static void AdjustCute(struct Sprite *cursor, s8 data);
static void AdjustBeauty(struct Sprite *cursor, s8 data);
static void AdjustSmart(struct Sprite *cursor, s8 data);
static void AdjustTough(struct Sprite *cursor, s8 data);
static void AdjustSheen(struct Sprite *cursor, s8 data);
static u16 AdjustMove(u8 contestant, u16 move, s8 data);
static void AdjustMove1(struct Sprite *cursor, s8 data);
static void AdjustMove2(struct Sprite *cursor, s8 data);
static void AdjustMove3(struct Sprite *cursor, s8 data);
static void AdjustMove4(struct Sprite *cursor, s8 data);
static void AdjustCategory(struct Sprite *cursor, s8 data);
static void AdjustRank(struct Sprite *cursor, s8 data);
static void CB2_WaitForContestFade(void);
static void StartEditedContest(struct Sprite *cursor, s8 data);
static void CloseContestEditor(struct Sprite *cursor, s8 data);
static void OpenContestTvEditor(void);
static void SpriteCB_ContestTvCursor(struct Sprite *cursor);
static void AdjustContestTvField(struct Sprite *cursor, u8 pos, s8 addsub);
static void PrintContestTvFields(struct Sprite *cursor);
static void InitContestEditorDisplay(void)
{
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP);
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG0_ON | DISPCNT_OBJ_ON);
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(DISPCNT_MODE_0, sContestEditorBg, ARRAY_COUNT(sContestEditorBg));
    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    gBattle_BG2_X = 0;
    gBattle_BG2_Y = 0;
    gBattle_BG3_X = 0;
    gBattle_BG3_Y = 0;
}

static void ClearContestEditorVram(void)
{
    RequestDma3Fill(0, (void *)BG_VRAM, 0x8000, 1);
    RequestDma3Fill(0, (void *)BG_VRAM + 0x8000, 0x8000, 1);
    RequestDma3Fill(0, (void *)OBJ_VRAM0, 0x8000, 1);
    LoadPalette(sEditorPalette, BG_PLTT_ID(15), sizeof(sEditorPalette));
}

static void CB2_ContestEditor(void)
{
    AnimateSprites();
    BuildOamBuffer();
    RunTasks();
    UpdatePaletteFade();
    CopyBgTilemapBufferToVram(0);
    if (gMain.newKeys == SELECT_BUTTON)
    {
        FreeAllWindowBuffers();
        SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);
    }
}

static void VBlankCB_ContestEditor(void)
{
    SetGpuReg(REG_OFFSET_BG0HOFS, gBattle_BG0_X);
    SetGpuReg(REG_OFFSET_BG0VOFS, gBattle_BG0_Y);
    SetGpuReg(REG_OFFSET_BG1HOFS, gBattle_BG1_X);
    SetGpuReg(REG_OFFSET_BG1VOFS, gBattle_BG1_Y);
    SetGpuReg(REG_OFFSET_BG2HOFS, gBattle_BG2_X);
    SetGpuReg(REG_OFFSET_BG2VOFS, gBattle_BG2_Y);
    SetGpuReg(REG_OFFSET_BG3HOFS, gBattle_BG3_X);
    SetGpuReg(REG_OFFSET_BG3VOFS, gBattle_BG3_Y);
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
    ScanlineEffect_InitHBlankDmaTransfer();
}

static void PrintEditorText(int windowId, const u8 *text)
{
    // Indices in the contest editor palette for background, text and shadow.
    static const u8 colors[] = {15, 1, 8};

    AddTextPrinterParameterized4(windowId, FONT_NORMAL, 0, 0, 0, 0, colors, 0, text);
    PutWindowTilemap(windowId);
}

#define NAME_TILE_COUNT (5 * 2)
#define CONDITION_LABEL_LEN (5 * 2)
#define CONDITION_VALUE_LEN (3 * 2)
#define MOVE_NAME_LEN (7 * 2)
#define START_LEN (10 * 2)
#define RETURN_LEN (3 * 2)
#define BP_LEN (3 * 2)
#define BP_VALUE_LEN (3 * 2)
#define RANK_LEN (9 * 2)
#define MOVE_ID_LEN (3 * 2 * 4)
#define NAME_BASE_BLOCK 2
#define CONDITION_LABEL_BASE_BLOCK (NAME_BASE_BLOCK + NAME_TILE_COUNT * CONTESTANT_COUNT)
#define COOL_VALUE_BASE_BLOCK (CONDITION_LABEL_BASE_BLOCK + CONDITION_LABEL_LEN * 6)
#define CUTE_VALUE_BASE_BLOCK (COOL_VALUE_BASE_BLOCK + CONDITION_VALUE_LEN)
#define BEAUTY_VALUE_BASE_BLOCK (CUTE_VALUE_BASE_BLOCK + CONDITION_VALUE_LEN)
#define SMART_VALUE_BASE_BLOCK (BEAUTY_VALUE_BASE_BLOCK + CONDITION_VALUE_LEN)
#define TOUGH_VALUE_BASE_BLOCK (SMART_VALUE_BASE_BLOCK + CONDITION_VALUE_LEN)
#define SHEEN_VALUE_BASE_BLOCK (TOUGH_VALUE_BASE_BLOCK + CONDITION_VALUE_LEN)
#define MOVE_NAME_BASE_BLOCK (SHEEN_VALUE_BASE_BLOCK + CONDITION_VALUE_LEN)
#define START_BASE_BLOCK (MOVE_NAME_BASE_BLOCK + MOVE_NAME_LEN * 4)
#define RETURN_BASE_BLOCK (START_BASE_BLOCK + START_LEN)
#define BP_BASE_BLOCK (RETURN_BASE_BLOCK + RETURN_LEN)
#define BP_VALUE_BASE_BLOCK (BP_BASE_BLOCK + BP_LEN)
#define RANK_BASE_BLOCK (BP_VALUE_BASE_BLOCK + BP_VALUE_LEN)
#define MOVE_ID_BASE_BLOCK (RANK_BASE_BLOCK + RANK_LEN)

#define NUM_CURSOR_ROWS 9
static const u8 sCursorX[NUM_CURSOR_ROWS][2] = {
    {1 * 8, 16 * 8}, {1 * 8, 16 * 8}, {2 * 8, 2 * 8},  {6 * 8, 21 * 8}, {6 * 8, 21 * 8},
    {6 * 8, 21 * 8}, {1 * 8, 16 * 8}, {1 * 8, 16 * 8}, {2 * 8, 17 * 8},
};

static const u8 sCursorY[NUM_CURSOR_ROWS] = {
    1 * 8, 3 * 8, 5 * 8, 7 * 8, 9 * 8, 11 * 8, 15 * 8, 17 * 8, 19 * 8,
};

const u8 gDebugContestCursorGfx[32] = {
    0x00, 0x11, 0x11, 0x00, 0x10, 0x11, 0x01, 0x01,
    0x11, 0x11, 0x11, 0x10, 0x11, 0x11, 0x11, 0x10,
    0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
    0x10, 0x11, 0x11, 0x01, 0x00, 0x11, 0x11, 0x00,
};

const u16 gDebugContestCursorPal[16] = {0, RGB(31, 13, 11)};
static const struct SpriteSheet sCursorSheet = {gDebugContestCursorGfx, sizeof(gDebugContestCursorGfx), 1200};
static const struct SpritePalette sCursorPalette = {gDebugContestCursorPal, 1200};
static const struct OamData sCursorOam = {.shape = SPRITE_SHAPE(8x8), .size = SPRITE_SIZE(8x8)};
static const struct SpriteTemplate sCursorTemplate = {.tileTag = 1200,
                                                      .paletteTag = 1200,
                                                      .oam = &sCursorOam,
                                                      .anims = gDummySpriteAnimTable,
                                                      .affineAnims = gDummySpriteAffineAnimTable,
                                                      .callback = SpriteCB_ContestCursor};
static void (*const sContestFieldActions[][2])(struct Sprite *, s8) = {
    {SelectContestant1, SelectContestant2},
    {SelectContestant3, SelectContestant4},
    {AdjustRank, AdjustRank},
    {AdjustCool, AdjustCute},
    {AdjustBeauty, AdjustSmart},
    {
        AdjustTough,
        AdjustSheen,
    },
    {AdjustMove1, AdjustMove2},
    {AdjustMove3, AdjustMove4},
    {AdjustCategory, CloseContestEditor},
};

static const u8 *const sConditionNames[] = {
    gDebugText_ContestCatCool, gDebugText_ContestCatBeauty, gDebugText_ContestCatCute, gDebugText_ContestCatSmart, gDebugText_ContestCatTough, gDebugText_ContestSheen,
};

static const u8 *const sCategoryNames[] = {
    gDebugText_ContestTypeCool, gDebugText_ContestTypeBeauty, gDebugText_ContestTypeCute, gDebugText_ContestTypeSmart, gDebugText_ContestTypeTough,
};

static const u8 *const sRankNames[] = {
    gDebugText_ContestRankNormal,
    gDebugText_ContestRankSuper,
    gDebugText_ContestRankHyper,
    gDebugText_ContestRankMaster,
};

static const struct WindowTemplate sContestParamWindows[] = {
    {0, 0, 6, 5, 2, 15, CONDITION_LABEL_BASE_BLOCK + CONDITION_LABEL_LEN * 0},
    {0, 15, 6, 5, 2, 15, CONDITION_LABEL_BASE_BLOCK + CONDITION_LABEL_LEN * 1},
    {0, 0, 8, 5, 2, 15, CONDITION_LABEL_BASE_BLOCK + CONDITION_LABEL_LEN * 2},
    {0, 15, 8, 5, 2, 15, CONDITION_LABEL_BASE_BLOCK + CONDITION_LABEL_LEN * 3},
    {0, 0, 10, 5, 2, 15, CONDITION_LABEL_BASE_BLOCK + CONDITION_LABEL_LEN * 4},
    {0, 15, 10, 5, 2, 15, CONDITION_LABEL_BASE_BLOCK + CONDITION_LABEL_LEN * 5},
    {0, 2, 0, 5, 2, 15, NAME_BASE_BLOCK + NAME_TILE_COUNT * 0},
    {0, 17, 0, 5, 2, 15, NAME_BASE_BLOCK + NAME_TILE_COUNT * 1},
    {0, 2, 2, 5, 2, 15, NAME_BASE_BLOCK + NAME_TILE_COUNT * 2},
    {0, 17, 2, 5, 2, 15, NAME_BASE_BLOCK + NAME_TILE_COUNT * 3},
    {0, 3, 4, 9, 2, 15, RANK_BASE_BLOCK},
    {0, 3, 18, 10, 2, 15, START_BASE_BLOCK},
    {0, 0, 12, 3, 2, 15, BP_BASE_BLOCK},
    {0, 3, 12, 3, 2, 15, BP_VALUE_BASE_BLOCK},
    {0, 18, 18, 3, 2, 15, RETURN_BASE_BLOCK},
    {0, 7, 6, 3, 2, 15, COOL_VALUE_BASE_BLOCK},
    {0, 22, 6, 3, 2, 15, CUTE_VALUE_BASE_BLOCK},
    {0, 7, 8, 3, 2, 15, BEAUTY_VALUE_BASE_BLOCK},
    {0, 22, 8, 3, 2, 15, SMART_VALUE_BASE_BLOCK},
    {0, 7, 10, 3, 2, 15, TOUGH_VALUE_BASE_BLOCK},
    {0, 22, 10, 3, 2, 15, SHEEN_VALUE_BASE_BLOCK},
    {0, 2, 14, 7, 2, 15, MOVE_NAME_BASE_BLOCK + MOVE_NAME_LEN * 0},
    {0, 17, 14, 7, 2, 15, MOVE_NAME_BASE_BLOCK + MOVE_NAME_LEN * 1},
    {0, 2, 16, 7, 2, 15, MOVE_NAME_BASE_BLOCK + MOVE_NAME_LEN * 2},
    {0, 17, 16, 7, 2, 15, MOVE_NAME_BASE_BLOCK + MOVE_NAME_LEN * 3},
    {0, 2 + 7, 14, 3, 2, 15, MOVE_ID_BASE_BLOCK + 3 * 2 * 0},
    {0, 17 + 7, 14, 3, 2, 15, MOVE_ID_BASE_BLOCK + 3 * 2 * 1},
    {0, 2 + 7, 16, 3, 2, 15, MOVE_ID_BASE_BLOCK + 3 * 2 * 2},
    {0, 17 + 7, 16, 3, 2, 15, MOVE_ID_BASE_BLOCK + 3 * 2 * 3},
    {0xFF, 0, 0, 0, 0, 0, 0},
};

enum
{
    CONDITION_LABEL_0_WIN,
    CONDITION_LABEL_1_WIN,
    CONDITION_LABEL_2_WIN,
    CONDITION_LABEL_3_WIN,
    CONDITION_LABEL_4_WIN,
    CONDITION_LABEL_5_WIN,
    TRAINER_NAME_0_WIN,
    TRAINER_NAME_1_WIN,
    TRAINER_NAME_2_WIN,
    TRAINER_NAME_3_WIN,
    RANK_WIN,
    CATEGORY_WIN,
    BP_WIN,
    BP_NUM_WIN,
    RETURN_WIN,
    COOL_VALUE_WIN,
    CUTE_NUM_WIN,
    BEAUTY_VALUE_WIN,
    SMART_VALUE_WIN,
    TOUGH_VALUE_WIN,
    SHEEN_VALUE_WIN,
    MOVE_NAME_0_WIN,
    MOVE_NAME_1_WIN,
    MOVE_NAME_2_WIN,
    MOVE_NAME_3_WIN,
    MOVE_ID_0_WIN,
    MOVE_ID_1_WIN,
    MOVE_ID_2_WIN,
    MOVE_ID_3_WIN,
};

static void OpenContestEditor(void)
{
    u8 i, spriteId;
    gPaletteFade.bufferTransferDisabled = TRUE;
    SetVBlankCallback(NULL);
    InitContestEditorDisplay();
    ScanlineEffect_Clear();
    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();
    FreeAllSpritePalettes();
    ClearContestEditorVram();
    SetVBlankCallback(VBlankCB_ContestEditor);
    SetMainCallback2(CB2_ContestEditor);
    gPaletteFade.bufferTransferDisabled = 0;
    InitWindows(sContestParamWindows);
    DeactivateAllTextPrinters();
    gContestMonPartyIndex = 0;
    if (gContestMons[0].nickname[0] == 0)
    {
        SetContestants(0, 0);
    }
    CreateContestMonFromParty(gContestMonPartyIndex);
    for (i = 0; i < 6; i++)
    {
        PrintEditorText(CONDITION_LABEL_0_WIN + i, sConditionNames[i]);
    }
    gSpecialVar_ContestCategory = gSpecialVar_ContestRank = 0;
    PrintCategory(gSpecialVar_ContestCategory);
    PrintRank(gSpecialVar_ContestRank);
    PrintEditorText(RETURN_WIN, gDebugText_ContestSet);
    PrintEditorText(BP_WIN, gDebugText_ContestPointsLabel);
    LoadSpriteSheet(&sCursorSheet);
    LoadSpritePalette(&sCursorPalette);
    PrintContestantNames(3);
    PrintContestantFields(3);
    PrintConditionPoints(3, 0);
    spriteId = CreateSprite(&sCursorTemplate, sCursorX[1][1], sCursorY[1], 5);
    gSprites[spriteId].data[0] = 1;
    gSprites[spriteId].data[1] = 1;
    gSprites[spriteId].data[2] = 3;
    gSprites[spriteId].data[3] = 0;
    ShowBg(0);
}

static void PrintContestantNames(u8 selected)
{
    int i;
    for (i = 0; i < CONTESTANT_COUNT; i++)
    {
        FillWindowPixelBuffer(TRAINER_NAME_0_WIN + i, 0x00);
    }
    StringCopy(gDecompressionBuffer, gDebugText_ContestSelectionColor);
    StringAppend(gDecompressionBuffer, gContestMons[selected].trainerName);
    for (i = 0; i < CONTESTANT_COUNT; i++)
    {
        if (selected == i)
        {
            PrintEditorText(TRAINER_NAME_0_WIN + i, gDecompressionBuffer);
        }
        else
        {
            PrintEditorText(TRAINER_NAME_0_WIN + i, gContestMons[i].trainerName);
        }
    }
}

static void PrintCool(u8 contestant)
{
    ConvertIntToDecimalStringN(gDecompressionBuffer, gContestMons[contestant].cool, STR_CONV_MODE_RIGHT_ALIGN, 3);
    PrintEditorText(COOL_VALUE_WIN, gDecompressionBuffer);
}

static void PrintCute(u8 contestant)
{
    ConvertIntToDecimalStringN(gDecompressionBuffer, gContestMons[contestant].cute, STR_CONV_MODE_RIGHT_ALIGN, 3);
    PrintEditorText(CUTE_NUM_WIN, gDecompressionBuffer);
}

static void PrintBeauty(u8 contestant)
{
    ConvertIntToDecimalStringN(gDecompressionBuffer, gContestMons[contestant].beauty, STR_CONV_MODE_RIGHT_ALIGN, 3);
    PrintEditorText(BEAUTY_VALUE_WIN, gDecompressionBuffer);
}

static void PrintSmart(u8 contestant)
{
    ConvertIntToDecimalStringN(gDecompressionBuffer, gContestMons[contestant].smart, STR_CONV_MODE_RIGHT_ALIGN, 3);
    PrintEditorText(SMART_VALUE_WIN, gDecompressionBuffer);
}

static void PrintTough(u8 contestant)
{
    ConvertIntToDecimalStringN(gDecompressionBuffer, gContestMons[contestant].tough, STR_CONV_MODE_RIGHT_ALIGN, 3);
    PrintEditorText(TOUGH_VALUE_WIN, gDecompressionBuffer);
}

static void PrintSheen(u8 contestant)
{
    ConvertIntToDecimalStringN(gDecompressionBuffer, gContestMons[contestant].sheen, STR_CONV_MODE_RIGHT_ALIGN, 3);
    PrintEditorText(SHEEN_VALUE_WIN, gDecompressionBuffer);
}

static void PrintMove(u8 contestant, u8 slot)
{
    FillWindowPixelBuffer(MOVE_NAME_0_WIN + slot, 0x00);
    PrintEditorText(MOVE_NAME_0_WIN + slot, gMoveNames[gContestMons[contestant].moves[slot]]);
    ConvertIntToDecimalStringN(gStringVar1, gContestMons[contestant].moves[slot], STR_CONV_MODE_LEADING_ZEROS, 3);
    PrintEditorText(MOVE_ID_0_WIN + slot, gStringVar1);
}

static void PrintCategory(u8 category)
{
    PrintEditorText(CATEGORY_WIN, sCategoryNames[category]);
}

static void PrintRank(u8 rank)
{
    PrintEditorText(RANK_WIN, sRankNames[rank]);
}

static void PrintConditionPoints(u8 contestant, u8 category)
{
    u16 bp;
    bp = CalculateContestantRound1Points(contestant, category);
    ConvertIntToDecimalStringN(gDecompressionBuffer, bp, STR_CONV_MODE_RIGHT_ALIGN, 3);
    PrintEditorText(BP_NUM_WIN, gDecompressionBuffer);
}

static void PrintContestantFields(u8 contestant)
{
    u8 i;
    PrintCool(contestant);
    PrintCute(contestant);
    PrintBeauty(contestant);
    PrintSmart(contestant);
    PrintTough(contestant);
    PrintSheen(contestant);
    for (i = 0; i < 4; i++)
        PrintMove(contestant, i);
}

static void ApplyLeadMonEdits(void)
{
    SetMonData(&gPlayerParty[0], MON_DATA_COOL, &gContestMons[gContestPlayerMonIndex].cool);
    SetMonData(&gPlayerParty[0], MON_DATA_CUTE, &gContestMons[gContestPlayerMonIndex].cute);
    SetMonData(&gPlayerParty[0], MON_DATA_BEAUTY, &gContestMons[gContestPlayerMonIndex].beauty);
    SetMonData(&gPlayerParty[0], MON_DATA_SMART, &gContestMons[gContestPlayerMonIndex].smart);
    SetMonData(&gPlayerParty[0], MON_DATA_TOUGH, &gContestMons[gContestPlayerMonIndex].tough);
    SetMonData(&gPlayerParty[0], MON_DATA_SHEEN, &gContestMons[gContestPlayerMonIndex].sheen);
    SetMonData(&gPlayerParty[0], MON_DATA_MOVE1, (u8 *)&gContestMons[gContestPlayerMonIndex].moves[0]);
    SetMonData(&gPlayerParty[0], MON_DATA_MOVE2, (u8 *)&gContestMons[gContestPlayerMonIndex].moves[1]);
    SetMonData(&gPlayerParty[0], MON_DATA_MOVE3, (u8 *)&gContestMons[gContestPlayerMonIndex].moves[2]);
    SetMonData(&gPlayerParty[0], MON_DATA_MOVE4, (u8 *)&gContestMons[gContestPlayerMonIndex].moves[3]);
}

static void SpriteCB_ContestCursor(struct Sprite *cursor)
{
    switch (gMain.newAndRepeatedKeys)
    {
    case DPAD_LEFT:
    case DPAD_RIGHT:
        cursor->data[0] ^= 1;
        break;
    case DPAD_UP:
        if (cursor->data[1] == 0)
            cursor->data[1] = NUM_CURSOR_ROWS - 1;
        else
            cursor->data[1]--;
        break;
    case DPAD_DOWN:
        if (cursor->data[1] == NUM_CURSOR_ROWS - 1)
            cursor->data[1] = 0;
        else
            cursor->data[1]++;
        break;
    case A_BUTTON:
        sContestFieldActions[cursor->data[1]][cursor->data[0]](cursor, 1);
        PrintConditionPoints(cursor->data[2], cursor->data[3]);
        break;
    case B_BUTTON:
        sContestFieldActions[cursor->data[1]][cursor->data[0]](cursor, -1);
        PrintConditionPoints(cursor->data[2], cursor->data[3]);
        break;
    case R_BUTTON:
        sContestFieldActions[cursor->data[1]][cursor->data[0]](cursor, 10);
        PrintConditionPoints(cursor->data[2], cursor->data[3]);
        break;
    case L_BUTTON:
        sContestFieldActions[cursor->data[1]][cursor->data[0]](cursor, -10);
        PrintConditionPoints(cursor->data[2], cursor->data[3]);
        break;
    case START_BUTTON:
        StartEditedContest(cursor, 1);
        break;
    }
    cursor->x = sCursorX[cursor->data[1]][cursor->data[0]];
    cursor->y = sCursorY[cursor->data[1]];
}

static void SelectContestant(struct Sprite *cursor, s8 data, u8 contestant)
{
    if (data != 1)
        return;
    cursor->data[2] = contestant;
    PrintContestantNames(cursor->data[2]);
    PrintContestantFields(cursor->data[2]);
}

static void SelectContestant1(struct Sprite *cursor, s8 data)
{
    SelectContestant(cursor, data, 0);
}

static void SelectContestant2(struct Sprite *cursor, s8 data)
{
    SelectContestant(cursor, data, 1);
}

static void SelectContestant3(struct Sprite *cursor, s8 data)
{
    SelectContestant(cursor, data, 2);
}

static void SelectContestant4(struct Sprite *cursor, s8 data)
{
    SelectContestant(cursor, data, 3);
}

static u8 AdjustCondition(u8 contestant, u8 value, s8 data)
{
    s16 result;
    result = value + data;
    if (result > 255)
        result = 255;
    else if (result < 0)
        result = 0;
    return (u8)result;
}

static void AdjustCool(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].cool = AdjustCondition(cursor->data[2], gContestMons[cursor->data[2]].cool, data);
    PrintCool(cursor->data[2]);
}

static void AdjustCute(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].cute = AdjustCondition(cursor->data[2], gContestMons[cursor->data[2]].cute, data);
    PrintCute(cursor->data[2]);
}

static void AdjustBeauty(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].beauty = AdjustCondition(cursor->data[2], gContestMons[cursor->data[2]].beauty, data);
    PrintBeauty(cursor->data[2]);
}

static void AdjustSmart(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].smart = AdjustCondition(cursor->data[2], gContestMons[cursor->data[2]].smart, data);
    PrintSmart(cursor->data[2]);
}

static void AdjustTough(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].tough = AdjustCondition(cursor->data[2], gContestMons[cursor->data[2]].tough, data);
    PrintTough(cursor->data[2]);
}

static void AdjustSheen(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].sheen = AdjustCondition(cursor->data[2], gContestMons[cursor->data[2]].sheen, data);
    PrintSheen(cursor->data[2]);
}

static u16 AdjustMove(u8 contestant, u16 move, s8 data)
{
    s16 result;
    result = move + data;
    if (result > (MOVES_COUNT - 1))
        result = 1;
    else if (result < 0)
        result = (MOVES_COUNT - 1);
    return result;
}

static void AdjustMove1(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].moves[0] = AdjustMove(cursor->data[2], gContestMons[cursor->data[2]].moves[0], data);
    PrintMove(cursor->data[2], 0);
}

static void AdjustMove2(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].moves[1] = AdjustMove(cursor->data[2], gContestMons[cursor->data[2]].moves[1], data);
    PrintMove(cursor->data[2], 1);
}

static void AdjustMove3(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].moves[2] = AdjustMove(cursor->data[2], gContestMons[cursor->data[2]].moves[2], data);
    PrintMove(cursor->data[2], 2);
}

static void AdjustMove4(struct Sprite *cursor, s8 data)
{
    gContestMons[cursor->data[2]].moves[3] = AdjustMove(cursor->data[2], gContestMons[cursor->data[2]].moves[3], data);
    PrintMove(cursor->data[2], 3);
}

static void AdjustCategory(struct Sprite *cursor, s8 data)
{
    s8 contype;
    if (data > 0)
        data = 1;
    else
        data = -1;
    contype = cursor->data[3] + data;
    if (contype < 0)
        contype = 0;
    else if (contype > 4)
        contype = 4;
    PrintCategory(contype);
    cursor->data[3] = contype;
    gSpecialVar_ContestCategory = contype;
    SetContestants(gSpecialVar_ContestCategory, gSpecialVar_ContestRank);
    PrintContestantNames(cursor->data[2]);
    PrintContestantFields(cursor->data[2]);
}

static void AdjustRank(struct Sprite *cursor, s8 data)
{
    if (data > 0)
        gSpecialVar_ContestRank++;
    else if (gSpecialVar_ContestRank != 0)
        gSpecialVar_ContestRank--;
    if (gSpecialVar_ContestRank > 3)
        gSpecialVar_ContestRank = 3;
    PrintRank(gSpecialVar_ContestRank);
    SetContestants(gSpecialVar_ContestCategory, gSpecialVar_ContestRank);
    PrintContestantNames(cursor->data[2]);
    PrintContestantFields(cursor->data[2]);
}

static void CB2_WaitForContestFade(void)
{
    u8 *num;
    UpdatePaletteFade();
    if (gPaletteFade.active == FALSE)
    {
        ApplyLeadMonEdits();
        num = (u8 *)gDecompressionBuffer;
        if ((gLinkContestFlags & LINK_CONTEST_FLAG_IS_LINK) == 0)
            CalculateRound1Points(num[0]);
        SetMainCallback2(CB2_StartContest);
    }
}

static void StartEditedContest(struct Sprite *cursor, s8 data)
{
    u8 *num;
    if (data == 1)
    {
        num = (u8 *)gDecompressionBuffer;
        num[0] = cursor->data[3];
        FreeAllWindowBuffers();
        SetMainCallback2(CB2_WaitForContestFade);
        BeginNormalPaletteFade(0xffffffff, 0, 0, 16, 0);
    }
}

static void CloseContestEditor(struct Sprite *cursor, s8 data)
{
    int i;
    if (data == 1)
    {
        ApplyLeadMonEdits();
        for (i = 0; i < CONTESTANT_COUNT; i++)
            gContestMonRound1Points[i] = CalculateContestantRound1Points(i, gSpecialVar_ContestCategory);
        FreeAllWindowBuffers();
        SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);
    }
}

void DebugSetHighScoreContest(void)
{
    int i;

    gDebugSkipContestJudging = 1;
    gContestPlayerMonIndex = CONTESTANT_COUNT - 1;
    CreateContestMonFromParty(0);
    for (i = CONTESTANT_COUNT - 1; i > -1; i--)
        gContestFinalStandings[i] = 3 - i;
    for (i = 0; i < CONTESTANT_COUNT - 1; i++)
    {
        gContestMonRound1Points[i] = 0;
        gContestMonAppealPointTotals[i] = 0;
        gContestMonTotalPoints[i] = 0;
        gContestMons[i] = gContestMons[CONTESTANT_COUNT - 1];
    }
    gContestMonRound1Points[CONTESTANT_COUNT - 1] = 300;
    gContestMonAppealPointTotals[CONTESTANT_COUNT - 1] = 400;
    gContestMonTotalPoints[CONTESTANT_COUNT - 1] = 400;
    SaveContestWinner(CONTEST_SAVE_FOR_ARTIST);
}

static u8 SetHighScores(void)
{
    DebugSetHighScoreContest();
    CloseContestDebugWindow();
    HideStartMenu();
    return TRUE;
}

static u8 ResetScores(void)
{
    int i;

    gDebugSkipContestJudging = 0;
    for (i = 0; i < CONTESTANT_COUNT; i++)
    {
        gContestMonRound1Points[i] = 0;
        gContestMonAppealPointTotals[i] = 0;
        gContestMonTotalPoints[i] = 0;
    }
    CloseContestDebugWindow();
    HideStartMenu();
    return TRUE;
}

static u8 FillMuseum(void)
{
    int i;

    gContestPlayerMonIndex = CONTESTANT_COUNT - 1;
    CreateContestMonFromParty(0);
    for (i = CONTESTANT_COUNT - 1; i > -1; i--)
        gContestFinalStandings[i] = 3 - i;
    for (gSpecialVar_ContestCategory = 0; gSpecialVar_ContestCategory < CONTEST_CATEGORIES_COUNT; gSpecialVar_ContestCategory++)
        SaveContestWinner(CONTEST_SAVE_FOR_MUSEUM);
    FlagSet(FLAG_COOL_PAINTING_MADE);
    FlagSet(FLAG_BEAUTY_PAINTING_MADE);
    FlagSet(FLAG_CUTE_PAINTING_MADE);
    FlagSet(FLAG_SMART_PAINTING_MADE);
    FlagSet(FLAG_TOUGH_PAINTING_MADE);
    CloseContestDebugWindow();
    HideStartMenu();
    return TRUE;
}

static u8 OpenContestTvParameters(void)
{
    OpenContestTvEditor();
    return FALSE;
}

static const u8 *const sTvLabels[] = {
    gDebugText_ContestWinnerPokemon,     gDebugText_ContestRound1Place, gDebugText_ContestRound2Place,    gDebugText_ContestRound2Event, gDebugText_ContestMoveLabel,
    gDebugText_ContestImpressivePokemon, gDebugText_ContestLoserEvent,  gDebugText_ContestEnteredContest, gDebugText_ContestSet,
};

#define DEFAULT_MENU_MAX (7)
#define DEFAULT_MSG_LEN (14 * 2)
#define TV_PARAM_MSG_LEN (3 * 2)
#define DEFAULT_MSG_BASE_BLOCK 2
#define TV_PARAM_BASE_BLOCK (DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * (DEFAULT_MENU_MAX + 2))
#define TV_MOVE_NAME_BASE_BLOCK (TV_PARAM_BASE_BLOCK + TV_PARAM_MSG_LEN * DEFAULT_MENU_MAX)
#define TV_CATEGORY_BASE_BLOCK (TV_MOVE_NAME_BASE_BLOCK + 7 * 2)
enum
{
    TV_PRIMARY_RANK,
    TV_SECONDARY_RANK,
    TV_SECONDARY_EVENT,
    TV_MOST_USED_MOVE,
    TV_IMPRESSION,
    TV_CATEGORY,
};

static const u8 sTvCursorY[] = {
    1 * 16 + 8, 2 * 16 + 8, 3 * 16 + 8, 4 * 16 + 8, 7 * 16 + 8, 8 * 16 + 8, 9 * 16 + 8,
};

static const struct WindowTemplate sContestTvWindows[] = {
    {0, 0, 0, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 0},
    {0, 0, 2, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 1},
    {0, 0, 4, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 2},
    {0, 0, 6, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 3},
    {0, 0, 8, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 4},
    {0, 0, 12, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 5},
    {0, 0, 14, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 6},
    {0, 0, 16, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 7},
    {0, 17, 18, 14, 2, 15, DEFAULT_MSG_BASE_BLOCK + DEFAULT_MSG_LEN * 8},
    {0, 17, 2, 3, 2, 15, TV_PARAM_BASE_BLOCK + TV_PARAM_MSG_LEN * 0},
    {0, 17, 4, 3, 2, 15, TV_PARAM_BASE_BLOCK + TV_PARAM_MSG_LEN * 1},
    {0, 17, 6, 3, 2, 15, TV_PARAM_BASE_BLOCK + TV_PARAM_MSG_LEN * 2},
    {0, 17, 8, 3, 2, 15, TV_PARAM_BASE_BLOCK + TV_PARAM_MSG_LEN * 3},
    {0, 17, 14, 3, 2, 15, TV_PARAM_BASE_BLOCK + TV_PARAM_MSG_LEN * 4},
    {0, 17, 16, 3, 2, 15, TV_PARAM_BASE_BLOCK + TV_PARAM_MSG_LEN * 5},
    {0, 20, 8, 7, 2, 15, TV_MOVE_NAME_BASE_BLOCK},
    {0, 20, 16, 10, 2, 15, TV_CATEGORY_BASE_BLOCK},
    {0xFF, 0, 0, 0, 0, 0, 0},
};

enum
{
    TV_LABEL_0_WIN,
    TV_LABEL_1_WIN,
    TV_LABEL_2_WIN,
    TV_LABEL_3_WIN,
    TV_LABEL_4_WIN,
    TV_LABEL_5_WIN,
    TV_LABEL_6_WIN,
    TV_LABEL_7_WIN,
    TV_LABEL_8_WIN,
    TV_VALUE_0_WIN,
    TV_VALUE_1_WIN,
    TV_VALUE_2_WIN,
    TV_VALUE_3_WIN,
    TV_VALUE_4_WIN,
    TV_VALUE_5_WIN,
    TV_MOVE_NAME_WIN,
    TV_CATEGORY_WIN,
};

static void OpenContestTvEditor(void)
{
    u8 i, spriteId;
    gPaletteFade.bufferTransferDisabled = TRUE;
    SetVBlankCallback(NULL);
    InitContestEditorDisplay();
    ScanlineEffect_Clear();
    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();
    FreeAllSpritePalettes();
    ClearContestEditorVram();
    SetVBlankCallback(VBlankCB_ContestEditor);
    SetMainCallback2(CB2_ContestEditor);
    gPaletteFade.bufferTransferDisabled = 0;
    InitWindows(sContestTvWindows);
    DeactivateAllTextPrinters();
    gContestMonPartyIndex = 0;
    if (gContestMons[0].nickname[0] == 0)
    {
        SetContestants(0, 0);
    }
    CreateContestMonFromParty(gContestMonPartyIndex);
    for (i = 0; i < DEFAULT_MENU_MAX + 2; i++)
    {
        PrintEditorText(TV_LABEL_0_WIN + i, sTvLabels[i]);
    }
    gSpecialVar_ContestCategory = 0;
    gSpecialVar_ContestRank = 0;
    LoadSpriteSheet(&sCursorSheet);
    LoadSpritePalette(&sCursorPalette);
    spriteId = CreateSprite(&sCursorTemplate, 17 * 8 - 4, sTvCursorY[0], 5);
    gSprites[spriteId].callback = SpriteCB_ContestTvCursor;
    gSprites[spriteId].data[0] = 0;
    gSprites[spriteId].data[3 + 3] = 1;
    PrintContestTvFields(&gSprites[spriteId]);
    ShowBg(0);
}

static void SpriteCB_ContestTvCursor(struct Sprite *cursor)
{
    switch (gMain.newAndRepeatedKeys)
    {
    case DPAD_DOWN:
        cursor->data[0]++;
        if (cursor->data[0] >= DEFAULT_MENU_MAX)
        {
            cursor->data[0] = 0;
        }
        break;
    case DPAD_UP:
        cursor->data[0]--;
        if (cursor->data[0] < 0)
        {
            cursor->data[0] = DEFAULT_MENU_MAX - 1;
        }
        break;
    case DPAD_LEFT:
        AdjustContestTvField(cursor, cursor->data[0], -1);
        break;
    case DPAD_RIGHT:
        AdjustContestTvField(cursor, cursor->data[0], 1);
        break;
    case R_BUTTON:
        AdjustContestTvField(cursor, cursor->data[0], 10);
        break;
    case L_BUTTON:
        AdjustContestTvField(cursor, cursor->data[0], -10);
        break;
    case B_BUTTON:
        FreeAllWindowBuffers();
        SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);
        break;
    case A_BUTTON:
        if (cursor->data[0] == DEFAULT_MENU_MAX - 1)
        {
            ContestLiveUpdates_Init(cursor->data[3]);
            ContestLiveUpdates_SetRound2Placing(cursor->data[4]);
            ContestLiveUpdates_SetWinnerAppealFlag(1 << cursor->data[5]);
            ContestLiveUpdates_SetWinnerMoveUsed(cursor->data[6]);
            ContestLiveUpdates_SetLoserData(1 << cursor->data[7], 0);
            DebugAirContestLiveUpdates();
            FreeAllWindowBuffers();
            SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);
        }
        break;
    }
    cursor->y = sTvCursorY[cursor->data[0]];
}

static void AdjustContestTvField(struct Sprite *cursor, u8 pos, s8 addsub)
{
    switch (pos)
    {
    case TV_PRIMARY_RANK:
        if (addsub > 0)
        {
            cursor->data[3]++;
            if (cursor->data[3] > 3)
            {
                cursor->data[3] = 0;
            }
        }
        else
        {
            cursor->data[3]--;
            if (cursor->data[3] < 0)
            {
                cursor->data[3] = 3;
            }
        }
        break;
    case TV_SECONDARY_RANK:
        if (addsub > 0)
        {
            cursor->data[4]++;
            if (cursor->data[4] > 3)
            {
                cursor->data[4] = 0;
            }
        }
        else
        {
            cursor->data[4]--;
            if (cursor->data[4] < 0)
            {
                cursor->data[4] = 3;
            }
        }
        break;
    case TV_SECONDARY_EVENT:
        if (addsub > 0)
        {
            cursor->data[5]++;
            if (cursor->data[5] > 7)
            {
                cursor->data[5] = 0;
            }
        }
        else
        {
            cursor->data[5]--;
            if (cursor->data[5] < 0)
            {
                cursor->data[5] = 7;
            }
        }
        break;
    case TV_MOST_USED_MOVE:
        cursor->data[6] += addsub;
        if (cursor->data[6] > (MOVES_COUNT - 1))
        {
            cursor->data[6] = 1;
        }
        else if (cursor->data[6] < 1)
        {
            cursor->data[6] = (MOVES_COUNT - 1);
        }
        break;
    case TV_IMPRESSION:
        if (addsub > 0)
        {
            cursor->data[7]++;
            if (cursor->data[7] > 7)
            {
                cursor->data[7] = 0;
            }
        }
        else
        {
            cursor->data[7]--;
            if (cursor->data[7] < 0)
            {
                cursor->data[7] = 7;
            }
        }
        break;
    case TV_CATEGORY:
        if (addsub > 0)
        {
            gSpecialVar_ContestCategory++;
            if (gSpecialVar_ContestCategory > 4)
            {
                gSpecialVar_ContestCategory = 0;
            }
        }
        else
        {
            if (gSpecialVar_ContestCategory == 0)
            {
                gSpecialVar_ContestCategory = 4;
            }
            else
            {
                gSpecialVar_ContestCategory--;
            }
        }
    }
    PrintContestTvFields(cursor);
}

static void PrintContestTvFields(struct Sprite *cursor)
{
    u8 buf[10];
    int i;
    for (i = 0; i < DEFAULT_MENU_MAX - 2; i++)
    {
        ConvertIntToDecimalStringN(buf, cursor->data[3 + i], STR_CONV_MODE_RIGHT_ALIGN, 3);
        PrintEditorText(TV_VALUE_0_WIN + i, buf);
    }
    ConvertIntToDecimalStringN(buf, gSpecialVar_ContestCategory, STR_CONV_MODE_RIGHT_ALIGN, 3);
    PrintEditorText(TV_VALUE_0_WIN + i, buf);
    FillWindowPixelBuffer(TV_MOVE_NAME_WIN, 0x00);
    PrintEditorText(TV_MOVE_NAME_WIN, gMoveNames[cursor->data[3 + 3]]);
    PrintEditorText(TV_CATEGORY_WIN, sCategoryNames[gSpecialVar_ContestCategory]);
}

void DebugResourceOverflow(const u8 *message)
{
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_BG_ALL_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    EnableInterrupts(INTR_FLAG_VBLANK);
    ResetTasks();
    ResetSpriteData();
    SetMainCallback2(CB2_DebugResourceOverflow);
    DmaClearLarge32(3, (void *)VRAM, VRAM_SIZE, 0x1000);
}

static void CB2_DebugResourceOverflow(void)
{
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
}

#endif // DEBUG
