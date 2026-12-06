#ifndef GUARD_DEBUG_MENU_H
#define GUARD_DEBUG_MENU_H

enum
{
    DEBUG_BATTLE_FLAG_AI_DEBUG      = 1 << 0,
    DEBUG_BATTLE_FLAG_PARTY_ATTACK  = 1 << 1,
    DEBUG_BATTLE_FLAG_MOVE_DEBUG    = 1 << 2,
    DEBUG_BATTLE_FLAG_DEBUG         = 1 << 3,
    DEBUG_BATTLE_FLAG_TRAINER       = 1 << 4,
    DEBUG_BATTLE_FLAG_NO_AI_ITEM    = 1 << 5,
    DEBUG_BATTLE_FLAG_NO_BADGE      = 1 << 6,
    DEBUG_BATTLE_FLAG_AUTO          = 1 << 7,
    DEBUG_BATTLE_FLAG_DEO_NO_CALC   = 1 << 8,
    DEBUG_BATTLE_FLAG_FRONTIER_LV1  = 1 << 9,
    DEBUG_BATTLE_FLAG_FORCE_SHINY   = 1 << 10,
    DEBUG_BATTLE_FLAG_KEY_DEBUG     = 1 << 11,
    DEBUG_BATTLE_FLAG_MOVE_POINTS   = 1 << 12,
    DEBUG_BATTLE_FLAG_RND_VIEW      = 1 << 13,
    DEBUG_BATTLE_FLAG_PICKUP_ALL    = 1 << 14,
    DEBUG_BATTLE_FLAG_REC_FIGHT     = 1 << 15,
};

#ifdef DEBUG
#include "task.h"

// Like DmaClearLarge, but checks the size before the first transfer.
#define DebugDmaClearLarge(dmaNum, dest, size, bit)    \
{                                                      \
    u32 _dst = (u32)(dest);                            \
    u32 _len = (u32)(size);                            \
    while (TRUE)                                       \
    {                                                  \
        if (_len <= 0x1000)                            \
        {                                              \
            DmaClear##bit(dmaNum, (void *)_dst, _len); \
            break;                                     \
        }                                              \
        DmaClear##bit(dmaNum, (void *)_dst, 0x1000);   \
        _dst += 0x1000;                                \
        _len -= 0x1000;                                \
    }                                                  \
}

#include "new_game.h"

extern u32 gDebugBattleFlags;
extern u32 gDebugAiFlags;
extern u32 gDebugPalaceRandomCallCount;
extern vu32 gDebugWork;
extern u8 gDebugSkipContestJudging;

void DebugResourceOverflow(const u8 *message);
void DebugMenu_Open(void);
u8 DebugAction_DaycareTest(void);
void InitDebugEventMenu(void);
void CB2_InitDebugBootMenu(void);
void DebugFightInit(void);
void SndTestInit(void);
void Task_ShowBattleMovePoints(u8 taskId);
void Task_ShowBattleRngState(u8 taskId);
void CB2_InitDebugRtc(void);

void CB2_DebugNewGame(void);
void DebugSetMauvilleOldMan(u8 id);
void DebugSetLilycoveLady(u8 id);
void DebugResetLilycoveLadyState(void);
void DebugDisableQuizAuthorCheck(void);
u8 DebugGetQuizLadyQuestion(void);
void DebugSetQuizLadyQuestion(u8 questionId);
u8 DebugGetQuizLadyPrevQuestion(void);
void DebugSetQuizLadyPrevQuestion(u8 questionId);
u8 DebugGetFavorLadyNumAcceptedItems(void);
void DebugBufferFavorLadyRequest(u8 *dest);
void DebugBufferFavorLadyBestItem(u8 *dest);
void DebugSetFavorLadyFavor(u8 favorId);
void DebugSetFavorLadyNumItemsGiven(u8 numItems);
void DebugBufferContestLadyCategory(u8 *dest);
void DebugSetContestLadyCategory(u8 category);
void DebugBufferContestLadyTvMon(u8 *category, u8 *nickname);
void DebugBufferPlayerName(u8 *dest);
u8 DebugGetContestLadyTvPokeblockState(void);
void DebugSetContestLadyTvCategory(u8 category);
void DebugSetContestLadyTvPokeblockState(u8 pokeblockState);
void DebugSetHighScoreContest(void);
bool8 DebugTowerRecordExists(u8 id);
void DebugGiveStartingItems(void);
#endif // DEBUG

#endif // GUARD_DEBUG_MENU_H
