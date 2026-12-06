#ifdef DEBUG
#include "global.h"
#include "agb_flash.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_bg.h"
#include "battle_controllers.h"
#include "battle_gfx_sfx_util.h"
#include "battle_message.h"
#include "battle_script_commands.h"
#include "bg.h"
#include "data.h"
#include "debug_menu_internal.h"
#include "debug_message.h"
#include "decompress.h"
#include "gpu_regs.h"
#include "main.h"
#include "m4a.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_animation.h"
#include "save.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/characters.h"
#include "constants/songs.h"
#include "gba/flash_internal.h"
#include "data/debug_mon_animation.h"

extern const struct CompressedSpriteSheet gSpriteSheet_EnemyShadow;
extern const struct SpriteTemplate gSpriteTemplate_EnemyShadow;
extern const struct MonCoords gCastformFrontSpriteCoords[];
extern const u8 gCastformElevations[];

#define SAVE_SECTOR_SIZE 0x1000

#define SAVE_SEC 0x1f

u8 sFrontAnimIdx;
EWRAM_DATA u8 sMonAnimIds[NUM_SPECIES - 1] = {};
EWRAM_DATA u8 sMonAnimDelays[NUM_SPECIES - 1] = {};
u8 sAnimDebugType;

u8 sBackAnimIdx;

static void CB2_AnimTestMain(void);
static void Task_FrontAnimTest(u8 id);
static void Task_BackAnimTest(u8 id);

static int AnimTest_WriteFlashSector(u16 sec, u8 *src, u32 size);
static int AnimTest_WriteFlash(u8 sec, void *src, u32 size);
static void AnimTest_ReadFlash(u8 sec, void *src, u32 size);

