#ifdef DEBUG

#include "global.h"
#include "debug_menu.h"
#include "debug_message.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "event_scripts.h"
#include "menu.h"
#include "script.h"
#include "task.h"
#include "window.h"
#include "constants/vars.h"

static void EventMenu_Dummy(void);

void InitDebugEventMenu(void);
static void Task_EventMenu(u8 taskId);
static void EventMenu_RemoveWindow(u8 windowId);
static void EventMenu_End(u8 taskId);

static void OpenEventPage1(u8 taskId);
static void Task_EventPage1(u8 taskId);

static void SetGameClear(u8 taskId);
static void GiveCoinCase(u8 taskId);
static void SetMaxCoins(u8 taskId);
static void GiveSSTicket(u8 taskId);
static void SetUpKyogreEncounter(u8 taskId);
static void SetUpRayquazaEncounter(u8 taskId);
static void SetUpSpaceCenterBattle(u8 taskId);
static void FillItems(u8 taskId);
static void FillDecorations(u8 taskId);

static void OpenEventPage2(u8 taskId);
static void Task_EventPage2(u8 taskId);

static void GiveAllBadges(u8 taskId);
static void SetAfterKyogre(u8 taskId);

static void OpenTrickHouseMenu(u8 taskId);
static void Task_TrickHouseMenu(u8 taskId);

static void OpenTrickHouseLevelMenu(u8 taskId);
static void Task_TrickHouseLevelMenu(u8 taskId);

static void OpenTrickMasterMenu(u8 taskId);
static void Task_TrickMasterMenu(u8 taskId);

#define EVENT_WIN_CHR (8)
#define EVENT_WIN_PAL (15)

#define EVENT_WIN_X (0 + 1)
#define EVENT_WIN_Y (0 + 1)
#define EVENT_WIN_SX (18)
#define EVENT_WIN_SY (18)
#define EVENT_WIN_CHR_SIZE (EVENT_WIN_SX * EVENT_WIN_SY)

static const struct WindowTemplate sEventMenuWindowTemplate =
{
    0,
    EVENT_WIN_X, EVENT_WIN_Y,
    EVENT_WIN_SX, EVENT_WIN_SY,
    EVENT_WIN_PAL,
    EVENT_WIN_CHR,
};

static u8 sEventMenuWindowId;

static const struct MenuAction sEventMenuActions[] =
{
    {gDebugText_EventPage1, {.void_u8 = OpenEventPage1}},
    {gDebugText_EventPage2, {.void_u8 = OpenEventPage2}},
    {gDebugText_EventTrickHouse, {.void_u8 = OpenTrickHouseMenu}},
};

#define EVENT_MENU_MAX ARRAY_COUNT(sEventMenuActions)

void InitDebugEventMenu(void)
{
    CreateTask(Task_EventMenu, 8);

    sEventMenuWindowId = (u8)AddWindow(&sEventMenuWindowTemplate);

    DrawStdWindowFrame(sEventMenuWindowId, FALSE);

    PrintMenuTable(sEventMenuWindowId, EVENT_MENU_MAX, sEventMenuActions);
    InitMenuInUpperLeftCornerNormal(sEventMenuWindowId, EVENT_MENU_MAX, 0);

    PutWindowTilemap(sEventMenuWindowId);
    CopyWindowToVram(sEventMenuWindowId, COPYWIN_FULL);
}

static void Task_EventMenu(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        EventMenu_RemoveWindow(sEventMenuWindowId);
        EventMenu_End(taskId);
        return;
    default:
        break;
    }

    gTasks[taskId].func = sEventMenuActions[num].func.void_u8;
    return;
}

static void EventMenu_RemoveWindow(u8 windowId)
{
    ClearStdWindowAndFrameToTransparent(windowId, TRUE);
    RemoveWindow(windowId);
    return;
}

void EventMenu_End(u8 taskId)
{
    DestroyTask(taskId);
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    return;
}

