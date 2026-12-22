#ifndef GUARD_GBA_SYSCALL_H
#define GUARD_GBA_SYSCALL_H

struct SoundInfo;
struct MusicPlayerInfo;
struct MusicPlayerTrack;
struct SongHeader;
struct WaveData;

#define RESET_EWRAM      0x01
#define RESET_IWRAM      0x02
#define RESET_PALETTE    0x04
#define RESET_VRAM       0x08
#define RESET_OAM        0x10
#define RESET_SIO_REGS   0x20
#define RESET_SOUND_REGS 0x40
#define RESET_REGS       0x80
#define RESET_ALL        0xFF

void SoftReset(u32 resetFlags);

// Always restarts from the cartridge.
void SoftResetRom(u32 resetFlags);

// Always restarts from EWRAM, which is never cleared.
void SoftResetExram(u32 resetFlags);

void RegisterRamReset(u32 resetFlags);

#define Halt() asm("svc 2")

// The LCD must be turned off first.
#define Stop()            \
    do                    \
    {                     \
        SoundBiasReset(); \
        asm("svc 3");     \
        SoundBiasSet();   \
    } while (0)

void IntrWait(bool8 clearOldFlags, u16 intrFlags);

void VBlankIntrWait(void);

s32 Div(s32 num, s32 denom);

// Like Div, with the arguments in the order used by ARM's library.
s32 DivArm(s32 denom, s32 num);

s32 DivRem(s32 num, s32 denom);

// Like DivRem, with the arguments in the order used by ARM's library.
s32 DivRemArm(s32 denom, s32 num);

u16 Sqrt(u32 num);

s16 ArcTan(s16 tan);

u16 ArcTan2(s16 x, s16 y);

#define CPU_SET_SRC_FIXED 0x01000000
#define CPU_SET_16BIT     0x00000000
#define CPU_SET_32BIT     0x04000000

void CpuSet(const void *src, void *dest, u32 control);

#if MODERN
// NOTE: Assumes 16-bit CpuSets unless control is a constant and has
// CPU_SET_32BIT set.
#define CpuSet(src, dest, control) \
    do \
    { \
        _Static_assert(_Alignof(src) >= __builtin_choose_expr(__builtin_constant_p(control), ((control) & CPU_SET_32BIT) ? 4 : 2, 2), "source potentially unaligned"); \
        _Static_assert(_Alignof(dest) >= __builtin_choose_expr(__builtin_constant_p(control), ((control) & CPU_SET_32BIT) ? 4 : 2, 2), "destination potentially unaligned"); \
        CpuSet(src, dest, control); \
    } while (0)
#endif

#define CPU_FAST_SET_SRC_FIXED 0x01000000

void CpuFastSet(const void *src, void *dest, u32 control);

#if MODERN
#define CpuFastSet(src, dest, control) \
    do \
    { \
        _Static_assert(_Alignof(src) >= 4, "source potentially unaligned"); \
        _Static_assert(_Alignof(dest) >= 4, "destination potentially unaligned"); \
        CpuFastSet(src, dest, control); \
    } while (0)
#endif

void BgAffineSet(const struct BgAffineSrcData *src, struct BgAffineDstData *dest, s32 count);

void ObjAffineSet(const struct ObjAffineSrcData *src, void *dest, s32 count, s32 offset);

void BitUnPack(const void *src, void *dest, const struct BitUnPackParam *param);

void LZ77UnCompWram(const u32 *src, void *dest);

void LZ77UnCompVram(const u32 *src, void *dest);

void HuffUnComp(const u32 *src, void *dest);

void RLUnCompWram(const u32 *src, void *dest);

void RLUnCompVram(const u32 *src, void *dest);

void Diff8bitUnFilterWram(const u32 *src, void *dest);

void Diff8bitUnFilterVram(const u32 *src, void *dest);

void Diff16bitUnFilter(const u32 *src, void *dest);

void SoundBiasSet(void);

void SoundBiasReset(void);

void SoundBiasChange(u32 up);

// The functions below run the BIOS's own copy of the sound driver, not m4a.
void SoundDriverInit(struct SoundInfo *soundInfo);

void SoundDriverMode(u32 mode);

void SoundDriverMain(void);

void SoundDriverVSync(void);

// Doesn't work properly when the driver has been extended by a library such as m4a.
void SoundChannelClear(void);

void SoundDriverVSyncOff(void);

void SoundDriverVSyncOn(void);

u32 MidiKey2Freq(struct WaveData *wav, u8 key, u8 fineAdjust);

void MusicPlayerOpen(struct MusicPlayerInfo *mplayInfo, struct MusicPlayerTrack *tracks, u8 trackCount);

void MusicPlayerStart(struct MusicPlayerInfo *mplayInfo, struct SongHeader *songHeader);

void MusicPlayerStop(struct MusicPlayerInfo *mplayInfo);

void MusicPlayerContinue(struct MusicPlayerInfo *mplayInfo);

void MusicPlayerFadeOut(struct MusicPlayerInfo *mplayInfo, u16 speed);

int MultiBoot(struct MultiBootParam *mp);

#endif // GUARD_GBA_SYSCALL_H
