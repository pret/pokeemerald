#include "global.h"
#include "battle_tower.h"
#include "debug_message.h"
#include "mystery_gift_client.h"
#include "mystery_gift_server.h"
#include "mystery_gift.h"
#include "script.h"
#include "constants/characters.h"
#include "constants/game_stat.h"
#include "constants/mystery_gift.h"
#include "constants/species.h"

static const u8 sText_CanceledReadingCard[] = _("Canceled reading\nthe Card.");


#ifdef DEBUG

struct DebugMysteryGiftServerEntry
{
    enum MysteryGiftDebugServerType type;
    bool32 isCardServer;
    const struct MysteryGiftServerCmd *script;
    const u8 *name;
};

extern const struct MysteryGiftServerCmd gMysteryGiftServerScript_SendWonderNews[];
extern const struct MysteryGiftServerCmd gMysteryGiftServerScript_SendWonderCard[];

static const struct MysteryGiftServerCmd sServerScript_DebugStamp1[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp2[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp3[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp4[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp5[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp6[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp7[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp8[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp9[];
static const struct MysteryGiftServerCmd sServerScript_DebugStamp10[];
static const struct MysteryGiftServerCmd sServerScript_DebugCounter[];
static const struct MysteryGiftServerCmd sServerScript_DebugTrainerCard[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNews[];
static const struct MysteryGiftServerCmd sServerScript_DebugTrainerNews[];
static const struct MysteryGiftServerCmd sServerScript_DebugCountNews[];
static const struct MysteryGiftServerCmd sServerScript_DebugAurora[];
static const struct MysteryGiftServerCmd sServerScript_DebugMystic[];
static const struct MysteryGiftServerCmd sServerScript_DebugAltering[];
static const struct MysteryGiftServerCmd sServerScript_DebugRecord[];
static const struct MysteryGiftServerCmd sServerScript_DebugBadData[];
static const struct MysteryGiftServerCmd sServerScript_DebugOldSeaMap[];

static const struct DebugMysteryGiftServerEntry sDebugServerList[] = {
    { MG_DEBUG_SERVER_FRIEND_CARD,  TRUE,  gMysteryGiftServerScript_SendWonderCard, gDebugText_MysteryGiftServer_FriendCard },
    { MG_DEBUG_SERVER_FRIEND_NEWS,  FALSE, gMysteryGiftServerScript_SendWonderNews, gDebugText_MysteryGiftServer_FriendNews },
    { MG_DEBUG_SERVER_STAMP1,       TRUE,  sServerScript_DebugStamp1,               gDebugText_MysteryGiftServer_Stamp1 },
    { MG_DEBUG_SERVER_STAMP2,       TRUE,  sServerScript_DebugStamp2,               gDebugText_MysteryGiftServer_Stamp2 },
    { MG_DEBUG_SERVER_STAMP3,       TRUE,  sServerScript_DebugStamp3,               gDebugText_MysteryGiftServer_Stamp3 },
    { MG_DEBUG_SERVER_STAMP4,       TRUE,  sServerScript_DebugStamp4,               gDebugText_MysteryGiftServer_Stamp4 },
    { MG_DEBUG_SERVER_STAMP5,       TRUE,  sServerScript_DebugStamp5,               gDebugText_MysteryGiftServer_Stamp5 },
    { MG_DEBUG_SERVER_STAMP6,       TRUE,  sServerScript_DebugStamp6,               gDebugText_MysteryGiftServer_Stamp6 },
    { MG_DEBUG_SERVER_STAMP7,       TRUE,  sServerScript_DebugStamp7,               gDebugText_MysteryGiftServer_Stamp7 },
    { MG_DEBUG_SERVER_STAMP8,       TRUE,  sServerScript_DebugStamp8,               gDebugText_MysteryGiftServer_Stamp8 },
    { MG_DEBUG_SERVER_STAMP9,       TRUE,  sServerScript_DebugStamp9,               gDebugText_MysteryGiftServer_Stamp9 },
    { MG_DEBUG_SERVER_STAMP10,      TRUE,  sServerScript_DebugStamp10,              gDebugText_MysteryGiftServer_Stamp10 },
    { MG_DEBUG_SERVER_COUNTER,      TRUE,  sServerScript_DebugCounter,              gDebugText_MysteryGiftServer_Counter },
    { MG_DEBUG_SERVER_TRAINER_CARD, TRUE,  sServerScript_DebugTrainerCard,          gDebugText_MysteryGiftServer_TrainerCard },
    { MG_DEBUG_SERVER_STAMP_NEWS,   FALSE, sServerScript_DebugStampNews,            gDebugText_MysteryGiftServer_StampNews },
    { MG_DEBUG_SERVER_TRAINER_NEWS, FALSE, sServerScript_DebugTrainerNews,          gDebugText_MysteryGiftServer_TrainerNews },
    { MG_DEBUG_SERVER_COUNT_NEWS,   FALSE, sServerScript_DebugCountNews,            gDebugText_MysteryGiftServer_CountNews },
    { MG_DEBUG_SERVER_AURORA,       TRUE,  sServerScript_DebugAurora,               gDebugText_MysteryGiftServer_Aurora },
    { MG_DEBUG_SERVER_MYSTIC,       TRUE,  sServerScript_DebugMystic,               gDebugText_MysteryGiftServer_Mystic },
    { MG_DEBUG_SERVER_ALTERING,     TRUE,  sServerScript_DebugAltering,             gDebugText_MysteryGiftServer_Altering },
    { MG_DEBUG_SERVER_RECORD,       FALSE, sServerScript_DebugRecord,               gDebugText_MysteryGiftServer_Record },
    { MG_DEBUG_SERVER_BAD_DATA,     TRUE,  sServerScript_DebugBadData,              gDebugText_MysteryGiftServer_BadData },
    { MG_DEBUG_SERVER_OLD_SEA_MAP,  TRUE,  sServerScript_DebugOldSeaMap,            gDebugText_MysteryGiftServer_OldSeaMap },
};

static const struct DebugMysteryGiftServerEntry *GetDebugServerEntry(enum MysteryGiftDebugServerType type)
{
    int i;

#ifndef NDEBUG
    if (type >= MG_DEBUG_SERVER_COUNT)
        DebugAssert("../../source/mevent_data.c", 171, "type < MES_TYPE_MAX", TRUE);
#endif
    for (i = 0; i < ARRAY_COUNT(sDebugServerList); i++)
    {
        if (sDebugServerList[i].type == type)
            return &sDebugServerList[i];
    }
    AGB_ASSERT_EX(0, "../../source/mevent_data.c", 177);
    return NULL;
}

const struct MysteryGiftServerCmd *MysteryGift_DebugGetServerScript(enum MysteryGiftDebugServerType type)
{
    return GetDebugServerEntry(type)->script;
}

const u8 *MysteryGift_DebugGetServerName(enum MysteryGiftDebugServerType type)
{
    return GetDebugServerEntry(type)->name;
}

bool32 MysteryGift_DebugIsCardServer(enum MysteryGiftDebugServerType type)
{
    return GetDebugServerEntry(type)->isCardServer;
}

bool32 MysteryGift_DebugIsServerEnabled(enum MysteryGiftDebugServerType type)
{
    return GetDebugServerEntry(type)->script != NULL;
}

#define DEBUG_STAMP(species, id) (((u32)(id) << 16) | (species))

enum {
    DEBUG_CARD_ID_EVENT = 1,
    DEBUG_CARD_ID_STAMP,
    DEBUG_CARD_ID_COUNTER,
    DEBUG_CARD_ID_GF_EGG_EVENT,
    DEBUG_CARD_ID_GF_STAMP,
    DEBUG_CARD_ID_GF_TRAINER,
    DEBUG_CARD_ID_GF_BATTLE_COUNT,
    DEBUG_CARD_ID_ALTERING_CAVE,
    DEBUG_CARD_ID_AURORA_TICKET = WONDER_CARD_FLAG_OFFSET,
    DEBUG_CARD_ID_MYSTIC_TICKET,
    DEBUG_CARD_ID_OLD_SEA_MAP,
};

enum {
    STAMP_CHECK_NOT_STAMP,
    STAMP_CHECK_MAX,
    STAMP_CHECK_NEW,
    STAMP_CHECK_SAME,
    STAMP_CHECK_LAST,
};


extern const u8 MysteryGiftScript_StampCard[];
extern const u8 MysteryGiftScript_SurfPichu[];
extern const u8 MysteryGiftScript_VisitingTrainer[];
extern const u8 MysteryGiftScript_BattleCard[];
extern const u8 MysteryGiftScript_AuroraTicket[];
extern const u8 MysteryGiftScript_MysticTicket[];
extern const u8 MysteryGiftScript_AlteringCave[];
extern const u8 MysteryGiftScript_OldSeaMap[];

static const struct WonderCard sDebugCard_Event;
static const struct WonderCard sDebugCard_Stamp;
static const struct WonderCard sDebugCard_Counter;
static const struct WonderCard sDebugCard_AuroraTicket;
static const struct WonderCard sDebugCard_MysticTicket;
static const struct WonderCard sDebugCard_AlteringCave;
static const struct WonderCard sDebugCard_EggDistribution;
static const struct WonderCard sDebugCard_OldSeaMap;
static const struct WonderNews sDebugNews_Sample1;
static const struct WonderNews sDebugNews_Sample2;
static const u32 sDebugStamp1;
static const u32 sDebugStamp2;
static const u32 sDebugStamp3;
static const u32 sDebugStamp4;
static const u32 sDebugStamp5;
static const u32 sDebugStamp6;
static const u32 sDebugStamp7;

void MysteryGift_DebugSetCard(u32 type)
{
    static const struct
    {
        const struct WonderCard *card;
        const u8 *script;
    } cards[] = {
        { &sDebugCard_Event, NULL },
        { &sDebugCard_Stamp, NULL },
        { &sDebugCard_Counter, NULL },
        { &sDebugCard_AuroraTicket, MysteryGiftScript_AuroraTicket },
        { &sDebugCard_MysticTicket, MysteryGiftScript_MysticTicket },
        { &sDebugCard_AlteringCave, MysteryGiftScript_AlteringCave },
        { &sDebugCard_EggDistribution, MysteryGiftScript_SurfPichu },
        { &sDebugCard_OldSeaMap, MysteryGiftScript_OldSeaMap },
    };

    if (type >= ARRAY_COUNT(cards))
        type = 0;
    SaveWonderCard(cards[type].card);
    InitRamScript_NoObjectEvent(cards[type].script, 1000);
}

void MysteryGift_DebugSetNews(u32 type)
{
    static const struct WonderNews *const news[] = {
        &sDebugNews_Sample1,
        &sDebugNews_Sample2,
    };

    if (type >= ARRAY_COUNT(news))
        type = 0;
    SaveWonderNews(news[type]);
}

bool32 MysteryGift_DebugSetStamp(u32 type)
{
    static const u32 *const stamps[] = {
        &sDebugStamp1,
        &sDebugStamp2,
        &sDebugStamp3,
        &sDebugStamp4,
        &sDebugStamp5,
        &sDebugStamp6,
        &sDebugStamp7,
    };
    const u32 *stamp;

    if (GetSavedWonderCard()->type != CARD_TYPE_STAMP)
        return FALSE;
    if (type >= ARRAY_COUNT(stamps))
        return FALSE;
    stamp = stamps[type];
    if (MysteryGift_TrySaveStamp((const u16 *)stamp) == TRUE)
        return TRUE;

    return FALSE;
}

static const struct WonderCard sDebugCard_GFStamp = {
    .flagId = DEBUG_CARD_ID_GF_STAMP,
    .iconSpecies = SPECIES_PIKACHU,
    .idNumber = 333,
    .type = CARD_TYPE_STAMP,
    .bgType = 4,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = MAX_STAMP_CARD_STAMPS,
    .titleText = _("GF STAMP RALLY CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("This is a STAMP RALLY"),
        _("held only in GAME FREAK!"),
        _("Collect seven STAMPS to"),
        _("receive a GREAT EGG!"),
    },
    .footerLine1Text = _("Collected POKéMON STAMPS"),
    .footerLine2Text = _(""),
};

static const struct WonderCard sDebugCard_GFEgg = {
    .flagId = DEBUG_CARD_ID_GF_EGG_EVENT,
    .iconSpecies = SPECIES_PICHU,
    .idNumber = 4649,
    .type = CARD_TYPE_GIFT,
    .bgType = 3,
    .sendType = SEND_TYPE_ALLOWED,
    .maxStamps = 0,
    .titleText = _("EGG DISTRIBUTION CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("Receive an EGG at the POKéMON CENTER"),
        _("2F. Give away this card to your pal."),
        _("One thing. The received card can't"),
        _("be given to another friend."),
    },
    .footerLine1Text = _("If you threw away the EGG CARD,"),
    .footerLine2Text = _("you can't receive an EGG. OK?"),
};

static const struct WonderCard sDebugCard_GFTrainer = {
    .flagId = DEBUG_CARD_ID_GF_TRAINER,
    .iconSpecies = SPECIES_MEWTWO,
    .idNumber = 5505,
    .type = CARD_TYPE_GIFT,
    .bgType = 3,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("SEVII ISLANDS TRAINER CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("To access the WIRELESS COMMUNICATION,"),
        _("use a survey at a POKéMON MART."),
        _("New trainers then will be invited"),
        _("to the SEVII ISLANDS."),
    },
    .footerLine1Text = _("Change the passwords to invite"),
    .footerLine2Text = _("other trainers to the ISLANDS."),
};

static const struct WonderCard sDebugCard_GFBattleCount = {
    .flagId = DEBUG_CARD_ID_GF_BATTLE_COUNT,
    .iconSpecies = SPECIES_SLOWBRO,
    .idNumber = 394,
    .type = CARD_TYPE_LINK_STAT,
    .bgType = 7,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("BATTLE COUNT CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("Battle with a trainer who's got a"),
        _("same CARD as yours. After the battle,"),
        _("your results will be on the CARD."),
        _("Also check your rankings via NEWS."),
    },
    .footerLine1Text = _("BATTLE RESULTS"),
    .footerLine2Text = {
        CHAR_W, CHAR_i, CHAR_n, CHAR_s, CHAR_DYNAMIC, 0, 8,
        CHAR_L, CHAR_o, CHAR_s, CHAR_s, CHAR_e, CHAR_s, CHAR_DYNAMIC, 1, 8,
        CHAR_T, CHAR_r, CHAR_a, CHAR_d, CHAR_e, CHAR_s, CHAR_DYNAMIC, 2, 8,
        EOS
    },
};

static const struct WonderCard sDebugCard_EggDistribution = {
    .flagId = DEBUG_CARD_ID_GF_EGG_EVENT,
    .iconSpecies = SPECIES_PICHU,
    .idNumber = 4649,
    .type = CARD_TYPE_GIFT,
    .bgType = 3,
    .sendType = SEND_TYPE_ALLOWED,
    .maxStamps = 0,
    .titleText = _("EGG DISTRIBUTION CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("Receive an EGG at the POKéMON CENTER"),
        _("2F. Give away this card to your pal."),
        _("One thing. The received card can’t"),
        _("be given to another friend."),
    },
    .footerLine1Text = _("If you threw away the EGG CARD,"),
    .footerLine2Text = _("you can’t receive an EGG. OK?"),
};

static const struct WonderCard sDebugCard_Event = {
    .flagId = DEBUG_CARD_ID_EVENT,
    .iconSpecies = SPECIES_BULBASAUR,
    .idNumber = 9999,
    .type = CARD_TYPE_GIFT,
    .bgType = 0,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .maxStamps = 0,
    .titleText = _("GAME FREAK DEBUG CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("01234567890123456789"),
        _("01234567890123456789"),
        _("01234567890123456789"),
        _("01234567890123456789"),
    },
    .footerLine1Text = _("Press the A Button to send a"),
    .footerLine2Text = _("CARD to your friend."),
};

static const struct WonderCard sDebugCard_Stamp = {
    .flagId = DEBUG_CARD_ID_STAMP,
    .iconSpecies = SPECIES_CHARMANDER,
    .idNumber = 333,
    .type = CARD_TYPE_STAMP,
    .bgType = 4,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 3,
    .titleText = _("GAME FREAK STAMP CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("01234567890123456789"),
        _("01234567890123456789"),
        _("01234567890123456789"),
        _("01234567890123456789"),
    },
    .footerLine1Text = _("Collect STAMPS."),
    .footerLine2Text = _(""),
};

static const struct WonderCard sDebugCard_Counter = {
    .flagId = DEBUG_CARD_ID_COUNTER,
    .iconSpecies = SPECIES_SQUIRTLE,
    .idNumber = 333,
    .type = CARD_TYPE_LINK_STAT,
    .bgType = 7,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("GAME FREAK BATTLE CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("01234567890123456789"),
        _("01234567890123456789"),
        _("01234567890123456789"),
        _("01234567890123456789"),
    },
    .footerLine1Text = _("Do your best to win."),
    .footerLine2Text = _(""),
};

static const struct WonderCard sDebugCard_AuroraTicket = {
    .flagId = DEBUG_CARD_ID_AURORA_TICKET,
    .iconSpecies = 0xFFFF,
    .idNumber = 1234,
    .type = CARD_TYPE_GIFT,
    .bgType = 0,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("AURORA TICKET CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("A TICKET is awaiting for you at a"),
        _("POKéMON CENTER 2F."),
        _("Do you have any idea where DEOXYS is?"),
        _("Find it out by yourself."),
    },
    .footerLine1Text = _("If you threw away this CARD,"),
    .footerLine2Text = _("you can't receive the TICKET. OK?"),
};

static const struct WonderCard sDebugCard_OldSeaMap = {
    .flagId = DEBUG_CARD_ID_OLD_SEA_MAP,
    .iconSpecies = 0xFFFF,
    .idNumber = 1234,
    .type = CARD_TYPE_GIFT,
    .bgType = 0,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("OLD CHART CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("A CHART is awaiting for you at a"),
        _("POKéMON CENTER 2F."),
        _("Do you have any idea where MEW is?"),
        _("Find it out by yourself."),
    },
    .footerLine1Text = _("If you threw away this CARD,"),
    .footerLine2Text = _("you can't receive the CHART. OK?"),
};

static const struct WonderCard sDebugCard_MysticTicket = {
    .flagId = DEBUG_CARD_ID_MYSTIC_TICKET,
    .iconSpecies = 0xFFFF,
    .idNumber = 1,
    .type = CARD_TYPE_GIFT,
    .bgType = 7,
    .sendType = SEND_TYPE_DISALLOWED,
    .maxStamps = 0,
    .titleText = _("MYSTICTICKET CARD"),
    .subtitleText = _("Provided No."),
    .bodyText = {
        _("A TICKET is awaiting for you at a"),
        _("POKéMON CENTER 2F."),
        _("Any idea where HO-OH and LUGIA are?"),
        _("Find them out by yourself."),
    },
    .footerLine1Text = _("If you threw away this CARD,"),
    .footerLine2Text = _("you can't receive the TICKET. OK?"),
};

static const struct WonderCard sDebugCard_AlteringCave = {
    .flagId = DEBUG_CARD_ID_ALTERING_CAVE,
    .iconSpecies = SPECIES_SHUCKLE,
    .idNumber = 0,
    .type = CARD_TYPE_GIFT,
    .bgType = 7,
    .sendType = SEND_TYPE_ALLOWED,
    .maxStamps = 0,
    .titleText = _("ALTERING CAVE CARD"),
    .subtitleText = _(""),
    .bodyText = {
        _("Something has happened in the"),
        _("ALTERING CAVE on ROUTE 103."),
        _("Ask the deliveryman"),
        _("at a POKéMON CENTER 2F."),
    },
    .footerLine1Text = _("You can send this CARD to your"),
    .footerLine2Text = _("friends as many as you want."),
};

static const struct WonderNews sDebugNews_Sample1 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 0,
    .titleText = _("SAMPLE NEWS"),
    .bodyText = {
        _("This is a piece of SAMPLE NEWS."),
        _("Various NEWS will be sent to you."),
        _(""),
        _(""),
        _(""),
        _(""),
        _(""),
        _(""),
        _(""),
        _(""),
    },
};

static const struct WonderNews sDebugNews_Sample2 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("SAMPLE NEWS"),
    .bodyText = {
        _("This is a piece of SAMPLE NEWS."),
        _("Get NEWS at POKéMON CENTER TOKYO!"),
        _("The best is yet to come!"),
        _(""),
        _(""),
        _(""),
        _(""),
        _(""),
        _(""),
        _(""),
    },
};

static const struct WonderNews sDebugNews_Stamp1 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("You have one STAMP now."),
        _("Find two more STAMPS."),
    },
};

static const struct WonderNews sDebugNews_Stamp2 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("You have two STAMPS now."),
        _("Find one more STAMP."),
    },
};

static const struct WonderNews sDebugNews_Stamp3 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("Congratulations!"),
        _("You have collected all STAMPS."),
        _("Input a MYSTERY CARD via"),
        _("WIRELESS COMMUNICATION."),
        _("to receive a CARD as a prize."),
    },
};

static const struct WonderNews sDebugNews_Stamp4 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("Walk steadily"),
        _("to hatch an EGG!"),
    },
};

