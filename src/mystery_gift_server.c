#include "global.h"
#include "malloc.h"
#include "script.h"
#include "mystery_gift.h"
#include "mystery_gift_server.h"
#include "mystery_gift_link.h"

// These diagnostics are part of the original debug ROM.
#ifndef NDEBUG
#define SERVER_ASSERT(exp, line, text) ((exp) ? (void)0 : DebugAssert("../../source/mevent_server.c", line, text, TRUE))
#else
#define SERVER_ASSERT(exp, line, text)
#endif

enum {
    FUNC_INIT,
    FUNC_DONE,
    FUNC_RECV,
    FUNC_SEND,
    FUNC_RUN,
};

EWRAM_DATA static struct MysteryGiftServer *sServer = NULL;

static void MysteryGiftServer_Init(struct MysteryGiftServer *, const void *, u32, u32);
static void MysteryGiftServer_Free(struct MysteryGiftServer *);
static u32 MysteryGiftServer_CallFunc(struct MysteryGiftServer *);

extern const struct MysteryGiftServerCmd gMysteryGiftServerScript_SendWonderNews[];
extern const struct MysteryGiftServerCmd gMysteryGiftServerScript_SendWonderCard[];

void MysterGiftServer_CreateForNews(void)
{
    sServer = AllocZeroed(sizeof(*sServer));
    MysteryGiftServer_Init(sServer, gMysteryGiftServerScript_SendWonderNews, 0, 1);
}

void MysterGiftServer_CreateForCard(void)
{
    sServer = AllocZeroed(sizeof(*sServer));
    MysteryGiftServer_Init(sServer, gMysteryGiftServerScript_SendWonderCard, 0, 1);
}

#ifdef DEBUG
void DebugMysteryGiftServer_Create(enum MysteryGiftDebugServerType type)
{
    const struct MysteryGiftServerCmd *script = MysteryGift_DebugGetServerScript(type);

    sServer = AllocZeroed(sizeof(*sServer));
    MysteryGiftServer_Init(sServer, script, 0, 1);
}

void DebugLocalMysteryGiftServer_Create(enum MysteryGiftDebugServerType type)
{
    DebugMysteryGiftServer_Create(type);
    sServer->debug = TRUE;
    MysteryGiftLink_SetDebugServer(&sServer->link);
}
#endif

u32 MysterGiftServer_Run(u16 *endVal)
{
    u32 result;
    if (sServer == NULL)
        return SVR_RET_END;
    result = MysteryGiftServer_CallFunc(sServer);
    if (result == SVR_RET_END)
    {
        *endVal = sServer->param;
        MysteryGiftServer_Free(sServer);
        FREE_AND_SET_NULL(sServer);
    }
    return result;
}

static void MysteryGiftServer_Init(struct MysteryGiftServer *svr, const void *script, u32 sendPlayerId, u32 recvPlayerId)
{
    svr->debug = FALSE;
    svr->funcId = FUNC_INIT;
    svr->card = AllocZeroed(sizeof(*svr->card));
    svr->news = AllocZeroed(sizeof(*svr->news));
    svr->recvBuffer = AllocZeroed(MG_LINK_BUFFER_SIZE);
    svr->linkGameData = AllocZeroed(sizeof(*svr->linkGameData));
    svr->script = script;
    svr->cmdidx = 0;
    MysteryGiftLink_Init(&svr->link, sendPlayerId, recvPlayerId);
}

static void MysteryGiftServer_Free(struct MysteryGiftServer *svr)
{
    Free(svr->card);
    Free(svr->news);
    Free(svr->recvBuffer);
    Free(svr->linkGameData);
}

static void MysteryGiftServer_InitSend(struct MysteryGiftServer *svr, u32 ident, const void *src, u32 size)
{
    SERVER_ASSERT(size <= MG_LINK_BUFFER_SIZE, 257, "size <= ME_SEND_BUF_SIZE");
    MysteryGiftLink_InitSend(&svr->link, ident, src, size);
}

// Given the command pointer parameter and the 'default' normal data.
// If the command's pointer is not empty use that as the send data, otherwise use the default.
static const void * MysteryGiftServer_GetSendData(const void *dynamicData, const void *defaultData)
{
    if (dynamicData != NULL)
        return dynamicData;
    else
        return defaultData;
}

static u32 MysteryGiftServer_Compare(const void *a, const void *b)
{
    if (b < a)
        return 0;
    else if (b == a)
        return 1;
    else
        return 2;
}

static u32 Server_Init(struct MysteryGiftServer *svr)
{
    svr->funcId = FUNC_RUN;
    return SVR_RET_INIT;
}

static u32 Server_Done(struct MysteryGiftServer *svr)
{
    return SVR_RET_END;
}

static u32 Server_Recv(struct MysteryGiftServer *svr)
{
    if (MysteryGiftLink_Recv(&svr->link))
        svr->funcId = FUNC_RUN;
    return SVR_RET_ACTIVE;
}

