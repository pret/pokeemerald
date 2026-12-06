#include "debug_menu_internal.h"

static void CB2_DebugBootMenu(void);
static void VBlankCB_DebugBootMenu(void);

void CB2_InitDebugBootMenu(void)
{
    m4aSoundVSyncOff();
    SetVBlankCallback(NULL);
    DmaFill32(3, 0, (void *)VRAM, VRAM_SIZE);
    DmaFill32(3, 0, (void *)PLTT, PLTT_SIZE);
    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();
    ScanlineEffect_Stop();
    DebugStartBootMenu();
    REG_IE |= INTR_FLAG_VBLANK;
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    m4aSoundVSyncOn();
    SetVBlankCallback(VBlankCB_DebugBootMenu);
    m4aSongNumStart(MUS_TITLE);
    SetSaveBlocksPointers(0);
    gSaveBlock2Ptr->optionsWindowFrameType = 0;
    gSaveBlock2Ptr->optionsBattleSceneOff = FALSE;
    gSaveBlock2Ptr->optionsTextSpeed = OPTIONS_TEXT_SPEED_FAST;
    SetMainCallback2(CB2_DebugBootMenu);
}

static void CB2_DebugBootMenu(void)
{
    RunTasks();
    RunTextPrinters();
    AnimateSprites();
    BuildOamBuffer();
}

void CB2_ExitDebugBootMenu(void)
{
    if (!UpdatePaletteFade())
    {
        SetVBlankCallback(NULL);
        DmaFill32(3, 0, (void *)VRAM, VRAM_SIZE);
        DmaFill32(3, 0, (void *)PLTT, PLTT_SIZE);
        SetMainCallback2(gMain.savedCallback);
    }
}

static void VBlankCB_DebugBootMenu(void)
{
    ProcessSpriteCopyRequests();
    LoadOam();
    TransferPlttBuffer();
}
