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
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "title_screen.h"
#include "trainer_pokemon_sprites.h"
#include "window.h"
#include "constants/battle_anim.h"
#include "constants/characters.h"
#include "constants/songs.h"

void SndTestMain(void);

void SndTestInitTask(u8 id);
void SndTestScreenTask(u8 id);
void SndTestMainTask(u8 id);
void SndTestExitTask(u8 id);

void SndTestLRSwModeInit(u8 id);
void SndTestNewDrvCheckInit2(u8 id);
void SndTestNewDrvCheckMain(u8 id);
static void SndTestNewDrvCheckNum(s8 sw);
static void SndTestNewDrvCheckScreen(void);
static void SNumPut2(s32 no, u16 x, u16 y, u8 digits);
void Task_InitSePanTest(u8 id);
void Task_SePanTest(u8 id);
static void DrawSePanTest(void);
void SndTestInitRecoverTask(u8 id);
void SndTestInitRecoverTask2(u8 id);

static void SndTestMainCursorSet(u8 mode);
static void SNumPut(u16 no, u8 index);
static void SNamePut(const u8 *name, u8 index);
static const u8 *const BGM_NameTable[];
static const u8 *const SE_NameTable[];

static void SndVRAMInit(void);
static void SndUtilityInit(void);
static void SndRegInit(void);
static void InitSoundTestScroll(void);
static void ShowSoundTestWindow(u8 index);
static void RemoveSoundTestWindow(u8 index);

enum
{
    MODE,
    BGM_NUM,
    SE_NUM,
    NOW_BGM,
    NOW_SE,

    LR_SW = 14,
    SEQ = 15,
};

#define L_SW_MODE (0)
#define R_SW_MODE (1)

#define BGM_NUM_START (350 - 1)
#define BGM_NUM_END   (558)
#define SE_NUM_START  (0)
#define SE_NUM_END    (269)

#define FADETEST (0)
#if FADETEST
u8 sFadeTestState;
#endif

EWRAM_DATA u8 SoundHighSpeed = {0};

#define SND_TITLE_PX   (1)
#define SND_TITLE_PY   (1)
#define SND_TITLE_SX   (28)
#define SND_TITLE_SY   (4)
#define SND_TITLE_PAL  (15)
#define SND_TITLE_CHR  (0x280 / 0x20)
#define SND_TITLE_SIZE (SND_TITLE_SX * SND_TITLE_SY)

#define SND_BGM_PX   (1)
#define SND_BGM_PY   (8)
#define SND_BGM_SX   (28)
#define SND_BGM_SY   (4)
#define SND_BGM_PAL  (15)
#define SND_BGM_CHR  (SND_TITLE_CHR + SND_TITLE_SIZE)
#define SND_BGM_SIZE (SND_BGM_SX * SND_BGM_SY)

#define SND_SE_PX   (1)
#define SND_SE_PY   (15)
#define SND_SE_SX   (28)
#define SND_SE_SY   (4)
#define SND_SE_PAL  (15)
#define SND_SE_CHR  (SND_BGM_CHR + SND_BGM_SIZE)
#define SND_SE_SIZE (SND_SE_SX * SND_SE_SY)

enum
{
    SND_TITLE_INDEX,
    SND_BGM_INDEX,
    SND_SE_INDEX,
    SND_INDEX_MAX,
};

#define SND_FONT_SIZE_X (9)
#define SND_FONT_SPC_X  (1)
#define SND_MSG_SIZE_X  (SND_FONT_SIZE_X + SND_FONT_SPC_X)

#define SND_FONT_SIZE_Y (12)
#define SND_FONT_SPC_Y  (2)
#define SND_MSG_SIZE_Y  (SND_FONT_SIZE_Y + SND_FONT_SPC_Y)

static const struct BgTemplate SndTest_FrameData[] =
{
    {0, 0, 31, 0, 0, 0, 0},
};

static const struct WindowTemplate SndTest_BmpData[] =
{
    {0, SND_TITLE_PX, SND_TITLE_PY, SND_TITLE_SX, SND_TITLE_SY, SND_TITLE_PAL, SND_TITLE_CHR},
    {0, SND_BGM_PX, SND_BGM_PY, SND_BGM_SX, SND_BGM_SY, SND_BGM_PAL, SND_BGM_CHR},
    {0, SND_SE_PX, SND_SE_PY, SND_SE_SX, SND_SE_SY, SND_SE_PAL, SND_SE_CHR},
    DUMMY_WIN_TEMPLATE,
};