static const struct WonderNews sDebugNews_Stamp5 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("STAMP RALLY is now on!"),
        _(""),
        _("To join the rally,"),
        _("access the  MYSTERY CARD"),
        _("via WIRELESS COMMUNICATION."),
        _("If you collected all seven STAMPS,"),
        _("you will be rewarded with an EGG."),
    },
};

static const struct WonderNews sDebugNews_StampRest1 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("You have six STAMPS now."),
        _("Find one more STAMP."),
    },
};

static const struct WonderNews sDebugNews_StampRest2 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("You have two STAMPS now."),
        _("Find five more STAMPS."),
    },
};

static const struct WonderNews sDebugNews_StampRest3 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("You have four STAMPS now."),
        _("Find three more STAMPS."),
    },
};

static const struct WonderNews sDebugNews_StampRest4 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("You have three STAMPS now."),
        _("Find four more STAMPS."),
    },
};

static const struct WonderNews sDebugNews_StampRest5 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("You have two STAMPS now."),
        _("Find five more STAMPS."),
    },
};

static const struct WonderNews sDebugNews_StampRest6 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("Let's do a STAMP RALLY."),
    .bodyText = {
        _("You have one STAMP now."),
        _("Find six more STAMPS."),
    },
};

static const struct WonderNews sDebugNews_Trainer1 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("SEVII ISLANDS TRAINERS NEWS"),
    .bodyText = {
        _("Your passwords didn't seem to work."),
        _("Let me give you the secret"),
        _("passwords for a survey."),
        _("Password 1"),
        _("GIVE ME AWESOME TRAINER"),
        _("Password 2"),
        _("WEAK TRAINER COME COME"),
        _(""),
        _("Use this password to"),
        _("fill out the questionnaire."),
    },
};

