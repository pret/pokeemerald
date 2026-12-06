#ifdef DEBUG

#include "global.h"
#include "battle_main.h"
#include "battle_transition.h"
#include "bg.h"
#include "data.h"
#include "debug_menu_bmp.h"
#include "debug_message.h"
#include "decoration.h"
#include "decoration_inventory.h"
#include "diploma.h"
#include "event_data.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "gpu_regs.h"
#include "item.h"
#include "item_icon.h"
#include "item_menu.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "metatile_behavior.h"
#include "new_game.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "pokemon_summary_screen.h"
#include "random.h"
#include "rayquaza_scene.h"
#include "roamer.h"
#include "scanline_effect.h"
#include "secret_base.h"
#include "sound.h"
#include "sprite.h"
#include "start_menu.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "wild_encounter.h"
#include "window.h"
#include "constants/party_menu.h"
#include "constants/rgb.h"
#include "constants/decorations.h"
#include "constants/items.h"
#include "constants/songs.h"
#include "constants/species.h"

static u8 Task_WorldMenu(void);
static void ExitWorldSubmenu(s16 *data);
static u8 CreateDebugMenuTask(void);
static u8 FindDebugMenuTask(void);
static void DestroyDebugMenuTask(void);

static u8 DebugWorld_GiveAllBerries(void);
static u8 DebugWorld_GiveAllDecorations(void);
static u8 DebugWorld_OpenPartySelect(void);
static u8 DebugWorld_RoamerMenu(void);
static u8 DebugWorld_ShowFishingSpots(void);
static u8 DebugWorld_FillSecretBases(void);
static u8 DebugWorld_PokeblockMaker(void);
static u8 DebugWorld_OpenBag(void);
static u8 DebugWorld_OpenSummary(void);
static u8 DebugWorld_GiveAllTMsHMs(void);
static u8 DebugWorld_OpenItemIconCheck(void);
static u8 DebugWorld_ItemIconCheckFade(void);
static void CB2_InitItemIconCheck(void);
static void CB2_IconCheckMain(void);
static void VBlankCB_IconCheck(void);
static void IconCheck_Redraw(u8 id);
static void Task_IconCheck(u8 id);
static u8 IconCheck_GetPocket(u8 id);
static void IconCheck_Exit(u8 id);
static void Task_IconCheckExit(u8 id);
static u8 DebugWorld_OpenDecorationIconCheck(void);
static u8 DebugWorld_DecorationIconCheckFade(void);
static void CB2_InitDecorationIconCheck(void);
static u8 DebugWorld_OpenSecretBaseEditor(void);
static u8 DebugWorld_OpenSootopolisDemo(void);
static u8 DebugWorld_TestCirclesMeet(void);
static u8 DebugWorld_TestCirclesCross(void);
static u8 DebugWorld_TestCirclesAsymmetricSpiral(void);
static u8 DebugWorld_TestCirclesSymmetricSpiral(void);
static u8 DebugWorld_TestCirclesMeetInSeq(void);
static u8 DebugWorld_TestCirclesCrossInSeq(void);
static u8 DebugWorld_TestCirclesAsymmetricSpiralInSeq(void);
static u8 DebugWorld_TestCirclesSymmetricSpiralInSeq(void);
static u8 DebugWorld_ShowMonOrigin(void);
static u8 DebugWorld_ShowDiploma(void);
static u8 DebugWorld_ShowSecretBaseCounts(void);

static void PartyEditor_MoveArrow(u8 win, u8 pos, u8 move);

static const struct WindowTemplate sDebugListWindowTemplate = {0, 18, 1, 12, 18, 15, 1};

static const struct ListMenuItem sDebugListItems[] =
{
    {gDebugText_WorldAddData, LIST_HEADER},
    {gDebugText_WorldTmHmMax, (s32)DebugWorld_GiveAllTMsHMs},
    {gDebugText_WorldBerriesMax, (s32)DebugWorld_GiveAllBerries},
    {gDebugText_WorldGoods, (s32)DebugWorld_GiveAllDecorations},
    {gDebugText_WorldSetPokeblocks, (s32)DebugWorld_PokeblockMaker},
    {gDebugText_WorldIcons, LIST_HEADER},
    {gDebugText_WorldItem, (s32)DebugWorld_OpenItemIconCheck},
    {gDebugText_WorldGoods, (s32)DebugWorld_OpenDecorationIconCheck},
    {gDebugText_WorldSecretBase, LIST_HEADER},
    {gDebugText_WorldChangeBase, (s32)DebugWorld_OpenSecretBaseEditor},
    {gDebugText_WorldSecretBaseMax, (s32)DebugWorld_FillSecretBases},
    {gDebugText_WorldCount0, (s32)DebugWorld_ShowSecretBaseCounts},
    {gDebugText_WorldTest, LIST_HEADER},
    {gDebugText_WorldPokemonData, (s32)DebugWorld_ShowMonOrigin},
    {gDebugText_WorldSootopolisAnime, (s32)DebugWorld_OpenSootopolisDemo},
    {gDebugText_WorldBag, (s32)DebugWorld_OpenBag},
    {gDebugText_WorldStatus, (s32)DebugWorld_OpenSummary},
    {gDebugText_WorldPokemonList, (s32)DebugWorld_OpenPartySelect},
    {gDebugText_WorldMovingPokemon, (s32)DebugWorld_RoamerMenu},
    {gDebugText_WorldFishingSpot, (s32)DebugWorld_ShowFishingSpots},
    {gDebugText_WorldCertification, (s32)DebugWorld_ShowDiploma},
    {gDebugText_WorldCheckEffect, LIST_HEADER},
    {gDebugText_WorldEffect1, (s32)DebugWorld_TestCirclesMeet},
    {gDebugText_WorldEffect2, (s32)DebugWorld_TestCirclesCross},
    {gDebugText_WorldEffect3, (s32)DebugWorld_TestCirclesAsymmetricSpiral},
    {gDebugText_WorldEffect4, (s32)DebugWorld_TestCirclesSymmetricSpiral},
    {gDebugText_WorldEffect5, (s32)DebugWorld_TestCirclesMeetInSeq},
    {gDebugText_WorldEffect6, (s32)DebugWorld_TestCirclesCrossInSeq},
    {gDebugText_WorldEffect7, (s32)DebugWorld_TestCirclesAsymmetricSpiralInSeq},
    {gDebugText_WorldEffect8, (s32)DebugWorld_TestCirclesSymmetricSpiralInSeq},
};

#define D_BMPLIST_MAX (ARRAY_COUNT(sDebugListItems))

static const struct ListMenuTemplate sDebugListTemplate =
{
    .items = sDebugListItems,
    .moveCursorFunc = NULL,
    .itemPrintFunc = NULL,
    .totalItems = D_BMPLIST_MAX,
    .maxShowed = 9,
    .windowId = 0,
    .header_X = 8,
    .item_X = 16,
    .cursor_X = 8,
    .upText_Y = 2,
    .cursorPal = TEXT_COLOR_WHITE,
    .fillValue = TEXT_COLOR_DARK_GRAY,
    .cursorShadowPal = TEXT_COLOR_LIGHT_GRAY,
    .lettersSpacing = 0,
    .itemVerticalPadding = 0,
    .scrollMultiple = LIST_MULTIPLE_SCROLL_DPAD,
    .fontId = FONT_NORMAL,
    .cursorKind = 0,
};

static const u8 sSecretBaseLocations[] =
{
//  No   Map  X    Y
    1,   118, 47,  14,  // 00
    2,   125, 53,  10,  // 01
    3,   113, 49,  8,   // 02
    11,  118, 67,  6,   // 03
    12,  121, 40,  11,  // 04
    13,  111, 35,  1,   // 05
    21,  115, 20,  53,  // 06
    22,  121, 18,  13,  // 07
    23,  119, 26,  81,  // 08
    31,  127, 59,  67,  // 09
    32,  125, 55,  11,  // 10
    33,  111, 27,  27,  // 11
    41,  114, 9,   47,  // 12
    42,  115, 32,  39,  // 13
    43,  115, 23,  8,   // 14
    51,  114, 30,  51,  // 15
    52,  115, 26,  15,  // 16
    53,  115, 32,  46,  // 17
    61,  114, 11,  62,  // 18
    62,  115, 21,  18,  // 19
    63,  115, 25,  24,  // 20
    71,  114, 19,  70,  // 21
    72,  115, 32,  6,   // 22
    73,  114, 32,  57,  // 23
    81,  116, 71,  4,   // 24
    82,  123, 47,  3,   // 25
    83,  123, 57,  5,   // 26
    91,  116, 79,  11,  // 27
    92,  123, 49,  3,   // 28
    93,  120, 18,  12,  // 29
    101, 120, 28,  62,  // 30
    102, 116, 56,  6,   // 31
    103, 119, 16,  81,  // 32
    111, 120, 30,  62,  // 33
    112, 116, 55,  15,  // 34
    113, 119, 16,  28,  // 35
    121, 111, 33,  34,  // 36
    122, 118, 29,  5,   // 37
    123, 127, 45,  24,  // 38
    131, 111, 24,  36,  // 39
    132, 125, 7,   25,  // 40
    133, 115, 8,   30,  // 41
    141, 111, 34,  50,  // 42
    142, 127, 59,  72,  // 43
    143, 127, 61,  21,  // 44
    151, 127, 67,  63,  // 45
    152, 125, 24,  32,  // 46
    153, 111, 35,  31,  // 47
    161, 111, 13,  19,  // 48
    162, 121, 43,  7,   // 49
    163, 118, 47,  5,   // 50
    164, 111, 14,  19,  // 51
    171, 118, 46,  5,   // 52
    172, 121, 42,  7,   // 53
    173, 119, 19,  76,  // 54
    174, 115, 7,   20,  // 55
    181, 110, 16,  25,  // 56
    182, 114, 11,  27,  // 57
    183, 115, 8,   20,  // 58
    191, 110, 17,  25,  // 59
    192, 114, 12,  27,  // 60
    193, 119, 18,  76,  // 61
    201, 119, 5,   2,   // 62
    202, 119, 4,   89,  // 63
    203, 120, 38,  54,  // 64
    204, 120, 5,   76,  // 65
    211, 119, 5,   15,  // 66
    212, 119, 7,   101, // 67
    213, 120, 31,  23,  // 68
    221, 119, 34,  24,  // 69
    222, 120, 26,  10,  // 70
    223, 119, 4,   15,  // 71
    231, 119, 31,  73,  // 72
    232, 120, 29,  85,  // 73
    233, 119, 6,   2,   // 74
};

static const u8 sPartyEditorColumnX[] = {0, 72, 94};

u8 DebugAction_WorldMenu(void)
{
    s16 *data;
    u8 id;

    id = CreateDebugMenuTask();
    data = gTasks[id].data;

    data[0] = (u8)AddWindow(&sDebugListWindowTemplate);
    PutWindowTilemap(data[0]);

    gMultiuseListMenuTemplate = sDebugListTemplate;
    gMultiuseListMenuTemplate.windowId = data[0];

    data[1] = ListMenuInit(&gMultiuseListMenuTemplate, 0, 1);
    ScheduleBgCopyTilemapToVram(0);

    gMenuCallback = Task_WorldMenu;
    return 0;
}

static u8 Task_WorldMenu(void)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;
    u8 (*func)(void);
    u32 ret;

    ret = ListMenu_ProcessInput(data[1]);

    switch (ret)
    {
    case LIST_NOTHING_CHOSEN:
        break;
    case LIST_CANCEL:
        PlaySE(SE_SELECT);
        ExitWorldSubmenu(data);
        HideStartMenuWindow();
        return 1;
    default:
        PlaySE(SE_SELECT);
        ExitWorldSubmenu(data);
        func = (u8 (*)(void))ret;
        return func();
    }

    return 0;
}

static void ExitWorldSubmenu(s16 *data)
{
    ClearWindowTilemap(data[0]);
    RemoveWindow(data[0]);
    DestroyListMenuTask(data[1], NULL, NULL);
    ScheduleBgCopyTilemapToVram(0);
    DestroyDebugMenuTask();
}

static void Task_DebugMenuDummy(u8 id)
{
}

static u8 CreateDebugMenuTask(void)
{
    return CreateTask(Task_DebugMenuDummy, 80);
}

static u8 FindDebugMenuTask(void)
{
    return FindTaskIdByFunc(Task_DebugMenuDummy);
}

static void DestroyDebugMenuTask(void)
{
    DestroyTask(FindDebugMenuTask());
}

static void Task_DiplomaFade(u8 id)
{
    if (gPaletteFade.active)
        return;

    CleanupOverworldWindowsAndTilemaps();
    CB2_ShowDiploma();
    DestroyTask(id);
}

static u8 DebugWorld_ShowDiploma(void)
{
    HideStartMenuWindow();
    gMain.savedCallback = CB2_ReturnToField;
    CreateTask(Task_DiplomaFade, 0);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    return 1;
}

#define PARTY_SELECT_MODE (0)

static void SetMultiPartnerPartyFromPlayer(void);

static void Task_PartySelectFade(u8 id)
{
    if (gPaletteFade.active)
        return;

    CleanupOverworldWindowsAndTilemaps();

    switch (PARTY_SELECT_MODE)
    {
    case 0:
        gSpecialVar_0x8004 = 0;
        gSpecialVar_0x8005 = 3;
        InitChooseHalfPartyForBattle(0);
        break;
    case 1:
        SetMultiPartnerPartyFromPlayer();
        ShowPartyMenuToShowcaseMultiBattleParty();
        break;
    case 2:
        BattlePyramidChooseMonHeldItems();
        break;
    case 3:
        gSpecialVar_0x8005 = 0;
        InitPartyMenu(PARTY_MENU_TYPE_FIELD, PARTY_LAYOUT_SINGLE, PARTY_ACTION_MOVE_TUTOR, FALSE, PARTY_MSG_TEACH_WHICH_MON, Task_HandleChooseMonInput, CB2_ReturnToField);
        break;
    }

    DestroyTask(id);
}

static u8 DebugWorld_OpenPartySelect(void)
{
    HideStartMenuWindow();
    gMain.savedCallback = CB2_ReturnToFieldWithOpenMenu;
    CreateTask(Task_PartySelectFade, 0);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    return 1;
}

static void SetMultiPartnerPartyFromPlayer(void)
{
    u8 i;

    memset(gMultiPartnerParty, 0, sizeof(struct MultiPartnerMenuPokemon) * 3);

    for (i = 0; i < 3; i++)
    {
        gMultiPartnerParty[i].species = GetMonData(&gPlayerParty[3 + i], MON_DATA_SPECIES_OR_EGG);
        if (gMultiPartnerParty[i].species != SPECIES_NONE)
        {
            gMultiPartnerParty[i].level = GetMonData(&gPlayerParty[3 + i], MON_DATA_LEVEL);
            gMultiPartnerParty[i].hp = GetMonData(&gPlayerParty[3 + i], MON_DATA_HP);
            gMultiPartnerParty[i].maxhp = GetMonData(&gPlayerParty[3 + i], MON_DATA_MAX_HP);
            gMultiPartnerParty[i].status = GetMonData(&gPlayerParty[3 + i], MON_DATA_STATUS);
            gMultiPartnerParty[i].heldItem = GetMonData(&gPlayerParty[3 + i], MON_DATA_HELD_ITEM);
            gMultiPartnerParty[i].personality = GetMonData(&gPlayerParty[3 + i], MON_DATA_PERSONALITY);
            gMultiPartnerParty[i].gender = GetMonGender(&gPlayerParty[3 + i]);
            GetMonData(&gPlayerParty[3 + i], MON_DATA_NICKNAME, gMultiPartnerParty[i].nickname);
        }
    }
}

static void Task_OpenSummaryFade(u8 id);

static u8 DebugWorld_OpenSummary(void)
{
    HideStartMenuWindow();
    CreateTask(Task_OpenSummaryFade, 0);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    return 1;
}

static void Task_OpenSummaryFade(u8 id)
{
    if (gPaletteFade.active)
        return;

    CleanupOverworldWindowsAndTilemaps();
    DestroyTask(id);

    ShowPokemonSummaryScreen(SUMMARY_MODE_SELECT_MOVE, gPlayerParty, 0, gPlayerPartyCount - 1, CB2_ReturnToField);
}

static void Task_OpenBagFade(u8 id)
{
    if (gPaletteFade.active)
        return;

    CleanupOverworldWindowsAndTilemaps();
    DestroyTask(id);
    GoToBagMenu(ITEMMENULOCATION_APPRENTICE, ITEMS_POCKET, CB2_ReturnToField);
}

