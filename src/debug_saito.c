#ifdef DEBUG

#include "global.h"
#include "debug_menu.h"
#include "apprentice.h"
#include "battle_factory_screen.h"
#include "battle_transition.h"
#include "debug_menu_bmp.h"
#include "debug_message.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "international_string_util.h"
#include "item.h"
#include "lilycove_lady.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "script.h"
#include "start_menu.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "tv.h"
#include "window.h"
#include "constants/battle.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/lilycove_lady.h"
#include "constants/maps.h"

#define LILYCOVE_MENU_COUNT 9
#define LILYCOVE_MENU_HEIGHT (LILYCOVE_MENU_COUNT * 2)

#define LINE_HEIGHT 16

#define QUIZ_LADY_QUESTION_COUNT 16

static u8 SelectLady(void);
static u8 OpenLadyMenu(void);

static u8 OpenQuizLadyQuestionInput(void);
static u8 SelectQuizLadyAction(void);
static u8 OpenQuizLadyMenu(void);
static u8 OpenApprenticeMenu(void);
static u8 OpenQuizLadyPrevQuestionInput(void);

static u8 ShowQuizLadyReport(void);
static void Task_ShowQuizLadyReport(u8 taskId);
static void CreateQuizLadyReportTask(void);

static u8 OpenFavorLadyMenu(void);
static u8 SelectFavorLadyAction(void);
static u8 ShowFavorLadyReport(void);
static void Task_WaitReportDismiss(u8 taskId);
static void Task_ShowFavorLadyReport(u8 taskId);
static void CreateFavorLadyReportTask(void);
static void Task_EndReport(u8 taskId);
static u8 OpenFavorLadyFavorMenu(void);
static u8 SelectFavorLadyFavor(void);
static u8 OpenFavorLadyNumItemsGivenInput(void);

static u8 OpenContestLadyMenu(void);
static u8 SelectContestLadyAction(void);
static u8 ShowContestLadyReport(void);
static void Task_ShowContestLadyReport(u8 taskId);
static void CreateContestLadyReportTask(void);
static u8 OpenContestLadyCategoryMenu(void);
static u8 SelectContestLadyCategory(void);
static u8 OpenContestLadyCountInput(void);
static u8 OpenContestLadyTvMenu(void);
static u8 HandleContestLadyTvMenuInput(void);
static u8 ShowAllocReportFromMenu(void);

static u8 WarpToFrontier(void);
static u8 OpenRentalSelect(void);
static u8 OpenRentalSwap(void);

static u8 ShowAllocReport(void);
static void CreateAllocReportTask(void);
static void Task_ShowAllocReport(u8 taskId);

static u8 CloseUnusedEntry(void);

static u8 SelectTransition(void);
static u8 OpenTransitionMenu(void);

static u8 SetPoison(void);

static const struct MenuAction sLilycoveMenuActions[] =
{
    {gDebugText_LilycoveLadies, {.u8_void = OpenLadyMenu}},
    {gDebugText_LilycoveAllocCount, {.u8_void = ShowAllocReportFromMenu}},
    {gDebugText_LilycoveBlank, {.u8_void = CloseUnusedEntry}},
    {gDebugText_LilycoveGoToFrontier, {.u8_void = WarpToFrontier}},
    {gDebugText_LilycoveRental, {.u8_void = OpenRentalSelect}},
    {gDebugText_LilycoveRentalTrade, {.u8_void = OpenRentalSwap}},
    {gDebugText_LilycoveApprentice, {.u8_void = OpenApprenticeMenu}},
    {gDebugText_LilycoveTransitions, {.u8_void = OpenTransitionMenu}},
    {gDebugText_LilycovePoison, {.u8_void = SetPoison}},
};

static u8 sQuizQuestion;
static u8 sQuizPrevQuestion;
static u8 sNumItemsGiven;
static u8 sContestCount;
static s8 sCursorPos;
static u8 sTvCategory;
static u8 sTvResult;

static u8 sRentalMode;
enum
{
    RENTAL_MODE_SELECT,
    RENTAL_MODE_SWAP,
};

static u8 HandleLilycoveMenuInput(void)
{
    s8 input;
    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;
    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;
    default:
        break;
    }
    gMenuCallback = sLilycoveMenuActions[input].func.u8_void;
    return 0;
}

