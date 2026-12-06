#include "agb_flash.h"
#include "debug_menu_internal.h"
#include "debug_message.h"
#include "menu.h"
#include "pokeblock.h"
#include "save.h"
#include "constants/species.h"
#include "gba/flash_internal.h"

#define LEVEL_MAX 100
// The ability option holds two settings: option % 3 picks the ability
// (0: species default, 1: first, 2: second), and option / 3 picks how the mon is made:
//   0-2: with the chosen gender, nature and Unown letter
//   3-5: the same, but the player's mon gets another OT and an obedience cap of 10, to test disobedience
//   6-8: with personality and OT ID 0
#define ABILITY_OPTION_MAX 8
#define BG_MAX 10
#define PARA_MAX 32
#define SOUND_FLAG_MAX 8

#define SAVE_SECTOR_SIZE 0x1000

#define DECODE_BUFFER ((void *)gDecompressionBuffer)

extern const u32 gUnusedGfx_OldCharmap[];
extern const u32 gUnusedTimemap_OldCharmap[];

const struct SecretBaseParty sUnusedSecretBaseParty = {0};

const u32 sBattleTypeFlags[] = {
    0,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER,
    0 | BATTLE_TYPE_TRAINER,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER,
    0 | BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK | BATTLE_TYPE_MULTI,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER | BATTLE_TYPE_TWO_OPPONENTS,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER | BATTLE_TYPE_MULTI
        | BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_TWO_OPPONENTS,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK
        | BATTLE_TYPE_MULTI | BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_TOWER_LINK_MULTI,
    0 | BATTLE_TYPE_TRAINER | BATTLE_TYPE_PALACE,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER | BATTLE_TYPE_PALACE,
    0 | BATTLE_TYPE_TRAINER | BATTLE_TYPE_ARENA,
    0 | BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER,
    BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER,
};

#define BATTLE_TYPE_COUNT sizeof(sBattleTypeFlags) / 4

EWRAM_DATA u32 gDebugAiFlags = 0;
EWRAM_DATA u32 sSpindaSpotsPersonality = 0; // Never read

EWRAM_DATA u32 gDebugBattleFlags = 0;
EWRAM_DATA bool8 sAnimDebugFlag = FALSE;

const u16 sBattleParamCoords[PARA_MAX + 1][5] = {
    {  2,  1,  2, NUM_SPECIES - 1, 1},
    { 18, 10,  2, LEVEL_MAX,       1},
    { 24, 14,  2, ITEMS_COUNT - 1, 0},
    { 46, 26,  2, ABILITY_OPTION_MAX,     0},
    { 48, 28,  2, 2,               0},
    { 52,  1,  4, NUM_SPECIES - 1, 0},
    { 68, 10,  4, LEVEL_MAX,       1},
    { 74, 14,  4, ITEMS_COUNT - 1, 0},
    { 96, 26,  4, ABILITY_OPTION_MAX,     0},
    { 98, 28,  4, 2,               0},
    {102,  1,  6, NUM_SPECIES - 1, 0},
    {118, 10,  6, LEVEL_MAX,       1},
    {124, 14,  6, ITEMS_COUNT - 1, 0},
    {146, 26,  6, ABILITY_OPTION_MAX,     0},
    {148, 28,  6, 2,               0},
    {152,  1,  8, NUM_SPECIES - 1, 0},
    {168, 10,  8, LEVEL_MAX,       1},
    {174, 14,  8, ITEMS_COUNT - 1, 0},
    {196, 26,  8, ABILITY_OPTION_MAX,     0},
    {198, 28,  8, 2,               0},
    {202,  1, 10, NUM_SPECIES - 1, 0},
    {218, 10, 10, LEVEL_MAX,       1},
    {224, 14, 10, ITEMS_COUNT - 1, 0},
    {246, 26, 10, ABILITY_OPTION_MAX,     0},
    {248, 28, 10, 2,               0},
    {252,  1, 12, NUM_SPECIES - 1, 0},
    {268, 10, 12, LEVEL_MAX,       1},
    {274, 14, 12, ITEMS_COUNT - 1, 0},
    {296, 26, 12, ABILITY_OPTION_MAX,     0},
    {298, 28, 12, 2,               0},
    {302,  3, 18, BATTLE_TYPE_COUNT,      1},
    {306,  8, 18, BG_MAX,          1},
    {314, 28, 18, BG_MAX,          1},
};

const u16 sMoveWinCoords[4][5] = {
    {316,  1, 14, MOVES_COUNT - 1, 1},
    {336, 12, 14, MOVES_COUNT - 1, 0},
    {356,  1, 16, MOVES_COUNT - 1, 0},
    {376, 12, 16, MOVES_COUNT - 1, 0},
};

const u16 sAbilityWinCoords[2][3] = {
    {396, 23, 14},
    {410, 23, 16},
};

#define OPT_START 424

static const struct Pokeblock sDummyPokeblocks[] = {
    { 1, 20,  0,  0,  0,  0, 20},
    { 2,  0, 20,  0,  0,  0, 20},
    { 3,  0,  0, 20,  0,  0, 20},
    { 4,  0,  0,  0, 20,  0, 20},
    { 5,  0,  0,  0,  0, 20, 20},
    { 6, 20,  0, 20,  0,  0, 20},
    { 7,  0, 20,  0, 20,  0, 20},
    { 8,  0,  0, 20,  0, 20, 20},
    { 9, 20,  0,  0, 20,  0, 20},
    {10,  0, 20,  0,  0, 20, 20},
    {11,  0,  2,  0,  2,  2,  0},
    {12,  3,  3,  3,  3,  3,  0},
    {13,  1,  1,  1,  1,  1,  1},
    {14, 20,  0,  0,  0,  0, 20},
    { 0,  0,  0,  0,  0,  0,  0},
};

EWRAM_DATA s16 sBattleMonData[2][35] = {{0}};
EWRAM_DATA s16 sBattleMoves[2][6][4] = {{{0}}};
EWRAM_DATA u8 sMonHeights[NUM_SPECIES - 1] = {0}; // Never read

u8 sPageIndex;
u8 sCursorX;
u8 sCursorY;
u8 sMoveCursorPos;

EWRAM_DATA int sSaveFlag = 0; // Never read

