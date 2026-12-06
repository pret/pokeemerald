#ifdef DEBUG

#include "global.h"
#include "international_string_util.h"
#include "field_effect.h"
#include "constants/field_effects.h"
#include "apprentice.h"
#include "battle_factory_screen.h"
#include "battle_pyramid.h"
#include "battle_records.h"
#include "battle_setup.h"
#include "battle_transition.h"
#include "coins.h"
#include "contest.h"
#include "contest_util.h"
#include "data.h"
#include "daycare.h"
#include "decoration_inventory.h"
#include "dewford_trend.h"
#include "debug_menu.h"
#include "debug_menu_internal.h"
#include "debug_menu_bmp.h"
#include "berry.h"
#include "credits.h"
#include "easy_chat.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "field_control_avatar.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "field_screen_effect.h"
#include "field_specials.h"
#include "field_weather.h"
#include "frontier_pass.h"
#include "frontier_util.h"
#include "item.h"
#include "link.h"
#include "link_rfu.h"
#include "list_menu.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "match_call.h"
#include "mauville_old_man.h"
#include "move_relearner.h"
#include "naming_screen.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokeblock.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "pokemon_summary_screen.h"
#include "pokenav.h"
#include "random.h"
#include "region_map.h"
#include "recorded_battle.h"
#include "load_save.h"
#include "lilycove_lady.h"
#include "roamer.h"
#include "roulette.h"
#include "rtc.h"
#include "safari_zone.h"
#include "save_location.h"
#include "script_pokemon_util.h"
#include "script.h"
#include "script_menu.h"
#include "secret_base.h"
#include "sound.h"
#include "start_menu.h"
#include "strings.h"
#include "string_util.h"
#include "task.h"
#include "text_window.h"
#include "trade.h"
#include "trainer_card.h"
#include "trainer_hill.h"
#include "tv.h"
#include "walda_phrase.h"
#include "wild_encounter.h"
#include "window.h"
#include "constants/battle.h"
#include "constants/battle_frontier.h"
#include "constants/battle_pyramid.h"
#include "constants/coins.h"
#include "constants/contest.h"
#include "constants/decorations.h"
#include "constants/easy_chat.h"
#include "constants/field_specials.h"
#include "constants/frontier_util.h"
#include "constants/lilycove_lady.h"
#include "constants/mauville_old_man.h"
#include "constants/weather.h"
#include "constants/berry.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/hold_effects.h"
#include "constants/game_stat.h"
#include "constants/maps.h"
#include "constants/moves.h"
#include "constants/rematches.h"
#include "constants/rgb.h"
#include "constants/secret_bases.h"
#include "constants/species.h"
#include "constants/trainer_hill.h"
#include "constants/vars.h"
#include "constants/songs.h"

#include "bg.h"
#include "clock.h"
#include "clear_save_data_menu.h"
#include "debug_message.h"
#include "decoration.h"
#include "item_icon.h"
#include "m4a.h"
#include "money.h"
#include "mystery_event_menu.h"
#include "mystery_gift_menu.h"
#include "pokemon_animation.h"
#include "reset_rtc_screen.h"
#include "scanline_effect.h"
#include "save.h"
#include "sprite.h"
#include "trainer_pokemon_sprites.h"
#include "constants/trainers.h"
#include "constants/characters.h"
#include "wallclock.h"

#define DEBUG_WIN_CHR (1)
#define FST_SUB_WIN_CHR (DEBUG_WIN_CHR + (DMENU_WINX2 * DMENU_MSG_MAX * 2))
#define DBG_WIN_VER_CHR (1)
#define DBG_WIN_VER_X (1)
#define DBG_WIN_VER_Y (1)
#define DBG_WIN_VER_SX (12)
#define DBG_WIN_VER_SY (6)
#define DBG_WIN_DATE_CHR (DBG_WIN_VER_CHR + DBG_WIN_VER_SX * DBG_WIN_VER_SY)
#define DBG_WIN_DATE_X (1)
#define DBG_WIN_DATE_Y (10)
#define DBG_WIN_DATE_SX (14)
#define DBG_WIN_DATE_SY (4)
#define DBG_WIN_CONT_DATE_CHR (DBG_WIN_DATE_CHR + DBG_WIN_DATE_SX * DBG_WIN_DATE_SY)
#define DBG_WIN_CONT_DATE_X (1)
#define DBG_WIN_CONT_DATE_Y (15)
#define DBG_WIN_CONT_DATE_SX (14)
#define DBG_WIN_CONT_DATE_SY (4)
#define DBG_FONT_PAL (15)

static const u8 sText_On[] = _("ON{UNK_SPACER}");
static const u8 sText_Off[] = _("OFF");
static const u8 *const sDebugFlagLabels[] = {
    sText_Off, sText_On,
};

extern u8 GameClear(void);
extern bool8 gDisableMusic;
extern bool8 gWildEncountersDisabled;
extern const u8 *DebugGetFacingBerryTreeInfo(void);
extern void DebugTestCut(void);
extern void DebugTestRockSmash(void);
extern void DebugTestFlash(void);
extern void DebugTestStrength(void);
extern void DebugTestWaterfall(void);
extern void DebugTestSecretPower(void);

static u8 Boot_Battle(void);
static u8 Boot_FrontAnim(void);
static u8 Boot_BackAnim(void);
static u8 Boot_Field(void);
static u8 Boot_Continue(void);
static u8 Boot_Test(void);
static u8 Boot_Test2(void);
static u8 Boot_Effect(void);
static u8 Boot_Link(void);
static u8 Boot_Sound(void);
static u8 Boot_Erase(void);
static u8 Boot_Receive(void);
static u8 Boot_Send(void);
static u8 Boot_Trade(void);
static u8 Boot_Clock(void);
static u8 Boot_ResetRtc(void);
static u8 Boot_Convert(void);
static u8 Boot_EditRtc(void);

static void MakeDebugCom(void);

static u8 InputDebugSubmenu(const struct MenuAction *menu);
static u8 WaitForDebugKeyEnd(void);
static void DrawDebugSubmenu(const struct MenuAction *menu, u8 width, u8 menuMax);

static u8 DebugMenuInit(void);
static u8 DebugMenuKeyMain(void);
static u8 DebugAction_Close(void);
static u8 DebugAction_FrontierTest(void);
static u8 DebugAction_Unused1(void);
static u8 DebugAction_Unused2(void);
static u8 OpenContestTestMenu(void);
static u8 OpenDaycareTestMenu(void);
static u8 DebugAction_TvTest(void);
static u8 OpenFontTest(void);
static u8 DebugAction_EventTest(void);
static u8 DebugAction_Unused3(void);
static u8 OpenCardToolsMenu(void);
static u8 DebugAction_Item(void);
static u8 DebugAction_Portraits(void);
static u8 DebugAction_CheckTime(void);
static u8 DebugAction_SetTime(void);
static u8 DebugAction_DexNational(void);
static u8 DebugAction_DexHoenn(void);
static u8 DebugAction_CreateMon(void);
static u8 DebugAction_Graphics(void);
static u8 DebugAction_TrainerGraphics(void);
static u8 DebugAction_FieldBattle(void);
static u8 DebugAction_Badges(void);
static u8 DebugAction_DexMode(void);
static u8 DebugAction_EnigmaBerry(void);
static u8 DebugAction_FieldMoves(void);
static u8 DebugAction_Bgm(void);
static u8 DebugAction_SizeComparison(void);
static u8 DebugAction_Safari(void);
static u8 DebugAction_Rematch(void);
static u8 DebugAction_MirageRnd(void);
static u8 DebugAction_HallOfFame(void);
static u8 DebugAction_MysteryEvent(void);
static u8 DebugAction_GameStats(void);
static u8 DebugAction_WeatherEvent(void);
static u8 DebugAction_BerryTree(void);
static u8 DebugAction_Metatile(void);
static u8 DebugAction_Pokeblocks(void);
static u8 DebugAction_Credits(void);
static u8 DebugAction_Backup(void);
static u8 DebugAction_Lilycove(void);
static u8 DebugAction_PlayTime(void);
static u8 DebugAction_BadEgg(void);

static void DebugMenu_DrawList(void);
static void DrawDebugMapPosition(void);
static void DrawDebugHeapUsage(void);

static void DrawDebugMapId(void);

void PrintBootBuildDate(void);
void PrintBootContinueDate(void);

static u8 DebugAction_Warp(void);
static u8 OpenPartyEditor(void);
static u8 DebugAction_Bg(void);
static u8 DebugAction_Encounter(void);
static u8 DebugAction_GameClear(void);

static u8 DebugAction_TowerStage(void);

u8 DebugAction_ChangeName(void);

const struct MenuAction gDebugMenuItems[] =
{
    {gDebugText_FieldMenuClose, {.u8_void = DebugAction_Close}},
    {gDebugText_FieldMenuFontTest, {.u8_void = OpenFontTest}},
    {gDebugText_FieldMenuFrontierTest, {.u8_void = DebugAction_FrontierTest}},
    {gDebugText_FieldMenuUnused1, {.u8_void = DebugAction_Unused1}},
    {gDebugText_FieldMenuUnused2, {.u8_void = DebugAction_Unused2}},
    {gDebugText_FieldMenuContestTest, {.u8_void = OpenContestTestMenu}},
    {gDebugText_FieldMenuTvTest, {.u8_void = DebugAction_TvTest}},
    {gDebugText_FieldMenuWorldTest, {.u8_void = DebugAction_WorldMenu}},
    {gDebugText_FieldMenuWarp, {.u8_void = DebugAction_Warp}},
    {gDebugText_FieldMenuParty, {.u8_void = OpenPartyEditor}},
    {gDebugText_FieldMenuBg, {.u8_void = DebugAction_Bg}},
    {gDebugText_FieldMenuDaycareTest, {.u8_void = OpenDaycareTestMenu}},
    {gDebugText_FieldMenuEventTest, {.u8_void = DebugAction_EventTest}},
    {gDebugText_FieldMenuUnused3, {.u8_void = DebugAction_Unused3}},
    {gDebugText_FieldMenuMisc, {.u8_void = DebugAction_MiscMenu}},
    {gDebugText_FieldMenuGameClear, {.u8_void = DebugAction_GameClear}},
    {gDebugText_FieldMenuEncounter, {.u8_void = DebugAction_Encounter}},
    {gDebugText_FieldMenuPlayTime, {.u8_void = DebugAction_PlayTime}},
    {gDebugText_FieldMenuItem, {.u8_void = DebugAction_Item}},
    {gDebugText_FieldMenuMapTravel, {.u8_void = OpenDebugFlyMap}},
    {gDebugText_FieldMenuPortraits, {.u8_void = DebugAction_Portraits}},
    {gDebugText_FieldMenuCheckTime, {.u8_void = DebugAction_CheckTime}},
    {gDebugText_FieldMenuSetTime, {.u8_void = DebugAction_SetTime}},
    {gDebugText_FieldMenuDexNational, {.u8_void = DebugAction_DexNational}},
    {gDebugText_FieldMenuCreateMon, {.u8_void = DebugAction_CreateMon}},
    {gDebugText_FieldMenuGraphics, {.u8_void = DebugAction_Graphics}},
    {gDebugText_FieldMenuFieldBattle, {.u8_void = DebugAction_FieldBattle}},
    {gDebugText_FieldMenuBadges, {.u8_void = DebugAction_Badges}},
    {gDebugText_FieldMenuDexMode, {.u8_void = DebugAction_DexMode}},
    {gDebugText_FieldMenuEnigmaBerry, {.u8_void = DebugAction_EnigmaBerry}},
    {gDebugText_FieldMenuFieldMoves, {.u8_void = DebugAction_FieldMoves}},
    {gDebugText_FieldMenuCards, {.u8_void = OpenCardToolsMenu}},
    {gDebugText_FieldMenuBgm, {.u8_void = DebugAction_Bgm}},
    {gDebugText_FieldMenuSizeComparison, {.u8_void = DebugAction_SizeComparison}},
    {gDebugText_FieldMenuSafari, {.u8_void = DebugAction_Safari}},
    {gDebugText_FieldMenuRematch, {.u8_void = DebugAction_Rematch}},
    {gDebugText_FieldMenuMirageRnd, {.u8_void = DebugAction_MirageRnd}},
    {gDebugText_FieldMenuHallOfFame, {.u8_void = DebugAction_HallOfFame}},
    {gDebugText_FieldMenuMysteryEvent, {.u8_void = DebugAction_MysteryEvent}},
    {gDebugText_FieldMenuGameStats, {.u8_void = DebugAction_GameStats}},
    {gDebugText_FieldMenuWeatherEvent, {.u8_void = DebugAction_WeatherEvent}},
    {gDebugText_FieldMenuMetatile, {.u8_void = DebugAction_Metatile}},
    {gDebugText_FieldMenuPokeblocks, {.u8_void = DebugAction_Pokeblocks}},
    {gDebugText_FieldMenuEvs, {.u8_void = DebugAction_InspectPartySecret}},
    {gDebugText_FieldMenuDexHoenn, {.u8_void = DebugAction_DexHoenn}},
    {gDebugText_FieldMenuTrainerGraphics, {.u8_void = DebugAction_TrainerGraphics}},
    {gDebugText_FieldMenuBerryTree, {.u8_void = DebugAction_BerryTree}},
    {gDebugText_FieldMenuTowerStage, {.u8_void = DebugAction_TowerStage}},
    {gDebugText_FieldMenuCredits, {.u8_void = DebugAction_Credits}},
    {gDebugText_FieldMenuRngTest, {.u8_void = DebugAction_RngTest}},
    {gDebugText_FieldMenuBackup, {.u8_void = DebugAction_Backup}},
    {gDebugText_FieldMenuLilycove, {.u8_void = DebugAction_Lilycove}},
    {gDebugText_FieldMenuBadEgg, {.u8_void = DebugAction_BadEgg}},
    {gDebugText_FieldMenuChangeId, {.u8_void = DebugAction_ChangeTrainerId}},
    {gDebugText_FieldMenuChangeName, {.u8_void = DebugAction_ChangeName}},
    {gDebugText_FieldMenuBoxPassword, {.u8_void = DebugAction_BoxPassword}},
    {gDebugText_FieldMenuLocalization, {.u8_void = DebugAction_Localization}},
};

