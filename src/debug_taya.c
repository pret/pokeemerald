#ifdef DEBUG

#include "global.h"
#include "bg.h"
#include "debug_menu.h"
#include "debug_message.h"
#include "debug_menu_internal.h"
#include "debug_menu_bmp.h"
#include "battle_setup.h"
#include "easy_chat.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_message_box.h"
#include "field_player_avatar.h"
#include "field_weather.h"
#include "main.h"
#include "match_call.h"
#include "mauville_old_man.h"
#include "menu.h"
#include "mirage_tower.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "pokenav.h"
#include "random.h"
#include "region_map.h"
#include "script.h"
#include "script_movement.h"
#include "sound.h"
#include "start_menu.h"
#include "string_util.h"
#include "task.h"
#include "walda_phrase.h"
#include "constants/easy_chat.h"
#include "constants/flags.h"
#include "constants/game_stat.h"
#include "constants/mauville_old_man.h"
#include "constants/rematches.h"
#include "constants/songs.h"
#include "constants/species.h"

typedef void (*DebugMenuReturnFunc)(u16);
static void CreatePagedMenuTask(const struct MenuAction *menuItems, u16 menuMax, u16 listMax, u16 pos, DebugMenuReturnFunc returnFunc);
static void FreezeField(void);
static void UnfreezeField(void);

static const struct
{
    const u8 *name;
    u16 id;
    u16 max;
} sRibbonTable[] = {
    {gDebugText_RibbonChampion, MON_DATA_CHAMPION_RIBBON, 1},
    {gDebugText_RibbonCool, MON_DATA_COOL_RIBBON, 4,},
    {gDebugText_RibbonBeauty, MON_DATA_BEAUTY_RIBBON, 4},
    {gDebugText_RibbonCute, MON_DATA_CUTE_RIBBON, 4},
    {gDebugText_RibbonSmart, MON_DATA_SMART_RIBBON, 4},
    {gDebugText_RibbonTough, MON_DATA_TOUGH_RIBBON, 4},
    {gDebugText_RibbonWinning, MON_DATA_WINNING_RIBBON, 1},
    {gDebugText_RibbonVictory, MON_DATA_VICTORY_RIBBON, 1},
    {gDebugText_RibbonArtist, MON_DATA_ARTIST_RIBBON, 1},
    {gDebugText_RibbonEffort, MON_DATA_EFFORT_RIBBON, 1},
    {gDebugText_RibbonMarine, MON_DATA_MARINE_RIBBON, 1},
    {gDebugText_RibbonLand, MON_DATA_LAND_RIBBON, 1},
    {gDebugText_RibbonSky, MON_DATA_SKY_RIBBON, 1},
    {gDebugText_RibbonCountry, MON_DATA_COUNTRY_RIBBON, 1},
    {gDebugText_RibbonNational, MON_DATA_NATIONAL_RIBBON, 1},
    {gDebugText_RibbonEarth, MON_DATA_EARTH_RIBBON, 1},
    {gDebugText_RibbonWorld, MON_DATA_WORLD_RIBBON, 1},
};

static const struct WindowTemplate sRibbonWindowTemplate = {
    0,
    1, 1,
    8, 2,
    15, 512
};

