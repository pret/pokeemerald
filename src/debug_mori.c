#ifdef DEBUG

#include "global.h"
#include "daycare.h"
#include "debug_message.h"
#include "event_object_lock.h"
#include "frontier_util.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "script.h"
#include "sound.h"
#include "start_menu.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/songs.h"

extern int DebugGetRecordDataSize();
extern void DebugMakeRecordData(int isEmerald, u8 *data);
extern int DebugGetRecordLanguagesRS(u8 *data, int param, int languages[]);
extern int DebugGetRecordLanguagesEM(u8 *data, int param, int languages[]);

static void Task_FrontierRecordList(u8 taskId);

static u8 OpenFrontierRecordEditor()
{
    CreateTask(Task_FrontierRecordList, 3);
    HideStartMenuWindow();
    LockPlayerFieldControls();
    return 1;
}

static void Task_MixingRecordList(u8 taskId);
static u8 *sMixingRecordData;

static u8 ViewMixingRecordLanguagesRS()
{
    sMixingRecordData = (u8 *)AllocZeroed(DebugGetRecordDataSize());
    DebugMakeRecordData(0, sMixingRecordData);
    CreateTask(Task_MixingRecordList, 3);
    HideStartMenuWindow();
    LockPlayerFieldControls();
    return 1;
}

static u8 ViewMixingRecordLanguagesEM()
{
    u8 taskId;
    sMixingRecordData = (u8 *)AllocZeroed(DebugGetRecordDataSize());
    DebugMakeRecordData(1, sMixingRecordData);
    taskId = CreateTask(Task_MixingRecordList, 3);
    gTasks[taskId].data[4] = 1;
    HideStartMenuWindow();
    LockPlayerFieldControls();
    return 1;
}

static u8 MakeDaycareEgg()
{
    if (CountPokemonInDaycare(&gSaveBlock1Ptr->daycare) == 2)
    {
        if (GetDaycareCompatibilityScoreFromSave() != 0)
        {
            TriggerPendingDaycareEgg();
        }
    }
    HideStartMenuWindow();
    return 1;
}

extern void TriggerPendingDaycareMaleEgg();
static u8 MakeDaycareMaleEgg()
{
    if (CountPokemonInDaycare(&gSaveBlock1Ptr->daycare) == 2)
    {
        if (GetDaycareCompatibilityScoreFromSave() != 0)
        {
            TriggerPendingDaycareMaleEgg();
        }
    }
    HideStartMenuWindow();
    return 1;
}

static u8 AddDaycareSteps1000()
{
    Debug_AddDaycareSteps(1000);
    HideStartMenuWindow();
    return 1;
}

static u8 AddDaycareSteps10000()
{
    Debug_AddDaycareSteps(10000);
    HideStartMenuWindow();
    return 1;
}

static u8 SetEggsAboutToHatch()
{
    u8 i, friendship;
    for (i = 0; i < 6; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
        {
            friendship = 0;
            SetMonData(&gPlayerParty[i], MON_DATA_FRIENDSHIP, &friendship);
        }
    }
    gSaveBlock1Ptr->daycare.stepCounter = 253;
    HideStartMenuWindow();
    return 1;
}

static u8 ClearTrainerNameRecords(u8 taskId)
{
    int i;
    for (i = 0; i < (int)ARRAY_COUNT(gSaveBlock1Ptr->trainerNameRecords); i++)
    {
        gSaveBlock1Ptr->trainerNameRecords[i].trainerId = 0;
        CpuFill16(0, gSaveBlock1Ptr->trainerNameRecords[i].trainerName, PLAYER_NAME_LENGTH + 1);
    }
    HideStartMenuWindow();
    return 1;
}

static u8 SetLongNickname()
{
    SetMonData(&gPlayerParty[0], MON_DATA_NICKNAME, gDebugText_LongMonName);
    HideStartMenuWindow();
    return 1;
}

extern void ClearRankingHallRecords(void);

static u8 ClearRankingHall()
{
    ClearRankingHallRecords();

    HideStartMenuWindow();
    return 1;
}

static u8 EraseAllPokeblocks()
{
    int i;
    for (i = 0; i < 40; i++)
    {
        TryClearPokeblock(i);
    }
    HideStartMenuWindow();
    return 1;
}

