#ifdef DEBUG

#include "global.h"
#include "debug_menu_bmp.h"
#include "debug_message.h"
#include "apprentice.h"
#include "data.h"
#include "debug_menu.h"
#include "event_object_lock.h"
#include "event_object_movement.h"
#include "script.h"
#include "debug_menu_internal.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "pokemon.h"
#include "secret_base.h"
#include "string_util.h"
#include "task.h"
#include "window.h"
#include "tv.h"
#include "constants/battle.h"
#include "constants/battle_frontier.h"
#include "constants/contest.h"
#include "constants/easy_chat.h"
#include "constants/items.h"
#include "constants/layouts.h"
#include "constants/region_map_sections.h"
#include "constants/tv.h"

enum
{
    BMPWIN_FRAME,
    BMPWIN_X = 1, BMPWIN_Y = 1, BMPWIN_W = 16, BMPWIN_H = 18,
    BMPWIN_PAL = 15, BMPWIN_CGX = 1,
};

static const struct WindowTemplate sLocWindowTemplate = {
    BMPWIN_FRAME, BMPWIN_X, BMPWIN_Y, BMPWIN_W, BMPWIN_H,
    BMPWIN_PAL, BMPWIN_CGX,
};

static const struct ListMenuTemplate sLocListTemplate = {
    .items = NULL,
    .moveCursorFunc = NULL,
    .itemPrintFunc = NULL,
    .totalItems = 0,
    .maxShowed = BMPWIN_H / 2,
    .windowId = 0,
    .header_X = 0,
    .item_X = 8,
    .cursor_X = 0,
    .upText_Y = 1,
    .cursorPal = TEXT_COLOR_DARK_GRAY,
    .fillValue = TEXT_COLOR_LIGHT_GRAY,
    .cursorShadowPal = TEXT_COLOR_LIGHT_GRAY,
    .lettersSpacing = 0,
    .itemVerticalPadding = 0,
    .scrollMultiple = LIST_MULTIPLE_SCROLL_DPAD,
    .fontId = FONT_NORMAL,
    .cursorKind = 0,
};

struct LocMenu
{
    const struct ListMenuItem *list;
    s32 count;
    void (*func)(u32 v);
};

struct LocMenuState
{
    const struct LocMenu *menu;
    u16 listPos, cursorPos;
};

enum { MENU_STACK_MAX = 16 };
enum { TV_PATTERN_MAX = 32, TV_PATTERN_STR_BUF_SIZ = 512 };

struct LocState
{
    u8 taskId;
    u8 locWindowId;
    u8 listTaskId;
    u8 stackPos;
    struct LocMenuState menuStack[MENU_STACK_MAX];
    u8 tvLangJapanese;
    u8 tvType;
    u8 tvPattern;
    struct LocMenu tvPatternMenu;
    struct ListMenuItem tvPatternItems[TV_PATTERN_MAX + 1];
    u8 tvPatternStrBuf[TV_PATTERN_STR_BUF_SIZ];
} *sLocState;

static void Loc_Quit(void);
static void Task_LocalizationMenu(u8 id);
static void Loc_PushMenu(const struct LocMenu *menu);
static void Loc_PopMenu(void);
static void Loc_CreateMenu(void);
static void Loc_RemoveMenu(void);

enum { ID_EXIT = 0xffffffff };

static const u8 sText_Exit[] = _("exit");

static const struct LocMenu sTopMenu;

u8 DebugAction_Localization(void)
{
    DebugMenu_Exit();

    FreezeObjectEvents();
    LockPlayerFieldControls();

    sLocState = AllocZeroed(sizeof *sLocState);

    sLocState->taskId = CreateTask(Task_LocalizationMenu, 0xff);

    sLocState->locWindowId = AddWindow(&sLocWindowTemplate);

    sLocState->menuStack[0].menu = &sTopMenu;
    Loc_CreateMenu();

    PutWindowTilemap(sLocState->locWindowId);
    CopyWindowToVram(sLocState->locWindowId, COPYWIN_FULL);

    return 1;
}