static const struct WonderNews sDebugNews_Trainer2 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("SEVII ISLANDS TRAINERS NEWS"),
    .bodyText = {
        _("Find a right password to"),
        _("battle with various trainers!"),
    },
};

static const struct WonderNews sDebugNews_Trainer3 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("SEVII ISLANDS TRAINERS NEWS"),
    .bodyText = {
        _("We are now sending out the"),
        _("SEVII ISLANDS TRAINER CARD."),
        _("Use this CARD to battle other"),
        _("trainers in the SEVII ISLANDS."),
        _("Input a new CARD for more battles."),
    },
};

static const struct WonderNews sDebugNews_Count1 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("POkÉMON BATTLE NEWS!"),
    .bodyText = {
        _("We are now sending out the"),
        _("BATTLE COUNT CARD for"),
        _("tournament battles."),
        _("Input a new CARD to battle"),
        _("other trainers via LINK BATTLES."),
    },
};

static const struct WonderNews sDebugNews_Count2 = {
    .id = 1,
    .sendType = SEND_TYPE_ALLOWED_ALWAYS,
    .bgType = 8,
    .titleText = _("POkÉMON BATTLE RANKINGS!"),
    .bodyText = {
        _("CURRENT RANKINGS"),
        _("NAME      IDNo.      WINS      LOSSES"),
        _("1 FAY        00312      004      001"),
        _("2 ROD        01116      003      002"),
        _("3 FRANK    01001      003      002"),
        _("4 DUN        01010      003      001"),
        _("5 SNORL    00914      001      004"),
        _("You are now"),
        _("out of ranks."),
        _(""),
    },
};