void DebugFightInit(void);
void DebugFightInit2(void);
void DebugFightMain(void);
void CB2_DebugBattleMoves(void);
void StartDebugBattle(void);
void PrintBattleParam(u8);
void PrintAllBattleParams(void);
void PrintBattleMove(void);
void PrintAllBattleMoves(void);
void PrintAbilityName(u8);
void PrintSoundFlags(void);
void PrintBattleOptions(void);
void DrawBattleCursor(void);
void EraseBattleCursor(void);
static void DrawMoveCursor(void);
static void EraseMoveCursor(void);
void ClearBattleDebugData(void);

static void VBlankCB_DebugBattle(void);

static int DebugBattle_WriteFlashSector(u16 sec, u8 *src, u32 size);
static int DebugBattle_WriteFlash(u8 sec, void *src, u32 size);
static void DebugBattle_ReadFlash(u8 sec, void *src, u32 size);

#define SAVE_SEC 0x1e

static const u16 sDebugBattlePalette[16] = {
    0x7FFF,
    0x2529,
    0x001F,
    0x03E0,
    0x7C00,
    0x03FF,
    0x7FE0,
    0x7C1F,
    0x675a, 0x0000, 0x0000, 0x779c, 0x7fff, 0x7f33, 0x72ef, 0x7fff,
};

static const struct BgTemplate sDebugBattleBgTemplates[] = {
    {0, 2, 15, 0, 0, 3, 0},
    {1, 0, 8, 1, 0, 3, 0},
};

#define BMP0_ID (0)

static const struct WindowTemplate sDebugBattleWindowTemplates[] = {
    {0, 0, 0, 30, 20, 15, 8},
    DUMMY_WIN_TEMPLATE,
};

static void InitBattleDebugScreen(void)
{
    SetVBlankCallback(NULL);

    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);

    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);

    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DebugDmaClearLarge(3, OAM, OAM_SIZE, 32);
    DebugDmaClearLarge(3, PLTT, PLTT_SIZE, 16);

    ResetPaletteFade();

    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sDebugBattleBgTemplates, 2);
    {
        ChangeBgX(0, 0, BG_COORD_SET);
        ChangeBgY(0, 0, BG_COORD_SET);
    }
    SetBgTilemapBuffer(0, (u16 *)AllocZeroed(0x800));

    InitWindows(sDebugBattleWindowTemplates);
    DeactivateAllTextPrinters();
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);

    FillWindowPixelBuffer(BMP0_ID, PIXEL_FILL(0));
    PutWindowTilemap(BMP0_ID);
    CopyWindowToVram(BMP0_ID, COPYWIN_FULL);

    ShowBg(0);
    ShowBg(1);
}

static void ExitBattleDebugScreen(void)
{
    FreeAllWindowBuffers();
    Free(GetBgTilemapBuffer(0));
}

static void PrintBattleDebugText(const u8 *msg, u16 x, u16 y)
{
    u8 col[3];

    col[0] = TEXT_COLOR_WHITE;
    col[1] = TEXT_COLOR_DARK_GRAY;
    col[2] = TEXT_COLOR_LIGHT_GRAY;

    AddTextPrinterParameterized4(BMP0_ID, FONT_NORMAL, x * 8, y * 8, 0, 0, col, 0, msg);
    ScheduleBgCopyTilemapToVram(0);
}

void DebugFightInit(void)
{
    Save_ResetSaveCounters();
    LoadGameSave(SAVE_NORMAL);
    if ((gSaveFileStatus == SAVE_STATUS_EMPTY)
     || (gSaveFileStatus == SAVE_STATUS_CORRUPT))
    {
        Sav2_ClearSetDefault();
    }
    SetPokemonCryStereo(gSaveBlock2Ptr->optionsSound);

    ClearBattleDebugData();
    gDebugBattleFlags = DEBUG_BATTLE_FLAG_DEBUG;
    DebugFightInit2();
    gDebugWork = 0;
}

void ClearBattleDebugData(void)
{
    int i;

    sBattleMonData[0][0] = SPECIES_TREECKO;
    sBattleMonData[1][0] = SPECIES_TREECKO;

    for (i = 1; i < PARA_MAX; i++)
    {
        sBattleMonData[0][i] = sBattleParamCoords[i][4];
        sBattleMonData[1][i] = sBattleParamCoords[i][4];
    }
    for (i = 0; i < 6; i++)
    {
        for (sMoveCursorPos = 0; sMoveCursorPos < 4; sMoveCursorPos++)
        {
            sBattleMoves[0][i][sMoveCursorPos] = sMoveWinCoords[sMoveCursorPos][4];
            sBattleMoves[1][i][sMoveCursorPos] = sMoveWinCoords[sMoveCursorPos][4];
        }
    }
}

void DebugFightInit2(void)
{
    int i;

    m4aSoundVSyncOff();
    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);

    InitBattleDebugScreen();

    EnableInterrupts(INTR_FLAG_VBLANK);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0
                | DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG1_ON
                | DISPCNT_OBJ_1D_MAP);
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    gBattle_BG2_X = 0;
    gBattle_BG2_Y = 0;
    gBattle_BG3_X = 0;
    gBattle_BG3_Y = 0;

    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);

    LZDecompressVram(gUnusedGfx_OldCharmap, (void *)BG_VRAM);
    LZDecompressWram(gUnusedTimemap_OldCharmap, DECODE_BUFFER);
    LoadPalette(sDebugBattlePalette, BG_PLTT_ID(0), 0x20);
    CpuCopy16(gPlttBufferUnfaded, gPlttBufferFaded, 0x200);
    Menu_LoadStdPalAt(BG_PLTT_ID(15));
    m4aSoundVSyncOn();
    SetVBlankCallback(VBlankCB_DebugBattle);

    SetMainCallback2(DebugFightMain);

    sPageIndex = 0;
    sCursorX = 0;
    sCursorY = 0;

    for (i = 0; i < PARA_MAX; i++)
    {
        PrintBattleParam(i);
    }

    for (sMoveCursorPos = 0; sMoveCursorPos < 4; sMoveCursorPos++)
    {
        PrintBattleMove();
    }

    PrintAbilityName(sCursorY * 5);

    PrintSoundFlags();
    PrintBattleOptions();

    sMoveCursorPos = 0;
    DrawBattleCursor();

    if (sBattleMonData[0][34] == 8)
    {
        StartDebugBattle();
    }
    else
    {
        for (i = 0; i < (int)sizeof(gBattleStruct->debugMetronomeMove); i++)
            ((u8 *)gBattleStruct->debugMetronomeMove)[i] = 0;
    }
}

static void FillBattleStrBuffer(u8 chr, u8 len)
{
    int i;

    for (i = 0; i < len; i++)
        gBattleTextBuff1[i] = chr;
    gBattleTextBuff1[i] = EOS;
}