static u8 sFieldMenuCursor;
static u8 sLastPage;
static const u8 *sFieldMenuItems;

static const u8 sDebugMenuPages[][8] =
{
    { 1,  2,  3,  4,  5,  6,  7, 0},
    {11, 12, 13, 14, 31, 18, 19, 0},
    { 8,  9, 10, 30, 16, 36, 15, 0},
    {21, 22, 23, 24, 25, 26, 27, 0},
    {28, 29, 20, 32, 33, 34, 35, 0},
    {37, 38, 39, 40, 41, 42, 43, 0},
    {44, 45, 46, 47, 48, 49, 50, 0},
    {17, 51, 52, 53, 54, 55, 56, 0},
};

const struct MenuAction gBootMenuActions[] =
{
    {gDebugText_BootTest, {.u8_void = Boot_Test}},
    {gDebugText_BootTest2, {.u8_void = Boot_Test2}},
    {gDebugText_BootEffect, {.u8_void = Boot_Effect}},
    {gDebugText_BattleTest, {.u8_void = Boot_Battle}},
    {gDebugText_Blender, {.u8_void = NULL}},
    {gDebugText_CableTest, {.u8_void = Boot_Link}},
    {gDebugText_SoundTest, {.u8_void = Boot_Sound}},
    {gDebugText_StartField, {.u8_void = Boot_Field}},
    {gDebugText_BootContinue, {.u8_void = Boot_Continue}},
    {gDebugText_EraseSave, {.u8_void = Boot_Erase}},
    {gDebugText_MysteryEvent, {.u8_void = Boot_Receive}},
    {gDebugText_BootTrade, {.u8_void = Boot_Trade}},
    {gDebugText_SendEvent, {.u8_void = Boot_Send}},
    {gDebugText_BootTime, {.u8_void = Boot_Clock}},
    {gDebugText_BootRtcReset, {.u8_void = Boot_ResetRtc}},
    {gDebugText_ConvertSave, {.u8_void = Boot_Convert}},
    {gDebugText_MonFront, {.u8_void = Boot_FrontAnim}},
    {gDebugText_MonBack, {.u8_void = Boot_BackAnim}},
    {gDebugText_RawClock, {.u8_void = Boot_EditRtc}},
};

#define START_MENU_MAX 9

static const u8 sBootMenuPages[][START_MENU_MAX + 1] =
{
    {7, 3, 6, 4, 16, 17, 0xff},
    {5, 9, 10, 12, 15, 18, 0xff},
};

static const int START_MENU_LIST_MAX = ARRAY_COUNT(sBootMenuPages);

static u8 sFieldMenuWindow;
static u8 sMapPositionWindow;
static u8 sHeapWindow;
static u8 sFieldSubWindow;

static const u8 sDebugBlankField[] = _("        ");

static const struct BgTemplate sBootMenuBgs[] = {
    {.bg = 0, .charBaseIndex = 1, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0},
    {.bg = 1, .charBaseIndex = 3, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0},
};

static const struct WindowTemplate sBootMenuWindows[] = {
    {1, DBG_WIN_VER_X, DBG_WIN_VER_Y, DBG_WIN_VER_SX, DBG_WIN_VER_SY, DBG_FONT_PAL, DBG_WIN_VER_CHR},
    {1, DBG_WIN_DATE_X, DBG_WIN_DATE_Y, DBG_WIN_DATE_SX, DBG_WIN_DATE_SY, DBG_FONT_PAL, DBG_WIN_DATE_CHR},
    {1, DBG_WIN_CONT_DATE_X, DBG_WIN_CONT_DATE_Y, DBG_WIN_CONT_DATE_SX, DBG_WIN_CONT_DATE_SY,
        DBG_FONT_PAL, DBG_WIN_CONT_DATE_CHR},
    DUMMY_WIN_TEMPLATE,
};

enum
{
    WIN_BOOT_VERSION,
    WIN_BOOT_BUILD_DATE,
    WIN_BOOT_CONTINUE_DATE,
};

static void Task_BootList(u8 taskId);
static void Task_DrawBootMenu(u8 taskId);
static void NameMenuTaskInit(void);

enum
{
    STMENU_X = 16,
    STMENU_Y = 0,
    STMENU_X2 = 29,
    STMENU_Y2 = STMENU_Y + 1 + START_MENU_MAX * 2,

    STMENU_MSGX = STMENU_X + 2,
    STMENU_MSGY = STMENU_Y + 1,

    STMENU_CSRX = STMENU_X + 1,
    STMENU_CSRY = STMENU_Y + 1,
};

static void ShowBootPage(u8 page)
{
    int i, max;
    u8 index;
    sFieldMenuItems = sBootMenuPages[page];
    for (i = 0; sFieldMenuItems[i] != 0xff; i++);
    max = i;
    index = DebugMenu_CreateWindow(17, 1, 12, max * 2);
    DrawStdWindowFrame(index, FALSE);
    PrintMenuActionTextsInUpperLeftCorner(index, max, gBootMenuActions, sFieldMenuItems);
    CopyWindowToVram(index, COPYWIN_FULL);
    InitMenuNormal(index, FONT_NORMAL, 0, 1, 16, max, 0);
}

static void FinishBootMenu(void)
{
    u8 no;

    no = FindTaskIdByFunc(Task_BootList);
    if (no == TASK_NONE)
        return;
    DestroyTask(no);
}

void DebugStartBootMenu(void)
{
    sFieldMenuWindow = WINDOW_NONE;
    sMapPositionWindow = WINDOW_NONE;
    sHeapWindow = WINDOW_NONE;
    sFieldSubWindow = WINDOW_NONE;

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBootMenuBgs, 2);
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    ChangeBgX(1, 0, BG_COORD_SET);
    ChangeBgY(1, 0, BG_COORD_SET);
    InitWindows(sBootMenuWindows);
    DeactivateAllTextPrinters();
    LoadPalette(gStandardMenuPalette, BG_PLTT_ID(15), PLTT_SIZE_4BPP);

    CreateTask(Task_DrawBootMenu, 1);
}

static void Task_BootList(u8 no)
{
    s16 *twk;
    s8 res;
    u8 (*func)(void);

    twk = gTasks[no].data;
    res = Menu_ProcessInput();

    switch (res)
    {
    case MENU_NOTHING_CHOSEN:
        if (JOY_NEW(DPAD_LEFT))
        {
            if (twk[0] == 0)
                twk[0] = START_MENU_LIST_MAX - 1;
            else
                twk[0]--;
            DebugMenu_DestroyWindow();
            ShowBootPage(twk[0]);
            PlaySE(SE_SELECT);
        }
        else if (JOY_NEW(DPAD_RIGHT))
        {
            if (twk[0] == START_MENU_LIST_MAX - 1)
                twk[0] = 0;
            else
                twk[0]++;
            DebugMenu_DestroyWindow();
            ShowBootPage(twk[0]);
            PlaySE(SE_SELECT);
        }
        break;

    case MENU_B_PRESSED:
        DoSoftReset();
        break;

    default:
        func = gBootMenuActions[sFieldMenuItems[res]].func.u8_void;
        if (func != NULL)
        {
            if (sFieldMenuItems[res] != 7)
            {
                DebugMenu_DestroyWindow();
                FreeAllWindowBuffers();
            }
            func();
        }
    }
}

static void Task_DrawBootMenu(u8 id)
{
    switch (gTasks[id].data[0])
    {
    case 0:
        LoadUserWindowBorderGfx(sFieldMenuWindow, STD_WINDOW_BASE_TILE_NUM, BG_PLTT_ID(14));
        PrintBootBuildDate();
        PrintBootContinueDate();
        StringExpandPlaceholders(gStringVar4, gDebugText_BootVersion);
        AddTextPrinterParameterized(WIN_BOOT_VERSION, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, NULL);
        AddTextPrinterParameterized(WIN_BOOT_VERSION, FONT_NORMAL, gDebugText_BootRtcVersion, 0, 1 + 16, TEXT_SKIP_DRAW, NULL);
        PutWindowTilemap(WIN_BOOT_VERSION);
        CopyWindowToVram(WIN_BOOT_VERSION, COPYWIN_FULL);

        ShowBootPage(0);

        gTasks[id].data[0]++;
        break;

    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            ShowBg(0);
            ShowBg(1);
            BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
            gTasks[id].data[0]++;
        }
        break;

    case 2:
        if (!UpdatePaletteFade())
        {
            gTasks[id].data[0] = 0;
            gTasks[id].func = Task_BootList;
        }
        break;
    }
}

static u8 Boot_Battle(void)
{
    SetMainCallback2(DebugFightInit);
    return 0;
}

static u8 Boot_FrontAnim(void)
{
    DebugAnimTest_InitFront(0);
    return 0;
}

static u8 Boot_BackAnim(void)
{
    DebugAnimTest_InitBack(0);
    return 0;
}

static u8 Boot_Field(void)
{
    FinishBootMenu();
    NameMenuTaskInit();
    return 0;
}

static u8 Boot_Continue(void)
{
    if (gSaveFileStatus == SAVE_STATUS_ERROR)
    {
        PlaySE(SE_BOO);
    }
    else
    {
        FinishBootMenu();
        SetMainCallback2(CB2_ContinueSavedGame);
    }
    return 0;
}

static u8 Boot_Test(void)
{
    return 0;
}

static u8 Boot_Test2(void)
{
    return 0;
}

static u8 Boot_Effect(void)
{
    return 0;
}

static u8 Boot_Receive(void)
{
    SetMainCallback2(CB2_InitMysteryEventMenu);
    return 0;
}

static u8 Boot_Send(void)
{
    SetMainCallback2(CB2_InitDebugEventSender);
    return 0;
}

static u8 Boot_Trade(void)
{
    SetMainCallback2(CB2_InitInGameTrade);
    return 0;
}

static u8 Boot_Link(void)
{
    SetMainCallback2(LinkTestScreen);
    return 0;
}

static u8 Boot_Sound(void)
{
    SetMainCallback2(SndTestInit);
    return 0;
}

static u8 Boot_Erase(void)
{
    ClearSaveData();
    return 0;
}

static u8 Boot_Clock(void)
{
    FinishBootMenu();
    DebugStartResetRtcScreen();
    return 0;
}

static u8 Boot_EditRtc(void)
{
    FinishBootMenu();
    SetMainCallback2(CB2_InitDebugRtc);
    return 0;
}

void Task_ConfirmRtcReset(u8 no)
{
    s16 *twk = gTasks[no].data;

    switch (twk[0])
    {
    case 0:
        twk[15] = DebugMenu_CreateWindow(3, 15, 24, 4);
        DrawStdWindowFrame(twk[15], FALSE);
        AddTextPrinterParameterized(twk[15], FONT_NORMAL, gDebugText_ConfirmRtcReset, 0, 2, TEXT_SKIP_DRAW, NULL);
        CopyWindowToVram(twk[15], COPYWIN_FULL);
        twk[0]++;
        break;
    case 1:
        if (JOY_NEW(A_BUTTON))
        {
            FillWindowPixelBuffer(twk[15], PIXEL_FILL(1));
            AddTextPrinterParameterized(twk[15], FONT_NORMAL, gDebugText_ConfirmRtcReset, 0, 2, 0, NULL);
            PlaySE(SE_DING_DONG);
            RtcReset();
            twk[0]++;
        }
        else if (JOY_NEW(B_BUTTON))
        {
            RemoveWindow(twk[15]);
            DestroyTask(no);
            DoSoftReset();
        }
        break;
    case 2:
        if (JOY_NEW(A_BUTTON))
        {
            RemoveWindow(twk[15]);
            DestroyTask(no);
            DoSoftReset();
        }
    }
}

static u8 Boot_ResetRtc(void)
{
    FinishBootMenu();
    CreateTask(Task_ConfirmRtcReset, 10);
    return 0;
}

static void Task_ConfirmSaveConversion(u8 no)
{
    s16 *twk = gTasks[no].data;

    switch (twk[0])
    {
    case 0:
        twk[15] = DebugMenu_CreateWindow(3, 15, 24, 4);
        DrawStdWindowFrame(twk[15], FALSE);
        AddTextPrinterParameterized(twk[15], FONT_NORMAL, gDebugText_ConvertPrompt, 0, 2, TEXT_SKIP_DRAW, NULL);
        CopyWindowToVram(twk[15], COPYWIN_FULL);
        twk[0]++;
        break;
    case 1:
        if (JOY_NEW(A_BUTTON))
        {
            FillWindowPixelBuffer(twk[15], PIXEL_FILL(1));
            FillWindowPixelBuffer(twk[15], PIXEL_FILL(1));
            AddTextPrinterParameterized(twk[15], FONT_NORMAL, gDebugText_ConvertDone, 0, 2, 0, NULL);
            PlaySE(SE_DING_DONG);
            twk[0]++;
        }
        else if (JOY_NEW(B_BUTTON))
        {
            RemoveWindow(twk[15]);
            DestroyTask(no);
            DoSoftReset();
        }
        break;
    case 2:
        if (JOY_NEW(A_BUTTON))
        {
            RemoveWindow(twk[15]);
            DestroyTask(no);
            DoSoftReset();
        }
    }
}

