#ifndef GUARD_DEBUG_MENU_INTERNAL_H
#define GUARD_DEBUG_MENU_INTERNAL_H

u8 DebugAction_BoxPassword(void);
void DebugMenu_OpenCardTools(void);
u8 DebugAction_ContestTest(void);
void DebugStartBootMenu(void);
void CB2_ExitDebugBootMenu(void);
void DebugAnimTest_InitFront(u8 flag);
void DebugAnimTest_InitBack(u8 flag);
void DebugFontTest_Init(void);
u8 InitDebugFrontierMenu(void);
u8 DebugAction_WorldMenu(void);
void DebugWorld_InitPartyEditor(void);
u8 DebugAction_InspectPartySecret(void);
u8 DebugAction_RngTest(void);
u8 DebugAction_ChangeTrainerId(void);
void DebugMakeEReaderTrainer(struct BattleTowerEReaderTrainer *trainer, const u8 *name, u32 trainerId);
u8 DebugAction_Localization(void);
u8 DebugAction_MiscMenu(void);
u8 OpenDebugFlyMap(void);
u8 DebugAction_LilycoveMenu(void);
void InitDebugTvMenu(void);
void DebugMonMaker_Init(void);
void DebugMonGraphics_Init(void);
void DebugTrainerGraphics_Init(void);

#endif