static void UpdateBattleMonGender(u8 flg)
{
    switch (gSpeciesInfo[sBattleMonData[sPageIndex][sCursorY * 5]].genderRatio)
    {
    case MON_MALE:
        sBattleMonData[sPageIndex][4 + sCursorY * 5] = 2;
        break;
    case MON_FEMALE:
        sBattleMonData[sPageIndex][4 + sCursorY * 5] = 3;
        break;
    case MON_GENDERLESS:
        sBattleMonData[sPageIndex][4 + sCursorY * 5] = 4;
        break;
    default:
        sBattleMonData[sPageIndex][4 + sCursorY * 5] &= 1;
        if (flg)
            sBattleMonData[sPageIndex][4 + sCursorY * 5] ^= 1;
        else
            sBattleMonData[sPageIndex][4 + sCursorY * 5] = 0;
        break;
    }
}

void CycleBattleOption(u8 flg, u8 max)
{
    switch (flg)
    {
    case 0:
        if (sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] > 1)
        {
            sBattleMonData[sPageIndex][sCursorX + sCursorY * 5]--;
            sBattleMonData[sPageIndex ^ 1][sCursorX + sCursorY * 5]--;
        }
        else
        {
            sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] = max;
            sBattleMonData[sPageIndex ^ 1][sCursorX + sCursorY * 5] = max;
        }
        break;
    case 1:
        sBattleMonData[sPageIndex][sCursorX + sCursorY * 5]++;
        sBattleMonData[sPageIndex ^ 1][sCursorX + sCursorY * 5]++;
        if (sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] > max)
        {
            sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] = 1;
            sBattleMonData[sPageIndex ^ 1][sCursorX + sCursorY * 5] = 1;
        }
        break;
    case 2:
    case 3:
        break;
    }
}

