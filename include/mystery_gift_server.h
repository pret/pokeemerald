#ifndef GUARD_MYSTERY_GIFT_SERVER_H
#define GUARD_MYSTERY_GIFT_SERVER_H

#include "mystery_gift_link.h"

// Return values for Server_* functions.
enum {
    SVR_RET_INIT,
    SVR_RET_ACTIVE,
    SVR_RET_ERROR,
    SVR_RET_END
};

// IDs for server script instructions
enum {
    SVR_RETURN,
    SVR_SEND,
    SVR_RECV,
    SVR_GOTO,
    SVR_GOTO_IF_EQ,
    SVR_COPY_GAME_DATA,
    SVR_CHECK_GAME_DATA_CARD,
    SVR_CHECK_EXISTING_CARD,
    SVR_READ_RESPONSE,
    SVR_CHECK_EXISTING_STAMPS,
    SVR_GET_CARD_STAT,
    SVR_CHECK_QUESTIONNAIRE,
    SVR_COMPARE,
    SVR_LOAD_CARD,
    SVR_LOAD_NEWS,
    SVR_LOAD_RAM_SCRIPT,
    SVR_LOAD_STAMP,
    SVR_LOAD_UNK_2,
    SVR_LOAD_CLIENT_SCRIPT,
    SVR_LOAD_EREADER_TRAINER,
    SVR_LOAD_MSG,
    SVR_COPY_STAMP,
    SVR_COPY_CARD,
    SVR_COPY_NEWS,
    SVR_SET_RAM_SCRIPT,
    SVR_SET_CLIENT_SCRIPT,
    SVR_COPY_SAVED_CARD,
    SVR_COPY_SAVED_NEWS,
    SVR_COPY_SAVED_RAM_SCRIPT,
    SVR_LOAD_UNK_1,
    SVR_CHECK_GAME_DATA_NEWS,
};

// IDs for server messages when ending a script.
// Given as the parameter to SVR_RETURN, and resolved to text in GetServerResultMessage
enum {
    SVR_MSG_NOTHING_SENT,
    SVR_MSG_RECORD_UPLOADED,
    SVR_MSG_CARD_SENT,
    SVR_MSG_NEWS_SENT,
    SVR_MSG_STAMP_SENT,
    SVR_MSG_HAS_CARD,
    SVR_MSG_HAS_STAMP,
    SVR_MSG_HAS_NEWS,
    SVR_MSG_NO_ROOM_STAMPS,
    SVR_MSG_CLIENT_CANCELED,
    SVR_MSG_CANT_SEND_GIFT_1,
    SVR_MSG_COMM_ERROR,
    SVR_MSG_GIFT_SENT_1,
    SVR_MSG_GIFT_SENT_2,
    SVR_MSG_CANT_SEND_GIFT_2,
};

struct MysteryGiftServerCmd
{
    u32 instr;
    u32 parameter;
    const void *ptr;
};

struct MysteryGiftServer
{
    bool32 debug;
    u32 param;
    u32 funcId;
    u32 cmdidx;
    const struct MysteryGiftServerCmd *script;
    void *recvBuffer;
    struct WonderCard *card;
    struct WonderNews *news;
    struct MysteryGiftLinkGameData *linkGameData;
    const void *ramScript;
    u32 ramScriptSize;
    const void *clientScript;
    u32 clientScriptSize;
    u32 stamp;
    struct MysteryGiftLink link;
};

void MysterGiftServer_CreateForCard(void);
void MysterGiftServer_CreateForNews(void);
u32 MysterGiftServer_Run(u16 *endVal);

#ifdef DEBUG
enum MysteryGiftDebugServerType {
    MG_DEBUG_SERVER_FRIEND_CARD,
    MG_DEBUG_SERVER_FRIEND_NEWS,
    MG_DEBUG_SERVER_STAMP1,
    MG_DEBUG_SERVER_STAMP2,
    MG_DEBUG_SERVER_STAMP3,
    MG_DEBUG_SERVER_STAMP4,
    MG_DEBUG_SERVER_STAMP5,
    MG_DEBUG_SERVER_STAMP6,
    MG_DEBUG_SERVER_STAMP7,
    MG_DEBUG_SERVER_STAMP8,
    MG_DEBUG_SERVER_STAMP9,
    MG_DEBUG_SERVER_STAMP10,
    MG_DEBUG_SERVER_COUNTER,
    MG_DEBUG_SERVER_TRAINER_CARD,
    MG_DEBUG_SERVER_STAMP_NEWS,
    MG_DEBUG_SERVER_TRAINER_NEWS,
    MG_DEBUG_SERVER_COUNT_NEWS,
    MG_DEBUG_SERVER_AURORA,
    MG_DEBUG_SERVER_MYSTIC,
    MG_DEBUG_SERVER_ALTERING,
    MG_DEBUG_SERVER_RECORD,
    MG_DEBUG_SERVER_BAD_DATA,
    MG_DEBUG_SERVER_OLD_SEA_MAP,
    MG_DEBUG_SERVER_COUNT,
};

void DebugMysteryGiftServer_Create(enum MysteryGiftDebugServerType type);
void DebugLocalMysteryGiftServer_Create(enum MysteryGiftDebugServerType type);
const struct MysteryGiftServerCmd *MysteryGift_DebugGetServerScript(enum MysteryGiftDebugServerType type);
const u8 *MysteryGift_DebugGetServerName(enum MysteryGiftDebugServerType type);
bool32 MysteryGift_DebugIsCardServer(enum MysteryGiftDebugServerType type);
bool32 MysteryGift_DebugIsServerEnabled(enum MysteryGiftDebugServerType type);
#endif

#endif //GUARD_MYSTERY_GIFT_SERVER_H