static u8 DebugWorld_OpenBag(void)
{
    HideStartMenuWindow();
    CreateTask(Task_OpenBagFade, 0);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    return 1;
}

#define SOOTOPOLIS_DEMO_COUNT (7)

static const struct WindowTemplate sSootopolisDemoWindowTemplate = {0, 1, 1, 6, SOOTOPOLIS_DEMO_COUNT * 2, 15, 1};

static void Task_SootopolisDemoFade(u8 id)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;

    if (gPaletteFade.active)
        return;

    if (data[1] == 0)
        DoRayquazaScene(1, FALSE, CB2_ReturnToField);
    else
        DoRayquazaScene((u8)data[1] - 1, TRUE, CB2_ReturnToField);
    CleanupOverworldWindowsAndTilemaps();
    DestroyTask(id);
    DestroyDebugMenuTask();
}

static u8 Task_SootopolisDemoMenu(void)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;
    s8 ret = Menu_ProcessInput();

    switch (ret)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        HideStartMenu();
        DestroyDebugMenuTask();
        ClearStdWindowAndFrameToTransparent((u8)data[0], FALSE);
        ClearWindowTilemap((u8)data[0]);
        RemoveWindow((u8)data[0]);
        return 1;
    default:
        data[1] = ret;
        HideStartMenu();
        ClearStdWindowAndFrameToTransparent((u8)data[0], FALSE);
        ClearWindowTilemap((u8)data[0]);
        RemoveWindow((u8)data[0]);
        CreateTask(Task_SootopolisDemoFade, 0);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        return 1;
    }
    return 0;
}

static u8 DebugWorld_OpenSootopolisDemo(void)
{
    s16 *data;
    u8 id;

    id = CreateDebugMenuTask();
    data = gTasks[id].data;
    data[0] = (s16)AddWindow(&sSootopolisDemoWindowTemplate);
    SetStandardWindowBorderStyle((u8)data[0], FALSE);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gDebugText_WorldSootopolisScenes, 8, 2, TEXT_SKIP_DRAW, NULL);
    InitMenuDefaultCursorHeight((u8)data[0], FONT_NORMAL, 0, 2, SOOTOPOLIS_DEMO_COUNT, 0);
    gMenuCallback = Task_SootopolisDemoMenu;
    return 0;
}

static void SetDummySecretBaseParty(u8 no)
{
    u16 i, num;

    num = Random() % 6 + 1;
    for (i = 0; i < num; i++)
    {
        gSaveBlock1Ptr->secretBases[no].party.personality[i] = i + 1;
        gSaveBlock1Ptr->secretBases[no].party.moves[i * MAX_MON_MOVES] = i + 1;
        gSaveBlock1Ptr->secretBases[no].party.species[i] = 277 + i;
        gSaveBlock1Ptr->secretBases[no].party.heldItems[i] = i + 1;
        gSaveBlock1Ptr->secretBases[no].party.levels[i] = i + 5;
        gSaveBlock1Ptr->secretBases[no].party.EVs[i] = i * 5;
    }
}

static void RandomizeSecretBase(u8 num)
{
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[num];
    u8 *eos;
    u8 i = 0;

    if (num != 0)
    {
        eos = StringCopy(base->trainerName, gSaveBlock2Ptr->playerName);
        if (eos >= &base->trainerName[PLAYER_NAME_LENGTH - 1])
            eos = &base->trainerName[PLAYER_NAME_LENGTH - 2];
        eos[0] = CHAR_A + num - 1;
        eos[1] = EOS;
        base->gender = Random() & 1;
        for (i = 0; i < TRAINER_ID_LENGTH; i++)
            base->trainerId[i] = Random() & 0xFF;
        if ((Random() & 1) == 0)
            base->language = GAME_LANGUAGE;
        else
            base->language = 0;
    }
    else
    {
        eos = StringCopy(base->trainerName, gSaveBlock2Ptr->playerName);
        if (!(eos >= &base->trainerName[PLAYER_NAME_LENGTH - 1]))
            eos[0] = EOS;
        base->gender = gSaveBlock2Ptr->playerGender;
        for (i = 0; i < TRAINER_ID_LENGTH; i++)
            base->trainerId[i] = gSaveBlock2Ptr->playerTrainerId[i];
        base->language = GAME_LANGUAGE;
    }

    while (1)
    {
        base->secretBaseId = sSecretBaseLocations[(Random() % 75) * 4];
        for (i = 0; i < SECRET_BASES_COUNT; i++)
        {
            if (i != num && base->secretBaseId == gSaveBlock1Ptr->secretBases[i].secretBaseId)
                break;
        }
        if (i == SECRET_BASES_COUNT)
            break;
    }

    for (i = 0; i < DECOR_MAX_SECRET_BASE; i++)
    {
        base->decorations[i] = 0;
        base->decorationPositions[i] = 0;
    }
    SetDummySecretBaseParty(num);
}

static u8 DebugWorld_FillSecretBases(void)
{
    u8 i;

    HideStartMenuWindow();
    for (i = 1; i < SECRET_BASES_COUNT; i++)
        RandomizeSecretBase(i);
    return 1;
}

static const struct WindowTemplate sSecretBaseCountWindowTemplate = {0, 1, 1, 13, 4, 15, 1};

static void PrintSecretBaseCount(s16 *data)
{
    FillWindowPixelBuffer((u8)data[0], PIXEL_FILL(1));

    ConvertIntToDecimalStringN(gStringVar1, data[1], STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, 0, 1, TEXT_SKIP_DRAW, NULL);

    if (gSaveBlock1Ptr->secretBases[data[1]].secretBaseId != 0)
    {
        GetSecretBaseName(gStringVar1, (u8)data[1]);
        AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, 24, 1, TEXT_SKIP_DRAW, NULL);
        ConvertIntToDecimalStringN(gStringVar1, gSaveBlock1Ptr->secretBases[data[1]].numSecretBasesReceived, STR_CONV_MODE_LEADING_ZEROS, 5);
        AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, 64, 1 + 16, TEXT_SKIP_DRAW, NULL);
    }
    CopyWindowToVram((u8)data[0], COPYWIN_GFX);
}

static u8 DebugWorld_HandleSecretBaseCountsInput(void)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;

    if (JOY_NEW(DPAD_LEFT))
    {
        PlaySE(SE_SELECT);
        data[1]--;
        if (data[1] < 0)
            data[1] = 19;
        PrintSecretBaseCount(data);
        return 0;
    }
    if (JOY_NEW(DPAD_RIGHT))
    {
        PlaySE(SE_SELECT);
        data[1]++;
        if (data[1] > 19)
            data[1] = 0;
        PrintSecretBaseCount(data);
        return 0;
    }

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        ClearStdWindowAndFrameToTransparent(data[0], FALSE);
        RemoveWindow(data[0]);
        DestroyDebugMenuTask();
        HideStartMenuWindow();
        return 1;
    }

    return 0;
}

static u8 DebugWorld_ShowSecretBaseCounts(void)
{
    s16 *data;
    u8 id;

    id = CreateDebugMenuTask();
    data = gTasks[id].data;

    data[0] = (s16)AddWindow(&sSecretBaseCountWindowTemplate);

    DrawStdFrameWithCustomTileAndPalette((u8)data[0], FALSE, 0x214, 14);
    PrintSecretBaseCount(data);

    gMenuCallback = DebugWorld_HandleSecretBaseCountsInput;
    return 0;
}

enum
{
    BASE_EDITOR_SLOT,
    BASE_EDITOR_CURSOR,
    BASE_EDITOR_CHAR_POS,

    BASE_EDITOR_MOVE_MODE,
    BASE_EDITOR_TARGET,
    BASE_EDITOR_TARGET_WINDOW,

    BASE_EDITOR_TEMP,
};

static u8 DebugWorld_SecretBaseEditorFade(void);
static void CB2_InitSecretBaseEditor(void);
static void Task_SecretBaseEditor(u8 id);
static void SecretBaseEditor_Exit(u8 id);
static void Task_SecretBaseEditorExit(u8 id);
static void SecretBaseEditor_PrintSlot(u8 id);
static void SecretBaseEditor_DrawCursor(u8 id, s8 delta, u8 highlight);
static void SecretBaseEditor_PrintAll(u8 id);
static void SecretBaseEditor_PrintName(u8 id, u8 highlight);
static void SecretBaseEditor_PrintGender(u8 id, u8 highlight);
static void SecretBaseEditor_PrintRegistered(u8 id, u8 highlight);
static void SecretBaseEditor_PrintTrainerId(u8 id, u8 highlight);
static void SecretBaseEditor_PrintCountryCode(u8 id, u8 highlight);
static void SecretBaseEditor_PrintLocation(u8 id, u8 highlight);
static void SecretBaseEditor_PrintMonName(u8 id, u8 slot, u8 highlight);
static void SecretBaseEditor_PrintMonLevel(u8 id, u8 slot, u8 highlight);
static void Task_SecretBaseEditorMenu(u8 id);
static u8 GetSecretBaseLocationField(u8 pos, u8 mode);
static void SecretBaseEditor_Randomize(u8 id);
static void SecretBaseEditor_Move(u8 id);
static void SecretBaseEditor_Swap(u8 id);
static void SecretBaseEditor_Delete(u8 id);
static void SecretBaseEditor_OpenTargetWindow(u8 id);
static void SecretBaseEditor_PrintTarget(u8 id);
static void Task_SecretBaseEditorChooseTarget(u8 id);
static void Task_SecretBaseEditorStartEdit(u8 id);
static void Task_SecretBaseEditorEdit(u8 id);
static u8 SecretBaseEditor_IsTextField(u8 id);
static u8 SecretBaseEditor_GetLastCharPos(u8 id);
static void SecretBaseEditor_AdjustField(u8 id, s8 delta);
static void SecretBaseEditor_StepLocation(u8 id, s8 delta);
static void SecretBaseEditor_StepNameChar(u8 id, s8 delta);
static void SecretBaseEditor_UpdateParty(u8 id);

static const struct BgTemplate sBaseEditorBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0,
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
};

static const struct WindowTemplate sBaseEditorWindowTemplates[] =
{
    {0, 1, 1, 28, 2, 15, 32},
    {0, 1, 5, 28, 14, 15, 32 + 28 * 2},
    {1, 23, 11, 6, 8, 15, 32 + 28 * 2 + 28 * 14},
    DUMMY_WIN_TEMPLATE,
};

static const struct WindowTemplate sBaseEditorSubWindowTemplate[] =
{
    {1, 15, 15, 14, 4, 15, 32 + 28 * 2 + 28 * 14 + 6 * 8},
};

static const u8 sBaseEditorCursorCoords[18][2] =
{
    {0, 2}, {104, 2}, {168, 2},
    {0, 18}, {120, 18},
    {0, 34},

    {0, 66}, {64, 66}, {112, 66}, {176, 66},
    {0, 82}, {64, 82}, {112, 82}, {176, 82},
    {0, 98}, {64, 98}, {112, 98}, {176, 98},
};

static const struct MenuAction sBaseEditorMenuActions[] =
{
    {gDebugText_WorldBaseAuto, {.void_u8 = SecretBaseEditor_Randomize}},
    {gDebugText_WorldBaseMove, {.void_u8 = SecretBaseEditor_Move}},
    {gDebugText_WorldBaseSwap, {.void_u8 = SecretBaseEditor_Swap}},
    {gDebugText_WorldBaseDel, {.void_u8 = SecretBaseEditor_Delete}},
};

static u8 DebugWorld_OpenSecretBaseEditor(void)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gMenuCallback = DebugWorld_SecretBaseEditorFade;
    return 0;
}

static u8 DebugWorld_SecretBaseEditorFade(void)
{
    if (gPaletteFade.active)
        return 0;

    CleanupOverworldWindowsAndTilemaps();
    SetMainCallback2(CB2_InitSecretBaseEditor);
    HideStartMenuWindow();
    return 1;
}

static void CB2_InitSecretBaseEditor(void)
{
    u8 id;

    SetVBlankHBlankCallbacksToNull();
    ClearScheduledBgCopiesToVram();
    ScanlineEffect_Stop();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();

    ResetVramOamAndBgCntRegs();

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBaseEditorBgTemplates, 2);

    ResetAllBgsCoordinates();

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);

    ShowBg(0);
    ShowBg(1);

    SetGpuReg(REG_OFFSET_BLDCNT, 0);

    InitWindows(sBaseEditorWindowTemplates);
    DeactivateAllTextPrinters();

    LoadUserWindowBorderGfx(0, 1, BG_PLTT_ID(14));
    DrawStdFrameWithCustomTileAndPalette(0, FALSE, 1, 14);
    DrawStdFrameWithCustomTileAndPalette(1, FALSE, 1, 14);

    PutWindowTilemap(0);
    PutWindowTilemap(1);

    id = CreateTask(Task_SecretBaseEditor, 0);

    AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_WorldDataNum, 0, 2, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_WorldBaseMenu, 144, 2, TEXT_SKIP_DRAW, NULL);

    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBaseName, 8, 2, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBaseGender, 112, 2, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBaseRegister, 176, 2, TEXT_SKIP_DRAW, NULL);

    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBaseId, 8, 18, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBaseCountry, 128, 18, TEXT_SKIP_DRAW, NULL);

    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBasePos, 8, 34, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBasePosR, 80, 34, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBasePosX, 128, 34, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBasePosY, 176, 34, TEXT_SKIP_DRAW, NULL);

    AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBasePokemon, 0, 50, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gText_LevelSymbol, 72, 66, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gText_LevelSymbol, 72, 82, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gText_LevelSymbol, 72, 98, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gText_LevelSymbol, 184, 66, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gText_LevelSymbol, 184, 82, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(1, FONT_NORMAL, gText_LevelSymbol, 184, 98, TEXT_SKIP_DRAW, NULL);

    SecretBaseEditor_PrintSlot(id);
    SecretBaseEditor_PrintAll(id);

    SecretBaseEditor_DrawCursor(id, 0, 0);

    CopyWindowToVram(0, COPYWIN_GFX);
    ScheduleBgCopyTilemapToVram(0);

    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);

    SetVBlankCallback(VBlankCB_IconCheck);
    SetMainCallback2(CB2_IconCheckMain);
}

static void SecretBaseEditor_PrintSlot(u8 id)
{
    s16 *data = gTasks[id].data;

    FillWindowPixelRect(0, PIXEL_FILL(1), 64, 0, 16, 16);
    ConvertIntToDecimalStringN(gStringVar1, data[BASE_EDITOR_SLOT], STR_CONV_MODE_LEFT_ALIGN, 2);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 64, 2, 0, NULL);
}

static void SecretBaseEditor_PrintAll(u8 id)
{
    u8 i;

    SecretBaseEditor_PrintName(id, 0);
    SecretBaseEditor_PrintGender(id, 0);
    SecretBaseEditor_PrintRegistered(id, 0);
    SecretBaseEditor_PrintTrainerId(id, 0);
    SecretBaseEditor_PrintCountryCode(id, 0);
    SecretBaseEditor_PrintLocation(id, 0);

    for (i = 0; i < 6; i++)
    {
        SecretBaseEditor_PrintMonName(id, i, 0);
        SecretBaseEditor_PrintMonLevel(id, i, 0);
    }
}

static void SecretBaseEditor_HighlightChar(u8 *str, u8 num)
{
    u8 *eos;

    if (str[num] == EOS)
    {
        StringCopy(gStringVar4, str);
    }
    else
    {
        eos = StringCopyN(gStringVar4, str, num);
        *eos = EOS;
        StringAppend(gStringVar4, gDebugText_WorldBaseRed);
        eos = StringAppendN(gStringVar4, &str[num], 1);
        *eos = EOS;
        StringAppend(gStringVar4, gDebugText_WorldBaseBlack);
        StringAppend(gStringVar4, &str[num + 1]);
    }
}

static void SecretBaseEditor_PrintName(u8 id, u8 highlight)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];
    u8 *eos;

    FillWindowPixelRect(1, PIXEL_FILL(1), 40, 2, PLAYER_NAME_LENGTH * 8, 16);
    eos = StringCopyN(gStringVar1, base->trainerName, PLAYER_NAME_LENGTH);
    *eos = EOS;

    if (highlight == 1)
    {
        SecretBaseEditor_HighlightChar(gStringVar1, (u8)data[BASE_EDITOR_CHAR_POS]);
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar4, 40, 2, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 40, 2, TEXT_SKIP_DRAW, NULL);
    }
}