void DebugFightMain(void)
{
    int i;
    if (gMain.heldKeysRaw == (SELECT_BUTTON | L_BUTTON))
    {
        DoSoftReset();
    }

    if (gMain.newKeysRaw == SELECT_BUTTON)
    {
        if (sCursorY < 6)
        {
            sMoveCursorPos = 0;
            DrawMoveCursor();
            SetMainCallback2(CB2_DebugBattleMoves);
        }
        if ((sCursorX == 0) && (sCursorY == 6))
        {
            gMain.savedCallback = DebugFightInit2;
            CreateMon(&gPlayerParty[0], sBattleMonData[0][0], sBattleMonData[0][1], USE_RANDOM_IVS,
                      FALSE, 0, OT_ID_PLAYER_ID, 0);
            for (i = 0; i < 4; i++)
            {
                SetMonData(&gPlayerParty[0], MON_DATA_MOVE1 + i, (u8 *)&sBattleMoves[0][0][i]);
                SetMonData(&gPlayerParty[0], MON_DATA_PP1 + i, (u8 *)&gBattleMoves[sBattleMoves[0][0][i]].pp);
            }
            switch (sBattleMonData[0][30])
            {
            case 1:
                gCB2_AfterEvolution = DebugFightInit2;
                BeginEvolutionScene(&gPlayerParty[0], sBattleMonData[0][5], TRUE, 0);
                break;
            case 2:
                DebugAnimTest_InitFront(1);
                break;
            }
        }
        if ((sCursorX == 1) && (sCursorY == 6))
        {
            i = gSaveBlock2Ptr->optionsBattleSceneOff;
            i |= (gSaveBlock2Ptr->optionsSound << 1);
            i++;
            if (i == 4)
                i = 0;
            gSaveBlock2Ptr->optionsBattleSceneOff = i & 1;
            gSaveBlock2Ptr->optionsSound = (i & 2) >> 1;
            SetPokemonCryStereo(gSaveBlock2Ptr->optionsSound);
            PrintBattleOptions();
        }
        switch (sCursorX + sCursorY * 5)
        {
        case 32:
            gDebugBattleFlags ^= DEBUG_BATTLE_FLAG_MOVE_POINTS;
            if (gDebugBattleFlags & DEBUG_BATTLE_FLAG_MOVE_POINTS)
            {
                PlaySE(SE_SELECT);
            }
            else
            {
                PlaySE(SE_BOO);
            }
            break;
        case 33:
            PlayRecordedBattle(DebugFightInit2);
            break;
        case 34:
            if ((sBattleMonData[0][30] < 5) || (sBattleMonData[0][30] == 8))
            {
                break;
            }
            PlaySE(SE_SELECT);
            MoveRecordedBattleToSaveData();
            break;
        }
    }

    if (gMain.newKeysRaw == START_BUTTON)
    {
        StartDebugBattle();
    }

    if (gMain.newKeysRaw == DPAD_UP)
    {
        EraseBattleCursor();
        if (sCursorY)
        {
            if (sCursorX == 5)
            {
                sCursorX = 4;
            }
            sCursorY--;
        }
        else
        {
            sCursorY = 6;
        }
        PrintAllBattleMoves();
        PrintAbilityName(sCursorY * 5);
        DrawBattleCursor();
    }
    if (gMain.newKeysRaw == DPAD_DOWN)
    {
        EraseBattleCursor();
        if (sCursorY == 6)
        {
            if (sCursorX == 5)
            {
                sCursorX = 4;
            }
            sCursorY = 0;
        }
        else
        {
            sCursorY++;
        }
        PrintAllBattleMoves();
        PrintAbilityName(sCursorY * 5);
        DrawBattleCursor();
    }

    if (gMain.newKeysRaw == DPAD_LEFT)
    {
        EraseBattleCursor();
        if (sCursorX)
            sCursorX--;
        else
        {
            if (sPageIndex != 0)
            {
                sPageIndex = 0;
                if (sCursorY == 6)
                {
                    sCursorX = 5;
                }
                else
                {
                    sCursorX = 4;
                }
                gBattle_BG1_X = 0x000;
                PrintAllBattleParams();
                PrintAllBattleMoves();
                PrintAbilityName(sCursorY * 5);
            }
        }
        DrawBattleCursor();
    }
    if (gMain.newKeysRaw == DPAD_RIGHT)
    {
        EraseBattleCursor();
        if (sCursorX < 4)
            sCursorX++;
        else
        {
            if (sCursorY == 6)
            {
                if (sCursorX != 5)
                {
                    sCursorX++;
                }
                else
                {
                    if (sPageIndex == 0)
                    {
                        sPageIndex = 1;
                        sCursorX = 0;
                        gBattle_BG1_X = 0x100;
                        PrintAllBattleParams();
                        PrintAllBattleMoves();
                        PrintAbilityName(sCursorY * 5);
                    }
                }
            }
            else
            {
                if (sPageIndex == 0)
                {
                    sPageIndex = 1;
                    sCursorX = 0;
                    gBattle_BG1_X = 0x100;
                    PrintAllBattleParams();
                    PrintAllBattleMoves();
                    PrintAbilityName(sCursorY * 5);
                }
            }
        }
        DrawBattleCursor();
    }

    if ((gMain.newAndRepeatedKeys & B_BUTTON) != 0)
    {
        switch (sCursorX + sCursorY * 5)
        {
        case 32:
            ClearBattleDebugData();
            PrintAllBattleParams();
            PrintAllBattleMoves();
            PrintSoundFlags();
            PrintBattleOptions();
            PrintAbilityName(sCursorY * 5);
            break;
        case 33:
            DebugBattle_ReadFlash(SAVE_SEC, &sBattleMonData, sizeof(sBattleMonData) + sizeof(sBattleMoves));
            PrintAllBattleParams();
            PrintAllBattleMoves();
            PrintSoundFlags();
            PrintBattleOptions();
            PrintAbilityName(sCursorY * 5);
            break;
        case 34:
            DebugBattle_WriteFlash(SAVE_SEC, &sBattleMonData, sizeof(sBattleMonData) + sizeof(sBattleMoves));
            break;
        case 35:
            if (sBattleMonData[0][34])
            {
                sBattleMonData[0][34]--;
                sBattleMonData[1][34]--;
            }
            else
            {
                sBattleMonData[0][34] = SOUND_FLAG_MAX;
                sBattleMonData[1][34] = SOUND_FLAG_MAX;
            }
            PrintSoundFlags();
            break;
        case 30:
            CycleBattleOption(0, BATTLE_TYPE_COUNT);
            PrintBattleParam(sCursorX + sCursorY * 5);
            break;
        case 31:
            CycleBattleOption(0, BG_MAX);
            PrintBattleParam(sCursorX + sCursorY * 5);
            break;
        default:
            if ((sCursorX == 4) && (sCursorY < 6))
                UpdateBattleMonGender(1);
            else
            {
                sBattleMonData[sPageIndex][sCursorX + sCursorY * 5]--;
                if (sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] < sBattleParamCoords[sCursorX + sCursorY * 5][4])
                    sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] = sBattleParamCoords[sCursorX + sCursorY * 5][3];
            }
            if (sCursorX == 0)
            {
                UpdateBattleMonGender(0);
                PrintBattleParam(4 + sCursorY * 5);
            }
            PrintBattleParam(sCursorX + sCursorY * 5);
            PrintAbilityName(sCursorY * 5);
            break;
        }
    }
    if ((gMain.newAndRepeatedKeys & A_BUTTON) != 0)
    {
        switch (sCursorX + sCursorY * 5)
        {
        case 32:
            ClearBattleDebugData();
            PrintAllBattleParams();
            PrintAllBattleMoves();
            PrintSoundFlags();
            PrintBattleOptions();
            PrintAbilityName(sCursorY * 5);
            break;
        case 33:
            DebugBattle_ReadFlash(SAVE_SEC, &sBattleMonData, sizeof(sBattleMonData) + sizeof(sBattleMoves));
            PrintAllBattleParams();
            PrintAllBattleMoves();
            PrintSoundFlags();
            PrintBattleOptions();
            PrintAbilityName(sCursorY * 5);
            break;
        case 34:
            DebugBattle_WriteFlash(SAVE_SEC, &sBattleMonData, sizeof(sBattleMonData) + sizeof(sBattleMoves));
            break;
        case 35:
            if (sBattleMonData[0][34] < SOUND_FLAG_MAX)
            {
                sBattleMonData[0][34]++;
                sBattleMonData[1][34]++;
            }
            else
            {
                sBattleMonData[0][34] = 0;
                sBattleMonData[1][34] = 0;
            }
            PrintSoundFlags();
            break;
        case 30:
            CycleBattleOption(1, BATTLE_TYPE_COUNT);
            PrintBattleParam(sCursorX + sCursorY * 5);
            break;
        case 31:
            CycleBattleOption(1, BG_MAX);
            PrintBattleParam(sCursorX + sCursorY * 5);
            break;
        default:
            if ((sCursorX == 4) && (sCursorY < 6))
                UpdateBattleMonGender(1);
            else
            {
                sBattleMonData[sPageIndex][sCursorX + sCursorY * 5]++;
                if (sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] > sBattleParamCoords[sCursorX + sCursorY * 5][3])
                    sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] = sBattleParamCoords[sCursorX + sCursorY * 5][4];
            }
            if (sCursorX == 0)
            {
                UpdateBattleMonGender(0);
                PrintBattleParam(4 + sCursorY * 5);
            }
            PrintBattleParam(sCursorX + sCursorY * 5);
            PrintAbilityName(sCursorY * 5);
            break;
        }
    }

    if ((gMain.newAndRepeatedKeys & L_BUTTON) != 0)
    {
        if ((sCursorX == 4) && (sCursorY < 6))
            UpdateBattleMonGender(1);
        else
        {
            if (sCursorX + sCursorY * 5 == 30)
            {
                CycleBattleOption(2, 0);
            }
            else
            {
                sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] -= 10;
                while (sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] < sBattleParamCoords[sCursorX + sCursorY * 5][4])
                    sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] += sBattleParamCoords[sCursorX + sCursorY * 5][3];
            }
        }
        if (sCursorX == 0)
        {
            UpdateBattleMonGender(0);
            PrintBattleParam(4 + sCursorY * 5);
        }
        PrintBattleParam(sCursorX + sCursorY * 5);
        PrintAbilityName(sCursorY * 5);
    }
    if ((gMain.newAndRepeatedKeys & R_BUTTON) != 0)
    {
        if ((sCursorX == 4) && (sCursorY < 6))
            UpdateBattleMonGender(1);
        else
        {
            if (sCursorX + sCursorY * 5 == 30)
                CycleBattleOption(3, 0);
            else
            {
                sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] += 10;
                while (sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] > sBattleParamCoords[sCursorX + sCursorY * 5][3])
                    sBattleMonData[sPageIndex][sCursorX + sCursorY * 5] -= sBattleParamCoords[sCursorX + sCursorY * 5][3];
            }
        }
        if (sCursorX == 0)
        {
            UpdateBattleMonGender(0);
            PrintBattleParam(4 + sCursorY * 5);
        }
        PrintBattleParam(sCursorX + sCursorY * 5);
        PrintAbilityName(sCursorY * 5);
    }
    AnimateSprites();
    BuildOamBuffer();
}

