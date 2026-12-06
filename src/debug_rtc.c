#ifdef DEBUG
#include "global.h"
#include "bg.h"
#include "debug_menu.h"
#include "debug_message.h"
#include "gpu_regs.h"
#include "m4a.h"
#include "main.h"
#include "menu.h"
#include "palette.h"
#include "rtc.h"
#include "scanline_effect.h"
#include "sprite.h"
#include "string_util.h"
#include "trainer_pokemon_sprites.h"
#include "window.h"
#include "constants/characters.h"
#include "constants/songs.h"
static void CB2_DebugRtc(void);
static void Task_InitDebugRtc(u8 id);
static void Task_DrawDebugRtc(u8 id);
static void Task_DebugRtcInput(u8 id);
static void Task_ExitDebugRtc(u8 id);
static void PrintRtcDebugMessage(u8 index, const u8 *msg, int x, int y);
static bool32 RtcUpdate(u8 taskid);
static void PutRtcValue(u8 index, u8 param);
static void DrawRtcDebugCursor(u8 index, u8 taskId);
static void InitRtcDebugVram(void);
static void InitRtcDebugWindow(void);
static void InitRtcDebugRegisters(void);
static void InitRtcDebugScroll(void);
static void OpenRtcDebugWindow(u8 index);
static void CloseRtcDebugWindow(u8 index);
enum
{
    CSR_NOW = 1,
    CSR_BEFORE = 2,
    BEFORE_SEC = 3,
};

enum
{
    RTC_CSR_YPOS,
    RTC_YPOS = 1,
    RTC_XPOS_YEAR = 4,
    RTC_XPOS_MONTH = RTC_XPOS_YEAR + 3,
    RTC_XPOS_DAY = RTC_XPOS_MONTH + 3,
    RTC_XPOS_HOUR = RTC_XPOS_DAY + 3,
    RTC_XPOS_MIN = RTC_XPOS_HOUR + 3,
    RTC_XPOS_SEC = RTC_XPOS_MIN + 3,
};

struct RtcControl
{
    u8 xpos;
    u8 ypos;
    u8 param;
};

static const struct RtcControl sRtcControls[] = {
    {RTC_XPOS_YEAR, RTC_YPOS, DEBUG_RTC_YEAR},  {RTC_XPOS_MONTH, RTC_YPOS, DEBUG_RTC_MONTH},
    {RTC_XPOS_DAY, RTC_YPOS, DEBUG_RTC_DAY},    {RTC_XPOS_HOUR, RTC_YPOS, DEBUG_RTC_HOUR},
    {RTC_XPOS_MIN, RTC_YPOS, DEBUG_RTC_MINUTE}, {RTC_XPOS_SEC, RTC_YPOS, DEBUG_RTC_SECOND}};
#define RTC_CSR_MAX ARRAY_COUNT(sRtcControls)
#define RTC_TITLE_PX (1)
#define RTC_TITLE_PY (1)
#define RTC_TITLE_SX (28)
#define RTC_TITLE_SY (8)
#define RTC_TITLE_PAL (15)
#define RTC_TITLE_CHR (0x280 / 0x20)
#define RTC_TITLE_SIZE (RTC_TITLE_SX * RTC_TITLE_SY)
#define RTC_VAL_PX (1)
#define RTC_VAL_PY (12)
#define RTC_VAL_SX (28)
#define RTC_VAL_SY (4)
#define RTC_VAL_PAL (15)
#define RTC_VAL_CHR (RTC_TITLE_CHR + RTC_TITLE_SIZE)
#define RTC_VAL_SIZE (RTC_VAL_SX * RTC_VAL_SY)
enum
{
    RTC_TITLE_INDEX,
    RTC_VAL_INDEX,
    RTC_INDEX_MAX,
};

#define RTC_FONT_SIZE_X (9)
#define RTC_FONT_SPC_X (1)
#define RTC_MSG_SIZE_X (RTC_FONT_SIZE_X + RTC_FONT_SPC_X)
#define RTC_FONT_SIZE_Y (12)
#define RTC_FONT_SPC_Y (2)
#define RTC_MSG_SIZE_Y (RTC_FONT_SIZE_Y + RTC_FONT_SPC_Y)
static const struct BgTemplate sRtcDebugBgTemplates[] = {
    {.bg = 0, .mapBaseIndex = 31},
};

static const struct WindowTemplate sRtcDebugWindowTemplates[] = {
    {0, RTC_TITLE_PX, RTC_TITLE_PY, RTC_TITLE_SX, RTC_TITLE_SY, RTC_TITLE_PAL, RTC_TITLE_CHR},
    {0, RTC_VAL_PX, RTC_VAL_PY, RTC_VAL_SX, RTC_VAL_SY, RTC_VAL_PAL, RTC_VAL_CHR},
    DUMMY_WIN_TEMPLATE,
};