static void SecretBaseEditor_PrintGender(u8 id, u8 highlight)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];

    FillWindowPixelRect(1, PIXEL_FILL(1), 152, 2, 8, 16);
    if (highlight == 1)
    {
        StringCopy(gStringVar1, gDebugText_WorldBaseRed);
        if (base->gender == 0)
            StringAppend(gStringVar1, gText_MaleSymbol);
        else
            StringAppend(gStringVar1, gText_FemaleSymbol);
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 152, 2, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        if (base->gender == 0)
            AddTextPrinterParameterized(1, FONT_NORMAL, gText_MaleSymbol, 152, 2, TEXT_SKIP_DRAW, NULL);
        else
            AddTextPrinterParameterized(1, FONT_NORMAL, gText_FemaleSymbol, 152, 2, TEXT_SKIP_DRAW, NULL);
    }
}

static void SecretBaseEditor_PrintRegistered(u8 id, u8 highlight)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];

    FillWindowPixelRect(1, PIXEL_FILL(1), 216, 2, 8, 16);
    ConvertIntToDecimalStringN(gStringVar1, base->registryStatus, STR_CONV_MODE_LEADING_ZEROS, 1);
    if (highlight == 1)
    {
        StringCopy(gStringVar2, gDebugText_WorldBaseRed);
        StringAppend(gStringVar2, gStringVar1);
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar2, 216, 2, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 216, 2, TEXT_SKIP_DRAW, NULL);
    }
}

static void SecretBaseEditor_PrintTrainerId(u8 id, u8 highlight)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];
    u32 baseTrainerId;

    baseTrainerId = ((base->trainerId[3] << 24) | (base->trainerId[2] << 16) | (base->trainerId[1] << 8) | base->trainerId[0]);
    FillWindowPixelRect(1, PIXEL_FILL(1), 32, 18, 80, 16);

    ConvertIntToDecimalStringN(gStringVar1, (int)(baseTrainerId / 100000), STR_CONV_MODE_LEADING_ZEROS, 5);
    ConvertIntToDecimalStringN(gStringVar2, (int)(baseTrainerId % 100000), STR_CONV_MODE_LEADING_ZEROS, 5);
    StringAppend(gStringVar1, gStringVar2);
    if (highlight == 1)
    {
        SecretBaseEditor_HighlightChar(gStringVar1, (u8)data[BASE_EDITOR_CHAR_POS]);
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar4, 32, 18, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 32, 18, TEXT_SKIP_DRAW, NULL);
    }
}

static void SecretBaseEditor_PrintCountryCode(u8 id, u8 highlight)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];

    FillWindowPixelRect(1, PIXEL_FILL(1), 174, 18, 40, 16);
    if (highlight == 1)
    {
        StringCopy(gStringVar1, gDebugText_WorldBaseRed);
        if (base->language == LANGUAGE_JAPANESE)
            StringAppend(gStringVar1, gDebugText_WorldBaseJapan);
        else
            StringAppend(gStringVar1, gDebugText_WorldBaseEtc);
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 174, 18, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        if (base->language == LANGUAGE_JAPANESE)
            AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBaseJapan, 174, 18, TEXT_SKIP_DRAW, NULL);
        else
            AddTextPrinterParameterized(1, FONT_NORMAL, gDebugText_WorldBaseEtc, 174, 18, TEXT_SKIP_DRAW, NULL);
    }
}

static void SecretBaseEditor_PrintLocation(u8 id, u8 highlight)
{
    s16 *data = gTasks[id].data;

    FillWindowPixelRect(1, PIXEL_FILL(1), 48, 34, 24, 16);
    FillWindowPixelRect(1, PIXEL_FILL(1), 96, 34, 24, 16);
    FillWindowPixelRect(1, PIXEL_FILL(1), 144, 34, 24, 16);
    FillWindowPixelRect(1, PIXEL_FILL(1), 192, 34, 24, 16);

    if (highlight == 1)
    {
        StringCopy(gStringVar1, gDebugText_WorldBaseRed);
        ConvertIntToDecimalStringN(gStringVar2, GetSecretBaseLocationField((u8)data[BASE_EDITOR_SLOT], 0), STR_CONV_MODE_LEFT_ALIGN, 3);
        StringAppend(gStringVar1, gStringVar2);
    }
    else
    {
        ConvertIntToDecimalStringN(gStringVar1, GetSecretBaseLocationField((u8)data[BASE_EDITOR_SLOT], 0), STR_CONV_MODE_LEFT_ALIGN, 3);
    }
    AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 48, 34, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, GetSecretBaseLocationField((u8)data[BASE_EDITOR_SLOT], 1), STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 96, 34, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, GetSecretBaseLocationField((u8)data[BASE_EDITOR_SLOT], 2), STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 144, 34, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, GetSecretBaseLocationField((u8)data[BASE_EDITOR_SLOT], 3), STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, 192, 34, TEXT_SKIP_DRAW, NULL);
}

static void SecretBaseEditor_PrintMonName(u8 id, u8 slot, u8 highlight)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];
    u8 x, y;

    x = 8 + (slot & 1) * 112;
    y = 66 + (slot / 2) * 16;

    FillWindowPixelRect(1, PIXEL_FILL(1), x, y, 56, 16);

    if (highlight == 1)
    {
        StringCopy(gStringVar1, gDebugText_WorldBaseRed);
        if (base->party.species[slot] == 0)
            StringAppend(gStringVar1, gText_ThreeDashes);
        else
            StringAppend(gStringVar1, gSpeciesNames[base->party.species[slot]]);
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, x, y, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        if (base->party.species[slot] == 0)
            AddTextPrinterParameterized(1, FONT_NORMAL, gText_ThreeDashes, x, y, TEXT_SKIP_DRAW, NULL);
        else
            AddTextPrinterParameterized(1, FONT_NORMAL, gSpeciesNames[base->party.species[slot]], x, y, TEXT_SKIP_DRAW, NULL);
    }
}

static void SecretBaseEditor_PrintMonLevel(u8 id, u8 slot, u8 highlight)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];
    u8 x, y;

    x = 80 + (slot & 1) * 112;
    y = 66 + (slot / 2) * 16;

    FillWindowPixelRect(1, PIXEL_FILL(1), x, y, 24, 16);

    if (highlight == 1)
    {
        StringCopy(gStringVar1, gDebugText_WorldBaseRed);
        if (base->party.levels[slot] == 0)
        {
            StringAppend(gStringVar1, gText_TwoDashes);
        }
        else
        {
            ConvertIntToDecimalStringN(gStringVar2, base->party.levels[slot], STR_CONV_MODE_LEFT_ALIGN, 3);
            StringAppend(gStringVar1, gStringVar2);
        }
        AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, x, y, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        if (base->party.levels[slot] == 0)
        {
            AddTextPrinterParameterized(1, FONT_NORMAL, gText_TwoDashes, x, y, TEXT_SKIP_DRAW, NULL);
        }
        else
        {
            ConvertIntToDecimalStringN(gStringVar1, base->party.levels[slot], STR_CONV_MODE_LEFT_ALIGN, 3);
            AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, x, y, TEXT_SKIP_DRAW, NULL);
        }
    }
}

static void SecretBaseEditor_DrawCursor(u8 id, s8 delta, u8 highlight)
{
    s16 cursor = gTasks[id].data[BASE_EDITOR_CURSOR];

    if (delta == 1)
    {
        if (cursor == 0)
            FillWindowPixelRect(1, PIXEL_FILL(1), sBaseEditorCursorCoords[17][0], sBaseEditorCursorCoords[17][1], 8, 16);
        else
            FillWindowPixelRect(1, PIXEL_FILL(1), sBaseEditorCursorCoords[cursor - 1][0], sBaseEditorCursorCoords[cursor - 1][1], 8, 16);
    }
    else if (delta == -1)
    {
        if (cursor == 17)
            FillWindowPixelRect(1, PIXEL_FILL(1), sBaseEditorCursorCoords[0][0], sBaseEditorCursorCoords[0][1], 8, 16);
        else
            FillWindowPixelRect(1, PIXEL_FILL(1), sBaseEditorCursorCoords[cursor + 1][0], sBaseEditorCursorCoords[cursor + 1][1], 8, 16);
    }

    if (highlight == 0)
        StringCopy(gStringVar1, gDebugText_WorldBaseBlack);
    else
        StringCopy(gStringVar1, gDebugText_WorldBaseGray);
    StringAppend(gStringVar1, gText_SelectorArrow);
    AddTextPrinterParameterized(1, FONT_NORMAL, gStringVar1, sBaseEditorCursorCoords[cursor][0], sBaseEditorCursorCoords[cursor][1], 0, NULL);
}

static void Task_SecretBaseEditor(u8 id)
{
    s16 *data = gTasks[id].data;

    if (gPaletteFade.active)
        return;

    if (JOY_NEW(DPAD_UP | DPAD_LEFT))
    {
        PlaySE(SE_SELECT);
        if (data[BASE_EDITOR_CURSOR] == 0)
            data[BASE_EDITOR_CURSOR] = 17;
        else
            data[BASE_EDITOR_CURSOR] -= 1;
        SecretBaseEditor_DrawCursor(id, -1, 0);
        return;
    }

    if (JOY_NEW(DPAD_DOWN | DPAD_RIGHT))
    {
        PlaySE(SE_SELECT);
        if (data[BASE_EDITOR_CURSOR] == 17)
            data[BASE_EDITOR_CURSOR] = 0;
        else
            data[BASE_EDITOR_CURSOR] += 1;
        SecretBaseEditor_DrawCursor(id, 1, 0);
        return;
    }

    if (JOY_NEW(L_BUTTON))
    {
        PlaySE(SE_SELECT);
        if (data[BASE_EDITOR_SLOT] == 0)
            data[BASE_EDITOR_SLOT] = 19;
        else
            data[BASE_EDITOR_SLOT] -= 1;
        SecretBaseEditor_PrintSlot(id);
        SecretBaseEditor_PrintAll(id);
        CopyWindowToVram(1, COPYWIN_GFX);
        return;
    }

    if (JOY_NEW(R_BUTTON))
    {
        PlaySE(SE_SELECT);
        if (data[BASE_EDITOR_SLOT] == 19)
            data[BASE_EDITOR_SLOT] = 0;
        else
            data[BASE_EDITOR_SLOT] += 1;
        SecretBaseEditor_PrintSlot(id);
        SecretBaseEditor_PrintAll(id);
        CopyWindowToVram(1, COPYWIN_GFX);
        return;
    }

    if (JOY_NEW(START_BUTTON))
    {
        PlaySE(SE_SELECT);
        DrawStdFrameWithCustomTileAndPalette(2, FALSE, 1, 14);
        PrintMenuActionTextsAtPos(2, FONT_NORMAL, 8, 2, 16, 4, sBaseEditorMenuActions);
        InitMenuNormal(2, FONT_NORMAL, 0, 2, 16, 4, 0);
        PutWindowTilemap(2);
        ScheduleBgCopyTilemapToVram(1);
        gTasks[id].func = Task_SecretBaseEditorMenu;
        return;
    }

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        SecretBaseEditor_DrawCursor(id, 0, 1);
        gTasks[id].func = Task_SecretBaseEditorStartEdit;
        return;
    }

    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        SecretBaseEditor_Exit(id);
    }
}

static void SecretBaseEditor_PrintField(u8 id, u8 highlight)
{
    s16 *data = gTasks[id].data;

    switch (data[BASE_EDITOR_CURSOR])
    {
    case 0:
        SecretBaseEditor_PrintName(id, highlight);
        break;
    case 1:
        SecretBaseEditor_PrintGender(id, highlight);
        break;
    case 2:
        SecretBaseEditor_PrintRegistered(id, highlight);
        break;
    case 3:
        SecretBaseEditor_PrintTrainerId(id, highlight);
        break;
    case 4:
        SecretBaseEditor_PrintCountryCode(id, highlight);
        break;
    case 5:
        SecretBaseEditor_PrintLocation(id, highlight);
        break;
    case 6:
    case 8:
    case 10:
    case 12:
    case 14:
    case 16:
        SecretBaseEditor_PrintMonName(id, (data[BASE_EDITOR_CURSOR] - 6) / 2, highlight);
        break;
    case 7:
    case 9:
    case 11:
    case 13:
    case 15:
    case 17:
        SecretBaseEditor_PrintMonLevel(id, (data[BASE_EDITOR_CURSOR] - 7) / 2, highlight);
        break;
    }
    CopyWindowToVram(1, COPYWIN_GFX);
}

static void Task_SecretBaseEditorStartEdit(u8 id)
{
    s16 *data = gTasks[id].data;

    data[BASE_EDITOR_CHAR_POS] = 0;
    SecretBaseEditor_PrintField(id, 1);

    gTasks[id].func = Task_SecretBaseEditorEdit;
}

static void Task_SecretBaseEditorEdit(u8 id)
{
    s16 *data = gTasks[id].data;

    if ((gMain.newAndRepeatedKeys & DPAD_ANY) == DPAD_LEFT)
    {
        if (SecretBaseEditor_IsTextField(id) == TRUE)
        {
            if (data[BASE_EDITOR_CHAR_POS] != 0)
            {
                data[BASE_EDITOR_CHAR_POS] -= 1;
                SecretBaseEditor_PrintField(id, 1);
            }
        }
        return;
    }
    if ((gMain.newAndRepeatedKeys & DPAD_ANY) == DPAD_RIGHT)
    {
        if (SecretBaseEditor_IsTextField(id) == TRUE
         && SecretBaseEditor_GetLastCharPos(id) > data[BASE_EDITOR_CHAR_POS])
        {
            data[BASE_EDITOR_CHAR_POS] += 1;
            SecretBaseEditor_PrintField(id, 1);
        }
        return;
    }

    if ((gMain.newAndRepeatedKeys & DPAD_ANY) == DPAD_UP)
    {
        SecretBaseEditor_AdjustField(id, -1);
        SecretBaseEditor_PrintField(id, 1);
        return;
    }

    if ((gMain.newAndRepeatedKeys & DPAD_ANY) == DPAD_DOWN)
    {
        SecretBaseEditor_AdjustField(id, 1);
        SecretBaseEditor_PrintField(id, 1);
        return;
    }

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        SecretBaseEditor_UpdateParty(id);
        SecretBaseEditor_DrawCursor(id, 0, 0);
        SecretBaseEditor_PrintField(id, 0);
        gTasks[id].func = Task_SecretBaseEditor;
    }
}

static u8 SecretBaseEditor_IsTextField(u8 id)
{
    s16 *data = gTasks[id].data;

    if (data[BASE_EDITOR_CURSOR] == 0 || data[BASE_EDITOR_CURSOR] == 3)
        return TRUE;
    return FALSE;
}

static u8 SecretBaseEditor_GetLastCharPos(u8 id)
{
    s16 *data = gTasks[id].data;
    u8 i;

    if (data[BASE_EDITOR_CURSOR] == 0)
    {
        for (i = 0; i < PLAYER_NAME_LENGTH - 1; i++)
        {
            if (gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]].trainerName[i] == EOS)
                break;
        }
        return i;
    }
    return 9;
}

static void SecretBaseEditor_AdjustField(u8 id, s8 delta)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];
    u32 temp;
    u8 i;

    switch (data[BASE_EDITOR_CURSOR])
    {
    case 0:
        SecretBaseEditor_StepNameChar(id, delta);
        break;
    case 1:
        base->gender ^= 1;
        break;
    case 2:
        base->registryStatus ^= 1;
        break;
    case 3:
        temp = 1;
        for (i = data[BASE_EDITOR_CHAR_POS]; i < 9; i++)
            temp *= 10;
        temp = ((base->trainerId[3] << 24) | (base->trainerId[2] << 16) | (base->trainerId[1] << 8) | base->trainerId[0]) + temp * delta;
        base->trainerId[3] = (temp & 0xff000000) >> 24;
        base->trainerId[2] = (temp & 0xff0000) >> 16;
        base->trainerId[1] = (temp & 0xff00) >> 8;
        base->trainerId[0] = (temp & 0xff);
        break;
    case 4:
        if (base->language == GAME_LANGUAGE)
            base->language = 0;
        else
            base->language = GAME_LANGUAGE;
        break;
    case 5:
        SecretBaseEditor_StepLocation(id, delta);
        break;
    case 6:
    case 8:
    case 10:
    case 12:
    case 14:
    case 16:
        base->party.species[(data[BASE_EDITOR_CURSOR] - 6) / 2] += delta;
        if (base->party.species[(data[BASE_EDITOR_CURSOR] - 6) / 2] > SPECIES_CHIMECHO)
        {
            if (delta > 0)
                base->party.species[(data[BASE_EDITOR_CURSOR] - 6) / 2] = 0;
            else
                base->party.species[(data[BASE_EDITOR_CURSOR] - 6) / 2] = SPECIES_CHIMECHO;
        }
        break;
    case 7:
    case 9:
    case 11:
    case 13:
    case 15:
    case 17:
        base->party.levels[(data[BASE_EDITOR_CURSOR] - 7) / 2] += delta;
        if (base->party.levels[(data[BASE_EDITOR_CURSOR] - 7) / 2] > 100)
        {
            if (delta > 0)
                base->party.levels[(data[BASE_EDITOR_CURSOR] - 7) / 2] = 0;
            else
                base->party.levels[(data[BASE_EDITOR_CURSOR] - 7) / 2] = 100;
        }
        break;
    }
}