static void Task_SetRibbons(u8 taskId)
{
    enum
    {
        SEQ,
        WIN,
        POS,
    };

    s16 *data = gTasks[taskId].data;

    switch (data[SEQ])
    {
    case 0:
        FreezeField();
        data[WIN] = AddWindow(&sRibbonWindowTemplate);
        PutWindowTilemap(data[WIN]);
        CopyWindowToVram(data[WIN], COPYWIN_MAP);
        data[SEQ]++;
        break;

    case 1:
    {
        u32 count;
        u8 *end;

        end = StringCopy(gStringVar4, sRibbonTable[data[POS]].name);
        count = GetMonData(gPlayerParty, sRibbonTable[data[POS]].id);
        *end++ = CHAR_SPACE;
        ConvertIntToDecimalStringN(end, count, STR_CONV_MODE_RIGHT_ALIGN, 2);

        FillWindowPixelBuffer(data[WIN], PIXEL_FILL(1));
        AddTextPrinterParameterized(data[WIN], FONT_NORMAL, gStringVar4, 0, 2, 0, NULL);
        data[SEQ]++;
    }
    break;

    case 2:
        if (IsDma3ManagerBusyWithBgCopy())
        {
            break;
        }
        if (gMain.newKeys & DPAD_UP)
        {
            if (--(data[POS]) < 0)
            {
                data[POS] = ARRAY_COUNT(sRibbonTable) - 1;
            }
            data[SEQ] = 1;
            break;
        }
        if (gMain.newKeys & DPAD_DOWN)
        {
            if (++(data[POS]) >= ARRAY_COUNT(sRibbonTable))
            {
                data[POS] = 0;
            }
            data[SEQ] = 1;
            break;
        }
        if (gMain.newKeys & DPAD_LEFT)
        {
            s8 count = GetMonData(gPlayerParty, sRibbonTable[data[POS]].id);

            if (--count < 0)
            {
                count = sRibbonTable[data[POS]].max;
            }
            SetMonData(gPlayerParty, sRibbonTable[data[POS]].id, &count);
            data[SEQ] = 1;
            break;
        }
        if (gMain.newKeys & DPAD_RIGHT)
        {
            s8 count = GetMonData(gPlayerParty, sRibbonTable[data[POS]].id);

            if (++count > sRibbonTable[data[POS]].max)
            {
                count = 0;
            }
            SetMonData(gPlayerParty, sRibbonTable[data[POS]].id, &count);
            data[SEQ] = 1;
            break;
        }
        if (gMain.newKeys & (A_BUTTON | B_BUTTON))
        {
            ClearWindowTilemap(data[WIN]);
            CopyWindowToVram(data[WIN], COPYWIN_MAP);
            data[SEQ]++;
        }
        break;

    case 3:
        if (IsDma3ManagerBusyWithBgCopy() == 0)
        {
            RemoveWindow(data[WIN]);
            DestroyTask(taskId);
            UnfreezeField();
        }
        break;
    }
}
static void OpenRibbonEditor(void)
{
    CreateTask(Task_SetRibbons, 0);
}

static void SetAllRematchFlags(void)
{
    int i, level;

    for (i = 0; i < REMATCH_TABLE_ENTRIES; i++)
    {
        if (gSaveBlock1Ptr->trainerRematches[i] != 0)
        {
            continue;
        }

        if (HasTrainerBeenFought(gRematchTable[i].trainerIds[0]) != TRUE)
            continue;

        for (level = 1; level < REMATCHES_COUNT; level++)
        {
            if (gRematchTable[i].trainerIds[level] == 0)
                break;
            if (HasTrainerBeenFought(gRematchTable[i].trainerIds[level]) == FALSE)
                break;
        }
        gSaveBlock1Ptr->trainerRematches[i] = level;
    }
}

static void Task_WaitRematchCallerMessage(u8 taskId)
{
    if (IsFieldMessageBoxHidden())
    {
        if (gMain.newKeys & (A_BUTTON | B_BUTTON))
        {
            HideFieldMessageBox();
            DestroyTask(taskId);
            UnfreezeField();
        }
    }
}
static void ShowRematchCaller(void)
{
    FreezeField();
    DebugBufferRematchCaller(gStringVar1);
    ForceShowFieldAutoScrollMessage(gStringVar1);

    CreateTask(Task_WaitRematchCallerMessage, 0);
}

static void MaxRematchStepCounter(void)
{
    gSaveBlock1Ptr->trainerRematchStepCounter = MAX_REMATCH_STEP_COUNT;
}

static void SetWildBattlesTo59(void)
{
    SetGameStat(GAME_STAT_WILD_BATTLES, 60 - 1);
}