static u32 Server_Send(struct MysteryGiftServer *svr)
{
    if (MysteryGiftLink_Send(&svr->link))
        svr->funcId = FUNC_RUN;
    return SVR_RET_ACTIVE;
}

static u32 Server_Run(struct MysteryGiftServer *svr)
{
    // process command
    const struct MysteryGiftServerCmd *cmd = &svr->script[svr->cmdidx];
    const void *ptr;
    svr->cmdidx++;

    switch (cmd->instr)
    {
    case SVR_RETURN:
        SERVER_ASSERT(cmd->ptr == NULL, 354, "cmd->parameter == NULL");
        svr->funcId = FUNC_DONE;
        svr->param = cmd->parameter; // Set for endVal in MysteryGiftServer_Run
        break;
    case SVR_SEND:
        svr->funcId = FUNC_SEND;
        break;
    case SVR_RECV:
        SERVER_ASSERT(cmd->ptr == NULL, 364, "cmd->parameter == NULL");
        MysteryGiftLink_InitRecv(&svr->link, cmd->parameter, svr->recvBuffer);
        svr->funcId = FUNC_RECV;
        break;
    case SVR_GOTO:
        SERVER_ASSERT(cmd->parameter == 0, 370, "cmd->flag == FALSE");
        svr->cmdidx = 0;
        svr->script = cmd->ptr;
        break;
    case SVR_COPY_GAME_DATA:
        SERVER_ASSERT(cmd->parameter == 0, 376, "cmd->flag == FALSE");
        SERVER_ASSERT(cmd->ptr == NULL, 377, "cmd->parameter == NULL");
        memcpy(svr->linkGameData, svr->recvBuffer, sizeof(*svr->linkGameData));
        break;
    case SVR_CHECK_GAME_DATA_CARD:
        SERVER_ASSERT(cmd->parameter == 0, 382, "cmd->flag == FALSE");
        SERVER_ASSERT(cmd->ptr == NULL, 383, "cmd->parameter == NULL");
        svr->param = MysteryGift_ValidateLinkGameData(svr->linkGameData, FALSE);
        break;
    case SVR_CHECK_GAME_DATA_NEWS:
        SERVER_ASSERT(cmd->parameter == 0, 388, "cmd->flag == FALSE");
        SERVER_ASSERT(cmd->ptr == NULL, 389, "cmd->parameter == NULL");
        svr->param = MysteryGift_ValidateLinkGameData(svr->linkGameData, TRUE);
        break;
    case SVR_GOTO_IF_EQ:
        if (svr->param == cmd->parameter)
        {
            svr->cmdidx = 0;
            svr->script = cmd->ptr;
        }
        break;
    case SVR_CHECK_EXISTING_CARD:
        SERVER_ASSERT(cmd->parameter == 0, 402, "cmd->flag == FALSE");
        ptr = MysteryGiftServer_GetSendData(cmd->ptr, svr->card);
        svr->param = MysteryGift_CompareCardFlags(ptr, svr->linkGameData, ptr);
        break;
    case SVR_READ_RESPONSE:
        SERVER_ASSERT(cmd->parameter == 0, 408, "cmd->flag == FALSE");
        SERVER_ASSERT(cmd->ptr == NULL, 409, "cmd->parameter == NULL");
        svr->param = *(u32 *)svr->recvBuffer;
        break;
    case SVR_CHECK_EXISTING_STAMPS:
        SERVER_ASSERT(cmd->parameter == 0, 414, "cmd->flag == FALSE");
        ptr = MysteryGiftServer_GetSendData(cmd->ptr, &svr->stamp);
        svr->param = MysteryGift_CheckStamps(ptr, svr->linkGameData, ptr);
        break;
    case SVR_GET_CARD_STAT:
        SERVER_ASSERT(cmd->ptr == NULL, 421, "cmd->parameter == NULL");
        svr->param = MysteryGift_GetCardStatFromLinkData(svr->linkGameData, cmd->parameter);
        break;
    case SVR_CHECK_QUESTIONNAIRE:
        SERVER_ASSERT(cmd->parameter == 0, 426, "cmd->flag == FALSE");
        svr->param = MysteryGift_DoesQuestionnaireMatch(svr->linkGameData, cmd->ptr);
        break;
    case SVR_COMPARE:
        SERVER_ASSERT(cmd->parameter == 0, 432, "cmd->flag == FALSE");
        svr->param = MysteryGiftServer_Compare(cmd->ptr, *(void **)svr->recvBuffer);
        break;
    case SVR_LOAD_NEWS:
        SERVER_ASSERT(cmd->parameter == 0, 438, "cmd->flag == FALSE");
        ptr = MysteryGiftServer_GetSendData(cmd->ptr, svr->news);
        MysteryGiftServer_InitSend(svr, MG_LINKID_NEWS, ptr, sizeof(*svr->news));
        break;
    case SVR_LOAD_CARD:
        SERVER_ASSERT(cmd->parameter == 0, 444, "cmd->flag == FALSE");
        ptr = MysteryGiftServer_GetSendData(cmd->ptr, svr->card);
        MysteryGiftServer_InitSend(svr, MG_LINKID_CARD, ptr, sizeof(*svr->card));
        break;
    case SVR_LOAD_STAMP:
        SERVER_ASSERT(cmd->parameter == 0, 450, "cmd->flag == FALSE");
        ptr = MysteryGiftServer_GetSendData(cmd->ptr, &svr->stamp);
        MysteryGiftServer_InitSend(svr, MG_LINKID_STAMP, ptr, sizeof(svr->stamp));
        break;
    case SVR_LOAD_RAM_SCRIPT:
        if (cmd->ptr == NULL)
            MysteryGiftServer_InitSend(svr, MG_LINKID_RAM_SCRIPT, svr->ramScript, svr->ramScriptSize);
        else
            MysteryGiftServer_InitSend(svr, MG_LINKID_RAM_SCRIPT, cmd->ptr, cmd->parameter);
        break;
    case SVR_LOAD_CLIENT_SCRIPT:
        if (cmd->ptr == NULL)
            MysteryGiftServer_InitSend(svr, MG_LINKID_CLIENT_SCRIPT, svr->clientScript, svr->clientScriptSize);
        else
            MysteryGiftServer_InitSend(svr, MG_LINKID_CLIENT_SCRIPT, cmd->ptr, cmd->parameter);
        break;
    case SVR_LOAD_EREADER_TRAINER:
        SERVER_ASSERT(cmd->parameter == 0, 472, "cmd->flag == FALSE");
        MysteryGiftServer_InitSend(svr, MG_LINKID_EREADER_TRAINER, cmd->ptr, sizeof(struct BattleTowerEReaderTrainer));
        break;
    case SVR_LOAD_MSG:
        MysteryGiftServer_InitSend(svr, MG_LINKID_DYNAMIC_MSG, cmd->ptr, cmd->parameter);
        break;
    case SVR_LOAD_UNK_2:
        MysteryGiftServer_InitSend(svr, MG_LINKID_UNK_2, cmd->ptr, cmd->parameter);
        break;
    case SVR_COPY_CARD:
        SERVER_ASSERT(cmd->parameter == 0, 487, "cmd->flag == FALSE");
        memcpy(svr->card, cmd->ptr, sizeof(*svr->card));
        break;
    case SVR_COPY_NEWS:
        SERVER_ASSERT(cmd->parameter == 0, 492, "cmd->flag == FALSE");
        memcpy(svr->news, cmd->ptr, sizeof(*svr->news));
        break;
    case SVR_COPY_STAMP:
        SERVER_ASSERT(cmd->parameter == 0, 497, "cmd->flag == FALSE");
        svr->stamp = *(u32 *)cmd->ptr;
        break;
    case SVR_SET_RAM_SCRIPT:
        svr->ramScript = cmd->ptr;
        svr->ramScriptSize = cmd->parameter;
        break;
    case SVR_SET_CLIENT_SCRIPT:
        svr->clientScript = cmd->ptr;
        svr->clientScriptSize = cmd->parameter;
        break;
    case SVR_COPY_SAVED_CARD:
        SERVER_ASSERT(cmd->parameter == 0 && cmd->ptr == NULL, 512, "cmd->flag == FALSE && cmd->parameter == NULL");
        memcpy(svr->card, GetSavedWonderCard(), sizeof(*svr->card));
        DisableWonderCardSending(svr->card);
        break;
    case SVR_COPY_SAVED_NEWS:
        SERVER_ASSERT(cmd->parameter == 0 && cmd->ptr == NULL, 518, "cmd->flag == FALSE && cmd->parameter == NULL");
        memcpy(svr->news, GetSavedWonderNews(), sizeof(*svr->news));
        break;
    case SVR_COPY_SAVED_RAM_SCRIPT:
        SERVER_ASSERT(cmd->parameter == 0 && cmd->ptr == NULL, 523, "cmd->flag == FALSE && cmd->parameter == NULL");
        svr->ramScript = GetSavedRamScriptIfValid();
        break;
    case SVR_LOAD_UNK_1:
        MysteryGiftServer_InitSend(svr, MG_LINKID_UNK_1, cmd->ptr, cmd->parameter);
        break;
    }

    return SVR_RET_ACTIVE;
}

static u32 (*const sFuncTable[])(struct MysteryGiftServer *) = {
    [FUNC_INIT] = Server_Init,
    [FUNC_DONE] = Server_Done,
    [FUNC_RECV] = Server_Recv,
    [FUNC_SEND] = Server_Send,
    [FUNC_RUN] = Server_Run
};

static u32 MysteryGiftServer_CallFunc(struct MysteryGiftServer *svr)
{
    u32 response;
    SERVER_ASSERT(svr->funcId < ARRAY_COUNT(sFuncTable), 552, "svr->mainseqno < NELEMS(func_tbl)");
    response = sFuncTable[svr->funcId](svr);
    SERVER_ASSERT(svr->funcId < ARRAY_COUNT(sFuncTable), 554, "svr->mainseqno < NELEMS(func_tbl)");
    return response;
}