static const u32 sDebugStamp1 = DEBUG_STAMP(SPECIES_ARTICUNO, 1);
static const u32 sDebugStamp2 = DEBUG_STAMP(SPECIES_ZAPDOS, 2);
static const u32 sDebugStamp3 = DEBUG_STAMP(SPECIES_MOLTRES, 3);
static const u32 sDebugStamp4 = DEBUG_STAMP(SPECIES_SUICUNE, 4);
static const u32 sDebugStamp5 = DEBUG_STAMP(SPECIES_RAIKOU, 5);
static const u32 sDebugStamp6 = DEBUG_STAMP(SPECIES_ENTEI, 6);
static const u32 sDebugStamp7 = DEBUG_STAMP(SPECIES_MEW, 7);
static const u32 sDebugStamp8 = DEBUG_STAMP(SPECIES_AERODACTYL, 8);
static const u32 sDebugStamp9 = DEBUG_STAMP(SPECIES_KABUTOPS, 9);
static const u32 sDebugStamp10 = DEBUG_STAMP(SPECIES_OMASTAR, 10);

static const u16 sDebugPassword_Strong[NUM_QUESTIONNAIRE_WORDS] = {0x1602, 0x0A14, 0x2017, 0x020B};
static const u16 sDebugPassword_Weak[NUM_QUESTIONNAIRE_WORDS] = {0x0639, 0x020B, 0x0611, 0x0611};
static const u16 sDebugPassword_News[NUM_QUESTIONNAIRE_WORDS] = {0x0A31, 0x1C13, 0x1034, 0x181F};