static void Task_FillBoxesForPokenav(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    u32 boxId, boxPos, species, level, value;

    switch (data[0])
    {
    case 0:
        boxId = data[1];
        StringCopy(gStringVar4, gDebugText_MiscPleaseWait);
        gStringVar4[boxId + 1] = EOS;
        ForceShowFieldAutoScrollMessage(gStringVar4);
        data[0]++;
        break;

    case 1:
        if (IsFieldMessageBoxHidden == FALSE)
        {
            return;
        }

        boxId = data[1]++;

        for (boxPos = 0; boxPos < IN_BOX_COUNT; boxPos++)
        {
            value = 1 + Random();
            level = 1 + (Random() % 100);
            species = 1 + (Random() % (NUM_SPECIES - 26));
            if (species >= SPECIES_OLD_UNOWN_B)
            {
                species += 25;
                if (species >= NUM_SPECIES)
                {
                    species = 1;
                }
            }
            CreateBoxMonAt(boxId, boxPos, species, level, USE_RANDOM_IVS, FALSE, 0, OT_ID_PRESET, value);

            value = Random() & 0xff;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_COOL, (u8 *)&value);
            value = Random() & 0xff;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_BEAUTY, (u8 *)&value);
            value = Random() & 0xff;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_CUTE, (u8 *)(&value));
            value = Random() & 0xff;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_SMART, (u8 *)(&value));
            value = Random() & 0xff;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_TOUGH, (u8 *)(&value));
            value = Random() & 0xff;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_SHEEN, (u8 *)(&value));

            value = 1 + (Random() & 3);
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_COOL_RIBBON, (u8 *)(&value));
            value = 1 + (Random() & 3);
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_BEAUTY_RIBBON, (u8 *)(&value));
            value = 1 + (Random() & 3);
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_CUTE_RIBBON, (u8 *)(&value));
            value = 1 + (Random() & 3);
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_TOUGH_RIBBON, (u8 *)(&value));
            value = 1 + (Random() & 3);
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_SMART_RIBBON, (u8 *)(&value));

            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_CHAMPION_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_WINNING_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_VICTORY_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_ARTIST_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_EFFORT_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_MARINE_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_LAND_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_SKY_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_COUNTRY_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_NATIONAL_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_EARTH_RIBBON, (u8 *)(&value));
            value = Random() & 0x01;
            SetBoxMonDataAt(boxId, boxPos, MON_DATA_WORLD_RIBBON, (u8 *)(&value));
        }
        if (data[1] == TOTAL_BOXES_COUNT)
        {
            PlaySE(SE_SELECT);
            HideFieldMessageBox();
            data[0]++;
        }
        break;

    case 2:
        UnfreezeField();
        DestroyTask(taskId);
        break;
    }
}

static void FillBoxesForPokenav(void)
{
    FreezeField();
    CreateTask(Task_FillBoxesForPokenav, 0);
}

static void OpenPokenav(void)
{
    CleanupOverworldWindowsAndTilemaps();

    FlagSet(FLAG_SYS_POKENAV_GET);
    FlagSet(FLAG_HAS_MATCH_CALL);
    FlagSet(FLAG_SYS_RIBBON_GET);

    CB2_InitPokeNav();
}

static void RegisterMatchCallTrainers(void)
{
    int i;

    FlagSet(FLAG_ENABLE_WALLY_MATCH_CALL);
    FlagSet(FLAG_ENABLE_RIVAL_MATCH_CALL);
    FlagSet(FLAG_ENABLE_NORMAN_MATCH_CALL);
    FlagSet(FLAG_REGISTERED_STEVEN_POKENAV);
    FlagSet(FLAG_ENABLE_MOM_MATCH_CALL);
    FlagSet(FLAG_ENABLE_PROF_BIRCH_MATCH_CALL);
    FlagSet(FLAG_ADDED_MATCH_CALL_TO_POKENAV);

    FlagSet(FLAG_ENABLE_ROXANNE_MATCH_CALL);
    FlagSet(FLAG_ENABLE_BRAWLY_MATCH_CALL);
    FlagSet(FLAG_ENABLE_WATTSON_MATCH_CALL);
    FlagSet(FLAG_ENABLE_FLANNERY_MATCH_CALL);
    FlagSet(FLAG_ENABLE_WINONA_MATCH_CALL);
    FlagSet(FLAG_ENABLE_TATE_AND_LIZA_MATCH_CALL);
    FlagSet(FLAG_ENABLE_JUAN_MATCH_CALL);

    for (i = 0; i < REMATCH_TABLE_ENTRIES; i++)
    {
        FlagSet(TRAINER_REGISTERED_FLAGS_START + i);
    }
}