void VBlankCB_FrontAnimTest(void)
{
    SetGpuReg(REG_OFFSET_BG0CNT, BGCNT_TXT256x512 | BGCNT_PRIORITY(3) | BGCNT_SCREENBASE(24) | BGCNT_CHARBASE(0));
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

void VBlankCB_BackAnimTest(void)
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

enum
{
    ACS_SEQNO,
    ACS_ACT1NO,
    ACS_ACT2NO,
    ACS_CSRPOS,
    ACS_CSRPOS2,
};

void DebugAnimTest_InitFront(u8 flag)
{
    int i;
    u8 no;
    u8 id;
    for (i = 0; i < (NUM_SPECIES - 1); i++)
    {
        sMonAnimIds[i] = gMonFrontAnimIdsTable[i];
        sMonAnimDelays[i] = gMonAnimationDelayTable[i];
    }
    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);
    DmaFill32(3, 0, (void *)VRAM, VRAM_SIZE);
    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    ResetPaletteFade();
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0xa0;
    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    gBattle_BG2_X = 0;
    gBattle_BG2_Y = 0;
    gBattle_BG3_X = 0;
    gBattle_BG3_Y = 0;
    gBattleEnvironment = BATTLE_ENVIRONMENT_PLAIN;
    if (gMonSpritesGfxPtr == NULL)
        AllocateMonSpritesGfx();
    if (gBattleSpritesDataPtr == NULL)
        AllocateBattleSpritesData();
    InitBattleBgsVideo();
    LoadBattleTextboxAndBackground();
    ResetSpriteData();
    ResetTasks();
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = 4;
    gCurrentMove = 1;
    id = CreateTask(Task_FrontAnimTest, 0);
    gTasks[id].data[ACS_SEQNO] = 0;
    DecompressPicFromTable(&gMonFrontPicTable[gCurrentMove], gMonSpritesGfxPtr->sprites.ptr[1], gCurrentMove);
    LoadCompressedPalette((void *)gMonPaletteTable[gCurrentMove].data, OBJ_PLTT_OFFSET + 0x10 * 1, 0x20);
    SetMultiuseSpriteTemplateToPokemon(gCurrentMove, 1);
    gMultiuseSpriteTemplate.anims = gMonFrontAnimsPtrTable[gCurrentMove];
    if (flag)
    {
        no = CreateSprite(&gMultiuseSpriteTemplate, 200, 40 + gMonFrontPicCoords[gCurrentMove].y_offset, 40);
    }
    else
    {
        no = CreateSprite(&gMultiuseSpriteTemplate, 176, 40 + gMonFrontPicCoords[gCurrentMove].y_offset, 40);
    }
    gSprites[no].callback = SpriteCallbackDummy;
    gSprites[no].oam.paletteNum = 1;
    gBattlerPositions[1] = B_POSITION_OPPONENT_LEFT;
    gBattlerSpriteIds[1] = no;
    LoadCompressedSpriteSheet(&gSpriteSheet_EnemyShadow);
    if (flag)
    {
        gBattleSpritesDataPtr->healthBoxesData[1].shadowSpriteId = CreateSprite(&gSpriteTemplate_EnemyShadow, 200, 40 + 32, 200);
    }
    else
    {
        gBattleSpritesDataPtr->healthBoxesData[1].shadowSpriteId = CreateSprite(&gSpriteTemplate_EnemyShadow, 176, 40 + 32, 200);
    }
    gSprites[gBattleSpritesDataPtr->healthBoxesData[1].shadowSpriteId].data[0] = 1;
    CreateMon(&gEnemyParty[0], 1, 1, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gTasks[id].data[ACS_ACT1NO] = no;
    if (flag)
    {
        DecompressPicFromTable(&gMonFrontPicTable[gCurrentMove], gMonSpritesGfxPtr->sprites.ptr[3], gCurrentMove);
        LoadCompressedPalette((void *)gMonPaletteTable[gCurrentMove].data, OBJ_PLTT_OFFSET + 0x10 * 3, 0x20);
        SetMultiuseSpriteTemplateToPokemon(gCurrentMove, 3);
        gMultiuseSpriteTemplate.anims = gMonFrontAnimsPtrTable[gCurrentMove];
        no = CreateSprite(&gMultiuseSpriteTemplate, 152, 32 + gMonFrontPicCoords[gCurrentMove].y_offset, 50);
        gSprites[no].callback = SpriteCallbackDummy;
        gSprites[no].oam.paletteNum = 3;
        gBattlerPositions[3] = B_POSITION_OPPONENT_LEFT;
        gBattlerSpriteIds[3] = no;
        LoadCompressedSpriteSheet(&gSpriteSheet_EnemyShadow);
        gBattleSpritesDataPtr->healthBoxesData[3].shadowSpriteId = CreateSprite(&gSpriteTemplate_EnemyShadow, 152, 32 + 32, 200);
        gSprites[gBattleSpritesDataPtr->healthBoxesData[3].shadowSpriteId].data[0] = 3;
        CreateMon(&gEnemyParty[1], 1, 1, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
        gTasks[id].data[ACS_ACT2NO] = no;
    }
    gMain.inBattle = 1;
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON |
                                      DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetVBlankCallback(VBlankCB_FrontAnimTest);
    m4aMPlayAllStop();
    sAnimDebugType = flag;
    SetMainCallback2(CB2_AnimTestMain);
}

void DebugAnimTest_InitBack(u8 flag)
{
    u8 no;
    u8 id;
    u16 i;
    for (i = 0; i < (NUM_SPECIES - 1); i++)
    {
        sMonAnimIds[i] = GetSpeciesBackAnimSet(i + 1);
    }
    sBackAnimIdx = 0;
    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);
    DmaFill32(3, 0, (void *)VRAM, VRAM_SIZE);
    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    ResetPaletteFade();
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0xa0;
    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    gBattle_BG2_X = 0;
    gBattle_BG2_Y = 0;
    gBattle_BG3_X = 0;
    gBattle_BG3_Y = 0;
    gBattleEnvironment = BATTLE_ENVIRONMENT_PLAIN;
    if (gMonSpritesGfxPtr == NULL)
        AllocateMonSpritesGfx();
    if (gBattleSpritesDataPtr == NULL)
        AllocateBattleSpritesData();
    InitBattleBgsVideo();
    LoadBattleTextboxAndBackground();
    ResetSpriteData();
    ResetTasks();
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = 4;
    gCurrentMove = 1;
    id = CreateTask(Task_BackAnimTest, 0);
    gTasks[id].data[ACS_SEQNO] = 0;
    DecompressPicFromTable(&gMonBackPicTable[gCurrentMove], gMonSpritesGfxPtr->sprites.ptr[0], gCurrentMove);
    LoadCompressedPalette((void *)gMonPaletteTable[gCurrentMove].data, OBJ_PLTT_OFFSET + 0x10 * 1, 0x20);
    SetMultiuseSpriteTemplateToPokemon(gCurrentMove, 0);
    gMultiuseSpriteTemplate.anims = gAnims_MonPic;
    if (flag)
    {
        no = CreateSprite(&gMultiuseSpriteTemplate, 200, 40 + gMonFrontPicCoords[gCurrentMove].y_offset, 40);
    }
    else
    {
        no = CreateSprite(&gMultiuseSpriteTemplate, 72, 80 + gMonBackPicCoords[gCurrentMove].y_offset, 30);
    }
    gSprites[no].callback = SpriteCallbackDummy;
    gSprites[no].oam.paletteNum = 1;
    gSprites[no].oam.priority = 3;
    gBattlerPositions[0] = B_POSITION_PLAYER_LEFT;
    gBattlerSpriteIds[0] = no;
    LoadCompressedSpriteSheet(&gSpriteSheet_EnemyShadow);
    if (flag)
    {
        gBattleSpritesDataPtr->healthBoxesData[1].shadowSpriteId = CreateSprite(&gSpriteTemplate_EnemyShadow, 200, 40 + 32, 200);
    }
    else
    {
        gBattleSpritesDataPtr->healthBoxesData[1].shadowSpriteId = CreateSprite(&gSpriteTemplate_EnemyShadow, 72, 80 + 32, 200);
    }
    gSprites[gBattleSpritesDataPtr->healthBoxesData[1].shadowSpriteId].data[0] = 1;
    CreateMon(&gPlayerParty[0], 1, 1, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gTasks[id].data[ACS_ACT1NO] = no;
    gMain.inBattle = 1;
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON |
                                      DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetVBlankCallback(VBlankCB_BackAnimTest);
    m4aMPlayAllStop();
    sAnimDebugType = flag;
    SetMainCallback2(CB2_AnimTestMain);
}

static void CB2_AnimTestMain(void)
{
    AnimateSprites();
    BuildOamBuffer();
    RunTextPrinters();
    UpdatePaletteFade();
    RunTasks();
}

static void DrawAnimSelectionCursor(u8 pos)
{
    u16 csr[2];
    csr[0] = 1;
    csr[1] = 2;
    CopyToBgTilemapBufferRect_ChangePalette(0, csr, 25, 29 + pos * 2, 1, 2, 0x11);
    CopyBgTilemapBufferToVram(0);
}

static void EraseAnimSelectionCursor(u8 pos)
{
    u16 csr[2];
    csr[0] = 0x1016;
    csr[1] = 0x1016;
    CopyToBgTilemapBufferRect_ChangePalette(0, csr, 25, 29 + pos * 2, 1, 2, 0x11);
    CopyBgTilemapBufferToVram(0);
}

static void UpdateFrontAnimIndex(void)
{
    for (sFrontAnimIdx = 0; sFrontAnimIdx < P_ANM_END; sFrontAnimIdx++)
    {
        if (sFrontAnimIndices[sFrontAnimIdx] == sMonAnimIds[gCurrentMove - 1])
        {
            break;
        }
    }
}

static void UpdateBackAnimIndex(void)
{
    sBackAnimIdx = sMonAnimIds[gCurrentMove - 1] * 3;
}

static void StatusPut(void)
{
    u8 *string;
    u8 buf[4];
    ConvertIntToDecimalStringN(buf, gCurrentMove, STR_CONV_MODE_LEADING_ZEROS, 3);
    string = StringCopy(gDisplayedStringBattle, buf);
    string[0] = CHAR_SPACE;
    string[1] = EOS;
    string = StringAppend(gDisplayedStringBattle, gSpeciesNames[gCurrentMove]);
    string[0] = CHAR_SPACE;
    string[1] = EOS;
    ConvertIntToDecimalStringN(buf, sMonAnimDelays[gCurrentMove - 1], STR_CONV_MODE_LEADING_ZEROS, 3);
    string = StringAppend(gDisplayedStringBattle, buf);
    string[0] = CHAR_NEWLINE;
    string[1] = EOS;
    UpdateFrontAnimIndex();
    ConvertIntToDecimalStringN(buf, sFrontAnimIdx + 1, STR_CONV_MODE_LEADING_ZEROS, 2);
    string = StringAppend(gDisplayedStringBattle, buf);
    string[0] = CHAR_SPACE;
    string[1] = EOS;
    StringAppend(gDisplayedStringBattle, sAnimNames[sFrontAnimIndices[sFrontAnimIdx]]);
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_ACTION_PROMPT);
}

static void BackStatusPut(u8 key)
{
    u8 *string;
    u8 buf[4];
    ConvertIntToDecimalStringN(buf, gCurrentMove, STR_CONV_MODE_LEADING_ZEROS, 3);
    string = StringCopy(gDisplayedStringBattle, buf);
    string[0] = CHAR_SPACE;
    string[1] = EOS;
    string = StringAppend(gDisplayedStringBattle, gSpeciesNames[gCurrentMove]);
    string[0] = CHAR_NEWLINE;
    string[1] = EOS;
    if (key == 2)
    {
        UpdateBackAnimIndex();
    }
    ConvertIntToDecimalStringN(buf, sBackAnimIdx + 1, STR_CONV_MODE_LEADING_ZEROS, 2);
    string = StringAppend(gDisplayedStringBattle, buf);
    string[0] = CHAR_SPACE;
    string[1] = EOS;
    StringAppend(gDisplayedStringBattle, sAnimNames[sBackAnimIndices[sBackAnimIdx]]);
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_ACTION_PROMPT);
}