static void CB2_DebugRtc(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCB_DebugRtc(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

void CB2_InitDebugRtc(void)
{
    u8 taskID;
    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        InitRtcDebugVram();
        gMain.state++;
        break;
    case 1:
        InitRtcDebugWindow();
        gMain.state++;
        break;
    case 2:
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(DISPCNT_MODE_0, sRtcDebugBgTemplates, ARRAY_COUNT(sRtcDebugBgTemplates));
        InitRtcDebugScroll();
        gMain.state++;
        break;
    case 3:
        gMain.state++;
        break;
    case 4:
        if (IsDma3ManagerBusyWithBgCopy() == 1)
        {
            return;
        }
        ShowBg(0);
        gMain.state++;
        break;
    case 5:
        InitWindows(sRtcDebugWindowTemplates);
        DeactivateAllTextPrinters();
        LoadMessageBoxAndBorderGfx();
        gMain.state++;
        break;
    case 6:
        BeginNormalPaletteFade(0xffffffff, 0, 16, 0, 0);
        gMain.state++;
        break;
    case 7:
        InitRtcDebugRegisters();
        EnableInterrupts(INTR_FLAG_VBLANK);
        SetVBlankCallback(VBlankCB_DebugRtc);
        SetMainCallback2(CB2_DebugRtc);
        taskID = CreateTask(Task_InitDebugRtc, 0);
        gTasks[taskID].data[CSR_NOW] = 0;
        gTasks[taskID].data[CSR_BEFORE] = 0;
        gTasks[taskID].data[BEFORE_SEC] = -1;
        m4aSoundInit();
        gMain.state = 0;
        return;
    }
}

static void Task_InitDebugRtc(u8 id)
{
    if (gPaletteFade.active == FALSE)
    {
        SetStandardWindowBorderStyle(RTC_TITLE_INDEX, FALSE);
        PrintRtcDebugMessage(RTC_TITLE_INDEX, gDebugText_RtcTitle, 0, 0);
        PrintRtcDebugMessage(RTC_TITLE_INDEX, gDebugText_RtcChange, 5, 1);
        PrintRtcDebugMessage(RTC_TITLE_INDEX, gDebugText_RtcCursor, 5, 2);
        PrintRtcDebugMessage(RTC_TITLE_INDEX, gDebugText_RtcReset, 5, 3);
        OpenRtcDebugWindow(RTC_TITLE_INDEX);
        SetStandardWindowBorderStyle(RTC_VAL_INDEX, FALSE);
        gStringVar1[0] = CHAR_SLASH;
        gStringVar1[1] = EOS;
        PrintRtcDebugMessage(RTC_VAL_INDEX, gStringVar1, RTC_XPOS_MONTH - 1, RTC_YPOS);
        PrintRtcDebugMessage(RTC_VAL_INDEX, gStringVar1, RTC_XPOS_DAY - 1, RTC_YPOS);
        gStringVar1[0] = CHAR_COLON;
        gStringVar1[1] = EOS;
        PrintRtcDebugMessage(RTC_VAL_INDEX, gStringVar1, RTC_XPOS_MIN - 1, RTC_YPOS);
        PrintRtcDebugMessage(RTC_VAL_INDEX, gStringVar1, RTC_XPOS_SEC - 1, RTC_YPOS);
        OpenRtcDebugWindow(RTC_VAL_INDEX);
        gTasks[id].func = Task_DrawDebugRtc;
    }
}

static void Task_DrawDebugRtc(u8 id)
{
    struct Task *task = &gTasks[id];
    PutRtcValue(RTC_VAL_INDEX, DEBUG_RTC_YEAR);
    PutRtcValue(RTC_VAL_INDEX, DEBUG_RTC_MONTH);
    PutRtcValue(RTC_VAL_INDEX, DEBUG_RTC_DAY);
    PutRtcValue(RTC_VAL_INDEX, DEBUG_RTC_HOUR);
    PutRtcValue(RTC_VAL_INDEX, DEBUG_RTC_MINUTE);
    PutRtcValue(RTC_VAL_INDEX, DEBUG_RTC_SECOND);
    DrawRtcDebugCursor(RTC_VAL_INDEX, id);
    OpenRtcDebugWindow(RTC_VAL_INDEX);
    task->func = Task_DebugRtcInput;
}

static bool32 HandleRtcDebugInput(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    s16 *wk = task->data;
    if (gMain.newKeys & B_BUTTON)
    {
        m4aSongNumStart(SE_SELECT);
        BeginNormalPaletteFade(0xffffffff, 0, 0, 16, 0);
        task->func = Task_ExitDebugRtc;
        return FALSE;
    }
    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        DebugRtcControl(DEBUG_RTC_INC, sRtcControls[wk[CSR_NOW]].param);
        return TRUE;
    }
    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        DebugRtcControl(DEBUG_RTC_DEC, sRtcControls[wk[CSR_NOW]].param);
        return TRUE;
    }
    if (gMain.newAndRepeatedKeys & DPAD_RIGHT)
    {
        wk[CSR_NOW]++;
        if (wk[CSR_NOW] >= RTC_CSR_MAX)
        {
            wk[CSR_NOW] = 0;
        }
        return TRUE;
    }
    if (gMain.newAndRepeatedKeys & DPAD_LEFT)
    {
        wk[CSR_NOW]--;
        if (wk[CSR_NOW] < 0)
        {
            wk[CSR_NOW] = RTC_CSR_MAX - 1;
        }
        return TRUE;
    }
    if (gMain.newKeys & START_BUTTON)
    {
        RtcReset();
        wk[CSR_NOW] = 0;
        return TRUE;
    }
    if (RtcUpdate(taskId))
    {
        return TRUE;
    }
    return FALSE;
}