static const struct MenuAction sEventPage1Actions[] =
{
    {gDebugText_EventTrickHouseCleared, {.void_u8 = SetGameClear}},
    {gDebugText_EventCoinCase, {.void_u8 = GiveCoinCase}},
    {gDebugText_EventMaxCoins, {.void_u8 = SetMaxCoins}},
    {gDebugText_EventBoardFerry, {.void_u8 = GiveSSTicket}},
    {gDebugText_EventKyogre, {.void_u8 = SetUpKyogreEncounter}},
    {gDebugText_EventRayquaza, {.void_u8 = SetUpRayquazaEncounter}},
    {gDebugText_EventSpaceCenterBattle, {.void_u8 = SetUpSpaceCenterBattle}},
    {gDebugText_EventFillItems, {.void_u8 = FillItems}},
    {gDebugText_EventFillDecorations, {.void_u8 = FillDecorations}},
};

#define EVENT_1_MAX ARRAY_COUNT(sEventPage1Actions)

static void OpenEventPage1(u8 taskId)
{
    FillWindowPixelRect(sEventMenuWindowId, PIXEL_FILL(1), 0, 0, 8 * EVENT_WIN_SX, 8 * EVENT_WIN_SY);
    PrintMenuTable(sEventMenuWindowId, EVENT_1_MAX, sEventPage1Actions);
    InitMenuInUpperLeftCornerNormal(sEventMenuWindowId, EVENT_1_MAX, 0);
    gTasks[taskId].func = Task_EventPage1;
}

static void Task_EventPage1(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        EventMenu_RemoveWindow(sEventMenuWindowId);
        EventMenu_End(taskId);
        return;
    default:
        break;
    }

    gTasks[taskId].func = sEventPage1Actions[num].func.void_u8;
    return;
}

static void SetGameClear(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_GameClear);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void GiveCoinCase(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_CoinCase);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void SetMaxCoins(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_MaxCoins);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void GiveSSTicket(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_SSTicket);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void SetUpKyogreEncounter(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_EncounterKyogre);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void SetUpRayquazaEncounter(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_EncounterRayquaza);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void SetUpSpaceCenterBattle(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_SpaceCenterBattle);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void FillItems(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_FillItems);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void FillDecorations(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_FillDecorations);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static const struct MenuAction sEventPage2Actions[] =
{
    {gDebugText_EventAllBadges, {.void_u8 = GiveAllBadges}},
    {gDebugText_EventAfterKyogre, {.void_u8 = SetAfterKyogre}},
};

#define EVENT_2_MAX ARRAY_COUNT(sEventPage2Actions)

static void OpenEventPage2(u8 taskId)
{
    FillWindowPixelRect(sEventMenuWindowId, PIXEL_FILL(1), 0, 0, 8 * EVENT_WIN_SX, 8 * EVENT_WIN_SY);
    PrintMenuTable(sEventMenuWindowId, EVENT_2_MAX, sEventPage2Actions);
    InitMenuInUpperLeftCornerNormal(sEventMenuWindowId, EVENT_2_MAX, 0);
    gTasks[taskId].func = Task_EventPage2;
}

static void Task_EventPage2(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        EventMenu_RemoveWindow(sEventMenuWindowId);
        EventMenu_End(taskId);
        return;
    default:
        break;
    }

    gTasks[taskId].func = sEventPage2Actions[num].func.void_u8;
    return;
}