u8 DebugAction_LilycoveMenu(void)
{
    u8 windowId;
    s32 width;

    width = GetMaxWidthInMenuTable(sLilycoveMenuActions, ARRAY_COUNT(sLilycoveMenuActions));
    windowId = DebugMenu_CreateWindow(1, 1, width, LILYCOVE_MENU_HEIGHT);
    DebugMenu_LoadTextGfx();

    SetStandardWindowBorderStyle(windowId, FALSE);

    PrintMenuTable(windowId, ARRAY_COUNT(sLilycoveMenuActions), sLilycoveMenuActions);
    CopyWindowToVram(windowId, COPYWIN_FULL);

    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sLilycoveMenuActions), 0);
    gMenuCallback = HandleLilycoveMenuInput;
    return 0;
}

static u8 OpenLadyMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_LadyQuiz, {.u8_void = NULL}},
        {gDebugText_LadyFavor, {.u8_void = NULL}},
        {gDebugText_LadyContest, {.u8_void = NULL}},
        {gDebugText_LadyFlagOff, {.u8_void = NULL}},
    };

    DebugMenu_DestroyWindow();
    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);

    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);

    gMenuCallback = SelectLady;
    return 0;
}

static u8 SelectLady(void)
{
    s8 input;

    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }

    if (input == 0)
    {
        return OpenQuizLadyMenu();
    }
    else if (input == 1)
    {
        return OpenFavorLadyMenu();
    }
    else if (input == 2)
    {
        return OpenContestLadyMenu();
    }
    else if (input == LILYCOVE_LADY_CONTEST + 1)
    {
        DebugResetLilycoveLadyState();
    }
    DebugMenu_Exit();
    return 1;
}

static u8 OpenQuizLadyMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_QuizLadyReset, {.u8_void = NULL}},
        {gDebugText_QuizLadyAuthorCheckOff, {.u8_void = NULL}},
        {gDebugText_QuizLadySelectQuestion, {.u8_void = NULL}},
        {gDebugText_QuizLadySelectPrevQuestion, {.u8_void = NULL}},
        {gDebugText_QuizLadyDuplicateCheck, {.u8_void = NULL}},
    };
    DebugMenu_DestroyWindow();
    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);

    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);
    gMenuCallback = SelectQuizLadyAction;
    return 0;
}

static u8 SelectQuizLadyAction(void)
{
    u8 ladyId;
    s8 input;
    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();

        return 1;

    default:
        break;
    }

    if (input == 0)
    {
        DebugSetLilycoveLady(0);
    }
    else if (input == 1)
    {
        DebugDisableQuizAuthorCheck();
    }
    else if (input == 2)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_QUIZ)
            return OpenQuizLadyQuestionInput();
    }
    else if (input == 3)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_QUIZ)
            return OpenQuizLadyPrevQuestionInput();
    }
    else if (input == 4)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_QUIZ)
            return ShowQuizLadyReport();
    }
    DebugMenu_Exit();
    return 1;
}

static u8 InputQuizLadyQuestion(void)
{
    u8 text[3];
    u8 changed = 0;

    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        sQuizQuestion++;
        if (sQuizQuestion >= QUIZ_LADY_QUESTION_COUNT)
            sQuizQuestion = 0;
        changed = 1;
    }
    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        if (sQuizQuestion == 0)
            sQuizQuestion = QUIZ_LADY_QUESTION_COUNT - 1;
        else
            sQuizQuestion--;
        changed = 1;
    }
    if (changed)
    {
        FillWindowPixelBuffer(DebugMenu_GetWindowId(), PIXEL_FILL(1));
        ConvertIntToDecimalStringN(text, sQuizQuestion, STR_CONV_MODE_RIGHT_ALIGN, 2);
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, text, 2, 1, 0, NULL);
    }

    if (gMain.newKeys & A_BUTTON)
    {
        DebugSetQuizLadyQuestion(sQuizQuestion);
        DebugMenu_Exit();
        return 1;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        DebugMenu_Exit();
        return 1;
    }
    return 0;
}