#define FRONTIER_LIST_WIN_X (1)
#define FRONTIER_LIST_WIN_Y (1)
#define FRONTIER_LIST_WIN_SX (17)
#define FRONTIER_LIST_WIN_SY (17)
#define FRONTIER_LIST_WIN_PAL (14)
#define FRONTIER_LIST_WIN_CHR (20)

#define FRONTIER_INFO_WIN_X (20)
#define FRONTIER_INFO_WIN_Y (1)
#define FRONTIER_INFO_WIN_SX (7)
#define FRONTIER_INFO_WIN_SY (6 * 2)
#define FRONTIER_INFO_WIN_CHR (FRONTIER_LIST_WIN_CHR + FRONTIER_LIST_WIN_SX * FRONTIER_LIST_WIN_SY)

#define DEBUG_TEXT_COLOR (13)
#define DEBUG_BG_COLOR (14)
#define DEBUG_SHADOW_COLOR (8)

static const struct WindowTemplate sListWindowTemplate = {
    0,
    FRONTIER_LIST_WIN_X, FRONTIER_LIST_WIN_Y,
    FRONTIER_LIST_WIN_SX, FRONTIER_LIST_WIN_SY,
    FRONTIER_LIST_WIN_PAL, FRONTIER_LIST_WIN_CHR,
};
static const struct WindowTemplate sInfoWindowTemplate = {
    0,
    FRONTIER_INFO_WIN_X, FRONTIER_INFO_WIN_Y,
    FRONTIER_INFO_WIN_SX, FRONTIER_INFO_WIN_SY,
    FRONTIER_LIST_WIN_PAL, FRONTIER_INFO_WIN_CHR,
};

static const struct ListMenuItem sFrontierRecordItems[] = {
    {gDebugText_FrontierRecordTowerSingle50, 0},
    {gDebugText_FrontierRecordTowerSingle100, 1},
    {gDebugText_FrontierRecordTowerDouble50, 2},
    {gDebugText_FrontierRecordTowerSingle100, 3},
    {gDebugText_FrontierRecordTowerMulti50, 4},
    {gDebugText_FrontierRecordTowerSingle100, 5},
    {gDebugText_FrontierRecordTowerLink50, 6},
    {gDebugText_FrontierRecordTowerSingle100, 7},
    {gDebugText_FrontierRecordDomeSingle50, 8},
    {gDebugText_FrontierRecordTowerSingle100, 9},
    {gDebugText_FrontierRecordPalaceSingle50, 10},
    {gDebugText_FrontierRecordTowerSingle100, 11},
    {gDebugText_FrontierRecordArenaSingle50, 12},
    {gDebugText_FrontierRecordTowerSingle100, 13},
    {gDebugText_FrontierRecordFactorySingle50, 14},
    {gDebugText_FrontierRecordTowerSingle100, 15},
    {gDebugText_FrontierRecordPikeSingle50, 16},
    {gDebugText_FrontierRecordTowerSingle100, 17},
    {gDebugText_FrontierRecordPyramidSingle50, 18},
    {gDebugText_FrontierRecordTowerSingle100, 19},
    {gDebugText_FrontierRecordDomeDouble50, 20},
    {gDebugText_FrontierRecordTowerSingle100, 21},
    {gDebugText_FrontierRecordPalaceDouble50, 22},
    {gDebugText_FrontierRecordTowerSingle100, 23},
    {gDebugText_FrontierRecordFactoryDouble50, 24},
    {gDebugText_FrontierRecordTowerSingle100, 25},
};

static void FrontierRecord_ItemPrintFunc(u8 windowId, u32 param, u8 y);

static const struct ListMenuTemplate sFrontierRecordListTemplate = {
    sFrontierRecordItems,
    NULL,
    FrontierRecord_ItemPrintFunc,
    26,
    8,
    0,
    0,
    9,
    1,
    0,
    DEBUG_TEXT_COLOR,
    DEBUG_BG_COLOR,
    DEBUG_SHADOW_COLOR,
    0,
    1,
    LIST_MULTIPLE_SCROLL_DPAD,
    FONT_NORMAL,
    0,
};

static void PrintDebugText(u8 windowId, u8 font, void *msg, u8 x, u8 y)
{
    struct TextPrinterTemplate printer;

    printer.currentChar = msg;
    printer.windowId = windowId;
    printer.fontId = font;
    printer.x = x;
    printer.y = y;
    printer.currentX = x;
    printer.currentY = y;
    printer.unk = 0;

    printer.letterSpacing = 0;
    printer.lineSpacing = 1;
    printer.fgColor = DEBUG_TEXT_COLOR;
    printer.bgColor = DEBUG_BG_COLOR;
    printer.shadowColor = DEBUG_SHADOW_COLOR;
    AddTextPrinter(&printer, TEXT_SKIP_DRAW, NULL);
}