void CB2_DebugBattleMoves(void)
{
    u8 csrpos;

    csrpos = sCursorX + sCursorY * 5;

    if (gMain.heldKeysRaw == (SELECT_BUTTON | L_BUTTON))
    {
        DoSoftReset();
    }

    if (gMain.newKeysRaw == SELECT_BUTTON)
    {
        EraseMoveCursor();
        SetMainCallback2(DebugFightMain);
    }

    if (gMain.newKeysRaw == START_BUTTON)
    {
        StartDebugBattle();
    }

    if ((gMain.newKeysRaw == DPAD_UP) || (gMain.newKeysRaw == DPAD_DOWN))
    {
        EraseMoveCursor();
        sMoveCursorPos ^= 2;
        DrawMoveCursor();
    }

    if ((gMain.newKeysRaw == DPAD_LEFT) || (gMain.newKeysRaw == DPAD_RIGHT))
    {
        EraseMoveCursor();
        sMoveCursorPos ^= 1;
        DrawMoveCursor();
    }

    if ((gMain.newAndRepeatedKeys & B_BUTTON) != 0)
    {
        sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos]--;
        if (sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] < sMoveWinCoords[sMoveCursorPos][4])
            sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] = sMoveWinCoords[sMoveCursorPos][3];
        PrintBattleMove();
    }

    if ((gMain.newAndRepeatedKeys & A_BUTTON) != 0)
    {
        sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos]++;
        if (sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] > sMoveWinCoords[sMoveCursorPos][3])
            sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] = sMoveWinCoords[sMoveCursorPos][4];
        PrintBattleMove();
    }

    if ((gMain.newAndRepeatedKeys & L_BUTTON) != 0)
    {
        sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] -= 10;
        while (sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] < sMoveWinCoords[sMoveCursorPos][4])
            sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] += sMoveWinCoords[sMoveCursorPos][3];
        PrintBattleMove();
    }

    if ((gMain.newAndRepeatedKeys & R_BUTTON) != 0)
    {
        sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] += 10;
        while (sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] > sMoveWinCoords[sMoveCursorPos][3])
            sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos] -= sMoveWinCoords[sMoveCursorPos][3];
        PrintBattleMove();
    }

    AnimateSprites();
    BuildOamBuffer();
}