static u8 OpenQuizLadyQuestionInput(void)
{
    u8 windowId;
    u8 text[3];
    DebugMenu_DestroyWindow();
    windowId = DebugMenu_CreateWindow(22, 1, 2, 2);
    sQuizQuestion = DebugGetQuizLadyQuestion();
    FillWindowPixelBuffer(windowId, PIXEL_FILL(1));
    ConvertIntToDecimalStringN(text, sQuizQuestion, STR_CONV_MODE_RIGHT_ALIGN, 2);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, text, 2, 1, 0, NULL);
    gMenuCallback = InputQuizLadyQuestion;
    return 0;
}

static u8 InputQuizLadyPrevQuestion(void)
{
    u8 text[3];
    u8 changed = 0;

    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        sQuizPrevQuestion++;
        if (sQuizPrevQuestion > QUIZ_LADY_QUESTION_COUNT)
            sQuizPrevQuestion = 0;
        changed = 1;
    }
    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        if (sQuizPrevQuestion == 0)
            sQuizPrevQuestion = QUIZ_LADY_QUESTION_COUNT;
        else
            sQuizPrevQuestion--;
        changed = 1;
    }
    if (changed)
    {
        FillWindowPixelBuffer(DebugMenu_GetWindowId(), PIXEL_FILL(1));
        ConvertIntToDecimalStringN(text, sQuizPrevQuestion, STR_CONV_MODE_RIGHT_ALIGN, 2);
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, text, 2, 1, 0, NULL);
    }

    if (gMain.newKeys & A_BUTTON)
    {
        DebugSetQuizLadyPrevQuestion(sQuizPrevQuestion);
        DebugMenu_Exit();
        return 1;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        DebugMenu_Exit();
        return 1;
    }
    return 0;
}

static u8 OpenQuizLadyPrevQuestionInput(void)
{
    u8 windowId;
    u8 text[3];
    DebugMenu_DestroyWindow();
    windowId = DebugMenu_CreateWindow(22, 1, 2, 2);
    sQuizPrevQuestion = DebugGetQuizLadyPrevQuestion();
    FillWindowPixelBuffer(windowId, PIXEL_FILL(1));
    ConvertIntToDecimalStringN(text, sQuizPrevQuestion, STR_CONV_MODE_RIGHT_ALIGN, 2);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, text, 2, 1, 0, NULL);

    gMenuCallback = InputQuizLadyPrevQuestion;
    return 0;
}

static u8 ShowQuizLadyReport(void)
{
    DebugMenu_Exit();
    CreateQuizLadyReportTask();
    LockPlayerFieldControls();
    return 1;
}

static void CreateQuizLadyReportTask(void)
{
    u8 taskId;
    struct LilycoveLadyQuiz *quiz = &gSaveBlock1Ptr->lilycoveLady.quiz;
    taskId = CreateTask(Task_ShowQuizLadyReport, 80);

    gTasks[taskId].data[1] = quiz->debugQuestionChanged;
}

static void Task_ShowQuizLadyReport(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    DrawDialogueFrame(0, FALSE);
    if (gTasks[taskId].data[1] == 1)
    {
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_QuizLadyQuestionChanged, 0, 1, 0, NULL);
    }
    else if (gTasks[taskId].data[1] == 2)
    {
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_QuizLadyTrialsExceeded, 0, 1, 0, NULL);
    }
    else
    {
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_QuizLadyQuestionUnchanged, 0, 1, 0, NULL);
    }
    task->func = Task_WaitReportDismiss;
}

static u8 OpenFavorLadyMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_FavorLadyReset, {.u8_void = NULL}},
        {gDebugText_FavorLadyDetails, {.u8_void = NULL}},
        {gDebugText_FavorLadyNumItemsGiven, {.u8_void = NULL}},
        {gDebugText_FavorLadyFavor, {.u8_void = NULL}},
    };
    DebugMenu_DestroyWindow();

    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);

    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);

    gMenuCallback = SelectFavorLadyAction;
    return 0;
}

static u8 SelectFavorLadyAction(void)
{
    u8 ladyId;
    s8 input;
    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }

    if (input == 0)
    {
        DebugSetLilycoveLady(1);
    }
    else if (input == 1)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_FAVOR)
            return ShowFavorLadyReport();
    }
    else if (input == 2)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_FAVOR)
            return OpenFavorLadyNumItemsGivenInput();
    }
    else if (input == 3)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_FAVOR)
            return OpenFavorLadyFavorMenu();
    }
    DebugMenu_Exit();
    return 1;
}