void SndTestMain(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VInterFunc(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();

    if (SoundHighSpeed)
    {
        m4aSoundMain();
        m4aSoundMain();
        m4aSoundMain();
    }
}

void SndTestInit(void)
{
    u8 taskID;

    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        SndVRAMInit();
        gMain.state++;
        break;
    case 1:
        SndUtilityInit();
        gMain.state++;
        break;
    case 2:
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(DISPCNT_MODE_0, SndTest_FrameData, ARRAY_COUNT(SndTest_FrameData));
        InitSoundTestScroll();
        gMain.state++;
        break;
    case 3:
        gMain.state++;
        break;
    case 4:
        if (IsDma3ManagerBusyWithBgCopy() == 1)
        {
            return;
        };

        ShowBg(0);
        gMain.state++;
        break;
    case 5:
        InitWindows(SndTest_BmpData);
        DeactivateAllTextPrinters();
        LoadMessageBoxAndBorderGfx();
        gMain.state++;
        break;
    case 6:
        BeginNormalPaletteFade(0xffffffff, 0, 16, 0, 0);
        gMain.state++;
        break;
    case 7:
        SndRegInit();

        SetGpuReg(REG_OFFSET_WININ, 0x1111);
        SetGpuReg(REG_OFFSET_WINOUT, 0x0031);

        SetGpuReg(REG_OFFSET_BLDCNT, 0x00e1);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 7);

        EnableInterrupts(INTR_FLAG_VBLANK);

        SetVBlankCallback(VInterFunc);
        SetMainCallback2(SndTestMain);

        taskID = CreateTask(SndTestInitTask, 0);
        gTasks[taskID].data[MODE] = 0;
        gTasks[taskID].data[BGM_NUM] = 0;
        gTasks[taskID].data[SE_NUM] = 0;
        gTasks[taskID].data[NOW_BGM] = 0;
        gTasks[taskID].data[NOW_SE] = 0;

        SoundHighSpeed = 0;

        m4aSoundInit();

#if FADETEST
        sFadeTestState = 0;
#endif

        gMain.state = 0;
        return;
    };
}

#define SND_LR_STR_X     (SND_MSG_SIZE_X * 10)
#define SND_DRIVER_STR_X (SND_MSG_SIZE_X * 10)