static void Loc_Quit(void)
{

    Loc_RemoveMenu();

    ClearStdWindowAndFrameToTransparent(sLocState->locWindowId, TRUE);
    ClearWindowTilemap(sLocState->locWindowId);
    RemoveWindow(sLocState->locWindowId);

    DestroyTask(sLocState->taskId);

    Free(sLocState);

    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

static void Task_LocalizationMenu(u8 id)
{
    u32 v;

    v = ListMenu_ProcessInput(sLocState->listTaskId);

    if (gMain.newKeys & A_BUTTON)
    {
        if (v == ID_EXIT)
            Loc_Quit();
        else
            sLocState->menuStack[sLocState->stackPos].menu->func(v);
    }
    else if (gMain.newKeys & B_BUTTON)
        Loc_PopMenu();
}

static void Loc_PushMenu(const struct LocMenu *menu)
{
    struct LocMenuState *mstat;

    if (sLocState->stackPos >= MENU_STACK_MAX - 1)
        return;

    Loc_RemoveMenu();

    mstat = &sLocState->menuStack[++sLocState->stackPos];
    mstat->menu = menu;
    mstat->listPos = 0;
    mstat->cursorPos = 0;
    Loc_CreateMenu();
}

static void Loc_PopMenu(void)
{

    if (sLocState->stackPos <= 0) {
        Loc_Quit();
        return;
    }

    Loc_RemoveMenu();

    sLocState->stackPos--;
    Loc_CreateMenu();
}

static void Loc_CreateMenu(void)
{
    struct ListMenuTemplate blh;
    struct LocMenuState *mstat;

    mstat = &sLocState->menuStack[sLocState->stackPos];
    memcpy(&blh, &sLocListTemplate, sizeof blh);
    blh.items = mstat->menu->list;
    blh.totalItems = mstat->menu->count;
    blh.windowId = sLocState->locWindowId;
    sLocState->listTaskId = ListMenuInit(&blh, mstat->listPos, mstat->cursorPos);
}

static void Loc_RemoveMenu(void)
{
    struct LocMenuState *mstat;

    mstat = &sLocState->menuStack[sLocState->stackPos];
    DestroyListMenuTask(sLocState->listTaskId, &mstat->listPos, &mstat->cursorPos);
}

static const u8 sText_SecretBase[] = _("secret base");
static const u8 sText_TvEvent[] = _("TV event");
static const u8 sText_StockTrainer[] = _("stock trainer");
static const u8 sText_Pupil[] = _("pupil");

enum
{
    ID_TOP_SECRET_BASE, ID_TOP_TV_EVENT, ID_TOP_STOCK_TRAINER,
    ID_TOP_PUPIL,
};

static const struct ListMenuItem sTopListItems[] = {
    { sText_SecretBase, ID_TOP_SECRET_BASE },
    { sText_TvEvent, ID_TOP_TV_EVENT },
    { sText_StockTrainer, ID_TOP_STOCK_TRAINER },
    { sText_Pupil, ID_TOP_PUPIL },
    { sText_Exit, ID_EXIT },
};

static const struct LocMenu sBaseMenu;
static const struct LocMenu sTvMenu;
static const struct LocMenu sStockMenu;
static const struct LocMenu sPupilMenu;
static void Loc_SelectTop(u32 v);

static const struct LocMenu sTopMenu = {
    sTopListItems, ARRAY_COUNT(sTopListItems), Loc_SelectTop
};

static void Loc_SelectTop(u32 v)
{
    switch (v)
    {
    case ID_TOP_SECRET_BASE:
        Loc_PushMenu(&sBaseMenu);
        break;
    case ID_TOP_TV_EVENT:
        Loc_PushMenu(&sTvMenu);
        break;
    case ID_TOP_STOCK_TRAINER:
        Loc_PushMenu(&sStockMenu);
        break;
    case ID_TOP_PUPIL:
        Loc_PushMenu(&sPupilMenu);
        break;
    }
}

static const u8 sText_ClearBase[] = _("clear base data");

enum { ID_BASE_CLEAR };

static const struct ListMenuItem sBaseListItems[] = {
    { sText_ClearBase, ID_BASE_CLEAR },
    { sText_Exit, ID_EXIT },
};

static void Loc_SelectBase(u32 v);
static void Loc_ClearBaseData(void);

static const struct LocMenu sBaseMenu = {
    sBaseListItems, ARRAY_COUNT(sBaseListItems), Loc_SelectBase
};

static void Loc_SelectBase(u32 v)
{
    switch (v)
    {
    case ID_BASE_CLEAR:
        Loc_ClearBaseData();
        Loc_Quit();
        break;
    }
}

static void Loc_ClearBaseData(void)
{
    s32 i;

    for (i = 0; i < SECRET_BASES_COUNT; i++)
        ClearSecretBase(&gSaveBlock1Ptr->secretBases[i]);
}

static const u8 sText_ClearTvEvent[] = _("clear TV event");
static const u8 sText_SetTvEvent[] = _("set TV event");

enum { ID_TV_TOP_CLEAR, ID_TV_TOP_SET };

static const struct ListMenuItem sTvTopListItems[] = {
    { sText_SetTvEvent, ID_TV_TOP_SET },
    { sText_ClearTvEvent, ID_TV_TOP_CLEAR },
    { sText_Exit, ID_EXIT },
};

static void Loc_SelectTvTop(u32 v);

static const struct LocMenu sTvMenu = {
    sTvTopListItems, ARRAY_COUNT(sTvTopListItems), Loc_SelectTvTop
};

static const struct LocMenu sTvLangMenu;
static void Loc_ClearTvData(void);

static void Loc_SelectTvTop(u32 v)
{
    switch (v)
    {
    case ID_TV_TOP_CLEAR:
        Loc_ClearTvData();
        Loc_Quit();
        break;
    case ID_TV_TOP_SET:
        Loc_PushMenu(&sTvLangMenu);
        break;
    }
}

static void Loc_ClearTvData(void)
{
    memset(&gSaveBlock1Ptr->tvShows, 0, sizeof gSaveBlock1Ptr->tvShows);
}

static const u8 sText_TvJapanese[] = _("japanese");
static const u8 sText_TvInternational[] = _("international");

enum { ID_TV_LANG_JAPANESE, ID_TV_LANG_INTERNATIONAL };

static const struct ListMenuItem sTvLangListItems[] = {
    { sText_TvJapanese, ID_TV_LANG_JAPANESE },
    { sText_TvInternational, ID_TV_LANG_INTERNATIONAL },
    { sText_Exit, ID_EXIT },
};

static void Loc_SelectTvLang(u32 v);

static const struct LocMenu sTvLangMenu = {
    sTvLangListItems, ARRAY_COUNT(sTvLangListItems), Loc_SelectTvLang
};

static const struct LocMenu sTvTypeMenu;

static void Loc_SelectTvLang(u32 v)
{
    sLocState->tvLangJapanese = v == ID_TV_LANG_JAPANESE;
    Loc_PushMenu(&sTvTypeMenu);
}

static const u8 sText_TvTypePokemon[] = _("TV01 pokemon");
static const u8 sText_TvTypeRecently[] = _("TV02 recently");
static const u8 sText_TvTypeClub[] = _("TV03 club");
static const u8 sText_TvTypeGymLeader[] = _("TV04 gymleader");
static const u8 sText_TvTypeName[] = _("TV05 name");
static const u8 sText_TvTypeContest[] = _("TV06 contest");
static const u8 sText_TvTypeTower[] = _("TV07 tower");
static const u8 sText_TvTypeLinkContest[] = _("TV08 tsushin contest");
static const u8 sText_TvTypeRecentPokeblocks[] = _("TV09 latter porock");
static const u8 sText_TvTypeLinkTrade[] = _("TV10 tsushin");
static const u8 sText_TvTypeFanClub[] = _("TV11 fanclub");
static const u8 sText_TvTypeContestLady[] = _("TV12 cont onee");
static const u8 sText_TvTypePokemonToday[] = _("TV13 getpoke");
static const u8 sText_TvTypeShop[] = _("TV14 shop");
static const u8 sText_TvTypeFailed[] = _("TV15 failed");
static const u8 sText_TvTypeFishing[] = _("TV16 fishing");
static const u8 sText_TvTypeOneDay[] = _("TV17 oneday");
static const u8 sText_TvTypeContinue[] = _("TV18 continue");
static const u8 sText_TvTypeBadFashion[] = _("TV19 bad fashion");
static const u8 sText_TvTypeGetItem[] = _("TV20 get item");
static const u8 sText_TvTypeCoinGame[] = _("TV21 coingame");
static const u8 sText_TvTypeRarePokemon[] = _("TV22 rarepoke");
static const u8 sText_TvTypeSecretBaseVisit[] = _("TV23 kiti2");
static const u8 sText_TvTypeLottery[] = _("TV24 kuzibiki");
static const u8 sText_TvTypePokemonTodayFailed[] = _("TV25 dame btl");
static const u8 sText_TvTypeFan[] = _("TV26 fan");
static const u8 sText_TvTypeRibbon[] = _("TV27 ribbon");
static const u8 sText_TvTypeTowerRecord[] = _("TV28 tower rec");
static const u8 sText_TvTypeOneDayCount[] = _("TV29 oneday count");
static const u8 sText_TvTypeSecretBaseSecrets[] = _("TV30 kiti1");
static const u8 sText_TvTypeSafari[] = _("TV31 safari");
static const u8 sText_TvTypeGenerating[] = _("TV32 generating");

enum
{
    ID_TV_TYPE_POKEMON,
    ID_TV_TYPE_RECENTLY,
    ID_TV_TYPE_CLUB,
    ID_TV_TYPE_GYM_LEADER,
    ID_TV_TYPE_NAME,
    ID_TV_TYPE_CONTEST,
    ID_TV_TYPE_TOWER,
    ID_TV_TYPE_LINK_CONTEST,
    ID_TV_TYPE_RECENT_POKEBLOCKS,
    ID_TV_TYPE_LINK_TRADE,
    ID_TV_TYPE_FANCLUB,
    ID_TV_TYPE_CONTEST_LADY,
    ID_TV_TYPE_POKEMON_TODAY,
    ID_TV_TYPE_SHOP,
    ID_TV_TYPE_FAILED,
    ID_TV_TYPE_FISHING,
    ID_TV_TYPE_ONE_DAY,
    ID_TV_TYPE_CONTINUE,
    ID_TV_TYPE_BAD_FASHION,
    ID_TV_TYPE_GET_ITEM,
    ID_TV_TYPE_COIN_GAME,
    ID_TV_TYPE_RARE_POKEMON,
    ID_TV_TYPE_SECRET_BASE_VISIT,
    ID_TV_TYPE_LOTTERY,
    ID_TV_TYPE_POKEMON_TODAY_FAILED,
    ID_TV_TYPE_FAN,
    ID_TV_TYPE_RIBBON,
    ID_TV_TYPE_TOWER_REC,
    ID_TV_TYPE_ONE_DAY_COUNT,
    ID_TV_TYPE_SECRET_BASE_SECRETS,
    ID_TV_TYPE_SAFARI,
    ID_TV_TYPE_GENERATING,
};

static const struct ListMenuItem sTvTypeListItems[] = {
    { sText_TvTypePokemon, ID_TV_TYPE_POKEMON },
    { sText_TvTypeRecently, ID_TV_TYPE_RECENTLY },
    { sText_TvTypeClub, ID_TV_TYPE_CLUB },
    { sText_TvTypeGymLeader, ID_TV_TYPE_GYM_LEADER },
    { sText_TvTypeName, ID_TV_TYPE_NAME },
    { sText_TvTypeContest, ID_TV_TYPE_CONTEST },
    { sText_TvTypeTower, ID_TV_TYPE_TOWER },
    { sText_TvTypeLinkContest, ID_TV_TYPE_LINK_CONTEST },
    { sText_TvTypeRecentPokeblocks, ID_TV_TYPE_RECENT_POKEBLOCKS },
    { sText_TvTypeLinkTrade, ID_TV_TYPE_LINK_TRADE },
    { sText_TvTypeFanClub, ID_TV_TYPE_FANCLUB },
    { sText_TvTypeContestLady, ID_TV_TYPE_CONTEST_LADY },
    { sText_TvTypePokemonToday, ID_TV_TYPE_POKEMON_TODAY },
    { sText_TvTypeShop, ID_TV_TYPE_SHOP },
    { sText_TvTypeFailed, ID_TV_TYPE_FAILED },
    { sText_TvTypeFishing, ID_TV_TYPE_FISHING },
    { sText_TvTypeOneDay, ID_TV_TYPE_ONE_DAY },
    { sText_TvTypeContinue, ID_TV_TYPE_CONTINUE },
    { sText_TvTypeBadFashion, ID_TV_TYPE_BAD_FASHION },
    { sText_TvTypeGetItem, ID_TV_TYPE_GET_ITEM },
    { sText_TvTypeCoinGame, ID_TV_TYPE_COIN_GAME },
    { sText_TvTypeRarePokemon, ID_TV_TYPE_RARE_POKEMON },
    { sText_TvTypeSecretBaseVisit, ID_TV_TYPE_SECRET_BASE_VISIT },
    { sText_TvTypeLottery, ID_TV_TYPE_LOTTERY },
    { sText_TvTypePokemonTodayFailed, ID_TV_TYPE_POKEMON_TODAY_FAILED },
    { sText_TvTypeFan, ID_TV_TYPE_FAN },
    { sText_TvTypeRibbon, ID_TV_TYPE_RIBBON },
    { sText_TvTypeTowerRecord, ID_TV_TYPE_TOWER_REC },
    { sText_TvTypeOneDayCount, ID_TV_TYPE_ONE_DAY_COUNT },
    { sText_TvTypeSecretBaseSecrets, ID_TV_TYPE_SECRET_BASE_SECRETS },
    { sText_TvTypeSafari, ID_TV_TYPE_SAFARI },
    { sText_TvTypeGenerating, ID_TV_TYPE_GENERATING },
    { sText_Exit, ID_EXIT },
};

static void Loc_SelectTvType(u32 v);
static void Loc_SetupTvPatternMenu(u32 v);

static const struct LocMenu sTvTypeMenu = {
    sTvTypeListItems, ARRAY_COUNT(sTvTypeListItems), Loc_SelectTvType
};

static void Loc_SelectTvType(u32 v)
{
    sLocState->tvType = v;
    Loc_SetupTvPatternMenu(v);
    Loc_PushMenu(&sLocState->tvPatternMenu);
}

static const u8 sTvPatternCounts[] = {
    1,
    1,
    3,
    1,
    8,
    4,
    6,
   16,
   10,
    3,
    4,
    3,
    3,
    8,
    3,
    2,
    2,
    4,
    2,
    2,
    4,
    5,
    5,
    4,
    4,
   10,
   10,
   13,
    7,
    7,
    6,
    5,
};

static void Loc_CreateSelectedTvShow(void);

static void Loc_SelectTvPattern(u32 v)
{
    sLocState->tvPattern = v;
    Loc_CreateSelectedTvShow();
    Loc_Quit();
}

static void Loc_SetupTvPatternMenu(u32 v)
{
    u8 patternStr[] = _("pattern 00");
    struct ListMenuItem *list;
    struct LocMenu *menu;
    u8 *bufp;
    s32 i, num, scnt, slen;

    if ((num = sTvPatternCounts[v]) > TV_PATTERN_MAX)
        num = TV_PATTERN_MAX;

    list = sLocState->tvPatternItems;
    slen = StringLength(patternStr) + 1;
    scnt = 0;
    bufp = sLocState->tvPatternStrBuf;

    for (i = 0; i < num; i++) {
        if (scnt + slen > TV_PATTERN_STR_BUF_SIZ)
            break;
        patternStr[slen - 3] = CHAR_0 + (i / 10);
        patternStr[slen - 2] = CHAR_0 + (i % 10);
        StringCopy(&bufp[scnt], patternStr);
        list[i].name = &bufp[scnt];
        list[i].id = i;
        scnt += slen;
    }
    list[i].name = sText_Exit;
    list[i].id = ID_EXIT;

    menu = &sLocState->tvPatternMenu;
    menu->list = list;
    menu->count = num + 1;
    menu->func = Loc_SelectTvPattern;
}

static void Loc_SetTvDataPokemon(void);
static void Loc_SetTvDataRecently(void);
static void Loc_SetTvDataClub(void);
static void Loc_SetTvDataGymLeader(void);
static void Loc_SetTvDataName(void);
static void Loc_SetTvDataContest(void);
static void Loc_SetTvDataTower(void);
static void Loc_SetTvDataLinkContest(void);
static void Loc_SetTvDataRecentPokeblocks(void);
static void Loc_SetTvDataLinkTrade(void);
static void Loc_SetTvDataFanClub(void);
static void Loc_SetTvDataContestLady(void);
static void Loc_SetTvDataPokemonToday(void);
static void Loc_SetTvDataShop(void);
static void Loc_SetTvDataFailed(void);
static void Loc_SetTvDataFishing(void);
static void Loc_SetTvDataOneDay(void);
static void Loc_SetTvDataContinue(void);
static void Loc_SetTvDataBadFashion(void);
static void Loc_SetTvDataGetItem(void);
static void Loc_SetTvDataCoinGame(void);
static void Loc_SetTvDataRarePokemon(void);
static void Loc_SetTvDataSecretBaseVisit(void);
static void Loc_SetTvDataLottery(void);
static void Loc_SetTvDataPokemonTodayFailed(void);
static void Loc_SetTvDataFan(void);
static void Loc_SetTvDataRibbon(void);
static void Loc_SetTvDataTowerRecord(void);
static void Loc_SetTvDataOneDayCount(void);
static void Loc_SetTvDataSecretBaseSecrets(void);
static void Loc_SetTvDataSafari(void);
static void Loc_SetTvDataGenerating(void);

static void (* const sTvCreateFuncs[])(void) = {
    Loc_SetTvDataPokemon,
    Loc_SetTvDataRecently,
    Loc_SetTvDataClub,
    Loc_SetTvDataGymLeader,
    Loc_SetTvDataName,
    Loc_SetTvDataContest,
    Loc_SetTvDataTower,
    Loc_SetTvDataLinkContest,
    Loc_SetTvDataRecentPokeblocks,
    Loc_SetTvDataLinkTrade,
    Loc_SetTvDataFanClub,
    Loc_SetTvDataContestLady,
    Loc_SetTvDataPokemonToday,
    Loc_SetTvDataShop,
    Loc_SetTvDataFailed,
    Loc_SetTvDataFishing,
    Loc_SetTvDataOneDay,
    Loc_SetTvDataContinue,
    Loc_SetTvDataBadFashion,
    Loc_SetTvDataGetItem,
    Loc_SetTvDataCoinGame,
    Loc_SetTvDataRarePokemon,
    Loc_SetTvDataSecretBaseVisit,
    Loc_SetTvDataLottery,
    Loc_SetTvDataPokemonTodayFailed,
    Loc_SetTvDataFan,
    Loc_SetTvDataRibbon,
    Loc_SetTvDataTowerRecord,
    Loc_SetTvDataOneDayCount,
    Loc_SetTvDataSecretBaseSecrets,
    Loc_SetTvDataSafari,
    Loc_SetTvDataGenerating,
};

static void Loc_CreateSelectedTvShow(void)
{
    sTvCreateFuncs[sLocState->tvType]();
}

static void *Loc_GetSelfTvShow(void)
{
    TVShow *p;
    s32 i;

    for (i = 0; i < NUM_NORMAL_TVSHOW_SLOTS; i++) {
        p = &gSaveBlock1Ptr->tvShows[i];
        if (p->common.kind == TVSHOW_OFF_AIR)
            return p;
    }
    return &gSaveBlock1Ptr->tvShows[NUM_NORMAL_TVSHOW_SLOTS - 1];
}

static void *Loc_GetPartnerTvShow(void)
{
    TVShow *p;
    s32 i;

    for (i = NUM_NORMAL_TVSHOW_SLOTS; i < TV_SHOWS_COUNT - 1; i++) {
        p = &gSaveBlock1Ptr->tvShows[i];
        if (p->common.kind == TVSHOW_OFF_AIR)
            return p;
    }
    return &gSaveBlock1Ptr->tvShows[TV_SHOWS_COUNT - 2];
}

static void Loc_SetEasyChatWords(u16 *p, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++)
        *p++ = EC_WORD(EC_GROUP_GREETINGS, i);
}

