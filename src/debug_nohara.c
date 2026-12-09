#ifdef DEBUG

#include "global.h"
#include "debug_menu.h"
#include "debug_menu_internal.h"
#include "debug_message.h"
#include "battle_records.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "field_message_box.h"
#include "field_screen_effect.h"
#include "field_specials.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "pokedex.h"
#include "pokemon.h"
#include "save_location.h"
#include "script.h"
#include "sound.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "tv.h"
#include "window.h"
#include "constants/battle_frontier.h"
#include "constants/field_specials.h"
#include "constants/flags.h"
#include "constants/game_stat.h"
#include "constants/maps.h"
#include "constants/songs.h"
#include "constants/species.h"
#include "constants/tv.h"
#include "constants/vars.h"
#include "constants/weather.h"

#define NUM_PARTNER_TVSHOW_SLOTS (TV_SHOWS_COUNT - 1 - NUM_NORMAL_TVSHOW_SLOTS)

static void Task_HandleTvDebugMenu(u8 id);
static void RemoveTvDebugWindow(u8 index);
static void EndTvDebugTask(u8 id);

static void OpenFanMenu(u8 id);
static void Task_HandleFanMenu(u8 id);
static void GainFan(u8 id);
static void LoseFan(u8 id);
static void Task_WaitMessageDismiss(u8 id);
static void StartFanClub(u8 id);
static void ShowFanPoints(u8 id);
static void AdvanceFanClubTime(u8 id);
static void AwardEliteFourFanPoints(u8 id);
static void AwardSecretBaseFanPoints(u8 id);
static void AwardContestFanPoints(u8 id);
static void AwardTowerFanPoints(u8 id);

static void OpenTvMenu(u8 id);
static void Task_HandleTvMenu(u8 id);
static void TvAction_StartFlagOn(u8 id);
static void TvAction_SeenAll(u8 id);
static void TvAction_NotYetSeen(u8 id);
static void TvAction_ShowTvAndNewsData(u8 id);
static void Task_HandleShowTvAndNewsData(u8 id);
static void PrintTvAndNewsKinds(void);
static void TvAction_ClearAll(u8 id);
static void DebugCreateTVShow(u8 slot, u8 kind);
static void DebugCreatePokeNews(u8 slot, u8 kind);
static void TvAction_DataMax(u8 id);
static void TvAction_CreateTvShow(u8 id);
static void Task_CreateTvShow(u8 id);
static void TvAction_CreatePokeNews(u8 id);
static void Task_CreatePokeNews(u8 id);
static void TvAction_CheckRecordMix(u8 id);
static void Task_HandleRecordMixWatchFlags(u8 id);
static void PrintTvWatchFlags(u8 includeNews);
static void SetRecordMixTvWatchFlags(u8 active);

static void OpenRecordEditor(u8 id);
static void Task_HandleRecordEditor(u8 id);
static void PrintRecordValue(u8 recordId);

static void OpenOthersMenu(u8 id);
static void Task_HandleOthersMenu(u8 id);
static void SetTestLinkRecords(u8 id);
static void SetMaxAshGatherCount(u8 id);
static void OpenRegiDoors(u8 id);
static void EnableBrineyBoat(u8 id);
static void SetDadBattleReady(u8 id);
static void SetDadBattleDone(u8 id);
static void SetMaxBattlePoints(u8 id);
static void SetSootopolisEvents(u8 id);
static void OpenTicketMenu(u8 id);
static void Task_HandleTicketMenu(u8 id);

static void OpenOthers2Menu(u8 id);
static void Task_HandleOthers2Menu(u8 id);
static void SetMaxAbnormalWeatherSteps(u8 id);
static void GivePokedex(u8 id);
static void OpenPokemonNetworkCenter(u8 id);
static void ShowSlotMachineJackpots(u8 id);
static void Task_WaitCloseTvDebugPage(u8 id);
static void WarpToFarawayIsland(u8 id);
static void ShowScottState(u8 id);
static void OpenFrontierMenu(u8 id);
static void AddTowerLv50WinStreak(u8 id);
static void AddTowerOpenWinStreak(u8 id);

static void OpenOthers3Menu(u8 id);
static void Task_HandleOthers3Menu(u8 id);
static void ToggleForceShiny(u8 id);
static void ToggleEonTicketDistribution(u8 id);
static void FaintLeadMon(u8 id);
static void SetMysteryGiftFlag(u8 id);
static void CycleAlteringCaveEncounters(u8 id);
static void WarpToNavelRock(u8 id);
static void GiveFrontierPass(u8 id);
static void WarpToBirthIsland(u8 id);
static void CycleAbnormalWeatherLocation(u8 id);

static void OpenNewsDaysMenu(u8 id);
static void Task_HandleNewsDaysMenu(u8 id);
static void ShowNewsDays(u8 id);
static void PrintNewsDays(void);

static void OpenDexMenu(u8 id);
static void Task_HandleDexMenu(u8 id);
static void SetKantoDex(u8 id);
static void SetNationalDex(u8 id);
static void SetSpecialDexEntries(u8 id);
static void SetHoennDex(u8 id);

#define TV_DEBUG_WIN_BASE_BLOCK 8
#define TV_DEBUG_WIN_PALETTE    15

#define TV_DEBUG_WIN_X          (0 + 1)
#define TV_DEBUG_WIN_Y          (0 + 1)
#define TV_DEBUG_WIN_WIDTH      18
#define TV_DEBUG_WIN_HEIGHT     18
#define TV_DEBUG_WIN_NUM_TILES  (TV_DEBUG_WIN_WIDTH * TV_DEBUG_WIN_HEIGHT)

static const struct WindowTemplate sTvDebugWindowTemplate =
{
    .bg = 0,
    .tilemapLeft = TV_DEBUG_WIN_X,
    .tilemapTop = TV_DEBUG_WIN_Y,
    .width = TV_DEBUG_WIN_WIDTH,
    .height = TV_DEBUG_WIN_HEIGHT,
    .paletteNum = TV_DEBUG_WIN_PALETTE,
    .baseBlock = TV_DEBUG_WIN_BASE_BLOCK,
};

static u8 sTvDebugWindowId;

static const struct MenuAction sTvDebugMenuActions[] =
{
    {gDebugText_TvMenuFan,      {.void_u8 = OpenFanMenu}},
    {gDebugText_TvMenuTv,       {.void_u8 = OpenTvMenu}},
    {gDebugText_TvMenuRecords,  {.void_u8 = OpenRecordEditor}},
    {gDebugText_TvMenuOthers,   {.void_u8 = OpenOthersMenu}},
    {gDebugText_TvMenuOthers2,  {.void_u8 = OpenOthers2Menu}},
    {gDebugText_TvMenuOthers3,  {.void_u8 = OpenOthers3Menu}},
    {gDebugText_TvMenuNewsDays, {.void_u8 = OpenNewsDaysMenu}},
    {gDebugText_TvMenuPokedex,  {.void_u8 = OpenDexMenu}},
};
#define TV_DEBUG_MENU_COUNT ARRAY_COUNT(sTvDebugMenuActions)

void InitDebugTvMenu(void)
{
    CreateTask(Task_HandleTvDebugMenu, 8);

    sTvDebugWindowId = AddWindow(&sTvDebugWindowTemplate);

    DrawStdWindowFrame(sTvDebugWindowId, FALSE);

    PrintMenuTable(sTvDebugWindowId, TV_DEBUG_MENU_COUNT, sTvDebugMenuActions);
    InitMenuInUpperLeftCornerNormal(sTvDebugWindowId, TV_DEBUG_MENU_COUNT, 0);

    PutWindowTilemap(sTvDebugWindowId);
    CopyWindowToVram(sTvDebugWindowId, COPYWIN_FULL);
}

static void Task_HandleTvDebugMenu(u8 id)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    default:
        break;
    }

    gTasks[id].func = sTvDebugMenuActions[num].func.void_u8;
    return;
}

static void RemoveTvDebugWindow(u8 index)
{
    ClearStdWindowAndFrameToTransparent(index, TRUE);
    RemoveWindow(index);
    return;
}

// Free the window before calling this.
static void EndTvDebugTask(u8 id)
{
    DestroyTask(id);
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    return;
}