static void SetVisitedFlags(void)
{
    static const u16 sFlags[] = {
        FLAG_VISITED_LITTLEROOT_TOWN,     FLAG_VISITED_OLDALE_TOWN,           FLAG_VISITED_DEWFORD_TOWN,
        FLAG_VISITED_LAVARIDGE_TOWN,      FLAG_VISITED_FALLARBOR_TOWN,        FLAG_VISITED_VERDANTURF_TOWN,
        FLAG_VISITED_PACIFIDLOG_TOWN,     FLAG_VISITED_PETALBURG_CITY,        FLAG_VISITED_SLATEPORT_CITY,
        FLAG_VISITED_MAUVILLE_CITY,       FLAG_VISITED_RUSTBORO_CITY,         FLAG_VISITED_FORTREE_CITY,
        FLAG_VISITED_LILYCOVE_CITY,       FLAG_VISITED_MOSSDEEP_CITY,         FLAG_VISITED_SOOTOPOLIS_CITY,
        FLAG_VISITED_EVER_GRANDE_CITY,    FLAG_LANDMARK_BATTLE_FRONTIER,      FLAG_LANDMARK_SOUTHERN_ISLAND,
        FLAG_LANDMARK_FIERY_PATH,         FLAG_LANDMARK_POKEMON_LEAGUE,       FLAG_LANDMARK_ISLAND_CAVE,
        FLAG_LANDMARK_DESERT_RUINS,       FLAG_LANDMARK_FOSSIL_MANIACS_HOUSE, FLAG_LANDMARK_SCORCHED_SLAB,
        FLAG_LANDMARK_ANCIENT_TOMB,       FLAG_LANDMARK_TUNNELERS_REST_HOUSE, FLAG_LANDMARK_HUNTERS_HOUSE,
        FLAG_LANDMARK_SEALED_CHAMBER,     FLAG_LANDMARK_FLOWER_SHOP,          FLAG_LANDMARK_MR_BRINEY_HOUSE,
        FLAG_LANDMARK_ABANDONED_SHIP,     FLAG_LANDMARK_SEASHORE_HOUSE,       FLAG_LANDMARK_NEW_MAUVILLE,
        FLAG_LANDMARK_OLD_LADY_REST_SHOP, FLAG_LANDMARK_TRICK_HOUSE,          FLAG_LANDMARK_WINSTRATE_FAMILY,
        FLAG_LANDMARK_GLASS_WORKSHOP,     FLAG_LANDMARK_LANETTES_HOUSE,       FLAG_LANDMARK_POKEMON_DAYCARE,
        FLAG_LANDMARK_SEAFLOOR_CAVERN,
    };

    int i;

    for (i = 0; i < ARRAY_COUNT(sFlags); i++)
    {
        FlagSet(sFlags[i]);
    }
}

static void RandomizeTrendySaying(void)
{
    u32 i, j, r;

    for (i = 0; i < SAVED_TRENDS_COUNT; i++)
    {
        for (j = 0; j < 2; j++)
        {
            r = Random() % EC_NUM_GROUPS;
            gSaveBlock1Ptr->dewfordTrends[i].words[j] = GetRandomEasyChatWordFromGroup(r);
        }
    }
}

static void Task_WaitTrendySaying(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (data[0])
    {
    case 0:
        if (gMain.newKeys & (A_BUTTON | B_BUTTON))
        {
            ClearWindowTilemap(data[1]);
            CopyWindowToVram(data[1], COPYWIN_MAP);
            data[0]++;
        }
        break;

    case 1:
        if (IsDma3ManagerBusyWithBgCopy() == 0)
        {
            RemoveWindow(data[1]);
            DestroyTask(taskId);
            UnfreezeField();
        }
        break;
    }
}
static void ShowTrendySaying(void)
{
    static const struct WindowTemplate sWindowTemplate = {
        0,
        0, 0,
        30, 10,
        15, 256
    };

    int win, i, task;
    struct DewfordTrend *pop;
    u8 *cp;
    u8 tmp[8];

    win = AddWindow(&sWindowTemplate);

    FillBgTilemapBufferRect_Palette0(0, 0x0000, 0, 0, 32, 20);
    FillWindowPixelBuffer(win, PIXEL_FILL(1));
    PutWindowTilemap(win);

    pop = gSaveBlock1Ptr->dewfordTrends;
    for (i = 0; i < SAVED_TRENDS_COUNT; i++)
    {
        gStringVar4[0] = ((pop->gainingTrendiness) ? CHAR_1 : CHAR_0);

        CopyEasyChatWord(tmp, pop->words[0]);
        cp = StringCopyPadded(gStringVar4 + 1, tmp, CHAR_SPACE, 7);

        CopyEasyChatWord(tmp, pop->words[1]);
        cp = StringCopyPadded(cp, tmp, CHAR_SPACE, 8);

        cp = ConvertIntToDecimalStringN(cp, pop->trendiness, STR_CONV_MODE_RIGHT_ALIGN, 3);
        *cp++ = CHAR_SPACE;
        cp = ConvertIntToDecimalStringN(cp, pop->maxTrendiness, STR_CONV_MODE_RIGHT_ALIGN, 3);
        *cp++ = CHAR_SPACE;
        ConvertIntToDecimalStringN(cp, pop->rand, STR_CONV_MODE_RIGHT_ALIGN, 5);

        AddTextPrinterParameterized(win, FONT_NORMAL, gStringVar4, 0, 2 + i * 16, TEXT_SKIP_DRAW, NULL);
        pop++;
    }

    CopyWindowToVram(win, COPYWIN_FULL);

    task = CreateTask(Task_WaitTrendySaying, 0);
    gTasks[task].data[1] = win;

    FreezeField();
}