static void Loc_SetPlayerId(u8 *p)
{
    u16 id = GetPlayerIDAsU32();

    p[0] = id & 0xff;
    p[1] = (id >> 8) & 0xff;
}

static void Loc_SetPlayerName(u8 *name, u8 *country)
{
    static const u8 jpName[] = _("アイウエオ");

    if (sLocState->tvLangJapanese)
    {
        StringCopy(name, jpName);
        *country = LANGUAGE_JAPANESE;
    }
    else
    {
        StringCopy(name, gSaveBlock2Ptr->playerName);
        *country = GAME_LANGUAGE;
    }
}

static void Loc_SetPartnerName(u8 *name, u8 *country)
{
    static const u8 jpName[] = _("ガギグゲゴ");
    static const u8 enName[] = _("ABCDEF/");

    if (sLocState->tvLangJapanese)
    {
        StringCopy(name, jpName);
        *country = LANGUAGE_JAPANESE;
    }
    else
    {
        StringCopy(name, enName);
        *country = GAME_LANGUAGE;
    }
}

static void Loc_SetPokemonName(u8 *name, u8 *country)
{
    static const u8 jpName[] = _("パピプペポ");
    static const u8 enName[] = _("0123456789");

    if (sLocState->tvLangJapanese)
    {
        StringCopy(name, jpName);
        *country = LANGUAGE_JAPANESE;
    }
    else
    {
        StringCopy(name, enName);
        *country = GAME_LANGUAGE;
    }
}

