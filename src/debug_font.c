#ifdef DEBUG

#include "global.h"
#include "debug_menu_internal.h"
#include "event_object_lock.h"
#include "menu.h"
#include "script.h"
#include "task.h"
#include "window.h"

static void Task_HandleFontMenu(u8 taskId);
static void RemoveFontTestWindow(u8 windowId);
static void CloseFontTest(u8 taskId);
static void ViewFont6x15(u8 taskId);
static void ViewFont6x14(u8 taskId);
static void ViewFont5x15(u8 taskId);
static void ViewFont5x12(u8 taskId);
static void ViewFont5x8(u8 taskId);
static void Task_HandleFontSamples(u8 taskId);
static void CloseFontSamples(u8 taskId);

static const struct WindowTemplate sFontTestWindowTemplate = {
    .bg = 0,
    .tilemapLeft = 1,
    .tilemapTop = 1,
    .width = 28,
    .height = 18,
    .paletteNum = 15,
    .baseBlock = 8,
};

static u8 sFontTestWindowId;

static const u8 sText_Font6x15[] = _(" 6×15");
static const u8 sText_Font6x14[] = _(" 6×14");
static const u8 sText_Font5x15[] = _(" 5×15");
static const u8 sText_Font5x12[] = _(" 5×12");
static const u8 sText_Font5x8[] = _(" 5×8");

static const struct MenuAction sFontTestActions[] = {
    {sText_Font6x15, {.void_u8 = ViewFont6x15}},
    {sText_Font6x14, {.void_u8 = ViewFont6x14}},
    {sText_Font5x15, {.void_u8 = ViewFont5x15}},
    {sText_Font5x12, {.void_u8 = ViewFont5x12}},
    {sText_Font5x8, {.void_u8 = ViewFont5x8}},
};

void DebugFontTest_Init(void)
{
    CreateTask(Task_HandleFontMenu, 8);
    sFontTestWindowId = AddWindow(&sFontTestWindowTemplate);
    SetStandardWindowBorderStyle(sFontTestWindowId, FALSE);
    PrintMenuActionTextsAtTop(sFontTestWindowId, FONT_NORMAL, 16, ARRAY_COUNT(sFontTestActions), sFontTestActions);
    InitMenuDefaultCursorHeight(sFontTestWindowId, FONT_NORMAL, 0, 0, ARRAY_COUNT(sFontTestActions), 0);
    PutWindowTilemap(sFontTestWindowId);
    CopyWindowToVram(sFontTestWindowId, COPYWIN_FULL);
}

static void Task_HandleFontMenu(u8 taskId)
{
    s8 num = Menu_ProcessInput();

    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveFontTestWindow(sFontTestWindowId);
        CloseFontTest(taskId);
        return;
    default:
        break;
    }
    gTasks[taskId].func = sFontTestActions[num].func.void_u8;
}

static void RemoveFontTestWindow(u8 windowId)
{
    ClearStdWindowAndFrameToTransparent(windowId, TRUE);
    RemoveWindow(windowId);
}