static const struct MenuAction sOldManMenuActions[] = {
    {gDebugText_MiscBard, {.void_void = NULL}},
    {gDebugText_MiscHipster, {.void_void = NULL}},
    {gDebugText_MiscTrader, {.void_void = NULL}},
    {gDebugText_MiscStoryteller, {.void_void = NULL}},
    {gDebugText_MiscGiddy, {.void_void = NULL}},
    {gDebugText_MiscFlagOff, {.void_void = NULL}},
    {gDebugText_MiscBeTrendy, {.void_void = NULL}},
};

static void OldManMenu_Select(u16 idx)
{
    if (idx <= MAUVILLE_MAN_GIDDY)
    {
        DebugSetMauvilleOldMan(idx);
        return;
    }
    if (idx == (MAUVILLE_MAN_GIDDY + 1))
    {
        ResetMauvilleOldManFlag();
        return;
    }
    if (idx == (MAUVILLE_MAN_GIDDY + 2))
    {
        int i;
        for (i = 0; i < 33; i++)
        {
            UnlockTrendySaying(i);
        }
        return;
    }
}

static void OpenOldManMenu(void)
{
    CreatePagedMenuTask(sOldManMenuActions, ARRAY_COUNT(sOldManMenuActions), ARRAY_COUNT(sOldManMenuActions),
                       GetCurrentMauvilleOldMan(), OldManMenu_Select);
}

static const struct MenuAction sEasyChatMenuActions[] = {
    {gDebugText_MiscProfile, {.value = EASY_CHAT_TYPE_PROFILE}},
    {gDebugText_MiscBattleStart, {.value = EASY_CHAT_TYPE_BATTLE_START}},
    {gDebugText_MiscGoodSaying, {.value = EASY_CHAT_TYPE_GOOD_SAYING}},
    {gDebugText_MiscBattleLost, {.value = EASY_CHAT_TYPE_BATTLE_LOST}},
    {gDebugText_MiscMail, {.value = EASY_CHAT_TYPE_MAIL}},
    {gDebugText_MiscContest, {.value = EASY_CHAT_TYPE_CONTEST_INTERVIEW}},
    {gDebugText_MiscNewLyrics, {.value = EASY_CHAT_TYPE_BARD_SONG}},
    {gDebugText_MiscInterview, {.value = EASY_CHAT_TYPE_FAN_CLUB}},
    {gDebugText_MiscBattleTower, {.value = EASY_CHAT_TYPE_BATTLE_TOWER_INTERVIEW}},
};

static void EasyChatMenu_Select(u16 idx)
{
    gSpecialVar_0x8004 = (u32)(sEasyChatMenuActions[idx].func.value);

    switch (gSpecialVar_0x8004)
    {
    case EASY_CHAT_TYPE_FAN_CLUB:
    case EASY_CHAT_TYPE_BATTLE_TOWER_INTERVIEW:
    case EASY_CHAT_TYPE_CONTEST_INTERVIEW:
    case EASY_CHAT_TYPE_DUMMY_SHOW:
        gSpecialVar_0x8005 = 0;
        gSpecialVar_0x8006 = 0;
        break;
    }

    BlendPalettes(0xffffffff, 16, 0x0000);
    CleanupOverworldWindowsAndTilemaps();
    ShowEasyChatScreen();
}