static void SecretBaseEditor_StepNameChar(u8 id, s8 delta)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];

    if (delta > 0)
    {
        if (base->trainerName[data[BASE_EDITOR_CHAR_POS]] == CHAR_9)
            base->trainerName[data[BASE_EDITOR_CHAR_POS]] = CHAR_A;
        else if (base->trainerName[data[BASE_EDITOR_CHAR_POS]] == CHAR_z)
            base->trainerName[data[BASE_EDITOR_CHAR_POS]] = EOS;
        else if (base->trainerName[data[BASE_EDITOR_CHAR_POS]] == EOS)
            base->trainerName[data[BASE_EDITOR_CHAR_POS]] = CHAR_A_GRAVE;
        else
            base->trainerName[data[BASE_EDITOR_CHAR_POS]] += 1;
    }
    else
    {
        if (base->trainerName[data[BASE_EDITOR_CHAR_POS]] == CHAR_A_GRAVE)
            base->trainerName[data[BASE_EDITOR_CHAR_POS]] = EOS;
        else if (base->trainerName[data[BASE_EDITOR_CHAR_POS]] == CHAR_A)
            base->trainerName[data[BASE_EDITOR_CHAR_POS]] = CHAR_9;
        else if (base->trainerName[data[BASE_EDITOR_CHAR_POS]] == EOS)
            base->trainerName[data[BASE_EDITOR_CHAR_POS]] = CHAR_z;
        else
            base->trainerName[data[BASE_EDITOR_CHAR_POS]] -= 1;
    }
}

static void SecretBaseEditor_StepLocation(u8 id, s8 delta)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *bases = gSaveBlock1Ptr->secretBases;
    s8 i, pos;

    if (delta > 0)
        pos = 74;
    else
        pos = 0;
    if (bases[data[BASE_EDITOR_SLOT]].secretBaseId != 0)
    {
        for (i = 0; i < 75; i++)
        {
            if (sSecretBaseLocations[i * 4] == bases[data[BASE_EDITOR_SLOT]].secretBaseId)
            {
                pos = i;
                break;
            }
        }
    }

    while (1)
    {
        pos += delta;
        if (delta > 0)
        {
            if (pos == 75)
                pos = 0;
        }
        else
        {
            if (pos < 0)
                pos = 74;
        }
        for (i = 0; i < SECRET_BASES_COUNT; i++)
        {
            if (i != data[BASE_EDITOR_SLOT] && sSecretBaseLocations[pos * 4] == bases[i].secretBaseId)
                break;
        }
        if (i == SECRET_BASES_COUNT)
            break;
    }

    bases[data[BASE_EDITOR_SLOT]].secretBaseId = sSecretBaseLocations[pos * 4];
}

static void SecretBaseEditor_UpdateParty(u8 id)
{
    s16 *data = gTasks[id].data;
    struct SecretBase *base = &gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]];
    struct Pokemon *mon;
    u16 evSum;
    u8 pos, i, j;

    if (data[BASE_EDITOR_CURSOR] < 6)
        return;

    if ((data[BASE_EDITOR_CURSOR] & 1) == 0)
    {
        pos = (data[BASE_EDITOR_CURSOR] - 6) / 2;
        if (base->party.species[pos] == 0)
        {
            for (i = pos; i < 5; i++)
            {
                base->party.species[i] = base->party.species[i + 1];
                base->party.levels[i] = base->party.levels[i + 1];
                base->party.heldItems[i] = base->party.heldItems[i + 1];
                base->party.personality[i] = base->party.personality[i + 1];
                base->party.EVs[i] = base->party.EVs[i + 1];
                for (j = 0; j < 4; j++)
                    base->party.moves[i * 4 + j] = base->party.moves[(i + 1) * 4 + j];
            }
            base->party.species[5] = 0;
            base->party.levels[5] = 0;
            base->party.heldItems[5] = 0;
            base->party.personality[5] = 0;
            base->party.EVs[5] = 0;
            for (i = 0; i < 4; i++)
                base->party.moves[5 * 4 + i] = 0;
            for (i = pos; i < 6; i++)
            {
                SecretBaseEditor_PrintMonName(id, i, 0);
                SecretBaseEditor_PrintMonLevel(id, i, 0);
            }
            return;
        }
        else
        {
            if (base->party.levels[pos] == 0)
                base->party.levels[pos] = 5;
        }
    }
    else
    {
        pos = (data[BASE_EDITOR_CURSOR] - 7) / 2;
        if (base->party.levels[pos] == 0)
        {
            for (i = pos; i < 5; i++)
            {
                base->party.species[i] = base->party.species[i + 1];
                base->party.levels[i] = base->party.levels[i + 1];
                base->party.heldItems[i] = base->party.heldItems[i + 1];
                base->party.personality[i] = base->party.personality[i + 1];
                base->party.EVs[i] = base->party.EVs[i + 1];
                for (j = 0; j < 4; j++)
                    base->party.moves[i * 4 + j] = base->party.moves[(i + 1) * 4 + j];
            }
            base->party.species[5] = 0;
            base->party.levels[5] = 0;
            base->party.heldItems[5] = 0;
            base->party.personality[5] = 0;
            base->party.EVs[5] = 0;
            for (i = 0; i < 4; i++)
                base->party.moves[5 * 4 + i] = 0;
            for (i = pos; i < 6; i++)
            {
                SecretBaseEditor_PrintMonName(id, i, 0);
                SecretBaseEditor_PrintMonLevel(id, i, 0);
            }
            return;
        }
        else
        {
            if (base->party.species[pos] == 0)
                base->party.species[pos] = SPECIES_TREECKO;
        }
    }

    mon = (struct Pokemon *)Alloc(sizeof(struct Pokemon));

    for (i = 0; i < pos; i++)
    {
        if (base->party.species[i] == 0)
        {
            base->party.species[i] = base->party.species[pos];
            base->party.levels[i] = base->party.levels[pos];
            base->party.species[pos] = 0;
            base->party.levels[pos] = 0;
            pos = i;
            break;
        }
    }

    CreateMon(mon, base->party.species[pos], base->party.levels[pos], USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);

    for (i = 0; i < 4; i++)
        base->party.moves[pos * 4 + i] = GetMonData(mon, MON_DATA_MOVE1 + i);
    base->party.heldItems[pos] = GetMonData(mon, MON_DATA_HELD_ITEM);
    base->party.personality[pos] = GetMonData(mon, MON_DATA_PERSONALITY);

    evSum = GetMonData(mon, MON_DATA_HP_EV);
    evSum += GetMonData(mon, MON_DATA_ATK_EV);
    evSum += GetMonData(mon, MON_DATA_DEF_EV);
    evSum += GetMonData(mon, MON_DATA_SPEED_EV);
    evSum += GetMonData(mon, MON_DATA_SPATK_EV);
    evSum += GetMonData(mon, MON_DATA_SPDEF_EV);

    base->party.EVs[pos] = (u8)(evSum / 6);

    Free(mon);

    for (i = 0; i < 6; i++)
    {
        SecretBaseEditor_PrintMonName(id, i, 0);
        SecretBaseEditor_PrintMonLevel(id, i, 0);
    }
}

static void Task_SecretBaseEditorMenu(u8 id)
{
    void (*func)(u8);
    s8 ret;

    ret = Menu_ProcessInput();

    switch (ret)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        PlaySE(SE_SELECT);
        ClearStdWindowAndFrameToTransparent(2, FALSE);
        ClearWindowTilemap(2);
        ScheduleBgCopyTilemapToVram(1);
        gTasks[id].func = Task_SecretBaseEditor;
        break;
    default:
        PlaySE(SE_SELECT);
        ClearStdWindowAndFrameToTransparent(2, FALSE);
        ClearWindowTilemap(2);
        ScheduleBgCopyTilemapToVram(1);
        func = sBaseEditorMenuActions[ret].func.void_u8;
        func(id);
    }
}

static void SecretBaseEditor_Randomize(u8 id)
{
    s16 *data = gTasks[id].data;

    RandomizeSecretBase((u8)data[BASE_EDITOR_SLOT]);
    SecretBaseEditor_PrintAll(id);
    CopyWindowToVram(1, COPYWIN_GFX);
    gTasks[id].func = Task_SecretBaseEditor;
}

static void SecretBaseEditor_Delete(u8 id)
{
    s16 *data = gTasks[id].data;

    ClearSecretBase(&gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_SLOT]]);
    SecretBaseEditor_PrintAll(id);
    CopyWindowToVram(1, COPYWIN_GFX);
    gTasks[id].func = Task_SecretBaseEditor;
}

static void SecretBaseEditor_Move(u8 id)
{
    s16 *data = gTasks[id].data;

    data[BASE_EDITOR_MOVE_MODE] = 0;
    SecretBaseEditor_OpenTargetWindow(id);
    SecretBaseEditor_PrintTarget(id);
    CopyWindowToVram((u8)data[BASE_EDITOR_TARGET_WINDOW], COPYWIN_GFX);
    gTasks[id].func = Task_SecretBaseEditorChooseTarget;
}

static void SecretBaseEditor_Swap(u8 id)
{
    s16 *data = gTasks[id].data;

    data[BASE_EDITOR_MOVE_MODE] = 1;
    SecretBaseEditor_OpenTargetWindow(id);
    SecretBaseEditor_PrintTarget(id);
    CopyWindowToVram((u8)data[BASE_EDITOR_TARGET_WINDOW], COPYWIN_GFX);
    gTasks[id].func = Task_SecretBaseEditorChooseTarget;
}

static void SecretBaseEditor_OpenTargetWindow(u8 id)
{
    s16 *data = gTasks[id].data;

    if (data[BASE_EDITOR_SLOT] == 0)
        data[BASE_EDITOR_TARGET] = 1;
    else
        data[BASE_EDITOR_TARGET] = 0;

    data[BASE_EDITOR_TARGET_WINDOW] = (s16)AddWindow(&sBaseEditorSubWindowTemplate[0]);
    DrawStdFrameWithCustomTileAndPalette((u8)data[BASE_EDITOR_TARGET_WINDOW], FALSE, 1, 14);

    if (data[BASE_EDITOR_MOVE_MODE] == 0)
        AddTextPrinterParameterized((u8)data[BASE_EDITOR_TARGET_WINDOW], FONT_NORMAL, gDebugText_WorldBaseMove, 0, 2, TEXT_SKIP_DRAW, NULL);
    else
        AddTextPrinterParameterized((u8)data[BASE_EDITOR_TARGET_WINDOW], FONT_NORMAL, gDebugText_WorldBaseSwap, 0, 2, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized((u8)data[BASE_EDITOR_TARGET_WINDOW], FONT_NORMAL, gText_RightArrow, 8, 18, TEXT_SKIP_DRAW, NULL);

    ScheduleBgCopyTilemapToVram(1);
}

static void SecretBaseEditor_PrintTarget(u8 id)
{
    s16 *data = gTasks[id].data;
    u8 *eos;

    FillWindowPixelRect((u8)data[BASE_EDITOR_TARGET_WINDOW], PIXEL_FILL(1), 32, 18, 80, 14);

    ConvertIntToDecimalStringN(gStringVar1, data[BASE_EDITOR_TARGET], STR_CONV_MODE_RIGHT_ALIGN, 2);
    AddTextPrinterParameterized((u8)data[BASE_EDITOR_TARGET_WINDOW], FONT_NORMAL, gStringVar1, 24, 18, TEXT_SKIP_DRAW, NULL);
    eos = StringCopyN(gStringVar1, gSaveBlock1Ptr->secretBases[data[BASE_EDITOR_TARGET]].trainerName, PLAYER_NAME_LENGTH);
    *eos = EOS;
    AddTextPrinterParameterized((u8)data[BASE_EDITOR_TARGET_WINDOW], FONT_NORMAL, gStringVar1, 48, 18, TEXT_SKIP_DRAW, NULL);
}

static void Task_SecretBaseEditorChooseTarget(u8 id)
{
    struct SecretBase *bases = gSaveBlock1Ptr->secretBases;
    struct SecretBase *tmp;
    s16 *data = gTasks[id].data;

    if (JOY_NEW(DPAD_UP | DPAD_LEFT))
    {
        PlaySE(SE_SELECT);
        data[BASE_EDITOR_TARGET] -= 1;
        if (data[BASE_EDITOR_SLOT] == data[BASE_EDITOR_TARGET])
            data[BASE_EDITOR_TARGET] -= 1;
        if (data[BASE_EDITOR_TARGET] < 0)
        {
            if (data[BASE_EDITOR_SLOT] == 19)
                data[BASE_EDITOR_TARGET] = 18;
            else
                data[BASE_EDITOR_TARGET] = 19;
        }
        SecretBaseEditor_PrintTarget(id);
        CopyWindowToVram((u8)data[BASE_EDITOR_TARGET_WINDOW], COPYWIN_GFX);
        return;
    }

    if (JOY_NEW(DPAD_DOWN | DPAD_RIGHT))
    {
        PlaySE(SE_SELECT);
        data[BASE_EDITOR_TARGET] += 1;
        if (data[BASE_EDITOR_SLOT] == data[BASE_EDITOR_TARGET])
            data[BASE_EDITOR_TARGET] += 1;
        if (data[BASE_EDITOR_TARGET] > 19)
        {
            if (data[BASE_EDITOR_SLOT] == 0)
                data[BASE_EDITOR_TARGET] = 1;
            else
                data[BASE_EDITOR_TARGET] = 0;
        }
        SecretBaseEditor_PrintTarget(id);
        CopyWindowToVram((u8)data[BASE_EDITOR_TARGET_WINDOW], COPYWIN_GFX);
        return;
    }

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        ClearStdWindowAndFrameToTransparent((u8)data[BASE_EDITOR_TARGET_WINDOW], FALSE);
        ClearWindowTilemap((u8)data[BASE_EDITOR_TARGET_WINDOW]);
        RemoveWindow((u8)data[BASE_EDITOR_TARGET_WINDOW]);
        ScheduleBgCopyTilemapToVram(1);

        if (data[BASE_EDITOR_MOVE_MODE] == 0)
        {
            bases[data[BASE_EDITOR_TARGET]] = bases[data[BASE_EDITOR_SLOT]];
            ClearSecretBase(&bases[data[BASE_EDITOR_SLOT]]);
        }
        else
        {
            tmp = (struct SecretBase *)Alloc(sizeof(struct SecretBase));
            *tmp = bases[data[BASE_EDITOR_TARGET]];
            bases[data[BASE_EDITOR_TARGET]] = bases[data[BASE_EDITOR_SLOT]];
            bases[data[BASE_EDITOR_SLOT]] = *tmp;
            Free(tmp);
        }

        SecretBaseEditor_PrintAll(id);
        CopyWindowToVram(1, COPYWIN_GFX);
        gTasks[id].func = Task_SecretBaseEditor;
        return;
    }
    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        ClearStdWindowAndFrameToTransparent((u8)data[BASE_EDITOR_TARGET_WINDOW], FALSE);
        ClearWindowTilemap((u8)data[BASE_EDITOR_TARGET_WINDOW]);
        RemoveWindow((u8)data[BASE_EDITOR_TARGET_WINDOW]);
        ScheduleBgCopyTilemapToVram(1);
        gTasks[id].func = Task_SecretBaseEditor;
    }
}

static void SecretBaseEditor_Exit(u8 id)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[id].func = Task_SecretBaseEditorExit;
}