static u8 ShowFavorLadyReport(void)
{
    DebugMenu_Exit();
    CreateFavorLadyReportTask();
    LockPlayerFieldControls();
    return 1;
}

static void CreateFavorLadyReportTask(void)
{
    u8 taskId;
    struct LilycoveLadyFavor *favor = &gSaveBlock1Ptr->lilycoveLady.favor;
    taskId = CreateTask(Task_ShowFavorLadyReport, 80);

    gTasks[taskId].data[1] = DebugGetFavorLadyNumAcceptedItems();
    gTasks[taskId].data[2] = favor->numItemsGiven;
}

static void PrintFavorLadyCounts(u16 numAccepted, u16 numGiven)
{
    ConvertIntToDecimalStringN(gStringVar1, numAccepted, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 0, 1 + LINE_HEIGHT, 0, NULL);

    ConvertIntToDecimalStringN(gStringVar1, numGiven, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 10 * 8, 1 + LINE_HEIGHT, 0, NULL);
}

static void Task_ShowFavorLadyReport(u8 taskId)
{
    u8 favor[10], item[10];
    struct Task *task = &gTasks[taskId];

    DrawDialogueFrame(0, FALSE);
    DebugBufferFavorLadyRequest(favor);
    DebugBufferFavorLadyBestItem(item);

    AddTextPrinterParameterized(0, FONT_NORMAL, favor, 0, 1, 0, NULL);
    AddTextPrinterParameterized(0, FONT_NORMAL, item, 10 * 8, 1, 0, NULL);

    PrintFavorLadyCounts(task->data[1], task->data[2]);
    task->func = Task_WaitReportDismiss;
}

static void Task_WaitReportDismiss(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (gMain.newKeys & B_BUTTON)
    {
        task->func = Task_EndReport;
        return;
    }
}

static void Task_EndReport(u8 taskId)
{
    ClearDialogWindowAndFrame(0, TRUE);
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
    DebugMenu_Open();
}

static u8 OpenFavorLadyFavorMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_FavorLadySlippery, {.u8_void = NULL}},
        {gDebugText_FavorLadyRoundish, {.u8_void = NULL}},
        {gDebugText_FavorLadyWhamish, {.u8_void = NULL}},
        {gDebugText_FavorLadyShiny, {.u8_void = NULL}},
        {gDebugText_FavorLadySticky, {.u8_void = NULL}},
        {gDebugText_FavorLadyPointy, {.u8_void = NULL}},
    };
    DebugMenu_DestroyWindow();
    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);

    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);

    gMenuCallback = SelectFavorLadyFavor;
    return 0;
}

static u8 SelectFavorLadyFavor(void)
{
    s8 input;
    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }

    if (0 <= input && input <= 5)
        DebugSetFavorLadyFavor(input);
    DebugMenu_Exit();
    return 1;
}

static u8 InputFavorLadyNumItemsGiven(void)
{
    u8 text[3];
    u8 changed = 0;

    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        sNumItemsGiven++;
        if (sNumItemsGiven >= LILYCOVE_LADY_GIFT_THRESHOLD)
            sNumItemsGiven = 0;
        changed = 1;
    }
    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        if (sNumItemsGiven == 0)
            sNumItemsGiven = LILYCOVE_LADY_GIFT_THRESHOLD - 1;
        else
            sNumItemsGiven--;
        changed = 1;
    }
    if (changed)
    {
        FillWindowPixelBuffer(DebugMenu_GetWindowId(), PIXEL_FILL(1));
        ConvertIntToDecimalStringN(text, sNumItemsGiven, STR_CONV_MODE_RIGHT_ALIGN, 2);
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, text, 2, 1, 0, NULL);
    }

    if (gMain.newKeys & A_BUTTON)
    {
        DebugSetFavorLadyNumItemsGiven(sNumItemsGiven);
        DebugMenu_Exit();
        return 1;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        DebugMenu_Exit();
        return 1;
    }
    return 0;
}