static void OpenEasyChatMenu(void)
{
    CreatePagedMenuTask(sEasyChatMenuActions, ARRAY_COUNT(sEasyChatMenuActions), ARRAY_COUNT(sEasyChatMenuActions), 0, EasyChatMenu_Select);
}

#define DEBUG_WIN_BASE_BLOCK (512)

static const struct WindowTemplate sMenuWindowTemplate = {
    0,
    1, 1,
    8, 18,
    15, DEBUG_WIN_BASE_BLOCK
};

enum PagedMenuData
{
    DATA_SEQ,
    DATA_PAGE,
    DATA_WIN_INDEX,
    DATA_ELEMS,
    DATA_NUM,
    DATA_FIRST_POS,

    DATA_MENUITEM,
    DATA_MENUITEM_2ND,
    DATA_RETURNPROC,
    DATA_RETURNPROC_2ND,

    DATA_MENU_MAX,
    DATA_MENU_LIST_MAX,
    DATA_MENU_PAGE_MAX
};

static void Task_PagedMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (data[DATA_SEQ])
    {
    case 0:
        FreezeField();
        data[DATA_WIN_INDEX] = AddWindow(&sMenuWindowTemplate);
        data[DATA_SEQ]++;
    // fallthrough
    case 1:
    {
        const struct MenuAction *menuItems = (const struct MenuAction *)GetWordTaskArg(taskId, DATA_MENUITEM);

        FillWindowPixelBuffer(data[DATA_WIN_INDEX], PIXEL_FILL(1));
        if ((data[DATA_MENU_LIST_MAX] * (data[DATA_PAGE] + 1)) <= data[DATA_MENU_MAX])
        {
            data[DATA_ELEMS] = data[DATA_MENU_LIST_MAX];
        }
        else
        {
            data[DATA_ELEMS] = data[DATA_MENU_MAX] - (data[DATA_MENU_LIST_MAX] * data[DATA_PAGE]);
        }
        PrintMenuActionTextsAtPos(data[DATA_WIN_INDEX], FONT_SMALL, 8, 0, 14,
                                  data[DATA_ELEMS], menuItems + (data[DATA_PAGE] * data[DATA_MENU_LIST_MAX]));

        InitMenuNormal(data[DATA_WIN_INDEX], FONT_SMALL, 0, 0, 14, data[DATA_ELEMS], data[DATA_FIRST_POS]);

        PutWindowTilemap(data[DATA_WIN_INDEX]);
        CopyBgTilemapBufferToVram(0);

        data[DATA_SEQ]++;
    }
    break;

    case 2:
        data[DATA_NUM] = Menu_ProcessInput();
        switch (data[DATA_NUM])
        {
        case MENU_NOTHING_CHOSEN:
            if (gMain.newKeys & DPAD_RIGHT)
            {
                if (data[DATA_PAGE] < data[DATA_MENU_PAGE_MAX])
                {
                    data[DATA_PAGE]++;
                }
                else
                {
                    data[DATA_PAGE] = 0;
                }
                data[DATA_SEQ] = 1;
                break;
            }
            if (gMain.newKeys & DPAD_LEFT)
            {
                if (data[DATA_PAGE] > 0)
                {
                    data[DATA_PAGE]--;
                }
                else
                {
                    data[DATA_PAGE] = data[DATA_MENU_PAGE_MAX];
                }
                data[DATA_SEQ] = 1;
                break;
            }
            break;

        case MENU_B_PRESSED:
            ClearWindowTilemap(data[DATA_WIN_INDEX]);
            CopyWindowToVram(data[DATA_WIN_INDEX], COPYWIN_MAP);
            data[DATA_SEQ] = 3;
            break;

        default:
            data[DATA_NUM] += (data[DATA_PAGE] * data[DATA_MENU_LIST_MAX]);
            ClearWindowTilemap(data[DATA_WIN_INDEX]);
            CopyWindowToVram(data[DATA_WIN_INDEX], COPYWIN_MAP);
            data[DATA_SEQ]++;
            break;
        }
        break;

    case 3:
        if (IsDma3ManagerBusyWithBgCopy() == 0)
        {
            DebugMenuReturnFunc returnFunc = (DebugMenuReturnFunc)GetWordTaskArg(taskId, DATA_RETURNPROC);
            s16 selection = data[DATA_NUM];

            RemoveWindow(data[DATA_WIN_INDEX]);
            UnfreezeField();
            DestroyTask(taskId);

            if (selection != MENU_B_PRESSED)
            {
                returnFunc(selection);
            }
        }
        break;
    }
}