static const u8 *const sFanClubMemberNames[] =
{
    gDebugText_FanName1,
    gDebugText_FanName2,
    gDebugText_FanName3,
    gDebugText_FanName4,
    gDebugText_FanName5,
    gDebugText_FanName6,
    gDebugText_FanName7,
    gDebugText_FanName8,
};

static const struct MenuAction sFanMenuActions[] =
{
    {gDebugText_FanIncrease,      {.void_u8 = GainFan}},
    {gDebugText_FanDecrease,      {.void_u8 = LoseFan}},
    {gDebugText_FanStart,         {.void_u8 = StartFanClub}},
    {gDebugText_FanPoints,        {.void_u8 = ShowFanPoints}},
    {gDebugText_FanPointsDrake,   {.void_u8 = AwardEliteFourFanPoints}},
    {gDebugText_FanPointsBase,    {.void_u8 = AwardSecretBaseFanPoints}},
    {gDebugText_FanPointsContest, {.void_u8 = AwardContestFanPoints}},
    {gDebugText_FanPointsTower,   {.void_u8 = AwardTowerFanPoints}},
    {gDebugText_FanPlayTime,      {.void_u8 = AdvanceFanClubTime}},
};
#define FAN_MENU_COUNT ARRAY_COUNT(sFanMenuActions)

static void OpenFanMenu(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintMenuTable(sTvDebugWindowId, FAN_MENU_COUNT, sFanMenuActions);
    InitMenuInUpperLeftCornerNormal(sTvDebugWindowId, FAN_MENU_COUNT, 0);
    gTasks[id].func = Task_HandleFanMenu;
}

static void Task_HandleFanMenu(u8 id)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    default:
        break;
    }

    gTasks[id].func = sFanMenuActions[num].func.void_u8;
    return;
}

// Works even if the fan club hasn't started yet
static void GainFan(u8 id)
{
    StringCopy(gStringVar1, sFanClubMemberNames[PlayerGainRandomTrainerFan()]);
    ShowFieldMessage(gDebugText_FanGained);
    RemoveTvDebugWindow(sTvDebugWindowId);
    gTasks[id].func = Task_WaitMessageDismiss;
    return;
}

// Works even if the fan club hasn't started yet
static void LoseFan(u8 id)
{
    StringCopy(gStringVar1, sFanClubMemberNames[PlayerLoseRandomTrainerFan()]);
    ShowFieldMessage(gDebugText_FanLost);
    RemoveTvDebugWindow(sTvDebugWindowId);
    gTasks[id].func = Task_WaitMessageDismiss;
    return;
}

static void Task_WaitMessageDismiss(u8 id)
{
    if ((gMain.newKeys & A_BUTTON) || (gMain.newKeys & B_BUTTON))
    {
        HideFieldMessageBox();
        EndTvDebugTask(id);
    };

    return;
}

static void StartFanClub(u8 id)
{
    ResetFanClub();
    UpdateTrainerFanClubGameClear();
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;

}

static void ShowFanPoints(u8 id)
{
    ConvertIntToDecimalStringN(gStringVar1, (int)GET_TRAINER_FAN_CLUB_COUNTER, STR_CONV_MODE_LEFT_ALIGN, 2);
    ShowFieldMessage(gDebugText_FanPointsNow);
    RemoveTvDebugWindow(sTvDebugWindowId);
    gTasks[id].func = Task_WaitMessageDismiss;
    return;
}

static void AdvanceFanClubTime(u8 id)
{
    gSaveBlock2Ptr->playTimeHours += 6;
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void AwardEliteFourFanPoints(u8 id)
{
    TryGainNewFanFromCounter(FANCOUNTER_DEFEATED_DRAKE);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void AwardSecretBaseFanPoints(u8 id)
{
    TryGainNewFanFromCounter(FANCOUNTER_BATTLED_AT_BASE);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void AwardContestFanPoints(u8 id)
{
    TryGainNewFanFromCounter(FANCOUNTER_FINISHED_CONTEST);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void AwardTowerFanPoints(u8 id)
{
    TryGainNewFanFromCounter(FANCOUNTER_USED_BATTLE_TOWER);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static u8 sKindId;
static u8 sSlotId;
static u8 sDisplayMode;

static const u8 sTvShowKinds[] =
{
    TVSHOW_FAN_CLUB_LETTER,
    TVSHOW_RECENT_HAPPENINGS,
    TVSHOW_PKMN_FAN_CLUB_OPINIONS,
    TVSHOW_MASS_OUTBREAK,
    TVSHOW_POKEMON_TODAY_CAUGHT,
    TVSHOW_BRAVO_TRAINER_POKEMON_PROFILE,
    TVSHOW_SMART_SHOPPER,
    TVSHOW_BRAVO_TRAINER_BATTLE_TOWER_PROFILE,
    TVSHOW_NAME_RATER_SHOW,
    TVSHOW_POKEMON_TODAY_FAILED,
    TVSHOW_FISHING_ADVICE,
    TVSHOW_WORLD_OF_MASTERS,
    TVSHOW_BATTLE_UPDATE,
    TVSHOW_TREASURE_INVESTIGATORS,
    TVSHOW_3_CHEERS_FOR_POKEBLOCKS,
    TVSHOW_FIND_THAT_GAMER,
    TVSHOW_CONTEST_LIVE_UPDATES,
    TVSHOW_LOTTO_WINNER,
    TVSHOW_BREAKING_NEWS,
    TVSHOW_FRONTIER,
    TVSHOW_CUTIES,
    TVSHOW_TRAINER_FAN_CLUB,
    TVSHOW_FAN_CLUB_SPECIAL,
    TVSHOW_SAFARI_FAN_CLUB,
    TVSHOW_TREND_WATCHER,
    TVSHOW_SECRET_BASE_SECRETS,
    TVSHOW_SECRET_BASE_VISIT,
    TVSHOW_BATTLE_SEMINAR,
    TVSHOW_TODAYS_RIVAL_TRAINER,
    TVSHOW_NUMBER_ONE
};
#define TV_SHOW_KIND_COUNT ARRAY_COUNT(sTvShowKinds)

static const u8 *const sTvShowNames[] =
{
    gDebugText_TvShow01,
    gDebugText_TvShow02,
    gDebugText_TvShow03,
    gDebugText_TvShow04,
    gDebugText_TvShow05,
    gDebugText_TvShow06,
    gDebugText_TvShow07,
    gDebugText_TvShow08,
    gDebugText_TvShow09,
    gDebugText_TvShow10,
    gDebugText_TvShow11,
    gDebugText_TvShow12,
    gDebugText_TvShow13,
    gDebugText_TvShow14,
    gDebugText_TvShow15,
    gDebugText_TvShow16,
    gDebugText_TvShow17,
    gDebugText_TvShow18,
    gDebugText_TvShow19,
    gDebugText_TvShow20,
    gDebugText_TvShow21,
    gDebugText_TvShow22,
    gDebugText_TvShow23,
    gDebugText_TvShow24,
    gDebugText_TvShow25,
    gDebugText_TvShow26,
    gDebugText_TvShow27,
    gDebugText_TvShow28,
    gDebugText_TvShow29,
    gDebugText_TvShow30
};

static const u8 sPokeNewsKinds[] =
{
    POKENEWS_SLATEPORT,
    POKENEWS_GAME_CORNER,
    POKENEWS_LILYCOVE,
    POKENEWS_BLENDMASTER,
};
#define POKE_NEWS_KIND_COUNT ARRAY_COUNT(sPokeNewsKinds)

static const u8 *const sPokeNewsNames[] =
{
    gDebugText_PokeNews1,
    gDebugText_PokeNews2,
    gDebugText_PokeNews3,
    gDebugText_PokeNews4,
};

static const struct MenuAction sTvMenuActions[] =
{
    {gDebugText_TvStart,          {.void_u8 = TvAction_StartFlagOn}},
    {gDebugText_TvSeenAll,        {.void_u8 = TvAction_SeenAll}},
    {gDebugText_TvNotSeen,        {.void_u8 = TvAction_NotYetSeen}},
    {gDebugText_TvCheckRecordMix, {.void_u8 = TvAction_CheckRecordMix}},
    {gDebugText_TvShowData,       {.void_u8 = TvAction_ShowTvAndNewsData}},
    {gDebugText_TvDataMax,        {.void_u8 = TvAction_DataMax}},
    {gDebugText_TvClearAll,       {.void_u8 = TvAction_ClearAll}},
    {gDebugText_TvCreate,         {.void_u8 = TvAction_CreateTvShow}},
    {gDebugText_TvCreateNews,     {.void_u8 = TvAction_CreatePokeNews}},
};
#define TV_MENU_COUNT ARRAY_COUNT(sTvMenuActions)

// Where each slot machine's jackpot setting is printed
const u8 gDebugSlotMachinePositions[12][2] =
{
    {1, 2},
    {1, 4},
    {1, 6},
    {3, 2},
    {3, 4},
    {3, 6},
    {5, 2},
    {5, 4},
    {5, 6},
    {7, 2},
    {7, 4},
    {7, 6},
};

static void OpenTvMenu(u8 id)
{
    sDisplayMode = 0;
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintMenuTable(sTvDebugWindowId, TV_MENU_COUNT, sTvMenuActions);
    InitMenuInUpperLeftCornerNormal(sTvDebugWindowId, TV_MENU_COUNT, 0);
    gTasks[id].func = Task_HandleTvMenu;
}

static void Task_HandleTvMenu(u8 id)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    default:
        break;
    }

    gTasks[id].func = sTvMenuActions[num].func.void_u8;
    return;
}

static void TvAction_SeenAll(u8 id)
{
    u8 i;

    for (i = 0; i < TV_SHOWS_COUNT - 1; i++)
    {
        gSaveBlock1Ptr->tvShows[i].common.active = FALSE;
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void TvAction_NotYetSeen(u8 id)
{
    u8 i;

    for (i = 0; i < TV_SHOWS_COUNT - 1; i++)
    {
        if (gSaveBlock1Ptr->tvShows[i].common.kind != TVSHOW_OFF_AIR)
        {
            gSaveBlock1Ptr->tvShows[i].common.active = TRUE;
        }
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void TvAction_StartFlagOn(u8 id)
{
    FlagSet(FLAG_SYS_TV_START);
    FlagSet(FLAG_VISITED_MAUVILLE_CITY);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void TvAction_ShowTvAndNewsData(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintTvAndNewsKinds();
    gTasks[id].func = Task_HandleShowTvAndNewsData;
    return;
}

static void Task_HandleShowTvAndNewsData(u8 id)
{
    // Show whether each TV show and news can be watched
    if (gMain.newKeys & DPAD_RIGHT)
    {
        FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
        PrintTvWatchFlags(1);
    }

    // Show each TV show and news kind
    if (gMain.newKeys & DPAD_LEFT)
    {
        FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
        PrintTvAndNewsKinds();
    }

    if ((gMain.newKeys & A_BUTTON) || (gMain.newKeys & B_BUTTON))
    {
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
    };

    return;
}

static void PrintTvAndNewsKinds(void)
{
    u8 line = 0;
    u8 column = 0;
    u8 i;

    gStringVar1[0] = EOS;

    // TV shows
    for (i = 0; i < NUM_NORMAL_TVSHOW_SLOTS; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, (int)gSaveBlock1Ptr->tvShows[i].common.kind, STR_CONV_MODE_LEADING_ZEROS, 2);

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1,
                                    i * 24, 0, 0, NULL);
    }

    for (i = NUM_NORMAL_TVSHOW_SLOTS; i < TV_SHOWS_COUNT - 1; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, (int)gSaveBlock1Ptr->tvShows[i].common.kind, STR_CONV_MODE_LEADING_ZEROS, 2);

        if (i == NUM_NORMAL_TVSHOW_SLOTS)
        {
            line = 2;
            column = 0;
        }
        else if (i == 10)
        {
            line = 3;
            column = 0;
        }
        else if (i == 15)
        {
            line = 4;
            column = 0;
        }
        else if (i == 20)
        {
            line = 5;
            column = 0;
        }

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1,
                                    column * 24, line * 16, 0, NULL);

        column++;
    }

    // News
    for (i = 0; i < POKE_NEWS_COUNT; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, (int)gSaveBlock1Ptr->pokeNews[i].kind, STR_CONV_MODE_LEADING_ZEROS, 2);

        if (i == 0)
        {
            line = 6;
            column = 0;
        }
        else if (i == 6)
        {
            line = 7;
            column = 0;
        }
        else if (i == 12)
        {
            line = 8;
            column = 0;
        }
        else if (i == 18)
        {
            line = 9;
            column = 0;
        }

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1,
                                    column * 24, line * 16, 0, NULL);

        column++;
    }

    return;
}

static void TvAction_ClearAll(u8 id)
{
    ClearTVShowData();
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

// Creates a TV show of the chosen kind.
// Only the ID and names come from the save; everything else is set to 1.
static void TvAction_CreateTvShow(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    sKindId = 0;
    sSlotId = 0;
    ShowFieldMessage(gDebugText_TvCreateHelp);

    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gDebugText_TvType, 0, 0, 0, NULL);
    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gDebugText_TvCreatedAt, 0, 32, 0, NULL);

    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, sTvShowNames[0], 0, 16, 0, NULL);

    ConvertIntToDecimalStringN(gStringVar1, 0, STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1, 0, 48, 0, NULL);

    gTasks[id].func = Task_CreateTvShow;
}