static const u8 ALIGNED(4) sDebugTrainerData_Strong[sizeof(struct BattleTowerEReaderTrainer)] = {
    0x00, 0x78, 0x00, 0x00, 0xBB, 0xC5, 0xC3, 0xCC, 0xBB, 0xC8, 0xFF, 0x00,
    0x26, 0x12, 0x00, 0x00, 0x0F, 0x1E, 0x13, 0x1C, 0x01, 0x0A, 0x00, 0x10,
    0x3F, 0x12, 0x02, 0x0A, 0x0C, 0x0C, 0x18, 0x1E, 0x01, 0x0A, 0x2C, 0x0E,
    0x39, 0x06, 0x03, 0x0C, 0x3F, 0x12, 0x14, 0x0A, 0x00, 0x0C, 0x10, 0x0E,
    0x14, 0x0A, 0x00, 0x0C,
    0x06, 0x00, 0x00, 0x00, 0x11, 0x00, 0xA3, 0x00, 0x52, 0x00, 0x53, 0x00,
    0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1D, 0x0C, 0xCD, 0xC8,
    0xA2, 0xE1, 0x7F, 0x35, 0x84, 0x6A, 0xDC, 0x36, 0xBD, 0xC2, 0xBB, 0xCC,
    0xC3, 0xD4, 0xBB, 0xCC, 0xBE, 0xFF, 0x00, 0x46,
    0x03, 0x00, 0x00, 0x00, 0xE6, 0x00, 0x4A, 0x00, 0xEB, 0x00, 0x4C, 0x00,
    0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1D, 0x0C, 0xCD, 0xC8,
    0xE1, 0xA6, 0x70, 0x2C, 0xFB, 0x5D, 0xCB, 0x4D, 0xD0, 0xBF, 0xC8, 0xCF,
    0xCD, 0xBB, 0xCF, 0xCC, 0xFF, 0x00, 0x00, 0x46,
    0x09, 0x00, 0x00, 0x00, 0xB6, 0x00, 0xF0, 0x00, 0x82, 0x00, 0x38, 0x00,
    0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1D, 0x0C, 0xCD, 0xC8,
    0x8A, 0x67, 0xF7, 0x14, 0x04, 0x18, 0x36, 0xF1, 0xBC, 0xC6, 0xBB, 0xCD,
    0xCE, 0xC9, 0xC3, 0xCD, 0xBF, 0xFF, 0x00, 0x46,
    0xFC, 0x34, 0xB7, 0x4D
};