void StartDebugBattle(void)
{
    int i, j;
    u8 sex;
    u8 chr;
    u8 annon = 0;

    gDebugMainFlag = TRUE;
    sAnimDebugFlag ^= TRUE;

    StringCopy(gSaveBlock2Ptr->playerName, gDebugText_FightNames[sPageIndex * 2]);
    gSaveBlock2Ptr->playerGender = sPageIndex;

    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();

    i = sBattleMonData[0][30];

    gFixedRngFlag = FALSE;
    gBattleTypeFlags = sBattleTypeFlags[i - 1];
    gBattleEnvironment = sBattleMonData[0][31] - 1;

    if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
        EnterSafariMode();
    if ((sBattleMonData[0][30] >= 2)
     && (sBattleMonData[0][30] <= 4))
        gTrainerBattleOpponent_A = (Random() & 7) + 1;

    if (gBattleTypeFlags & BATTLE_TYPE_FRONTIER)
    {
        gFacilityTrainers = gBattleFrontierTrainers;
        gTrainerBattleOpponent_A = 1;
        gTrainerBattleOpponent_B = 2;
    }

    if ((sBattleMonData[0][30] == 9) && (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS))
    {
        gPartnerTrainerId = 0;
        gTrainerBattleOpponent_A = 1;
        gTrainerBattleOpponent_B = 2;
    }

    gPlayerPartyCount = 0;

    for (i = 0; i < 30; i += 5)
    {
        if (sBattleMonData[0][i] != 0)
        {
            switch (sBattleMonData[0][i + 4])
            {
            case 0:
            case 2:
                sex = MON_MALE;
                break;
            case 1:
            case 3:
                sex = MON_FEMALE;
                break;
            default:
                sex = MON_GENDERLESS;
                break;
            }
            if ((sBattleMonData[0][i] == SPECIES_UNOWN) && (i + 5 < 30))
            {
                annon = sBattleMonData[0][i + 2 + 5];
                chr = NATURE_HARDY;
            }
            else
            {
                annon = 0;
                chr = sBattleMonData[0][i + 2 + 5] % 25;
            }
            if (sBattleMonData[0][i + 3] > 5)
            {
                CreateMon(&gEnemyParty[i / 5], sBattleMonData[0][i], sBattleMonData[0][i + 1], 0,
                          TRUE, 0, OT_ID_PRESET, 0);
            }
            else
            {
                CreateMonWithGenderNatureLetter(&gEnemyParty[i / 5],
                                                sBattleMonData[0][i],
                                                sBattleMonData[0][i + 1],
                                                0, sex, chr, annon);
            }
        }
        SetMonData(&gEnemyParty[i / 5], MON_DATA_HELD_ITEM, (u8 *)&sBattleMonData[0][i + 2]);
        if ((sBattleMonData[0][i + 2] <= LAST_BALL)
         && (sBattleMonData[0][i + 2] > 0))
            SetMonData(&gEnemyParty[i / 5], MON_DATA_POKEBALL, (u8 *)&sBattleMonData[0][i + 2]);
        if ((sBattleMonData[0][i + 3] != 0) && (sBattleMonData[0][i + 3] != 3) && (sBattleMonData[0][i + 3] != 6))
        {
            if (sBattleMonData[0][i + 3] < 3)
                j = sBattleMonData[0][i + 3] - 1;
            else if (sBattleMonData[0][i + 3] < 6)
                j = sBattleMonData[0][i + 3] - 4;
            else
                j = sBattleMonData[0][i + 3] - 7;
            SetMonData(&gEnemyParty[i / 5], MON_DATA_ABILITY_NUM, (u8 *)&j);
        }
        if (sBattleMonData[1][i] != 0)
        {
            switch (sBattleMonData[1][i + 4])
            {
            case 0:
            case 2:
                sex = MON_MALE;
                break;
            case 1:
            case 3:
                sex = MON_FEMALE;
                break;
            default:
                sex = MON_GENDERLESS;
                break;
            }
            if ((sBattleMonData[1][i] == SPECIES_UNOWN) && (i + 5 < 30))
            {
                annon = sBattleMonData[1][i + 2 + 5];
                chr = NATURE_HARDY;
            }
            else
            {
                annon = 0;
                chr = sBattleMonData[1][i + 2 + 5] % 25;
            }
            if (sBattleMonData[1][i + 3] > 5)
            {
                CreateMon(&gPlayerParty[i / 5], sBattleMonData[1][i], sBattleMonData[1][i + 1], 0,
                          TRUE, 0, OT_ID_PRESET, 0);
            }
            else
            {
                CreateMonWithGenderNatureLetter(&gPlayerParty[i / 5], sBattleMonData[1][i], sBattleMonData[1][i + 1], 0,
                                                sex, chr, annon);
            }
            gPlayerPartyCount++;
        }
        SetMonData(&gPlayerParty[i / 5], MON_DATA_HELD_ITEM, (u8 *)&sBattleMonData[1][i + 2]);
        if ((sBattleMonData[0][i + 2] <= LAST_BALL)
         && (sBattleMonData[0][i + 2] > 0))
            SetMonData(&gPlayerParty[i / 5], MON_DATA_POKEBALL, (u8 *)&sBattleMonData[1][i + 2]);
        if ((sBattleMonData[1][i + 3] != 0) && (sBattleMonData[1][i + 3] != 3) && (sBattleMonData[1][i + 3] != 6))
        {
            if (sBattleMonData[1][i + 3] < 3)
                j = sBattleMonData[1][i + 3] - 1;
            else if (sBattleMonData[1][i + 3] < 6)
                j = sBattleMonData[1][i + 3] - 4;
            else
                j = sBattleMonData[1][i + 3] - 7;
            SetMonData(&gPlayerParty[i / 5], MON_DATA_ABILITY_NUM, (u8 *)&j);
        }
        if ((sBattleMonData[1][i + 3] > 2) && (sBattleMonData[1][i + 3] < 6))
        {
            SetMonData(&gPlayerParty[i / 5], MON_DATA_OT_NAME, (u8 *)&gDebugText_FightNames[4]);
            gDebugBattleFlags |= DEBUG_BATTLE_FLAG_NO_BADGE;
        }
    }
    for (j = 0; j < 6; j++)
    {
        for (i = 0; i < 4; i++)
        {
            SetMonData(&gEnemyParty[j], MON_DATA_MOVE1 + i, (u8 *)&sBattleMoves[0][j][i]);
            SetMonData(&gEnemyParty[j], MON_DATA_PP1 + i, (u8 *)&gBattleMoves[sBattleMoves[0][j][i]].pp);
            SetMonData(&gPlayerParty[j], MON_DATA_MOVE1 + i, (u8 *)&sBattleMoves[1][j][i]);
            SetMonData(&gPlayerParty[j], MON_DATA_PP1 + i, (u8 *)&gBattleMoves[sBattleMoves[1][j][i]].pp);
        }
    }

    if (sBattleMonData[0][34] == 8)
    {
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_AUTO;
        PlayBattleBGM();
    }
    else if (sBattleMonData[0][34] == 7)
    {
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_NO_AI_ITEM;
        PlayBattleBGM();
    }
    else if (sBattleMonData[0][34] == 6)
    {
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_TRAINER;
        if (sBattleMonData[0][2] >= 6)
            *&gBattleStruct->debugTrainerPicId = sBattleMonData[0][2] - 2;
        else
            *&gBattleStruct->debugTrainerPicId = sBattleMonData[0][2];
        PlayBattleBGM();
    }
    else if (sBattleMonData[0][34] == 5)
    {
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_AI_DEBUG | DEBUG_BATTLE_FLAG_NO_AI_ITEM;
        PlayBattleBGM();
    }
    else
    {
        if ((sBattleMonData[0][34] & 1) == 0)
            PlayBattleBGM();
        if (sBattleMonData[0][34] & 2)
            gDebugBattleFlags |= DEBUG_BATTLE_FLAG_MOVE_DEBUG;
        if (sBattleMonData[0][34] & 4)
            gDebugBattleFlags |= (DEBUG_BATTLE_FLAG_MOVE_DEBUG | DEBUG_BATTLE_FLAG_PARTY_ATTACK);
    }

    gMain.savedCallback = DebugFightInit2;
    ExitBattleDebugScreen();
    SetMainCallback2(CB2_InitBattle);

    ClearBag();
    AddBagItem(1, 10);
    AddBagItem(2, 10);
    AddBagItem(3, 10);
    AddBagItem(4, 10);
    AddBagItem(5, 10);
    AddBagItem(6, 10);
    AddBagItem(7, 10);
    AddBagItem(8, 10);
    AddBagItem(9, 10);
    AddBagItem(10, 10);
    AddBagItem(11, 10);
    AddBagItem(12, 10);
    AddBagItem(ITEM_FULL_RESTORE, 99);
    AddBagItem(ITEM_MAX_POTION, 99);
    AddBagItem(ITEM_MAX_REVIVE, 99);
    AddBagItem(ITEM_ETHER, 99);
    AddBagItem(ITEM_MAX_ETHER, 99);
    AddBagItem(ITEM_MAX_ELIXIR, 99);
    AddBagItem(ITEM_GUARD_SPEC, 99);
    AddBagItem(ITEM_DIRE_HIT, 99);
    AddBagItem(ITEM_X_ATTACK, 99);
    AddBagItem(ITEM_X_DEFEND, 99);
    AddBagItem(ITEM_X_SPEED, 99);
    AddBagItem(ITEM_X_ACCURACY, 99);
    AddBagItem(ITEM_POKE_DOLL, 99);

    for (i = 0; i < 15; i++)
        AddPokeblock((struct Pokeblock *)&sDummyPokeblocks[i]);
}

static void VBlankCB_DebugBattle(void)
{
    DmaCopy16(3, DECODE_BUFFER, (void *)(BG_VRAM + 8 * 0x800), 0x1000);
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
}

void HBlankCB_DebugPokemonHeight(void)
{
}

void VBlankCB_DebugPokemonHeight(void)
{
    ChangeBgX(0, gBattle_BG0_X << 8, BG_COORD_SET);
    ChangeBgY(0, gBattle_BG0_Y << 8, BG_COORD_SET);
    ChangeBgX(1, gBattle_BG1_X << 8, BG_COORD_SET);
    ChangeBgY(1, gBattle_BG1_Y << 8, BG_COORD_SET);
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
    ScanlineEffect_InitHBlankDmaTransfer();
}