static void CreatePagedMenuTask(const struct MenuAction *menuItems, u16 menuMax, u16 listMax,
                               u16 pos, DebugMenuReturnFunc returnFunc)
{
    int taskId;

    taskId = CreateTask(Task_PagedMenu, 0);

    SetWordTaskArg(taskId, DATA_MENUITEM, (u32)menuItems);
    SetWordTaskArg(taskId, DATA_RETURNPROC, (u32)returnFunc);

    gTasks[taskId].data[DATA_PAGE] = pos / listMax;
    gTasks[taskId].data[DATA_FIRST_POS] = pos % listMax;
    gTasks[taskId].data[DATA_MENU_MAX] = menuMax;
    gTasks[taskId].data[DATA_MENU_LIST_MAX] = listMax;
    gTasks[taskId].data[DATA_MENU_PAGE_MAX] = ((menuMax - 1) / listMax);
}

static void FreezeField(void)
{
    LockPlayerFieldControls();
    FreezeObjectEvents();
    PlayerFreeze();
    StopPlayerAvatar();
}

static void UnfreezeField(void)
{
    ScriptMovement_UnfreezeObjectEvents();
    UnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

static const struct MenuAction sMainMenuActions[] = {
    {gDebugText_MiscWeather, {.void_void = DebugWeatherTestInit}},
    {gDebugText_MiscBox, {.void_void = ShowPokemonStorageSystemPC}},
    {gDebugText_MiscEasyChat, {.void_void = OpenEasyChatMenu}},
    {gDebugText_MiscOldMan, {.void_void = OpenOldManMenu}},
    {gDebugText_MiscTrends, {.void_void = ShowTrendySaying}},
    {gDebugText_MiscForceCall, {.void_void = DebugForceMatchCall}},
    {gDebugText_MiscTownFlags, {.void_void = SetVisitedFlags}},
    {gDebugText_MiscBoxPassword, {.void_void = DebugStartBoxPassword}},
    {gDebugText_MiscRegisterTrainers, {.void_void = RegisterMatchCallTrainers}},

    {gDebugText_MiscPokenav, {.void_void = OpenPokenav}},
    {gDebugText_MiscFillBoxes, {.void_void = FillBoxesForPokenav}},
    {gDebugText_MiscWildBattles, {.void_void = SetWildBattlesTo59}},
    {gDebugText_MiscLottery, {.void_void = NULL}},
    {gDebugText_MiscRibbons, {.void_void = OpenRibbonEditor}},
    {gDebugText_MiscRematch, {.void_void = SetAllRematchFlags}},
    {gDebugText_MiscRematchCaller, {.void_void = ShowRematchCaller}},
    {gDebugText_MiscRematchSteps, {.void_void = MaxRematchStepCounter}},
    {gDebugText_MiscRandomTrends, {.void_void = RandomizeTrendySaying}},
};

static void MainMenu_Select(u16 idx)
{
    if (sMainMenuActions[idx].func.void_void != NULL)
    {
        sMainMenuActions[idx].func.void_void();
    }
}

u8 DebugAction_MiscMenu(void)
{
    CreatePagedMenuTask(sMainMenuActions, ARRAY_COUNT(sMainMenuActions), 10, 0, MainMenu_Select);

    HideStartMenu();
    return 1;
}

static u8 WaitForDebugFlyMapFade(void)
{
    if (gPaletteFade.active == FALSE)
    {
        ClearMirageTowerPulseBlendEffect();
        CleanupOverworldWindowsAndTilemaps();
        SetMainCallback2(CB2_OpenDebugFlyMap);
        return 1;
    }
    return 0;
}

u8 OpenDebugFlyMap(void)
{
    FadeScreen(FADE_TO_BLACK, 0);
    gMenuCallback = WaitForDebugFlyMapFade;
    return 0;
}

#endif // DEBUG
