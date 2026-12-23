#ifndef GUARD_MATCH_CALL_H
#define GUARD_MATCH_CALL_H

enum {
    MATCH_CALL_TYPE_NON_TRAINER,
    MATCH_CALL_TYPE_TRAINER,
    MATCH_CALL_TYPE_WALLY,
    MATCH_CALL_TYPE_BIRCH,
    MATCH_CALL_TYPE_MAY_BRENDAN,
    MATCH_CALL_TYPE_GYMLEADER_ELITEFOUR
};

s32 GetRematchIdxByTrainerIdx(s32 trainerIdx);
void InitMatchCallCounters(void);
bool32 TryStartMatchCall(void);
bool32 IsMatchCallTaskActive(void);
void StartMatchCallFromScript(const u8 *message);
void BufferPokedexRatingForMatchCall(u8 *destStr);
bool32 SelectMatchCallMessage(int trainerId, u8 *str);
void LoadMatchCallWindowGfx(u32 windowId, u32 destOffset, u32 paletteId);
void DrawMatchCallTextBoxBorder(u32 windowId, u32 tileOffset, u32 paletteId);

enum
{
    DEBUG_CALL_NORMAL,
    DEBUG_CALL_REMATCH,
    DEBUG_CALL_OTHER,
    DEBUG_CALL_TYPE_COUNT,
};

#ifdef DEBUG
struct DebugMatchCall
{
    u8 active;
    u8 type;
    u8 group;
    u8 number;
};

extern struct DebugMatchCall gDebugMatchCall;
s32 GetDebugCallGroupCount(s32 type);
s32 GetDebugCallMessageCount(s32 type, s32 group);
void DebugForceMatchCall(void);
void DebugBufferRematchCaller(u8 *dest);
#endif

#endif //GUARD_MATCH_CALL_H