static void Task_SecretBaseEditorExit(u8 id)
{
    u16 temp;
    u8 i, j;

    if (gPaletteFade.active)
        return;

    for (i = 0; i < SECRET_BASES_COUNT; i++)
    {
        if (gSaveBlock1Ptr->secretBases[i].secretBaseId == 0
         || gSaveBlock1Ptr->secretBases[i].trainerName[0] == EOS
         || gSaveBlock1Ptr->secretBases[i].trainerName[0] == CHAR_SPACE)
        {
            if (i == 0)
            {
                temp = gSaveBlock1Ptr->secretBases[i].numSecretBasesReceived;
                ClearSecretBase(&gSaveBlock1Ptr->secretBases[i]);
                gSaveBlock1Ptr->secretBases[i].numSecretBasesReceived = temp;
            }
            else
            {
                ClearSecretBase(&gSaveBlock1Ptr->secretBases[i]);
            }
        }
        else if (i == 0)
        {
            for (j = 0; j < 4; j++)
                gSaveBlock1Ptr->secretBases[0].trainerId[j] = gSaveBlock2Ptr->playerTrainerId[j];
            StringCopyN(gSaveBlock1Ptr->secretBases[0].trainerName, gSaveBlock2Ptr->playerName, GetNameLength(gSaveBlock2Ptr->playerName));
            gSaveBlock1Ptr->secretBases[0].gender = gSaveBlock2Ptr->playerGender;
            gSaveBlock1Ptr->secretBases[0].language = GAME_LANGUAGE;
        }
    }

    SetMainCallback2(CB2_ReturnToField);
    DestroyTask(id);
}

static u8 GetSecretBaseLocationField(u8 slot, u8 field)
{
    u8 i;
    u8 baseId = gSaveBlock1Ptr->secretBases[slot].secretBaseId;

    if (baseId == 0)
        return 0;

    for (i = 0; i < 75; i++)
    {
        if (sSecretBaseLocations[i * 4] == baseId)
            break;
    }
    if (i == 75)
        return 0;

    switch (field)
    {
    case 0:
        return sSecretBaseLocations[i * 4];
    case 1:
        return sSecretBaseLocations[i * 4 + 1];
    case 2:
        return sSecretBaseLocations[i * 4 + 2];
    case 3:
        return sSecretBaseLocations[i * 4 + 3];
    }
    return 0;
}

static const struct WindowTemplate sRoamerWindowTemplate = {0, 1, 1, 10, 10, 15, 1};

static const u8 sText_RoamerInactive[] = {
    EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_COLOR, TEXT_COLOR_DARK_GRAY, EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_SHADOW, TEXT_COLOR_LIGHT_GRAY, EOS
};
static const u8 sText_RoamerLatias[] = {
    EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_COLOR, TEXT_COLOR_RED, EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_SHADOW, TEXT_COLOR_LIGHT_RED, EOS
};
static const u8 sText_RoamerLatios[] = {
    EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_COLOR, TEXT_COLOR_BLUE, EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_SHADOW, TEXT_COLOR_LIGHT_BLUE, EOS
};

static u8 Task_RoamerMenu(void)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;
    s8 ret = Menu_ProcessInput();

    switch (ret)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        ClearStdWindowAndFrameToTransparent(data[0], FALSE);
        RemoveWindow(data[0]);
        DestroyDebugMenuTask();
        HideStartMenu();
        return 1;
    default:
        if (ret <= 1)
        {
            DebugSpawnRoamerHere(ret);
        }
        else if (ret == 2)
        {
            ClearRoamerData();
            ClearRoamerLocationData();
        }
        ClearStdWindowAndFrameToTransparent(data[0], FALSE);
        RemoveWindow(data[0]);
        DestroyDebugMenuTask();
        HideStartMenuWindow();
        return 1;
    }

    return 0;
}

static u8 DebugWorld_RoamerMenu(void)
{
    s16 *data;
    u8 id;

    DebugGetRoamerLocationName(gStringVar2);

    if (!ROAMER->active)
        StringCopy(gStringVar1, sText_RoamerInactive);
    else if (ROAMER->species == SPECIES_LATIAS)
        StringCopy(gStringVar1, sText_RoamerLatias);
    else
        StringCopy(gStringVar1, sText_RoamerLatios);
    StringAppend(gStringVar1, gStringVar2);

    id = CreateDebugMenuTask();
    data = gTasks[id].data;

    data[0] = (s16)AddWindow(&sRoamerWindowTemplate);

    DrawStdFrameWithCustomTileAndPalette((u8)data[0], FALSE, 0x214, 14);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, 0, 1, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gDebugText_WorldRoamerMenu, 8, 1 + 16, TEXT_SKIP_DRAW, NULL);
    InitMenuNormal((u8)data[0], FONT_NORMAL, 0, 18, 16, 4, 0);

    gMenuCallback = Task_RoamerMenu;
    return 0;
}

static u8 DebugWorld_GiveAllBerries(void)
{
    u16 i;

    ClearItemSlots(gSaveBlock1Ptr->bagPocket_Berries, BAG_BERRIES_COUNT);
    for (i = 0; i < 43; i++)
        AddBagItem(FIRST_BERRY_INDEX + i, 999);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_GiveAllTMsHMs(void)
{
    u16 i;

    ClearItemSlots(gSaveBlock1Ptr->bagPocket_TMHM, BAG_TMHM_COUNT);
    for (i = 0; i < 58; i++)
        AddBagItem(ITEM_TM01 + i, 99);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_GiveAllDecorations(void)
{
    ClearDecorationInventories();
    DebugAddAllDecorations();
    HideStartMenuWindow();
    return 1;
}

static const struct WindowTemplate sFishingSpotsWindowTemplate = {0, 1, 1, 15, 18, 15, 1};

static u16 CountSurfableTilesInSection(u8 section)
{
    u16 i, j, count = 0, startY, sectionHeight;

    sectionHeight = gMapHeader.mapLayout->height / 3;
    startY = sectionHeight * section;

    for (i = startY; i < startY + sectionHeight; i++)
    {
        for (j = 0; j < gMapHeader.mapLayout->width; j++)
        {
            if (MetatileBehavior_IsSurfableAndNotWaterfall(MapGridGetMetatileBehaviorAt(MAP_OFFSET + j, MAP_OFFSET + i)) == TRUE)
                count++;
        }
    }
    return count;
}

static u16 GetSurfableTileIndexInFront(void)
{
    u16 i, j, count = 0;
    s16 x, y;

    GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    x -= MAP_OFFSET;
    y -= MAP_OFFSET;

    for (i = 0; i < gMapHeader.mapLayout->height; i++)
    {
        for (j = 0; j < gMapHeader.mapLayout->width; j++)
        {
            if (MetatileBehavior_IsSurfableAndNotWaterfall(MapGridGetMetatileBehaviorAt(MAP_OFFSET + j, MAP_OFFSET + i)) == TRUE)
            {
                count++;
                if (x == j && y == i)
                    return count;
            }
        }
    }
    return count + 1;
}

static u8 DebugWorld_CloseFishingSpots(void)
{
    s16 *data;

    if (!JOY_NEW(A_BUTTON | B_BUTTON))
        return 0;

    data = gTasks[FindDebugMenuTask()].data;

    ClearStdWindowAndFrameToTransparent(data[0], FALSE);
    RemoveWindow(data[0]);
    DestroyDebugMenuTask();
    HideStartMenu();
    return 1;
}

static u8 DebugWorld_ShowFishingSpots(void)
{
    s16 *data;
    u8 id;
    u8 i;

    id = CreateDebugMenuTask();
    data = gTasks[id].data;

    data[0] = (s16)AddWindow(&sFishingSpotsWindowTemplate);

    DrawStdFrameWithCustomTileAndPalette(data[0], FALSE, 0x214, 14);
    AddTextPrinterParameterized(data[0], FONT_NORMAL, gDebugText_WorldFishingSpots, 0, 1, TEXT_SKIP_DRAW, NULL);

    for (i = 0; i < 3; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, CountSurfableTilesInSection(i), STR_CONV_MODE_RIGHT_ALIGN, 5);
        AddTextPrinterParameterized(data[0], FONT_NORMAL, gStringVar1, 32, (i + 1) * 16 + 1, TEXT_SKIP_DRAW, NULL);
        ConvertIntToDecimalStringN(gStringVar1, DebugGetFeebasSectionStart(i), STR_CONV_MODE_RIGHT_ALIGN, 5);
        AddTextPrinterParameterized(data[0], FONT_NORMAL, gStringVar1, 80, (i + 1) * 16 + 1, TEXT_SKIP_DRAW, NULL);
    }

    FeebasSeedRng(gSaveBlock1Ptr->dewfordTrends[0].rand);
    data[1] = CountSurfableTilesInSection(0) + CountSurfableTilesInSection(1) + CountSurfableTilesInSection(2);

    i = 0;
    while (1)
    {
        if (i == 6)
            break;

        data[2] = FeebasRandom() % data[1];

        if (data[2] == 0)
            data[2] = data[1];

        if (!(data[2] >= 1 && data[2] <= 3))
        {
            ConvertIntToDecimalStringN(gStringVar1, data[2], STR_CONV_MODE_RIGHT_ALIGN, 4);
            AddTextPrinterParameterized(data[0], FONT_NORMAL, gStringVar1, ((i % 3) * 5 + 1) * 8, (10 + (i / 3) * 2) * 8 + 1, 0, NULL);
            i++;
        }
    }
    ConvertIntToDecimalStringN(gStringVar1, GetSurfableTileIndexInFront(), STR_CONV_MODE_RIGHT_ALIGN, 4);
    AddTextPrinterParameterized(data[0], FONT_NORMAL, gStringVar1, 8, 128 + 1, 0, NULL);

    gMenuCallback = DebugWorld_CloseFishingSpots;
    return 0;
}

static u8 DebugWorld_TestCirclesMeet(void)
{
    StopMapMusic();
    PlayNewMapMusic(MUS_VS_TRAINER);
    TestBattleTransition(B_TRANSITION_FRONTIER_CIRCLES_MEET);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_TestCirclesCross(void)
{
    StopMapMusic();
    PlayNewMapMusic(MUS_VS_TRAINER);
    TestBattleTransition(B_TRANSITION_FRONTIER_CIRCLES_CROSS);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_TestCirclesAsymmetricSpiral(void)
{
    StopMapMusic();
    PlayNewMapMusic(MUS_VS_TRAINER);
    TestBattleTransition(B_TRANSITION_FRONTIER_CIRCLES_ASYMMETRIC_SPIRAL);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_TestCirclesSymmetricSpiral(void)
{
    StopMapMusic();
    PlayNewMapMusic(MUS_VS_TRAINER);
    TestBattleTransition(B_TRANSITION_FRONTIER_CIRCLES_SYMMETRIC_SPIRAL);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_TestCirclesMeetInSeq(void)
{
    StopMapMusic();
    PlayNewMapMusic(MUS_VS_TRAINER);
    TestBattleTransition(B_TRANSITION_FRONTIER_CIRCLES_MEET_IN_SEQ);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_TestCirclesCrossInSeq(void)
{
    StopMapMusic();
    PlayNewMapMusic(MUS_VS_TRAINER);
    TestBattleTransition(B_TRANSITION_FRONTIER_CIRCLES_CROSS_IN_SEQ);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_TestCirclesAsymmetricSpiralInSeq(void)
{
    StopMapMusic();
    PlayNewMapMusic(MUS_VS_TRAINER);
    TestBattleTransition(B_TRANSITION_FRONTIER_CIRCLES_ASYMMETRIC_SPIRAL_IN_SEQ);
    HideStartMenuWindow();
    return 1;
}

static u8 DebugWorld_TestCirclesSymmetricSpiralInSeq(void)
{
    StopMapMusic();
    PlayNewMapMusic(MUS_VS_TRAINER);
    TestBattleTransition(B_TRANSITION_FRONTIER_CIRCLES_SYMMETRIC_SPIRAL_IN_SEQ);
    HideStartMenuWindow();
    return 1;
}

static const struct WindowTemplate sMonOriginWindowTemplate = {0, 1, 1, 15, 14, 15, 1};

static void MonOrigin_DrawLabels(u8 win)
{
    DrawStdFrameWithCustomTileAndPalette(win, FALSE, 0x214, 14);

    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRom, 32, 1 + 16, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldOtName, 40, 1 + 32, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldOtGender, 0, 1 + 48, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldOtId, 24, 1 + 64, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldMetLocation, 8, 1 + 80, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldEggFlag, 8, 1 + 96, TEXT_SKIP_DRAW, NULL);
}

static void MonOrigin_PrintMon(u8 win, struct Pokemon *mon)
{
    FillWindowPixelRect(win, PIXEL_FILL(1), 0, 0, 28 * 8, 16);
    FillWindowPixelRect(win, PIXEL_FILL(1), 64, 16, 7 * 8, 16 * 6);

    GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
    StringCopy(gStringVar2, gSpeciesNames[GetMonData(mon, MON_DATA_SPECIES)]);
    StringExpandPlaceholders(gStringVar4, gDebugText_WorldSpecies);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(gStringVar1, GetMonData(mon, MON_DATA_MET_GAME), STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 64, 1 + 16, TEXT_SKIP_DRAW, NULL);

    GetMonData(mon, MON_DATA_OT_NAME, gStringVar1);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 64, 1 + 32, TEXT_SKIP_DRAW, NULL);

    if (GetMonData(mon, MON_DATA_OT_GENDER) == 0)
        AddTextPrinterParameterized(win, FONT_NORMAL, gText_MaleSymbol, 64, 1 + 48, TEXT_SKIP_DRAW, NULL);
    else
        AddTextPrinterParameterized(win, FONT_NORMAL, gText_FemaleSymbol, 64, 1 + 48, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(gStringVar1, GetMonData(mon, MON_DATA_OT_ID) & 0xFFFF, STR_CONV_MODE_LEADING_ZEROS, 5);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 64, 1 + 64, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(gStringVar1, GetMonData(mon, MON_DATA_MET_LOCATION), STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 64, 1 + 80, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(gStringVar1, GetMonData(mon, MON_DATA_IS_EGG), STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 64, 1 + 96, 0, NULL);
}

static u8 GetNextPartyMonId(s16 *partyId, s8 delta)
{
    struct Pokemon *mon = gPlayerParty;
    s16 pos = *partyId + delta;
    s16 i;

    if (pos < 0)
        pos = 5;
    if (pos > 5)
        pos = 0;

    if (delta > 0)
    {
        for (i = 0; i < 5; i++)
        {
            if (GetMonData(&mon[pos], MON_DATA_SPECIES) != 0)
            {
                *partyId = pos;
                return TRUE;
            }
            pos++;
            if (pos > 5)
                pos = 0;
        }
    }
    else
    {
        for (i = 0; i < 5; i++)
        {
            if (GetMonData(&mon[pos], MON_DATA_SPECIES) != 0)
            {
                *partyId = pos;
                return TRUE;
            }
            pos--;
            if (pos < 0)
                pos = 5;
        }
    }
    return FALSE;
}

static u8 DebugWorld_HandleMonOriginInput(void)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;

    if (JOY_NEW(DPAD_LEFT))
    {
        if (GetNextPartyMonId(&data[1], -1) == TRUE)
        {
            PlaySE(SE_SELECT);
            MonOrigin_PrintMon(data[0], &gPlayerParty[data[1]]);
        }
        return 0;
    }

    if (JOY_NEW(DPAD_RIGHT))
    {
        if (GetNextPartyMonId(&data[1], 1) == TRUE)
        {
            PlaySE(SE_SELECT);
            MonOrigin_PrintMon(data[0], &gPlayerParty[data[1]]);
        }
        return 0;
    }

    if (JOY_NEW(B_BUTTON))
    {
        ClearStdWindowAndFrameToTransparent(data[0], FALSE);
        RemoveWindow(data[0]);
        DestroyDebugMenuTask();
        HideStartMenuWindow();
        return 1;
    }

    return 0;
}

static u8 DebugWorld_ShowMonOrigin(void)
{
    s16 *data;
    u8 id;

    id = CreateDebugMenuTask();
    data = gTasks[id].data;

    data[0] = (s16)AddWindow(&sMonOriginWindowTemplate);
    data[1] = 0;

    MonOrigin_DrawLabels((s8)data[0]);
    MonOrigin_PrintMon((s8)data[0], &gPlayerParty[data[1]]);

    gMenuCallback = DebugWorld_HandleMonOriginInput;
    return 0;
}

#define PARTY_EDITOR_X 14
#define PARTY_EDITOR_Y 0

static void PartyEditor_PrintName(u8 no);
static void PartyEditor_PrintGender(u8 no);
static void PartyEditor_PrintLevel(u8 no);
static void PartyEditor_PrintEntry(u8 no);
static void PartyEditor_EditSpecies(u8 no, s8 p);
static void PartyEditor_Close(void);
static void PartyEditor_DrawCursor(u8 pt);
static u8 Task_PartyEditorGender(u8 no);
static u8 Task_PartyEditorMain(void);

typedef struct
{
    s16 species;
    s8 level;
    u8 edited;
} DebugPartyMon;

static const u8 sPartyEditorFieldX[] = {15, 22, 25};

static DebugPartyMon sDebugPartyMons[6];
static EWRAM_DATA u8 sPartyEditorCursorPos = 0;

void DebugWorld_InitPartyEditor(void)
{
    u8 i;
    u8 windowId, subWindowId;

    windowId = DebugMenu_CreateWindow(14, 1, 15, 6 * 2);
    subWindowId = DebugMenu_CreateSubWindow(1, 15, 28, 2 * 2);

    DrawStdWindowFrame(windowId, FALSE);
    DrawStdWindowFrame(subWindowId, FALSE);

    FillWindowPixelBuffer(windowId, PIXEL_FILL(1));
    FillWindowPixelBuffer(subWindowId, PIXEL_FILL(1));

    AddTextPrinterParameterized(subWindowId, FONT_NORMAL, gDebugText_WorldPokeSetHelp, 0, 1, 0, NULL);

    for (i = 0; i < 6; i++)
    {
        sDebugPartyMons[i].species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES);
        if (sDebugPartyMons[i].species != 0)
        {
            sDebugPartyMons[i].level = GetMonData(&gPlayerParty[i], MON_DATA_LEVEL);

            PartyEditor_PrintName(i);
            PartyEditor_PrintGender(i);
            PartyEditor_PrintLevel(i);
        }
        else
        {
            sDebugPartyMons[i].level = 1;
        }
        sDebugPartyMons[i].edited = 0;
    }

    CopyWindowToVram(windowId, COPYWIN_FULL);
    CopyWindowToVram(subWindowId, COPYWIN_FULL);

    sPartyEditorCursorPos = 0;
    PartyEditor_MoveArrow(windowId, sPartyEditorCursorPos, sPartyEditorCursorPos);
    gMenuCallback = Task_PartyEditorMain;
}

static void PartyEditor_PrintName(u8 no)
{
    s32 index = DebugMenu_GetWindowId();
    FillWindowPixelRect(index, PIXEL_FILL(1), 8, 1 + no * 16 + 1, 6 * 10, 15);
    AddTextPrinterParameterized(index, FONT_NORMAL, gSpeciesNames[sDebugPartyMons[no].species], 8, 1 + no * 16, 0, NULL);
}

static void PartyEditor_PrintGender(u8 no)
{
    enum { X = 10 * 8 };
    u8 gender;
    u8 unknownGender[] = {CHAR_QUESTION_MARK, EOS};

    gender = GetMonGender(&gPlayerParty[no]);

    if (gender == MON_MALE)
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, gText_MaleSymbol, X, 1 + no * 16, 0, NULL);
    else if (gender == MON_FEMALE)
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, gText_FemaleSymbol, X, 1 + no * 16, 0, NULL);
    else
        AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, unknownGender, X, 1 + no * 16, 0, NULL);
}

static void PartyEditor_PrintLevel(u8 no)
{
    ConvertIntToDecimalStringN(gStringVar1, sDebugPartyMons[no].level, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, gStringVar1, 12 * 8 + 6, 1 + no * 16, 0, NULL);
}

static void PartyEditor_PrintEntry(u8 no)
{
    if (sDebugPartyMons[no].species != 0)
    {
        PartyEditor_PrintName(no);
        PartyEditor_PrintGender(no);
        PartyEditor_PrintLevel(no);
    }

    PartyEditor_DrawCursor(5);
}

static void PartyEditor_EditSpecies(u8 no, s8 p)
{
    if (sDebugPartyMons[no].species == 0 && sDebugPartyMons[no].edited == 0 && p == 1)
        sDebugPartyMons[no].species = SPECIES_TREECKO - 1;

    sDebugPartyMons[no].species += p;

    if (sDebugPartyMons[no].species >= SPECIES_CHIMECHO)
        sDebugPartyMons[no].species -= SPECIES_CHIMECHO;
    if (sDebugPartyMons[no].species < 0)
        sDebugPartyMons[no].species += SPECIES_CHIMECHO;

    CreateMon(&gPlayerParty[no], sDebugPartyMons[no].species, sDebugPartyMons[no].level, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);

    sDebugPartyMons[no].edited = 1;
}

static void PartyEditor_EditGender(u8 no)
{
    if (sDebugPartyMons[no].species == 0)
        return;

    Task_PartyEditorGender(no);
}

static void PartyEditor_EditLevel(u8 no, s8 p)
{
    if (sDebugPartyMons[no].species == 0)
        return;

    sDebugPartyMons[no].level += p;

    if (sDebugPartyMons[no].level > 100)
        sDebugPartyMons[no].level = 1;
    if (sDebugPartyMons[no].level < 1)
        sDebugPartyMons[no].level = 100;

    SetMonData(&gPlayerParty[no], MON_DATA_EXP, &gExperienceTables[gSpeciesInfo[sDebugPartyMons[no].species].growthRate][sDebugPartyMons[no].level]);
    CalculateMonStats(&gPlayerParty[no]);
}

static void PartyEditor_Close(void)
{
    u8 i, j;
    struct Pokemon tempMon;

    for (i = 0; i < 5; i++)
    {
        for (j = i + 1; j < 6; j++)
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL) == 0)
            {
                tempMon = gPlayerParty[i];
                gPlayerParty[i] = gPlayerParty[j];
                gPlayerParty[j] = tempMon;
            }
        }
    }

    CalculatePlayerPartyCount();

    if (gPlayerPartyCount == 0)
    {
        CreateMon(&gPlayerParty[0], 1, 10, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
        gPlayerPartyCount = 1;
    }
}