static u8 Boot_Convert(void)
{
    FinishBootMenu();
    CreateTask(Task_ConfirmSaveConversion, 10);
    return 0;
}

#define NAME_COLOR_PREFIX_LENGTH (6)

static void BootNameCursorMoved(s32 param, bool8 mode, struct ListMenu *list);

enum
{
    JAPANESE_NAME = 0x00,
    FOREIGN_NAME = 0x80,
};

static const struct ListMenuItem sFieldStarts[] =
{
    {gDebugText_MaleName1, (u32)((0 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_FemaleName1, (u32)((1 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_MaleName2, (u32)((2 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_FemaleName2, (u32)((3 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_MaleName3, (u32)((4 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_FemaleName3, (u32)((5 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_ForeignMaleName, (u32)((6 << 24) | FOREIGN_NAME | MALE)},
    {gDebugText_ForeignFemaleName, (u32)((7 << 24) | FOREIGN_NAME | FEMALE)},
    {gDebugText_MaleName4, (u32)((8 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_FemaleName4, (u32)((9 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_MaleName5, (u32)((10 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_FemaleName5, (u32)((11 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_MaleName6, (u32)((12 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_FemaleName6, (u32)((13 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_MaleName7, (u32)((14 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_FemaleName7, (u32)((15 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_MaleName8, (u32)((16 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName9, (u32)((17 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName10, (u32)((18 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName11, (u32)((19 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName12, (u32)((20 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName13, (u32)((21 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName14, (u32)((22 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName15, (u32)((23 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName16, (u32)((24 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_MaleName17, (u32)((25 << 24) | JAPANESE_NAME | MALE)},
    {gDebugText_FemaleName8, (u32)((26 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_FemaleName9, (u32)((27 << 24) | JAPANESE_NAME | FEMALE)},
    {gDebugText_MaleName18, (u32)((28 << 24) | JAPANESE_NAME | MALE)},
};

#define NAMEMENU_BMPLIST_MAX (ARRAY_COUNT(sFieldStarts))

static const struct ListMenuTemplate sBootNamesList = {
    sFieldStarts, BootNameCursorMoved, NULL, NAMEMENU_BMPLIST_MAX, 9, 0, 0, 8, 0, 2,
    TEXT_COLOR_DARK_GRAY, TEXT_COLOR_WHITE, TEXT_COLOR_LIGHT_GRAY, 0, 0, LIST_MULTIPLE_SCROLL_DPAD, FONT_NORMAL, 0,
};

#define START_MENU_SX (STMENU_X2 - STMENU_X - 1)
#define START_MENU_SY (STMENU_Y2 - STMENU_Y - 1)
#define NAME_MENU_CGX (1 + START_MENU_SX * START_MENU_SY)

static const struct WindowTemplate sBootNamesWindow = {
    0, 1, 1, 9, 18, 15, NAME_MENU_CGX
};

static void DrawBootNames(u8 id)
{
    s16 *wk = gTasks[id].data;

    sFieldSubWindow = (u8)AddWindow(&sBootNamesWindow);
    DrawStdWindowFrame(sFieldSubWindow, FALSE);

    gMultiuseListMenuTemplate = sBootNamesList;
    gMultiuseListMenuTemplate.windowId = sFieldSubWindow;

    wk[0] = ListMenuInit(&gMultiuseListMenuTemplate, 0, 0);

    PutWindowTilemap(sFieldSubWindow);
    CopyWindowToVram(sFieldSubWindow, COPYWIN_MAP);
}

static void Task_BootName(u8 id)
{
    s16 *wk = gTasks[id].data;
    const u8 *name;
    u32 ret;

    ret = ListMenu_ProcessInput(wk[0]);

    switch (ret)
    {
    case LIST_NOTHING_CHOSEN:
        break;
    case LIST_CANCEL:
        PlaySE(SE_SELECT);
        DebugMenu_DestroyWindow();
        ShowBootPage(0);
        CreateTask(Task_BootList, 1);
        DestroyListMenuTask(wk[0], NULL, NULL);
        DestroyTask(id);
        break;
    default:
        PlaySE(SE_SELECT);
        gSaveBlock2Ptr->playerGender = (u8)(ret & 1);
        name = sFieldStarts[(ret >> 24) & 0xff].name;
        StringCopy(gSaveBlock2Ptr->playerName, &name[NAME_COLOR_PREFIX_LENGTH]);
        if ((ret & FOREIGN_NAME) == 0)
        {
            DebugInitGame(DEBUG_START_NORMAL);
        }
        else
        {
            DebugInitGame(DEBUG_START_FOREIGNER);
        }
        DestroyListMenuTask(wk[0], NULL, NULL);
        FreeAllWindowBuffers();
        DestroyTask(id);
        SetMainCallback2(CB2_DebugNewGame);
    }
}

static void NameMenuTaskInit(void)
{
    u8 id;

    id = CreateTask(Task_BootName, 10);
    DrawBootNames(id);
}

static void BootNameCursorMoved(s32 param, bool8 mode, struct ListMenu *list)
{
    if (mode != 1)
    {
        PlaySE(SE_SELECT);
    }
}

enum
{
    DMENU_MSG_MAX = ARRAY_COUNT(sDebugMenuPages[0]),

    DMENU_WIDE = ARRAY_COUNT(sDebugMenuPages) - 1,

    DMENU_WINX1 = 1,
    DMENU_WINY1 = 1,
    DMENU_WINX2 = 15,
};

enum
{
    DEBUG_SUB_SX = 11,
    DEBUG_SUB_SY = 2,
    DEBUG_MAPPOS_WIN_SX = 11,
    DEBUG_ALLOC_WIN_SX = 11
};

static void MakeDebugCom(void)
{
    sFieldMenuItems = sDebugMenuPages[sLastPage];
}

static void Task_DebugMenu(u8 no)
{
    if (gMenuCallback() == 1)
        DestroyTask(no);
}

void DebugMenu_Open(void)
{
    gMenuCallback = DebugMenuInit;
    LockPlayerFieldControls();
    CreateTask(Task_DebugMenu, 80);
}

static u8 DebugMenuInit(void)
{
    sMapPositionWindow = WINDOW_NONE;
    sFieldSubWindow = WINDOW_NONE;
    sHeapWindow = WINDOW_NONE;
    MakeDebugCom();
    DebugMenu_CreateWindow(DMENU_WINX1, DMENU_WINY1, DMENU_WINX2, DMENU_MSG_MAX * 2);
    DebugMenu_LoadTextGfx();

    DrawStdWindowFrame(DebugMenu_GetWindowId(), FALSE);
    DebugMenu_DrawList();

    DrawDebugMapId();
    DrawDebugMapPosition();
    DrawDebugHeapUsage();

    gMenuCallback = DebugMenuKeyMain;
    return 0;
}

static u8 CmdExeMain(void)
{
    u8 (*func)(void);
    func = gDebugMenuItems[sFieldMenuItems[sFieldMenuCursor]].func.u8_void;
    return func();
}

static u8 DebugMenuKeyMain(void)
{
    if (JOY_NEW(DPAD_UP))
    {
        PlaySE(SE_SELECT);
        sFieldMenuCursor = Menu_MoveCursor(-1);
    }
    if (JOY_NEW(DPAD_DOWN))
    {
        PlaySE(SE_SELECT);
        sFieldMenuCursor = Menu_MoveCursor(1);
    }

    if (JOY_NEW(DPAD_LEFT))
    {
        PlaySE(SE_SELECT);
        if (sLastPage == 0) sLastPage = DMENU_WIDE;
        else                sLastPage--;
        MakeDebugCom();
        DebugMenu_DrawList();
    }
    if (JOY_NEW(DPAD_RIGHT))
    {
        PlaySE(SE_SELECT);
        if (sLastPage == DMENU_WIDE) sLastPage = 0;
        else                         sLastPage++;
        MakeDebugCom();
        DebugMenu_DrawList();
    }

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        DebugMenu_DestroyWindow();
        gMenuCallback = CmdExeMain;
        return 0;
    }

    if (JOY_NEW(B_BUTTON) || JOY_NEW(START_BUTTON))
    {
        DebugMenu_Exit();
        return (1);
    }

    return (0);
}

static void DebugMenu_DrawList(void)
{
    u8 index;
    index = DebugMenu_GetWindowId();
    FillWindowPixelBuffer(index, PIXEL_FILL(1));
    PrintMenuActionTexts(index, FONT_NARROW, 8, 1, 0, 16,
        DMENU_MSG_MAX, gDebugMenuItems, sFieldMenuItems);
    CopyWindowToVram(index, COPYWIN_FULL);
    sFieldMenuCursor = InitMenuInUpperLeftCornerNormal(index, DMENU_MSG_MAX, sFieldMenuCursor);
}

static const struct WindowTemplate sMapIdWindow = {
    0, 18, 9, DEBUG_SUB_SX, DEBUG_SUB_SY, 15, FST_SUB_WIN_CHR
};

static void DrawDebugMapId(void)
{
    u8 *p;

    p = gStringVar4;
    p = StringCopy(p, gDebugText_MapId);
    *p++ = CHAR_SPACER;
    p = ConvertIntToDecimalStringN(p, gSaveBlock1Ptr->location.mapGroup, STR_CONV_MODE_LEFT_ALIGN, 3);
    *p++ = CHAR_COMMA;
    *p++ = CHAR_SPACE;
    p = ConvertIntToDecimalStringN(p, gSaveBlock1Ptr->location.mapNum, STR_CONV_MODE_LEFT_ALIGN, 3);

    sFieldSubWindow = (u8)AddWindow(&sMapIdWindow);
    DrawStdWindowFrame(sFieldSubWindow, FALSE);
    AddTextPrinterParameterized(
        sFieldSubWindow, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(sFieldSubWindow, COPYWIN_FULL);
}

#define MAP_POS_CHR (FST_SUB_WIN_CHR + DEBUG_SUB_SX * DEBUG_SUB_SY)
static const struct WindowTemplate sMapPositionTemplate = {
    0, 18, 13, DEBUG_MAPPOS_WIN_SX, DEBUG_SUB_SY, 15, MAP_POS_CHR
};

static void DrawDebugMapPosition(void)
{
    s16 px, py;
    u8 height;

    PlayerGetDestCoords(&px, &py);
    height = MapGridGetElevationAt(px, py);

    px -= MAP_OFFSET;
    py -= MAP_OFFSET;

    ConvertIntToDecimalStringN(gStringVar1, px, STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar2, py, STR_CONV_MODE_LEFT_ALIGN, 3);
    if (height < 10)
    {
        ConvertIntToDecimalStringN(gStringVar3, height, STR_CONV_MODE_LEFT_ALIGN, 1);
    }
    else
    {
        gStringVar3[0] = CHAR_A + height - 10;
        gStringVar3[1] = EOS;
    }
    StringExpandPlaceholders(gStringVar4, gDebugText_MapPosition);

    sMapPositionWindow = (u8)AddWindow(&sMapPositionTemplate);
    DrawStdWindowFrame(sMapPositionWindow, FALSE);
    AddTextPrinterParameterized(
        sMapPositionWindow, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(sMapPositionWindow, COPYWIN_FULL);
}

#define ALLOC_WIN_CHR (MAP_POS_CHR + DEBUG_MAPPOS_WIN_SX * DEBUG_SUB_SY)
static const struct WindowTemplate sHeapWindowTemplate = {
    0, 18, 17, DEBUG_ALLOC_WIN_SX, DEBUG_SUB_SY, 15, ALLOC_WIN_CHR
};

static void DrawDebugHeapUsage(void)
{
    u8 *p;

    p = gStringVar4;
    p = StringCopy(p, gDebugText_Memory);
    p = ConvertIntToDecimalStringN(p, GetAllocCounter(), STR_CONV_MODE_RIGHT_ALIGN, 2);
    *p++ = CHAR_SPACE;
    p = ConvertIntToHexStringN(p, GetRestAllocSize(), STR_CONV_MODE_LEADING_ZEROS, 6);

    sHeapWindow = (u8)AddWindow(&sHeapWindowTemplate);
    DrawStdWindowFrame(sHeapWindow, FALSE);
    AddTextPrinterParameterized(
        sHeapWindow, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(sHeapWindow, COPYWIN_FULL);
}

static u8 DebugAction_Close(void)
{
    HideStartMenu();
    return 1;
};

static u8 DebugAction_FrontierTest(void)
{
    HideStartMenu();
    InitDebugFrontierMenu();
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_Unused1(void)
{
    HideStartMenu();
    return 1;
}

static u8 DebugAction_Unused2(void)
{
    HideStartMenu();
    return 1;
}

static u8 OpenContestTestMenu(void)
{
    return DebugAction_ContestTest();
}

static u8 DebugAction_TvTest(void)
{
    HideStartMenu();
    InitDebugTvMenu();
    LockPlayerFieldControls();
    return 1;
}

static u8 OpenFontTest(void)
{
    HideStartMenu();
    DebugFontTest_Init();
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_Credits(void)
{
    HideStartMenu();
    SetMainCallback2(CB2_StartCreditsSequence);
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_HallOfFame(void)
{
    HideStartMenu();
    GameClear();
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_SizeComparison(void)
{
    HideStartMenu();
    return 1;
}

static u8 DebugAction_DexMode(void)
{
    if (IsNationalPokedexEnabled())
    {
        DisableNationalPokedex();
    }
    else
    {
        EnableNationalPokedex();
    }
    HideStartMenu();
    return 1;
}

static u8 DebugAction_SetEnigmaBerry(void);
static const struct MenuAction sEnigmaBerryMenuActions[] =
{
    {gDebugText_EnigmaBerryHp, {.u8_void = DebugAction_SetEnigmaBerry}},
    {gDebugText_EnigmaBerryPar, {.u8_void = DebugAction_SetEnigmaBerry}},
    {gDebugText_EnigmaBerrySlp, {.u8_void = DebugAction_SetEnigmaBerry}},
    {gDebugText_EnigmaBerryPsn, {.u8_void = DebugAction_SetEnigmaBerry}},
    {gDebugText_EnigmaBerryGood, {.u8_void = DebugAction_SetEnigmaBerry}},
};

static u8 DebugAction_SetEnigmaBerry(void)
{
    u8 pos;
    pos = Menu_GetCursorPos();
    switch (pos)
    {
    case 0:
        SetDebugEnigmaBerry(gDebugText_EnigmaBerryHp, HOLD_EFFECT_RESTORE_HP, 4);
        SetDebugEnigmaBerryFlavor(255, 255, 255, 0, 255, 255);
        break;
    case 1:
        SetDebugEnigmaBerry(gDebugText_EnigmaBerryPar, HOLD_EFFECT_CURE_PAR, 0);
        SetDebugEnigmaBerryFlavor(255, 255, 0, 255, 255, 255);
        break;
    case 2:
        SetDebugEnigmaBerry(gDebugText_EnigmaBerrySlp, HOLD_EFFECT_CURE_SLP, 0);
        SetDebugEnigmaBerryFlavor(255, 0, 255, 255, 255, 255);
        break;
    case 3:
        SetDebugEnigmaBerry(gDebugText_EnigmaBerryPsn, HOLD_EFFECT_CURE_PSN, 0);
        SetDebugEnigmaBerryFlavor(0, 255, 255, 255, 255, 255);
        break;
    case 4:
        SetDebugEnigmaBerry(gDebugText_EnigmaBerryGood, HOLD_EFFECT_CURE_PSN, 0);
        SetDebugEnigmaBerryFlavor(255, 255, 255, 255, 255, 255);
        break;
    };
    DebugMenu_Exit();
    return 1;
}

static u8 InputEnigmaBerryMenu(void)
{
    return InputDebugSubmenu(sEnigmaBerryMenuActions);
}

static u8 DebugAction_EnigmaBerry(void)
{
    DebugMenu_DestroyWindow();
    DrawDebugSubmenu(sEnigmaBerryMenuActions,
        GetMaxWidthInMenuTable(sEnigmaBerryMenuActions, ARRAY_COUNT(sEnigmaBerryMenuActions)),
        ARRAY_COUNT(sEnigmaBerryMenuActions));
    gMenuCallback = InputEnigmaBerryMenu;
    return 0;
}

static u8 DebugAction_Bgm(void)
{
    gDisableMusic = !(gDisableMusic);
    HideStartMenu();
    return 1;
}

static u8 DebugAction_FieldBattle(void)
{
    HideStartMenu();
    return 1;
}

static u8 DebugAction_DexNational(void)
{
    u16 i;

    for (i = 0; i < NATIONAL_DEX_COUNT; i++)
    {
        GetSetPokedexFlag(i + 1, FLAG_SET_SEEN);
        GetSetPokedexFlag(i + 1, FLAG_SET_CAUGHT);
    }
    gPokedexDebugFlag = TRUE;
    HideStartMenu();
    return 1;
}

static u8 DebugAction_DexHoenn(void)
{
    u16 i, n;

    for (i = 0; i < HOENN_DEX_COUNT; i++)
    {
        n = HoennToNationalOrder(i + 1);
        GetSetPokedexFlag(n, FLAG_SET_SEEN);
        GetSetPokedexFlag(n, FLAG_SET_CAUGHT);
    }
    gPokedexDebugFlag = TRUE;
    HideStartMenu();
    return 1;
}

static u8 DebugAction_CreateMon(void)
{
    DebugMenu_Exit();
    DebugMonMaker_Init();
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_Graphics(void)
{
    HideStartMenu();
    DebugMonGraphics_Init();
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_TrainerGraphics(void)
{
    HideStartMenu();
    DebugTrainerGraphics_Init();
    LockPlayerFieldControls();
    return 1;
}

static u8 OpenDaycareTestMenu(void)
{
    return DebugAction_DaycareTest();
}

static u8 DebugAction_EventTest(void)
{
    HideStartMenu();
    InitDebugEventMenu();
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_Unused3(void)
{
    HideStartMenu();
    return 1;
}

static u8 OpenCardToolsMenu(void)
{
    DebugMenu_Exit();
    DebugMenu_OpenCardTools();
    FreezeObjectEvents();
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_Warp(void)
{
    SetWarpDestinationToLastHealLocation();
    DoWarp();
    LockPlayerFieldControls();
    HideStartMenu();
    return 1;
}

static u8 OpenPartyEditor(void)
{
    DebugWorld_InitPartyEditor();
    return 0;
}

static u8 sDebugBgVisibility;

static void PrintDebugBgVisibility(u8 no)
{
    AddTextPrinterParameterized(DebugMenu_GetWindowId(), FONT_NORMAL, sDebugFlagLabels[(sDebugBgVisibility >> no) & 1],
                                5 * 8, 1 + 8 * (no << 1), 0, NULL);
}

static void DrawDebugBgMenu(void)
{
    u8 index;

    index = DebugMenu_CreateWindow(20, 1, 9, 8);
    FillWindowPixelBuffer(index, PIXEL_FILL(1));
    AddTextPrinterParameterized(index, FONT_NORMAL, gDebugText_BgLayers,
                                8, 1, 0, NULL);
    sDebugBgVisibility = (REG_DISPCNT >> 8) & 0xf;

    PrintDebugBgVisibility(0);
    PrintDebugBgVisibility(1);
    PrintDebugBgVisibility(2);
    PrintDebugBgVisibility(3);
    CopyWindowToVram(index, COPYWIN_FULL);
}

static u8 InputDebugBgMenu(void)
{
    static u8 no;

    if (JOY_NEW(DPAD_UP))
    {
        PlaySE(SE_SELECT);
        Menu_MoveCursor(-1);
        if (no != 0) no--;
        else         no = 3;
    }
    if (JOY_NEW(DPAD_DOWN))
    {
        PlaySE(SE_SELECT);
        Menu_MoveCursor(1);
        if (no != 3) no++;
        else         no = 0;
    }
    if (JOY_NEW(DPAD_LEFT) || JOY_NEW(DPAD_RIGHT))
    {
        PlaySE(SE_SELECT);
        sDebugBgVisibility ^= (1 << Menu_GetCursorPos());
        PrintDebugBgVisibility(Menu_GetCursorPos());
    }

    if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
    {
        REG_DISPCNT = (REG_DISPCNT & 0xf0ff) + (sDebugBgVisibility << 8);
        DebugMenu_Exit();
        return 1;
    }

    return 0;
}

static u8 DebugAction_Bg(void)
{
    DebugMenu_DestroyWindow();
    DrawDebugBgMenu();
    InitMenuNormal(DebugMenu_GetWindowId(), FONT_NORMAL, 0, 1, 16, 4, 0);
    gMenuCallback = InputDebugBgMenu;
    return 0;
}

static void DrawOnOff(u8 flg)
{
    u8 index;
    index = DebugMenu_GetWindowId();
    DrawStdWindowFrame(index, FALSE);
    AddTextPrinterParameterized(index, FONT_NORMAL, sDebugFlagLabels[flg],
                                0, 1, 0, NULL);
    CopyWindowToVram(index, COPYWIN_FULL);
}

static u8 InputEncounterToggle(void)
{
    if (JOY_NEW(DPAD_LEFT) || JOY_NEW(DPAD_RIGHT))
    {
        PlaySE(SE_SELECT);
        gWildEncountersDisabled ^= TRUE;
        DrawOnOff(gWildEncountersDisabled);
    }

    if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
    {
        DebugMenu_Exit();
        return 1;
    }

    return 0;
}

static u8 DebugAction_Encounter(void)
{
    DebugMenu_DestroyWindow();
    DebugMenu_CreateWindow(26, 1, 3, 2);
    DrawOnOff(gWildEncountersDisabled);
    gMenuCallback = InputEncounterToggle;
    return 0;
}

static u8 OpenDebugFieldMoves(void);

static u8 DebugAction_FieldMoves(void)
{
    gMenuCallback = OpenDebugFieldMoves;
    return 0;
}

static u8 SetAllRematchFlags(void)
{
    int i;
    for (i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->trainerRematches); i++)
    {
        gSaveBlock1Ptr->trainerRematches[i] = 1;
    }
    DebugMenu_Exit();
    return 1;
}

static u8 ClearAllRematchFlags(void)
{
    int i;
    for (i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->trainerRematches); i++)
    {
        gSaveBlock1Ptr->trainerRematches[i] = 0;
    }
    DebugMenu_Exit();
    return 1;
}

static u8 CheckRematchesHere(void)
{
    u8 index;

    DebugMenu_DestroyWindow();
    if (IsRematchTrainerIn(gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum))
    {
        StringCopy(gStringVar1, gDebugText_Exist);
    }
    else
    {
        StringCopy(gStringVar1, gDebugText_NotExist);
    }
    if (DoesSomeoneWantRematchIn(gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum))
    {
        StringCopy(gStringVar2, gDebugText_Exist);
    }
    else
    {
        StringCopy(gStringVar2, gDebugText_NotExist);
    }
    StringExpandPlaceholders(gStringVar4, gDebugText_RematchExists);
    index = DebugMenu_CreateWindow(1, 15, 28, 4);
    DrawStdWindowFrame(index, FALSE);
    AddTextPrinterParameterized(index, FONT_NORMAL, gStringVar4,
                                0, 1, 0, NULL);
    CopyWindowToVram(index, COPYWIN_FULL);
    gMenuCallback = WaitForDebugKeyEnd;
    return 0;
}

static u8 SetRematchSteps(void)
{
    gSaveBlock1Ptr->trainerRematchStepCounter = MAX_REMATCH_STEP_COUNT;
    DebugMenu_Exit();
    return 1;
}

static u8 ClearRematchSteps(void)
{
    gSaveBlock1Ptr->trainerRematchStepCounter = 0;
    DebugMenu_Exit();
    return 1;
}

static EWRAM_DATA u8 sTelephoneWindow = 0;
static EWRAM_DATA u8 sTelephoneCursor = 0;

static void DrawDebugTelephone(void)
{
    enum { TYPE_X, GROUP_X = 52, NUM_X = 80 };
    static const u8 cursorX[] = { TYPE_X, GROUP_X, NUM_X };
    static const u8 sText_Normal[] = _("NORMAL");
    static const u8 sText_Saisen[] = _("SAISEN");
    static const u8 sText_Sub[] = _("SUB");
    static const u8 *const sCallTypeNames[] = {
        sText_Normal, sText_Saisen, sText_Sub
    };
    u8 buf[16];

    FillWindowPixelBuffer(sTelephoneWindow, PIXEL_FILL(1));

    AddTextPrinterParameterized(sTelephoneWindow, FONT_NORMAL, gText_SelectorArrow3,
        cursorX[sTelephoneCursor], 1, TEXT_SKIP_DRAW, NULL);

    AddTextPrinterParameterized(sTelephoneWindow, FONT_NORMAL, sCallTypeNames[gDebugMatchCall.type],
        TYPE_X + 8, 1, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(buf, gDebugMatchCall.group + 1, STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized(sTelephoneWindow, FONT_NORMAL, buf,
        GROUP_X + 8, 1, TEXT_SKIP_DRAW, NULL);

    ConvertIntToDecimalStringN(buf, gDebugMatchCall.number + 1, STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized(sTelephoneWindow, FONT_NORMAL, buf,
        NUM_X + 8, 1, TEXT_SKIP_DRAW, NULL);

    CopyWindowToVram(sTelephoneWindow, COPYWIN_GFX);
}

static u8 InputDebugTelephone(void)
{
    s32 type, group, number;

    type = gDebugMatchCall.type;
    group = gDebugMatchCall.group;
    number = gDebugMatchCall.number;

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        gDebugMatchCall.active = JOY_NEW(A_BUTTON) ? 1 : 0;
        DebugMenu_Exit();
        return 1;
    }
    else if (JOY_NEW(DPAD_LEFT))
    {
        if (sTelephoneCursor > 0)
            sTelephoneCursor--;
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if (sTelephoneCursor < 2)
            sTelephoneCursor++;
    }
    else if (JOY_REPEAT(DPAD_UP | DPAD_DOWN))
    {
        s32 dir = JOY_REPEAT(DPAD_UP) ? -1 : 1;
        switch (sTelephoneCursor)
        {
        case 0:
            type += dir;
            break;
        case 1:
            group += dir;
            break;
        case 2:
            number += dir;
            break;
        }
    }

    if (type < 0)
        type = 0;
    else if (type >= DEBUG_CALL_TYPE_COUNT)
        type = DEBUG_CALL_TYPE_COUNT - 1;
    if (group < 0)
        group = 0;
    else
    {
        s32 max = GetDebugCallGroupCount(type);
        if (group >= max)
            group = max - 1;
    }
    if (number < 0)
        number = 0;
    else
    {
        s32 max = GetDebugCallMessageCount(type, group);
        if (number >= max)
            number = max - 1;
    }

    gDebugMatchCall.type = type;
    gDebugMatchCall.group = group;
    gDebugMatchCall.number = number;

    DrawDebugTelephone();
    return 0;
}

static u8 OpenDebugTelephone(void)
{
    DebugMenu_DestroyWindow();

    sTelephoneWindow = DebugMenu_CreateWindow(1, 1, 14, 2);
    sTelephoneCursor = 0;

    DrawStdWindowFrame(sTelephoneWindow, FALSE);
    DrawDebugTelephone();
    CopyWindowToVram(sTelephoneWindow, COPYWIN_FULL);

    gMenuCallback = InputDebugTelephone;
    return 0;
}

static const u8 sText_DebugTelephone[] = _("Telephone");

static const struct MenuAction sRematchMenu[] = {
    {gDebugText_RematchCheck, {.u8_void = CheckRematchesHere}},
    {gDebugText_RematchStepFull, {.u8_void = SetRematchSteps}},
    {gDebugText_RematchStepClear, {.u8_void = ClearRematchSteps}},
    {gDebugText_RematchFlagSet, {.u8_void = SetAllRematchFlags}},
    {gDebugText_RematchFlagClear, {.u8_void = ClearAllRematchFlags}},

    {sText_DebugTelephone, {.u8_void = OpenDebugTelephone}},
};

static u8 InputRematchMenu(void)
{
    return InputDebugSubmenu(sRematchMenu);
}

static u8 DebugAction_Rematch(void)
{
    DebugMenu_DestroyWindow();
    DrawDebugSubmenu(sRematchMenu,
        GetMaxWidthInMenuTable(sRematchMenu, ARRAY_COUNT(sRematchMenu)),
        ARRAY_COUNT(sRematchMenu));
    gMenuCallback = InputRematchMenu;
    return 0;
}

static u8 DebugAction_ResetSafariBalls(void)
{
    gNumSafariBalls = 30;
    DebugMenu_Exit();
    return 1;
}

static u8 DebugAction_OneSafariBallLeft(void)
{
    gNumSafariBalls = 1;
    DebugMenu_Exit();
    return 1;
}

static u8 DebugAction_ResetSafariSteps(void)
{
    gSafariZoneStepCounter = 500;
    DebugMenu_Exit();
    return 1;
}

static u8 DebugAction_OneSafariStepLeft(void)
{
    gSafariZoneStepCounter = 1;
    DebugMenu_Exit();
    return 1;
}

static u8 DebugAction_SafariFeeder(void)
{
    u8 index;

    DebugMenu_DestroyWindow();
    index = DebugMenu_CreateWindow(3, 15, 24, 4);
    DrawStdWindowFrame(index, FALSE);

    if (GetInFrontFeederPokeblockAndSteps())
    {
        StringExpandPlaceholders(gStringVar4, gDebugText_SafariFeederInfo);
        AddTextPrinterParameterized(index, FONT_NORMAL, gStringVar4,
                                    0, 1, 0, NULL);
    }
    else
    {
        AddTextPrinterParameterized(index, FONT_NORMAL, gDebugText_SafariFeederEmpty,
                                    0, 1, 0, NULL);
    }
    CopyWindowToVram(index, COPYWIN_FULL);
    gMenuCallback = WaitForDebugKeyEnd;
    return 0;
}

static const struct MenuAction sSafariMenuActions[] =
{
    {gDebugText_SafariPokeblockFeeder, {.u8_void = DebugAction_SafariFeeder}},
    {gDebugText_SafariResetSteps, {.u8_void = DebugAction_ResetSafariSteps}},
    {gDebugText_SafariOneStepLeft, {.u8_void = DebugAction_OneSafariStepLeft}},
    {gDebugText_SafariResetBalls, {.u8_void = DebugAction_ResetSafariBalls}},
    {gDebugText_SafariOneBallLeft, {.u8_void = DebugAction_OneSafariBallLeft}},
};

static u8 InputSafariMenu(void)
{
    return InputDebugSubmenu(sSafariMenuActions);
}

static u8 DebugAction_Safari(void)
{
    struct WindowTemplate data;
    if (GetSafariZoneFlag() == FALSE)
    {
        DebugMenu_Exit();
        PlaySE(SE_BOO);
        return 1;
    }

    DebugMenu_DestroyWindow();
    DrawDebugSubmenu(sSafariMenuActions, 14, ARRAY_COUNT(sSafariMenuActions));
    ConvertIntToDecimalStringN(gStringVar1, gSafariZoneStepCounter, STR_CONV_MODE_RIGHT_ALIGN, 3);

    SetWindowTemplateFields(&data, 0, 4, 25, 25, 4, 15, FST_SUB_WIN_CHR);
    sFieldSubWindow = (u8)AddWindow(&data);
    PutWindowTilemap(sFieldSubWindow);
    AddTextPrinterParameterized(sFieldSubWindow, FONT_NORMAL, gDebugText_RemainingSafariSteps,
                                0, 1, 0, NULL);
    CopyWindowToVram(sFieldSubWindow, COPYWIN_FULL);
    gMenuCallback = InputSafariMenu;
    LockPlayerFieldControls();
    return 0;
}

static u8 DebugUseSurf(void);
static u8 DebugUseDive(void);
static u8 DebugOpenFly(void);

static u8 DebugUseCut(void);
static u8 DebugUseRockSmash(void);
static u8 DebugUseFlash(void);
static u8 DebugUseStrength(void);
static u8 DebugUseWaterfall(void);
static u8 DebugUseSecretPower(void);

static const struct MenuAction sDebugFieldMoves[] =
{
    {gMoveNames[MOVE_CUT], {.u8_void = DebugUseCut}},
    {gMoveNames[MOVE_FLASH], {.u8_void = DebugUseFlash}},
    {gMoveNames[MOVE_ROCK_SMASH], {.u8_void = DebugUseRockSmash}},
    {gMoveNames[MOVE_STRENGTH], {.u8_void = DebugUseStrength}},
    {gMoveNames[MOVE_SURF], {.u8_void = DebugUseSurf}},
    {gMoveNames[MOVE_FLY], {.u8_void = DebugOpenFly}},
    {gMoveNames[MOVE_WATERFALL], {.u8_void = DebugUseWaterfall}},
    {gMoveNames[MOVE_DIVE], {.u8_void = DebugUseDive}},
    {gMoveNames[MOVE_SECRET_POWER], {.u8_void = DebugUseSecretPower}},
};

enum
{
    DEBUG_FIELD_MOVE_COUNT = ARRAY_COUNT(sDebugFieldMoves),
    FIELD_MOVE_MENU_WIDTH = 10,
    FIELD_MOVE_MENU_HEIGHT = DEBUG_FIELD_MOVE_COUNT * 2 + 1,
};

static u8 DebugUseCut(void)
{
    DebugMenu_Exit();
    DebugTestCut();
    return 1;
}

static u8 DebugUseFlash(void)
{
    DebugMenu_Exit();
    DebugTestFlash();
    return 1;
}

static u8 DebugUseRockSmash(void)
{
    DebugMenu_Exit();
    DebugTestRockSmash();
    return 1;
}

static u8 DebugUseStrength(void)
{
    DebugMenu_Exit();
    DebugTestStrength();
    return 1;
}

static u8 DebugUseWaterfall(void)
{
    DebugTestWaterfall();
    DebugMenu_Exit();
    return 1;
}

static u8 DebugUseSecretPower(void)
{
    DebugMenu_Exit();
    DebugTestSecretPower();
    return 1;
}

static u8 InputDebugFieldMoves(void)
{
    return InputDebugSubmenu(sDebugFieldMoves);
}

static u8 OpenDebugFieldMoves(void)
{
    s32 winWidth;

    DebugMenu_DestroyWindow();
    winWidth = GetMaxWidthInMenuTable(sDebugFieldMoves, DEBUG_FIELD_MOVE_COUNT);
    DrawDebugSubmenu(sDebugFieldMoves, winWidth, DEBUG_FIELD_MOVE_COUNT);
    gMenuCallback = InputDebugFieldMoves;
    return 0;
}

#define TO_I(c) ((c) - '0')

static const u8 sBuildDate[] = "2005 06 14 15:20";
static const u8 sContinueDate[] = "2004 06 06 04:23";

#define YEAR_POS 0
#define MONS_POS 5
#define DAY_POS 8
#define HOUR_POS 11
#define MIN_POS 14

static void FormatBootDate(const u8 *date, u8 *buf)
{
    int i;
    u16 year, month, day, hour, min;

    year = 0;
    for (i = 0; i < 2; i++)
    {
        year *= 10;
        year += TO_I(date[i + YEAR_POS + 2]);
    };
    month = TO_I(date[MONS_POS]) * 10 + TO_I(date[MONS_POS + 1]);
    day = TO_I(date[DAY_POS]) * 10 + TO_I(date[DAY_POS + 1]);
    hour = TO_I(date[HOUR_POS]) * 10 + TO_I(date[HOUR_POS + 1]);
    min = TO_I(date[MIN_POS]) * 10 + TO_I(date[MIN_POS + 1]);

    buf = ConvertIntToDecimalStringN(buf, year, STR_CONV_MODE_LEADING_ZEROS, 2);
    *buf++ = CHAR_SLASH;
    buf = ConvertIntToDecimalStringN(buf, month, STR_CONV_MODE_LEADING_ZEROS, 2);
    *buf++ = CHAR_SLASH;
    buf = ConvertIntToDecimalStringN(buf, day, STR_CONV_MODE_LEADING_ZEROS, 2);
    *buf++ = CHAR_SPACE;
    buf = ConvertIntToDecimalStringN(buf, hour, STR_CONV_MODE_LEADING_ZEROS, 2);
    *buf++ = CHAR_COLON;
    buf = ConvertIntToDecimalStringN(buf, min, STR_CONV_MODE_LEADING_ZEROS, 2);
}

void PrintBootBuildDate(void)
{
    FormatBootDate(sBuildDate, gStringVar4);
    AddTextPrinterParameterized(WIN_BOOT_BUILD_DATE, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(WIN_BOOT_BUILD_DATE, FONT_NORMAL, gDebugText_BuildDate, 7 * 8, 1 + 16, TEXT_SKIP_DRAW, NULL);
    PutWindowTilemap(WIN_BOOT_BUILD_DATE);
    CopyWindowToVram(WIN_BOOT_BUILD_DATE, COPYWIN_FULL);
}

void PrintBootContinueDate(void)
{
    FormatBootDate(sContinueDate, gStringVar4);
    AddTextPrinterParameterized(WIN_BOOT_CONTINUE_DATE, FONT_NORMAL, gStringVar4, 0, 1, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(WIN_BOOT_CONTINUE_DATE, FONT_NORMAL, gDebugText_ContinueDate, 0, 1 + 16, TEXT_SKIP_DRAW, NULL);
    PutWindowTilemap(WIN_BOOT_CONTINUE_DATE);
    CopyWindowToVram(WIN_BOOT_CONTINUE_DATE, COPYWIN_FULL);
}

static void DrawDebugSubmenu(const struct MenuAction *menu, u8 width, u8 menuMax)
{
    u8 index;

    index = DebugMenu_CreateWindow(1, 1, width, menuMax * 2);
    DrawStdWindowFrame(index, FALSE);
    PrintMenuTable(index, menuMax, menu);
    CopyWindowToVram(index, COPYWIN_FULL);
    InitMenuInUpperLeftCornerNormal(index, menuMax, 0);
}

static u8 InputDebugSubmenu(const struct MenuAction *menu)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return 0;

    case MENU_B_PRESSED:
        DebugMenu_Exit();
        return 1;

    default:
        break;
    }

    gMenuCallback = menu[num].func.u8_void;
    return 0;
}

static u8 WaitForDebugKeyEnd(void)
{
    if (JOY_NEW(A_BUTTON))
    {
        DebugMenu_Exit();
        return 1;
    }
    else
    {
        return 0;
    }
}

static int DebugChangeCounter(s16 *val, s32 min, s32 max, u16 key)
{
    if (key & DPAD_DOWN)
    {
        (*val)--;
        if (*val < min) *val = max;
    }
    else if (key & DPAD_UP)
    {
        (*val)++;
        if (*val > max) *val = min;
    }
    else if (key & DPAD_LEFT)
    {
        *val -= 10;
        if (*val < min) *val = max;
    }
    else if (key & DPAD_RIGHT)
    {
        *val += 10;
        if (*val > max) *val = min;
    }
    else
    {
        return FALSE;
    }
    return TRUE;
}

static int InputDebugFlag(u32 flag)
{
    if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
    {
        DebugMenu_Exit();
        return -1;
    }

    if (JOY_NEW(DPAD_LEFT) || JOY_NEW(DPAD_RIGHT))
    {
        PlaySE(SE_SELECT);
        if (flag)
        {
            DrawOnOff(1);
            return 0;
        }
        else
        {
            DrawOnOff(0);
            return 1;
        }
    }
    return flag;
}

enum
{
    ITEM_COUNT_MAX = 99,
};

static void CreateDebugItemTask(void);

static void Task_InitDebugItem(u8 no);
static void Task_SelectDebugItem(u8 no);
static void Task_SetDebugItemQuantity(u8 no);
static void Task_ExitDebugItem(u8 no);
static void PrintDebugItem(u16 item, u16 no);

static u8 DebugAction_Item(void)
{
    DebugMenu_DestroyWindow();
    CreateDebugItemTask();
    LockPlayerFieldControls();
    return 1;
}

static void CreateDebugItemTask(void)
{
    u8 no;
    no = CreateTask(Task_InitDebugItem, 80);
    gTasks[no].data[1] = 1;
    gTasks[no].data[2] = 1;
}

static void PrintDebugItem(u16 item, u16 no)
{
    enum { X = 40, NUMOFS = 6 * 3 + 6 + 6 * 12 + 6 };
    u8 *p;

    p = gStringVar1;
    p = ConvertIntToDecimalStringN(p, item, STR_CONV_MODE_RIGHT_ALIGN, 3);
    *p++ = CHAR_SPACER;
    p = StringCopy(p, GetItemName(item));
    *p++ = EXT_CTRL_CODE_BEGIN;
    *p++ = EXT_CTRL_CODE_CLEAR_TO;
    *p++ = NUMOFS;
    *p++ = CHAR_x;
    ConvertIntToDecimalStringN(p, no, STR_CONV_MODE_RIGHT_ALIGN, 3);

    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, X, 16 + 1,
                                0, NULL);
}

static void Task_InitDebugItem(u8 no)
{
    struct Task *my = &gTasks[no];

    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    DrawDialogueFrame(0, FALSE);
    AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_SelectItem,
                                0, 1, TEXT_SKIP_DRAW, NULL);
    PrintDebugItem(my->data[1], my->data[2]);
    CopyWindowToVram(0, COPYWIN_FULL);
    my->func = Task_SelectDebugItem;
}

static void Task_SelectDebugItem(u8 no)
{
    struct Task *my = &gTasks[no];

    if (JOY_NEW(A_BUTTON))
    {
        FillWindowPixelBuffer(0, PIXEL_FILL(1));
        DrawDialogueFrame(0, FALSE);
        AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_SelectItemQuantity,
                                    0, 1, TEXT_SKIP_DRAW, NULL);
        PrintDebugItem(my->data[1], my->data[2]);
        my->func = Task_SetDebugItemQuantity;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        my->func = Task_ExitDebugItem;
        return;
    }
    else if (DebugChangeCounter(&(my->data[1]), 1, ITEMS_COUNT - 1, gMain.newAndRepeatedKeys) == TRUE)
    {
        AddTextPrinterParameterized(0, FONT_NORMAL, sDebugBlankField,
                                    4 * 8, 1 + 16, TEXT_SKIP_DRAW, NULL);
        PrintDebugItem(my->data[1], my->data[2]);
    }
}

static void Task_SetDebugItemQuantity(u8 no)
{
    struct Task *my = &gTasks[no];

    if (JOY_NEW(A_BUTTON))
    {
        if (AddBagItem(my->data[1], my->data[2]) == TRUE) PlaySE(SE_SELECT);
        my->func = Task_InitDebugItem;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        my->func = Task_InitDebugItem;
    }
    else if (DebugChangeCounter(&(my->data[2]), 1, ITEM_COUNT_MAX, gMain.newAndRepeatedKeys) == TRUE)
    {
        PrintDebugItem(my->data[1], my->data[2]);
    }
}

static void Task_ExitDebugItem(u8 no)
{
    ClearDialogWindowAndFrame(0, TRUE);
    UnlockPlayerFieldControls();
    DestroyTask(no);
    DebugMenu_Open();
}

static u8 DrawPortraitInfo(int number)
{
    enum { WIDTH = 21, RIGHT = (WIDTH - 1) * 8 };
    struct ContestWinner *p;
    u8 buf[64];
    u8 index;
    s32 x;

    if (0 >= number || number > NUM_CONTEST_WINNERS) { number = 1; }
    p = &(gSaveBlock1Ptr->contestWinners[number - 1]);

    index = DebugMenu_CreateWindow(1, 1, WIDTH, 14);
    DrawStdWindowFrame(index, FALSE);
    AddTextPrinterParameterized(index, FONT_NORMAL, gDebugText_PortraitParamLabels, 8, 8 * 1 + 1, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(buf, number, STR_CONV_MODE_RIGHT_ALIGN, 3);
    x = GetStringRightAlignXOffset(FONT_NORMAL, buf, RIGHT);
    AddTextPrinterParameterized(index, FONT_NORMAL, buf, x, 8 * 1 + 1, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(buf, p->species, STR_CONV_MODE_RIGHT_ALIGN, 3);
    x = GetStringRightAlignXOffset(FONT_NORMAL, buf, RIGHT);
    AddTextPrinterParameterized(index, FONT_NORMAL, buf, x, 8 * 3 + 1, TEXT_SKIP_DRAW, NULL);

    if (StringLength(p->monName) <= 11)
    {
        x = GetStringRightAlignXOffset(FONT_NORMAL, p->monName, RIGHT);
        AddTextPrinterParameterized(index, FONT_NORMAL, p->monName, x, 8 * 5 + 1, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        x = GetStringRightAlignXOffset(FONT_NORMAL, gDebugText_PortraitNoData, RIGHT);
        AddTextPrinterParameterized(index, FONT_NORMAL, gDebugText_PortraitNoData, x, 8 * 5 + 1, TEXT_SKIP_DRAW, NULL);
    }
    if (StringLength(p->trainerName) <= 11)
    {
        x = GetStringRightAlignXOffset(FONT_NORMAL, p->trainerName, RIGHT);
        AddTextPrinterParameterized(index, FONT_NORMAL, p->trainerName, x, 8 * 7 + 1, TEXT_SKIP_DRAW, NULL);
    }
    else
    {
        x = GetStringRightAlignXOffset(FONT_NORMAL, gDebugText_PortraitNoData, RIGHT);
        AddTextPrinterParameterized(index, FONT_NORMAL, gDebugText_PortraitNoData, x, 8 * 7 + 1, TEXT_SKIP_DRAW, NULL);
    }

    ConvertIntToDecimalStringN(buf, p->contestCategory, STR_CONV_MODE_RIGHT_ALIGN, 3);
    x = GetStringRightAlignXOffset(FONT_NORMAL, buf, RIGHT);
    AddTextPrinterParameterized(index, FONT_NORMAL, buf, x, 8 * 9 + 1, TEXT_SKIP_DRAW, NULL);
    ConvertIntToHexStringN(buf, p->personality, STR_CONV_MODE_LEADING_ZEROS, 8);
    x = GetStringRightAlignXOffset(FONT_NORMAL, buf, RIGHT);
    AddTextPrinterParameterized(index, FONT_NORMAL, buf, x, 8 * 11 + 1, TEXT_SKIP_DRAW, NULL);

    CopyWindowToVram(index, COPYWIN_FULL);

    return index;
}

static void Task_ShowPortraitInfo(u8 no)
{
    struct Task *my = &(gTasks[no]);

    if (JOY_NEW(A_BUTTON))
    {
        ClearStdWindowAndFrameToTransparent(my->data[15], TRUE);
        RemoveWindow(my->data[15]);
        DestroyTask(no);
        UnlockPlayerFieldControls();
    }
}

static void Task_SelectPortrait(u8 no)
{
    struct Task *my = &(gTasks[no]);

    if (my->data[0] == 0)
    {
        my->data[0]++;
    }
    else if (JOY_NEW(A_BUTTON))
    {
        ClearWindowTilemap(my->data[15]);
        RemoveWindow(my->data[15]);
        my->data[15] = DrawPortraitInfo(my->data[0]);
        my->func = Task_ShowPortraitInfo;
        return;
    }
    else if (DebugChangeCounter(&my->data[0], 1, NUM_CONTEST_WINNERS,
        JOY_REPEAT(DPAD_UP | DPAD_DOWN)) == FALSE)
    {
        return;
    }

    FillWindowPixelBuffer(my->data[15], PIXEL_FILL(1));
    ConvertIntToDecimalStringN(gStringVar1, my->data[0], STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(my->data[15], FONT_NORMAL, gStringVar1, 0, 1, 0, NULL);
}

static u8 DebugAction_Portraits(void)
{
    u8 id;

    HideStartMenu();
    LockPlayerFieldControls();

    id = CreateTask(Task_SelectPortrait, 80);
    gTasks[id].data[15] = DebugMenu_CreateWindow(4, 17, 3, 2);
    FillWindowPixelBuffer(gTasks[id].data[15], PIXEL_FILL(1));
    PutWindowTilemap(gTasks[id].data[15]);
    CopyWindowToVram(gTasks[id].data[15], COPYWIN_FULL);

    return 1;
}

static u8 DebugAction_Badges(void)
{
    FlagSet(FLAG_BADGE01_GET);
    FlagSet(FLAG_BADGE02_GET);
    FlagSet(FLAG_BADGE03_GET);
    FlagSet(FLAG_BADGE04_GET);
    FlagSet(FLAG_BADGE05_GET);
    FlagSet(FLAG_BADGE06_GET);
    FlagSet(FLAG_BADGE07_GET);
    FlagSet(FLAG_BADGE08_GET);
    HideStartMenu();
    return 1;
}

static u8 DebugAction_CheckTime(void)
{
    DebugMenu_Exit();
    CreateTask(Task_DebugRtcWatch, 80);
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_SetTime(void)
{
    DebugMenu_Exit();
    DebugSetGameTime();
    LockPlayerFieldControls();
    return 1;
}

static void PrintDebugMirageIslandValue(u16 value)
{
    u8 index;
    index = DebugMenu_GetWindowId();
    ConvertIntToHexStringN(gStringVar1, value, STR_CONV_MODE_LEFT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, gDebugText_MirageIslandValue);
    FillWindowPixelBuffer(index, PIXEL_FILL(1));
    AddTextPrinterParameterized(index, FONT_NORMAL, gStringVar4,
                                0, 1, 0, NULL);
    CopyWindowToVram(index, COPYWIN_FULL);
}

static void Task_EditDebugMirageIslandValue(u8 no)
{
    s16 *wk = gTasks[no].data;

    switch (wk[0])
    {
    case 0:
        wk[1] = VarGet(VAR_MIRAGE_RND_H);
        PrintDebugMirageIslandValue(wk[1]);
        wk[0]++;
        break;

    case 1:
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_DING_DONG);
            *(u16 *)(GetVarPointer(VAR_MIRAGE_RND_H)) = wk[1];
            DebugMenu_DestroyWindow();
            DestroyTask(no);
            UnlockPlayerFieldControls();
        }
        else if (JOY_NEW(B_BUTTON))
        {
            DebugMenu_DestroyWindow();
            DestroyTask(no);
            UnlockPlayerFieldControls();
        }
        else if (JOY_NEW(START_BUTTON))
        {
            wk[1] = (GetMonData(&gPlayerParty[0], MON_DATA_PERSONALITY) & 0xffff);
            PrintDebugMirageIslandValue(wk[1]);
        }
        else if (DebugChangeCounter(&(wk[1]), 0, 0xffff, gMain.newAndRepeatedKeys) == TRUE)
        {
            PrintDebugMirageIslandValue(wk[1]);
        }
    }
}

static u8 DebugAction_MirageRnd(void)
{
    u8 index;
    DebugMenu_Exit();
    index = DebugMenu_CreateWindow(3, 15, 24, 4);
    DrawStdWindowFrame(index, FALSE);
    CreateTask(Task_EditDebugMirageIslandValue, 80);
    LockPlayerFieldControls();
    return 1;
}

static u8 InputGameClearToggle(void)
{
    if (JOY_NEW(DPAD_LEFT) || JOY_NEW(DPAD_RIGHT))
    {
        PlaySE(SE_SELECT);
        if (FlagGet(FLAG_SYS_GAME_CLEAR) == 0)
        {
            FlagSet(FLAG_SYS_GAME_CLEAR);
            FlagSet(FLAG_IS_CHAMPION);
            DrawOnOff(0);
        }
        else
        {
            FlagClear(FLAG_SYS_GAME_CLEAR);
            FlagClear(FLAG_IS_CHAMPION);
            DrawOnOff(1);
        }
    }

    if (JOY_NEW(A_BUTTON) || JOY_NEW(B_BUTTON))
    {
        DebugMenu_Exit();
        return 1;
    }

    return 0;
}

static u8 DebugAction_GameClear(void)
{
    DebugMenu_DestroyWindow();
    DebugMenu_CreateWindow(26, 1, 3, 2);
    DrawOnOff(FlagGet(FLAG_SYS_GAME_CLEAR) ^ 1);
    gMenuCallback = InputGameClearToggle;
    return 0;
}

static u8 InputWeatherEventToggle(void)
{
    switch (InputDebugFlag(FlagGet(FLAG_SYS_WEATHER_CTRL)))
    {
    case 0:
        FlagClear(FLAG_SYS_WEATHER_CTRL);
        break;
    case 1:
        FlagSet(FLAG_SYS_WEATHER_CTRL);
        break;
    case -1:
        return 1;
    }
    return 0;
}

static u8 DebugAction_WeatherEvent(void)
{
    DebugMenu_DestroyWindow();
    DebugMenu_CreateWindow(26, 1, 3, 2);
    DrawOnOff(!FlagGet(FLAG_SYS_WEATHER_CTRL));
    gMenuCallback = InputWeatherEventToggle;
    return 0;
}

static u8 InputMysteryEventToggle(void)
{
    switch (InputDebugFlag(IsMysteryEventEnabled()))
    {
    case 0:
        DisableMysteryEvent();
        break;
    case 1:
        EnableMysteryEvent();
        break;
    case -1:
        return 1;
    }
    return 0;
}

static u8 DebugAction_MysteryEvent(void)
{
    DebugMenu_DestroyWindow();
    DebugMenu_CreateWindow(26, 1, 3, 2);
    DrawOnOff(!IsMysteryEventEnabled());
    gMenuCallback = InputMysteryEventToggle;
    return 0;
}

enum
{
    MAX_OF_U24 = 0xffffff,
    MAX_OF_999 = 999,
    MAX_OF_9x4 = 9999,
    MAX_OF_GT = ((1000 - 1) << 16) + (59 << 8) + 59,
    MAX_NOUSE = 0,
};

static const struct DebugGameStatInfo
{
    u32 max;
    const u8 *string;
} sDebugGameStats[] = {
    {MAX_OF_U24, gDebugText_StatReports},
    {MAX_OF_GT,  gDebugText_StatTotalTime},
    {MAX_OF_U24, gDebugText_StatTrends},
    {MAX_OF_U24, gDebugText_StatPlantedBerries},
    {MAX_OF_U24, gDebugText_StatBikeTrades},
    {MAX_OF_U24, gDebugText_StatSteps},
    {MAX_OF_U24, gDebugText_StatTvInterviews},
    {MAX_OF_U24, gDebugText_StatTotalBattles},
    {MAX_OF_U24, gDebugText_StatWildBattles},
    {MAX_OF_U24, gDebugText_StatTrainerBattles},
    {MAX_OF_999, gDebugText_StatEnteredHof},
    {MAX_OF_U24, gDebugText_StatPokemonCaptures},
    {MAX_OF_U24, gDebugText_StatFishingCaptures},
    {MAX_OF_U24, gDebugText_StatHatchedEggs},
    {MAX_OF_U24, gDebugText_StatEvolvedPokemon},
    {MAX_OF_U24, gDebugText_StatUsedPokemonCenter},
    {MAX_OF_U24, gDebugText_StatRestedAtHome},
    {MAX_OF_U24, gDebugText_StatEnteredSafari},
    {MAX_OF_U24, gDebugText_StatUsedCut},
    {MAX_OF_U24, gDebugText_StatUsedRockSmash},
    {MAX_OF_U24, gDebugText_StatMovedBase},
    {MAX_OF_U24, gDebugText_StatPokemonTrades},
    {MAX_OF_U24, gDebugText_StatLinkBattles},
    {MAX_OF_9x4, gDebugText_StatLinkBattleWins},
    {MAX_OF_9x4, gDebugText_StatLinkBattleLosses},
    {MAX_OF_9x4, gDebugText_StatLinkBattleDraws},
    {MAX_OF_U24, gDebugText_StatUsedSplash},
    {MAX_OF_U24, gDebugText_StatUsedStruggle},
    {MAX_OF_U24, gDebugText_StatSlotJackpots},
    {MAX_OF_U24, gDebugText_StatConsecutiveRouletteWins},
    {MAX_OF_U24, gDebugText_StatEnteredBattleTower},
    {MAX_NOUSE,  gDebugText_StatBattleTowerWins},
    {MAX_NOUSE,  gDebugText_StatBattleTowerStreak},
    {MAX_OF_U24, gDebugText_StatMadePokeblocks},
    {MAX_OF_U24, gDebugText_StatMadePokeblocksWithFriends},
    {MAX_OF_U24, gDebugText_StatWonLinkContest},
    {MAX_OF_U24, gDebugText_StatEnteredContest},
    {MAX_OF_U24, gDebugText_StatWonContest},
    {MAX_OF_U24, gDebugText_StatShopped},
    {MAX_OF_U24, gDebugText_StatUsedItemfinder},
    {MAX_OF_U24, gDebugText_StatGotRainedOn},
    {MAX_OF_U24, gDebugText_StatCheckedPokedex},
    {MAX_OF_U24, gDebugText_StatReceivedRibbons},
    {MAX_OF_U24, gDebugText_StatJumpedDownLedges},
    {MAX_OF_U24, gDebugText_StatWatchedTv},
    {MAX_OF_U24, gDebugText_StatCheckedClock},
    {MAX_OF_U24, gDebugText_StatWonLottery},
    {MAX_OF_U24, gDebugText_StatUsedDaycare},
    {MAX_OF_U24, gDebugText_StatRodeCableCar},
    {MAX_OF_U24, gDebugText_StatEnteredHotSprings},
};

static void PrintDebugGameStat(u16 no)
{
    u32 val = GetGameStat(no);
    ConvertIntToDecimalStringN(gStringVar1, no, STR_CONV_MODE_LEADING_ZEROS, 2);
    StringCopy(gStringVar2, sDebugGameStats[no].string);
    if (sDebugGameStats[no].max == MAX_NOUSE)
    {
        StringCopy(gStringVar3, gDebugText_StatUnused);
    }
    else if (no != GAME_STAT_FIRST_HOF_PLAY_TIME)
    {
        ConvertIntToDecimalStringN(gStringVar3, val, STR_CONV_MODE_RIGHT_ALIGN, 10);
    }
    else
    {
        ConvertIntToDecimalStringN(gStringVar3, val >> 16, STR_CONV_MODE_RIGHT_ALIGN, 3);
        gStringVar3[3] = CHAR_COLON;
        ConvertIntToDecimalStringN(gStringVar3 + 4, (val >> 8) & 0xff, STR_CONV_MODE_LEADING_ZEROS, 2);
        gStringVar3[6] = CHAR_COLON;
        ConvertIntToDecimalStringN(gStringVar3 + 7, val & 0xff, STR_CONV_MODE_LEADING_ZEROS, 2);
    }
    StringExpandPlaceholders(gStringVar4, gDebugText_GameStatValue);
    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar4,
                                0, 1, 0, NULL);

}

static int UpdateDebugGameStat(u8 no)
{
    s16 *wk;

    wk = gTasks[no].data;
    switch (wk[0])
    {
    case 0:
        PrintDebugGameStat(wk[1]);
        wk[0]++;
        break;

    case 1:
        if (JOY_NEW(A_BUTTON))
        {
            wk[0]--;
            return TRUE;
        }
        else if (JOY_NEW(B_BUTTON))
        {
            wk[0]++;
            return FALSE;
        }
        else if (JOY_REPEAT(DPAD_UP))
        {
            wk[1]++;
            if (wk[1] == (s32)ARRAY_COUNT(sDebugGameStats)) wk[1] = 0;
            PrintDebugGameStat(wk[1]);
        }
        else if (JOY_REPEAT(DPAD_DOWN))
        {
            wk[1]--;
            if (wk[1] < 0) wk[1] = ARRAY_COUNT(sDebugGameStats) - 1;
            PrintDebugGameStat(wk[1]);
        }
        break;

    case 2:
        ClearDialogWindowAndFrame(0, TRUE);
        UnlockPlayerFieldControls();
        DestroyTask(no);
    }
    return FALSE;
}

static void Task_ViewDebugGameStat(u8 no)
{
    UpdateDebugGameStat(no);
}

static void Task_SetMaxDebugGameStat(u8 no)
{
    u8 id;
    if (UpdateDebugGameStat(no) == FALSE)
        return;

    id = gTasks[no].data[1];
    if (sDebugGameStats[id].max == MAX_NOUSE)
        return;

    SetGameStat(id, sDebugGameStats[id].max - 1);
    PlaySE(SE_PIN);
}

static void Task_ClearDebugGameStat(u8 no)
{
    u8 id;

    if (UpdateDebugGameStat(no) == FALSE)
        return;

    id = gTasks[no].data[1];
    if (sDebugGameStats[id].max == MAX_NOUSE)
        return;

    SetGameStat(id, 0);
    PlaySE(SE_PIN);
}

static u8 StartDebugMessageTask(TaskFunc f)
{
    DebugMenu_Exit();
    LockPlayerFieldControls();

    DrawDialogueFrame(0, FALSE);

    CreateTask(f, 80);
    return 1;
}

static u8 DebugAction_CheckGameStats(void)
{
    return StartDebugMessageTask(Task_ViewDebugGameStat);
}

static u8 DebugAction_MaximizeGameStats(void)
{
    return StartDebugMessageTask(Task_SetMaxDebugGameStat);
}

static u8 DebugAction_ClearGameStats(void)
{
    return StartDebugMessageTask(Task_ClearDebugGameStat);
}

static const struct MenuAction sGameStatsMenuActions[] = {
    {gDebugText_StatCheck, {.u8_void = DebugAction_CheckGameStats}},
    {gDebugText_StatSetMax, {.u8_void = DebugAction_MaximizeGameStats}},
    {gDebugText_StatClear, {.u8_void = DebugAction_ClearGameStats}},
};

static u8 InputGameStatsMenu(void)
{
    return InputDebugSubmenu(sGameStatsMenuActions);
}

static u8 DebugAction_GameStats(void)
{
    DebugMenu_DestroyWindow();
    DrawDebugSubmenu(sGameStatsMenuActions,
        GetMaxWidthInMenuTable(sGameStatsMenuActions, ARRAY_COUNT(sGameStatsMenuActions)),
        ARRAY_COUNT(sGameStatsMenuActions));
    gMenuCallback = InputGameStatsMenu;
    return 0;
}

static void FormatDebugMetatileInfo(void)
{
    s16 x, y;
    GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    gSpecialVar_Result = MapGridGetMetatileBehaviorAt(x, y);
    ConvertIntToHexStringN(gStringVar1, gSpecialVar_Result, STR_CONV_MODE_LEADING_ZEROS, 4);
    gSpecialVar_Result = MapGridGetMetatileIdAt(x, y);
    ConvertIntToHexStringN(gStringVar2, gSpecialVar_Result, STR_CONV_MODE_LEADING_ZEROS, 4);
    gSpecialVar_Result = MapGridGetElevationAt(x, y);
    ConvertIntToHexStringN(gStringVar3, gSpecialVar_Result, STR_CONV_MODE_LEADING_ZEROS, 4);
    StringExpandPlaceholders(gStringVar4, gDebugText_MetatileInfo);
}

static void Task_ShowDebugMetatileInfo(u8 no)
{
    switch (gTasks[no].data[0])
    {
    case 0:
        FillWindowPixelBuffer(0, PIXEL_FILL(1));
        DrawDialogueFrame(0, FALSE);
        gTasks[no].data[0]++;
        break;
    case 1:
        AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar4,
                                    0, 1, 0, NULL);
        CopyWindowToVram(0, COPYWIN_FULL);

        gTasks[no].data[0]++;
        break;
    case 2:
        if (JOY_NEW(A_BUTTON))
        {
            ClearDialogWindowAndFrame(0, TRUE);
            UnlockPlayerFieldControls();
            DestroyTask(no);
        }
        break;
    }
}

static u8 DebugAction_Metatile(void)
{
    DebugMenu_Exit();
    CreateTask(Task_ShowDebugMetatileInfo, 80);

    FormatDebugMetatileInfo();
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_BerryTree(void)
{
    const u8 *msg;
    u8 index;
    msg = DebugGetFacingBerryTreeInfo();
    if (msg != NULL)
    {
        DebugMenu_DestroyWindow();
        index = DebugMenu_CreateWindow(1, 1, 18, 18);
        StringExpandPlaceholders(gStringVar4, msg);
        DrawStdWindowFrame(index, FALSE);
        FillWindowPixelBuffer(index, PIXEL_FILL(1));
        AddTextPrinterParameterized(index, FONT_NORMAL, gStringVar4,
                                    0, 1, 0, NULL);
        CopyWindowToVram(index, COPYWIN_FULL);
        gMenuCallback = WaitForDebugKeyEnd;
        return 0;
    }
    else
    {
        DebugMenu_Exit();
        return 1;
    }
}

enum
{
    BTWK_LEVEL,
    BTWK_STAGE,
};

static void Task_InitDebugTowerStreak(u8 no);
static void Task_SetDebugTowerStreak(u8 no);
static void Task_SelectDebugTowerLevel(u8 no);
static void Task_ExitDebugTowerStreak(u8 no);

static void DrawDebugTowerWindow(void)
{
    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    DrawDialogueFrame(0, FALSE);
    AddTextPrinterParameterized(0, FONT_NORMAL, gDebugText_TowerLevelStage,
                                0, 1, 0, NULL);
    CopyWindowToVram(0, COPYWIN_FULL);
}

static void PrintDebugTowerLevel(u16 level)
{
    if (level == 0)
    {
        ConvertIntToDecimalStringN(gStringVar1, 50, STR_CONV_MODE_LEADING_ZEROS, 3);
    }
    else
    {
        ConvertIntToDecimalStringN(gStringVar1, 100, STR_CONV_MODE_LEADING_ZEROS, 3);
    }
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 0, 1 + 16, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(0, COPYWIN_FULL);
}

static void PrintDebugTowerStage(u16 stage)
{
    ConvertIntToDecimalStringN(gStringVar1, stage, STR_CONV_MODE_LEADING_ZEROS, 4);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, 8 * 5, 1 + 16, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(0, COPYWIN_FULL);
}

static void Task_InitDebugTowerStreak(u8 no)
{
    s16 *twk;
    twk = gTasks[no].data;

    twk[BTWK_LEVEL] = 0;
    twk[BTWK_STAGE] = gSaveBlock2Ptr->frontier.towerWinStreaks[0][0] / 7;
    DrawDebugTowerWindow();
    PrintDebugTowerLevel(twk[BTWK_LEVEL]);
    gTasks[no].func = Task_SelectDebugTowerLevel;
}

static void Task_SelectDebugTowerLevel(u8 no)
{
    s16 *twk;
    twk = gTasks[no].data;

    if (JOY_NEW(DPAD_UP | DPAD_DOWN))
    {
        twk[BTWK_LEVEL] = !(twk[BTWK_LEVEL]);
        PrintDebugTowerLevel(twk[BTWK_LEVEL]);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        twk[BTWK_STAGE] = gSaveBlock2Ptr->frontier.towerWinStreaks[0][twk[BTWK_LEVEL]] / 7;
        PrintDebugTowerStage(twk[BTWK_STAGE]);
        gTasks[no].func = Task_SetDebugTowerStreak;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        gTasks[no].func = Task_ExitDebugTowerStreak;
    }
}

static void Task_SetDebugTowerStreak(u8 no)
{
    s16 *twk;
    twk = gTasks[no].data;

    if (DebugChangeCounter(&twk[BTWK_STAGE], 0, 2000, gMain.newAndRepeatedKeys) == TRUE)
    {
        PrintDebugTowerStage(twk[BTWK_STAGE]);
    }
    else if (JOY_NEW(A_BUTTON))
    {
        gSaveBlock2Ptr->frontier.towerWinStreaks[0][twk[BTWK_LEVEL]] = twk[BTWK_STAGE] * 7;
        PlaySE(SE_DING_DONG);
        gTasks[no].func = Task_ExitDebugTowerStreak;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PrintDebugTowerLevel(twk[BTWK_LEVEL]);
        gTasks[no].func = Task_SelectDebugTowerLevel;
    }
}

static void Task_ExitDebugTowerStreak(u8 no)
{
    ClearDialogWindowAndFrame(0, TRUE);
    UnlockPlayerFieldControls();
    DestroyTask(no);
}

static u8 DebugAction_TowerStage(void)
{
    DebugMenu_Exit();
    LockPlayerFieldControls();
    CreateTask(Task_InitDebugTowerStreak, 80);
    return 1;
}

static void PrintDebugPokeblockGroup(u16 value)
{
    u8 index;
    index = DebugMenu_GetWindowId();
    ConvertIntToHexStringN(gStringVar1, value, STR_CONV_MODE_LEFT_ALIGN, 1);
    StringExpandPlaceholders(gStringVar4, gDebugText_PokeblockGroup);
    FillWindowPixelBuffer(index, PIXEL_FILL(1));
    AddTextPrinterParameterized(index, FONT_NORMAL, gStringVar4,
                                0, 1, 0, NULL);
    CopyWindowToVram(index, COPYWIN_FULL);
}

static const struct Pokeblock sDebugPokeblocks[] = {
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {12, 3, 3, 3, 3, 30, 0},
    {0},
};

void SetDebugPokeblocks(void)
{
    u8 i;

    for (i = 0; i < POKEBLOCKS_COUNT; i++)
    {
        if (sDebugPokeblocks[i].color == 0) break;
        gSaveBlock1Ptr->pokeblocks[i] = sDebugPokeblocks[i];
    }
}

static void Task_DebugPokeblockGroup(u8 no)
{
    s16 *wk = gTasks[no].data;

    switch (wk[0])
    {
    case 0:
        PrintDebugPokeblockGroup(wk[1]);
        wk[0]++;
        break;

    case 1:
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_DING_DONG);
            DebugMenu_DestroyWindow();
            DestroyTask(no);
            UnlockPlayerFieldControls();
            SetDebugPokeblocks();
        }
        else if (JOY_NEW(B_BUTTON))
        {
            DebugMenu_DestroyWindow();
            DestroyTask(no);
            UnlockPlayerFieldControls();
        }
        else if (DebugChangeCounter(&(wk[1]), 0, 4, gMain.newAndRepeatedKeys) == TRUE)
        {
            PrintDebugPokeblockGroup(wk[1]);
        }
    }
}

static u8 DebugAction_Pokeblocks(void)
{
    u8 index;
    DebugMenu_Exit();
    index = DebugMenu_CreateWindow(3, 15, 24, 4);
    DrawStdWindowFrame(index, FALSE);

    CreateTask(Task_DebugPokeblockGroup, 80);
    LockPlayerFieldControls();
    return 1;
}

static u8 DebugAction_Backup(void)
{
    DebugMenu_Exit();
    return 1;
}

static u8 DebugAction_Lilycove(void)
{
    return DebugAction_LilycoveMenu();
}

static u8 DebugAction_BadEgg(void)
{
    (gPlayerParty[0].box.personality)++;
    HideStartMenu();
    return 1;

}

static void ReturnFromDebugNameChange(void)
{
    SetMainCallback2(CB2_ReturnToFieldFadeFromBlack);
}

u8 DebugAction_ChangeName(void)
{
    DoNamingScreen(NAMING_SCREEN_PLAYER, (u8 *)gSaveBlock2Ptr->playerName, gSaveBlock2Ptr->playerGender, 0, 0, ReturnFromDebugNameChange);
    DebugMenu_Exit();
    return 1;
}

typedef struct PlayTimeField
{
    u16 min;
    u16 max;
    u8 xpos;
    u8 workno;
} PlayTimeField;

enum
{
    PT_SELECTED_FIELD,
    PT_HOUR,
    PT_MINUTE,
    PT_SECOND,

    PT_CURSOR_X = 0,
    PT_CURSOR_Y = 2,

    PT_TIME_Y = 18,
    PT_HOUR_X = 0,
    PT_MIN_X = PT_HOUR_X + 32,
    PT_SEC_X = PT_MIN_X + 24,
};

static const PlayTimeField sPlayTimeFields[] = {
    {0, 999, PT_HOUR_X, PT_HOUR},
    {0, 59, PT_MIN_X, PT_MINUTE},
    {0, 59, PT_SEC_X, PT_SECOND},
};

static void PrintPlayTimeCursor(s16 *twk)
{
    const u8 cursorGlyph[] = { CHAR_V, EOS };

    FillWindowPixelRect(0, PIXEL_FILL(1), 0, 0, 160, 16);
    AddTextPrinterParameterized(
        0, FONT_NORMAL, cursorGlyph,
        sPlayTimeFields[twk[PT_SELECTED_FIELD]].xpos, PT_CURSOR_Y, TEXT_SKIP_DRAW, NULL);
}

static void PrintPlayTimeValues(s16 *twk)
{
    const u8 colon[] = { CHAR_COLON, EOS };

    ConvertIntToDecimalStringN(gStringVar1, twk[PT_HOUR], STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, PT_HOUR_X, PT_TIME_Y, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(0, FONT_NORMAL, colon, PT_MIN_X - 8, PT_TIME_Y, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, twk[PT_MINUTE], STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, PT_MIN_X, PT_TIME_Y, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(0, FONT_NORMAL, colon, PT_SEC_X - 8, PT_TIME_Y, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, twk[PT_SECOND], STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized(0, FONT_NORMAL, gStringVar1, PT_SEC_X, PT_TIME_Y, TEXT_SKIP_DRAW, NULL);
}

static void Task_InitPlayTimeEditor(u8 no);
static void Task_EditPlayTime(u8 no);
static void Task_EndPlayTimeEditor(u8 no);

static void Task_InitPlayTimeEditor(u8 no)
{
    s16 *twk = gTasks[no].data;

    twk[PT_SELECTED_FIELD] = 0;
    twk[PT_HOUR] = gSaveBlock2Ptr->playTimeHours;
    twk[PT_MINUTE] = gSaveBlock2Ptr->playTimeMinutes;
    twk[PT_SECOND] = gSaveBlock2Ptr->playTimeSeconds;

    DrawDialogueFrame(0, FALSE);

    PrintPlayTimeValues(twk);
    PrintPlayTimeCursor(twk);

    CopyWindowToVram(0, COPYWIN_FULL);

    gTasks[no].func = Task_EditPlayTime;
}

static void Task_EditPlayTime(u8 no)
{
    const PlayTimeField *p;
    s16 *twk;
    int res;

    twk = gTasks[no].data;

    if (JOY_NEW(A_BUTTON))
    {
        gSaveBlock2Ptr->playTimeHours = twk[PT_HOUR];
        gSaveBlock2Ptr->playTimeMinutes = twk[PT_MINUTE];
        gSaveBlock2Ptr->playTimeSeconds = twk[PT_SECOND];
        PlaySE(SE_DING_DONG);
        gTasks[no].func = Task_EndPlayTimeEditor;
        return;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        gTasks[no].func = Task_EndPlayTimeEditor;
        return;
    }
    else if (JOY_NEW(DPAD_LEFT))
    {
        if (twk[PT_SELECTED_FIELD] != 0)
        {
            twk[PT_SELECTED_FIELD]--;
            PrintPlayTimeCursor(twk);
            CopyWindowToVram(0, COPYWIN_GFX);
        }
        return;
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if (twk[PT_SELECTED_FIELD] < ARRAY_COUNT(sPlayTimeFields) - 1)
        {
            twk[PT_SELECTED_FIELD]++;
            PrintPlayTimeCursor(twk);
            CopyWindowToVram(0, COPYWIN_GFX);
        }
        return;
    }

    p = &sPlayTimeFields[twk[PT_SELECTED_FIELD]];
    res = DebugChangeCounter(&twk[p->workno], p->min, p->max, gMain.newAndRepeatedKeys);

    if (res == TRUE)
    {
        PrintPlayTimeValues(twk);
        CopyWindowToVram(0, COPYWIN_GFX);
    }
}

static void Task_EndPlayTimeEditor(u8 no)
{
    ClearDialogWindowAndFrame(0, TRUE);
    UnlockPlayerFieldControls();
    DestroyTask(no);
}

static u8 DebugAction_PlayTime(void)
{
    HideStartMenu();
    CreateTask(Task_InitPlayTimeEditor, 80);
    LockPlayerFieldControls();
    return 1;
}

static void ClearFieldDebugWindows(const u8 inIndex, const u8 inTransSw)
{
    ClearStdWindowAndFrameToTransparent(inIndex, inTransSw);
    if (sMapPositionWindow != WINDOW_NONE)
    {
        ClearStdWindowAndFrameToTransparent(sMapPositionWindow, inTransSw);
    }
    if (sFieldSubWindow != WINDOW_NONE)
    {
        ClearStdWindowAndFrameToTransparent(sFieldSubWindow, inTransSw);
    }
    if (sHeapWindow != WINDOW_NONE)
    {
        ClearStdWindowAndFrameToTransparent(sHeapWindow, inTransSw);
    }
}

static void RemoveFieldDebugWindows(void)
{
    RemoveWindow(sFieldMenuWindow);
    if (sMapPositionWindow != WINDOW_NONE)
    {
        RemoveWindow(sMapPositionWindow);
        sMapPositionWindow = WINDOW_NONE;
    }
    if (sFieldSubWindow != WINDOW_NONE)
    {
        RemoveWindow(sFieldSubWindow);
        sFieldSubWindow = WINDOW_NONE;
    }
    if (sHeapWindow != WINDOW_NONE)
    {
        RemoveWindow(sHeapWindow);
        sHeapWindow = WINDOW_NONE;
    }

}

void DebugMenu_DestroyWindow(void)
{
    ClearFieldDebugWindows(sFieldMenuWindow, TRUE);
    RemoveFieldDebugWindows();
}

u8 DebugMenu_GetWindowId(void)
{
    return sFieldMenuWindow;
}

u8 DebugMenu_CreateWindow(u8 inX, u8 inY, u8 inSx, u8 inSy)
{
    struct WindowTemplate data;

    SetWindowTemplateFields(
        &data, 0, inX, inY, inSx, inSy, 15, DEBUG_WIN_CHR);
    sFieldMenuWindow = (u8)AddWindow(&data);
    PutWindowTilemap(sFieldMenuWindow);

    return sFieldMenuWindow;
}

void DebugMenu_Exit(void)
{
    DebugMenu_DestroyWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

void DebugMenu_LoadTextGfx(void)
{
    LoadMessageBoxGfx(sFieldMenuWindow, DLG_WINDOW_BASE_TILE_NUM, BG_PLTT_ID(DLG_WINDOW_PALETTE_NUM));
    LoadUserWindowBorderGfx(sFieldMenuWindow, STD_WINDOW_BASE_TILE_NUM, BG_PLTT_ID(STD_WINDOW_PALETTE_NUM));
}

u8 DebugMenu_CreateSubWindow(u8 inX, u8 inY, u8 inSx, u8 inSy)
{
    struct WindowTemplate data;

    SetWindowTemplateFields(
        &data, 0, inX, inY, inSx, inSy, 15, FST_SUB_WIN_CHR);
    sFieldSubWindow = (u8)AddWindow(&data);
    PutWindowTilemap(sFieldSubWindow);

    return sFieldSubWindow;
}

static u8 DebugUseSurf(void)
{
    if ((gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_SURFING) == 0)
    {
        DebugMenu_Exit();

        if (IsPlayerFacingSurfableFishableWater())
        {
            gFieldEffectArguments[0] = 0;
            FieldEffectStart(FLDEFF_USE_SURF);
        }
    }
    else
    {
        DebugMenu_Exit();
    }

    return (1);
}

static u8 DebugWaitForFlyFade(void);

static u8 DebugOpenFly(void)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gMenuCallback = DebugWaitForFlyFade;
    return (0);
}

static u8 DebugWaitForFlyFade(void)
{
    if (!(UpdatePaletteFade()))
    {
        DebugMenu_Exit();
        SetMainCallback2(CB2_OpenFlyMap);
        return (1);
    }

    return (0);
}

static u8 DebugUseDive(void)
{
    u8 flag;

    DebugMenu_Exit();
    flag = TrySetDiveWarp();

    if (flag)
    {
        gFieldEffectArguments[0] = 0;
        gFieldEffectArguments[1] = flag - 1;
        FieldEffectStart(FLDEFF_USE_DIVE);
    }

    return (1);
}

#include "start_menu_helpers.inc"

#endif // DEBUG