static void *Loc_InitNormalTvShow(s32 type)
{
    TVShow *p;

    p = Loc_GetSelfTvShow();
    p->common.kind = type;
    p->common.active = TRUE;
    Loc_SetPlayerId(&p->common.srcTrainerIdLo);
    Loc_SetPlayerId(&p->common.trainerIdLo);

    return p;
}

static void *Loc_InitSecretTvShow(s32 type)
{
    TVShow *p;

    p = Loc_GetPartnerTvShow();
    p->common.kind = type;
    p->common.active = TRUE;
    Loc_SetPlayerId(&p->common.srcTrainerId2Lo);
    Loc_SetPlayerId(&p->common.srcTrainerIdLo);
    Loc_SetPlayerId(&p->common.trainerIdLo);

    return p;
}

static void Loc_SetTvDataPokemon(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_FAN_CLUB_LETTER);
    show->fanclubLetter.species = 25;
    Loc_SetPlayerName(show->fanclubLetter.playerName, &show->fanclubLetter.language);
    Loc_SetEasyChatWords(show->fanclubLetter.words, ARRAY_COUNT(show->fanclubLetter.words));
}

static void Loc_SetTvDataRecently(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_RECENT_HAPPENINGS);
    show->recentHappenings.species = 0;
    Loc_SetPlayerName(show->recentHappenings.playerName, &show->recentHappenings.language);
    Loc_SetEasyChatWords(show->recentHappenings.words, ARRAY_COUNT(show->recentHappenings.words));
}

static void Loc_SetTvDataClub(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_PKMN_FAN_CLUB_OPINIONS);
    show->fanclubOpinions.species = 25;
    show->fanclubOpinions.friendshipHighNybble = 0;
    if ((show->fanclubOpinions.questionAsked = sLocState->tvPattern) > 3)
        show->fanclubOpinions.questionAsked = 0;
    Loc_SetPlayerName(show->fanclubOpinions.playerName, &show->fanclubOpinions.language);
    Loc_SetPokemonName(show->fanclubOpinions.nickname, &show->fanclubOpinions.pokemonNameLanguage);
    Loc_SetEasyChatWords(show->fanclubOpinions.words, ARRAY_COUNT(show->fanclubOpinions.words));
}

static void Loc_SetTvDataGymLeader(void)
{
}

static void Loc_SetTvDataName(void)
{
    TVShow *show;

    if (StringLength(gSaveBlock2Ptr->playerName) < 2)
        return;

    show = Loc_InitNormalTvShow(TVSHOW_NAME_RATER_SHOW);
    show->nameRaterShow.species = 25;
    show->nameRaterShow.random = sLocState->tvPattern % 3;
    show->nameRaterShow.random2 = 0;
    show->nameRaterShow.randomSpecies = 52;
    Loc_SetPlayerName(show->nameRaterShow.trainerName, &show->nameRaterShow.language);
    Loc_SetPokemonName(show->nameRaterShow.pokemonName, &show->nameRaterShow.pokemonNameLanguage);
    show->nameRaterShow.pokemonName[0] += sLocState->tvPattern;
}

