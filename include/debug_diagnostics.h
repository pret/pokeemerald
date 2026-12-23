#ifndef GUARD_DEBUG_DIAGNOSTICS_H
#define GUARD_DEBUG_DIAGNOSTICS_H

#ifdef DEBUG
u32 DebugGetMemoryState(void);
bool32 DebugCheckMemoryState(u32 state);
void DebugCheckAllocCount(u32 count);
void DebugWarningInit(void);
void DebugWarningPrint(int x, int y, const u8 *text);
void DebugWarningDisplay(void);
void DebugWarningQuit(void);
void DebugLightAssert(const char *file, u32 line, const char *expression);
//#define DEBUG_ASSERT_ENABLE
#ifdef DEBUG_ASSERT_ENABLE
#define DEBUG_ASSERT(exp) \
    do \
    { \
        if (!(exp)) \
            DebugLightAssert(__FILE__, __LINE__, #exp); \
    } while (0)
#else
#define DEBUG_ASSERT(exp)
#endif
#else
#define DEBUG_ASSERT(exp) ((void)0)
#endif

#endif