void SndTestInitTask(u8 id)
{
    u8 indexstr1[] = _("BGM");
    u8 indexstr2[] = _("SE ");
    u8 indexstr4[] = _("L…UP R…DOWN");
    u8 indexstr5[] = _("R…DRIVER-TEST");

    if (gPaletteFade.active == FALSE)
    {
        SetStandardWindowBorderStyle(SND_TITLE_INDEX, FALSE);

        AddTextPrinterParameterized(SND_TITLE_INDEX, FONT_NORMAL, gDebugText_SoundTitle,
                                    0, 0, TEXT_SKIP_DRAW, NULL);
        AddTextPrinterParameterized(SND_TITLE_INDEX, FONT_NORMAL, indexstr5,
                                    SND_DRIVER_STR_X, SND_MSG_SIZE_Y, TEXT_SKIP_DRAW, NULL);

        ShowSoundTestWindow(SND_TITLE_INDEX);

        SetStandardWindowBorderStyle(SND_BGM_INDEX, FALSE);

        AddTextPrinterParameterized(SND_BGM_INDEX, FONT_NORMAL, indexstr1,
                                    0, 0, TEXT_SKIP_DRAW, NULL);
        AddTextPrinterParameterized(SND_BGM_INDEX, FONT_NORMAL, indexstr4,
                                    SND_LR_STR_X, 0, TEXT_SKIP_DRAW, NULL);

        ShowSoundTestWindow(SND_BGM_INDEX);

        SetStandardWindowBorderStyle(SND_SE_INDEX, FALSE);

        AddTextPrinterParameterized(SND_SE_INDEX, FONT_NORMAL, indexstr2,
                                    0, 0, TEXT_SKIP_DRAW, NULL);
        AddTextPrinterParameterized(SND_SE_INDEX, FONT_NORMAL, indexstr4,
                                    SND_LR_STR_X, 0, TEXT_SKIP_DRAW, NULL);

        ShowSoundTestWindow(SND_SE_INDEX);

        SetGpuReg(REG_OFFSET_WIN0H, (0 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN0V, (0 * 0x100) + (SND_TITLE_SY + 2) * 8);

        SndTestMainCursorSet(0);

        gTasks[id].func = SndTestScreenTask;
    }
}

void SndTestScreenTask(u8 id)
{
    struct Task *task = &gTasks[id];

    FillWindowPixelRect(SND_BGM_INDEX, 0x11, 0, SND_MSG_SIZE_Y, (SND_BGM_SX * 8), SND_FONT_SIZE_Y);
    SNumPut(task->data[BGM_NUM] + BGM_NUM_START, SND_BGM_INDEX);
    SNamePut((u8 *)BGM_NameTable[task->data[BGM_NUM]], SND_BGM_INDEX);

    FillWindowPixelRect(SND_SE_INDEX, 0x11, 0, SND_MSG_SIZE_Y, (SND_SE_SX * 8), SND_FONT_SIZE_Y);
    SNumPut(task->data[SE_NUM] + SE_NUM_START, SND_SE_INDEX);
    SNamePut((u8 *)SE_NameTable[task->data[SE_NUM]], SND_SE_INDEX);

    task->func = SndTestMainTask;
}

static u8 SndTestMainKeyCheck(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

#if FADETEST
    if (sFadeTestState)
    {
        switch (sFadeTestState)
        {
        case 1:
            m4aSongNumStart(task->data[BGM_NUM] + BGM_NUM_START);
            m4aMPlayImmInit(&gMPlayInfo_BGM);
            m4aMPlayVolumeControl(&gMPlayInfo_BGM, 0xffff, 256 / 256);
            sFadeTestState++;
            break;
        case 2:
            sFadeTestState++;
            m4aMPlayFadeOutTemporarily(&gMPlayInfo_BGM, 2);
            break;
        case 3:
            m4aMPlayFadeIn(&gMPlayInfo_BGM, 4);
            sFadeTestState = 0;
            break;
        }
    }
#endif

    if (gMain.newKeys & R_BUTTON)
    {
        task->data[LR_SW] = R_SW_MODE;
        task->data[SEQ] = 0;
        task->func = SndTestLRSwModeInit;
        return 0;
    }

    if (gMain.newKeys & L_BUTTON)
    {
        task->data[LR_SW] = L_SW_MODE;
        task->data[SEQ] = 0;
        task->func = SndTestLRSwModeInit;
        return 0;
    }

    if (gMain.newKeys & A_BUTTON)
    {
        if (task->data[MODE])
        {
            if (task->data[NOW_SE])
            {
                if (task->data[SE_NUM])
                {
                    m4aSongNumStop(task->data[NOW_SE] + SE_NUM_START);
                    m4aSongNumStart(task->data[SE_NUM] + SE_NUM_START);
                    task->data[NOW_SE] = task->data[SE_NUM];
                }
                else
                {
                    m4aSongNumStop(task->data[NOW_SE] + SE_NUM_START);
                    task->data[NOW_SE] = 0;
                }
            }
            else
            {
                if (task->data[SE_NUM])
                {
                    m4aSongNumStart(task->data[SE_NUM] + SE_NUM_START);
                    task->data[NOW_SE] = task->data[SE_NUM];
                }
            }
        }
        else
        {
            if (task->data[NOW_BGM])
            {
                if (task->data[BGM_NUM])
                {
                    m4aSongNumStop(task->data[NOW_BGM] + BGM_NUM_START);
#if FADETEST
                    sFadeTestState = 1;
#else
                    m4aSongNumStart(task->data[BGM_NUM] + BGM_NUM_START);
#endif
                    task->data[NOW_BGM] = task->data[BGM_NUM];
                }
                else
                {
                    m4aSongNumStop(task->data[NOW_BGM] + BGM_NUM_START);
                    task->data[NOW_BGM] = 0;
                }
            }
            else
            {
                if (task->data[BGM_NUM])
                {
#if FADETEST
                    sFadeTestState = 1;
#else
                    m4aSongNumStart(task->data[BGM_NUM] + BGM_NUM_START);
#endif
                    task->data[NOW_BGM] = task->data[BGM_NUM];
                }
            }
        }

        return 0;
    }

    if (gMain.newKeys & B_BUTTON)
    {
        m4aSongNumStart(SE_SELECT);
        BeginNormalPaletteFade(0xffffffff, 0, 0, 16, 0);
        task->func = SndTestExitTask;
        return 0;
    }

    if ((gMain.newAndRepeatedKeys & DPAD_UP) || (gMain.newAndRepeatedKeys & DPAD_DOWN))
    {
        task->data[MODE] ^= 1;
        SndTestMainCursorSet(task->data[MODE]);
        return 0;
    }

    if (gMain.newAndRepeatedKeys & DPAD_RIGHT)
    {
        if (task->data[MODE])
        {
            if (task->data[SE_NUM] > 0)
            {
                task->data[SE_NUM]--;
            }
            else
            {
                task->data[SE_NUM] = (SE_NUM_END - SE_NUM_START);
            }
        }
        else
        {
            if (task->data[BGM_NUM] > 0)
            {
                task->data[BGM_NUM]--;
            }
            else
            {
                task->data[BGM_NUM] = (BGM_NUM_END - BGM_NUM_START);
            }
        }
        return 1;
    }

    if (gMain.newAndRepeatedKeys & DPAD_LEFT)
    {
        if (task->data[MODE])
        {
            if (task->data[SE_NUM] < (SE_NUM_END - SE_NUM_START))
            {
                task->data[SE_NUM]++;
            }
            else
            {
                task->data[SE_NUM] = 0;
            }
        }
        else
        {
            if (task->data[BGM_NUM] < (BGM_NUM_END - BGM_NUM_START))
            {
                task->data[BGM_NUM]++;
            }
            else
            {
                task->data[BGM_NUM] = 0;
            }
        }
        return 1;
    }

    if (gMain.heldKeys & SELECT_BUTTON)
    {
        SoundHighSpeed = 1;
    }
    else
    {
        SoundHighSpeed = 0;
    }

    return 0;
}

void SndTestMainTask(u8 id)
{
    if (SndTestMainKeyCheck(id))
    {
        gTasks[id].func = SndTestScreenTask;
    }
}

void SndTestExitTask(u8 id)
{
    u8 i;

    if (gPaletteFade.active == FALSE)
    {
        for (i = 0; i < SND_INDEX_MAX; i++)
        {
            RemoveSoundTestWindow(i);
        }

        DestroyTask(id);
        SetMainCallback2(CB2_InitTitleScreen);
    }
}

static void SndTestMainCursorSet(u8 mode)
{
    switch (mode)
    {
    case 0:
        SetGpuReg(REG_OFFSET_WIN1H, (0 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN1V, (56 * 0x100) + 104);
        break;
    case 1:
        SetGpuReg(REG_OFFSET_WIN1H, (0 * 0x100) + 239);
        SetGpuReg(REG_OFFSET_WIN1V, (112 * 0x100) + 160);
        break;
    }
}

static void SNumPut(u16 no, u8 index)
{
    ConvertIntToDecimalStringN(gStringVar1, no, STR_CONV_MODE_RIGHT_ALIGN, 3);
    gStringVar1[3] = CHAR_ELLIPSIS;
    gStringVar1[4] = EOS;

    AddTextPrinterParameterized(index, FONT_NORMAL, gStringVar1, 0, SND_MSG_SIZE_Y, TEXT_SKIP_DRAW, NULL);
    ShowSoundTestWindow(index);
    return;
}

static void SNamePut(const u8 *name, u8 index)
{
    u8 i, numstr[16];

    for (i = 0; i < 16; i++)
    {
        numstr[i] = CHAR_SPACE;
    }

    numstr[15] = EOS;

    i = 0;
    while ((name[i] != EOS) && (i < 15))
    {
        numstr[i] = name[i];
        i++;
    }

    AddTextPrinterParameterized(index, FONT_NORMAL, numstr, SND_MSG_SIZE_X * 4, SND_MSG_SIZE_Y, TEXT_SKIP_DRAW, NULL);
    ShowSoundTestWindow(index);
}

#define CRY_VOICE_MAX (388 - 1)

enum
{
    CRY_PARAM_VOICE,
    CRY_PARAM_VOLUME,
    CRY_PARAM_PAN,
    CRY_PARAM_PITCH,
    CRY_PARAM_LENGTH,
    CRY_PARAM_RELEASE,
    CRY_PARAM_PROGRESS,
    CRY_PARAM_CHORUS,
    CRY_PARAM_PRIORITY,
    CRY_PARAM_COUNT,
};

EWRAM_DATA u8 sCryActive = 0;
EWRAM_DATA u8 sPrevCryActive = 0;
EWRAM_DATA s32 sCryTestData[CRY_PARAM_COUNT] = {0};
EWRAM_DATA u8 sCryReverse = 0;
EWRAM_DATA u8 sCryStereo = 0;
struct MusicPlayerInfo *sCryPlayerInfo;

extern struct ToneData gCryTable[];
extern struct ToneData gCryTable_Reverse[];

#define SND_DRV_PX   (1)
#define SND_DRV_PY   (1)
#define SND_DRV_SX   (28)
#define SND_DRV_SY   (18)
#define SND_DRV_PAL  (15)
#define SND_DRV_CHR  (0x280 / 0x20)
#define SND_DRV_SIZE (SND_DRV_SX * SND_DRV_SY)

enum
{
    SND_DRV_INDEX,
    SND_DRV_MAX,
};

static const struct WindowTemplate SndDrv_BmpData[] =
{
    {0, SND_DRV_PX, SND_DRV_PY, SND_DRV_SX, SND_DRV_SY, SND_DRV_PAL, SND_DRV_CHR},
    DUMMY_WIN_TEMPLATE,
};

#define DRV_MSG_SIZE_X (8 + 0)
#define DRV_MSG_SIZE_Y (16)

void SndTestLRSwModeInit(u8 id)
{
    struct Task *task = &gTasks[id];
    u8 i;

    switch (task->data[SEQ])
    {
    case 0:
        for (i = 0; i < SND_INDEX_MAX; i++)
        {
            RemoveSoundTestWindow(i);
        }
        FreeAllWindowBuffers();

        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(DISPCNT_MODE_0, SndTest_FrameData, ARRAY_COUNT(SndTest_FrameData));
        task->data[SEQ]++;
        break;
    case 1:
        if (IsDma3ManagerBusyWithBgCopy() == 1)
        {
            return;
        };

        InitWindows(SndDrv_BmpData);
        SetStandardWindowBorderStyle(SND_DRV_INDEX, TRUE);
        task->data[SEQ]++;
        break;
    case 2:
        ShowBg(0);

        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0
                                    | DISPCNT_OBJ_1D_MAP
                                    | DISPCNT_BG0_ON
                                    | DISPCNT_WIN0_ON
                                    | DISPCNT_OBJ_ON);

        if (task->data[LR_SW] == L_SW_MODE)
        {
            task->func = Task_InitSePanTest;
        }
        else
        {
            task->func = SndTestNewDrvCheckInit2;
        }

        break;
    }

    return;
}

void SndTestNewDrvCheckInit2(u8 id)
{
    u8 indexstr150[] = _("VOICE…………");
    u8 indexstr151[] = _("VOLUME………");
    u8 indexstr152[] = _("PANPOT………");
    u8 indexstr153[] = _("PITCH…………");
    u8 indexstr154[] = _("LENGTH………");
    u8 indexstr155[] = _("RELEASE……");
    u8 indexstr156[] = _("PROGRESS…");
    u8 indexstr157[] = _("CHORUS………");
    u8 indexstr158[] = _("PRIORITY…");

    SetStandardWindowBorderStyle(SND_DRV_INDEX, FALSE);

    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, gDebugText_CryRows,
                                DRV_MSG_SIZE_X * 17, DRV_MSG_SIZE_Y, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, gDebugText_CryAdjust,
                                DRV_MSG_SIZE_X * 17, DRV_MSG_SIZE_Y * 2, TEXT_SKIP_DRAW, NULL);

    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, gDebugText_CryPlaying,
                                DRV_MSG_SIZE_X * 17, DRV_MSG_SIZE_Y * 5, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, gDebugText_CryReverse,
                                DRV_MSG_SIZE_X * 17, DRV_MSG_SIZE_Y * 6, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, gDebugText_CryStereo,
                                DRV_MSG_SIZE_X * 17, DRV_MSG_SIZE_Y * 7, TEXT_SKIP_DRAW, NULL);

    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr150,
                                DRV_MSG_SIZE_X, 0, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr151,
                                DRV_MSG_SIZE_X, DRV_MSG_SIZE_Y * 1, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr152,
                                DRV_MSG_SIZE_X, DRV_MSG_SIZE_Y * 2, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr153,
                                DRV_MSG_SIZE_X, DRV_MSG_SIZE_Y * 3, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr154,
                                DRV_MSG_SIZE_X, DRV_MSG_SIZE_Y * 4, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr155,
                                DRV_MSG_SIZE_X, DRV_MSG_SIZE_Y * 5, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr156,
                                DRV_MSG_SIZE_X, DRV_MSG_SIZE_Y * 6, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr157,
                                DRV_MSG_SIZE_X, DRV_MSG_SIZE_Y * 7, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr158,
                                DRV_MSG_SIZE_X, DRV_MSG_SIZE_Y * 8, TEXT_SKIP_DRAW, NULL);

    SetGpuReg(REG_OFFSET_WIN0H, (0 * 0x100) + 240);
    SetGpuReg(REG_OFFSET_WIN0V, (0 * 0x100) + 160);

    sCryActive = 0;
    sPrevCryActive = 0;
    sCryPlayerInfo = 0;
    sCryReverse = 0;
    sCryStereo = 1;
    sCryTestData[CRY_PARAM_VOICE] = 0;
    sCryTestData[CRY_PARAM_VOLUME] = 120;
    sCryTestData[CRY_PARAM_PAN] = 0;
    sCryTestData[CRY_PARAM_PITCH] = 256 * 12 * 5;
    sCryTestData[CRY_PARAM_LENGTH] = 60 * 3;
    sCryTestData[CRY_PARAM_PROGRESS] = 0;
    sCryTestData[CRY_PARAM_RELEASE] = 0;
    sCryTestData[CRY_PARAM_CHORUS] = 0;
    sCryTestData[CRY_PARAM_PRIORITY] = 2;

    SndTestNewDrvCheckScreen();
    InitMenuDefaultCursorHeight(SND_DRV_INDEX, FONT_NORMAL, 0, 0, 9, 0);
    gTasks[id].func = SndTestNewDrvCheckMain;
}