static void Task_CreateTvShow(u8 id)
{
    bool8 changed = FALSE;

    // Change the slot
    if (JOY_REPEAT(DPAD_UP))
    {
        sSlotId++;
        if (sSlotId == TV_SHOWS_COUNT - 1)
        {
            sSlotId = 0;
        }
        PlaySE(SE_SELECT);
        changed = TRUE;
    };

    if (JOY_REPEAT(DPAD_DOWN))
    {
        if (sSlotId == 0)
        {
            sSlotId = TV_SHOWS_COUNT - 1;
        }
        sSlotId--;
        PlaySE(SE_SELECT);
        changed = TRUE;
    };

    // Change the kind
    if (JOY_REPEAT(DPAD_RIGHT))
    {
        sKindId++;
        if (sKindId == TV_SHOW_KIND_COUNT)
        {
            sKindId = 0;
        }
        PlaySE(SE_SELECT);
        changed = TRUE;
    };

    if (JOY_REPEAT(DPAD_LEFT))
    {
        if (sKindId == 0)
        {
            sKindId = TV_SHOW_KIND_COUNT;
        }
        sKindId--;
        PlaySE(SE_SELECT);
        changed = TRUE;
    };

    if (changed)
    {
        FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 16,
                            8 * TV_DEBUG_WIN_WIDTH, 8 * (TV_DEBUG_WIN_HEIGHT - 3));

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gDebugText_TvCreatedAt,
                                    0, 32, 0, NULL);

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, sTvShowNames[sKindId],
                                    0, 16, 0, NULL);

        ConvertIntToDecimalStringN(gStringVar1, (int)sSlotId, STR_CONV_MODE_LEADING_ZEROS, 2);
        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1, 0, 48, 0, NULL);
    }

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_PIN);
        DebugCreateTVShow(sSlotId, sTvShowKinds[sKindId]);
    };

    if (JOY_NEW(START_BUTTON) || JOY_NEW(B_BUTTON))
    {
        CompactTVShowArray(gSaveBlock1Ptr->tvShows);
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    }

    return;
}