enum
{
    ACS_SEQ_INIT,
    ACS_SEQ_COMMAND_SELECT,
    ACS_SEQ_FILE,
    ACS_SEQ_LOAD_CONFIRM,
    ACS_SEQ_SAVE_CONFIRM,
};

static void LoadFrontAnimTestMon(u8 no, u8 battlerId, u8 id, u32 rnd)
{
    u8 ypos = 0;
    u8 yofs = 0;
    u8 matrixNum;
    HandleLoadSpecialPokePic(&gMonFrontPicTable[gCurrentMove], gMonSpritesGfxPtr->sprites.ptr[battlerId], gCurrentMove, rnd);
    LoadCompressedPalette((void *)gMonPaletteTable[gCurrentMove].data, OBJ_PLTT_OFFSET + 0x10 * battlerId, 0x20);
    if (gCurrentMove == SPECIES_CASTFORM)
        ypos = gCastformFrontSpriteCoords[0].y_offset;
    else if (gCurrentMove > SPECIES_EGG)
        ypos = gMonFrontPicCoords[0].y_offset;
    else
        ypos = gMonFrontPicCoords[gCurrentMove].y_offset;
    if (gCurrentMove == SPECIES_CASTFORM)
        yofs = gCastformElevations[0];
    else if (gCurrentMove > SPECIES_EGG)
        yofs = gEnemyMonElevation[0];
    else
        yofs = gEnemyMonElevation[gCurrentMove];
    if (battlerId == 1)
    {
        if (sAnimDebugType)
        {
            gSprites[no].y = 40 + ypos - yofs;
        }
        else
        {
            gSprites[no].y = 40 + ypos - yofs;
        }
    }
    else
    {
        gSprites[no].y = 32 + ypos - yofs;
    }
    SetBattlerShadowSpriteCallback(battlerId, gCurrentMove);
    SetMultiuseSpriteTemplateToPokemon(gCurrentMove, B_POSITION_OPPONENT_LEFT);
    gMultiuseSpriteTemplate.anims = gMonFrontAnimsPtrTable[gCurrentMove];
    matrixNum = gSprites[no].oam.matrixNum;
    gSprites[no].oam = *(gMultiuseSpriteTemplate.oam);
    gSprites[no].anims = gMultiuseSpriteTemplate.anims;
    gSprites[no].affineAnims = gMultiuseSpriteTemplate.affineAnims;
    gSprites[no].oam.paletteNum = battlerId;
    gSprites[no].oam.matrixNum = matrixNum;
    StartSpriteAnim(&gSprites[no], 0);
}