void SndTestNewDrvCheckMain(u8 id)
{
    u8 bank;
    u8 num;

    if (gMain.newKeys & B_BUTTON)
    {
        gTasks[id].data[SEQ] = 0;
        gTasks[id].func = SndTestInitRecoverTask;
        return;
    }

    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        Menu_MoveCursorNoWrapAround(-1);
        return;
    }
    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        Menu_MoveCursorNoWrapAround(1);
        return;
    }

    if (gMain.newKeys & START_BUTTON)
    {
        sCryReverse ^= 1;
        SndTestNewDrvCheckScreen();
        return;
    }

    if (gMain.newKeys & SELECT_BUTTON)
    {
        sCryStereo ^= 1;
        SndTestNewDrvCheckScreen();
        SetPokemonCryStereo(sCryStereo);
        return;
    }

    if (gMain.newAndRepeatedKeys & R_BUTTON)
    {
        SndTestNewDrvCheckNum(10);
        SndTestNewDrvCheckScreen();
        return;
    }

    if (gMain.newAndRepeatedKeys & L_BUTTON)
    {
        SndTestNewDrvCheckNum(-10);
        SndTestNewDrvCheckScreen();
        return;
    }

    if (gMain.newAndRepeatedKeys & DPAD_LEFT)
    {
        SndTestNewDrvCheckNum(-1);
        SndTestNewDrvCheckScreen();
        return;
    }

    if (gMain.newAndRepeatedKeys & DPAD_RIGHT)
    {
        SndTestNewDrvCheckNum(1);
        SndTestNewDrvCheckScreen();
        return;
    }

    if (gMain.newKeys & A_BUTTON)
    {
        SetPokemonCryVolume(sCryTestData[CRY_PARAM_VOLUME]);
        SetPokemonCryPanpot(sCryTestData[CRY_PARAM_PAN]);
        SetPokemonCryPitch(sCryTestData[CRY_PARAM_PITCH]);
        SetPokemonCryLength(sCryTestData[CRY_PARAM_LENGTH]);
        SetPokemonCryProgress(sCryTestData[CRY_PARAM_PROGRESS]);
        SetPokemonCryRelease(sCryTestData[CRY_PARAM_RELEASE]);
        SetPokemonCryChorus(sCryTestData[CRY_PARAM_CHORUS]);
        SetPokemonCryPriority(sCryTestData[CRY_PARAM_PRIORITY]);

        num = sCryTestData[CRY_PARAM_VOICE] % 128;
        bank = sCryTestData[CRY_PARAM_VOICE] / 128;

        switch (bank)
        {
        case 0:
            if (sCryReverse)
            {
                sCryPlayerInfo =
                    SetPokemonCryTone(&gCryTable_Reverse[num]);
            }
            else
            {
                sCryPlayerInfo =
                    SetPokemonCryTone(&gCryTable[num]);
            }
            break;
        case 1:
            if (sCryReverse)
            {
                sCryPlayerInfo =
                    SetPokemonCryTone(&gCryTable_Reverse[128 + num]);
            }
            else
            {
                sCryPlayerInfo =
                    SetPokemonCryTone(&gCryTable[128 + num]);
            }
            break;
        case 2:
            if (sCryReverse)
            {
                sCryPlayerInfo =
                    SetPokemonCryTone(&gCryTable_Reverse[256 + num]);
            }
            else
            {
                sCryPlayerInfo =
                    SetPokemonCryTone(&gCryTable[256 + num]);
            }
            break;
        case 3:
            if (sCryReverse)
            {
                sCryPlayerInfo =
                    SetPokemonCryTone(&gCryTable_Reverse[384 + num]);
            }
            else
            {
                sCryPlayerInfo =
                    SetPokemonCryTone(&gCryTable[384 + num]);
            }
            break;
        }
    }

    if (sCryPlayerInfo)
    {
        sCryActive = IsPokemonCryPlaying(sCryPlayerInfo);

        if (sCryActive != sPrevCryActive)
        {
            SndTestNewDrvCheckScreen();
        }

        sPrevCryActive = sCryActive;
    }

    return;
}