static void GiveAllBadges(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_AllBadges);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void SetAfterKyogre(u8 taskId)
{
    ScriptContext_SetupScript(Debug_EventScript_AfterKyogre);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static const struct MenuAction sTrickHouseActions[] =
{
    {gDebugText_EventTrickHouseLevel, {.void_u8 = OpenTrickHouseLevelMenu}},
    {gDebugText_EventTrickMaster, {.void_u8 = OpenTrickMasterMenu}},
};

#define TRICK_HOUSE_MAX ARRAY_COUNT(sTrickHouseActions)

static void OpenTrickHouseMenu(u8 taskId)
{
    FillWindowPixelRect(sEventMenuWindowId, PIXEL_FILL(1), 0, 0, 8 * EVENT_WIN_SX, 8 * EVENT_WIN_SY);
    PrintMenuTable(sEventMenuWindowId, TRICK_HOUSE_MAX, sTrickHouseActions);
    InitMenuInUpperLeftCornerNormal(sEventMenuWindowId, TRICK_HOUSE_MAX, 0);
    gTasks[taskId].func = Task_TrickHouseMenu;
}

static void Task_TrickHouseMenu(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        EventMenu_RemoveWindow(sEventMenuWindowId);
        EventMenu_End(taskId);
        return;
    default:
        break;
    }

    gTasks[taskId].func = sTrickHouseActions[num].func.void_u8;
    return;
}

static const struct MenuAction sTrickHouseLevelActions[] =
{
    {gDebugText_EventTrickHouseScene1, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickHouseScene2, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickHouseScene3, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickHouseScene4, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickHouseScene5, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickHouseScene6, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickHouseScene7, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickHouseScene8, {.void_void = EventMenu_Dummy}},
};

#define TRICK_HOUSE_LEVEL_MAX ARRAY_COUNT(sTrickHouseLevelActions)

static void OpenTrickHouseLevelMenu(u8 taskId)
{
    FillWindowPixelRect(sEventMenuWindowId, PIXEL_FILL(1), 0, 0, 8 * EVENT_WIN_SX, 8 * EVENT_WIN_SY);
    PrintMenuTable(sEventMenuWindowId, TRICK_HOUSE_LEVEL_MAX, sTrickHouseLevelActions);
    InitMenuInUpperLeftCornerNormal(sEventMenuWindowId, TRICK_HOUSE_LEVEL_MAX, VarGet(VAR_TRICK_HOUSE_LEVEL));
    gTasks[taskId].func = Task_TrickHouseLevelMenu;
}

static void Task_TrickHouseLevelMenu(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();

    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        EventMenu_RemoveWindow(sEventMenuWindowId);
        EventMenu_End(taskId);
        return;

    default:
        break;
    }

    VarSet(VAR_TRICK_HOUSE_LEVEL, num);

    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static const struct MenuAction sTrickMasterActions[] =
{
    {gDebugText_EventTrickMasterHiding, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickMasterInHouse, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickMasterPrizeGiven, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickMasterDevising, {.void_void = EventMenu_Dummy}},
    {gDebugText_EventTrickMasterLeft, {.void_void = EventMenu_Dummy}},
};

#define TRICK_MASTER_MAX ARRAY_COUNT(sTrickMasterActions)

static void OpenTrickMasterMenu(u8 taskId)
{
    FillWindowPixelRect(sEventMenuWindowId, PIXEL_FILL(1), 0, 0, 8 * EVENT_WIN_SX, 8 * EVENT_WIN_SY);
    PrintMenuTable(sEventMenuWindowId, TRICK_MASTER_MAX, sTrickMasterActions);
    InitMenuInUpperLeftCornerNormal(sEventMenuWindowId, TRICK_MASTER_MAX, VarGet(VAR_TRICK_HOUSE_ENTRANCE_STATE));
    gTasks[taskId].func = Task_TrickMasterMenu;
}

static void Task_TrickMasterMenu(u8 taskId)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        EventMenu_RemoveWindow(sEventMenuWindowId);
        EventMenu_End(taskId);
        return;
    default:
        break;
    }

    VarSet(VAR_TRICK_HOUSE_ENTRANCE_STATE, num);
    EventMenu_RemoveWindow(sEventMenuWindowId);
    EventMenu_End(taskId);
    return;
}

static void EventMenu_Dummy(void)
{
}

#endif // DEBUG