static void DebugCreateTVShow(u8 slot, u8 kind)
{
    u8 i, group, leadMonId;

    leadMonId = GetLeadMonIndex();

    gSaveBlock1Ptr->tvShows[slot].common.kind = kind;
    gSaveBlock1Ptr->tvShows[slot].common.active = TRUE;

    for (i = 0; i < 34; i++)
    {
        gSaveBlock1Ptr->tvShows[slot].commonInit.data[i] = 1;
    }

    group = GetTVGroupByShowId(kind);

    switch (group)
    {
        case TVGROUP_NORMAL:
        case TVGROUP_OUTBREAK:
            StorePlayerIdInNormalShow(&gSaveBlock1Ptr->tvShows[slot]);
            break;
        case TVGROUP_RECORD_MIX:
            StorePlayerIdInRecordMixShow(&gSaveBlock1Ptr->tvShows[slot]);
            break;
    }

    switch (kind)
    {
        case TVSHOW_FAN_CLUB_LETTER:
        case TVSHOW_RECENT_HAPPENINGS:
            gSaveBlock1Ptr->tvShows[slot].fanclubLetter.species = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].fanclubLetter.playerName, gSaveBlock2Ptr->playerName);
            break;
        case TVSHOW_PKMN_FAN_CLUB_OPINIONS:
            gSaveBlock1Ptr->tvShows[slot].fanclubOpinions.species = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].fanclubOpinions.playerName, gSaveBlock2Ptr->playerName);
            GetMonData(&gPlayerParty[leadMonId], MON_DATA_NICKNAME,
                       gSaveBlock1Ptr->tvShows[slot].fanclubOpinions.nickname);
            break;
        case TVSHOW_DUMMY:
            break;
        case TVSHOW_NAME_RATER_SHOW:
            gSaveBlock1Ptr->tvShows[slot].nameRaterShow.species = 1;
            gSaveBlock1Ptr->tvShows[slot].nameRaterShow.randomSpecies = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].nameRaterShow.trainerName, gSaveBlock2Ptr->playerName);
            GetMonData(&gPlayerParty[leadMonId], MON_DATA_NICKNAME,
                       gSaveBlock1Ptr->tvShows[slot].nameRaterShow.pokemonName);
            break;
        case TVSHOW_BRAVO_TRAINER_POKEMON_PROFILE:
            gSaveBlock1Ptr->tvShows[slot].bravoTrainer.species = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].bravoTrainer.playerName, gSaveBlock2Ptr->playerName);
            GetMonData(&gPlayerParty[leadMonId], MON_DATA_NICKNAME,
                       gSaveBlock1Ptr->tvShows[slot].bravoTrainer.pokemonNickname);
            break;
        case TVSHOW_BRAVO_TRAINER_BATTLE_TOWER_PROFILE:
            gSaveBlock1Ptr->tvShows[slot].bravoTrainerTower.species = 1;
            gSaveBlock1Ptr->tvShows[slot].bravoTrainerTower.defeatedSpecies = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].bravoTrainerTower.playerName, gSaveBlock2Ptr->playerName);
            StringCopy(gSaveBlock1Ptr->tvShows[slot].bravoTrainerTower.opponentName, gSaveBlock2Ptr->playerName);
            break;
        case TVSHOW_MASS_OUTBREAK:
            gSaveBlock1Ptr->tvShows[slot].massOutbreak.species = 1;
            gSaveBlock1Ptr->tvShows[slot].massOutbreak.daysBeforeOutbreak = 1;
            break;
        case TVSHOW_POKEMON_TODAY_CAUGHT:
            gSaveBlock1Ptr->tvShows[slot].pokemonToday.species = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].pokemonToday.playerName, gSaveBlock2Ptr->playerName);
            GetMonData(&gPlayerParty[leadMonId], MON_DATA_NICKNAME,
                       gSaveBlock1Ptr->tvShows[slot].pokemonToday.nickname);
            break;
        case TVSHOW_SMART_SHOPPER:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].smartshopperShow.playerName, gSaveBlock2Ptr->playerName);
            break;
        case TVSHOW_POKEMON_TODAY_FAILED:
            gSaveBlock1Ptr->tvShows[slot].pokemonTodayFailed.species = 1;
            gSaveBlock1Ptr->tvShows[slot].pokemonTodayFailed.species2 = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].pokemonTodayFailed.playerName, gSaveBlock2Ptr->playerName);
            break;
        case TVSHOW_FISHING_ADVICE:
            gSaveBlock1Ptr->tvShows[slot].pokemonAngler.species = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].pokemonAngler.playerName, gSaveBlock2Ptr->playerName);
            break;
        case TVSHOW_WORLD_OF_MASTERS:
            gSaveBlock1Ptr->tvShows[slot].worldOfMasters.caughtPoke = 1;
            gSaveBlock1Ptr->tvShows[slot].worldOfMasters.species = 1;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].worldOfMasters.playerName, gSaveBlock2Ptr->playerName);
            break;
        case TVSHOW_CONTEST_LIVE_UPDATES:
            gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.category = 2;
            gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.winningSpecies = 20;

            gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.losingSpecies = 3;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.losingTrainerName, gText_EggNickname);

            gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.move = 8;
            gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.loserAppealFlag = 4;
            gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.round1Placing = 3;
            gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.round2Placing = 2;
            gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.winnerAppealFlag = 128;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].contestLiveUpdates.winningTrainerName, gSaveBlock2Ptr->playerName);
            break;
        case TVSHOW_BATTLE_UPDATE:
            gSaveBlock1Ptr->tvShows[slot].battleUpdate.battleType = 0; // Single
            StringCopy(gSaveBlock1Ptr->tvShows[slot].battleUpdate.playerName, gText_EggNickname);
            StringCopy(gSaveBlock1Ptr->tvShows[slot].battleUpdate.linkOpponentName, gText_ProfBirchMatchCallName);

            gSaveBlock1Ptr->tvShows[slot].battleUpdate.speciesPlayer = 3;
            gSaveBlock1Ptr->tvShows[slot].battleUpdate.move = 5;
            gSaveBlock1Ptr->tvShows[slot].battleUpdate.speciesOpponent = 150;
            break;
        case TVSHOW_TREASURE_INVESTIGATORS:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].treasureInvestigators.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].treasureInvestigators.item = 4;
            gSaveBlock1Ptr->tvShows[slot].treasureInvestigators.location = 8;
            break;
        case TVSHOW_3_CHEERS_FOR_POKEBLOCKS:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].threeCheers.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].threeCheers.sheen = 22;
            gSaveBlock1Ptr->tvShows[slot].threeCheers.flavor = 0;
            StringCopy(gSaveBlock1Ptr->tvShows[slot].threeCheers.worstBlenderName, gText_ProfBirchMatchCallName);
            break;
        case TVSHOW_FIND_THAT_GAMER:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].findThatGamer.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].findThatGamer.whichGame = 0;
            gSaveBlock1Ptr->tvShows[slot].findThatGamer.won = FALSE;
            gSaveBlock1Ptr->tvShows[slot].findThatGamer.nCoins = 200;
            break;
        case TVSHOW_LOTTO_WINNER:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].lottoWinner.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].lottoWinner.whichPrize = 0;
            gSaveBlock1Ptr->tvShows[slot].lottoWinner.item = 4;
            break;
        case TVSHOW_BREAKING_NEWS:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].breakingNews.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].breakingNews.outcome = 0;
            gSaveBlock1Ptr->tvShows[slot].breakingNews.lastOpponentSpecies = 111;
            gSaveBlock1Ptr->tvShows[slot].breakingNews.location = 20;
            gSaveBlock1Ptr->tvShows[slot].breakingNews.poke1Species = 110;
            gSaveBlock1Ptr->tvShows[slot].breakingNews.balls = 1;
            gSaveBlock1Ptr->tvShows[slot].breakingNews.caughtMonBall = 3;
            break;
        case TVSHOW_FRONTIER:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].frontier.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].frontier.winStreak = 20;
            gSaveBlock1Ptr->tvShows[slot].frontier.facilityAndMode = 1;
            gSaveBlock1Ptr->tvShows[slot].frontier.species1 = 3;
            gSaveBlock1Ptr->tvShows[slot].frontier.species2 = 4;
            gSaveBlock1Ptr->tvShows[slot].frontier.species3 = 5;
            break;
        case TVSHOW_CUTIES:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].cuties.playerName, gText_EggNickname);
            StringCopy(gSaveBlock1Ptr->tvShows[slot].cuties.nickname, gText_ExpandedPlaceholder_Emerald);
            gSaveBlock1Ptr->tvShows[slot].cuties.nRibbons = 20;
            break;
        case TVSHOW_TRAINER_FAN_CLUB:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].trainerFanClub.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].trainerFanClub.words[0] = gSaveBlock1Ptr->easyChatProfile[0];
            gSaveBlock1Ptr->tvShows[slot].trainerFanClub.words[1] = gSaveBlock1Ptr->easyChatProfile[1];
            break;
        case TVSHOW_FAN_CLUB_SPECIAL:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].fanClubSpecial.playerName, gText_EggNickname);
            StringCopy(gSaveBlock1Ptr->tvShows[slot].fanClubSpecial.idolName, gText_ProfBirchMatchCallName);
            gSaveBlock1Ptr->tvShows[slot].fanClubSpecial.words[0] = gSaveBlock1Ptr->easyChatProfile[0];
            gSaveBlock1Ptr->tvShows[slot].fanClubSpecial.score = 90;
            break;
        case TVSHOW_SAFARI_FAN_CLUB:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].safariFanClub.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].safariFanClub.pokeblocksUsed = 15;
            gSaveBlock1Ptr->tvShows[slot].safariFanClub.monsCaught = 20;
            break;
        case TVSHOW_TREND_WATCHER:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].trendWatcher.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].trendWatcher.words[0] = gSaveBlock1Ptr->easyChatProfile[0];
            gSaveBlock1Ptr->tvShows[slot].trendWatcher.words[1] = gSaveBlock1Ptr->easyChatProfile[1];
            break;
        case TVSHOW_SECRET_BASE_SECRETS:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].secretBaseSecrets.playerName, gText_EggNickname);
            StringCopy(gSaveBlock1Ptr->tvShows[slot].secretBaseSecrets.baseOwnersName, gText_ProfBirchMatchCallName);
            gSaveBlock1Ptr->tvShows[slot].secretBaseSecrets.stepsInBase = 150;
            break;
        case TVSHOW_SECRET_BASE_VISIT:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].secretBaseVisit.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].secretBaseVisit.numDecorations = 1;
            gSaveBlock1Ptr->tvShows[slot].secretBaseVisit.decorations[0] = 4;
            gSaveBlock1Ptr->tvShows[slot].secretBaseVisit.species = 7;
            gSaveBlock1Ptr->tvShows[slot].secretBaseVisit.move = 8;
            break;
        case TVSHOW_BATTLE_SEMINAR:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].battleSeminar.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].battleSeminar.foeSpecies = 13;
            gSaveBlock1Ptr->tvShows[slot].battleSeminar.move = 14;
            gSaveBlock1Ptr->tvShows[slot].battleSeminar.species = 151;
            gSaveBlock1Ptr->tvShows[slot].battleSeminar.nOtherMoves = 1;
            gSaveBlock1Ptr->tvShows[slot].battleSeminar.otherMoves[0] = 9;
            gSaveBlock1Ptr->tvShows[slot].battleSeminar.betterMove = 7;
            break;
        case TVSHOW_TODAYS_RIVAL_TRAINER:
            StringCopy(gSaveBlock1Ptr->tvShows[slot].rivalTrainer.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].rivalTrainer.dexCount = 40;
            gSaveBlock1Ptr->tvShows[slot].rivalTrainer.location = 8;
            gSaveBlock1Ptr->tvShows[slot].rivalTrainer.badgeCount = 0;
            break;
        case TVSHOW_NUMBER_ONE:
            // Written with the World of Masters layout
            StringCopy(gSaveBlock1Ptr->tvShows[slot].worldOfMasters.playerName, gText_EggNickname);
            gSaveBlock1Ptr->tvShows[slot].worldOfMasters.species = 39;
            gSaveBlock1Ptr->tvShows[slot].worldOfMasters.location = 3;
            gSaveBlock1Ptr->tvShows[slot].worldOfMasters.steps = 100;
            gSaveBlock1Ptr->tvShows[slot].worldOfMasters.numPokeCaught = 1;
            break;
    }

    return;
}