static void SndTestNewDrvCheckNum(s8 sw)
{
    s32 number_[] =
    {
        0,    CRY_VOICE_MAX,
        0,    127,
        -127, 127,
        -128, 32639,
        0,    65535,
        0,    255,
        0,    65535,
        -64,  63,
    };

    u8 pos = 0;

    pos = Menu_GetCursorPos();
    sCryTestData[pos] += sw;

    if (sCryTestData[pos] > number_[pos * 2 + 1])
    {
        sCryTestData[pos] = number_[pos * 2];
    }

    if (sCryTestData[pos] < number_[pos * 2])
    {
        sCryTestData[pos] = number_[pos * 2 + 1];
    }

    return;
}

static void SndTestNewDrvCheckScreen(void)
{
    SNumPut2(sCryTestData[CRY_PARAM_VOICE] + 1, DRV_MSG_SIZE_X * 10, 0, 5);
    SNumPut2(sCryTestData[CRY_PARAM_VOLUME], DRV_MSG_SIZE_X * 10, DRV_MSG_SIZE_Y * 1, 5);
    SNumPut2(sCryTestData[CRY_PARAM_PAN], DRV_MSG_SIZE_X * 10, DRV_MSG_SIZE_Y * 2, 5);
    SNumPut2(sCryTestData[CRY_PARAM_PITCH], DRV_MSG_SIZE_X * 10, DRV_MSG_SIZE_Y * 3, 5);
    SNumPut2(sCryTestData[CRY_PARAM_LENGTH], DRV_MSG_SIZE_X * 10, DRV_MSG_SIZE_Y * 4, 5);
    SNumPut2(sCryTestData[CRY_PARAM_RELEASE], DRV_MSG_SIZE_X * 10, DRV_MSG_SIZE_Y * 5, 5);
    SNumPut2(sCryTestData[CRY_PARAM_PROGRESS], DRV_MSG_SIZE_X * 10, DRV_MSG_SIZE_Y * 6, 5);
    SNumPut2(sCryTestData[CRY_PARAM_CHORUS], DRV_MSG_SIZE_X * 10, DRV_MSG_SIZE_Y * 7, 5);
    SNumPut2(sCryTestData[CRY_PARAM_PRIORITY], DRV_MSG_SIZE_X * 10, DRV_MSG_SIZE_Y * 8, 5);

    SNumPut2(sCryActive, DRV_MSG_SIZE_X * 25, DRV_MSG_SIZE_Y * 5, 1);
    SNumPut2(sCryReverse, DRV_MSG_SIZE_X * 25, DRV_MSG_SIZE_Y * 6, 1);
    SNumPut2(sCryStereo, DRV_MSG_SIZE_X * 25, DRV_MSG_SIZE_Y * 7, 1);
}