static const u8 ALIGNED(4) sDebugTrainerData_Weak[sizeof(struct BattleTowerEReaderTrainer)] = {
    0x00, 0x78, 0x00, 0x00, 0xCE, 0xCC, 0xBF, 0xC7, 0xC9, 0xC6, 0xC9, 0xFF,
    0x26, 0x12, 0x00, 0x00, 0x38, 0x0C, 0x00, 0x0C, 0x30, 0x0A, 0x0D, 0x0E,
    0x1C, 0x1C, 0x03, 0x0C, 0x33, 0x0C, 0x06, 0x0C, 0x22, 0x1E, 0x10, 0x10,
    0x14, 0x1E, 0x03, 0x0C, 0x01, 0x0A, 0x01, 0x10, 0x00, 0x0C, 0x1F, 0x06,
    0x14, 0x0A, 0x01, 0x0C,
    0x04, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x2D, 0x00, 0x34, 0x00, 0x00, 0x00,
    0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1D, 0x0C, 0xCD, 0xC8,
    0xFC, 0x8B, 0xB9, 0x10, 0xDD, 0xF4, 0xA7, 0x2D, 0xBD, 0xC2, 0xBB, 0xCC,
    0xC7, 0xBB, 0xC8, 0xBE, 0xBF, 0xCC, 0xFF, 0x46,
    0x01, 0x00, 0x00, 0x00, 0x21, 0x00, 0x2D, 0x00, 0x49, 0x00, 0x16, 0x00,
    0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1D, 0x0C, 0xCD, 0xC8,
    0x1B, 0xE2, 0x52, 0x0F, 0x9F, 0x8C, 0xB0, 0x65, 0xBC, 0xCF, 0xC6, 0xBC,
    0xBB, 0xCD, 0xBB, 0xCF, 0xCC, 0xFF, 0x00, 0x46,
    0x07, 0x00, 0x00, 0x00, 0x21, 0x00, 0x27, 0x00, 0x91, 0x00, 0x6E, 0x00,
    0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1D, 0x0C, 0xCD, 0xC8,
    0xD3, 0x07, 0x74, 0x2B, 0x03, 0xA9, 0x7D, 0x9A, 0xCD, 0xCB, 0xCF, 0xC3,
    0xCC, 0xCE, 0xC6, 0xBF, 0xFF, 0x00, 0x00, 0x46,
    0x21, 0x03, 0x36, 0x7B
};

static const u8 sDebugText_AskTrashStampCard[] = _("You have all STAMPS!\nWant to input a CARD as a prize?");

#endif

//==================
// Client scripts
//==================

const struct MysteryGiftClientCmd gMysteryGiftClientScript_Init[] = {
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const struct MysteryGiftClientCmd sClientScript_SendGameData[] = {
    {CLI_LOAD_GAME_DATA},
    {CLI_SEND_LOADED},
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const struct MysteryGiftClientCmd sClientScript_CantAccept[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_CANT_ACCEPT}
};

static const struct MysteryGiftClientCmd sClientScript_CommError[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_COMM_ERROR}
};

static const struct MysteryGiftClientCmd sClientScript_NothingSent[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_NOTHING_SENT}
};

static const struct MysteryGiftClientCmd sClientScript_SaveCard[] = {
    {CLI_RECV, MG_LINKID_CARD},
    {CLI_SAVE_CARD},
    {CLI_RECV, MG_LINKID_RAM_SCRIPT},
    {CLI_SAVE_RAM_SCRIPT},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_CARD_RECEIVED}
};

static const struct MysteryGiftClientCmd sClientScript_SaveNews[] = {
    {CLI_RECV, MG_LINKID_NEWS},
    {CLI_SAVE_NEWS},
    {CLI_SEND_LOADED}, // Send whether or not the News was saved (read by sServerScript_SendNews)
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const struct MysteryGiftClientCmd sClientScript_HadNews[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_HAD_NEWS}
};

static const struct MysteryGiftClientCmd sClientScript_NewsReceived[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_NEWS_RECEIVED}
};

static const struct MysteryGiftClientCmd sClientScript_AskToss[] = {
    {CLI_ASK_TOSS},
    {CLI_LOAD_TOSS_RESPONSE},
    {CLI_SEND_LOADED},
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const struct MysteryGiftClientCmd sClientScript_Canceled[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_COMM_CANCELED}
};

static const struct MysteryGiftClientCmd sClientScript_HadCard[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_HAD_CARD}
};

static const struct MysteryGiftClientCmd sClientScript_DynamicError[] = {
    {CLI_RECV, MG_LINKID_DYNAMIC_MSG},
    {CLI_COPY_MSG},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_BUFFER_FAILURE}
};

static const struct MysteryGiftClientCmd sClientScript_DynamicSuccess[] = {
    {CLI_RECV, MG_LINKID_DYNAMIC_MSG},
    {CLI_COPY_MSG},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_BUFFER_SUCCESS}
};


//==================
// Server scripts
//==================

// Create arguments for SVR_LOAD_CLIENT_SCRIPT or SVR_LOAD_MSG
// (a script/text size and pointer to send to the client)
#define PTR_ARG(pointer) .parameter = sizeof(pointer), .ptr = pointer

static const struct MysteryGiftServerCmd sServerScript_CantSend[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_CantAccept)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_CANT_SEND_GIFT_1}
};

static const struct MysteryGiftServerCmd sServerScript_CommError[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_CommError)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_COMM_ERROR}
};

static const struct MysteryGiftServerCmd sServerScript_ClientCanceledNews[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_Canceled)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_CLIENT_CANCELED}
};

static const struct MysteryGiftServerCmd sServerScript_ClientCanceledCard[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DynamicError)},
    {SVR_SEND},
    {SVR_LOAD_MSG, PTR_ARG(sText_CanceledReadingCard)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_CLIENT_CANCELED}
};

static const struct MysteryGiftServerCmd sServerScript_HasNews[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_HadNews)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_HAS_NEWS}
};

static const struct MysteryGiftServerCmd sServerScript_SendNews[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SaveNews)},
    {SVR_SEND},
    {SVR_LOAD_NEWS},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, TRUE, sServerScript_HasNews}, // Wonder News was not saved
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_NewsReceived)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_NEWS_SENT}
};

static const struct MysteryGiftServerCmd sServerScript_SendCard[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SaveCard)},
    {SVR_SEND},
    {SVR_LOAD_CARD},
    {SVR_SEND},
    {SVR_LOAD_RAM_SCRIPT},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_CARD_SENT}
};

