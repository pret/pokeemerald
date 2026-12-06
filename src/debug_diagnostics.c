#ifdef DEBUG

#include "global.h"
#include "debug_message.h"
#include "bg.h"
#include "debug_diagnostics.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "palette.h"
#include "window.h"

static void MemoryLeakVBlank(void);
static void MemoryLeakMain(void);

u32 DebugGetMemoryState(void)
{
    return (GetAllocCounter() << 24) | (TotalAllocSize & 0x00ffffff);
}

bool32 DebugCheckMemoryState(u32 memState)
{
    u32 cnt, size;

    cnt = memState >> 24;
    size = memState & 0x00ffffff;

    if ((cnt != GetAllocCounter()) || (size != TotalAllocSize))
    {
        MemoryLeakMain();
        return FALSE;
    }

    return TRUE;
}

void DebugCheckAllocCount(u32 cnt)
{
    if (cnt != GetAllocCounter())
    {
        MemoryLeakMain();
    }
}

static void MemoryLeakVBlank(void)
{
    TransferPlttBuffer();
}

static void MemoryLeakMain(void)
{

    int seq = 0;

    while (1)
    {

        switch (seq)
        {
        case 0:
            DebugWarningInit();
            DebugWarningPrint(40, 72, gDebugText_MemoryLeak);
            DebugWarningDisplay();
            seq++;
            break;

        default:

            if ((REG_KEYINPUT & 0x0003) == 0x0000)
            {
                DebugWarningQuit();
                return;
            }
            break;
        }

        VBlankIntrWait();
    }
}

#define WIN_OX (0)
#define WIN_OY (0)
#define WIN_SIZ_X (30)
#define WIN_SIZ_Y (20)

void DebugWarningInit(void)
{
    static const struct BgTemplate sBgTemplates[] = {{.bg = 0, .mapBaseIndex = 31}};
    static const struct WindowTemplate sWindowTemplates[] = {{0, WIN_OX, WIN_OY, WIN_SIZ_X, WIN_SIZ_Y, 0, 1}, DUMMY_WIN_TEMPLATE};
    static const u16 col[] = {0x0000, 0x7fff, 0x0000, 0x6318};

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(DISPCNT_MODE_0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    BgDmaFill(0, 0x11, 0, 1);
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    LoadPalette(col, 0, sizeof(col));
    FreeAllWindowBuffers();

    if (InitWindows(sWindowTemplates) == FALSE)
    {
        InitHeap(gHeap, HEAP_SIZE);
        InitWindows(sWindowTemplates);
    }

    FillBgTilemapBufferRect_Palette0(0, 0x0000, 0, 0, 32, 32);
    PutWindowTilemap(0);

    FillWindowPixelBuffer(0, 0x11);

    ShowBg(0);
}

void DebugWarningPrint(int x, int y, const u8 *str)
{
    AddTextPrinterParameterized(0, FONT_NORMAL, str, x, y, TEXT_SKIP_DRAW, NULL);
}

void DebugWarningDisplay(void)
{
    CopyWindowToVram(0, COPYWIN_FULL);
    SetVBlankCallback(MemoryLeakVBlank);
}

void DebugWarningQuit(void)
{
    FreeAllWindowBuffers();
}

#endif // DEBUG