static void SNumPut2(s32 no, u16 x, u16 y, u8 digits)
{
    s32 data[] = {1, 10, 100, 1000, 10000, 100000};

    u8 numstr[8];
    s8 i, numw, f, m;

    for (i = 0; i <= digits; i++)
        numstr[i] = CHAR_SPACE;
    numstr[digits + 1] = EOS;

    m = 0;
    if (no < 0)
    {
        no *= -1;
        m = 1;
    }

    f = 0;
    if (digits == 1)
        f = 1;

    for (i = digits - 1; i >= 0; i--)
    {
        numw = no / data[i];
        if (numw || f || (i == 0))
        {
            if (m && (f == 0))
                numstr[digits - i - 1] = CHAR_HYPHEN;
            numstr[digits - i] = CHAR_0 + numw;
            f = 1;
        }
        no %= data[i];
    }

    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, numstr, x, y, TEXT_SKIP_DRAW, NULL);
    ShowSoundTestWindow(SND_DRV_INDEX);
}

#define SE_PARAM_ACTIVE        (CRY_PARAM_PROGRESS)
#define SE_PARAM_TIMER       (CRY_PARAM_RELEASE)
#define SE_PARAM_PAN_MOVE     (CRY_PARAM_CHORUS)
#define PAN_SWEEP_LR    (127)
#define PAN_SWEEP_RL    (-128)
#define SE_PAN_TABLE_MAX (5 - 1)