static void CloseFontTest(u8 taskId)
{
    DestroyTask(taskId);
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

static const u8 sText_SampleUpper[] = _(" ABCDEFGHIJKLMNOPQRSTUVWXYZ");
static const u8 sText_SampleLower[] = _(" abcdefghijklmnopqrstuvwxyz");
static const u8 sText_SampleEuroUpper[] = _(" ÀÁÂÄÇÈÉÊËÌÍÎÏÒÓÔÖŒÙÚÛÜÑßºª{SUPER_RE}{SUPER_ER}{SUPER_E}");
static const u8 sText_SampleEuroLower[] = _(" àáâäçèéêëìíîïòóôöœùúûüñ");
static const u8 sText_SampleSentence1[] = _(" POKé DUDE: The speedier of the");
static const u8 sText_SampleSentence2[] = _(" battlers gets to attack first.");
static const u8 sText_SampleNumbers[] = _(" 0123456789  10.000  4.500");
// The two spacers in the original font test have different character codes.
static const u8 sText_SampleSymbols[] = _(" {PKMN}{0x7D}{POKEBLOCK}{UNK_SPACER}{LV} {NO}");
static const u8 sText_SampleSpecies[] = _(" HUMAN SHAPE POKéON TYPHLOSION");

static const struct MenuAction sFontSampleLines[] = {
    {sText_SampleUpper, {.void_u8 = CloseFontSamples}},
    {sText_SampleLower, {.void_u8 = CloseFontSamples}},
    {sText_SampleNumbers, {.void_u8 = CloseFontSamples}},
    {sText_SampleSpecies, {.void_u8 = CloseFontSamples}},
    {sText_SampleSentence1, {.void_u8 = CloseFontSamples}},
    {sText_SampleSentence2, {.void_u8 = CloseFontSamples}},
    {sText_SampleSymbols, {.void_u8 = CloseFontSamples}},
    {sText_SampleEuroUpper, {.void_u8 = CloseFontSamples}},
    {sText_SampleEuroLower, {.void_u8 = CloseFontSamples}},
};

static void ViewFont6x15(u8 taskId)
{
    FillWindowPixelRect(sFontTestWindowId, PIXEL_FILL(1), 0, 0, 8 * 28, 8 * 18);
    PrintMenuActionTextsAtTop(sFontTestWindowId, FONT_NORMAL, 16, ARRAY_COUNT(sFontSampleLines), sFontSampleLines);
    InitMenuDefaultCursorHeight(sFontTestWindowId, FONT_NORMAL, 0, 0, ARRAY_COUNT(sFontSampleLines), 0);
    gTasks[taskId].func = Task_HandleFontSamples;
}

static void ViewFont6x14(u8 taskId)
{
    FillWindowPixelRect(sFontTestWindowId, PIXEL_FILL(1), 0, 0, 8 * 28, 8 * 18);
    PrintMenuActionTextsAtTop(sFontTestWindowId, FONT_SHORT, 16, ARRAY_COUNT(sFontSampleLines), sFontSampleLines);
    InitMenuDefaultCursorHeight(sFontTestWindowId, FONT_SHORT, 0, 0, ARRAY_COUNT(sFontSampleLines), 0);
    gTasks[taskId].func = Task_HandleFontSamples;
}

static void ViewFont5x15(u8 taskId)
{
    FillWindowPixelRect(sFontTestWindowId, PIXEL_FILL(1), 0, 0, 8 * 28, 8 * 18);
    PrintMenuActionTextsAtTop(sFontTestWindowId, FONT_NARROW, 16, ARRAY_COUNT(sFontSampleLines), sFontSampleLines);
    InitMenuDefaultCursorHeight(sFontTestWindowId, FONT_NARROW, 0, 0, ARRAY_COUNT(sFontSampleLines), 0);
    gTasks[taskId].func = Task_HandleFontSamples;
}

static void ViewFont5x12(u8 taskId)
{
    FillWindowPixelRect(sFontTestWindowId, PIXEL_FILL(1), 0, 0, 8 * 28, 8 * 18);
    PrintMenuActionTextsAtTop(sFontTestWindowId, FONT_SMALL, 16, ARRAY_COUNT(sFontSampleLines), sFontSampleLines);
    InitMenuDefaultCursorHeight(sFontTestWindowId, FONT_SMALL, 0, 0, ARRAY_COUNT(sFontSampleLines), 0);
    gTasks[taskId].func = Task_HandleFontSamples;
}

static void ViewFont5x8(u8 taskId)
{
    FillWindowPixelRect(sFontTestWindowId, PIXEL_FILL(1), 0, 0, 8 * 28, 8 * 18);
    PrintMenuActionTextsAtTop(sFontTestWindowId, FONT_SMALL_NARROW, 16, ARRAY_COUNT(sFontSampleLines), sFontSampleLines);
    InitMenuDefaultCursorHeight(sFontTestWindowId, FONT_SMALL_NARROW, 0, 0, ARRAY_COUNT(sFontSampleLines), 0);
    gTasks[taskId].func = Task_HandleFontSamples;
}

static void Task_HandleFontSamples(u8 taskId)
{
    s8 num = Menu_ProcessInput();

    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveFontTestWindow(sFontTestWindowId);
        CloseFontTest(taskId);
        return;
    default:
        break;
    }
    return;
}

static void CloseFontSamples(u8 taskId)
{
    RemoveFontTestWindow(sFontTestWindowId);
    CloseFontTest(taskId);
}

#endif