static void LoadBackAnimTestMon(u8 no, u8 battlerId, u8 id, u32 rnd)
{
    u8 ypos = 0;
    u8 yofs = 0;
    u8 matrixNum;
    HandleLoadSpecialPokePic(&gMonBackPicTable[gCurrentMove], gMonSpritesGfxPtr->sprites.ptr[battlerId], gCurrentMove, rnd);
    LoadCompressedPalette((void *)gMonPaletteTable[gCurrentMove].data, OBJ_PLTT_OFFSET + 0x10 * battlerId, 0x20);
    if (gCurrentMove == SPECIES_CASTFORM)
        ypos = gCastformFrontSpriteCoords[0].y_offset;
    else if (gCurrentMove > SPECIES_EGG)
        ypos = gMonFrontPicCoords[0].y_offset;
    else
        ypos = gMonFrontPicCoords[gCurrentMove].y_offset;
    if (gCurrentMove == SPECIES_CASTFORM)
        yofs = gCastformElevations[0];
    else if (gCurrentMove > SPECIES_EGG)
        yofs = gEnemyMonElevation[0];
    else
        yofs = gEnemyMonElevation[gCurrentMove];
    if (battlerId == 0)
    {
        if (sAnimDebugType)
        {
            gSprites[no].y = 80 + ypos - yofs;
        }
        else
        {
            gSprites[no].y = 80 + gMonBackPicCoords[gCurrentMove].y_offset;
        }
    }
    else
    {
        gSprites[no].y = 88 + ypos - yofs;
    }
    SetBattlerShadowSpriteCallback(battlerId, gCurrentMove);
    SetMultiuseSpriteTemplateToPokemon(gCurrentMove, B_POSITION_PLAYER_LEFT);
    gMultiuseSpriteTemplate.anims = gAnims_MonPic;
    matrixNum = gSprites[no].oam.matrixNum;
    gSprites[no].oam = *(gMultiuseSpriteTemplate.oam);
    gSprites[no].anims = gMultiuseSpriteTemplate.anims;
    gSprites[no].affineAnims = gMultiuseSpriteTemplate.affineAnims;
    gSprites[no].oam.paletteNum = battlerId;
    gSprites[no].oam.matrixNum = matrixNum;
    StartSpriteAnim(&gSprites[no], 0);
}

static void OpenAnimFileMenu(u8 id, u8 act)
{
    if (act)
    {
        HandleBattleWindow(0x18, 28, 0x1d, 33, 1);
        StatusPut();
        LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT1NO], 1, id, 0);
        if (sAnimDebugType)
        {
            LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT2NO], 3, id, 0);
        }
        gTasks[id].data[ACS_SEQNO] = ACS_SEQ_COMMAND_SELECT;
        CopyBgTilemapBufferToVram(0);
    }
    else
    {
        HandleBattleWindow(0x18, 28, 0x1d, 33, 0);
        gTasks[id].data[ACS_SEQNO] = ACS_SEQ_FILE;
        BattlePutTextOnWindow(gDebugText_AnimFile, B_WIN_DEBUG_YESNO);
        gTasks[id].data[ACS_CSRPOS2] = 0;
        DrawAnimSelectionCursor(0);
    }
}