static const s8 sSePanTable[] =
{
    SOUND_PAN_TARGET,
    0,
    SOUND_PAN_ATTACKER,
    PAN_SWEEP_LR,
    PAN_SWEEP_RL,
};

void Task_InitSePanTest(u8 id)
{
    u8 indexstr300[] = _("SE");
    u8 indexstr301[] = _("PAN");

    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr300,
                                SND_MSG_SIZE_X, SND_MSG_SIZE_Y, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstr301,
                                SND_MSG_SIZE_X, SND_MSG_SIZE_Y * 2, TEXT_SKIP_DRAW, NULL);

    SetGpuReg(REG_OFFSET_WIN0H, (0 * 0x100) + 240);
    SetGpuReg(REG_OFFSET_WIN0V, (0 * 0x100) + 160);

    sCryTestData[CRY_PARAM_VOICE] = SE_NUM_START + 1;
    sCryTestData[CRY_PARAM_PAN] = 0;
    sCryTestData[SE_PARAM_PAN_MOVE] = 0;
    sCryTestData[SE_PARAM_ACTIVE] = 0;
    sCryTestData[SE_PARAM_TIMER] = 0;

    DrawSePanTest();
    gTasks[id].func = Task_SePanTest;
    return;
}

void Task_SePanTest(u8 id)
{
    if (sCryTestData[SE_PARAM_ACTIVE])
    {
        if (sCryTestData[SE_PARAM_TIMER])
        {
            sCryTestData[SE_PARAM_TIMER]--;
        }
        else
        {
            switch (sSePanTable[sCryTestData[CRY_PARAM_PAN]])
            {
            case PAN_SWEEP_LR:
                sCryTestData[SE_PARAM_PAN_MOVE] += 2;
                if (sCryTestData[SE_PARAM_PAN_MOVE] >= SOUND_PAN_TARGET)
                    break;
                SE12PanpotControl(sCryTestData[SE_PARAM_PAN_MOVE]);
                break;
            case PAN_SWEEP_RL:
                sCryTestData[SE_PARAM_PAN_MOVE] -= 2;
                if (sCryTestData[SE_PARAM_PAN_MOVE] <= SOUND_PAN_ATTACKER)
                    break;
                SE12PanpotControl(sCryTestData[SE_PARAM_PAN_MOVE]);
                break;
            }
        }
    }

    if (gMain.newKeys & B_BUTTON)
    {
        gTasks[id].data[SEQ] = 0;
        gTasks[id].func = SndTestInitRecoverTask;
        return;
    }

    if (gMain.newKeys & A_BUTTON)
    {
        switch (sSePanTable[sCryTestData[CRY_PARAM_PAN]])
        {
        case PAN_SWEEP_LR:
            PlaySE12WithPanning(sCryTestData[CRY_PARAM_VOICE], SOUND_PAN_ATTACKER);
            sCryTestData[SE_PARAM_PAN_MOVE] = SOUND_PAN_ATTACKER;
            sCryTestData[SE_PARAM_ACTIVE] = 1;
            sCryTestData[SE_PARAM_TIMER] = 30;
            break;
        case PAN_SWEEP_RL:
            PlaySE12WithPanning(sCryTestData[CRY_PARAM_VOICE], SOUND_PAN_TARGET);
            sCryTestData[SE_PARAM_PAN_MOVE] = SOUND_PAN_TARGET;
            sCryTestData[SE_PARAM_ACTIVE] = 1;
            sCryTestData[SE_PARAM_TIMER] = 30;
            break;
        default:
            PlaySE12WithPanning(sCryTestData[CRY_PARAM_VOICE], sSePanTable[sCryTestData[CRY_PARAM_PAN]]);
            sCryTestData[SE_PARAM_ACTIVE] = 0;
            break;
        }

        DrawSePanTest();
        return;
    }

    if (gMain.newKeys & L_BUTTON)
    {
        sCryTestData[CRY_PARAM_PAN]++;
        if (sCryTestData[CRY_PARAM_PAN] > SE_PAN_TABLE_MAX)
        {
            sCryTestData[CRY_PARAM_PAN] = 0;
        }

        DrawSePanTest();
    }

    if (gMain.newKeys & R_BUTTON)
    {
        sCryTestData[CRY_PARAM_PAN]--;
        if (sCryTestData[CRY_PARAM_PAN] < 0)
        {
            sCryTestData[CRY_PARAM_PAN] = SE_PAN_TABLE_MAX;
        }

        DrawSePanTest();
    }

    if (gMain.newAndRepeatedKeys & DPAD_RIGHT)
    {
        sCryTestData[CRY_PARAM_VOICE]++;
        if (sCryTestData[CRY_PARAM_VOICE] > SE_NUM_END)
        {
            sCryTestData[CRY_PARAM_VOICE] = SE_NUM_START;
        }

        DrawSePanTest();
        return;
    }

    if (gMain.newAndRepeatedKeys & DPAD_LEFT)
    {
        sCryTestData[CRY_PARAM_VOICE]--;
        if (sCryTestData[CRY_PARAM_VOICE] < SE_NUM_START)
        {
            sCryTestData[CRY_PARAM_VOICE] = SE_NUM_END;
        }

        DrawSePanTest();
        return;
    }

    return;
}