void PrintAllBattleParams(void)
{
    int i;
    for (i = 0; i < PARA_MAX; i++)
    {
        PrintBattleParam(i);
    }
}

void PrintAllBattleMoves(void)
{
    int i;
    i = sMoveCursorPos;
    for (sMoveCursorPos = 0; sMoveCursorPos < 4; sMoveCursorPos++)
    {
        PrintBattleMove();
    }
    sMoveCursorPos = i;
}

void PrintBattleParam(u8 pos)
{
    int i;
    switch (pos)
    {
    case 0:
    case 5:
    case 10:
    case 15:
    case 20:
    case 25:
        FillBattleStrBuffer(CHAR_SPACE, 8);
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);

        ConvertIntToDecimalStringN(gBattleTextBuff1, sBattleMonData[sPageIndex][pos], STR_CONV_MODE_LEADING_ZEROS, 3);
        StringAppend(gBattleTextBuff1, gSpeciesNames[sBattleMonData[sPageIndex][pos]]);
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);
        break;
    case 1:
    case 6:
    case 11:
    case 16:
    case 21:
    case 26:
        ConvertIntToDecimalStringN(gBattleTextBuff1, sBattleMonData[sPageIndex][pos], STR_CONV_MODE_LEADING_ZEROS, 3);
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);
        break;
    case 2:
    case 7:
    case 12:
    case 17:
    case 22:
    case 27:
        FillBattleStrBuffer(CHAR_SPACE, 11);
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);

        ConvertIntToDecimalStringN(gBattleTextBuff1, sBattleMonData[sPageIndex][pos], STR_CONV_MODE_LEADING_ZEROS, 3);
        if (sBattleMonData[sPageIndex][pos])
            StringAppend(gBattleTextBuff1, GetItemName(sBattleMonData[sPageIndex][pos]));
        else
            StringAppend(gBattleTextBuff1, gDebugText_FightNoItem);
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);
        break;
    case 4:
    case 9:
    case 14:
    case 19:
    case 24:
    case 29:
        FillBattleStrBuffer(CHAR_SPACE, 2);
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);
        i = 0;
        switch (sBattleMonData[sPageIndex][pos])
        {
        case 0:
            gBattleTextBuff1[i++] = CHAR_MALE;
            break;
        case 1:
            gBattleTextBuff1[i++] = CHAR_FEMALE;
            break;
        case 2:
            gBattleTextBuff1[i++] = CHAR_MALE;
            gBattleTextBuff1[i++] = CHAR_MALE;
            break;
        case 3:
            gBattleTextBuff1[i++] = CHAR_FEMALE;
            gBattleTextBuff1[i++] = CHAR_FEMALE;
            break;
        default:
            gBattleTextBuff1[i++] = CHAR_QUESTION_MARK;
            break;
        }
        gBattleTextBuff1[i] = EOS;
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);
        break;
    case 30:
        ConvertIntToDecimalStringN(gBattleTextBuff1, sBattleMonData[sPageIndex][pos], STR_CONV_MODE_LEADING_ZEROS, 2);
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);
        break;
    case 31:
        PrintBattleDebugText(gDebugText_FightBackgrounds[sBattleMonData[sPageIndex][pos] - 1], sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);
        break;
    case 32:
    case 33:
    case 34:
        break;
    default:
        ConvertIntToDecimalStringN(gBattleTextBuff1, sBattleMonData[sPageIndex][pos], STR_CONV_MODE_LEADING_ZEROS, 1);
        PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[pos][1], sBattleParamCoords[pos][2]);
        break;
    }
}

void PrintBattleMove(void)
{
    u8 csrpos;

    csrpos = sCursorX + sCursorY * 5;

    if (csrpos >= 30)
        return;
    FillBattleStrBuffer(CHAR_SPACE, 10);

    PrintBattleDebugText(gBattleTextBuff1, sMoveWinCoords[sMoveCursorPos][1], sMoveWinCoords[sMoveCursorPos][2]);

    ConvertIntToDecimalStringN(gBattleTextBuff1, sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos], STR_CONV_MODE_LEADING_ZEROS, 3);
    StringAppend(gBattleTextBuff1, gMoveNames[sBattleMoves[sPageIndex][csrpos / 5][sMoveCursorPos]]);
    PrintBattleDebugText(gBattleTextBuff1, sMoveWinCoords[sMoveCursorPos][1], sMoveWinCoords[sMoveCursorPos][2]);
}

void PrintAbilityName(u8 pos)
{
    if (pos < 30)
    {
        FillBattleStrBuffer(CHAR_SPACE, 7);
        PrintBattleDebugText(gBattleTextBuff1, sAbilityWinCoords[0][1], sAbilityWinCoords[0][2]);

        StringCopy(gBattleTextBuff1, gAbilityNames[gSpeciesInfo[sBattleMonData[sPageIndex][pos]].abilities[0]]);
        PrintBattleDebugText(gBattleTextBuff1, sAbilityWinCoords[0][1], sAbilityWinCoords[0][2]);

        FillBattleStrBuffer(CHAR_SPACE, 7);
        PrintBattleDebugText(gBattleTextBuff1, sAbilityWinCoords[1][1], sAbilityWinCoords[1][2]);

        StringCopy(gBattleTextBuff1, gAbilityNames[gSpeciesInfo[sBattleMonData[sPageIndex][pos]].abilities[1]]);
        PrintBattleDebugText(gBattleTextBuff1, sAbilityWinCoords[1][1], sAbilityWinCoords[1][2]);
    }
    else
    {
        StringCopy(gBattleTextBuff1, gAbilityNames[0]);
        PrintBattleDebugText(gBattleTextBuff1, sAbilityWinCoords[0][1], sAbilityWinCoords[0][2]);
        PrintBattleDebugText(gBattleTextBuff1, sAbilityWinCoords[1][1], sAbilityWinCoords[1][2]);
    }
}

void PrintSoundFlags(void)
{
    ConvertIntToDecimalStringN(gBattleTextBuff1, sBattleMonData[0][34], STR_CONV_MODE_LEFT_ALIGN, 1);
    PrintBattleDebugText(gBattleTextBuff1, sBattleParamCoords[PARA_MAX][1], sBattleParamCoords[PARA_MAX][2]);
}

void PrintBattleOptions(void)
{
    if (gSaveBlock2Ptr->optionsBattleSceneOff)
        PrintBattleDebugText(gDebugText_FightOff, 21 + 32 * sPageIndex, 0);
    else
        PrintBattleDebugText(gDebugText_FightOn, 21 + 32 * sPageIndex, 0);

    if (gSaveBlock2Ptr->optionsSound)
        PrintBattleDebugText(gDebugText_FightStereo, 24 + 32 * sPageIndex, 0);
    else
        PrintBattleDebugText(gDebugText_FightMono, 24 + 32 * sPageIndex, 0);
}

