#ifndef GUARD_APPRENTICE_H
#define GUARD_APPRENTICE_H

#include "constants/apprentice.h"

struct ApprenticeTrainer
{
    u8 name[NUM_LANGUAGES - 1][PLAYER_NAME_LENGTH + 1]; // For all languages except the unused one.
    u16 otId;
    u8 facilityClass;
    u16 species[APPRENTICE_SPECIES_COUNT];
    u8 id;
    u16 speechLost[EASY_CHAT_BATTLE_WORDS_COUNT];
};

extern const struct ApprenticeTrainer gApprentices[];

void BufferApprenticeChallengeText(u8 saveApprenticeId);
void Apprentice_ScriptContext_Enable(void);
void ResetApprenticeStruct(struct Apprentice *apprentice);
void ResetAllApprenticeData(void);
void CallApprenticeFunction(void);
const u8 *GetApprenticeNameInLanguage(u32 apprenticeId, s32 language);
#ifdef DEBUG
bool8 DebugApprenticeAllocData(void);
bool8 DebugApprenticeFreeData(void);
void DebugInitApprenticeData(void);
void DebugResetApprenticeFlags(void);
void DebugResetPlayerApprentice(void);
void DebugSetApprenticeQuestions(void);
void Task_DebugApprenticeSchedule(u8 taskId);
void Task_DebugApprenticeSaved(u8 taskId);
void Task_DebugApprenticeDayFlag(u8 taskId);
void Task_DebugApprenticeEncounterChance(u8 taskId);
void Task_DebugApprenticeLeaveAnimation(u8 taskId);
void Task_DebugApprenticeWritePtr(u8 taskId);
void Task_DebugApprenticeQuestionCount(u8 taskId);
void Task_DebugApprenticeNo(u8 taskId);
#endif

#endif // GUARD_APPRENTICE_H