static void DebugCreatePokeNews(u8 slot, u8 kind)
{
    gSaveBlock1Ptr->pokeNews[slot].kind = kind;
    gSaveBlock1Ptr->pokeNews[slot].state = POKENEWS_STATE_UPCOMING;
    gSaveBlock1Ptr->pokeNews[slot].dayCountdown = POKENEWS_COUNTDOWN;
    return;
}

static void TvAction_DataMax(u8 id)
{
    u8 i, j;

    for (j = 0, i = 0; i < TV_SHOWS_COUNT - 1; i++)
    {
        if (gSaveBlock1Ptr->tvShows[i].common.kind == TVSHOW_OFF_AIR)
        {

            if (j == TV_SHOW_KIND_COUNT)
            {
                j = 0;
            }

            DebugCreateTVShow(i, sTvShowKinds[j]);
            gSaveBlock1Ptr->tvShows[i].common.active = FALSE;
            j++;
        }
    }

    for (j = 0, i = 0; i < POKE_NEWS_COUNT; i++)
    {
        if (gSaveBlock1Ptr->pokeNews[i].kind == POKENEWS_NONE)
        {

            if (j == POKE_NEWS_KIND_COUNT)
            {
                j = 0;
            }

            DebugCreatePokeNews(i, sPokeNewsKinds[j]);
            j++;
        }
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void TvAction_CreatePokeNews(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    sKindId = 0;
    ShowFieldMessage(gDebugText_TvCreateHelp);

    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gDebugText_TvType, 0, 0, 0, NULL);
    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gDebugText_TvCreatedAt, 0, 32, 0, NULL);

    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, sPokeNewsNames[0], 0, 16, 0, NULL);

    ConvertIntToDecimalStringN(gStringVar1, 0, STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1, 0, 48, 0, NULL);

    gTasks[id].func = Task_CreatePokeNews;
}

static void Task_CreatePokeNews(u8 id)
{
    bool8 changed = FALSE;

    // Change the slot
    if (JOY_REPEAT(DPAD_UP))
    {
        sSlotId++;
        if (sSlotId == POKE_NEWS_COUNT)
        {
            sSlotId = 0;
        }
        PlaySE(SE_SELECT);
        changed = TRUE;
    };

    if (JOY_REPEAT(DPAD_DOWN))
    {
        if (sSlotId == 0)
        {
            sSlotId = POKE_NEWS_COUNT;
        }
        sSlotId--;
        PlaySE(SE_SELECT);
        changed = TRUE;
    };

    // Change the kind
    if (JOY_REPEAT(DPAD_RIGHT))
    {
        sKindId++;
        if (sKindId == POKE_NEWS_KIND_COUNT)
        {
            sKindId = 0;
        }
        PlaySE(SE_SELECT);
        changed = TRUE;
    };

    if (JOY_REPEAT(DPAD_LEFT))
    {
        if (sKindId == 0)
        {
            sKindId = POKE_NEWS_KIND_COUNT;
        }
        sKindId--;
        PlaySE(SE_SELECT);
        changed = TRUE;
    };

    if (changed)
    {
        FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 16,
                            8 * TV_DEBUG_WIN_WIDTH, 8 * (TV_DEBUG_WIN_HEIGHT - 3));

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gDebugText_TvCreatedAt,
                                    0, 32, 0, NULL);

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, sPokeNewsNames[sKindId],
                                    0, 16, 0, NULL);

        ConvertIntToDecimalStringN(gStringVar1, (int)sSlotId, STR_CONV_MODE_LEADING_ZEROS, 2);
        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1, 0, 48, 0, NULL);
    }

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_PIN);
        DebugCreatePokeNews(sSlotId, sPokeNewsKinds[sKindId]);
    };

    if (JOY_NEW(START_BUTTON) || JOY_NEW(B_BUTTON))
    {
        CompactPokeNews();
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    }

    return;
}

// Choose whether the record mix shows can be watched
static void TvAction_CheckRecordMix(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    PrintTvWatchFlags(0);

    ShowFieldMessage(gDebugText_TvRecordMixHelp);

    gTasks[id].func = Task_HandleRecordMixWatchFlags;
}

static void SetRecordMixTvWatchFlags(u8 active)
{
    u8 i;

    for (i = 0; i < TV_SHOWS_COUNT - 1; i++)
    {
        if (TVGROUP_RECORD_MIX_START <= gSaveBlock1Ptr->tvShows[i].common.kind
         && gSaveBlock1Ptr->tvShows[i].common.kind <= TVGROUP_RECORD_MIX_END)
        {
            gSaveBlock1Ptr->tvShows[i].common.active = active;
        }
    }
}

static void Task_HandleRecordMixWatchFlags(u8 id)
{
    // Not yet watched
    if (gMain.newKeys & A_BUTTON)
    {
        SetRecordMixTvWatchFlags(TRUE);
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
    };

    // Already watched, so it gets mixed
    if (gMain.newKeys & R_BUTTON)
    {
        SetRecordMixTvWatchFlags(FALSE);
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
    };

    if (gMain.newKeys & B_BUTTON)
    {
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
    };

    return;
}