static void HandleAnimFileConfirm(u8 id, u8 pos)
{
    HandleBattleWindow(0x18, 28, 0x1d, 33, 0);
    if (pos)
    {
        gTasks[id].data[ACS_SEQNO] = ACS_SEQ_SAVE_CONFIRM;
        BattlePutTextOnWindow(gDebugText_SaveAnim, B_WIN_ACTION_PROMPT);
    }
    else
    {
        gTasks[id].data[ACS_SEQNO] = ACS_SEQ_LOAD_CONFIRM;
        BattlePutTextOnWindow(gDebugText_LoadAnim, B_WIN_ACTION_PROMPT);
    }
    BattlePutTextOnWindow(gText_BattleYesNoChoice, B_WIN_DEBUG_YESNO);
    gTasks[id].data[ACS_CSRPOS2] = 1;
    DrawAnimSelectionCursor(1);
}

static void Task_FrontAnimTest(u8 id)
{
    u8 no1, no2;
    int key = 0;
    no1 = gTasks[id].data[ACS_ACT1NO];
    no2 = gTasks[id].data[ACS_ACT2NO];
    switch (gTasks[id].data[ACS_SEQNO])
    {
    case ACS_SEQ_INIT:
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        StatusPut();
        BattlePutTextOnWindow(gDebugText_AnimCommands, B_WIN_ACTION_MENU);
        gTasks[id].data[ACS_SEQNO]++;
        ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
        break;
    case ACS_SEQ_COMMAND_SELECT:
        if ((gMain.newKeys & DPAD_UP) == DPAD_UP)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gTasks[id].data[ACS_CSRPOS]);
            gTasks[id].data[ACS_CSRPOS] &= 0xfffd;
            ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
            break;
        }
        if ((gMain.newKeys & DPAD_DOWN) == DPAD_DOWN)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gTasks[id].data[ACS_CSRPOS]);
            gTasks[id].data[ACS_CSRPOS] |= 2;
            ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
            break;
        }
        if ((gMain.newKeys & DPAD_LEFT) == DPAD_LEFT)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gTasks[id].data[ACS_CSRPOS]);
            gTasks[id].data[ACS_CSRPOS] &= 0xfffe;
            ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
            break;
        }
        if ((gMain.newKeys & DPAD_RIGHT) == DPAD_RIGHT)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gTasks[id].data[ACS_CSRPOS]);
            gTasks[id].data[ACS_CSRPOS] |= 1;
            ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
            break;
        }
        if ((gMain.newKeys & START_BUTTON) == START_BUTTON)
        {
            if (sAnimDebugType)
            {
                DebugDoMonFrontAnimation(&gSprites[no2], gCurrentMove, sMonAnimIds[gCurrentMove - 1],
                                   sMonAnimDelays[gCurrentMove - 1]);
            }
            else
            {
                DebugDoMonFrontAnimation(&gSprites[no1], gCurrentMove, sMonAnimIds[gCurrentMove - 1],
                                   sMonAnimDelays[gCurrentMove - 1]);
            }
        }
        if ((gMain.newKeys & SELECT_BUTTON) == SELECT_BUTTON)
        {
            DebugDoMonFrontAnimation(&gSprites[no1], gCurrentMove, sMonAnimIds[gCurrentMove - 1], sMonAnimDelays[gCurrentMove - 1]);
        }
        if ((gMain.newAndRepeatedKeys & A_BUTTON) == A_BUTTON)
        {
            PlaySE(SE_SELECT);
            switch (gTasks[id].data[ACS_CSRPOS])
            {
            case 0:
                if (gCurrentMove < (NUM_SPECIES - 1))
                    gCurrentMove++;
                else
                    gCurrentMove = 1;
                key = 1;
                LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT1NO], 1, id, 0);
                if (sAnimDebugType)
                {
                    LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT2NO], 3, id, 0);
                }
                break;
            case 1:
                OpenAnimFileMenu(id, 0);
                break;
            case 2:
                if (sFrontAnimIdx < P_ANM_END - 1)
                {
                    sFrontAnimIdx++;
                    sMonAnimIds[gCurrentMove - 1] = sFrontAnimIndices[sFrontAnimIdx];
                    key = 1;
                }
                break;
            case 3:
                if (sMonAnimDelays[gCurrentMove - 1] < 255)
                {
                    sMonAnimDelays[gCurrentMove - 1]++;
                    key = 1;
                }
                break;
            }
            break;
        }
        if ((gMain.newAndRepeatedKeys & B_BUTTON) == B_BUTTON)
        {
            PlaySE(SE_SELECT);
            switch (gTasks[id].data[ACS_CSRPOS])
            {
            case 0:
                if (gCurrentMove > 1)
                    gCurrentMove--;
                else
                    gCurrentMove = (NUM_SPECIES - 1);
                key = 1;
                LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT1NO], 1, id, 0);
                if (sAnimDebugType)
                {
                    LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT2NO], 3, id, 0);
                }
                break;
            case 1:
                OpenAnimFileMenu(id, 0);
                break;
            case 2:
                if (sFrontAnimIdx > 0)
                {
                    sFrontAnimIdx--;
                    sMonAnimIds[gCurrentMove - 1] = sFrontAnimIndices[sFrontAnimIdx];
                    key = 1;
                }
                break;
            case 3:
                if (sMonAnimDelays[gCurrentMove - 1] > 0)
                {
                    sMonAnimDelays[gCurrentMove - 1]--;
                    key = 1;
                }
                break;
            }
            break;
        }
        if ((gMain.newAndRepeatedKeys & R_BUTTON) == R_BUTTON)
        {
            PlaySE(SE_SELECT);
            switch (gTasks[id].data[ACS_CSRPOS])
            {
            case 0:
                if (gCurrentMove + 10 < (NUM_SPECIES - 1) + 1)
                    gCurrentMove += 10;
                else
                    gCurrentMove -= 400;
                key = 1;
                LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT1NO], 1, id, 0);
                if (sAnimDebugType)
                {
                    LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT2NO], 3, id, 0);
                }
                break;
            case 1:
                OpenAnimFileMenu(id, 0);
                break;
            case 2:
                if (sFrontAnimIdx + 10 < P_ANM_END - 1)
                {
                    sFrontAnimIdx += 10;
                }
                else
                {
                    sFrontAnimIdx = P_ANM_END - 1;
                }
                sMonAnimIds[gCurrentMove - 1] = sFrontAnimIndices[sFrontAnimIdx];
                key = 1;
                break;
            case 3:
                if (sMonAnimDelays[gCurrentMove - 1] + 10 < 255)
                {
                    sMonAnimDelays[gCurrentMove - 1] += 10;
                }
                else
                {
                    sMonAnimDelays[gCurrentMove - 1] = 255;
                }
                key = 1;
                break;
            }
            break;
        }
        if ((gMain.newAndRepeatedKeys & L_BUTTON) == L_BUTTON)
        {
            PlaySE(SE_SELECT);
            switch (gTasks[id].data[ACS_CSRPOS])
            {
            case 0:
                if (gCurrentMove - 10 > 1)
                    gCurrentMove -= 10;
                else
                    gCurrentMove += 400;
                key = 1;
                LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT1NO], 1, id, 0);
                if (sAnimDebugType)
                {
                    LoadFrontAnimTestMon(gTasks[id].data[ACS_ACT2NO], 3, id, 0);
                }
                break;
            case 1:
                OpenAnimFileMenu(id, 0);
                break;
            case 2:
                if (sFrontAnimIdx - 10 > 0)
                {
                    sFrontAnimIdx -= 10;
                }
                else
                {
                    sFrontAnimIdx = 0;
                }
                sMonAnimIds[gCurrentMove - 1] = sFrontAnimIndices[sFrontAnimIdx];
                key = 1;
                break;
            case 3:
                if (sMonAnimDelays[gCurrentMove - 1] - 10 > 0)
                {
                    sMonAnimDelays[gCurrentMove - 1] -= 10;
                }
                else
                {
                    sMonAnimDelays[gCurrentMove - 1] = 0;
                }
                key = 1;
                break;
            }
            break;
        }
        break;
    case ACS_SEQ_FILE:
        if ((gMain.newKeys & DPAD_UP) == DPAD_UP)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 0;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & DPAD_DOWN) == DPAD_DOWN)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 1;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & A_BUTTON) == A_BUTTON)
        {
            PlaySE(SE_SELECT);
            HandleAnimFileConfirm(id, gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & B_BUTTON) == B_BUTTON)
        {
            PlaySE(SE_SELECT);
            OpenAnimFileMenu(id, 1);
        }
        break;
    case ACS_SEQ_LOAD_CONFIRM:
        if ((gMain.newKeys & DPAD_UP) == DPAD_UP)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 0;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & DPAD_DOWN) == DPAD_DOWN)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 1;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & A_BUTTON) == A_BUTTON)
        {
            PlaySE(SE_SELECT);
            if (gTasks[id].data[ACS_CSRPOS2])
                OpenAnimFileMenu(id, 1);
            else
            {
                AnimTest_ReadFlash(SAVE_SEC, &sMonAnimIds, sizeof(sMonAnimIds) + sizeof(sMonAnimDelays));
                OpenAnimFileMenu(id, 1);
            }
            break;
        }
        if ((gMain.newKeys & B_BUTTON) == B_BUTTON)
        {
            PlaySE(SE_SELECT);
            OpenAnimFileMenu(id, 1);
        }
        break;
    case ACS_SEQ_SAVE_CONFIRM:
        if ((gMain.newKeys & DPAD_UP) == DPAD_UP)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 0;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & DPAD_DOWN) == DPAD_DOWN)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 1;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & A_BUTTON) == A_BUTTON)
        {
            PlaySE(SE_SELECT);
            if (gTasks[id].data[ACS_CSRPOS2])
                OpenAnimFileMenu(id, 1);
            else
            {
                AnimTest_WriteFlash(SAVE_SEC, &sMonAnimIds, sizeof(sMonAnimIds) + sizeof(sMonAnimDelays));
                OpenAnimFileMenu(id, 1);
            }
            break;
        }
        if ((gMain.newKeys & B_BUTTON) == B_BUTTON)
        {
            PlaySE(SE_SELECT);
            OpenAnimFileMenu(id, 1);
        }
        break;
    }
    if (key)
    {
        StatusPut();
    }
}

