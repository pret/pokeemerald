#ifndef GUARD_DEBUG_MENU_BMP_H
#define GUARD_DEBUG_MENU_BMP_H

void DebugMenu_DestroyWindow(void);
u8 DebugMenu_GetWindowId(void);
u8 DebugMenu_CreateWindow(u8 inX, u8 inY, u8 inSx, u8 inSy);
void DebugMenu_Exit(void);
void DebugMenu_LoadTextGfx(void);
u8 DebugMenu_CreateSubWindow(u8 inX, u8 inY, u8 inSx, u8 inSy);

#endif // GUARD_DEBUG_MENU_BMP_H