const int CsrPosTbl[2][36] = {
    {
     0 * 2 +  3 * 0x40,  9 * 2 +  3 * 0x40, 13 * 2 +  3 * 0x40, 25 * 2 +  3 * 0x40, 27 * 2 +  3 * 0x40,
     0 * 2 +  5 * 0x40,  9 * 2 +  5 * 0x40, 13 * 2 +  5 * 0x40, 25 * 2 +  5 * 0x40, 27 * 2 +  5 * 0x40,
     0 * 2 +  7 * 0x40,  9 * 2 +  7 * 0x40, 13 * 2 +  7 * 0x40, 25 * 2 +  7 * 0x40, 27 * 2 +  7 * 0x40,
     0 * 2 +  9 * 0x40,  9 * 2 +  9 * 0x40, 13 * 2 +  9 * 0x40, 25 * 2 +  9 * 0x40, 27 * 2 +  9 * 0x40,
     0 * 2 + 11 * 0x40,  9 * 2 + 11 * 0x40, 13 * 2 + 11 * 0x40, 25 * 2 + 11 * 0x40, 27 * 2 + 11 * 0x40,
     0 * 2 + 13 * 0x40,  9 * 2 + 13 * 0x40, 13 * 2 + 13 * 0x40, 25 * 2 + 13 * 0x40, 27 * 2 + 13 * 0x40,
     0 * 2 + 19 * 0x40,  5 * 2 + 19 * 0x40, 12 * 2 + 19 * 0x40, 17 * 2 + 19 * 0x40, 22 * 2 + 19 * 0x40, 27 * 2 + 19 * 0x40,
    },
    {
     0 * 2 +  3 * 0x40 + 0x800,  9 * 2 +  3 * 0x40 + 0x800, 13 * 2 +  3 * 0x40 + 0x800, 25 * 2 +  3 * 0x40 + 0x800, 27 * 2 +  3 * 0x40 + 0x800,
     0 * 2 +  5 * 0x40 + 0x800,  9 * 2 +  5 * 0x40 + 0x800, 13 * 2 +  5 * 0x40 + 0x800, 25 * 2 +  5 * 0x40 + 0x800, 27 * 2 +  5 * 0x40 + 0x800,
     0 * 2 +  7 * 0x40 + 0x800,  9 * 2 +  7 * 0x40 + 0x800, 13 * 2 +  7 * 0x40 + 0x800, 25 * 2 +  7 * 0x40 + 0x800, 27 * 2 +  7 * 0x40 + 0x800,
     0 * 2 +  9 * 0x40 + 0x800,  9 * 2 +  9 * 0x40 + 0x800, 13 * 2 +  9 * 0x40 + 0x800, 25 * 2 +  9 * 0x40 + 0x800, 27 * 2 +  9 * 0x40 + 0x800,
     0 * 2 + 11 * 0x40 + 0x800,  9 * 2 + 11 * 0x40 + 0x800, 13 * 2 + 11 * 0x40 + 0x800, 25 * 2 + 11 * 0x40 + 0x800, 27 * 2 + 11 * 0x40 + 0x800,
     0 * 2 + 13 * 0x40 + 0x800,  9 * 2 + 13 * 0x40 + 0x800, 13 * 2 + 13 * 0x40 + 0x800, 25 * 2 + 13 * 0x40 + 0x800, 27 * 2 + 13 * 0x40 + 0x800,
     0 * 2 + 19 * 0x40 + 0x800,  5 * 2 + 19 * 0x40 + 0x800, 12 * 2 + 19 * 0x40 + 0x800, 17 * 2 + 19 * 0x40 + 0x800, 22 * 2 + 19 * 0x40 + 0x800, 27 * 2 + 19 * 0x40 + 0x800
    },
};

void DrawBattleCursor(void)
{
    u8 cursor[] = _("▶");

    PrintBattleDebugText(cursor, (CsrPosTbl[sPageIndex][sCursorX + sCursorY * 5] % 0x40) / 2, CsrPosTbl[0][sCursorX + sCursorY * 5] / 0x40 - 1);
}

void EraseBattleCursor(void)
{
    u8 spc[] = _(" ");

    PrintBattleDebugText(spc, (CsrPosTbl[sPageIndex][sCursorX + sCursorY * 5] % 0x40) / 2, CsrPosTbl[0][sCursorX + sCursorY * 5] / 0x40 - 1);
}

const int sMoveCursorCoords[2][4] = {
    {
     0 * 2 + 15 * 0x40, 11 * 2 + 15 * 0x40,
     0 * 2 + 17 * 0x40, 11 * 2 + 17 * 0x40,
    },
    {
     0 * 2 + 15 * 0x40 + 0x800, 11 * 2 + 15 * 0x40 + 0x800,
     0 * 2 + 17 * 0x40 + 0x800, 11 * 2 + 17 * 0x40 + 0x800,
    },
};

static void DrawMoveCursor(void)
{
    u8 cursor[] = _("▶");

    PrintBattleDebugText(cursor, (sMoveCursorCoords[sPageIndex][sMoveCursorPos] % 0x40) / 2, sMoveCursorCoords[0][sMoveCursorPos] / 0x40 - 1);
}

static void EraseMoveCursor(void)
{
    u8 spc[] = _(" ");

    PrintBattleDebugText(spc, (sMoveCursorCoords[sPageIndex][sMoveCursorPos] % 0x40) / 2, sMoveCursorCoords[0][sMoveCursorPos] / 0x40 - 1);
}

static u8 HasSavedBattleDebugData(void)
{
    if (IdentifyFlash() == 0)
        return 0;
    else
        return 1;
}

static int DebugBattle_WriteFlashSector(u16 sec, u8 *src, u32 size)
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
    };
    return TRUE;
}

static int DebugBattle_WriteFlash(u8 sec, void *src, u32 size)
{
    int res;

    if (HasSavedBattleDebugData())
        return 0;
    m4aSoundVSyncOff();

    res = DebugBattle_WriteFlashSector(sec, src, size);

    m4aSoundVSyncOn();

    return res;
}

static void DebugBattle_ReadFlash(u8 sec, void *src, u32 size)
{
    if (HasSavedBattleDebugData())
        return;
    ReadFlash(sec, 0, (u8 *)src, size);
}