static void PrintTvWatchFlags(u8 includeNews)
{
    u8 i;

    // TV shows
    for (i = 0; i < NUM_NORMAL_TVSHOW_SLOTS; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, (int)gSaveBlock1Ptr->tvShows[i].common.active, STR_CONV_MODE_LEADING_ZEROS, 2);
        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1,
                                    i * 24, 0, 0, NULL);
    }

    for (i = NUM_NORMAL_TVSHOW_SLOTS; i < NUM_PARTNER_TVSHOW_SLOTS; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, (int)gSaveBlock1Ptr->tvShows[i].common.active, STR_CONV_MODE_LEADING_ZEROS, 2);
        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1,
                                    (i % 5) * 24, (i / 5 + 1) * 16, 0, NULL);
    }

    if (includeNews == 0)
    {
        return;
    }

    // News
    for (i = 0; i < POKE_NEWS_COUNT; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, (int)gSaveBlock1Ptr->pokeNews[i].state, STR_CONV_MODE_LEADING_ZEROS, 2);
        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1,
                                    (i % 6) * 24, (i / 6 + 6) * 16, 0, NULL);
    }

    return;
}

static EWRAM_DATA u8 sRecordId = 0;

static const u8 *const sRecordNames[] =
{
    gDebugText_RecordReports,
    gDebugText_RecordTotalTime,
    gDebugText_RecordTrends,
    gDebugText_RecordPlantedBerries,
    gDebugText_RecordBikeTrades,
    gDebugText_RecordSteps,
    gDebugText_RecordTvInterviews,
    gDebugText_RecordTotalBattles,
    gDebugText_RecordWildBattles,
    gDebugText_RecordTrainerBattles,
    gDebugText_RecordEnteredHof,
    gDebugText_RecordPokemonCaptures,
    gDebugText_RecordFishingCaptures,
    gDebugText_RecordHatchedEggs,
    gDebugText_RecordEvolvedPokemon,
    gDebugText_RecordUsedPokemonCenter,
    gDebugText_RecordRestedAtHome,
    gDebugText_RecordEnteredSafari,
    gDebugText_RecordUsedCut,
    gDebugText_RecordUsedRockSmash,
    gDebugText_RecordMovedBase,
    gDebugText_RecordPokemonTrades,
    gDebugText_RecordLinkBattles,
    gDebugText_RecordLinkBattleWins,
    gDebugText_RecordLinkBattleLosses,
    gDebugText_RecordLinkBattleDraws,
    gDebugText_RecordUsedSplash,
    gDebugText_RecordUsedStruggle,
    gDebugText_RecordSlotJackpots,
    gDebugText_RecordConsecutiveRouletteWins,
    gDebugText_RecordEnteredBattleTower,
    gDebugText_RecordBattleTowerWins,
    gDebugText_RecordBattleTowerStreak,
    gDebugText_RecordMadePokeblocks,
    gDebugText_RecordMadePokeblocksWithFriends,
    gDebugText_RecordWonLinkContest,
    gDebugText_RecordEnteredContest,
    gDebugText_RecordWonContest,
    gDebugText_RecordShopped,
    gDebugText_RecordUsedItemfinder,
    gDebugText_RecordGotRainedOn,
    gDebugText_RecordCheckedPokedex,
    gDebugText_RecordReceivedRibbons,
    gDebugText_RecordJumpedDownLedges,
    gDebugText_RecordWatchedTv,
    gDebugText_RecordCheckedClock,
    gDebugText_RecordWonLottery,
    gDebugText_RecordUsedDaycare,
    gDebugText_RecordRodeCableCar,
    gDebugText_RecordEnteredHotSprings,
    gDebugText_RecordUnionBattle,
    gDebugText_RecordBerryCrush,
};

static void OpenRecordEditor(u8 id)
{
    sRecordId = 0;

    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, sRecordNames[sRecordId],
                                0, 0, 0, NULL);

    PrintRecordValue(sRecordId);

    gTasks[id].func = Task_HandleRecordEditor;
}

static void Task_HandleRecordEditor(u8 id)
{
    u8 changed = 0;

    // Change the record
    if ((gMain.newAndRepeatedKeys & DPAD_UP) || (gMain.newAndRepeatedKeys & DPAD_RIGHT))
    {
        sRecordId++;
        if (sRecordId == NUM_USED_GAME_STATS)
        {
            sRecordId = 0;
        }
        PlaySE(SE_SELECT);
        changed = 1;
    };

    // Change the record
    if ((gMain.newAndRepeatedKeys & DPAD_DOWN) || (gMain.newAndRepeatedKeys & DPAD_LEFT))
    {
        if (sRecordId == 0)
        {
            sRecordId = NUM_USED_GAME_STATS;
        }
        sRecordId--;
        PlaySE(SE_SELECT);
        changed = 1;
    };

    // Increment the selected record
    if (gMain.newAndRepeatedKeys & A_BUTTON)
    {
        IncrementGameStat(sRecordId);
        PlaySE(SE_SELECT);
        changed = 1;
    }

    if (changed)
    {
        FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, sRecordNames[sRecordId],
                                    0, 0, 0, NULL);

        PrintRecordValue(sRecordId);
    }

    if (gMain.newKeys & B_BUTTON)
    {
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    };

    return;
}

static void PrintRecordValue(u8 recordId)
{
    ConvertIntToDecimalString(0, GetGameStat(recordId));
    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1, 0, 16, 0, NULL);
    return;
}

static const struct MenuAction sOthersMenuActions[] =
{
    {gDebugText_OthersBlank1,     {.void_u8 = SetTestLinkRecords}},
    {gDebugText_OthersAsh,        {.void_u8 = SetMaxAshGatherCount}},
    {gDebugText_OthersBlank2,     {.void_u8 = OpenRegiDoors}},
    {gDebugText_OthersBriney,     {.void_u8 = EnableBrineyBoat}},
    {gDebugText_OthersDad,        {.void_u8 = SetDadBattleReady}},
    {gDebugText_OthersDadAfter,   {.void_u8 = SetDadBattleDone}},
    {gDebugText_OthersBp,         {.void_u8 = SetMaxBattlePoints}},
    {gDebugText_OthersSootopolis, {.void_u8 = SetSootopolisEvents}},
    {gDebugText_OthersTicket,     {.void_u8 = OpenTicketMenu}},
};
#define OTHERS_MENU_COUNT ARRAY_COUNT(sOthersMenuActions)

static const u8 *const sTicketNames[] =
{
    gDebugText_TicketEon,
    gDebugText_TicketMystic,
    gDebugText_TicketAurora,
    gDebugText_TicketOldSeaMap,
};
#define TICKET_COUNT ARRAY_COUNT(sTicketNames)

static void OpenOthersMenu(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintMenuTable(sTvDebugWindowId, OTHERS_MENU_COUNT, sOthersMenuActions);
    InitMenuInUpperLeftCornerNormal(sTvDebugWindowId, OTHERS_MENU_COUNT, 0);
    gTasks[id].func = Task_HandleOthersMenu;
}

static void Task_HandleOthersMenu(u8 id)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    default:
        break;
    }

    gTasks[id].func = sOthersMenuActions[num].func.void_u8;
    return;
}