static u8 OpenFavorLadyNumItemsGivenInput(void)
{
    u8 text[3];
    DebugMenu_DestroyWindow();
    DebugMenu_CreateWindow(22, 1, 2, 2);
    // Sets the count instead of reading it (GF bug kept)
    DebugSetFavorLadyNumItemsGiven(sNumItemsGiven);
    FillWindowPixelBuffer(DebugMenu_GetWindowId(), PIXEL_FILL(1));
    ConvertIntToDecimalStringN(text, sNumItemsGiven, STR_CONV_MODE_RIGHT_ALIGN, 2);
    AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, text, 2, 1, 0, NULL);
    gMenuCallback = InputFavorLadyNumItemsGiven;
    return 0;
}

static u8 OpenContestLadyMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_ContestLadyReset, {.u8_void = NULL}},
        {gDebugText_ContestLadyDetails, {.u8_void = NULL}},
        {gDebugText_ContestLadyCategory, {.u8_void = NULL}},
        {gDebugText_ContestLadyNumGood, {.u8_void = NULL}},
        {gDebugText_ContestLadyNumOther, {.u8_void = NULL}},
        {gDebugText_ContestLadyTv, {.u8_void = NULL}},
    };
    DebugMenu_DestroyWindow();
    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);

    gMenuCallback = SelectContestLadyAction;
    return 0;
}

static u8 SelectContestLadyAction(void)
{
    u8 ladyId;
    s8 input;
    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }

    if (input == 0)
    {
        DebugSetLilycoveLady(2);
    }
    else if (input == 1)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_CONTEST)
            return ShowContestLadyReport();
    }
    else if (input == 2)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_CONTEST)
            return OpenContestLadyCategoryMenu();
    }
    else if (input == 3)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_CONTEST)
        {
            sCursorPos = input;
            return OpenContestLadyCountInput();
        }
    }
    else if (input == 4)
    {
        ladyId = GetLilycoveLadyId();
        if (ladyId == LILYCOVE_LADY_CONTEST)
        {
            sCursorPos = input;
            return OpenContestLadyCountInput();
        }
    }
    else if (input == 5)
    {
        return OpenContestLadyTvMenu();
    }

    DebugMenu_Exit();
    return 1;
}

static u8 OpenContestLadyCategoryMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_ContestLadyCool, {.u8_void = NULL}},
        {gDebugText_ContestLadyBeauty, {.u8_void = NULL}},
        {gDebugText_ContestLadyCute, {.u8_void = NULL}},
        {gDebugText_ContestLadySmart, {.u8_void = NULL}},
        {gDebugText_ContestLadyTough, {.u8_void = NULL}},
    };

    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    DebugMenu_DestroyWindow();
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);

    gMenuCallback = SelectContestLadyCategory;
    return 0;
}

static u8 SelectContestLadyCategory(void)
{
    s8 input;
    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }

    if (0 <= input && input <= 5)
        DebugSetContestLadyCategory(input);
    DebugMenu_Exit();
    return 1;
}

static u8 ShowContestLadyReport(void)
{
    DebugMenu_Exit();
    CreateContestLadyReportTask();
    LockPlayerFieldControls();
    return 1;
}

static void CreateContestLadyReportTask(void)
{
    u8 taskId;
    struct LilycoveLadyContest *contest = &gSaveBlock1Ptr->lilycoveLady.contest;
    taskId = CreateTask(Task_ShowContestLadyReport, 80);

    gTasks[taskId].data[1] = contest->numGoodPokeblocksGiven;
    gTasks[taskId].data[2] = contest->numOtherPokeblocksGiven;
}

static void PrintContestLadyCounts(u16 numGood, u16 numOther)
{
    ConvertIntToDecimalStringN(gStringVar1, numGood, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 0, 1 + LINE_HEIGHT, 0, NULL);
    ConvertIntToDecimalStringN(gStringVar1, numOther, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 10 * 8, 1 + LINE_HEIGHT, 0, NULL);
}

static void Task_ShowContestLadyReport(u8 taskId)
{
    u8 category[10], playerName[10];
    struct Task *task = &gTasks[taskId];

    DrawDialogueFrame(0, FALSE);
    DebugBufferContestLadyCategory(category);
    AddTextPrinterParameterized(0, FONT_NORMAL, category, 0, 1, 0, NULL);
    BufferContestLadyPlayerName(playerName);
    AddTextPrinterParameterized(0, FONT_NORMAL, playerName, 6 * 8, 1, 0, NULL);
    PrintContestLadyCounts(task->data[1], task->data[2]);
    task->func = Task_WaitReportDismiss;
}