static void Loc_SetTvDataContest(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_BRAVO_TRAINER_POKEMON_PROFILE);
    show->bravoTrainer.species = 25;
    switch (sLocState->tvPattern)
    {
    case 0:
        show->bravoTrainer.contestCategory = CONTEST_CATEGORY_COOL;
        show->bravoTrainer.contestRank = CONTEST_RANK_NORMAL;
        show->bravoTrainer.move = 2;
        show->bravoTrainer.contestResult = 0;
        break;
    case 1:
        show->bravoTrainer.contestCategory = CONTEST_CATEGORY_BEAUTY;
        show->bravoTrainer.contestRank = CONTEST_RANK_SUPER;
        show->bravoTrainer.move = 0;
        show->bravoTrainer.contestResult = 1;
        break;
    case 2:
        show->bravoTrainer.contestCategory = CONTEST_CATEGORY_CUTE;
        show->bravoTrainer.contestRank = CONTEST_RANK_HYPER;
        show->bravoTrainer.move = 2;
        show->bravoTrainer.contestResult = 2;
        break;
    case 3:
    default:
        show->bravoTrainer.contestCategory = CONTEST_CATEGORY_SMART;
        show->bravoTrainer.contestRank = CONTEST_RANK_MASTER;
        show->bravoTrainer.move = 0;
        show->bravoTrainer.contestResult = 3;
        break;
    }
    Loc_SetPlayerName(show->bravoTrainer.playerName, &show->bravoTrainer.language);
    if (sLocState->tvPattern & 1)
    {
        StringCopy(show->bravoTrainer.pokemonNickname, gSpeciesNames[show->bravoTrainer.species]);
        show->bravoTrainer.pokemonNameLanguage = GAME_LANGUAGE;
    }
    else
        Loc_SetPokemonName(show->bravoTrainer.pokemonNickname, &show->bravoTrainer.pokemonNameLanguage);
    Loc_SetEasyChatWords(show->bravoTrainer.words, ARRAY_COUNT(show->bravoTrainer.words));
}

static void Loc_SetTvDataTower(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_BRAVO_TRAINER_BATTLE_TOWER_PROFILE);
    show->bravoTrainerTower.species = 25;
    show->bravoTrainerTower.defeatedSpecies = 52;
    switch (sLocState->tvPattern)
    {
    case 0:
        show->bravoTrainerTower.numFights = 33;
        show->bravoTrainerTower.btLevel = 50;
        show->bravoTrainerTower.interviewResponse = 0;
        show->bravoTrainerTower.wonTheChallenge = B_OUTCOME_WON;
        break;
    case 1:
        show->bravoTrainerTower.numFights = 7;
        show->bravoTrainerTower.btLevel = 100;
        show->bravoTrainerTower.interviewResponse = 1;
        show->bravoTrainerTower.wonTheChallenge = B_OUTCOME_WON;
        break;
    case 2:
        show->bravoTrainerTower.numFights = 55;
        show->bravoTrainerTower.btLevel = 100;
        show->bravoTrainerTower.interviewResponse = 0;
        show->bravoTrainerTower.wonTheChallenge = B_OUTCOME_LOST;
        break;
    case 3:
        show->bravoTrainerTower.numFights = 7;
        show->bravoTrainerTower.btLevel = 50;
        show->bravoTrainerTower.interviewResponse = 1;
        show->bravoTrainerTower.wonTheChallenge = B_OUTCOME_LOST;
        break;
    case 4:
        show->bravoTrainerTower.numFights = 2;
        show->bravoTrainerTower.btLevel = 50;
        show->bravoTrainerTower.interviewResponse = 0;
        show->bravoTrainerTower.wonTheChallenge = B_OUTCOME_LOST;
        break;
    case 5:
    default:
        show->bravoTrainerTower.numFights = 3;
        show->bravoTrainerTower.btLevel = 100;
        show->bravoTrainerTower.interviewResponse = 1;
        show->bravoTrainerTower.wonTheChallenge = B_OUTCOME_LOST;
        break;
    }
    Loc_SetPlayerName(show->bravoTrainerTower.playerName, &show->bravoTrainerTower.playerLanguage);
    Loc_SetPartnerName(show->bravoTrainerTower.opponentName, &show->bravoTrainerTower.opponentLanguage);
    Loc_SetEasyChatWords(show->bravoTrainerTower.words, 1);
}

static void Loc_SetTvDataLinkContest(void)
{
    TVShow *show;
    s32 pat;

    show = Loc_InitNormalTvShow(TVSHOW_CONTEST_LIVE_UPDATES);
    show->contestLiveUpdates.losingSpecies = 52;
    if ((pat = sLocState->tvPattern) < 8)
    {
        show->contestLiveUpdates.loserAppealFlag = 1 << pat;
        switch (pat % 4)
        {
        case 0:
            show->contestLiveUpdates.round1Placing = 0;
            show->contestLiveUpdates.round2Placing = 0;
            break;
        case 1:
            show->contestLiveUpdates.round1Placing = 3;
            show->contestLiveUpdates.round2Placing = 3;
            break;
        case 2:
            show->contestLiveUpdates.round1Placing = 2;
            show->contestLiveUpdates.round2Placing = 1;
            break;
        case 3:
        default:
            show->contestLiveUpdates.round1Placing = 1;
            show->contestLiveUpdates.round2Placing = 2;
            break;
        }
        show->contestLiveUpdates.winnerAppealFlag = 1 << pat;
        show->contestLiveUpdates.category = CONTEST_CATEGORY_COOL;
    }
    else if (pat < 12)
    {
        show->contestLiveUpdates.loserAppealFlag = 1;
        show->contestLiveUpdates.round1Placing = 0;
        show->contestLiveUpdates.round2Placing = 0;
        show->contestLiveUpdates.winnerAppealFlag = 1;
        show->contestLiveUpdates.category = CONTEST_CATEGORY_COOL + pat - 8 + 1;
    }
    else
    {
        show->contestLiveUpdates.loserAppealFlag = 1;
        show->contestLiveUpdates.round1Placing = 0;
        show->contestLiveUpdates.round2Placing = 0;
        show->contestLiveUpdates.winnerAppealFlag = 4;
        show->contestLiveUpdates.category = CONTEST_CATEGORY_COOL + pat - 12 + 1;
    }
    show->contestLiveUpdates.move = 2;
    show->contestLiveUpdates.winningSpecies = 25;
    Loc_SetPlayerName(show->contestLiveUpdates.winningTrainerName, &show->contestLiveUpdates.winningTrainerLanguage);
    Loc_SetPartnerName(show->contestLiveUpdates.losingTrainerName, &show->contestLiveUpdates.losingTrainerLanguage);
}

static void Loc_SetTvDataRecentPokeblocks(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_3_CHEERS_FOR_POKEBLOCKS);
    switch (sLocState->tvPattern)
    {
    case 0:
        show->threeCheers.sheen = 25;
        break;
    case 1:
        show->threeCheers.sheen = 23;
        break;
    case 2:
    case 3:
    case 4:
        show->threeCheers.sheen = 21;
        break;
    case 5:
        show->threeCheers.sheen = 17;
        break;
    case 6:
        show->threeCheers.sheen = 14;
        break;
    case 7:
    case 8:
    case 9:
        show->threeCheers.sheen = 13;
        break;
    }
    show->threeCheers.flavor = sLocState->tvPattern % 5;
    show->threeCheers.color = 0;
    Loc_SetPlayerName(show->threeCheers.playerName, &show->threeCheers.language);
    Loc_SetPartnerName(show->threeCheers.worstBlenderName, &show->threeCheers.worstBlenderLanguage);
}