static void PartyEditor_DrawCursor(u8 direction)
{
    u8 column, row;
    u8 oldPos;

    PlaySE(SE_SELECT);

    oldPos = sPartyEditorCursorPos;

    column = sPartyEditorCursorPos / 6;
    row = sPartyEditorCursorPos % 6;

    if (direction == 0)
    {
        if (row != 0)
            sPartyEditorCursorPos--;
        else
            sPartyEditorCursorPos = column * 6 + 5;
    }
    if (direction == 1)
    {
        if (row != 5)
            sPartyEditorCursorPos++;
        else
            sPartyEditorCursorPos = column * 6;
    }
    if (direction == 2)
    {
        if (column != 0)
            sPartyEditorCursorPos -= 6;
        else
            sPartyEditorCursorPos = 12 + row;
    }
    if (direction == 3)
    {
        if (column != 2)
            sPartyEditorCursorPos += 6;
        else
            sPartyEditorCursorPos = row;
    }

    PartyEditor_MoveArrow(DebugMenu_GetWindowId(), oldPos, sPartyEditorCursorPos);
}

static u8 Task_PartyEditorMain(void)
{
    if (JOY_NEW(DPAD_UP))
    {
        PartyEditor_DrawCursor(0);
        return 0;
    }

    if (JOY_NEW(DPAD_DOWN))
    {
        PartyEditor_DrawCursor(1);
        return 0;
    }

    if (JOY_NEW(DPAD_LEFT))
    {
        PartyEditor_DrawCursor(2);
        return 0;
    }

    if (JOY_NEW(DPAD_RIGHT))
    {
        PartyEditor_DrawCursor(3);
        return 0;
    }

    if (JOY_REPEAT(A_BUTTON))
    {
        if (sPartyEditorCursorPos <= 5)
            PartyEditor_EditSpecies(sPartyEditorCursorPos, 1);
        if (sPartyEditorCursorPos >= 6 && sPartyEditorCursorPos <= 11)
            PartyEditor_EditGender(sPartyEditorCursorPos % 6);
        if (sPartyEditorCursorPos >= 12 && sPartyEditorCursorPos <= 17)
            PartyEditor_EditLevel(sPartyEditorCursorPos % 6, 1);

        PartyEditor_PrintEntry(sPartyEditorCursorPos % 6);
        return 0;
    }

    if (JOY_REPEAT(B_BUTTON))
    {
        if (sPartyEditorCursorPos <= 5)
            PartyEditor_EditSpecies(sPartyEditorCursorPos, -1);
        if (sPartyEditorCursorPos >= 6 && sPartyEditorCursorPos <= 11)
            PartyEditor_EditGender(sPartyEditorCursorPos % 6);
        if (sPartyEditorCursorPos >= 12 && sPartyEditorCursorPos <= 17)
            PartyEditor_EditLevel(sPartyEditorCursorPos % 6, -1);

        PartyEditor_PrintEntry(sPartyEditorCursorPos % 6);
        return 0;
    }
    if (JOY_REPEAT(R_BUTTON))
    {
        if (sPartyEditorCursorPos <= 5)
            PartyEditor_EditSpecies(sPartyEditorCursorPos, 10);
        if (sPartyEditorCursorPos >= 6 && sPartyEditorCursorPos <= 11)
            PartyEditor_EditGender(sPartyEditorCursorPos % 6);
        if (sPartyEditorCursorPos >= 12 && sPartyEditorCursorPos <= 17)
            PartyEditor_EditLevel(sPartyEditorCursorPos % 6, 10);

        PartyEditor_PrintEntry(sPartyEditorCursorPos % 6);
        return 0;
    }

    if (JOY_REPEAT(L_BUTTON))
    {
        if (sPartyEditorCursorPos <= 5)
            PartyEditor_EditSpecies(sPartyEditorCursorPos, -10);
        if (sPartyEditorCursorPos >= 6 && sPartyEditorCursorPos <= 11)
            PartyEditor_EditGender(sPartyEditorCursorPos % 6);
        if (sPartyEditorCursorPos >= 12 && sPartyEditorCursorPos <= 17)
            PartyEditor_EditLevel(sPartyEditorCursorPos % 6, -10);

        PartyEditor_PrintEntry(sPartyEditorCursorPos % 6);
        return 0;
    }

    if (JOY_NEW(START_BUTTON))
    {
        PartyEditor_Close();
        DebugMenu_Exit();
        return 1;
    }

    return 0;
}

static u8 Task_PartyEditorGender(u8 no)
{
    u32 personalityVal, pow_rnd;
    u8 newGender, gender;
    u16 species;

    species = GetMonData(&gPlayerParty[no], MON_DATA_SPECIES);
    gender = GetMonGender(&gPlayerParty[no]);
    newGender = gSpeciesInfo[species].genderRatio;
    if (newGender == MON_MALE || newGender == MON_FEMALE || newGender == MON_GENDERLESS)
        return GetMonGender(&gPlayerParty[no]);

    switch (gender)
    {
    case MON_MALE:
        newGender = MON_FEMALE;
        break;
    case MON_FEMALE:
        newGender = MON_MALE;
        break;
    default:
        return MON_MALE;
    }

    do
    {
        personalityVal = Random();
        personalityVal |= (Random() << 16);
    } while (GetGenderFromSpeciesAndPersonality(species, personalityVal) != newGender);

    pow_rnd = GetMonData(&gPlayerParty[no], MON_DATA_IVS);

    CreateMon(&gPlayerParty[no], sDebugPartyMons[no].species, sDebugPartyMons[no].level, USE_RANDOM_IVS, TRUE, personalityVal, OT_ID_PLAYER_ID, 0);

    return newGender;
}

#define POKEBLOCK_FLAVOR_SPICY 0
#define POKEBLOCK_FLAVOR_DRY 1
#define POKEBLOCK_FLAVOR_SWEET  2
#define POKEBLOCK_FLAVOR_BITTER 3
#define POKEBLOCK_FLAVOR_SOUR  4

static EWRAM_DATA struct Pokeblock *sDebugPokeblock = NULL;

static const struct WindowTemplate sPokeblockMakerWindowTemplate = {0, 1, 1, 11, 14, 15, 1};

static u8 PokeblockMaker_InitNames(u8 *str, struct Pokeblock *c)
{
    s16 *data = &gTasks[FindDebugMenuTask()].data[1];

    u8 plusCount = 0;
    u8 minusCount = 0;
    u8 zeroCount = 0;
    u8 i;

    for (i = 0; i < 6; i++)
    {
        data[i] = GetPokeblockData(c, PBLOCK_SPICY + i);
        if (i != 5)
        {
            if (data[i] > 0)
                plusCount++;
            else if (data[i] < 0)
                minusCount++;
            else
                zeroCount++;
        }
    }

    if (data[0] >= 50 || data[1] >= 50 || data[2] >= 50 || data[3] >= 50 || data[4] >= 50)
    {
        StringCopy(str, gText_GoldPokeblock);
        return PBLOCK_CLR_GOLD;
    }

    if (plusCount == 4)
    {
        StringCopy(str, gText_WhitePokeblock);
        return PBLOCK_CLR_WHITE;
    }

    data[6] = 0;
    for (i = 0; i < 5; i++)
    {
        if (data[i] == 2)
            data[6]++;
    }
    if (data[6] == 3 || zeroCount == 5 || minusCount == 4)
    {
        StringCopy(str, gText_BlackPokeblock);
        return PBLOCK_CLR_BLACK;
    }

    if (plusCount == 3)
    {
        StringCopy(str, gText_GrayPokeblock);
        return PBLOCK_CLR_GRAY;
    }

    if (plusCount == 2 || minusCount == 2)
    {
        data[6] = 6;
        data[7] = 0;
        for (i = 0; i < 5; i++)
        {
            if (data[i] != 0)
            {
                if (data[6] == 6)
                    data[6] = i;
                else
                    data[7] = i;
            }
        }
        if (data[data[6]] >= data[data[7]])
            data[8] = data[6];
        else
            data[8] = data[7];

        if (data[8] == 0)
        {
            StringCopy(str, gText_PurplePokeblock);
            return PBLOCK_CLR_PURPLE;
        }
        if (data[8] == 1)
        {
            StringCopy(str, gText_IndigoPokeblock);
            return PBLOCK_CLR_INDIGO;
        }
        if (data[8] == 2)
        {
            StringCopy(str, gText_BrownPokeblock);
            return PBLOCK_CLR_BROWN;
        }
        if (data[8] == 3)
        {
            StringCopy(str, gText_LiteBluePokeblock);
            return PBLOCK_CLR_LITE_BLUE;
        }
        if (data[8] == 4)
        {
            StringCopy(str, gText_OlivePokeblock);
            return PBLOCK_CLR_OLIVE;
        }
    }

    if (plusCount == 1 || minusCount == 1)
    {
        if (data[0] != 0)
        {
            StringCopy(str, gText_RedPokeblock);
            return PBLOCK_CLR_RED;
        }
        if (data[1] != 0)
        {
            StringCopy(str, gText_BluePokeblock);
            return PBLOCK_CLR_BLUE;
        }
        if (data[2] != 0)
        {
            StringCopy(str, gText_PinkPokeblock);
            return PBLOCK_CLR_PINK;
        }
        if (data[3] != 0)
        {
            StringCopy(str, gText_GreenPokeblock);
            return PBLOCK_CLR_GREEN;
        }
        if (data[4] != 0)
        {
            StringCopy(str, gText_YellowPokeblock);
            return PBLOCK_CLR_YELLOW;
        }
    }

    StringCopy(str, gText_FiveMarks);
    return 0;
}

static void PokeblockMaker_FormatParam(u8 *str, s16 p)
{
    s16 digit, divisor, started;
    u8 i;

    if (p >= 0)
    {
        ConvertIntToDecimalStringN(str, p, STR_CONV_MODE_RIGHT_ALIGN, 3);
    }
    else
    {
        for (i = 0; i < 4; i++)
            str[i] = CHAR_SPACE;
        str[4] = EOS;

        p *= (-1);
        divisor = 100;
        started = 0;
        for (i = 0; i < 3; i++)
        {
            digit = p / divisor;
            if (started != 0 || i == 2 || digit != 0)
            {
                str[i + 1] = CHAR_0 + digit;
                if (started == 0)
                    str[i] = CHAR_HYPHEN;
                started = 1;
            }
            p %= divisor;
            divisor /= 10;
        }
    }
}