static u8 InputContestLadyCount(void)
{
    u8 text[3];
    u8 changed = 0;

    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        sContestCount++;
        if (sContestCount >= 5)
            sContestCount = 0;
        changed = 1;
    }
    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        if (sContestCount == 0)
            sContestCount = 5 - 1;
        else
            sContestCount--;
        changed = 1;
    }
    if (changed)
    {
        FillWindowPixelBuffer(DebugMenu_GetWindowId(), PIXEL_FILL(1));
        ConvertIntToDecimalStringN(text, sContestCount, STR_CONV_MODE_RIGHT_ALIGN, 2);
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, text, 2, 1, 0, NULL);
    }

    if (gMain.newKeys & A_BUTTON)
    {
        {
            struct LilycoveLadyContest *contest = &gSaveBlock1Ptr->lilycoveLady.contest;
            if (sCursorPos == 3)
                contest->numGoodPokeblocksGiven = sContestCount;
            else
                contest->numOtherPokeblocksGiven = sContestCount;
        }
        DebugMenu_Exit();
        return 1;
    }
    if (gMain.newKeys & B_BUTTON)
    {
        DebugMenu_Exit();
        return 1;
    }
    return 0;
}

static u8 OpenContestLadyCountInput(void)
{
    u8 text[3];
    DebugMenu_DestroyWindow();
    DebugMenu_CreateWindow(22, 1, 2, 2);
    {
        struct LilycoveLadyContest *contest = &gSaveBlock1Ptr->lilycoveLady.contest;
        if (sCursorPos == 3)
            sContestCount = contest->numGoodPokeblocksGiven;
        else
            sContestCount = contest->numOtherPokeblocksGiven;
    }

    FillWindowPixelBuffer(DebugMenu_GetWindowId(), PIXEL_FILL(1));
    ConvertIntToDecimalStringN(text, sContestCount, STR_CONV_MODE_RIGHT_ALIGN, 2);
    AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, text, 2, 1, 0, NULL);
    gMenuCallback = InputContestLadyCount;
    return 0;
}

static u8 OpenContestLadyTvMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_ContestLadyTvCategory, {.u8_void = NULL}},
        {gDebugText_ContestLadyTvResult, {.u8_void = NULL}},
        {gDebugText_ContestLadyTvCreate, {.u8_void = NULL}},
    };
    DebugMenu_DestroyWindow();
    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);

    sTvResult = 1;
    sTvCategory = 0;
    sCursorPos = 0;
    gMenuCallback = HandleContestLadyTvMenuInput;

    return 0;
}

void PrintContestLadyTvField(u8 row)
{
    static const u8 *const sCategoryNames[] =
    {
        gDebugText_ContestLadyTvCool, gDebugText_ContestLadyTvBeauty, gDebugText_ContestLadyTvCute,
        gDebugText_ContestLadyTvSmart, gDebugText_ContestLadyTvTough,
    };

    static const u8 *const sResultNames[] =
    {
        gDebugText_ContestLadyTvLose, gDebugText_ContestLadyTvWin, gDebugText_ContestLadyTvLostBadly,
    };
    static const u8 sClearText[] = _("    ");

    if (row == 0)
    {
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, sCategoryNames[sTvCategory], 8, 1, 0, NULL);
    }
    else if (row == 1)
    {
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, sClearText, 8, 1 + LINE_HEIGHT, 0, NULL);

        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, sResultNames[sTvResult], 8, 1 + LINE_HEIGHT, 0, NULL);
    }
}

