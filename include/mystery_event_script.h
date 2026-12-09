#ifndef GUARD_MYSTERY_EVENT_SCRIPT_H
#define GUARD_MYSTERY_EVENT_SCRIPT_H

enum {
    MEVENT_STATUS_LOAD_OK,
    MEVENT_STATUS_LOAD_ERROR,
    MEVENT_STATUS_SUCCESS,
    MEVENT_STATUS_FAILURE,
    MEVENT_STATUS_FF = 0xFF
};

void InitMysteryEventScriptContext(u8 *script);
bool32 RunMysteryEventScriptContextCommand(u32 *status);
u32 RunMysteryEventScript(u8 *script);
void SetMysteryEventScriptStatus(u32 status);
u16 GetRecordMixingGift(void);

#define DEBUG_EVENT_BLOCK_SIZE 0x2004

#ifdef DEBUG
struct DebugEventSample
{
    const u8 *name;
    u32 (*make)(u8 *dst);
};

extern const struct DebugEventSample gDebugEventSamples[];
extern const u8 gDebugEventSampleCount;
extern const u8 *const gDebugEventSampleRanges[][2];
#endif

#endif // GUARD_MYSTERY_EVENT_SCRIPT_H