static void PokeblockMaker_PrintParams(u8 pos, u8 win)
{
    struct Pokeblock *c = sDebugPokeblock;

    switch (pos)
    {
    case 0:
        PokeblockMaker_FormatParam(gStringVar1, (s16)c->spicy);
        break;
    case 1:
        PokeblockMaker_FormatParam(gStringVar1, (s16)c->dry);
        break;
    case 2:
        PokeblockMaker_FormatParam(gStringVar1, (s16)c->sweet);
        break;
    case 3:
        PokeblockMaker_FormatParam(gStringVar1, (s16)c->bitter);
        break;
    case 4:
        PokeblockMaker_FormatParam(gStringVar1, (s16)c->sour);
        break;
    case 5:
        PokeblockMaker_FormatParam(gStringVar1, (s16)c->feel);
    }

    FillWindowPixelRect(win, PIXEL_FILL(1), 48, 16 + pos * 16, 24, 16);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 48, 18 + pos * 16, 0, NULL);
}

static void PokeblockMaker_AdjustParam(u8 pos, s8 p)
{
    struct Pokeblock *c = sDebugPokeblock;

    switch (pos)
    {
    case 0:
        c->spicy += p;
        break;
    case 1:
        c->dry += p;
        break;
    case 2:
        c->sweet += p;
        break;
    case 3:
        c->bitter += p;
        break;
    case 4:
        c->sour += p;
        break;
    case 5:
        c->feel += p;
    }
}

static void PokeblockMaker_PrintNames(u8 win)
{
    sDebugPokeblock->color = PokeblockMaker_InitNames(gStringVar1, sDebugPokeblock);
    FillWindowPixelRect(win, PIXEL_FILL(1), 0, 0, 88, 16);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 0, 2, 0, NULL);
}

static u8 PokeblockMaker_OpenWindow(void)
{
    u8 win;
    u8 i;

    win = (s16)AddWindow(&sPokeblockMakerWindowTemplate);

    DrawStdFrameWithCustomTileAndPalette(win, FALSE, 0x214, 14);
    PokeblockMaker_PrintNames(win);
    AddTextPrinterParameterized(win, FONT_NORMAL, gText_Spicy, 8, 18, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gText_Dry, 8, 34, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gText_Sweet, 8, 50, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gText_Bitter, 8, 66, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gText_Sour, 8, 82, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldFeel, 8, 98, TEXT_SKIP_DRAW, NULL);
    for (i = 0; i < 6; i++)
        PokeblockMaker_PrintParams(i, win);
    InitMenuNormal(win, FONT_NORMAL, 0, 18, 16, 6, 0);

    return win;
}

static u8 PokeblockMaker_AddPokeblock(u8 win)
{
    struct Pokeblock *c = sDebugPokeblock;
    u8 count = 0, i;

    if (c->color == PBLOCK_CLR_BLACK)
    {
        if (c->spicy == 2)
            count++;
        if (c->sweet == 2)
            count++;
        if (c->bitter == 2)
            count++;
        if (c->dry == 2)
            count++;
        if (c->sour == 2)
            count++;
        if (count != 3)
        {
            c->spicy = 2;
            c->sweet = 2;
            c->bitter = 2;
        }
    }

    PokeblockMaker_PrintNames(win);
    for (i = 0; i < 6; i++)
        PokeblockMaker_PrintParams(i, win);

    return AddPokeblock(c);
}

static u8 Task_PokeblockMaker(void)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;
    s8 ret = Menu_ProcessInput();
    u8 pos = Menu_GetCursorPos();

    switch (ret)
    {
    case MENU_NOTHING_CHOSEN:
        if (JOY_REPEAT(DPAD_LEFT))
        {
            PokeblockMaker_AdjustParam(pos, -1);
            PokeblockMaker_PrintParams(pos, (u8)data[0]);
            PokeblockMaker_PrintNames((u8)data[0]);
        }
        else if (JOY_REPEAT(DPAD_RIGHT))
        {
            PokeblockMaker_AdjustParam(pos, 1);
            PokeblockMaker_PrintParams(pos, (u8)data[0]);
            PokeblockMaker_PrintNames((u8)data[0]);
        }
        break;
    case MENU_B_PRESSED:
        ClearStdWindowAndFrameToTransparent(data[0], FALSE);
        RemoveWindow(data[0]);
        DestroyDebugMenuTask();
        Free(sDebugPokeblock);
        HideStartMenu();
        return 1;
    default:
        PokeblockMaker_AddPokeblock((u8)data[0]);
    }

    return 0;
}

static u8 DebugWorld_PokeblockMaker(void)
{
    u8 id;

    sDebugPokeblock = (struct Pokeblock *)AllocZeroed(sizeof(struct Pokeblock));

    id = CreateDebugMenuTask();
    gTasks[id].data[0] = PokeblockMaker_OpenWindow();
    gMenuCallback = Task_PokeblockMaker;
    return 0;
}

static const struct WindowTemplate sPartySecretWindowTemplate = {0, 1, 1, 20, 18, 15, 1};

static void PartySecret_PrintLabels(u8 win)
{
    DrawStdFrameWithCustomTileAndPalette(win, FALSE, 0x214, 14);

    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldHpEv, 8, 17, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldAtkEv, 8, 33, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldDefEv, 8, 49, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldSpeedEv, 8, 65, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldSpAtkEv, 8, 81, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldSpDefEv, 8, 97, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldTotalEv, 8, 113, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldFriendship, 8, 129, TEXT_SKIP_DRAW, NULL);
}

static void PartySecret_PrintMon(struct Pokemon *mon, s16 *data)
{
    enum { VX = 20 * 8 - 6 * 5 };
    u8 *p;

    FillWindowPixelRect((u8)data[0], PIXEL_FILL(1), 0, 0, 20 * 8, 16);
    GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
    for (p = gStringVar1; *p != EOS; p++)
        ;
    *p++ = CHAR_SLASH;
    p = StringCopy(p, gSpeciesNames[GetMonData(mon, MON_DATA_SPECIES)]);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, 0, 1, TEXT_SKIP_DRAW, NULL);

    data[2] = GetMonData(mon, MON_DATA_HP_EV);
    data[1] = data[2];
    ConvertIntToDecimalStringN(gStringVar1, data[2], STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, VX, 17, TEXT_SKIP_DRAW, NULL);

    data[2] = GetMonData(mon, MON_DATA_ATK_EV);
    data[1] += data[2];
    ConvertIntToDecimalStringN(gStringVar1, data[2], STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, VX, 33, TEXT_SKIP_DRAW, NULL);

    data[2] = GetMonData(mon, MON_DATA_DEF_EV);
    data[1] += data[2];
    ConvertIntToDecimalStringN(gStringVar1, data[2], STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, VX, 49, TEXT_SKIP_DRAW, NULL);

    data[2] = GetMonData(mon, MON_DATA_SPEED_EV);
    data[1] += data[2];
    ConvertIntToDecimalStringN(gStringVar1, data[2], STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, VX, 65, TEXT_SKIP_DRAW, NULL);

    data[2] = GetMonData(mon, MON_DATA_SPATK_EV);
    data[1] += data[2];
    ConvertIntToDecimalStringN(gStringVar1, data[2], STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, VX, 81, TEXT_SKIP_DRAW, NULL);

    data[2] = GetMonData(mon, MON_DATA_SPDEF_EV);
    data[1] += data[2];
    ConvertIntToDecimalStringN(gStringVar1, data[2], STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, VX, 97, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(gStringVar1, data[1], STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, VX, 113, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(gStringVar1, GetMonData(mon, MON_DATA_FRIENDSHIP), STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized((u8)data[0], FONT_NORMAL, gStringVar1, VX, 129, 0, NULL);
}

static u8 PartySecret_HandleInput(void)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;

    if (JOY_NEW(DPAD_LEFT))
    {
        data[4]--;
        if (data[4] < 0)
            data[4] = gPlayerPartyCount - 1;
        PartySecret_PrintMon(&gPlayerParty[data[4]], data);
        return 0;
    }
    if (JOY_NEW(DPAD_RIGHT))
    {
        data[4]++;
        if (data[4] >= gPlayerPartyCount)
            data[4] = 0;
        PartySecret_PrintMon(&gPlayerParty[data[4]], data);
        return 0;
    }

    if (JOY_NEW(B_BUTTON))
    {
        ClearStdWindowAndFrameToTransparent(data[0], FALSE);
        RemoveWindow(data[0]);
        DestroyDebugMenuTask();
        HideStartMenu();
        return 1;
    }

    return 0;
}

u8 DebugAction_InspectPartySecret(void)
{
    s16 *data;
    u8 id;

    id = CreateDebugMenuTask();
    data = gTasks[id].data;
    data[0] = (s16)AddWindow(&sPartySecretWindowTemplate);
    data[4] = 0;
    PartySecret_PrintLabels((u8)data[0]);
    PartySecret_PrintMon(&gPlayerParty[0], data);
    CalculatePlayerPartyCount();
    gMenuCallback = PartySecret_HandleInput;

    PutWindowTilemap((u8)data[0]);
    ScheduleBgCopyTilemapToVram(0);

    return 0;
}

#define TAG_ICON_CHECK_1 (256)
#define TAG_ICON_CHECK_2 (TAG_ICON_CHECK_1 + 1)
#define TAG_ICON_CHECK_3 (TAG_ICON_CHECK_2 + 1)
#define TAG_ICON_CHECK_4 (TAG_ICON_CHECK_3 + 1)
#define TAG_ICON_CHECK_5 (TAG_ICON_CHECK_4 + 1)
#define TAG_ICON_CHECK_6 (TAG_ICON_CHECK_5 + 1)
#define TAG_ICON_CHECK_7 (TAG_ICON_CHECK_6 + 1)
#define TAG_ICON_CHECK_8 (TAG_ICON_CHECK_7 + 1)
#define TAG_ICON_CHECK_9 (TAG_ICON_CHECK_8 + 1)
#define TAG_ICON_CHECK_10 (TAG_ICON_CHECK_9 + 1)
#define TAG_ICON_CHECK_11 (TAG_ICON_CHECK_10 + 1)
#define TAG_ICON_CHECK_12 (TAG_ICON_CHECK_11 + 1)

enum
{
    ICON_CHECK_FIRST_ID,
    ICON_CHECK_PAGE_SIZE,

    ICON_CHECK_SPRITE_1,
    ICON_CHECK_SPRITE_2,
    ICON_CHECK_SPRITE_3,
    ICON_CHECK_SPRITE_4,
    ICON_CHECK_SPRITE_5,
    ICON_CHECK_SPRITE_6,
    ICON_CHECK_SPRITE_7,
    ICON_CHECK_SPRITE_8,
    ICON_CHECK_SPRITE_9,
    ICON_CHECK_SPRITE_10,
    ICON_CHECK_SPRITE_11,
    ICON_CHECK_SPRITE_12,

    ICON_CHECK_MODE,
    ICON_CHECK_LAST_ID,
};

static const struct BgTemplate sIconCheckBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    }
};

static const struct WindowTemplate sIconCheckWindowTemplates[] =
{
    {0, 0, 0, 30, 20, 15, 1},
    DUMMY_WIN_TEMPLATE,
};

static u8 DebugWorld_OpenItemIconCheck(void)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gMenuCallback = DebugWorld_ItemIconCheckFade;
    return 0;
}

static u8 DebugWorld_ItemIconCheckFade(void)
{
    if (gPaletteFade.active)
        return 0;

    CleanupOverworldWindowsAndTilemaps();
    SetMainCallback2(CB2_InitItemIconCheck);
    HideStartMenuWindow();
    return 1;
}

static void IconCheck_Init(u8 mode)
{
    u8 id;

    SetVBlankHBlankCallbacksToNull();
    ClearScheduledBgCopiesToVram();
    ScanlineEffect_Stop();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();

    ResetVramOamAndBgCntRegs();

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sIconCheckBgTemplates, 1);

    ResetAllBgsCoordinates();

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);

    ShowBg(0);

    SetGpuReg(REG_OFFSET_BLDCNT, 0);

    InitWindows(sIconCheckWindowTemplates);
    DeactivateAllTextPrinters();

    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    PutWindowTilemap(0);

    id = CreateTask(Task_IconCheck, 0);
    gTasks[id].data[ICON_CHECK_FIRST_ID] = 1;
    gTasks[id].data[ICON_CHECK_MODE] = mode;
    if (mode == 0)
    {
        gTasks[id].data[ICON_CHECK_PAGE_SIZE] = 12;
        gTasks[id].data[ICON_CHECK_LAST_ID] = ITEMS_COUNT - 1;
    }
    else
    {
        FillWindowPixelRect(0, PIXEL_FILL(3), 112, 66, 32, 28);
        gTasks[id].data[ICON_CHECK_PAGE_SIZE] = 1;
        gTasks[id].data[ICON_CHECK_LAST_ID] = NUM_DECORATIONS;
    }

    IconCheck_Redraw(id);

    ScheduleBgCopyTilemapToVram(0);

    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);

    SetVBlankCallback(VBlankCB_IconCheck);
    SetMainCallback2(CB2_IconCheckMain);
}

static void CB2_InitItemIconCheck(void)
{
    IconCheck_Init(0);
}