static const struct MysteryGiftServerCmd sServerScript_TossPrompt[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_AskToss)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_SendCard},    // Tossed old card, send new one
    {SVR_GOTO, .ptr = sServerScript_ClientCanceledCard} // Kept old card, cancel new one
};

static const struct MysteryGiftServerCmd sServerScript_HasCard[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_HadCard)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_HAS_CARD}
};

static const struct MysteryGiftServerCmd sServerScript_NothingSent[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_NothingSent)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_NOTHING_SENT}
};

const struct MysteryGiftServerCmd gMysteryGiftServerScript_SendWonderNews[] = {
    {SVR_COPY_SAVED_NEWS},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_NEWS},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

const struct MysteryGiftServerCmd gMysteryGiftServerScript_SendWonderCard[] = {
    {SVR_COPY_SAVED_CARD},
    {SVR_COPY_SAVED_RAM_SCRIPT},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_HasCard} // HAS_SAME_CARD
};

#ifdef DEBUG
static const struct MysteryGiftServerCmd sServerScript_DebugStampMain[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampAskTrash[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampSendCard[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampSendStamp[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampAskTrash3[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampSameStamp[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampAskTrash2[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampSendEventCard[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNews4[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNews5[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest6[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest5[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest4[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest3[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest2[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest1[];
static const struct MysteryGiftServerCmd sServerScript_DebugStampNews3[];
static const struct MysteryGiftServerCmd sServerScript_DebugSendStrongTrainer[];
static const struct MysteryGiftServerCmd sServerScript_DebugSendWeakTrainer[];
static const struct MysteryGiftServerCmd sServerScript_DebugTrainerNews3[];
static const struct MysteryGiftServerCmd sServerScript_DebugTrainerNews1[];
static const struct MysteryGiftServerCmd sServerScript_DebugTrainerNews2[];
static const struct MysteryGiftServerCmd sServerScript_DebugCountNews1[];
static const struct MysteryGiftServerCmd sServerScript_DebugCountNews2[];

static const struct MysteryGiftClientCmd sClientScript_DebugStampRecvCard[] = {
    {CLI_RECV, MG_LINKID_CARD},
    {CLI_SAVE_CARD},
    {CLI_RECV, MG_LINKID_RAM_SCRIPT},
    {CLI_SAVE_RAM_SCRIPT},
    {CLI_RECV, MG_LINKID_STAMP},
    {CLI_SAVE_STAMP},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_CARD_RECEIVED}
};

static const struct MysteryGiftClientCmd sClientScript_DebugStampRecvStamp[] = {
    {CLI_RECV, MG_LINKID_STAMP},
    {CLI_SAVE_STAMP},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_STAMP_RECEIVED}
};

static const struct MysteryGiftClientCmd sClientScript_DebugStampSameStamp[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_HAD_STAMP}
};

static const struct MysteryGiftClientCmd sClientScript_DebugStampMaxStamp[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_NO_ROOM_STAMPS}
};

static const struct MysteryGiftClientCmd sClientScript_DebugStampAskTrashCard[] = {
    {CLI_RECV, MG_LINKID_DYNAMIC_MSG},
    {CLI_YES_NO},
    {CLI_LOAD_TOSS_RESPONSE},
    {CLI_SEND_LOADED},
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp1[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp1},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp2[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp2},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp3[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp3},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp4[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp4},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp5[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp5},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp6[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp6},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp7[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp7},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp8[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp8},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp9[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp9},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStamp10[] = {
    {SVR_COPY_STAMP, .ptr = &sDebugStamp10},
    {SVR_GOTO, .ptr = sServerScript_DebugStampMain}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampMain[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_GFStamp},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_DebugStampAskTrash},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_DebugStampSendCard},
    {SVR_CHECK_EXISTING_STAMPS},
    {SVR_GOTO_IF_EQ, STAMP_CHECK_NEW, sServerScript_DebugStampSendStamp},
    {SVR_GOTO_IF_EQ, STAMP_CHECK_LAST, sServerScript_DebugStampAskTrash3},
    {SVR_GOTO_IF_EQ, STAMP_CHECK_SAME, sServerScript_DebugStampSameStamp},
    {SVR_GOTO_IF_EQ, STAMP_CHECK_MAX, sServerScript_DebugStampAskTrash2},
    {SVR_GOTO, .ptr = sServerScript_CantSend}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampAskTrash[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_AskToss)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_DebugStampSendCard},
    {SVR_GOTO, .ptr = sServerScript_ClientCanceledCard}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampSendCard[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugStampRecvCard)},
    {SVR_SEND},
    {SVR_LOAD_CARD},
    {SVR_SEND},
    {SVR_LOAD_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryGiftScript_StampCard},
    {SVR_SEND},
    {SVR_LOAD_STAMP},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_CARD_SENT}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampSendStamp[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugStampRecvStamp)},
    {SVR_SEND},
    {SVR_LOAD_STAMP},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_STAMP_SENT}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampSameStamp[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugStampSameStamp)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_HAS_STAMP}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampMaxStamp[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugStampMaxStamp)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_NO_ROOM_STAMPS}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampAskTrash2[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugStampAskTrashCard)},
    {SVR_SEND},
    {SVR_LOAD_MSG, PTR_ARG(sDebugText_AskTrashStampCard)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_DebugStampSendEventCard},
    {SVR_GOTO, .ptr = sServerScript_ClientCanceledCard}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampAskTrash3[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugStampAskTrashCard)},
    {SVR_SEND},
    {SVR_LOAD_MSG, PTR_ARG(sDebugText_AskTrashStampCard)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_DebugStampSendEventCard},
    {SVR_GOTO, .ptr = sServerScript_DebugStampSendStamp}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampSendEventCard[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_GFEgg},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryGiftScript_SurfPichu},
    {SVR_GOTO, .ptr = sServerScript_SendCard}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNews[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD, .ptr = &sDebugCard_GFEgg},
    {SVR_GOTO_IF_EQ, HAS_SAME_CARD, sServerScript_DebugStampNews4},
    {SVR_CHECK_EXISTING_CARD, .ptr = &sDebugCard_GFStamp},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_DebugStampNews5},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_DebugStampNews5},
    {SVR_GET_CARD_STAT, CARD_STAT_NUM_STAMPS},
    {SVR_GOTO_IF_EQ, 1, sServerScript_DebugStampNewsRest6},
    {SVR_GOTO_IF_EQ, 2, sServerScript_DebugStampNewsRest5},
    {SVR_GOTO_IF_EQ, 3, sServerScript_DebugStampNewsRest4},
    {SVR_GOTO_IF_EQ, 4, sServerScript_DebugStampNewsRest3},
    {SVR_GOTO_IF_EQ, 5, sServerScript_DebugStampNewsRest2},
    {SVR_GOTO_IF_EQ, 6, sServerScript_DebugStampNewsRest1},
    {SVR_GOTO_IF_EQ, 7, sServerScript_DebugStampNews3},
    {SVR_GOTO, .ptr = sServerScript_CommError}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNews1[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Stamp1},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNews2[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Stamp2},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNews3[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Stamp3},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNews4[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Stamp4},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNews5[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Stamp5},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest1[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_StampRest1},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest2[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_StampRest2},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest3[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_StampRest3},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest4[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_StampRest4},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest5[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_StampRest5},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugStampNewsRest6[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_StampRest6},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftClientCmd sClientScript_DebugGetTrainer[] = {
    {CLI_RECV, MG_LINKID_EREADER_TRAINER},
    {CLI_RECV_EREADER_TRAINER},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_TRAINER_RECEIVED}
};