static void Task_BackAnimTest(u8 id)
{
    u8 no1, no2;
    int key = 0;
    no1 = gTasks[id].data[ACS_ACT1NO];
    no2 = gTasks[id].data[ACS_ACT2NO];
    switch (gTasks[id].data[ACS_SEQNO])
    {
    case ACS_SEQ_INIT:
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        BackStatusPut(2);
        BattlePutTextOnWindow(gDebugText_AnimCommands, B_WIN_ACTION_MENU);
        gTasks[id].data[ACS_SEQNO]++;
        ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
        break;
    case ACS_SEQ_COMMAND_SELECT:
        if ((gMain.newKeys & DPAD_UP) == DPAD_UP)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gTasks[id].data[ACS_CSRPOS]);
            gTasks[id].data[ACS_CSRPOS] &= 0xfffd;
            ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
            break;
        }
        if ((gMain.newKeys & DPAD_DOWN) == DPAD_DOWN)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gTasks[id].data[ACS_CSRPOS]);
            gTasks[id].data[ACS_CSRPOS] |= 2;
            ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
            break;
        }
        if ((gMain.newKeys & DPAD_LEFT) == DPAD_LEFT)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gTasks[id].data[ACS_CSRPOS]);
            gTasks[id].data[ACS_CSRPOS] &= 0xfffe;
            ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
            break;
        }
        if ((gMain.newKeys & DPAD_RIGHT) == DPAD_RIGHT)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gTasks[id].data[ACS_CSRPOS]);
            gTasks[id].data[ACS_CSRPOS] |= 1;
            ActionSelectionCreateCursorAt(gTasks[id].data[ACS_CSRPOS], 0);
            break;
        }
        if ((gMain.newKeys & START_BUTTON) == START_BUTTON)
        {
            if (sAnimDebugType)
            {
                DebugDoMonBackAnimation(&gSprites[no2], gCurrentMove, sBackAnimIdx);
            }
            else
            {
                DebugDoMonBackAnimation(&gSprites[no1], gCurrentMove, sBackAnimIdx);
            }
        }
        if ((gMain.newKeys & SELECT_BUTTON) == SELECT_BUTTON)
        {
            DebugDoMonBackAnimation(&gSprites[no1], gCurrentMove, sMonAnimIds[gCurrentMove - 1]);
        }
        if ((gMain.newAndRepeatedKeys & A_BUTTON) == A_BUTTON)
        {
            PlaySE(SE_SELECT);
            switch (gTasks[id].data[ACS_CSRPOS])
            {
            case 0:
                if (gCurrentMove < (NUM_SPECIES - 1))
                    gCurrentMove++;
                else
                    gCurrentMove = 1;
                key = 2;
                LoadBackAnimTestMon(gTasks[id].data[ACS_ACT1NO], 0, id, 0);
                if (sAnimDebugType)
                {
                    LoadBackAnimTestMon(gTasks[id].data[ACS_ACT2NO], 2, id, 0);
                }
                break;
            case 1:
                break;
            case 2:
                if (sBackAnimIdx < P_BACK_END - 1)
                {
                    sBackAnimIdx++;
                    key = 1;
                }
                break;
            case 3:
                break;
            }
            break;
        }
        if ((gMain.newAndRepeatedKeys & B_BUTTON) == B_BUTTON)
        {
            PlaySE(SE_SELECT);
            switch (gTasks[id].data[ACS_CSRPOS])
            {
            case 0:
                if (gCurrentMove > 1)
                    gCurrentMove--;
                else
                    gCurrentMove = (NUM_SPECIES - 1);
                key = 2;
                LoadBackAnimTestMon(gTasks[id].data[ACS_ACT1NO], 0, id, 0);
                if (sAnimDebugType)
                {
                    LoadBackAnimTestMon(gTasks[id].data[ACS_ACT2NO], 2, id, 0);
                }
                break;
            case 1:
                break;
            case 2:
                if (sBackAnimIdx > 0)
                {
                    sBackAnimIdx--;
                    key = 1;
                }
                break;
            case 3:
                break;
            }
            break;
        }
        if ((gMain.newAndRepeatedKeys & R_BUTTON) == R_BUTTON)
        {
            PlaySE(SE_SELECT);
            switch (gTasks[id].data[ACS_CSRPOS])
            {
            case 0:
                if (gCurrentMove + 10 < (NUM_SPECIES - 1) + 1)
                    gCurrentMove += 10;
                else
                    gCurrentMove -= 400;
                key = 2;
                LoadBackAnimTestMon(gTasks[id].data[ACS_ACT1NO], 0, id, 0);
                if (sAnimDebugType)
                {
                    LoadBackAnimTestMon(gTasks[id].data[ACS_ACT2NO], 2, id, 0);
                }
                break;
            case 1:
                break;
            case 2:
                if (sBackAnimIdx + 10 < P_BACK_END - 1)
                {
                    sBackAnimIdx += 10;
                }
                else
                {
                    sBackAnimIdx = P_BACK_END - 1;
                }
                key = 1;
                break;
            case 3:
                break;
            }
            break;
        }
        if ((gMain.newAndRepeatedKeys & L_BUTTON) == L_BUTTON)
        {
            PlaySE(SE_SELECT);
            switch (gTasks[id].data[ACS_CSRPOS])
            {
            case 0:
                if (gCurrentMove - 10 > 1)
                    gCurrentMove -= 10;
                else
                    gCurrentMove += 400;
                key = 2;
                LoadBackAnimTestMon(gTasks[id].data[ACS_ACT1NO], 0, id, 0);
                if (sAnimDebugType)
                {
                    LoadBackAnimTestMon(gTasks[id].data[ACS_ACT2NO], 2, id, 0);
                }
                break;
            case 1:
                break;
            case 2:
                if (sBackAnimIdx - 10 > 0)
                {
                    sBackAnimIdx -= 10;
                }
                else
                {
                    sBackAnimIdx = 0;
                }
                key = 1;
                break;
            case 3:
                break;
            }
            break;
        }
        break;
    case ACS_SEQ_FILE:
        if ((gMain.newKeys & DPAD_UP) == DPAD_UP)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 0;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & DPAD_DOWN) == DPAD_DOWN)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 1;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & A_BUTTON) == A_BUTTON)
        {
            PlaySE(SE_SELECT);
            HandleAnimFileConfirm(id, gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & B_BUTTON) == B_BUTTON)
        {
            PlaySE(SE_SELECT);
            OpenAnimFileMenu(id, 1);
        }
        break;
    case ACS_SEQ_LOAD_CONFIRM:
        if ((gMain.newKeys & DPAD_UP) == DPAD_UP)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 0;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & DPAD_DOWN) == DPAD_DOWN)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 1;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & A_BUTTON) == A_BUTTON)
        {
            PlaySE(SE_SELECT);
            if (gTasks[id].data[ACS_CSRPOS2])
                OpenAnimFileMenu(id, 1);
            else
            {
                AnimTest_ReadFlash(SAVE_SEC, &sMonAnimIds, sizeof(sMonAnimIds) + sizeof(sMonAnimDelays));
                OpenAnimFileMenu(id, 1);
            }
            break;
        }
        if ((gMain.newKeys & B_BUTTON) == B_BUTTON)
        {
            PlaySE(SE_SELECT);
            OpenAnimFileMenu(id, 1);
        }
        break;
    case ACS_SEQ_SAVE_CONFIRM:
        if ((gMain.newKeys & DPAD_UP) == DPAD_UP)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 0;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & DPAD_DOWN) == DPAD_DOWN)
        {
            PlaySE(SE_SELECT);
            EraseAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            gTasks[id].data[ACS_CSRPOS2] = 1;
            DrawAnimSelectionCursor(gTasks[id].data[ACS_CSRPOS2]);
            break;
        }
        if ((gMain.newKeys & A_BUTTON) == A_BUTTON)
        {
            PlaySE(SE_SELECT);
            if (gTasks[id].data[ACS_CSRPOS2])
                OpenAnimFileMenu(id, 1);
            else
            {
                AnimTest_WriteFlash(SAVE_SEC, &sMonAnimIds, sizeof(sMonAnimIds) + sizeof(sMonAnimDelays));
                OpenAnimFileMenu(id, 1);
            }
            break;
        }
        if ((gMain.newKeys & B_BUTTON) == B_BUTTON)
        {
            PlaySE(SE_SELECT);
            OpenAnimFileMenu(id, 1);
        }
        break;
    }
    if (key)
    {
        BackStatusPut(key);
    }
}

static u8 SaveRamCheck(void)
{
    if (IdentifyFlash() == 0)
        return 0;
    else
        return 1;
}

static int AnimTest_WriteFlashSector(u16 sec, u8 *src, u32 size)
{
    while (TRUE)
    {
        if (ProgramFlashSectorAndVerify(sec, src) != 0)
            return FALSE;
        if (size <= SAVE_SECTOR_SIZE)
            break;

        size -= SAVE_SECTOR_SIZE;
        src += SAVE_SECTOR_SIZE;
        sec++;
    }
    return TRUE;
}

static int AnimTest_WriteFlash(u8 sec, void *src, u32 size)
{
    int res;
    if (SaveRamCheck())
        return 0;
    m4aSoundVSyncOff();
    res = AnimTest_WriteFlashSector(sec, src, size);
    m4aSoundVSyncOn();
    return res;
}

static void AnimTest_ReadFlash(u8 sec, void *src, u32 size)
{
    if (SaveRamCheck())
        return;
    ReadFlash(sec, 0, (u8 *)src, size);
}

#endif
