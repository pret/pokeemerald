#ifndef GUARD_RESET_RTC_SCREEN_H
#define GUARD_RESET_RTC_SCREEN_H

void CB2_InitResetRtcScreen(void);

#ifdef DEBUG
void DebugStartResetRtcScreen(void);
void DebugSetGameTime(void);
void DebugSetSavedGameTime(void);
void Task_DebugRtcWatch(u8 taskId);
#endif

#endif // GUARD_RESET_RTC_SCREEN_H