static const struct MysteryGiftServerCmd sServerScript_DebugTrainerCard[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_GFTrainer},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryGiftScript_VisitingTrainer},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_CHECK_QUESTIONNAIRE, .ptr = sDebugPassword_Strong},
    {SVR_GOTO_IF_EQ, TRUE, sServerScript_DebugSendStrongTrainer},
    {SVR_CHECK_QUESTIONNAIRE, .ptr = sDebugPassword_Weak},
    {SVR_GOTO_IF_EQ, TRUE, sServerScript_DebugSendWeakTrainer},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

static const struct MysteryGiftServerCmd sServerScript_DebugSendStrongTrainer[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugGetTrainer)},
    {SVR_SEND},
    {SVR_LOAD_EREADER_TRAINER, .ptr = sDebugTrainerData_Strong},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_GIFT_SENT_1}
};

static const struct MysteryGiftServerCmd sServerScript_DebugSendWeakTrainer[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugGetTrainer)},
    {SVR_SEND},
    {SVR_LOAD_EREADER_TRAINER, .ptr = sDebugTrainerData_Weak},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_GIFT_SENT_1}
};

static const struct MysteryGiftServerCmd sServerScript_DebugTrainerNews[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_GFTrainer},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_DebugTrainerNews3},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_DebugTrainerNews3},
    {SVR_CHECK_QUESTIONNAIRE, .ptr = sDebugPassword_News},
    {SVR_GOTO_IF_EQ, TRUE, sServerScript_DebugTrainerNews1},
    {SVR_GOTO, .ptr = sServerScript_DebugTrainerNews2}
};

static const struct MysteryGiftServerCmd sServerScript_DebugTrainerNews1[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Trainer1},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugTrainerNews2[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Trainer2},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugTrainerNews3[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Trainer3},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugCounter[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_GFBattleCount},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryGiftScript_BattleCard},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

static const struct MysteryGiftServerCmd sServerScript_DebugCountNews[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_GFBattleCount},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_DebugCountNews1},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_DebugCountNews1},
    {SVR_GOTO, .ptr = sServerScript_DebugCountNews2}
};

static const struct MysteryGiftServerCmd sServerScript_DebugCountNews1[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Count1},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugCountNews2[] = {
    {SVR_COPY_NEWS, .ptr = &sDebugNews_Count2},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_DebugAurora[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_AuroraTicket},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryGiftScript_AuroraTicket},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

static const struct MysteryGiftServerCmd sServerScript_DebugOldSeaMap[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_OldSeaMap},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryGiftScript_OldSeaMap},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

static const struct MysteryGiftServerCmd sServerScript_DebugMystic[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_MysticTicket},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryGiftScript_MysticTicket},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

static const struct MysteryGiftServerCmd sServerScript_DebugAltering[] = {
    {SVR_COPY_CARD, .ptr = &sDebugCard_AlteringCave},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryGiftScript_AlteringCave},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

static const struct MysteryGiftClientCmd sClientScript_DebugSendRecord[] = {
    {CLI_SEND_STAT, GAME_STAT_WILD_BATTLES},
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const struct MysteryGiftClientCmd sClientScript_DebugRecordEnd[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_RECORD_UPLOADED}
};

static const struct MysteryGiftServerCmd sServerScript_DebugSendRecordEnd[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugRecordEnd)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_RECORD_UPLOADED}
};

static const struct MysteryGiftServerCmd sServerScript_DebugRecord[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugSendRecord)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_STAT},
    {SVR_COMPARE, .ptr = (const void *)(u32)1},
    {SVR_GOTO_IF_EQ, 0, sServerScript_DebugStampNews1},
    {SVR_GOTO_IF_EQ, 1, sServerScript_DebugStampNews2},
    {SVR_GOTO, .ptr = sServerScript_DebugSendRecordEnd}
};

static const struct MysteryGiftClientCmd sClientScript_DebugRecvBadData[] = {
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const struct MysteryGiftServerCmd sServerScript_DebugBadData[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA_CARD},
    {SVR_GOTO_IF_EQ, FALSE, sServerScript_CantSend},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DebugRecvBadData)},
    {SVR_SEND},
    {SVR_COPY_CARD, .ptr = &sDebugCard_GFStamp},
    {SVR_LOAD_CARD},
    {SVR_SEND},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};
#endif