static void Loc_SetTvDataLinkTrade(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_BATTLE_UPDATE);
    show->battleUpdate.speciesOpponent = 52;
    show->battleUpdate.move = 2;
    show->battleUpdate.speciesPlayer = 25;
    show->battleUpdate.battleType = sLocState->tvPattern;
    Loc_SetPlayerName(show->battleUpdate.playerName, &show->battleUpdate.language);
    Loc_SetPartnerName(show->battleUpdate.linkOpponentName, &show->battleUpdate.linkOpponentLanguage);
}

static void Loc_SetTvDataFanClub(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_FAN_CLUB_SPECIAL);
    switch (sLocState->tvPattern)
    {
    case 0:
        show->fanClubSpecial.score = 90;
        break;
    case 1:
        show->fanClubSpecial.score = 70;
        break;
    case 2:
        show->fanClubSpecial.score = 30;
        break;
    case 3:
    default:
        show->fanClubSpecial.score = 10;
        break;
    }
    Loc_SetPlayerId(&show->fanClubSpecial.idLo);
    Loc_SetPlayerName(show->fanClubSpecial.playerName, &show->fanClubSpecial.language);
    Loc_SetPartnerName(show->fanClubSpecial.idolName, &show->fanClubSpecial.idolNameLanguage);
    Loc_SetEasyChatWords(show->fanClubSpecial.words, 1);
}

static void Loc_SetTvDataContestLady(void)
{
    TVShow *show;

    show = Loc_InitNormalTvShow(TVSHOW_LILYCOVE_CONTEST_LADY);
    show->contestLady.contestCategory = CONTEST_CATEGORY_COOL + sLocState->tvPattern;
    show->contestLady.pokeblockState = sLocState->tvPattern;
    Loc_SetPlayerName(show->contestLady.playerName, &show->contestLady.language);
    Loc_SetPokemonName(show->contestLady.nickname, &show->contestLady.pokemonNameLanguage);
}

static void Loc_SetTvDataPokemonToday(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_POKEMON_TODAY_CAUGHT);
    show->pokemonToday.species = 25;
    switch (sLocState->tvPattern)
    {
    case 0:
        show->pokemonToday.ball = ITEM_MASTER_BALL;
        show->pokemonToday.nBallsUsed = 1;
        break;
    case 1:
        show->pokemonToday.ball = ITEM_POKE_BALL;
        show->pokemonToday.nBallsUsed = 3;
        break;
    case 2:
    default:
        show->pokemonToday.ball = ITEM_REPEAT_BALL;
        show->pokemonToday.nBallsUsed = 4;
        break;
    }
    Loc_SetPlayerName(show->pokemonToday.playerName, &show->pokemonToday.language);
    Loc_SetPokemonName(show->pokemonToday.nickname, &show->pokemonToday.language2);
}

static void Loc_SetTvDataShop(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_SMART_SHOPPER);
    switch (sLocState->tvPattern)
    {
    case 0:
    case 1:
        show->smartshopperShow.itemAmounts[0] = 255;
        show->smartshopperShow.itemIds[1] = ITEM_X_ATTACK;
        show->smartshopperShow.itemIds[2] = ITEM_POKE_BALL;
        break;
    case 2:
    case 3:
        show->smartshopperShow.itemAmounts[0] = 254;
        show->smartshopperShow.itemIds[1] = 0;
        show->smartshopperShow.itemIds[2] = 0;
        break;
    case 4:
    case 5:
        show->smartshopperShow.itemAmounts[0] = 254;
        show->smartshopperShow.itemIds[1] = ITEM_X_ATTACK;
        show->smartshopperShow.itemIds[2] = 0;
        break;
    case 6:
    case 7:
    default:
        show->smartshopperShow.itemAmounts[0] = 254;
        show->smartshopperShow.itemIds[1] = ITEM_X_ATTACK;
        show->smartshopperShow.itemIds[2] = ITEM_POKE_BALL;
        break;
    }
    show->smartshopperShow.priceReduced = sLocState->tvPattern & 1;
    show->smartshopperShow.shopLocation = MAPSEC_FALLARBOR_TOWN;
    show->smartshopperShow.itemIds[0] = ITEM_MAX_REPEL;
    show->smartshopperShow.itemAmounts[1] = 128;
    show->smartshopperShow.itemAmounts[2] = 64;
    Loc_SetPlayerName(show->smartshopperShow.playerName, &show->smartshopperShow.language);
}

static void Loc_SetTvDataFailed(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_POKEMON_TODAY_FAILED);
    show->pokemonTodayFailed.species = 25;
    show->pokemonTodayFailed.species2 = 52;
    show->pokemonTodayFailed.nBallsUsed = 255;
    if (sLocState->tvPattern == 0)
        show->pokemonTodayFailed.outcome = B_OUTCOME_WON;
    else
        show->pokemonTodayFailed.outcome = B_OUTCOME_MON_FLED;
    if (sLocState->tvPattern < 2)
        show->pokemonTodayFailed.location = MAPSEC_EVER_GRANDE_CITY;
    else
        show->pokemonTodayFailed.location = MAPSEC_MAGMA_HIDEOUT;
    Loc_SetPlayerName(show->pokemonTodayFailed.playerName, &show->pokemonTodayFailed.language);
}

static void Loc_SetTvDataFishing(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_FISHING_ADVICE);
    if (sLocState->tvPattern == 0)
    {
        show->pokemonAngler.nBites = 1;
        show->pokemonAngler.nFails = 255;
    }
    else
    {
        show->pokemonAngler.nBites = 255;
        show->pokemonAngler.nFails = 1;
    }
    show->pokemonAngler.species = 25;
    Loc_SetPlayerName(show->pokemonAngler.playerName, &show->pokemonAngler.language);
}

static void Loc_SetTvDataOneDay(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_WORLD_OF_MASTERS);
    show->worldOfMasters.numPokeCaught = 65535;
    show->worldOfMasters.caughtPoke = 25;
    show->worldOfMasters.steps = 65535;
    show->worldOfMasters.species = 52;
    if (sLocState->tvPattern == 0)
        show->worldOfMasters.location = MAPSEC_ROUTE_116;
    else
        show->worldOfMasters.location = MAPSEC_AQUA_HIDEOUT;
    Loc_SetPlayerName(show->worldOfMasters.playerName, &show->worldOfMasters.language);
}

static void Loc_SetTvDataContinue(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_TODAYS_RIVAL_TRAINER);
    show->rivalTrainer.dexCount = 123;
    switch (sLocState->tvPattern)
    {
    case 0:
        show->rivalTrainer.badgeCount = 0;
        show->rivalTrainer.nSilverSymbols = 0;
        show->rivalTrainer.nGoldSymbols = 0;
        show->rivalTrainer.location = MAPSEC_SECRET_BASE;
        show->rivalTrainer.battlePoints = 0;
        show->rivalTrainer.mapLayoutId = 0;
        break;
    case 1:
        show->rivalTrainer.badgeCount = 8;
        show->rivalTrainer.nSilverSymbols = 3;
        show->rivalTrainer.nGoldSymbols = 2;
        show->rivalTrainer.location = MAPSEC_DYNAMIC;
        show->rivalTrainer.battlePoints = 99;
        show->rivalTrainer.mapLayoutId = LAYOUT_SS_TIDAL_CORRIDOR;
        break;
    case 2:
        show->rivalTrainer.badgeCount = 8;
        show->rivalTrainer.nSilverSymbols = 1;
        show->rivalTrainer.nGoldSymbols = 0;
        show->rivalTrainer.location = MAPSEC_DYNAMIC;
        show->rivalTrainer.battlePoints = 1;
        show->rivalTrainer.mapLayoutId = LAYOUT_MOSSDEEP_CITY_SPACE_CENTER_2F;
        break;
    case 3:
    default:
        show->rivalTrainer.badgeCount = 8;
        show->rivalTrainer.nSilverSymbols = 0;
        show->rivalTrainer.nGoldSymbols = 1;
        show->rivalTrainer.location = MAPSEC_PETALBURG_WOODS;
        show->rivalTrainer.battlePoints = 65535;
        show->rivalTrainer.mapLayoutId = 0;
        break;
    }
    Loc_SetPlayerName(show->rivalTrainer.playerName, &show->rivalTrainer.language);
}