static u16 *GetFrontierRecordPtr(int pos)
{
    u16 *ptr = NULL;
    int facility, level;
    facility = pos / 2;
    level = pos % 2;
    switch (facility)
    {
    case 0: ptr = &gSaveBlock2Ptr->frontier.towerRecordWinStreaks[0][level]; break;
    case 1: ptr = &gSaveBlock2Ptr->frontier.towerRecordWinStreaks[1][level]; break;
    case 2: ptr = &gSaveBlock2Ptr->frontier.towerRecordWinStreaks[2][level]; break;
    case 3: ptr = &gSaveBlock2Ptr->frontier.towerRecordWinStreaks[3][level]; break;
    case 4: ptr = &gSaveBlock2Ptr->frontier.domeRecordWinStreaks[0][level]; break;
    case 5: ptr = &gSaveBlock2Ptr->frontier.palaceRecordWinStreaks[0][level]; break;
    case 6: ptr = &gSaveBlock2Ptr->frontier.arenaRecordStreaks[level]; break;
    case 7: ptr = &gSaveBlock2Ptr->frontier.factoryRecordWinStreaks[0][level]; break;
    case 8: ptr = &gSaveBlock2Ptr->frontier.pikeRecordStreaks[level]; break;
    case 9: ptr = &gSaveBlock2Ptr->frontier.pyramidRecordStreaks[level]; break;

    case 10: ptr = &gSaveBlock2Ptr->frontier.domeRecordWinStreaks[1][level]; break;
    case 11: ptr = &gSaveBlock2Ptr->frontier.palaceRecordWinStreaks[1][level]; break;
    case 12: ptr = &gSaveBlock2Ptr->frontier.factoryRecordWinStreaks[1][level]; break;

    }
    return ptr;
}

static int GetFrontierRecord(int pos)
{
    return *(GetFrontierRecordPtr(pos));
}

static void AdjustFrontierRecord(int pos, int delta)
{
    int record;

    record = *(GetFrontierRecordPtr(pos));
    record += delta;
    if (record < 0)
    {
        record = 0;
    }
    if (record > 9999)
    {
        record = 9999;
    }

    *(GetFrontierRecordPtr(pos)) = record;
}

static int sRecordStep;

static void FrontierRecord_ItemPrintFunc(u8 windowId, u32 param, u8 y)
{
    u8 text[10];

    ConvertIntToDecimalStringN(text, GetFrontierRecord(param), STR_CONV_MODE_RIGHT_ALIGN, 4);
    PrintDebugText(windowId, FONT_NORMAL, (void *)text, 12 * 8, y);
}