static u8 HandleContestLadyTvMenuInput(void)
{
    s8 input;
    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        if (gMain.newKeys & DPAD_LEFT)
        {
            if (sCursorPos == 0)
            {
                if (sTvCategory == 0)
                    sTvCategory = 4;
                else
                    sTvCategory--;
            }
            else if (sCursorPos == 1)
            {
                if (sTvResult == 0)
                    sTvResult = 2;
                else
                    sTvResult--;
            }
            PrintContestLadyTvField(sCursorPos);
        }
        else if (gMain.newKeys & DPAD_RIGHT)
        {
            if (sCursorPos == 0)
            {
                if (sTvCategory == 4)
                    sTvCategory = 0;
                else
                    sTvCategory++;
            }
            else if (sCursorPos == 1)
            {
                if (sTvResult == 2)
                    sTvResult = 0;
                else
                    sTvResult++;
            }
            PrintContestLadyTvField(sCursorPos);
        }
        if (gMain.newKeys & DPAD_DOWN)
        {
            if (sCursorPos == 2)
                sCursorPos = 0;
            else
                sCursorPos++;
        }
        else if (gMain.newKeys & DPAD_UP)
        {
            if (sCursorPos == 0)
                sCursorPos = 2;
            else
                sCursorPos--;
        }

        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }
    if (input == 0 || input == 1)
        return 0;
    if (input == 2)
    {
        DebugSetContestLadyTvCategory(sTvCategory);
        DebugSetContestLadyTvPokeblockState(sTvResult);

        DebugPutContestLadyShowOnTheAir();
    }
    DebugMenu_Exit();
    return 1;
}

static u8 ShowAllocReportFromMenu(void)
{
    ShowAllocReport();
    return 1;
}

static u8 WarpToFrontier(void)
{
    FlagSet(FLAG_SYS_GAME_CLEAR);
    AddBagItem(ITEM_SS_TICKET, 1);
    DebugMenu_Exit();
    SetWarpDestination(MAP_GROUP(MAP_BATTLE_FRONTIER_OUTSIDE_EAST), MAP_NUM(MAP_BATTLE_FRONTIER_OUTSIDE_EAST), WARP_ID_NONE, 16, 16);
    DoWarp();
    ResetInitialPlayerAvatarState();
    return 1;
}

static u8 WaitForRentalFade(void)
{
    if (!UpdatePaletteFade())
    {
        DebugMenu_Exit();
        switch (sRentalMode)
        {
        case RENTAL_MODE_SELECT:
            DoBattleFactorySelectScreen();
            break;
        case RENTAL_MODE_SWAP:
            DoBattleFactorySwapScreen();
            break;
        }
        return 1;
    }
    return 0;
}

static u8 OpenRentalSelect(void)
{
    sRentalMode = RENTAL_MODE_SELECT;
    FadeScreen(FADE_TO_BLACK, 0);
    gMenuCallback = WaitForRentalFade;

    return 0;
}

static u8 OpenRentalSwap(void)
{
    sRentalMode = RENTAL_MODE_SWAP;
    FadeScreen(FADE_TO_BLACK, 0);
    gMenuCallback = WaitForRentalFade;

    return 0;
}

static u8 ShowAllocReport(void)
{
    DebugMenu_Exit();
    CreateAllocReportTask();
    LockPlayerFieldControls();
    return 1;
}

static void CreateAllocReportTask(void)
{
    u8 taskId;
    taskId = CreateTask(Task_ShowAllocReport, 80);
    gTasks[taskId].data[0] = 0;
}

static void Task_ShowAllocReport(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->data[0])
    {
    case 0:
        DrawDialogueFrame(0, TRUE);
        FillWindowPixelBuffer(0, PIXEL_FILL(1));
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_AllocCountTitle, 0, 1, 0, NULL);
        task->data[0]++;
        break;
    case 1:
        ConvertIntToDecimalStringN(gStringVar1, GetAllocCounter(), STR_CONV_MODE_RIGHT_ALIGN, 3);
        AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 0, 1 + LINE_HEIGHT, 0, NULL);
        task->func = Task_WaitReportDismiss;
        task->data[0] = 0;
        break;
    }
}

static u8 SelectApprenticeAction(void)
{
    s8 input;

    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }

    if (input == 0)
    {
        DebugResetPlayerApprentice();
    }
    else if (input == 1)
    {
        DebugInitApprenticeData();
    }
    else if (input == 2)
    {
        DebugMenu_Exit();
        LockPlayerFieldControls();
        CreateTask(Task_DebugApprenticeSchedule, 80);
        return 1;
    }
    else if (input == 3)
    {
        DebugSetApprenticeQuestions();
        DebugMenu_Exit();
        LockPlayerFieldControls();
        CreateTask(Task_DebugApprenticeSchedule, 80);
        return 1;
    }
    else if (input == 4)
    {
        DebugMenu_Exit();
        LockPlayerFieldControls();
        CreateTask(Task_DebugApprenticeSaved, 80);
        return 1;
    }
    else if (input == 5)
    {
        DebugMenu_Exit();
        LockPlayerFieldControls();
        CreateTask(Task_DebugApprenticeDayFlag, 80);
        return 1;
    }
    else if (input == 6)
    {
        DebugMenu_Exit();
        LockPlayerFieldControls();
        CreateTask(Task_DebugApprenticeWritePtr, 80);
        return 1;
    }
    else if (input == 7)
    {
        DebugMenu_Exit();
        LockPlayerFieldControls();
        CreateTask(Task_DebugApprenticeQuestionCount, 80);
        return 1;
    }
    else if (input == 8)
    {
        DebugMenu_Exit();
        LockPlayerFieldControls();
        CreateTask(Task_DebugApprenticeNo, 80);
        return 1;
    }

    DebugMenu_Exit();
    return 1;
}