static void SetTestLinkRecords(u8 id)
{
    DebugSetTestLinkBattleRecords();
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetMaxAshGatherCount(u8 id)
{
    VarSet(VAR_ASH_GATHER_COUNT, 9999);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void OpenRegiDoors(u8 id)
{
    FlagSet(FLAG_REGI_DOORS_OPENED);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void EnableBrineyBoat(u8 id)
{
    FlagClear(FLAG_HIDE_BRINEYS_HOUSE_MR_BRINEY);
    VarSet(VAR_BRINEY_HOUSE_STATE, 1);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetDadBattleReady(u8 id)
{
    // Has 4 badges
    VarSet(VAR_PETALBURG_GYM_STATE, 6);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetDadBattleDone(u8 id)
{
    VarSet(VAR_PETALBURG_GYM_STATE, 7);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetMaxBattlePoints(u8 id)
{
    gSaveBlock2Ptr->frontier.battlePoints = 9999;
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetSootopolisEvents(u8 id)
{
    FlagSet(FLAG_KYOGRE_ESCAPED_SEAFLOOR_CAVERN);
    FlagSet(FLAG_UNUSED_RS_LEGENDARY_BATTLE_DONE);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void OpenTicketMenu(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    sKindId = 0;
    sSlotId = 0;

    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, sTicketNames[0], 0, 16, 0, NULL);

    gTasks[id].func = Task_HandleTicketMenu;
}

static void Task_HandleTicketMenu(u8 id)
{
    u8 changed = 0;

    if (gMain.newAndRepeatedKeys & DPAD_UP)
    {
        sSlotId++;
        if (sSlotId == TICKET_COUNT)
        {
            sSlotId = 0;
        }
        PlaySE(SE_SELECT);
        changed = 1;
    };

    if (gMain.newAndRepeatedKeys & DPAD_DOWN)
    {
        if (sSlotId == 0)
        {
            sSlotId = TICKET_COUNT;
        }
        sSlotId--;
        PlaySE(SE_SELECT);
        changed = 1;
    };

    if (changed)
    {
        FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 16,
                            8 * TV_DEBUG_WIN_WIDTH, 8 * (TV_DEBUG_WIN_HEIGHT - 3));

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, sTicketNames[sSlotId],
                                    0, 16, 0, NULL);
    }

    if (gMain.newKeys & A_BUTTON)
    {
        PlaySE(SE_PIN);
        if (sSlotId == 0)
        {
            FlagSet(FLAG_ENABLE_SHIP_SOUTHERN_ISLAND);
        }
        else if (sSlotId == 1)
        {
            FlagSet(FLAG_ENABLE_SHIP_NAVEL_ROCK);
        }
        else if (sSlotId == 2)
        {
            FlagSet(FLAG_ENABLE_SHIP_BIRTH_ISLAND);
        }
        else
        {
            FlagSet(FLAG_ENABLE_SHIP_FARAWAY_ISLAND);
        }
    };

    if (gMain.newKeys & START_BUTTON || gMain.newKeys & B_BUTTON)
    {
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    }

    return;
}

static const struct MenuAction sOthers2MenuActions[] =
{
    {gDebugText_Others2StepMax,      {.void_u8 = SetMaxAbnormalWeatherSteps}},
    {gDebugText_Others2Pokedex,      {.void_u8 = GivePokedex}},
    {gDebugText_Others2Pnc,          {.void_u8 = OpenPokemonNetworkCenter}},
    {gDebugText_Others2Slots,        {.void_u8 = ShowSlotMachineJackpots}},
    {gDebugText_Others2Faraway,      {.void_u8 = WarpToFarawayIsland}},
    {gDebugText_Others2Blank,        {.void_u8 = ShowScottState}},
    {gDebugText_Others2FrontierMenu, {.void_u8 = OpenFrontierMenu}},
    {gDebugText_Others2Tower50,      {.void_u8 = AddTowerLv50WinStreak}},
    {gDebugText_Others2TowerOpen,    {.void_u8 = AddTowerOpenWinStreak}},
};
#define OTHERS2_MENU_COUNT ARRAY_COUNT(sOthers2MenuActions)

static void OpenOthers2Menu(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintMenuTable(sTvDebugWindowId, OTHERS2_MENU_COUNT, sOthers2MenuActions);
    InitMenuInUpperLeftCornerNormal(sTvDebugWindowId, OTHERS2_MENU_COUNT, 0);
    gTasks[id].func = Task_HandleOthers2Menu;
}

static void Task_HandleOthers2Menu(u8 id)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    default:
        break;
    }

    gTasks[id].func = sOthers2MenuActions[num].func.void_u8;
    return;
}

// Writes the max step count as a literal
static void SetMaxAbnormalWeatherSteps(u8 id)
{
    VarSet(VAR_ABNORMAL_WEATHER_STEP_COUNTER, 1000);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void GivePokedex(u8 id)
{
    SetUnlockedPokedexFlags();
    FlagSet(FLAG_SYS_POKEDEX_GET);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void OpenPokemonNetworkCenter(u8 id)
{
    SetChampionSaveWarp();
    FlagSet(FLAG_IS_CHAMPION);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void ShowSlotMachineJackpots(u8 id)
{
    u8 i;

    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    for (i = 0; i < 12; i++)
    {
        gSpecialVar_0x8004 = i;
        ConvertIntToDecimalStringN(gStringVar1, GetSlotMachineId(), STR_CONV_MODE_LEFT_ALIGN, 1);
        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1,
                                    gDebugSlotMachinePositions[i][0] * 16, gDebugSlotMachinePositions[i][1] * 16, 0, NULL);
    }

    gSpecialVar_0x8004 = 0;

    gTasks[id].func = Task_WaitCloseTvDebugPage;
    return;
}

static void Task_WaitCloseTvDebugPage(u8 id)
{
    if ((gMain.newKeys & A_BUTTON) || (gMain.newKeys & B_BUTTON))
    {
        HideFieldMessageBox();
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
    };

    return;
}

static void WarpToFarawayIsland(u8 id)
{
    SetWarpDestination(MAP_GROUP(MAP_FARAWAY_ISLAND_ENTRANCE), MAP_NUM(MAP_FARAWAY_ISLAND_ENTRANCE), WARP_ID_NONE, 22, 8);
    DoWarp();
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void ShowScottState(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    ConvertIntToDecimalStringN(gStringVar1, VarGet(VAR_SCOTT_STATE), STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1, 8, 8, 0, NULL);

    gTasks[id].func = Task_WaitCloseTvDebugPage;
    return;
}

static void OpenFrontierMenu(u8 id)
{
    FlagSet(FLAG_MET_SCOTT_ON_SS_TIDAL);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void AddTowerLv50WinStreak(u8 id)
{
    // The cap is a literal
    if (gSaveBlock2Ptr->frontier.towerWinStreaks[FRONTIER_MODE_SINGLES][0] + 50 > 9999)
    {
        gSaveBlock2Ptr->frontier.towerWinStreaks[FRONTIER_MODE_SINGLES][0] = 9999;
    }
    else
    {
        gSaveBlock2Ptr->frontier.towerWinStreaks[FRONTIER_MODE_SINGLES][0] += 50;
    };

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void AddTowerOpenWinStreak(u8 id)
{
    // The cap is a literal
    if (gSaveBlock2Ptr->frontier.towerWinStreaks[FRONTIER_MODE_SINGLES][1] + 50 > 9999)
    {
        gSaveBlock2Ptr->frontier.towerWinStreaks[FRONTIER_MODE_SINGLES][1] = 9999;
    }
    else
    {
        gSaveBlock2Ptr->frontier.towerWinStreaks[FRONTIER_MODE_SINGLES][1] += 50;
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static const u8 *const sAbnormalWeatherLocationNames[] =
{
    gDebugText_WeatherArea00,
    gDebugText_WeatherArea01,
    gDebugText_WeatherArea02,
    gDebugText_WeatherArea03,
    gDebugText_WeatherArea04,
    gDebugText_WeatherArea05,
    gDebugText_WeatherArea06,
    gDebugText_WeatherArea07,
    gDebugText_WeatherArea08,
    gDebugText_WeatherArea09,
    gDebugText_WeatherArea10,
    gDebugText_WeatherArea11,
    gDebugText_WeatherArea12,
    gDebugText_WeatherArea13,
    gDebugText_WeatherArea14,
    gDebugText_WeatherArea15,
    gDebugText_WeatherArea16,
};

static const struct MenuAction sOthers3MenuActions[] =
{
    {gDebugText_Others3Rare,          {.void_u8 = ToggleForceShiny}},
    {gDebugText_Others3Blank,         {.void_u8 = ToggleEonTicketDistribution}},
    {gDebugText_Others3Fainted,       {.void_u8 = FaintLeadMon}},
    {gDebugText_Others3MysteryGift,   {.void_u8 = SetMysteryGiftFlag}},
    {gDebugText_Others3AlteringCave,  {.void_u8 = CycleAlteringCaveEncounters}},
    {gDebugText_Others3NavelRock,     {.void_u8 = WarpToNavelRock}},
    {gDebugText_Others3FrontierPass,  {.void_u8 = GiveFrontierPass}},
    {gDebugText_Others3BirthIsland,   {.void_u8 = WarpToBirthIsland}},
    {gDebugText_Others3WeatherArea,   {.void_u8 = CycleAbnormalWeatherLocation}},
};
#define OTHERS3_MENU_COUNT ARRAY_COUNT(sOthers3MenuActions)

static void OpenOthers3Menu(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintMenuTable(sTvDebugWindowId, OTHERS3_MENU_COUNT, sOthers3MenuActions);
    InitMenuInUpperLeftCornerNormal(sTvDebugWindowId, OTHERS3_MENU_COUNT, 0);
    gTasks[id].func = Task_HandleOthers3Menu;
}

static void Task_HandleOthers3Menu(u8 id)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    default:
        break;
    }

    gTasks[id].func = sOthers3MenuActions[num].func.void_u8;
    return;
}

static void ToggleForceShiny(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    if (gDebugBattleFlags & DEBUG_BATTLE_FLAG_FORCE_SHINY)
    {
        gDebugBattleFlags ^= DEBUG_BATTLE_FLAG_FORCE_SHINY;
    }
    else
    {
        gDebugBattleFlags |= DEBUG_BATTLE_FLAG_FORCE_SHINY;
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void ToggleEonTicketDistribution(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);

    if (VarGet(VAR_DISTRIBUTE_EON_TICKET) == 1)
    {
        VarSet(VAR_DISTRIBUTE_EON_TICKET, 0);
    }
    else
    {
        VarSet(VAR_DISTRIBUTE_EON_TICKET, 1);
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void FaintLeadMon(u8 id)
{
    u32 hp = 1;
    u8 leadMonId;

    leadMonId = GetLeadMonIndex();
    SetMonData(&gPlayerParty[leadMonId], MON_DATA_HP, (u8 *)&hp);

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetMysteryGiftFlag(u8 id)
{
    FlagSet(FLAG_SYS_MYSTERY_GIFT_ENABLE);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void CycleAlteringCaveEncounters(u8 id)
{
    u16 value = 0;

    value = VarGet(VAR_ALTERING_CAVE_WILD_SET);
    value++;
    if (value > 8)
    {
        value = 0;
    }
    VarSet(VAR_ALTERING_CAVE_WILD_SET, value);

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void WarpToNavelRock(u8 id)
{
    SetWarpDestination(MAP_GROUP(MAP_NAVEL_ROCK_HARBOR), MAP_NUM(MAP_NAVEL_ROCK_HARBOR), WARP_ID_NONE, 8, 4);
    DoWarp();
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void GiveFrontierPass(u8 id)
{
    FlagSet(FLAG_SYS_FRONTIER_PASS);
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void WarpToBirthIsland(u8 id)
{
    SetWarpDestination(MAP_GROUP(MAP_BIRTH_ISLAND_HARBOR), MAP_NUM(MAP_BIRTH_ISLAND_HARBOR), WARP_ID_NONE, 8, 4);
    DoWarp();
    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void CycleAbnormalWeatherLocation(u8 id)
{
    u16 value = 0;

    value = VarGet(VAR_ABNORMAL_WEATHER_LOCATION);
    value++;
    if (value > ABNORMAL_WEATHER_ROUTE_129_EAST)
    {
        value = 0;
    }
    VarSet(VAR_ABNORMAL_WEATHER_LOCATION, value);

    // Show where the cave is now
    StringCopy(gStringVar1, sAbnormalWeatherLocationNames[value]);
    ShowFieldMessage(gDebugText_WeatherAreaChanged);

    RemoveTvDebugWindow(sTvDebugWindowId);
    gTasks[id].func = Task_WaitMessageDismiss;
    return;
}

static const struct MenuAction sNewsDaysMenuActions[] =
{
    {gDebugText_NewsDays, {.void_u8 = ShowNewsDays}},
};
#define NEWS_DAYS_MENU_COUNT ARRAY_COUNT(sNewsDaysMenuActions)

static void OpenNewsDaysMenu(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintMenuTable(sTvDebugWindowId, NEWS_DAYS_MENU_COUNT, sNewsDaysMenuActions);
    InitMenuInUpperLeftCornerNormal(sTvDebugWindowId, NEWS_DAYS_MENU_COUNT, 0);
    gTasks[id].func = Task_HandleNewsDaysMenu;
}

static void Task_HandleNewsDaysMenu(u8 id)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    default:
        break;
    }

    gTasks[id].func = sNewsDaysMenuActions[num].func.void_u8;
    return;
}

static void ShowNewsDays(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintNewsDays();
    gTasks[id].func = Task_WaitCloseTvDebugPage;
    return;
}

static void PrintNewsDays(void)
{
    u8 line = 0;
    u8 column = 0;
    u8 i;

    gStringVar1[0] = EOS;

    for (i = 0; i < POKE_NEWS_COUNT; i++)
    {
        ConvertIntToDecimalStringN(gStringVar1, (int)gSaveBlock1Ptr->pokeNews[i].dayCountdown, STR_CONV_MODE_LEADING_ZEROS, 2);

        if (i == 0)
        {
            line = 6;
            column = 0;
        }
        else if (i == 6)
        {
            line = 7;
            column = 0;
        }
        else if (i == 12)
        {
            line = 8;
            column = 0;
        }
        else if (i == 18)
        {
            line = 9;
            column = 0;
        }

        AddTextPrinterParameterized(sTvDebugWindowId, FONT_NORMAL, gStringVar1,
                                    column * 24, line * 16, 0, NULL);

        column++;
    }

    return;
}

static const struct MenuAction sDexMenuActions[] =
{
    {gDebugText_DexHoenn,    {.void_u8 = SetHoennDex}},
    {gDebugText_DexKanto,    {.void_u8 = SetKantoDex}},
    {gDebugText_DexNational, {.void_u8 = SetNationalDex}},
    {gDebugText_DexSpecial,  {.void_u8 = SetSpecialDexEntries}},
};
#define DEX_MENU_COUNT ARRAY_COUNT(sDexMenuActions)

static void OpenDexMenu(u8 id)
{
    FillWindowPixelRect(sTvDebugWindowId, PIXEL_FILL(1), 0, 0, 8 * TV_DEBUG_WIN_WIDTH, 8 * TV_DEBUG_WIN_HEIGHT);
    PrintMenuTable(sTvDebugWindowId, DEX_MENU_COUNT, sDexMenuActions);
    InitMenuInUpperLeftCornerNormal(sTvDebugWindowId, DEX_MENU_COUNT, 0);
    gTasks[id].func = Task_HandleDexMenu;
}

static void Task_HandleDexMenu(u8 id)
{
    s8 num;

    num = Menu_ProcessInput();
    switch (num)
    {
    case MENU_NOTHING_CHOSEN:
        return;
    case MENU_B_PRESSED:
        RemoveTvDebugWindow(sTvDebugWindowId);
        EndTvDebugTask(id);
        return;
    default:
        break;
    }

    gTasks[id].func = sDexMenuActions[num].func.void_u8;
    return;
}

static void SetKantoDex(u8 id)
{
    u16 i;

    // 1-150, everything but Mew
    for (i = 0; i < 150; i++)
    {
        GetSetPokedexFlag((i + 1), FLAG_SET_CAUGHT);
        GetSetPokedexFlag((i + 1), FLAG_SET_SEEN);
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetNationalDex(u8 id)
{
    u16 i;

    // 152-248, everything but Lugia, Ho-Oh and Celebi
    for (i = 151; i < 248; i++)
    {
        GetSetPokedexFlag((i + 1), FLAG_SET_CAUGHT);
        GetSetPokedexFlag((i + 1), FLAG_SET_SEEN);
    }

    // 252-384, everything but Jirachi and Deoxys
    for (i = 251; i < 384; i++)
    {
        GetSetPokedexFlag((i + 1), FLAG_SET_CAUGHT);
        GetSetPokedexFlag((i + 1), FLAG_SET_SEEN);
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetSpecialDexEntries(u8 id)
{
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_MEW), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_MEW), FLAG_SET_SEEN);

    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_LUGIA), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_LUGIA), FLAG_SET_SEEN);

    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_HO_OH), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_HO_OH), FLAG_SET_SEEN);

    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_CELEBI), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_CELEBI), FLAG_SET_SEEN);

    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_JIRACHI), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_JIRACHI), FLAG_SET_SEEN);

    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_DEOXYS), FLAG_SET_CAUGHT);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_DEOXYS), FLAG_SET_SEEN);

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

static void SetHoennDex(u8 id)
{
    u16 i, n;

    // Everything but Jirachi and Deoxys
    for (i = 0; i < (HOENN_DEX_COUNT - 2); i++)
    {
        n = HoennToNationalOrder(i + 1);
        GetSetPokedexFlag(n, FLAG_SET_CAUGHT);
        GetSetPokedexFlag(n, FLAG_SET_SEEN);
    }

    RemoveTvDebugWindow(sTvDebugWindowId);
    EndTvDebugTask(id);
    return;
}

#endif // DEBUG