static void PrintRecordStep(int windowId)
{
    u8 text[10];
    FillWindowPixelBuffer(windowId, PIXEL_FILL(DEBUG_BG_COLOR));

    PrintDebugText(windowId, FONT_NORMAL, (void *)gDebugText_FrontierRecordControls, 1, 1);

    ConvertIntToDecimalStringN(text, sRecordStep, STR_CONV_MODE_RIGHT_ALIGN, 4);
    PrintDebugText(windowId, FONT_NORMAL, (void *)text, 1, 1 + 5 * 16);

    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static u32 HandleFrontierRecordList(s16 *state, s16 *windowId, s16 *listTaskId,
                           s16 *infoWindowId, const struct WindowTemplate *windowTemplate, const struct ListMenuTemplate *listTemplate)
{
    u32 input;
    u16 itemId;

    switch (*state)
    {
    case 0:
        (*windowId) = AddWindow(windowTemplate);
        (*infoWindowId) = AddWindow(&sInfoWindowTemplate);
        DrawStdWindowFrame(*windowId, FALSE);
        DrawStdWindowFrame(*infoWindowId, FALSE);

        gMultiuseListMenuTemplate = *listTemplate;
        gMultiuseListMenuTemplate.windowId = (*windowId);
        (*listTaskId) = ListMenuInit(&gMultiuseListMenuTemplate, 0, 0);
        CopyWindowToVram(*windowId, COPYWIN_MAP);
        sRecordStep = 1;
        PrintRecordStep(*infoWindowId);
        (*state)++;
        break;
    case 1:
        input = ListMenu_ProcessInput(*listTaskId);

        if (gMain.newAndRepeatedKeys & R_BUTTON)
        {
            ListMenuGetCurrentItemArrayId(*listTaskId, &itemId);
            AdjustFrontierRecord(itemId, sRecordStep);
            RedrawListMenu(*listTaskId);
        }
        else if (gMain.newAndRepeatedKeys & L_BUTTON)
        {
            ListMenuGetCurrentItemArrayId(*listTaskId, &itemId);
            AdjustFrontierRecord(itemId, -sRecordStep);
            RedrawListMenu(*listTaskId);
        }
        else if (gMain.newKeys & A_BUTTON)
        {
            sRecordStep *= 10;
            if (sRecordStep > 1000)
            {
                sRecordStep = 1;
            }
            PrintRecordStep(*infoWindowId);
        }

        if (gMain.newKeys & B_BUTTON)
        {
            DestroyListMenuTask(*listTaskId, NULL, NULL);
            ClearStdWindowAndFrame(*windowId, TRUE);
            ClearStdWindowAndFrame(*infoWindowId, TRUE);
            RemoveWindow(*windowId);
            RemoveWindow(*infoWindowId);
            (*state) = 0;
            return input;
        }
        break;
    }
    return LIST_NOTHING_CHOSEN;
}

static void Task_FrontierRecordList(u8 taskId)
{
    s16 *data;
    data = gTasks[taskId].data;
    switch (data[0])
    {
    case 0:
        if (HandleFrontierRecordList(&data[1], &data[2], &data[3], &data[4], &sListWindowTemplate, &sFrontierRecordListTemplate) != LIST_NOTHING_CHOSEN)
        {
            data[0]++;
        }
        break;
    case 1:
        UnlockPlayerFieldControls();
        DestroyTask(taskId);
        break;
    }
}

static const struct ListMenuItem sMixingRecordItems[] = {
    {gDebugText_MixingRecordSecretBase00, 0},
    {gDebugText_MixingRecordSecretBase01, 1},
    {gDebugText_MixingRecordSecretBase02, 2},
    {gDebugText_MixingRecordSecretBase03, 3},
    {gDebugText_MixingRecordSecretBase04, 4},
    {gDebugText_MixingRecordSecretBase05, 5},
    {gDebugText_MixingRecordSecretBase06, 6},
    {gDebugText_MixingRecordSecretBase07, 7},
    {gDebugText_MixingRecordSecretBase08, 8},
    {gDebugText_MixingRecordSecretBase09, 9},
    {gDebugText_MixingRecordSecretBase10, 10},
    {gDebugText_MixingRecordSecretBase11, 11},
    {gDebugText_MixingRecordSecretBase12, 12},
    {gDebugText_MixingRecordSecretBase13, 13},
    {gDebugText_MixingRecordSecretBase14, 14},
    {gDebugText_MixingRecordSecretBase15, 15},
    {gDebugText_MixingRecordSecretBase16, 16},
    {gDebugText_MixingRecordSecretBase17, 17},
    {gDebugText_MixingRecordSecretBase18, 18},
    {gDebugText_MixingRecordSecretBase19, 19},
    {gDebugText_MixingRecordTvShow00, 20},
    {gDebugText_MixingRecordTvShow01, 21},
    {gDebugText_MixingRecordTvShow02, 22},
    {gDebugText_MixingRecordTvShow03, 23},
    {gDebugText_MixingRecordTvShow04, 24},
    {gDebugText_MixingRecordTvShow05, 25},
    {gDebugText_MixingRecordTvShow06, 26},
    {gDebugText_MixingRecordTvShow07, 27},
    {gDebugText_MixingRecordTvShow08, 28},
    {gDebugText_MixingRecordTvShow09, 29},
    {gDebugText_MixingRecordTvShow10, 30},
    {gDebugText_MixingRecordTvShow11, 31},
    {gDebugText_MixingRecordTvShow12, 32},
    {gDebugText_MixingRecordTvShow13, 33},
    {gDebugText_MixingRecordTvShow14, 34},
    {gDebugText_MixingRecordTvShow15, 35},
    {gDebugText_MixingRecordTvShow16, 36},
    {gDebugText_MixingRecordTvShow17, 37},
    {gDebugText_MixingRecordTvShow18, 38},
    {gDebugText_MixingRecordTvShow19, 39},
    {gDebugText_MixingRecordTvShow20, 40},
    {gDebugText_MixingRecordTvShow21, 41},
    {gDebugText_MixingRecordTvShow22, 42},
    {gDebugText_MixingRecordTvShow23, 43},
    {gDebugText_MixingRecordTvShow24, 44},
    {gDebugText_MixingRecordOldMan, 45},
    {gDebugText_MixingRecordDaycareMail, 46},
    {gDebugText_MixingRecordTrainer, 47},
    {gDebugText_MixingRecordLilycoveLady, 48},
    {gDebugText_MixingRecordApprentice, 49},
};

static void MixingRecordRS_ItemPrintFunc(u8 windowId, u32 param, u8 y);

static const struct ListMenuTemplate sMixingRecordRSListTemplate = {
    sMixingRecordItems,
    NULL,
    MixingRecordRS_ItemPrintFunc,
    47,
    10,
    0,
    0,
    9,
    1,
    0,
    DEBUG_TEXT_COLOR,
    DEBUG_BG_COLOR,
    DEBUG_SHADOW_COLOR,
    0,
    1,
    LIST_MULTIPLE_SCROLL_DPAD,
    FONT_SMALL,
    0,
};

static void MixingRecordEM_ItemPrintFunc(u8 windowId, u32 param, u8 y);
static const struct ListMenuTemplate sMixingRecordEMListTemplate = {
    sMixingRecordItems,
    NULL,
    MixingRecordEM_ItemPrintFunc,
    50,
    10,
    0,
    0,
    9,
    1,
    0,
    DEBUG_TEXT_COLOR,
    DEBUG_BG_COLOR,
    DEBUG_SHADOW_COLOR,
    0,
    1,
    LIST_MULTIPLE_SCROLL_DPAD,
    FONT_SMALL,
    0,
};

const u8 gDebugLanguageCodes[][3] = {
    _("ßÏ"),
    _("JP"),
    _("E"),
    _("FR"),
    _("IT"),
    _("GR"),
    _("SP"),
};

static void PrintLanguageCodes(u8 windowId, u8 y, int num, int languages[])
{
    u8 text[10];
    int i;

    for (i = 0; i < 10; i++)
    {
        if (languages[i] > 7)
        {
            languages[i] = 0;
        }
    }

    for (i = 0; i < num; i++)
    {
        StringCopy(text, gDebugLanguageCodes[languages[i]]);
        PrintDebugText(windowId, FONT_SMALL, (void *)text, 8 * 8 + i * 3 * 8, y);
    }
}

static void MixingRecordRS_ItemPrintFunc(u8 windowId, u32 param, u8 y)
{
    int languages[10];
    int ret;

    ret = DebugGetRecordLanguagesRS(sMixingRecordData, param, languages);

    PrintLanguageCodes(windowId, y, ret, languages);
}

static void MixingRecordEM_ItemPrintFunc(u8 windowId, u32 param, u8 y)
{
    int languages[10];
    int ret;

    ret = DebugGetRecordLanguagesEM(sMixingRecordData, param, languages);

    PrintLanguageCodes(windowId, y, ret, languages);
}

static u32 HandleMixingRecordList(s16 *state, s16 *windowId, s16 *listTaskId, const struct WindowTemplate *windowTemplate, const struct ListMenuTemplate *listTemplate)
{
    u32 input = 0;

    switch (*state)
    {
    case 0:
        (*windowId) = AddWindow(windowTemplate);
        DrawStdWindowFrame(*windowId, FALSE);

        gMultiuseListMenuTemplate = *listTemplate;
        gMultiuseListMenuTemplate.windowId = (*windowId);
        (*listTaskId) = ListMenuInit(&gMultiuseListMenuTemplate, 0, 0);
        CopyWindowToVram(*windowId, COPYWIN_MAP);
        sRecordStep = 1;
        (*state)++;
        break;
    case 1:
        input = ListMenu_ProcessInput(*listTaskId);
        if (gMain.newKeys & B_BUTTON)
        {
            DestroyListMenuTask(*listTaskId, NULL, NULL);
            ClearStdWindowAndFrame(*windowId, TRUE);
            RemoveWindow(*windowId);
            (*state) = 0;
            return input;
        }
        break;
    }
    return LIST_NOTHING_CHOSEN;
}

static void Task_MixingRecordList(u8 taskId)
{
    s16 *data;
    data = gTasks[taskId].data;
    switch (data[0])
    {
    case 0:
        if (data[4] == 0)
        {
            if (HandleMixingRecordList(&data[1], &data[2], &data[3], &sListWindowTemplate, &sMixingRecordRSListTemplate) != LIST_NOTHING_CHOSEN)
            {
                data[0]++;
            }
        }
        else
        {
            if (HandleMixingRecordList(&data[1], &data[2], &data[3], &sListWindowTemplate, &sMixingRecordEMListTemplate) != LIST_NOTHING_CHOSEN)
            {
                data[0]++;
            }
        }
        break;
    case 1:
        Free(sMixingRecordData);
        UnlockPlayerFieldControls();
        DestroyTask(taskId);
        break;
    }
}

extern u8 DebugBardSongTest(void);

static const struct ListMenuItem sDaycareMenuItems[] =
{
    {gDebugText_DaycareRecordsRS, (u32)ViewMixingRecordLanguagesRS},
    {gDebugText_DaycareRecordsEmerald, (u32)ViewMixingRecordLanguagesEM},
    {gDebugText_DaycareMakeEgg, (u32)MakeDaycareEgg},
    {gDebugText_DaycareMakeMaleEgg, (u32)MakeDaycareMaleEgg},
    {gDebugText_Daycare1000Steps, (u32)AddDaycareSteps1000},
    {gDebugText_Daycare10000Steps, (u32)AddDaycareSteps10000},
    {gDebugText_DaycareEggsHatch, (u32)SetEggsAboutToHatch},
    {gDebugText_DaycareBlank2, (u32)ClearRankingHall},
    {gDebugText_DaycareRewriteFrontier, (u32)OpenFrontierRecordEditor},
    {gDebugText_DaycareClearPokeblocks, (u32)EraseAllPokeblocks},
    {gDebugText_DaycareBlank1, (u32)ClearTrainerNameRecords},
    {gDebugText_DaycareLongName, (u32)SetLongNickname},
    {gDebugText_DaycareBardTest, (u32)DebugBardSongTest},
};

static const struct ListMenuTemplate sDaycareMenuListTemplate = {
    sDaycareMenuItems,
    ListMenuDefaultCursorMoveFunc,
    NULL,
    13,
    8,
    0,
    0,
    9,
    1,
    0,
    DEBUG_TEXT_COLOR,
    DEBUG_BG_COLOR,
    DEBUG_SHADOW_COLOR,
    0,
    1,
    LIST_MULTIPLE_SCROLL_DPAD,
    FONT_NORMAL,
    0,
};

static void DaycareMenu_Close(s16 *data)
{
    ClearStdWindowAndFrame(data[1], FALSE);
    ClearWindowTilemap(data[1]);
    RemoveWindow(data[1]);
    DestroyListMenuTask(data[2], NULL, NULL);

    ScheduleBgCopyTilemapToVram(0);
}

static void Task_DaycareMenu(u8 taskId)
{
    u32 input;
    s16 *data = gTasks[taskId].data;
    switch (data[0])
    {
    case 0:
        data[1] = AddWindow(&sListWindowTemplate);
        DrawStdWindowFrame(data[1], FALSE);

        gMultiuseListMenuTemplate = sDaycareMenuListTemplate;
        gMultiuseListMenuTemplate.windowId = data[1];
        data[2] = ListMenuInit(&gMultiuseListMenuTemplate, 0, 0);
        CopyWindowToVram(data[1], COPYWIN_MAP);
        data[0]++;
        break;
    case 1:
        input = ListMenu_ProcessInput(data[2]);

        if (gMain.newKeys & B_BUTTON)
        {
            PlaySE(SE_SELECT);
            DaycareMenu_Close(data);
            DestroyTask(taskId);
            HideStartMenuWindow();
        }
        else if (gMain.newKeys & A_BUTTON)
        {
            PlaySE(SE_SELECT);
            DaycareMenu_Close(data);
            gMenuCallback = (bool8 (*)(void))input;
            DestroyTask(taskId);
        }
        break;
    }
}

static u8 DaycareMenu_IsClosed(void)
{
    if (FuncIsActiveTask(Task_DaycareMenu) == FALSE)
    {
        return 1;
    }
    return 0;
}

u8 DebugAction_DaycareTest(void)
{
    CreateTask(Task_DaycareMenu, 5);
    gMenuCallback = DaycareMenu_IsClosed;
    return 0;
}

#endif // DEBUG