static void Task_DebugRtcInput(u8 id)
{
    if (HandleRtcDebugInput(id))
    {
        gTasks[id].func = Task_DrawDebugRtc;
    }
}

static void Task_ExitDebugRtc(u8 id)
{
    u8 i;
    if (gPaletteFade.active == FALSE)
    {
        for (i = 0; i < RTC_INDEX_MAX; i++)
        {
            CloseRtcDebugWindow(i);
        }
        DestroyTask(id);
        DoSoftReset();
    }
}

static void InitRtcDebugVram(void)
{
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DmaClear32(3, (void *)OAM, OAM_SIZE);
    DmaClear16(3, (void *)PLTT, PLTT_SIZE);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
}

static void InitRtcDebugWindow(void)
{
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetAllPicSprites();
    ResetPaletteFade();
    FreeAllSpritePalettes();
}

static void InitRtcDebugRegisters(void)
{
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_OBJ_ON);
}

static void InitRtcDebugScroll(void)
{
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    ChangeBgX(1, 0, BG_COORD_SET);
    ChangeBgY(1, 0, BG_COORD_SET);
    ChangeBgX(2, 0, BG_COORD_SET);
    ChangeBgY(2, 0, BG_COORD_SET);
    ChangeBgX(3, 0, BG_COORD_SET);
    ChangeBgY(3, 0, BG_COORD_SET);
}

static void OpenRtcDebugWindow(u8 index)
{
    PutWindowTilemap(index);
    CopyWindowToVram(index, COPYWIN_FULL);
}

static void CloseRtcDebugWindow(u8 index)
{
    FillWindowPixelBuffer(index, 0);
    ClearWindowTilemap(index);
    CopyWindowToVram(index, COPYWIN_GFX);
    RemoveWindow(index);
}

static bool32 RtcUpdate(u8 taskid)
{
    s16 *wk = gTasks[taskid].data;
    u16 sec;
    sec = DebugRtcControl(DEBUG_RTC_READ, DEBUG_RTC_SECOND);
    if (sec != wk[BEFORE_SEC])
    {
        wk[BEFORE_SEC] = sec;
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

static void PrintRtcDebugMessage(u8 index, const u8 *msg, int x, int y)
{
    AddTextPrinterParameterized(index, FONT_NORMAL, msg, RTC_MSG_SIZE_X * x, RTC_MSG_SIZE_Y * y, TEXT_SKIP_DRAW, NULL);
}

static void PutRtcValue(u8 index, u8 param)
{
    const struct RtcControl *dt = &sRtcControls[param];
    int value;
    value = DebugRtcControl(DEBUG_RTC_READ, dt->param);
    ConvertIntToDecimalStringN(gStringVar1, value, STR_CONV_MODE_LEADING_ZEROS, 2);
    PrintRtcDebugMessage(index, gStringVar1, dt->xpos, dt->ypos);
}

static void DrawRtcDebugCursor(u8 index, u8 taskId)
{
    s16 *wk = gTasks[taskId].data;
    static const u8 Blank[] = _("  ");
    static const u8 Cursor[] = _("{DOWN_ARROW_2}");
    PrintRtcDebugMessage(index, Blank, sRtcControls[wk[CSR_BEFORE]].xpos + 1, RTC_CSR_YPOS);
    PrintRtcDebugMessage(index, Cursor, sRtcControls[wk[CSR_NOW]].xpos + 1, RTC_CSR_YPOS);
    wk[CSR_BEFORE] = wk[CSR_NOW];
}

#endif
