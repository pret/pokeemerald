#ifdef DEBUG
#include "global.h"
#include "battle_pyramid.h"
#include "battle_tower.h"
#include "data.h"
#include "debug_menu.h"
#include "debug_message.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "field_message_box.h"
#include "gpu_regs.h"
#include "malloc.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "recorded_battle.h"
#include "script.h"
#include "sound.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trainer_hill.h"
#include "window.h"
#include "constants/battle_frontier.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/frontier_util.h"
#include "constants/songs.h"
#include "constants/trainers.h"
static const u8 sFrontierBrainStreakAppearances[][4] = {
    {35, 70, 35, 1},
    {4, 9, 5, 0},
    {21, 42, 21, 1},
    {28, 56, 28, 1},
    {21, 42, 21, 1},
    {28, 140, 56, 1},
    {21, 70, 35, 0},
};
static void Task_FrontierMainMenu(u8 taskId);
static void MasterDebugInit(u8 taskId);
static void FrontierDebugInit(u8 taskId);
static void PyramidDebugInit(u8 taskId);
static void StockDebugInit(u8 taskId);
static void FightRecDebugInit(u8 taskId);
static void OthersDebugInit(u8 taskId);
static void MasterDebugMain(u8 taskId);
static void FrontierDebugMain(u8 taskId);
static void PyramidDebugMain(u8 taskId);
static void StockDebugMain(u8 taskId);
static void FightRecDebugMain(u8 taskId);
static void OthersDebugMain(u8 taskId);
static void CloseFrontierDebugWindow(void);
static void EndFrontierDebugTask(u8 taskId);
static void SetUpBrains(u8 taskId);
static void SetSymbols(u8 taskId);
static void SetPyramidView(u8 taskId);
static void GoToPyramidSummit(u8 taskId);
static void ShowPyramidFloor(u8 taskId);
static void SetPyramidPickup(u8 taskId);
static void SetFrontierLv1(u8 taskId);
static void ChangeFacilityRound(u8 taskId);
static void CreateRoundTask(void);
static void PrintRound(u8 place, u8 level, u8 counter);
static void Task_RoundInit(u8 taskId);
static void Task_RoundPlace(u8 taskId);
static void Task_RoundLevel(u8 taskId);
static void Task_RoundCounter(u8 taskId);
static void Task_RoundValue(u8 taskId);
static void Task_RoundEnd(u8 taskId);
static u16 *GetRecordPtr(u8 place, u8 level, u8 mode, u16 *max);
static void SetStreakFlag(u8 place, u8 level, u8 mode);
static void StockView(u8 taskId);
static void Task_StockView(u8 taskId);
static void PrintStock(u8 stockId);
static void PlayRecordedDebugBattle(u8 taskId);
static void LoadRecordedBattleToRam(u8 taskId);
static void SaveRecordedBattleFromRam(u8 taskId);
static void SetRndView(u8 taskId);
static void RecordDebugBattle(u8 taskId);
static void SetKeyDebug(u8 taskId);
static void SetMovePoints(u8 taskId);
static void TrainerHillDebug(u8 taskId);
static void Task_TrainerHillDebug(u8 taskId);
static const struct MenuAction sFrontierMainMenu[] =
{
    {gDebugText_FrontierMaster, {.void_u8 = MasterDebugInit}},
    {gDebugText_FrontierMain, {.void_u8 = FrontierDebugInit}},
    {gDebugText_FrontierPyramid, {.void_u8 = PyramidDebugInit}},
    {gDebugText_FrontierStock, {.void_u8 = StockDebugInit}},
    {gDebugText_FrontierRecords, {.void_u8 = FightRecDebugInit}},
    {gDebugText_FrontierOthers, {.void_u8 = OthersDebugInit}},
};
static const struct MenuAction sMasterMenu[] =
{
    {gDebugText_FrontierMasterBlank1, {.void_u8 = SetUpBrains}},
    {gDebugText_FrontierMasterBlank2, {.void_u8 = SetUpBrains}},
    {gDebugText_FrontierSymbolOff, {.void_u8 = SetSymbols}},
    {gDebugText_FrontierSilverSymbolOn, {.void_u8 = SetSymbols}},
    {gDebugText_FrontierGoldSymbolOn, {.void_u8 = SetSymbols}},
};
static const struct MenuAction sFrontierMenu[] =
{
    {gDebugText_FrontierLv1On, {.void_u8 = SetFrontierLv1}},
    {gDebugText_FrontierLv1Off, {.void_u8 = SetFrontierLv1}},
    {gDebugText_FrontierChangeRound, {.void_u8 = ChangeFacilityRound}},
};
static const struct MenuAction sPyramidMenu[] =
{
    {gDebugText_FrontierDefaultView, {.void_u8 = SetPyramidView}},
    {gDebugText_FrontierClearView, {.void_u8 = SetPyramidView}},
    {gDebugText_FrontierPyramidSummit, {.void_u8 = GoToPyramidSummit}},
    {gDebugText_FrontierPyramidFloor, {.void_u8 = ShowPyramidFloor}},
    {gDebugText_FrontierPickupOn, {.void_u8 = SetPyramidPickup}},
    {gDebugText_FrontierPickupOff, {.void_u8 = SetPyramidPickup}},
};
static const struct MenuAction sStockMenu[] =
{
    {gDebugText_FrontierCheckStock, {.void_u8 = StockView}},
};
static const struct MenuAction sFightRecMenu[] =
{
    {gDebugText_FrontierRecordsBlank1, {.void_u8 = PlayRecordedDebugBattle}},
    {gDebugText_FrontierPlayDebugBattle, {.void_u8 = LoadRecordedBattleToRam}},
    {gDebugText_FrontierRecordsBlank2, {.void_u8 = SaveRecordedBattleFromRam}},
    {gDebugText_FrontierRecordsBlank3, {.void_u8 = SetRndView}},
    {gDebugText_FrontierRecordsBlank4, {.void_u8 = SetRndView}},
    {gDebugText_FrontierRecordDebugBattle, {.void_u8 = RecordDebugBattle}},
};
static const struct MenuAction sOthersMenu[] =
{
    {gDebugText_FrontierKeyDebugOn, {.void_u8 = SetKeyDebug}},
    {gDebugText_FrontierKeyDebugOff, {.void_u8 = SetKeyDebug}},
    {gDebugText_FrontierOthersBlank1, {.void_u8 = SetMovePoints}},
    {gDebugText_FrontierOthersBlank2, {.void_u8 = SetMovePoints}},
    {gDebugText_FrontierTrainerHill, {.void_u8 = TrainerHillDebug}},
};
#define MENU_MAX ARRAY_COUNT(sFrontierMainMenu)
#define MASTER_MENU_MAX ARRAY_COUNT(sMasterMenu)
#define FRONTIER_MENU_MAX ARRAY_COUNT(sFrontierMenu)
#define PYRAMID_MENU_MAX ARRAY_COUNT(sPyramidMenu)
#define STOCK_MENU_MAX ARRAY_COUNT(sStockMenu)
#define REC_MENU_MAX ARRAY_COUNT(sFightRecMenu)
#define OTHERS_MENU_MAX ARRAY_COUNT(sOthersMenu)
#define WIN_CHR (8)
#define WIN_PAL (15)
#define WIN_X (0 + 1)
#define WIN_Y (0 + 1)
#define WIN_SX (19)
#define WIN_SY (18)
#define WIN_CHR_SIZE (WIN_SX * WIN_SY)
#define ST_WIN_X (0 + 1)
#define ST_WIN_Y (0 + 1)
#define ST_WIN_SX (28)
#define ST_WIN_SY (18)
static const struct WindowTemplate sMenuWindowTemplate =
{
    0,
    WIN_X, WIN_Y,
    WIN_SX, WIN_SY,
    WIN_PAL,
    WIN_CHR,
};
static const struct WindowTemplate sStockWindowTemplate =
{
    0,
    ST_WIN_X, ST_WIN_Y,
    ST_WIN_SX, ST_WIN_SY,
    WIN_PAL,
    WIN_CHR,
};
static EWRAM_DATA u8 sMenuPos = 0;
static u8 sWindowId;
u8 InitDebugFrontierMenu(void)
{
    CreateTask(Task_FrontierMainMenu, 8);
    sWindowId = (u8)AddWindow(&sMenuWindowTemplate);
    SetStandardWindowBorderStyle(sWindowId, FALSE);
    PrintMenuTable(sWindowId, MENU_MAX, sFrontierMainMenu);
    InitMenuInUpperLeftCornerNormal(sWindowId, MENU_MAX, 0);
    PutWindowTilemap(sWindowId);
    CopyWindowToVram(sWindowId, COPYWIN_FULL);
    return 1;
}
static void Task_FrontierMainMenu(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    sMenuPos = Menu_GetCursorPos();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        CloseFrontierDebugWindow();
        EndFrontierDebugTask(taskId);
        return;
    default:
        break;
    }
    gTasks[taskId].func = sFrontierMainMenu[num].func.void_u8;
    return;
}
static void MasterDebugInit(u8 taskId)
{
    FillWindowPixelRect(sWindowId, PIXEL_FILL(1), 0, 0, 8 * WIN_SX, 8 * WIN_SY);
    PrintMenuTable(sWindowId, MASTER_MENU_MAX, sMasterMenu);
    InitMenuInUpperLeftCornerNormal(sWindowId, MASTER_MENU_MAX, 0);
    gTasks[taskId].func = MasterDebugMain;
}
static void FrontierDebugInit(u8 taskId)
{
    FillWindowPixelRect(sWindowId, PIXEL_FILL(1), 0, 0, 8 * WIN_SX, 8 * WIN_SY);
    PrintMenuTable(sWindowId, FRONTIER_MENU_MAX, sFrontierMenu);
    InitMenuInUpperLeftCornerNormal(sWindowId, FRONTIER_MENU_MAX, 0);
    gTasks[taskId].func = FrontierDebugMain;
}
static void PyramidDebugInit(u8 taskId)
{
    FillWindowPixelRect(sWindowId, PIXEL_FILL(1), 0, 0, 8 * WIN_SX, 8 * WIN_SY);
    PrintMenuTable(sWindowId, PYRAMID_MENU_MAX, sPyramidMenu);
    InitMenuInUpperLeftCornerNormal(sWindowId, PYRAMID_MENU_MAX, 0);
    gTasks[taskId].func = PyramidDebugMain;
}
static void StockDebugInit(u8 taskId)
{
    FillWindowPixelRect(sWindowId, PIXEL_FILL(1), 0, 0, 8 * WIN_SX, 8 * WIN_SY);
    PrintMenuTable(sWindowId, STOCK_MENU_MAX, sStockMenu);
    InitMenuInUpperLeftCornerNormal(sWindowId, STOCK_MENU_MAX, 0);
    gTasks[taskId].func = StockDebugMain;
}
static void FightRecDebugInit(u8 taskId)
{
    FillWindowPixelRect(sWindowId, PIXEL_FILL(1), 0, 0, 8 * WIN_SX, 8 * WIN_SY);
    PrintMenuTable(sWindowId, REC_MENU_MAX, sFightRecMenu);
    InitMenuInUpperLeftCornerNormal(sWindowId, REC_MENU_MAX, 0);
    gTasks[taskId].func = FightRecDebugMain;
}
static void OthersDebugInit(u8 taskId)
{
    FillWindowPixelRect(sWindowId, PIXEL_FILL(1), 0, 0, 8 * WIN_SX, 8 * WIN_SY);
    PrintMenuTable(sWindowId, OTHERS_MENU_MAX, sOthersMenu);
    InitMenuInUpperLeftCornerNormal(sWindowId, OTHERS_MENU_MAX, 0);
    gTasks[taskId].func = OthersDebugMain;
}
static void FrontierMainMenuInit(u8 taskId)
{
    FillWindowPixelRect(sWindowId, PIXEL_FILL(1), 0, 0, 8 * WIN_SX, 8 * WIN_SY);
    PrintMenuTable(sWindowId, MENU_MAX, sFrontierMainMenu);
    InitMenuInUpperLeftCornerNormal(sWindowId, MENU_MAX, 0);
    gTasks[taskId].func = Task_FrontierMainMenu;
}
static void MasterDebugMain(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    sMenuPos = Menu_GetCursorPos();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        FrontierMainMenuInit(taskId);
        return;
    default:
        break;
    }
    gTasks[taskId].func = sMasterMenu[num].func.void_u8;
    return;
}
static void FrontierDebugMain(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    sMenuPos = Menu_GetCursorPos();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        FrontierMainMenuInit(taskId);
        return;
    default:
        break;
    }
    gTasks[taskId].func = sFrontierMenu[num].func.void_u8;
    return;
}
static void PyramidDebugMain(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    sMenuPos = Menu_GetCursorPos();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        FrontierMainMenuInit(taskId);
        return;
    default:
        break;
    }
    gTasks[taskId].func = sPyramidMenu[num].func.void_u8;
    return;
}
static void StockDebugMain(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    sMenuPos = Menu_GetCursorPos();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        FrontierMainMenuInit(taskId);
        return;
    default:
        break;
    }
    gTasks[taskId].func = sStockMenu[num].func.void_u8;
    return;
}
static void FightRecDebugMain(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    sMenuPos = Menu_GetCursorPos();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        FrontierMainMenuInit(taskId);
        return;
    default:
        break;
    }
    gTasks[taskId].func = sFightRecMenu[num].func.void_u8;
    return;
}
static void OthersDebugMain(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    sMenuPos = Menu_GetCursorPos();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        FrontierMainMenuInit(taskId);
        return;
    default:
        break;
    }
    gTasks[taskId].func = sOthersMenu[num].func.void_u8;
    return;
}
static void SetUpBrains(u8 taskId)
{
    switch (sMenuPos)
    {
    case 0:
        gSaveBlock2Ptr->frontier.towerWinStreaks[0][0] = sFrontierBrainStreakAppearances[0][0] - 2;
        gSaveBlock2Ptr->frontier.towerWinStreaks[0][1] = sFrontierBrainStreakAppearances[0][0] - 2;

        gSaveBlock2Ptr->frontier.domeWinStreaks[0][0] = sFrontierBrainStreakAppearances[1][0];
        gSaveBlock2Ptr->frontier.domeWinStreaks[0][1] = sFrontierBrainStreakAppearances[1][0];

        gSaveBlock2Ptr->frontier.palaceWinStreaks[0][0] = sFrontierBrainStreakAppearances[2][0] - 2;
        gSaveBlock2Ptr->frontier.palaceWinStreaks[0][1] = sFrontierBrainStreakAppearances[2][0] - 2;

        gSaveBlock2Ptr->frontier.arenaWinStreaks[0] = sFrontierBrainStreakAppearances[3][0] - 2;
        gSaveBlock2Ptr->frontier.arenaWinStreaks[1] = sFrontierBrainStreakAppearances[3][0] - 2;

        gSaveBlock2Ptr->frontier.factoryWinStreaks[0][0] = sFrontierBrainStreakAppearances[4][0] - 2;
        gSaveBlock2Ptr->frontier.factoryWinStreaks[0][1] = sFrontierBrainStreakAppearances[4][0] - 2;

        gSaveBlock2Ptr->frontier.pikeWinStreaks[0] = sFrontierBrainStreakAppearances[5][0] - 2;
        gSaveBlock2Ptr->frontier.pikeWinStreaks[1] = sFrontierBrainStreakAppearances[5][0] - 2;

        gSaveBlock2Ptr->frontier.pyramidWinStreaks[0] = sFrontierBrainStreakAppearances[6][0] - 7;
        gSaveBlock2Ptr->frontier.pyramidWinStreaks[1] = sFrontierBrainStreakAppearances[6][0] - 7;
        sMenuPos = 2;
        break;
    case 1:
        gSaveBlock2Ptr->frontier.towerWinStreaks[0][0] = sFrontierBrainStreakAppearances[0][1] - 2;
        gSaveBlock2Ptr->frontier.towerWinStreaks[0][1] = sFrontierBrainStreakAppearances[0][1] - 2;

        gSaveBlock2Ptr->frontier.domeWinStreaks[0][0] = sFrontierBrainStreakAppearances[1][1];
        gSaveBlock2Ptr->frontier.domeWinStreaks[0][1] = sFrontierBrainStreakAppearances[1][1];

        gSaveBlock2Ptr->frontier.palaceWinStreaks[0][0] = sFrontierBrainStreakAppearances[2][1] - 2;
        gSaveBlock2Ptr->frontier.palaceWinStreaks[0][1] = sFrontierBrainStreakAppearances[2][1] - 2;

        gSaveBlock2Ptr->frontier.arenaWinStreaks[0] = sFrontierBrainStreakAppearances[3][1] - 2;
        gSaveBlock2Ptr->frontier.arenaWinStreaks[1] = sFrontierBrainStreakAppearances[3][1] - 2;

        gSaveBlock2Ptr->frontier.factoryWinStreaks[0][0] = sFrontierBrainStreakAppearances[4][1] - 2;
        gSaveBlock2Ptr->frontier.factoryWinStreaks[0][1] = sFrontierBrainStreakAppearances[4][1] - 2;

        gSaveBlock2Ptr->frontier.pikeWinStreaks[0] = sFrontierBrainStreakAppearances[5][1] - 2;
        gSaveBlock2Ptr->frontier.pikeWinStreaks[1] = sFrontierBrainStreakAppearances[5][1] - 2;

        gSaveBlock2Ptr->frontier.pyramidWinStreaks[0] = sFrontierBrainStreakAppearances[6][1] - 7;
        gSaveBlock2Ptr->frontier.pyramidWinStreaks[1] = sFrontierBrainStreakAppearances[6][1] - 7;
        sMenuPos = 3;
        break;
    }
    gSaveBlock2Ptr->frontier.winStreakActiveFlags = 0x03ffffff;
    SetSymbols(taskId);
}
static void SetSymbols(u8 taskId)
{
    int i;

    switch (sMenuPos)
    {
    case 2:
        for (i = 0; i < 7 * 2; i++)
        {
            FlagClear(FLAG_SYS_TOWER_SILVER + i);
        }
        break;
    case 3:
        for (i = 0; i < 7 * 2; i++)
        {
            FlagClear(FLAG_SYS_TOWER_SILVER + i);
        }
        for (i = 0; i < 7 * 2; i += 2)
        {
            FlagSet(FLAG_SYS_TOWER_SILVER + i);
        }
        break;
    case 4:
        for (i = 0; i < 7 * 2; i++)
        {
            FlagSet(FLAG_SYS_TOWER_SILVER + i);
        }
        break;
    }
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void SetPyramidView(u8 taskId)
{
    switch (sMenuPos)
    {
    case 0:
        SetGpuReg(REG_OFFSET_WINOUT, 0x001f);
        break;
    case 1:
        SetGpuReg(REG_OFFSET_WINOUT, 0x0001);
        break;
    }
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void GoToPyramidSummit(u8 taskId)
{
    int level;

    level = gSaveBlock2Ptr->frontier.lvlMode;
    gSaveBlock2Ptr->frontier.pyramidWinStreaks[level] += (6 - gSaveBlock2Ptr->frontier.curChallengeBattleNum);
    gSaveBlock2Ptr->frontier.curChallengeBattleNum += (6 - gSaveBlock2Ptr->frontier.curChallengeBattleNum);
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
enum
{
    PYRAMID_LEVEL_X,
    PYRAMID_LEVEL_Y = 0,
    PYRAMID_DIFFICULTY_X = 0,
    PYRAMID_DIFFICULTY_Y = 16 * 2,
    PYRAMID_LAYOUT_LABEL_X = 0,
    PYRAMID_LAYOUT_LABEL_Y = 16 * 4,
    PYRAMID_LAYOUT_X = 0,
    PYRAMID_LAYOUT_Y = 16 * 5,
    PYRAMID_TRAINER_X = 12 * 8,
    PYRAMID_TRAINER_Y = 16 * 0,
};
extern u8 DebugGetPyramidFloorTemplateId(void);
extern void DebugGetPyramidFloorLayoutOffsets(u8 *layouts);
static void ShowPyramidFloor(u8 taskId)
{
    int i;
    struct ObjectEventTemplate *objects = gSaveBlock1Ptr->objectEventTemplates;
    u8 *layouts;

    switch (gTasks[taskId].data[0])
    {
    case 0:
        FillWindowPixelBuffer(sWindowId, PIXEL_FILL(1));
        i = gSaveBlock2Ptr->frontier.lvlMode;
        ConvertIntToDecimalStringN(gStringVar1, ((gSaveBlock2Ptr->frontier.pyramidWinStreaks[i] / 7) % 20) + 1, STR_CONV_MODE_RIGHT_ALIGN, 2);
        StringExpandPlaceholders(gStringVar4, gDebugText_FrontierPyramidLevel);
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gStringVar4, PYRAMID_LEVEL_X, PYRAMID_LEVEL_Y, 0, NULL);
        ConvertIntToDecimalStringN(gStringVar1, DebugGetPyramidFloorTemplateId() + 1, STR_CONV_MODE_RIGHT_ALIGN, 2);
        StringExpandPlaceholders(gStringVar4, gDebugText_FrontierPyramidDifficulty);
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gStringVar4, PYRAMID_DIFFICULTY_X, PYRAMID_DIFFICULTY_Y, 0, NULL);
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gDebugText_FrontierPyramidMapOrder, PYRAMID_LAYOUT_LABEL_X, PYRAMID_LAYOUT_LABEL_Y, 0, NULL);
        layouts = (u8 *)AllocZeroed(16);
        DebugGetPyramidFloorLayoutOffsets(layouts);
        gStringVar4[0] = EOS;
        for (i = 0; i < 16; i++)
        {
            ConvertIntToDecimalStringN(gStringVar1, layouts[i], STR_CONV_MODE_RIGHT_ALIGN, 2);
            StringAppend(gStringVar1, gDebugText_FrontierSpace);
            StringAppend(gStringVar4, gStringVar1);
            if (i % 4 == 3)
            {
                StringAppend(gStringVar4, gDebugText_FrontierNewline);
            }
        }
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gStringVar4, PYRAMID_LAYOUT_X, PYRAMID_LAYOUT_Y, 0, NULL);
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gDebugText_FrontierPyramidTrainer, PYRAMID_TRAINER_X, PYRAMID_TRAINER_Y, 0, NULL);
        for (i = 0; i < 8; i++)
        {
            if (objects[i].graphicsId == OBJ_EVENT_GFX_ITEM_BALL)
            {
                break;
            }
            ConvertIntToDecimalStringN(gStringVar1, objects[i].localId, STR_CONV_MODE_RIGHT_ALIGN, 1);
            StringAppend(gStringVar1, gDebugText_FrontierSpace);
            StringCopy(gStringVar4, gStringVar1);
            ConvertIntToDecimalStringN(gStringVar1, objects[i].x, STR_CONV_MODE_RIGHT_ALIGN, 2);
            StringAppend(gStringVar1, gDebugText_FrontierSpace);
            StringAppend(gStringVar4, gStringVar1);
            ConvertIntToDecimalStringN(gStringVar1, objects[i].y, STR_CONV_MODE_RIGHT_ALIGN, 2);
            StringAppend(gStringVar1, gDebugText_FrontierSpace);
            StringAppend(gStringVar4, gStringVar1);
            AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gStringVar4, PYRAMID_TRAINER_X, PYRAMID_TRAINER_Y + ((i + 1) * 16), 0, NULL);
        }
        Free(layouts);
        gTasks[taskId].data[0]++;
        break;
    case 1:
        if (gMain.newKeys & (A_BUTTON | B_BUTTON))
        {
            CloseFrontierDebugWindow();
            EndFrontierDebugTask(taskId);
        }
        break;
    }
}
static void SetPyramidPickup(u8 taskId)
{
    switch (sMenuPos)
    {
    case 4:
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_PICKUP_ALL;
        break;
    case 5:
        gDebugBattleFlags &= (DEBUG_BATTLE_FLAG_PICKUP_ALL ^ 0xffffffff);
        break;
    }
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void SetFrontierLv1(u8 taskId)
{
    switch (sMenuPos)
    {
    case 0:
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_FRONTIER_LV1;
        break;
    case 1:
        gDebugBattleFlags &= (DEBUG_BATTLE_FLAG_FRONTIER_LV1 ^ 0xffffffff);
        break;
    }
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static int ChangeCounter(s16 *val, s32 min, s32 max, u16 key)
{
    if (max == 0)
    {
        return TRUE;
    }
    if (key & DPAD_DOWN)
    {
        (*val)--;
        if (*val < min) *val = max;
    }
    else if (key & DPAD_UP)
    {
        (*val)++;
        if (*val > max) *val = min;
    }
    else if (key & DPAD_LEFT)
    {
        *val -= 10;
        if (*val < min) *val = max;
    }
    else if (key & DPAD_RIGHT)
    {
        *val += 10;
        if (*val > max) *val = min;
    }
    else
    {
        return FALSE;
    }
    return TRUE;
}
static void ChangeFacilityRound(u8 taskId)
{
    CreateRoundTask();
    CloseFrontierDebugWindow();
    DestroyTask(taskId);
}
static void CreateRoundTask(void)
{
    u8 taskId;
    taskId = CreateTask(Task_RoundInit, 80);
    gTasks[taskId].data[1] = 0;
    gTasks[taskId].data[2] = 0;
    gTasks[taskId].data[3] = 0;
}
static const u8 *const sPlaceNames[] = {
    gDebugText_FrontierTower,
    gDebugText_FrontierDome,
    gDebugText_FrontierPalace,
    gDebugText_FrontierArena,
    gDebugText_FrontierFactory,
    gDebugText_FrontierPike,
    gDebugText_FrontierPyramidName,
};
static const u8 *const sLevelNames[] = {
    gDebugText_FrontierLv50,
    gDebugText_FrontierOpen,
};
static const u8 *const sCounterNames[] = {
    gDebugText_FrontierSingle,
    gDebugText_FrontierDouble,
    gDebugText_FrontierMulti,
    gDebugText_FrontierLinkMulti,
};
static void PrintRound(u8 place, u8 level, u8 counter)
{
    u16 *round, max;

    round = GetRecordPtr(place, level, counter, &max);
    AddTextPrinterParameterized(0, FONT_NORMAL, sPlaceNames[place], 0 * 8, 1 + 16, 0, NULL);
    AddTextPrinterParameterized(0, FONT_NORMAL, sLevelNames[level], 8 * 8, 1 + 16, 0, NULL);
    AddTextPrinterParameterized(0, FONT_NORMAL, sCounterNames[counter], 13 * 8, 1 + 16, 0, NULL);
    ConvertIntToDecimalStringN(gStringVar1, round[0], STR_CONV_MODE_RIGHT_ALIGN, 4);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 18 * 8, 1 + 16, 0, NULL);
}
static void Task_RoundInit(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    DrawDialogueFrame(0, FALSE);
    AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_FrontierWhichFacility, 0, 1, 0, NULL);
    PrintRound(task->data[1], task->data[2], task->data[3]);
    CopyWindowToVram(0, COPYWIN_FULL);
    task->func = Task_RoundPlace;
}
static void Task_RoundPlace(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (gMain.newKeys & A_BUTTON)
    {
        FillWindowPixelBuffer(0, PIXEL_FILL(1));
        DrawDialogueFrame(0, FALSE);
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_FrontierWhichLevel, 0, 1, 0, NULL);
        PrintRound(task->data[1], task->data[2], task->data[3]);
        task->func = Task_RoundLevel;
    }
    else if (gMain.newKeys & B_BUTTON)
    {
        task->func = Task_RoundEnd;
        return;
    }
    else if (ChangeCounter(&(task->data[1]), 0, ARRAY_COUNT(sPlaceNames) - 1, gMain.newAndRepeatedKeys) == TRUE)
    {
        PrintRound(task->data[1], task->data[2], task->data[3]);
    }
}
static void Task_RoundLevel(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (gMain.newKeys & A_BUTTON)
    {
        FillWindowPixelBuffer(0, PIXEL_FILL(1));
        DrawDialogueFrame(0, FALSE);
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_FrontierWhichStyle, 0, 1, 0, NULL);
        PrintRound(task->data[1], task->data[2], task->data[3]);
        task->func = Task_RoundCounter;
    }
    else if (gMain.newKeys & B_BUTTON)
    {
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_FrontierWhichFacility, 0, 1, 0, NULL);
        task->func = Task_RoundPlace;
        return;
    }
    else if (ChangeCounter(&(task->data[2]), 0, 1, gMain.newAndRepeatedKeys) == TRUE)
    {
        PrintRound(task->data[1], task->data[2], task->data[3]);
    }
}
static void Task_RoundCounter(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u8 max;

    if ((task->data[1] == FRONTIER_FACILITY_ARENA)
     || (task->data[1] == FRONTIER_FACILITY_PIKE)
     || (task->data[1] == FRONTIER_FACILITY_PYRAMID))
    {
        max = 0;
        task->data[3] = 0;
    }
    else if (task->data[1])
    {
        max = 1;
        if (task->data[3] > 1)
        {
            task->data[3] = 1;
        }
    }
    else
    {
        max = 3;
    }
    if (gMain.newKeys & A_BUTTON)
    {
        FillWindowPixelBuffer(0, PIXEL_FILL(1));
        DrawDialogueFrame(0, FALSE);
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_FrontierHowManyRounds, 0, 1, 0, NULL);
        PrintRound(task->data[1], task->data[2], task->data[3]);
        task->func = Task_RoundValue;
    }
    else if (gMain.newKeys & B_BUTTON)
    {
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_FrontierWhichLevel, 0, 1, 0, NULL);
        task->func = Task_RoundLevel;
        return;
    }
    else if (ChangeCounter(&(task->data[3]), 0, max, gMain.newAndRepeatedKeys) == TRUE)
    {
        PrintRound(task->data[1], task->data[2], task->data[3]);
    }
}
static void Task_RoundValue(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u16 *round;
    u16 max;

    round = GetRecordPtr(task->data[1], task->data[2], task->data[3], &max);
    if (gMain.newKeys & A_BUTTON)
    {
        SetStreakFlag(task->data[1], task->data[2], task->data[3]);
        PlaySE(SE_SELECT);
        task->func = Task_RoundEnd;
    }
    else if (gMain.newKeys & B_BUTTON)
    {
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_FrontierWhichStyle, 0, 1, 0, NULL);
        task->func = Task_RoundCounter;
    }
    else if (ChangeCounter(round, 0, max, gMain.newAndRepeatedKeys) == TRUE)
    {
        PrintRound(task->data[1], task->data[2], task->data[3]);
    }
}
static u16 *GetRecordPtr(u8 place, u8 level, u8 mode, u16 *max)
{
    switch (place)
    {
    case FRONTIER_FACILITY_TOWER:
        max[0] = 9999;
        return &gSaveBlock2Ptr->frontier.towerWinStreaks[mode][level];
        break;
    case FRONTIER_FACILITY_DOME:
        max[0] = 9999;
        return &gSaveBlock2Ptr->frontier.domeWinStreaks[mode][level];
        break;
    case FRONTIER_FACILITY_PALACE:
        max[0] = 9999;
        return &gSaveBlock2Ptr->frontier.palaceWinStreaks[mode][level];
        break;
    case FRONTIER_FACILITY_ARENA:
        max[0] = 9999;
        return &gSaveBlock2Ptr->frontier.arenaWinStreaks[level];
        break;
    case FRONTIER_FACILITY_FACTORY:
        max[0] = 9999;
        return &gSaveBlock2Ptr->frontier.factoryWinStreaks[mode][level];
        break;
    case FRONTIER_FACILITY_PIKE:
        max[0] = 9999;
        return &gSaveBlock2Ptr->frontier.pikeWinStreaks[level];
        break;
    case FRONTIER_FACILITY_PYRAMID:
        max[0] = 9999;
        return &gSaveBlock2Ptr->frontier.pyramidWinStreaks[level];
        break;
    }
    return NULL;
}
static const u32 sStreakFlags[7][4][2] = {
    {
        {STREAK_TOWER_SINGLES_50, STREAK_TOWER_SINGLES_OPEN},
        {STREAK_TOWER_DOUBLES_50, STREAK_TOWER_DOUBLES_OPEN},
        {STREAK_TOWER_MULTIS_50, STREAK_TOWER_MULTIS_OPEN},
        {STREAK_TOWER_LINK_MULTIS_50, STREAK_TOWER_LINK_MULTIS_OPEN},
    },
    {
        {STREAK_DOME_SINGLES_50, STREAK_DOME_SINGLES_OPEN},
        {STREAK_DOME_DOUBLES_50, STREAK_DOME_DOUBLES_OPEN},
        {STREAK_DOME_SINGLES_50, STREAK_DOME_SINGLES_OPEN},
        {STREAK_DOME_DOUBLES_50, STREAK_DOME_DOUBLES_OPEN},
    },
    {
        {STREAK_PALACE_SINGLES_50, STREAK_PALACE_SINGLES_OPEN},
        {STREAK_PALACE_DOUBLES_50, STREAK_PALACE_DOUBLES_OPEN},
        {STREAK_PALACE_SINGLES_50, STREAK_PALACE_SINGLES_OPEN},
        {STREAK_PALACE_DOUBLES_50, STREAK_PALACE_DOUBLES_OPEN},
    },
    {
        {STREAK_ARENA_50, STREAK_ARENA_OPEN},
        {STREAK_ARENA_50, STREAK_ARENA_OPEN},
        {STREAK_ARENA_50, STREAK_ARENA_OPEN},
        {STREAK_ARENA_50, STREAK_ARENA_OPEN},
    },
    {
        {STREAK_FACTORY_SINGLES_50, STREAK_FACTORY_SINGLES_OPEN},
        {STREAK_FACTORY_DOUBLES_50, STREAK_FACTORY_DOUBLES_OPEN},
        {STREAK_FACTORY_SINGLES_50, STREAK_FACTORY_SINGLES_OPEN},
        {STREAK_FACTORY_DOUBLES_50, STREAK_FACTORY_DOUBLES_OPEN},
    },
    {
        {STREAK_PIKE_50, STREAK_PIKE_OPEN},
        {STREAK_PIKE_50, STREAK_PIKE_OPEN},
        {STREAK_PIKE_50, STREAK_PIKE_OPEN},
        {STREAK_PIKE_50, STREAK_PIKE_OPEN},
    },
    {
        {STREAK_PYRAMID_50, STREAK_PYRAMID_OPEN},
        {STREAK_PYRAMID_50, STREAK_PYRAMID_OPEN},
        {STREAK_PYRAMID_50, STREAK_PYRAMID_OPEN},
        {STREAK_PYRAMID_50, STREAK_PYRAMID_OPEN},
    },
};
static void SetStreakFlag(u8 place, u8 level, u8 mode)
{
    gSaveBlock2Ptr->frontier.winStreakActiveFlags |= sStreakFlags[place][mode][level];
}
static void Task_RoundEnd(u8 taskId)
{
    ClearDialogWindowAndFrame(0, TRUE);
    EndFrontierDebugTask(taskId);
}
static void CloseFrontierDebugWindow(void)
{
    ClearStdWindowAndFrameToTransparent(sWindowId, TRUE);
    RemoveWindow(sWindowId);
}
static void EndFrontierDebugTask(u8 taskId)
{
    DestroyTask(taskId);
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    return;
}
static void StockView(u8 taskId)
{
    CreateTask(Task_StockView, 0);
    CloseFrontierDebugWindow();
    DestroyTask(taskId);
    sWindowId = (u8)AddWindow(&sStockWindowTemplate);
    DrawStdWindowFrame(sWindowId, FALSE);
    PutWindowTilemap(sWindowId);
    CopyWindowToVram(sWindowId, COPYWIN_FULL);
}
static void Task_StockView(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->data[0])
    {
    case 0:
        PrintStock(task->data[1]);
        task->data[0]++;
        break;
    case 1:
        if (gMain.newKeys & DPAD_LEFT)
        {
            PlaySE(SE_SELECT);
            if (task->data[1])
            {
                task->data[1]--;
            }
            else
            {
                task->data[1] = 4;
            }
            PrintStock(task->data[1]);
        }
        else if (gMain.newKeys & DPAD_RIGHT)
        {
            PlaySE(SE_SELECT);
            if (task->data[1] < 4)
            {
                task->data[1]++;
            }
            else
            {
                task->data[1] = 0;
            }
            PrintStock(task->data[1]);
        }
        else if (gMain.newKeys & B_BUTTON)
        {
            PlaySE(SE_SELECT);
            CloseFrontierDebugWindow();
            DestroyTask(taskId);
            UnlockPlayerFieldControls();
            return;
        }
        break;
    }
}
static const u8 *const sStockTitles[] = {
    (u8 *)&gDebugText_FrontierStock1,
    (u8 *)&gDebugText_FrontierStock2,
    (u8 *)&gDebugText_FrontierStock3,
    (u8 *)&gDebugText_FrontierStock4,
    (u8 *)&gDebugText_FrontierStock5,
};
enum
{
    TITLE_X,
    TITLE_Y = 0,
    NAME_X = 10 * 8,
    NAME_Y = 0,
    STREAK_TEXT_X = 1 * 8,
    STREAK_TEXT_Y = 2 * 16 - 8,
    ID_X = 11 * 8,
    ID_Y = 2 * 16 - 8,
    MON_X = 1 * 8,
    MON_Y = 3 * 16,
    LEVEL_X = 12 * 8,
    LEVEL_Y = 3 * 16,
    NO_DATA_X = 9 * 8,
    NO_DATA_Y = 16 * 4,
};
static void PrintStock(u8 stockId)
{
    u32 i;

    FillWindowPixelBuffer(sWindowId, PIXEL_FILL(1));
    AddTextPrinterParameterized(sWindowId, FONT_NORMAL, sStockTitles[stockId], TITLE_X, TITLE_Y, 0, NULL);
    if (DebugTowerRecordExists(stockId))
    {
        GetFrontierTrainerName(gStringVar1, stockId + TRAINER_RECORD_MIXING_FRIEND);
        StringExpandPlaceholders(gStringVar4, gDebugText_FrontierName);
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gStringVar4, NAME_X, NAME_Y, 0, NULL);
        ConvertIntToDecimalStringN(gStringVar1, gSaveBlock2Ptr->frontier.towerRecords[stockId].winStreak, STR_CONV_MODE_RIGHT_ALIGN, 4);
        StringExpandPlaceholders(gStringVar4, gDebugText_FrontierStreak);
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gStringVar4, STREAK_TEXT_X, STREAK_TEXT_Y, 0, NULL);
        i = (gSaveBlock2Ptr->frontier.towerRecords[stockId].trainerId[0] << 0)
          + (gSaveBlock2Ptr->frontier.towerRecords[stockId].trainerId[1] << 8)
          + (gSaveBlock2Ptr->frontier.towerRecords[stockId].trainerId[2] << 16)
          + (gSaveBlock2Ptr->frontier.towerRecords[stockId].trainerId[3] << 24);
        ConvertUIntToDecimalStringN(gStringVar1, i, STR_CONV_MODE_RIGHT_ALIGN, 10);
        StringExpandPlaceholders(gStringVar4, gDebugText_FrontierId);
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gStringVar4, ID_X, ID_Y, 0, NULL);
        for (i = 0; i < 4; i++)
        {
            if (gSaveBlock2Ptr->frontier.towerRecords[stockId].party[i].species)
            {
                AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gSpeciesNames[gSaveBlock2Ptr->frontier.towerRecords[stockId].party[i].species],
                    MON_X, MON_Y + 16 * i, 0, NULL);
                ConvertIntToDecimalStringN(gStringVar1, gSaveBlock2Ptr->frontier.towerRecords[stockId].party[i].level, STR_CONV_MODE_RIGHT_ALIGN, 3);
                StringExpandPlaceholders(gStringVar4, gDebugText_FrontierLevel);
                AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gStringVar4, LEVEL_X, LEVEL_Y + 16 * i, 0, NULL);
            }
        }
    }
    else
    {
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gDebugText_FrontierNoData, NO_DATA_X, NO_DATA_Y, 0, NULL);
    }
    PutWindowTilemap(sWindowId);
    CopyWindowToVram(sWindowId, COPYWIN_FULL);
}
static void SetKeyDebug(u8 taskId)
{
    switch (sMenuPos)
    {
    case 0:
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_KEY_DEBUG;
        break;
    case 1:
        gDebugBattleFlags &= (DEBUG_BATTLE_FLAG_KEY_DEBUG ^ 0xffffffff);
        break;
    }
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void RecordDebugBattle(u8 taskId)
{
    MoveRecordedBattleToSaveData();
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
extern void DebugLoadRecordedBattleToRam(void);
extern void DebugSaveRecordedBattleFromRam(void);
static void LoadRecordedBattleToRam(u8 taskId)
{
    DebugLoadRecordedBattleToRam();
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void SaveRecordedBattleFromRam(u8 taskId)
{
    DebugSaveRecordedBattleFromRam();
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void SetMovePoints(u8 taskId)
{
    switch (sMenuPos)
    {
    case 2:
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_MOVE_POINTS;
        break;
    case 3:
        gDebugBattleFlags &= (DEBUG_BATTLE_FLAG_MOVE_POINTS ^ 0xffffffff);
        break;
    }
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void PlayRecordedDebugBattle(u8 taskId)
{
    gDebugBattleFlags |= DEBUG_BATTLE_FLAG_REC_FIGHT;
    PlayRecordedBattle(CB2_ReturnToFieldContinueScriptPlayMapMusic);
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void SetRndView(u8 taskId)
{
    switch (sMenuPos)
    {
    case 3:
        gDebugBattleFlags &= (DEBUG_BATTLE_FLAG_RND_VIEW ^ 0xffffffff);
        break;
    case 4:
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_RND_VIEW;
        break;
    }
    CloseFrontierDebugWindow();
    EndFrontierDebugTask(taskId);
}
static void TrainerHillDebug(u8 taskId)
{
    CreateTask(Task_TrainerHillDebug, 0);
    CloseFrontierDebugWindow();
    DestroyTask(taskId);
    sWindowId = (u8)AddWindow(&sStockWindowTemplate);
    DrawStdWindowFrame(sWindowId, FALSE);
    PutWindowTilemap(sWindowId);
    CopyWindowToVram(sWindowId, COPYWIN_FULL);
}
enum
{
    HILL_STATE_INIT,
    HILL_STATE_SELECT,
    HILL_STATE_END,
};
static void Task_TrainerHillDebug(u8 taskId)
{
    int num;

    switch (gTasks[taskId].data[0])
    {
    case HILL_STATE_INIT:
        InitMenuDefaultCursorHeight(sWindowId, FONT_NORMAL, 0, 2, 9, 0);
        FillWindowPixelBuffer(sWindowId, PIXEL_FILL(1));
        AddTextPrinterParameterized(sWindowId, FONT_NORMAL, gDebugText_FrontierHillModes, 0, 0, 0, NULL);
        Menu_MoveCursor(0);
        gTasks[taskId].data[0]++;
    case HILL_STATE_SELECT:
        num = Menu_ProcessInput();
        sMenuPos = Menu_GetCursorPos();
        switch (num)
        {
        case MENU_NOTHING_CHOSEN:
            return;
        case MENU_B_PRESSED:
            gTasks[taskId].data[0] = HILL_STATE_END;
            break;
        case 0:
        case 1:
        case 2:
        case 3:
            gSaveBlock1Ptr->trainerHill.mode = num;
            gTasks[taskId].data[0] = HILL_STATE_END;
            break;
        case 4:
            ResetTrainerHillResults();
            gTasks[taskId].data[0] = HILL_STATE_END;
            break;
        default:
            break;
        }
        break;
    case HILL_STATE_END:
        CloseFrontierDebugWindow();
        EndFrontierDebugTask(taskId);
        break;
    }
}
#endif