static void Loc_SetTvDataBadFashion(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_TREND_WATCHER);
    show->trendWatcher.gender = sLocState->tvPattern;
    Loc_SetPlayerName(show->trendWatcher.playerName, &show->trendWatcher.language);
    Loc_SetEasyChatWords(show->trendWatcher.words, ARRAY_COUNT(show->trendWatcher.words));
}

static void Loc_SetTvDataGetItem(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_TREASURE_INVESTIGATORS);
    show->treasureInvestigators.item = ITEM_X_ATTACK;
    if (sLocState->tvPattern == 0)
    {
        show->treasureInvestigators.location = MAPSEC_DYNAMIC;
        show->treasureInvestigators.mapLayoutId = LAYOUT_SS_TIDAL_CORRIDOR;
    }
    else
    {
        show->treasureInvestigators.location = MAPSEC_PETALBURG_WOODS;
        show->treasureInvestigators.mapLayoutId = LAYOUT_ROUTE103;
    }
    Loc_SetPlayerName(show->treasureInvestigators.playerName, &show->treasureInvestigators.language);
}

static void Loc_SetTvDataCoinGame(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_FIND_THAT_GAMER);
    switch (sLocState->tvPattern)
    {
    case 0:
        show->findThatGamer.whichGame = 0;
        show->findThatGamer.won = TRUE;
        show->findThatGamer.nCoins = 65535;
        break;
    case 1:
        show->findThatGamer.whichGame = 0;
        show->findThatGamer.won = FALSE;
        show->findThatGamer.nCoins = 65535;
        break;
    case 2:
        show->findThatGamer.whichGame = 1;
        show->findThatGamer.won = TRUE;
        show->findThatGamer.nCoins = 50;
        break;
    case 3:
    default:
        show->findThatGamer.whichGame = 1;
        show->findThatGamer.won = FALSE;
        show->findThatGamer.nCoins = 50;
        break;
    }
    *(u16 *)show->findThatGamer.filler_06 = 0;
    Loc_SetPlayerName(show->findThatGamer.playerName, &show->findThatGamer.language);
}

static void Loc_SetTvDataRarePokemon(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_BREAKING_NEWS);
    show->breakingNews.lastOpponentSpecies = 52;
    show->breakingNews.location = MAPSEC_PETALBURG_WOODS;
    switch (sLocState->tvPattern)
    {
    case 0:
        show->breakingNews.outcome = 0;
        show->breakingNews.lastUsedMove = 0;
        break;
    case 1:
        show->breakingNews.outcome = 1;
        show->breakingNews.lastUsedMove = 0;
        break;
    case 2:
        show->breakingNews.outcome = 1;
        show->breakingNews.lastUsedMove = 2;
        break;
    case 3:
        show->breakingNews.outcome = 2;
        show->breakingNews.lastUsedMove = 0;
        break;
    case 4:
    default:
        show->breakingNews.outcome = 3;
        show->breakingNews.lastUsedMove = 0;
        break;
    }
    show->breakingNews.caughtMonBall = ITEM_POKE_BALL;
    show->breakingNews.balls = 99;
    show->breakingNews.poke1Species = 25;
    Loc_SetPlayerName(show->breakingNews.playerName, &show->breakingNews.language);
}

static void Loc_SetTvDataSecretBaseVisit(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_SECRET_BASE_VISIT);
    switch (sLocState->tvPattern)
    {
    case 0:
        show->secretBaseVisit.avgLevel = 24;
        show->secretBaseVisit.numDecorations = 0;
        break;
    case 1:
        show->secretBaseVisit.avgLevel = 49;
        show->secretBaseVisit.numDecorations = 1;
        break;
    case 2:
        show->secretBaseVisit.avgLevel = 69;
        show->secretBaseVisit.numDecorations = 2;
        break;
    case 3:
        show->secretBaseVisit.avgLevel = 70;
        show->secretBaseVisit.numDecorations = 3;
        break;
    case 4:
    default:
        show->secretBaseVisit.avgLevel = 100;
        show->secretBaseVisit.numDecorations = 4;
        break;
    }
    show->secretBaseVisit.decorations[0] = 1;
    show->secretBaseVisit.decorations[1] = 2;
    show->secretBaseVisit.decorations[2] = 3;
    show->secretBaseVisit.decorations[3] = 4;
    show->secretBaseVisit.species = 25;
    show->secretBaseVisit.move = 2;
    Loc_SetPlayerName(show->secretBaseVisit.playerName, &show->secretBaseVisit.language);
}

static void Loc_SetTvDataLottery(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_LOTTO_WINNER);
    show->lottoWinner.item = ITEM_POKE_BALL;
    show->lottoWinner.whichPrize = sLocState->tvPattern;
    Loc_SetPlayerName(show->lottoWinner.playerName, &show->lottoWinner.language);
}

static void Loc_SetTvDataPokemonTodayFailed(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_BATTLE_SEMINAR);
    show->battleSeminar.move = 2;
    show->battleSeminar.foeSpecies = 52;
    show->battleSeminar.species = 25;
    show->battleSeminar.otherMoves[0] = 3;
    show->battleSeminar.otherMoves[1] = 4;
    show->battleSeminar.otherMoves[2] = 5;
    show->battleSeminar.betterMove = 3;
    show->battleSeminar.nOtherMoves = sLocState->tvPattern;
    Loc_SetPlayerName(show->battleSeminar.playerName, &show->battleSeminar.language);
}

static void Loc_SetTvDataFan(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_TRAINER_FAN_CLUB);
    Loc_SetPlayerName(show->trainerFanClub.playerName, &show->trainerFanClub.language);
    Loc_SetEasyChatWords(show->trainerFanClub.words, ARRAY_COUNT(show->trainerFanClub.words));

    show->common.trainerIdLo = sLocState->tvPattern;
    show->common.trainerIdHi = 0;
}

static void Loc_SetTvDataRibbon(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_CUTIES);
    switch (sLocState->tvPattern)
    {
    case 0:
        show->cuties.nRibbons = 1;
        show->cuties.selectedRibbon = 0;
        break;
    case 1:
        show->cuties.nRibbons = 9;
        show->cuties.selectedRibbon = 2;
        break;
    case 2:
        show->cuties.nRibbons = 10;
        show->cuties.selectedRibbon = 6;
        break;
    case 3:
        show->cuties.nRibbons = 19;
        show->cuties.selectedRibbon = 10;
        break;
    case 4:
        show->cuties.nRibbons = 20;
        show->cuties.selectedRibbon = 14;
        break;
    case 5:
        show->cuties.nRibbons = 99;
        show->cuties.selectedRibbon = 18;
        break;
    case 6:
        show->cuties.nRibbons = 99;
        show->cuties.selectedRibbon = 21;
        break;
    case 7:
        show->cuties.nRibbons = 99;
        show->cuties.selectedRibbon = 22;
        break;
    case 8:
        show->cuties.nRibbons = 99;
        show->cuties.selectedRibbon = 23;
        break;
    case 9:
    default:
        show->cuties.nRibbons = 99;
        show->cuties.selectedRibbon = 24;
        break;
    }
    Loc_SetPlayerName(show->cuties.playerName, &show->cuties.language);
    Loc_SetPokemonName(show->cuties.nickname, &show->cuties.pokemonNameLanguage);
}