static u8 OpenApprenticeMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_ApprenticeNext, {.u8_void = NULL}},
        {gDebugText_ApprenticeInit, {.u8_void = NULL}},
        {gDebugText_ApprenticeCheckSchedule, {.u8_void = NULL}},
        {gDebugText_ApprenticeMakeSchedule, {.u8_void = NULL}},
        {gDebugText_ApprenticeCheck, {.u8_void = NULL}},
        {gDebugText_ApprenticeTimeFlag, {.u8_void = NULL}},
        {gDebugText_ApprenticeWritePtr, {.u8_void = NULL}},
        {gDebugText_ApprenticeQuestion, {.u8_void = NULL}},
        {gDebugText_ApprenticeNumber, {.u8_void = NULL}},
    };

    DebugMenu_DestroyWindow();
    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);

    gMenuCallback = SelectApprenticeAction;
    return 0;
}

static u8 SetPoison(void)
{
    u32 status;

    status = STATUS1_POISON;

    SetMonData(&gPlayerParty[0], MON_DATA_STATUS, (u8 *)&status);
    SetMonData(&gPlayerParty[1], MON_DATA_STATUS, (u8 *)&status);
    SetMonData(&gPlayerParty[2], MON_DATA_STATUS, (u8 *)&status);
    DebugMenu_Exit();
    return 1;
}

static u8 CloseUnusedEntry(void)
{
    DebugMenu_Exit();
    return 1;
}

static u8 OpenTransitionMenu(void)
{
    u8 windowId;
    s32 width;
    static const struct MenuAction sItems[] =
    {
        {gDebugText_TransitionFrontier0, {.u8_void = NULL}},
        {gDebugText_TransitionFrontier1, {.u8_void = NULL}},
        {gDebugText_TransitionFrontier2, {.u8_void = NULL}},
        {gDebugText_TransitionFrontier3, {.u8_void = NULL}},
        {gDebugText_TransitionFrontier4, {.u8_void = NULL}},
        {gDebugText_TransitionEffect, {.u8_void = NULL}},
    };

    DebugMenu_DestroyWindow();
    width = GetMaxWidthInMenuTable(sItems, ARRAY_COUNT(sItems));
    windowId = DebugMenu_CreateWindow(1, 1, width, ARRAY_COUNT(sItems) * 2);
    SetStandardWindowBorderStyle(windowId, FALSE);
    PrintMenuTable(windowId, ARRAY_COUNT(sItems), sItems);
    CopyWindowToVram(windowId, COPYWIN_FULL);

    InitMenuInUpperLeftCornerNormal(windowId, ARRAY_COUNT(sItems), 0);

    gMenuCallback = SelectTransition;
    return 0;
}

static u8 SelectTransition(void)
{
    s8 input;

    input = Menu_ProcessInput();
    switch (input)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }

    if (input == 0)
        TestBattleTransition(B_TRANSITION_FRONTIER_LOGO_WIGGLE);
    else if (input == 1)
        TestBattleTransition(B_TRANSITION_FRONTIER_LOGO_WAVE);
    else if (input == 2)
        TestBattleTransition(B_TRANSITION_FRONTIER_SQUARES);
    else if (input == 3)
        TestBattleTransition(B_TRANSITION_FRONTIER_SQUARES_SCROLL);
    else if (input == 4)
        TestBattleTransition(B_TRANSITION_FRONTIER_SQUARES_SPIRAL);
    else if (input == 5)
        TestBattleTransition(28);

    DebugMenu_Exit();
    return 1;
}

#endif // DEBUG