void SndTestInitRecoverTask(u8 id)
{
    struct Task *task = &gTasks[id];

    switch (task->data[SEQ])
    {
    case 0:
        RemoveSoundTestWindow(SND_DRV_INDEX);
        FreeAllWindowBuffers();

        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(DISPCNT_MODE_0, SndTest_FrameData, ARRAY_COUNT(SndTest_FrameData));
        task->data[SEQ]++;
        break;
    case 1:
        if (IsDma3ManagerBusyWithBgCopy() == 1)
        {
            return;
        };

        InitWindows(SndTest_BmpData);
        task->data[SEQ]++;
        break;
    case 2:
        ShowBg(0);

        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0
                                    | DISPCNT_OBJ_1D_MAP
                                    | DISPCNT_BG0_ON
                                    | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON
                                    | DISPCNT_OBJ_ON);

        SetGpuReg(REG_OFFSET_WIN0H, (17 * 0x100) + 223);
        SetGpuReg(REG_OFFSET_WIN0V, 1 * 0x100 + 31);

        task->func = SndTestInitTask;
        break;
    }

    return;
}

static void DrawSePanTest(void)
{
    u8 indexstrLR[] = _("  LR");
    u8 indexstrRL[] = _("  RL");

    FillWindowPixelRect(SND_DRV_INDEX, 0x11, SND_MSG_SIZE_X * 10, SND_MSG_SIZE_Y * 2,
                        40, SND_MSG_SIZE_Y);

    SNumPut2(sCryTestData[CRY_PARAM_VOICE], SND_MSG_SIZE_X * 10, SND_MSG_SIZE_Y, 3);

    switch (sSePanTable[sCryTestData[CRY_PARAM_PAN]])
    {
    case PAN_SWEEP_LR:
        AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstrLR,
                                    SND_MSG_SIZE_X * 10, SND_MSG_SIZE_Y * 2, TEXT_SKIP_DRAW, NULL);
        ShowSoundTestWindow(SND_DRV_INDEX);
        break;
    case PAN_SWEEP_RL:
        AddTextPrinterParameterized(SND_DRV_INDEX, FONT_NORMAL, indexstrRL,
                                    SND_MSG_SIZE_X * 10, SND_MSG_SIZE_Y * 2, TEXT_SKIP_DRAW, NULL);
        ShowSoundTestWindow(SND_DRV_INDEX);
        break;
    default:
        SNumPut2(sSePanTable[sCryTestData[CRY_PARAM_PAN]], SND_MSG_SIZE_X * 10, SND_MSG_SIZE_Y * 2, 3);
        break;
    }
}

static void SndVRAMInit(void)
{
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DebugDmaClearLarge(3, OAM, OAM_SIZE, 32);
    DebugDmaClearLarge(3, PLTT, PLTT_SIZE, 16);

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

static void SndUtilityInit(void)
{
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetAllPicSprites();
    ResetPaletteFade();
    FreeAllSpritePalettes();
}

static void SndRegInit(void)
{
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0
                                | DISPCNT_OBJ_1D_MAP
                                | DISPCNT_BG0_ON
                                | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON
                                | DISPCNT_OBJ_ON);
}

static void InitSoundTestScroll(void)
{
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    ChangeBgX(1, 0, BG_COORD_SET);
    ChangeBgY(1, 0, BG_COORD_SET);
    ChangeBgX(2, 0, BG_COORD_SET);
    ChangeBgY(2, 0, BG_COORD_SET);
    ChangeBgX(3, 0, BG_COORD_SET);
    ChangeBgY(3, 0, BG_COORD_SET);
    return;
}

static void ShowSoundTestWindow(u8 index)
{
    PutWindowTilemap(index);
    CopyWindowToVram(index, COPYWIN_FULL);
    return;
}

static void RemoveSoundTestWindow(u8 index)
{
    FillWindowPixelBuffer(index, PIXEL_FILL(0));
    ClearWindowTilemap(index);
    CopyWindowToVram(index, COPYWIN_GFX);
    RemoveWindow(index);
}

#include "data/debug_sound_names.h"

#endif