static void CB2_IconCheckMain(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void VBlankCB_IconCheck(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void IconCheck_CreateIcons(u8 id, u16 item)
{
    s16 *data = gTasks[id].data;
    u8 i;

    if (data[ICON_CHECK_MODE] == 0)
    {
        for (i = 0; i < 12; i++)
        {
            data[ICON_CHECK_SPRITE_1 + i] = (s16)AddItemIconSprite(TAG_ICON_CHECK_1 + i, TAG_ICON_CHECK_1 + i, item + i);
            gSprites[data[ICON_CHECK_SPRITE_1 + i]].oam.priority = 0;
            gSprites[data[ICON_CHECK_SPRITE_1 + i]].x2 = 16 + (i / 6) * 120;
            gSprites[data[ICON_CHECK_SPRITE_1 + i]].y2 = 24 + (i % 6) * 24;
        }
    }
    else
    {
        data[ICON_CHECK_SPRITE_1] = (s16)gpu_pal_decompress_alloc_tag_and_upload(&sPlaceDecorationGraphicsDataBuffer, (u8)item);
        gSprites[data[ICON_CHECK_SPRITE_1]].oam.priority = 0;
        gSprites[data[ICON_CHECK_SPRITE_1]].x = 64;
        gSprites[data[ICON_CHECK_SPRITE_1]].y = 80;

        data[ICON_CHECK_SPRITE_2] = AddDecorationIconObject((u8)item, 128, 80, 0, TAG_ICON_CHECK_1, TAG_ICON_CHECK_1);
    }
}

static void IconCheck_DestroyIcons(u8 id)
{
    s16 *data = gTasks[id].data;
    u8 i;

    if (data[ICON_CHECK_MODE] == 0)
    {
        for (i = 0; i < 12; i++)
        {
            DestroySpriteAndFreeResources(&gSprites[data[ICON_CHECK_SPRITE_1 + i]]);
            FreeSpriteTilesByTag(TAG_ICON_CHECK_1 + i);
            FreeSpritePaletteByTag(TAG_ICON_CHECK_1 + i);
        }
    }
    else
    {
        DestroySpriteAndFreeResources(&gSprites[data[ICON_CHECK_SPRITE_1]]);
        DestroySpriteAndFreeResources(&gSprites[data[ICON_CHECK_SPRITE_2]]);
        FreeSpriteTilesByTag(TAG_ICON_CHECK_1);
        FreeSpritePaletteByTag(TAG_ICON_CHECK_1);
    }
}

static void IconCheck_PrintNames(u8 id)
{
    s16 *data = gTasks[id].data;
    u8 i;

    FillWindowPixelBuffer(0, PIXEL_FILL(1));

    if (data[ICON_CHECK_MODE] == 0)
    {
        for (i = 0; i < 12; i++)
        {
            ConvertIntToDecimalStringN(gStringVar1, data[ICON_CHECK_FIRST_ID] + i, STR_CONV_MODE_LEADING_ZEROS, 3);
            StringAppend(gStringVar1, GetItemName(data[ICON_CHECK_FIRST_ID] + i));
            AddTextPrinterParameterized(0, FONT_SMALL, gStringVar1, 24 + (i / 6) * 120, 16 + (i % 6) * 24, TEXT_SKIP_DRAW, NULL);
        }
    }
    else
    {
        FillWindowPixelRect(0, PIXEL_FILL(3), 112, 66, 32, 28);
        ConvertIntToDecimalStringN(gStringVar1, data[ICON_CHECK_FIRST_ID], STR_CONV_MODE_LEADING_ZEROS, 3);
        StringAppend(gStringVar1, gDecorations[data[ICON_CHECK_FIRST_ID]].name);
        AddTextPrinterParameterized(0, FONT_SMALL, gStringVar1, 8, 8, TEXT_SKIP_DRAW, NULL);
    }

    CopyWindowToVram(0, COPYWIN_GFX);
}

static void IconCheck_Redraw(u8 id)
{
    s16 *data = gTasks[id].data;

    IconCheck_DestroyIcons(id);
    IconCheck_CreateIcons(id, data[ICON_CHECK_FIRST_ID]);
    IconCheck_PrintNames(id);
}

static void Task_IconCheck(u8 id)
{
    s16 *data = gTasks[id].data;

    if (gPaletteFade.active)
        return;

    // -12
    if (JOY_REPEAT(DPAD_UP))
    {
        if (data[ICON_CHECK_FIRST_ID] == 1)
            return;

        data[ICON_CHECK_FIRST_ID] -= data[ICON_CHECK_PAGE_SIZE];
        if (data[ICON_CHECK_FIRST_ID] < 1)
            data[ICON_CHECK_FIRST_ID] = 1;

        PlaySE(SE_SELECT);
        IconCheck_Redraw(id);
        return;
    }

    // +12
    if (JOY_REPEAT(DPAD_DOWN))
    {
        if (data[ICON_CHECK_FIRST_ID] == data[ICON_CHECK_LAST_ID] - data[ICON_CHECK_PAGE_SIZE] + 1)
            return;

        data[ICON_CHECK_FIRST_ID] += data[ICON_CHECK_PAGE_SIZE];
        if (data[ICON_CHECK_FIRST_ID] > data[ICON_CHECK_LAST_ID] - data[ICON_CHECK_PAGE_SIZE] + 1)
            data[ICON_CHECK_FIRST_ID] = data[ICON_CHECK_LAST_ID] - data[ICON_CHECK_PAGE_SIZE] + 1;

        PlaySE(SE_SELECT);
        IconCheck_Redraw(id);
        return;
    }

    // -60
    if (JOY_REPEAT(DPAD_LEFT))
    {
        if (data[ICON_CHECK_MODE] != 0)
            return;
        if (data[ICON_CHECK_FIRST_ID] == 1)
            return;

        data[ICON_CHECK_FIRST_ID] -= 60;
        if (data[ICON_CHECK_FIRST_ID] < 1)
            data[ICON_CHECK_FIRST_ID] = 1;

        PlaySE(SE_SELECT);
        IconCheck_Redraw(id);
        return;
    }

    // +60
    if (JOY_REPEAT(DPAD_RIGHT))
    {
        if (data[ICON_CHECK_MODE] != 0)
            return;
        if (data[ICON_CHECK_FIRST_ID] == data[ICON_CHECK_LAST_ID] - 11)
            return;

        data[ICON_CHECK_FIRST_ID] += 60;
        if (data[ICON_CHECK_FIRST_ID] > data[ICON_CHECK_LAST_ID] - 11)
            data[ICON_CHECK_FIRST_ID] = data[ICON_CHECK_LAST_ID] - 11;

        PlaySE(SE_SELECT);
        IconCheck_Redraw(id);
        return;
    }

    // Previous category
    if (JOY_REPEAT(L_BUTTON))
    {
        if (data[ICON_CHECK_MODE] != 0)
            return;

        switch (IconCheck_GetPocket(id))
        {
        case 1:
            data[ICON_CHECK_FIRST_ID] = ITEM_MASTER_BALL;
            break;
        case 2:
            data[ICON_CHECK_FIRST_ID] = ITEM_POTION;
            break;
        case 3:
            data[ICON_CHECK_FIRST_ID] = FIRST_BERRY_INDEX;
            break;
        case 4:
            data[ICON_CHECK_FIRST_ID] = ITEM_BRIGHT_POWDER;
            break;
        case 5:
            data[ICON_CHECK_FIRST_ID] = ITEM_MACH_BIKE;
            break;
        case 6:
            data[ICON_CHECK_FIRST_ID] = ITEM_TM01;
            break;
        default:
            return;
        }

        PlaySE(SE_SELECT);
        IconCheck_Redraw(id);
        return;
    }

    // Next category
    if (JOY_REPEAT(R_BUTTON))
    {
        if (data[ICON_CHECK_MODE] != 0)
            return;

        switch (IconCheck_GetPocket(id))
        {
        case 0:
            data[ICON_CHECK_FIRST_ID] = ITEM_POTION;
            break;
        case 1:
            data[ICON_CHECK_FIRST_ID] = FIRST_BERRY_INDEX;
            break;
        case 2:
            data[ICON_CHECK_FIRST_ID] = ITEM_BRIGHT_POWDER;
            break;
        case 3:
            data[ICON_CHECK_FIRST_ID] = ITEM_MACH_BIKE;
            break;
        case 4:
            data[ICON_CHECK_FIRST_ID] = ITEM_TM01;
            break;
        case 5:
            data[ICON_CHECK_FIRST_ID] = ITEM_15C + 1;
            break;
        default:
            return;
        }

        PlaySE(SE_SELECT);
        IconCheck_Redraw(id);
        return;
    }

    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        IconCheck_Exit(id);
    }
}

static u8 IconCheck_GetPocket(u8 id)
{
    s16 *data = gTasks[id].data;

    if (data[ICON_CHECK_FIRST_ID] >= ITEM_MASTER_BALL && data[ICON_CHECK_FIRST_ID] < ITEM_POTION)
        return 0;
    if (data[ICON_CHECK_FIRST_ID] >= ITEM_POTION && data[ICON_CHECK_FIRST_ID] < FIRST_BERRY_INDEX)
        return 1;
    if (data[ICON_CHECK_FIRST_ID] >= FIRST_BERRY_INDEX && data[ICON_CHECK_FIRST_ID] < ITEM_BRIGHT_POWDER)
        return 2;
    if (data[ICON_CHECK_FIRST_ID] >= ITEM_BRIGHT_POWDER && data[ICON_CHECK_FIRST_ID] < ITEM_MACH_BIKE)
        return 3;
    if (data[ICON_CHECK_FIRST_ID] >= ITEM_MACH_BIKE && data[ICON_CHECK_FIRST_ID] < ITEM_TM01)
        return 4;
    if (data[ICON_CHECK_FIRST_ID] >= ITEM_TM01 && data[ICON_CHECK_FIRST_ID] <= ITEM_15C)
        return 5;
    return 6;
}

static void IconCheck_Exit(u8 id)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[id].func = Task_IconCheckExit;
}

static void Task_IconCheckExit(u8 id)
{
    if (gPaletteFade.active)
        return;

    FreeAllSpritePalettes();
    ResetSpriteData();
    SetMainCallback2(CB2_ReturnToField);
    DestroyTask(id);
}

static u8 DebugWorld_OpenDecorationIconCheck(void)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gMenuCallback = DebugWorld_DecorationIconCheckFade;
    return 0;
}

static u8 DebugWorld_DecorationIconCheckFade(void)
{
    if (gPaletteFade.active)
        return 0;

    CleanupOverworldWindowsAndTilemaps();
    SetMainCallback2(CB2_InitDecorationIconCheck);
    HideStartMenuWindow();
    return 1;
}

static void CB2_InitDecorationIconCheck(void)
{
    IconCheck_Init(1);
}

static u16 RngTest_CountHits(u16 *data)
{
    u16 hits = 0, value;
    u16 minVal, maxVal;
    u32 i;

    if (data[1] <= data[2])
    {
        minVal = data[1];
        maxVal = data[2];
    }
    else
    {
        minVal = data[2];
        maxVal = data[1];
    }

    for (i = 0; i < data[4]; i++)
    {
        value = Random() % data[3];
        if (value >= minVal && value <= maxVal)
            hits++;
    }

    return hits;
}

static void RngTest_DrawWindow(u8 win)
{
    enum { VX = 13 * 8 - 6 };

    DrawStdFrameWithCustomTileAndPalette(win, FALSE, 0x214, 14);

    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandFrom, 8, 1, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandTo, 8, 17, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandRange, 8, 33, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandTimes, 8, 49, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandResults, 8, 65, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandBlank, 96, 65, TEXT_SKIP_DRAW, NULL);

    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandZero, VX, 2, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandZero, VX, 18, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandZero, VX, 34, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandZero, VX, 50, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(win, FONT_NORMAL, gDebugText_WorldRandZero, VX, 66, TEXT_SKIP_DRAW, NULL);

    InitMenuInUpperLeftCornerNormal(win, 4, 0);
}

static void RngTest_PrintResult(u16 value, u8 win)
{
    ConvertIntToDecimalStringN(gStringVar1, value, STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 13 * 8 - 6 * 5, 65, 0, NULL);
}

static void RngTest_AdjustParam(u16 *value, s8 step, u8 y, u8 win)
{
    *value += step;

    ConvertIntToDecimalStringN(gStringVar1, *value, STR_CONV_MODE_RIGHT_ALIGN, 5);
    AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar1, 13 * 8 - 6 * 5, y * 16 + 1, 0, NULL);
}

static u8 RngTest_HandleInput(void)
{
    s16 *data = gTasks[FindDebugMenuTask()].data;
    s8 step, pos, ret;

    if (JOY_HELD(R_BUTTON))
        step = 100;
    else
        step = 1;

    ret = Menu_ProcessInput();
    pos = Menu_GetCursorPos();

    switch (ret)
    {
    case MENU_NOTHING_CHOSEN:
        if (JOY_REPEAT(DPAD_LEFT))
            RngTest_AdjustParam((u16 *)&data[1 + pos], -step, pos, (u8)data[0]);
        else if (JOY_REPEAT(DPAD_RIGHT))
            RngTest_AdjustParam((u16 *)&data[1 + pos], step, pos, (u8)data[0]);
        break;
    case MENU_B_PRESSED:
        ClearStdWindowAndFrameToTransparent(data[0], FALSE);
        RemoveWindow(data[0]);
        DestroyDebugMenuTask();
        HideStartMenu();
        return 1;
    default:
        if (data[3] != 0)
        {
            PlaySE(SE_SELECT);
            RngTest_PrintResult(RngTest_CountHits((u16 *)data), (u8)data[0]);
        }
    }

    return 0;
}

static const struct WindowTemplate sRngTestWindowTemplate = {0, 1, 1, 13, 10, 15, 1};

u8 DebugAction_RngTest(void)
{
    s16 *data;
    u8 id;

    id = CreateDebugMenuTask();
    data = gTasks[id].data;

    data[0] = (s16)AddWindow(&sRngTestWindowTemplate);
    RngTest_DrawWindow((u8)data[0]);
    PutWindowTilemap(data[0]);
    ScheduleBgCopyTilemapToVram(0);
    gMenuCallback = RngTest_HandleInput;

    return 0;
}

typedef struct
{
    u32 trainerId;

    u8 windowId;
    u8 digit;
    u8 taskId;
    u8 unused;
} TrainerIdEditor;

static const u8 sText_ColorRed[] = {
    EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_COLOR, TEXT_COLOR_RED, EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_SHADOW, TEXT_COLOR_LIGHT_RED, EOS
};
static const u8 sText_ColorDarkGray[] = {
    EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_COLOR, TEXT_COLOR_DARK_GRAY, EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_SHADOW, TEXT_COLOR_LIGHT_GRAY, EOS
};

static const struct WindowTemplate sTrainerIdEditorWindowTemplate = {0, 1, 1, 12, 6, 15, 1};

static void TrainerIdEditor_Print(TrainerIdEditor *editor)
{
    u8 *eos;
    u32 divisor, cardId;
    u8 i;

    cardId = editor->trainerId;
    divisor = 1000000000;
    for (i = 0; i < 10; i++)
    {
        gStringVar1[i] = CHAR_0 + (cardId / divisor);
        cardId %= divisor;
        divisor /= 10;
    }
    gStringVar1[i] = EOS;

    eos = StringCopyN(gStringVar4, gStringVar1, editor->digit);
    *eos = EOS;
    StringAppend(gStringVar4, sText_ColorRed);
    eos = StringAppendN(gStringVar4, &gStringVar1[editor->digit], 1);
    *eos = EOS;
    StringAppend(gStringVar4, sText_ColorDarkGray);
    StringAppend(gStringVar4, &gStringVar1[editor->digit + 1]);

    AddTextPrinterParameterized(editor->windowId, FONT_NORMAL, gStringVar4, 8, 32, 0, NULL);
}

static u8 TrainerIdEditor_HandleInput(void)
{
    TrainerIdEditor *editor = (TrainerIdEditor *)gTasks[FindDebugMenuTask()].data;
    u32 param = 0;
    u16 i;

    if (JOY_NEW(DPAD_UP))
    {
        param = 1;
        for (i = 0; i < 9 - editor->digit; i++)
            param *= 10;
        editor->trainerId += param;
        TrainerIdEditor_Print(editor);
        return 0;
    }
    if (JOY_NEW(DPAD_DOWN))
    {
        param = 1;
        for (i = 0; i < 9 - editor->digit; i++)
            param *= 10;
        editor->trainerId -= param;
        TrainerIdEditor_Print(editor);
        return 0;
    }
    if (JOY_NEW(DPAD_LEFT))
    {
        if (editor->digit != 0)
        {
            editor->digit--;
            TrainerIdEditor_Print(editor);
        }
        return 0;
    }
    if (JOY_NEW(DPAD_RIGHT))
    {
        if (editor->digit != 9)
        {
            editor->digit++;
            TrainerIdEditor_Print(editor);
        }
        return 0;
    }

    if (JOY_NEW(A_BUTTON))
    {
        SetTrainerId(editor->trainerId, gSaveBlock2Ptr->playerTrainerId);
        ClearStdWindowAndFrameToTransparent(editor->windowId, FALSE);
        RemoveWindow(editor->windowId);
        DestroyDebugMenuTask();
        HideStartMenu();
        return 1;
    }

    if (JOY_NEW(B_BUTTON))
    {
        ClearStdWindowAndFrameToTransparent(editor->windowId, FALSE);
        RemoveWindow(editor->windowId);
        DestroyDebugMenuTask();
        HideStartMenu();
        return 1;
    }

    return 0;
}

u8 DebugAction_ChangeTrainerId(void)
{
    TrainerIdEditor *editor;
    u8 id;

    id = CreateDebugMenuTask();
    editor = (TrainerIdEditor *)gTasks[id].data;
    editor->trainerId = GetTrainerId(gSaveBlock2Ptr->playerTrainerId);
    editor->digit = 0;
    editor->windowId = AddWindow(&sTrainerIdEditorWindowTemplate);

    DrawStdFrameWithCustomTileAndPalette(editor->windowId, FALSE, 0x214, 14);
    AddTextPrinterParameterized(editor->windowId, FONT_NORMAL, gDebugText_WorldIdChangeHelp, 0, 0, TEXT_SKIP_DRAW, NULL);
    TrainerIdEditor_Print(editor);
    PutWindowTilemap(editor->windowId);
    ScheduleBgCopyTilemapToVram(0);

    gMenuCallback = TrainerIdEditor_HandleInput;

    return 0;
}

static const struct ItemSlot sDebugStartingItems[] =
{
    {ITEM_POKE_BALL, 10},
    {ITEM_ULTRA_BALL, 15},
    {ITEM_GREAT_BALL, 20},
    {ITEM_MASTER_BALL, 25},
    {ITEM_ACRO_BIKE, 1},
    {ITEM_OLD_ROD, 1},
    {ITEM_GOOD_ROD, 1},
    {ITEM_SUPER_ROD, 1},
    {ITEM_POKEBLOCK_CASE, 1},
    {ITEM_WAILMER_PAIL, 1},
    {ITEM_ITEMFINDER, 1},
    {0, 0},
};

void DebugGiveStartingItems(void)
{
    u16 i = 0;

    ClearBag();

    while (1)
    {
        if (sDebugStartingItems[i].itemId == 0)
            break;
        AddBagItem(sDebugStartingItems[i].itemId, sDebugStartingItems[i].quantity);
        i++;
    }
}

static void PartyEditor_MoveArrow(u8 win, u8 oldPos, u8 newPos)
{
    u8 cursorWidth, cursorHeight;

    cursorWidth = GetMenuCursorDimensionByFont(FONT_NORMAL, 0);
    cursorHeight = GetMenuCursorDimensionByFont(FONT_NORMAL, 1);

    FillWindowPixelRect(win, PIXEL_FILL(1), sPartyEditorColumnX[oldPos / 6], 1 + (oldPos % 6) * 16, cursorWidth, cursorHeight);
    AddTextPrinterParameterized(win, FONT_NORMAL, gText_SelectorArrow, sPartyEditorColumnX[newPos / 6], 1 + (newPos % 6) * 16, 0, NULL);
}

#endif