static void Loc_SetTvDataTowerRecord(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_FRONTIER);
    show->frontier.winStreak = 99;
    show->frontier.species1 =   25;
    show->frontier.species2 =   277;
    show->frontier.species3 =   280;
    show->frontier.species4 =   283;
    show->frontier.facilityAndMode = FRONTIER_SHOW_TOWER_SINGLES + sLocState->tvPattern;
    Loc_SetPlayerName(show->frontier.playerName, &show->frontier.language);
}

static void Loc_SetTvDataOneDayCount(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_NUMBER_ONE);
    show->numberOne.count = 999;
    show->numberOne.actionIdx = sLocState->tvPattern;
    Loc_SetPlayerName(show->numberOne.playerName, &show->numberOne.language);
}

static void Loc_SetTvDataSecretBaseSecrets(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_SECRET_BASE_SECRETS);
    switch (sLocState->tvPattern)
    {
    case 0:
        show->secretBaseSecrets.stepsInBase = 1;
        show->secretBaseSecrets.flags = 0;
        break;
    case 1:
        show->secretBaseSecrets.stepsInBase = 30;
        show->secretBaseSecrets.flags = 1;
        break;
    case 2:
        show->secretBaseSecrets.stepsInBase = 100;
        show->secretBaseSecrets.flags = 3;
        break;
    case 3:
        show->secretBaseSecrets.stepsInBase = 999;
        show->secretBaseSecrets.flags = 7;
        break;
    case 4:
        show->secretBaseSecrets.stepsInBase = 999;
        show->secretBaseSecrets.flags = 0xffffffff;
        break;
    case 5:
    case 6:
    default:
        show->secretBaseSecrets.stepsInBase = 999;
        show->secretBaseSecrets.flags = 1 << 10;
        break;
    }
    show->secretBaseSecrets.item = ITEM_X_ATTACK;
    Loc_SetPlayerName(show->secretBaseSecrets.playerName, &show->secretBaseSecrets.language);
    Loc_SetPartnerName(show->secretBaseSecrets.baseOwnersName, &show->secretBaseSecrets.baseOwnersNameLanguage);

    switch (sLocState->tvPattern)
    {
    case 5:
        show->common.trainerIdLo = 0;
        break;
    case 6:
        show->common.trainerIdLo = 1;
        break;
    }
}

static void Loc_SetTvDataSafari(void)
{
    TVShow *show;

    show = Loc_InitSecretTvShow(TVSHOW_SAFARI_FAN_CLUB);
    switch (sLocState->tvPattern)
    {
    case 0:
    case 1:
        show->safariFanClub.monsCaught = 0;
        break;
    case 2:
    case 3:
        show->safariFanClub.monsCaught = 3;
        break;
    case 4:
    case 5:
    default:
        show->safariFanClub.monsCaught = 30;
        break;
    }
    show->safariFanClub.pokeblocksUsed = (sLocState->tvPattern & 1) * 10;
    Loc_SetPlayerName(show->safariFanClub.playerName, &show->safariFanClub.language);
}

static void Loc_SetTvDataGenerating(void)
{
    TVShow *show;
    const struct OutbreakPokemon *gpd;

    gpd = &gPokeOutbreakSpeciesList[sLocState->tvPattern];

    show = Loc_InitNormalTvShow(TVSHOW_MASS_OUTBREAK);
    show->massOutbreak.unused1 = 0;
    show->massOutbreak.unused3 = 0;
    show->massOutbreak.moves[0] = gpd->moves[0];
    show->massOutbreak.moves[1] = gpd->moves[1];
    show->massOutbreak.moves[2] = gpd->moves[2];
    show->massOutbreak.moves[3] = gpd->moves[3];
    show->massOutbreak.species = gpd->species;
    show->massOutbreak.unused2 = 0;
    show->massOutbreak.locationMapNum = gpd->location;
    show->massOutbreak.locationMapGroup = 0;
    show->massOutbreak.unused4 = 0;
    show->massOutbreak.probability = 50;
    show->massOutbreak.level = gpd->level;
    show->massOutbreak.unused5 = 0;
    show->massOutbreak.daysBeforeOutbreak = 0;
}

static const u8 sText_ClearMyData[] = _("clear my data");
static const u8 sText_ClearStock[] = _("clear stock");

enum { ID_STOCK_CLEAR_MYDATA, ID_STOCK_CLEAR_STOCK };

static const struct ListMenuItem sStockListItems[] = {
    { sText_ClearMyData, ID_STOCK_CLEAR_MYDATA },
    { sText_ClearStock, ID_STOCK_CLEAR_STOCK },
    { sText_Exit, ID_EXIT },
};

static void Loc_SelectStock(u32 v);
static void Loc_ClearStockPlayerData(void);
static void Loc_ClearStockTrainers(void);

static const struct LocMenu sStockMenu = {
    sStockListItems, ARRAY_COUNT(sStockListItems), Loc_SelectStock
};

static void Loc_SelectStock(u32 v)
{
    switch (v)
    {
    case ID_STOCK_CLEAR_MYDATA:
        Loc_ClearStockPlayerData();
        Loc_Quit();
        break;
    case ID_STOCK_CLEAR_STOCK:
        Loc_ClearStockTrainers();
        Loc_Quit();
        break;
    }
}

static void Loc_ClearStockPlayerData(void)
{
    memset(&gSaveBlock2Ptr->frontier.towerPlayer, 0, sizeof gSaveBlock2Ptr->frontier.towerPlayer);
}

static void Loc_ClearStockTrainers(void)
{
    memset(gSaveBlock2Ptr->frontier.towerRecords, 0, sizeof gSaveBlock2Ptr->frontier.towerRecords);
}

static const u8 sText_ClearPupil[] = _("clear pupil");

enum { ID_PUPIL_CLEAR };

static const struct ListMenuItem sPupilListItems[] = {
    { sText_ClearPupil, ID_PUPIL_CLEAR },
    { sText_Exit, ID_EXIT },
};

static void Loc_SelectPupil(u32 v);
static void Loc_ClearPupilData(void);

static const struct LocMenu sPupilMenu = {
    sPupilListItems, ARRAY_COUNT(sPupilListItems), Loc_SelectPupil
};

static void Loc_SelectPupil(u32 v)
{
    switch (v)
    {
    case ID_PUPIL_CLEAR:
        Loc_ClearPupilData();
        Loc_Quit();
        break;
    }
}

static void Loc_ClearPupilData(void)
{
    s32 i;

    memset(gSaveBlock2Ptr->apprentices, 0, sizeof gSaveBlock2Ptr->apprentices);
    for (i = 0; i < APPRENTICE_COUNT; i++)
        ResetApprenticeStruct(&gSaveBlock2Ptr->apprentices[i]);
}

#endif // DEBUG
