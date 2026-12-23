#include "global.h"
#include "walda_phrase.h"
#ifdef DEBUG
#include "random.h"
#include "bg.h"
#include "gpu_regs.h"
#include "malloc.h"
#include "debug_message.h"
#include "menu.h"
#include "palette.h"
#include "sound.h"
#include "constants/songs.h"
#include "constants/rgb.h"
#endif
#include "string_util.h"
#include "event_data.h"
#include "naming_screen.h"
#include "main.h"
#include "text.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon_storage_system.h"
#include "field_screen_effect.h"

extern const u8 gText_Peekaboo[];

static void CB2_HandleGivenWaldaPhrase(void);
static u32 GetWaldaPhraseInputCase(u8 *);
static bool32 TryCalculateWallpaper(u16 *, u16 *, u8 *, u8 *, u16, const u8 *);
static void SetWallpaperDataFromLetter(u8 *, const u8 *, u32, u32, u32);
static u32 GetWallpaperDataBits(const u8 *, u32, u32);
static void RotateWallpaperDataLeft(u8 *, u32, u32);
static void MaskWallpaperData(u8 *, u32, u8);

// There are 32 (2^5) unique letters allowed in a successful phrase for Walda.
#define BITS_PER_LETTER 5

// The letters allowed in a successful phrase for Walda
// All vowels are excluded, as well as X/x, Y/y, l, r, t, v, w, and z.
static const u8 sWaldaLettersTable[1 << BITS_PER_LETTER] =
{
    CHAR_B, CHAR_C, CHAR_D, CHAR_F, CHAR_G, CHAR_H, CHAR_J, CHAR_K, CHAR_L, CHAR_M, CHAR_N, CHAR_P, CHAR_Q, CHAR_R, CHAR_S, CHAR_T, CHAR_V, CHAR_W, CHAR_Z,
    CHAR_b, CHAR_c, CHAR_d, CHAR_f, CHAR_g, CHAR_h, CHAR_j, CHAR_k,         CHAR_m, CHAR_n, CHAR_p, CHAR_q,         CHAR_s
};

enum
{
    PHRASE_CHANGED,
    PHRASE_NO_CHANGE,
    PHRASE_EMPTY
};

u16 TryBufferWaldaPhrase(void)
{
    if (IsWaldaPhraseEmpty())
        return FALSE;

    StringCopy(gStringVar1, GetWaldaPhrasePtr());
    return TRUE;
}

void DoWaldaNamingScreen(void)
{
    StringCopy(gStringVar2, GetWaldaPhrasePtr());
    DoNamingScreen(NAMING_SCREEN_WALDA, gStringVar2, 0, 0, 0, CB2_HandleGivenWaldaPhrase);
}

static void CB2_HandleGivenWaldaPhrase(void)
{
    gSpecialVar_0x8004 = GetWaldaPhraseInputCase(gStringVar2);

    switch (gSpecialVar_0x8004)
    {
    case PHRASE_EMPTY:
        // If saved phrase is also empty, set default phrase
        // Otherwise keep saved phrase
        if (IsWaldaPhraseEmpty())
            SetWaldaPhrase(gText_Peekaboo);
        else
            gSpecialVar_0x8004 = PHRASE_NO_CHANGE;
        break;
    case PHRASE_CHANGED:
        SetWaldaPhrase(gStringVar2);
        break;
    case PHRASE_NO_CHANGE:
        break;
    }

    StringCopy(gStringVar1, GetWaldaPhrasePtr());
    gFieldCallback = FieldCB_ContinueScriptHandleMusic;
    SetMainCallback2(CB2_ReturnToField);
}

static u32 GetWaldaPhraseInputCase(u8 *inputPtr)
{
    // No input given
    if (inputPtr[0] == EOS)
        return PHRASE_EMPTY;

    // Input given is the same as saved phrase
    if (StringCompare(inputPtr, GetWaldaPhrasePtr()) == 0)
        return PHRASE_NO_CHANGE;

    // Input is new phrase
    return PHRASE_CHANGED;
}

u16 TryGetWallpaperWithWaldaPhrase(void)
{
    u16 backgroundClr, foregroundClr;
    u8 patternId, iconId;
    u16 trainerId = GetTrainerId(gSaveBlock2Ptr->playerTrainerId);
    gSpecialVar_Result = TryCalculateWallpaper(&backgroundClr, &foregroundClr, &iconId, &patternId, trainerId, GetWaldaPhrasePtr());

    if (gSpecialVar_Result)
    {
        SetWaldaWallpaperPatternId(patternId);
        SetWaldaWallpaperIconId(iconId);
        SetWaldaWallpaperColors(backgroundClr, foregroundClr);
    }

    SetWaldaWallpaperLockedOrUnlocked(gSpecialVar_Result);
    return (bool8)gSpecialVar_Result;
}

static u8 GetLetterTableId(u8 letter)
{
    s32 i;

    for (i = 0; i < ARRAY_COUNT(sWaldaLettersTable); i++)
    {
        if (sWaldaLettersTable[i] == letter)
            return i;
    }

    return ARRAY_COUNT(sWaldaLettersTable);
}

// Attempts to generate a wallpaper based on the given trainer id and phrase.
// Returns TRUE if successful and sets the wallpaper results to the given pointers.
// Returns FALSE if no wallpaper was generated (Walda "didn't like" the phrase).
// A 9-byte array is used to calculate the wallpaper's data.
// The elements of this array are defined below.
#define BG_COLOR_LO  data[0]
#define BG_COLOR_HI  data[1]
#define FG_COLOR_LO  data[2]
#define FG_COLOR_HI  data[3]
#define ICON_ID      data[4]
#define PATTERN_ID   data[5]
#define TID_CHECK_HI data[6]
#define TID_CHECK_LO data[7]
#define KEY          data[8]
#define NUM_WALLPAPER_DATA_BYTES 9
#define TO_BIT_OFFSET(i)  (3 + (8 * (i))) // Convert a position in the phrase to a bit number into the wallpaper data array
static bool32 TryCalculateWallpaper(u16 *backgroundClr, u16 *foregroundClr, u8 *iconId, u8 *patternId, u16 trainerId, const u8 *phrase)
{
    s32 i;
    u8 data[NUM_WALLPAPER_DATA_BYTES];
    u8 charsByTableId[WALDA_PHRASE_LENGTH];

    // Reject any phrase that does not use the full length
    if (StringLength(phrase) != WALDA_PHRASE_LENGTH)
        return FALSE;

    // Reject any phrase that uses characters not in sWaldaLettersTable
    for (i = 0; i < WALDA_PHRASE_LENGTH; i++)
    {
        charsByTableId[i] = GetLetterTableId(phrase[i]);
        if (charsByTableId[i] == ARRAY_COUNT(sWaldaLettersTable))
            return FALSE;
    }

    // Use the given phrase to populate the wallpaper data array
    // The data array is 9 bytes (72 bits) long, and each letter contributes to 5 bits of the array
    // Because the phrase is 15 letters long there are 75 bits from the phrase to distribute
    // Therefore the last letter contributes to the last 2 bits of the array, and the remaining 3 bits wrap around
    for (i = 0; i < WALDA_PHRASE_LENGTH - 1; i++)
        SetWallpaperDataFromLetter(data, charsByTableId, BITS_PER_LETTER * i, TO_BIT_OFFSET(i), BITS_PER_LETTER);

    // Do first 2 bits of the last letter
    SetWallpaperDataFromLetter(data, charsByTableId, BITS_PER_LETTER * (WALDA_PHRASE_LENGTH - 1), TO_BIT_OFFSET(WALDA_PHRASE_LENGTH - 1), 2);

    // Check the first 3 bits of the data array against the remaining 3 bits of the last letter
    // Reject the phrase if they are not already the same
    if (GetWallpaperDataBits(data, 0, 3) != GetWallpaperDataBits(charsByTableId, TO_BIT_OFFSET(WALDA_PHRASE_LENGTH - 1) + 2, 3))
        return FALSE;

    // Perform some relatively arbitrary changes to the wallpaper data using the last byte (KEY)
    RotateWallpaperDataLeft(data, NUM_WALLPAPER_DATA_BYTES,     21);
    RotateWallpaperDataLeft(data, NUM_WALLPAPER_DATA_BYTES - 1, KEY & 0xF);
    MaskWallpaperData(data, NUM_WALLPAPER_DATA_BYTES - 1, KEY >> 4);

    // Reject the results of any phrase that are 'incompatible' with the player's trainer id
    if (TID_CHECK_HI != (BG_COLOR_LO ^ FG_COLOR_LO ^ ICON_ID ^ (trainerId >> 8)))
        return FALSE;
    if (TID_CHECK_LO != (BG_COLOR_HI ^ FG_COLOR_HI ^ PATTERN_ID ^ (trainerId & 0xFF)))
        return FALSE;

    // Successful phrase, save resulting wallpaper
    memcpy(backgroundClr, &BG_COLOR_LO, 2);
    memcpy(foregroundClr, &FG_COLOR_LO, 2);

    *iconId = ICON_ID;
    *patternId = PATTERN_ID;

    return TRUE;
}

static void RotateWallpaperDataLeft(u8 *data, u32 size, u32 numShifts)
{
    s32 j;
    u8 temp1, temp2;

    while (numShifts--)
    {
        temp1 = (data[0] & (1 << 7)) >> 7;

        for (j = size - 1; j >= 0; j--)
        {
            temp2 = (data[j] & (1 << 7)) >> 7;
            data[j] <<= 1;
            data[j] |= temp1;
            temp1 = temp2;
        }
    }
}

static void MaskWallpaperData(u8 *data, u32 size, u8 mask)
{
    u32 i;

    mask |= (mask << 4);

    for (i = 0; i < size; i++)
        data[i] ^= mask;
}

static bool8 GetWallpaperDataBit(const u8 *data, u32 bitNum)
{
    u32 i = bitNum / 8;
    u32 flag = (1 << 7) >> (bitNum % 8);

    return (data[i] & flag) != 0;
}

static void SetWallpaperDataBit(u8 *data, u32 bitNum)
{
    u32 i = bitNum / 8;
    u8 flag = (1 << 7) >> (bitNum % 8);

    data[i] |= flag;
}

static void ClearWallpaperDataBit(u8 *data, u32 bitNum)
{
    u32 i = bitNum / 8;
    u8 mask = ~((1 << 7) >> (bitNum % 8));

    data[i] &= mask;
}

static void SetWallpaperDataFromLetter(u8 *data, const u8 *letterTableIds, u32 setOffset, u32 getOffset, u32 numBits)
{
    u32 i;

    for (i = 0; i < numBits; i++)
    {
        if (GetWallpaperDataBit(letterTableIds, getOffset + i))
            SetWallpaperDataBit(data, setOffset + i);
        else
            ClearWallpaperDataBit(data, setOffset + i);
    }
}

#ifdef DEBUG
enum WININDEX
{
    COL1STR_WIN,
    COL2STR_WIN,
    CHARSTR_WIN,
    IDSTR_WIN,
    COL1R_WIN,
    COL1G_WIN,
    COL1B_WIN,
    COL2R_WIN,
    COL2G_WIN,
    COL2B_WIN,
    COL1SUMPLE_WIN,
    COL2SUMPLE_WIN,
    CHAR_WIN,
    SCRN_WIN,
    ID_WIN,
    KETTEISTR_WIN,
    PWD_WIN,
    INFO_WIN,
    WIN_MAX,
};

enum SEQ
{
    SEQ_SCREEN_INIT,
    SEQ_SELECTITEM,
    SEQ_OUTPUT,
    SEQ_FADEOUT,
    SEQ_QUIT,
};

struct DebugWallpaperEditor
{
    u16 col1R;
    u16 col1G;
    u16 col1B;

    u16 col2R;
    u16 col2G;
    u16 col2B;

    u16 iconId;
    u16 patternId;
    u16 id;
    u16 selectedItem;

    u16 idDigit;

    u32 seq;
    u16 taskId;

    u8 pwd[16];
};

static void CB2_WallpaperEditorMain(void);
static void VBlankCB_WallpaperEditor(void);
static void InitEditorState(struct DebugWallpaperEditor *editor);
static void Task_WallpaperEditor(u8 id);
static void EditorInitScreen(struct DebugWallpaperEditor *editor);
static void EditorSelectItem(struct DebugWallpaperEditor *editor);
static void EditorOutput(struct DebugWallpaperEditor *editor);
static void EditorFadeOut(struct DebugWallpaperEditor *editor);
static void EditorQuit(struct DebugWallpaperEditor *editor);
static void PrintFixedLabel(int win, bool32 sel);
static void PrintFieldValue(struct DebugWallpaperEditor *editor, int win, bool32 sel);
static u16 *GetWinValuePtr(struct DebugWallpaperEditor *editor, int win);
static u16 GetWinValue(struct DebugWallpaperEditor *editor, int win);
static u16 GetWinDigits(int win);
static void ModifyFieldValue(struct DebugWallpaperEditor *editor, int win, int val);
static void ModifyTrainerIdDigit(struct DebugWallpaperEditor *editor, int win, int val);
static u16 GetMaxValue(int win);
static void CopyDebugPassword(const u8 *pwd);
static void EncodeDebugWallpaperPassword(u16 col1, u16 col2, u8 iconId, u8 patternId, u16 id, u8 *dst);
static void RotateWallpaperDataRight(u8 *dat, u32 size, u32 num);

void DebugStartBoxPassword(void)
{
    struct DebugWallpaperEditor *editor;
    u8 taskId;

    ResetSpriteData();
    ResetTasks();

    taskId = CreateTask(Task_WallpaperEditor, 0);
    editor = Alloc(sizeof(struct DebugWallpaperEditor));
    editor->taskId = taskId;
    SetWordTaskArg(taskId, 0, (u32)editor);

    InitEditorState(editor);

    SetMainCallback2(CB2_WallpaperEditorMain);
    SetVBlankCallback(VBlankCB_WallpaperEditor);
}

static void CB2_WallpaperEditorMain(void)
{
    RunTasks();
    UpdatePaletteFade();
}

static void VBlankCB_WallpaperEditor(void)
{
    TransferPlttBuffer();
}

static void InitEditorState(struct DebugWallpaperEditor *editor)
{
    u16 col[2];

    memcpy(col, GetWaldaWallpaperColorsPtr(), sizeof(u16) * 2);

    editor->seq = 0;

    editor->id = GetTrainerId(gSaveBlock2Ptr->playerTrainerId) & 0xffff;

    editor->col1R = GET_R(col[0]);
    editor->col1G = GET_G(col[0]);
    editor->col1B = GET_B(col[0]);
    editor->col2R = GET_R(col[1]);
    editor->col2G = GET_G(col[1]);
    editor->col2B = GET_B(col[1]);

    editor->iconId = GetWaldaWallpaperIconId();
    editor->patternId = GetWaldaWallpaperPatternId();

    editor->selectedItem = COL1R_WIN;
    editor->idDigit = 4;

    editor->pwd[0] = EOS;
}

static void Task_WallpaperEditor(u8 id)
{
    typedef void (*SeqFunc)(struct DebugWallpaperEditor *);

    static const SeqFunc sSeqFuncs[] = {
        EditorInitScreen, EditorSelectItem, EditorOutput, EditorFadeOut, EditorQuit,
    };
    struct DebugWallpaperEditor *editor = (struct DebugWallpaperEditor *)GetWordTaskArg(id, 0);

    if (IsDma3ManagerBusyWithBgCopy())
        return;

    sSeqFuncs[editor->seq](editor);
}

#define COL1STR_WIN_OX (1)
#define COL1STR_WIN_OY (8)
#define COL1STR_WIN_SIZ_X (17)
#define COL1STR_WIN_SIZ_Y (2)
#define COL1STR_WIN_CHAROFS (1)
#define COL1STR_WIN_SIZE (COL1STR_WIN_SIZ_X * COL1STR_WIN_SIZ_Y)

#define COL1R_WIN_OX (COL1STR_WIN_OX + 7)
#define COL1R_WIN_OY (COL1STR_WIN_OY)
#define COL1R_WIN_SIZ_X (2)
#define COL1R_WIN_SIZ_Y (2)
#define COL1R_WIN_CHAROFS (COL1STR_WIN_CHAROFS + COL1STR_WIN_SIZE)
#define COL1R_WIN_SIZE (COL1R_WIN_SIZ_X * COL1R_WIN_SIZ_Y)

#define COL1G_WIN_OX (COL1STR_WIN_OX + 12)
#define COL1G_WIN_OY (COL1STR_WIN_OY)
#define COL1G_WIN_SIZ_X (2)
#define COL1G_WIN_SIZ_Y (2)
#define COL1G_WIN_CHAROFS (COL1R_WIN_CHAROFS + COL1R_WIN_SIZE)
#define COL1G_WIN_SIZE (COL1G_WIN_SIZ_X * COL1G_WIN_SIZ_Y)

#define COL1B_WIN_OX (COL1STR_WIN_OX + 17)
#define COL1B_WIN_OY (COL1STR_WIN_OY)
#define COL1B_WIN_SIZ_X (2)
#define COL1B_WIN_SIZ_Y (2)
#define COL1B_WIN_CHAROFS (COL1G_WIN_CHAROFS + COL1G_WIN_SIZE)
#define COL1B_WIN_SIZE (COL1G_WIN_SIZ_X * COL1G_WIN_SIZ_Y)

#define COL2STR_WIN_OX (COL1STR_WIN_OX)
#define COL2STR_WIN_OY (COL1STR_WIN_OY + 2)
#define COL2STR_WIN_SIZ_X (COL1STR_WIN_SIZ_X)
#define COL2STR_WIN_SIZ_Y (COL1STR_WIN_SIZ_Y)
#define COL2STR_WIN_CHAROFS (COL1B_WIN_CHAROFS + COL1B_WIN_SIZE)
#define COL2STR_WIN_SIZE (COL2STR_WIN_SIZ_X * COL2STR_WIN_SIZ_Y)

#define COL2R_WIN_OX (COL2STR_WIN_OX + 7)
#define COL2R_WIN_OY (COL2STR_WIN_OY)
#define COL2R_WIN_SIZ_X (2)
#define COL2R_WIN_SIZ_Y (2)
#define COL2R_WIN_CHAROFS (COL2STR_WIN_CHAROFS + COL2STR_WIN_SIZE)
#define COL2R_WIN_SIZE (COL2R_WIN_SIZ_X * COL2R_WIN_SIZ_Y)

#define COL2G_WIN_OX (COL2STR_WIN_OX + 12)
#define COL2G_WIN_OY (COL2STR_WIN_OY)
#define COL2G_WIN_SIZ_X (2)
#define COL2G_WIN_SIZ_Y (2)
#define COL2G_WIN_CHAROFS (COL2R_WIN_CHAROFS + COL2R_WIN_SIZE)
#define COL2G_WIN_SIZE (COL2G_WIN_SIZ_X * COL2G_WIN_SIZ_Y)

#define COL2B_WIN_OX (COL2STR_WIN_OX + 17)
#define COL2B_WIN_OY (COL2STR_WIN_OY)
#define COL2B_WIN_SIZ_X (2)
#define COL2B_WIN_SIZ_Y (2)
#define COL2B_WIN_CHAROFS (COL2G_WIN_CHAROFS + COL2G_WIN_SIZE)
#define COL2B_WIN_SIZE (COL2G_WIN_SIZ_X * COL2G_WIN_SIZ_Y)

#define COL1SUMPLE_WIN_OX (COL1STR_WIN_OX + 20)
#define COL1SUMPLE_WIN_OY (COL1STR_WIN_OY)
#define COL1SUMPLE_WIN_SIZ_X (2)
#define COL1SUMPLE_WIN_SIZ_Y (2)
#define COL1SUMPLE_WIN_CHAROFS (COL2B_WIN_CHAROFS + COL2B_WIN_SIZE)
#define COL1SUMPLE_WIN_SIZE (COL1SUMPLE_WIN_SIZ_X * COL1SUMPLE_WIN_SIZ_Y)

#define COL2SUMPLE_WIN_OX (COL2STR_WIN_OX + 20)
#define COL2SUMPLE_WIN_OY (COL2STR_WIN_OY)
#define COL2SUMPLE_WIN_SIZ_X (2)
#define COL2SUMPLE_WIN_SIZ_Y (2)
#define COL2SUMPLE_WIN_CHAROFS (COL1SUMPLE_WIN_CHAROFS + COL1SUMPLE_WIN_SIZE)
#define COL2SUMPLE_WIN_SIZE (COL2SUMPLE_WIN_SIZ_X * COL2SUMPLE_WIN_SIZ_Y)

#define CHARSTR_WIN_OX (COL1STR_WIN_OX)
#define CHARSTR_WIN_OY (COL2STR_WIN_OY + 2)
#define CHARSTR_WIN_SIZ_X (13)
#define CHARSTR_WIN_SIZ_Y (2)
#define CHARSTR_WIN_CHAROFS (COL2SUMPLE_WIN_CHAROFS + COL2SUMPLE_WIN_SIZE)
#define CHARSTR_WIN_SIZE (CHARSTR_WIN_SIZ_X * CHARSTR_WIN_SIZ_Y)

#define CHAR_WIN_OX (CHARSTR_WIN_OX + 5)
#define CHAR_WIN_OY (CHARSTR_WIN_OY)
#define CHAR_WIN_SIZ_X (2)
#define CHAR_WIN_SIZ_Y (2)
#define CHAR_WIN_CHAROFS (CHARSTR_WIN_CHAROFS + CHARSTR_WIN_SIZE)
#define CHAR_WIN_SIZE (CHAR_WIN_SIZ_X * CHAR_WIN_SIZ_Y)

#define SCRN_WIN_OX (CHARSTR_WIN_OX + 13)
#define SCRN_WIN_OY (CHARSTR_WIN_OY)
#define SCRN_WIN_SIZ_X (2)
#define SCRN_WIN_SIZ_Y (2)
#define SCRN_WIN_CHAROFS (CHAR_WIN_CHAROFS + CHAR_WIN_SIZE)
#define SCRN_WIN_SIZE (SCRN_WIN_SIZ_X * SCRN_WIN_SIZ_Y)

#define IDSTR_WIN_OX (COL1STR_WIN_OX)
#define IDSTR_WIN_OY (CHARSTR_WIN_OY + 2)
#define IDSTR_WIN_SIZ_X (3)
#define IDSTR_WIN_SIZ_Y (2)
#define IDSTR_WIN_CHAROFS (SCRN_WIN_CHAROFS + SCRN_WIN_SIZE)
#define IDSTR_WIN_SIZE (IDSTR_WIN_SIZ_X * IDSTR_WIN_SIZ_Y)

#define ID_WIN_OX (IDSTR_WIN_OX + 3)
#define ID_WIN_OY (IDSTR_WIN_OY)
#define ID_WIN_SIZ_X (5)
#define ID_WIN_SIZ_Y (2)
#define ID_WIN_CHAROFS (IDSTR_WIN_CHAROFS + IDSTR_WIN_SIZE)
#define ID_WIN_SIZE (ID_WIN_SIZ_X * ID_WIN_SIZ_Y)

#define KETTEISTR_WIN_OX (COL1STR_WIN_OX)
#define KETTEISTR_WIN_OY (IDSTR_WIN_OY + 3)
#define KETTEISTR_WIN_SIZ_X (4)
#define KETTEISTR_WIN_SIZ_Y (2)
#define KETTEISTR_WIN_CHAROFS (ID_WIN_CHAROFS + ID_WIN_SIZE)
#define KETTEISTR_WIN_SIZE (KETTEISTR_WIN_SIZ_X * KETTEISTR_WIN_SIZ_Y)

#define PWD_WIN_OX (KETTEISTR_WIN_OX + 6)
#define PWD_WIN_OY (KETTEISTR_WIN_OY)
#define PWD_WIN_SIZ_X (12)
#define PWD_WIN_SIZ_Y (2)
#define PWD_WIN_CHAROFS (KETTEISTR_WIN_CHAROFS + KETTEISTR_WIN_SIZE)
#define PWD_WIN_SIZE (PWD_WIN_SIZ_X * PWD_WIN_SIZ_Y)

#define INFO_WIN_OX (1)
#define INFO_WIN_OY (0)
#define INFO_WIN_SIZ_X (28)
#define INFO_WIN_SIZ_Y (6)
#define INFO_WIN_CHAROFS (PWD_WIN_CHAROFS + PWD_WIN_SIZE)

static void EditorInitScreen(struct DebugWallpaperEditor *editor)
{
    static const struct BgTemplate sBgTemplates[] = {
        {.bg = 0, .mapBaseIndex = 31},
    };

    static const struct WindowTemplate sWindowTemplates[] = {
        {
            0,
            COL1STR_WIN_OX,
            COL1STR_WIN_OY,
            COL1STR_WIN_SIZ_X,
            COL1STR_WIN_SIZ_Y,
            0,
            COL1STR_WIN_CHAROFS,
        },
        {
            0,
            COL2STR_WIN_OX,
            COL2STR_WIN_OY,
            COL2STR_WIN_SIZ_X,
            COL2STR_WIN_SIZ_Y,
            0,
            COL2STR_WIN_CHAROFS,
        },
        {
            0,
            CHARSTR_WIN_OX,
            CHARSTR_WIN_OY,
            CHARSTR_WIN_SIZ_X,
            CHARSTR_WIN_SIZ_Y,
            0,
            CHARSTR_WIN_CHAROFS,
        },
        {
            0,
            IDSTR_WIN_OX,
            IDSTR_WIN_OY,
            IDSTR_WIN_SIZ_X,
            IDSTR_WIN_SIZ_Y,
            0,
            IDSTR_WIN_CHAROFS,
        },
        {
            0,
            COL1R_WIN_OX,
            COL1R_WIN_OY,
            COL1R_WIN_SIZ_X,
            COL1R_WIN_SIZ_Y,
            0,
            COL1R_WIN_CHAROFS,
        },
        {
            0,
            COL1G_WIN_OX,
            COL1G_WIN_OY,
            COL1G_WIN_SIZ_X,
            COL1G_WIN_SIZ_Y,
            0,
            COL1G_WIN_CHAROFS,
        },
        {
            0,
            COL1B_WIN_OX,
            COL1B_WIN_OY,
            COL1B_WIN_SIZ_X,
            COL1B_WIN_SIZ_Y,
            0,
            COL1B_WIN_CHAROFS,
        },
        {
            0,
            COL2R_WIN_OX,
            COL2R_WIN_OY,
            COL2R_WIN_SIZ_X,
            COL2R_WIN_SIZ_Y,
            0,
            COL2R_WIN_CHAROFS,
        },
        {
            0,
            COL2G_WIN_OX,
            COL2G_WIN_OY,
            COL2G_WIN_SIZ_X,
            COL2G_WIN_SIZ_Y,
            0,
            COL2G_WIN_CHAROFS,
        },
        {
            0,
            COL2B_WIN_OX,
            COL2B_WIN_OY,
            COL2B_WIN_SIZ_X,
            COL2B_WIN_SIZ_Y,
            0,
            COL2B_WIN_CHAROFS,
        },
        {
            0,
            COL1SUMPLE_WIN_OX,
            COL1SUMPLE_WIN_OY,
            COL1SUMPLE_WIN_SIZ_X,
            COL1SUMPLE_WIN_SIZ_Y,
            0,
            COL1SUMPLE_WIN_CHAROFS,
        },
        {
            0,
            COL2SUMPLE_WIN_OX,
            COL2SUMPLE_WIN_OY,
            COL2SUMPLE_WIN_SIZ_X,
            COL2SUMPLE_WIN_SIZ_Y,
            0,
            COL2SUMPLE_WIN_CHAROFS,
        },
        {
            0,
            CHAR_WIN_OX,
            CHAR_WIN_OY,
            CHAR_WIN_SIZ_X,
            CHAR_WIN_SIZ_Y,
            0,
            CHAR_WIN_CHAROFS,
        },
        {
            0,
            SCRN_WIN_OX,
            SCRN_WIN_OY,
            SCRN_WIN_SIZ_X,
            SCRN_WIN_SIZ_Y,
            0,
            SCRN_WIN_CHAROFS,
        },
        {
            0,
            ID_WIN_OX,
            ID_WIN_OY,
            ID_WIN_SIZ_X,
            ID_WIN_SIZ_Y,
            0,
            ID_WIN_CHAROFS,
        },
        {
            0,
            KETTEISTR_WIN_OX,
            KETTEISTR_WIN_OY,
            KETTEISTR_WIN_SIZ_X,
            KETTEISTR_WIN_SIZ_Y,
            0,
            KETTEISTR_WIN_CHAROFS,
        },
        {
            0,
            PWD_WIN_OX,
            PWD_WIN_OY,
            PWD_WIN_SIZ_X,
            PWD_WIN_SIZ_Y,
            0,
            PWD_WIN_CHAROFS,
        },
        {
            0,
            INFO_WIN_OX,
            INFO_WIN_OY,
            INFO_WIN_SIZ_X,
            INFO_WIN_SIZ_Y,
            0,
            INFO_WIN_CHAROFS,
        },
        DUMMY_WIN_TEMPLATE,
    };

    static const u16 pal[] = {
        0x0000, 0x7fff, 0x0000, 0x6739, 0x001c, 0x5aff,
    };
    int i;
    u16 col[2];

    static const u16 FixStrWin[] = {
        COL1STR_WIN, COL2STR_WIN, CHARSTR_WIN, IDSTR_WIN, KETTEISTR_WIN, INFO_WIN,
    };

    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(DISPCNT_MODE_0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    SetBgTilemapBuffer(0, Alloc(0x800));
    FillBgTilemapBufferRect_Palette0(0, 0x0000, 0, 0, 32, 32);
    BgDmaFill(0, 0x11, 0, 1);

    LoadPalette(pal, 0, sizeof(pal));
    col[0] = RGB(editor->col1R, editor->col1G, editor->col1B);
    col[1] = RGB(editor->col2R, editor->col2G, editor->col2B);
    LoadPalette(col, 0 + 14, sizeof(col));

    InitWindows(sWindowTemplates);

    for (i = 0; i < WIN_MAX; i++)
    {
        PutWindowTilemap(i);
    }

    for (i = 0; i < ARRAY_COUNT(FixStrWin); i++)
    {
        PrintFixedLabel(FixStrWin[i], FALSE);
    }

    PrintFieldValue(editor, COL1R_WIN, TRUE);
    PrintFieldValue(editor, COL1G_WIN, FALSE);
    PrintFieldValue(editor, COL1B_WIN, FALSE);
    PrintFieldValue(editor, COL2R_WIN, FALSE);
    PrintFieldValue(editor, COL2G_WIN, FALSE);
    PrintFieldValue(editor, COL2B_WIN, FALSE);
    PrintFieldValue(editor, CHAR_WIN, FALSE);
    PrintFieldValue(editor, SCRN_WIN, FALSE);
    PrintFieldValue(editor, ID_WIN, FALSE);

    FillWindowPixelBuffer(COL1SUMPLE_WIN, 0xee);
    FillWindowPixelBuffer(COL2SUMPLE_WIN, 0xff);
    FillWindowPixelBuffer(PWD_WIN, 0x11);

    CopyWindowToVram(COL1SUMPLE_WIN, COPYWIN_GFX);
    CopyWindowToVram(COL2SUMPLE_WIN, COPYWIN_GFX);
    CopyWindowToVram(PWD_WIN, COPYWIN_GFX);

    ShowBg(0);
    CopyBgTilemapBufferToVram(0);

    editor->seq = SEQ_SELECTITEM;
}

static void PrintFixedLabel(int win, bool32 sel)
{
    const u8 *str;
    u8 col[3] = {1, 2, 3};

    switch (win)
    {
    case COL1STR_WIN:
        str = gDebugText_WallpaperColor1;
        break;
    case COL2STR_WIN:
        str = gDebugText_WallpaperColor2;
        break;
    case CHARSTR_WIN:
        str = gDebugText_WallpaperPatterns;
        break;
    case IDSTR_WIN:
        str = gDebugText_WallpaperTrainerId;
        break;
    case KETTEISTR_WIN:
        str = gDebugText_WallpaperConfirm;
        break;
    case INFO_WIN:
        str = gDebugText_WallpaperControls;
        break;
    default:
        return;
    }

    if (win != KETTEISTR_WIN)
    {
        sel = FALSE;
    }
    if (sel)
    {
        col[1] = 4;
        col[2] = 5;
    }

    FillWindowPixelBuffer(win, 0x11);
    AddTextPrinterParameterized3(win, FONT_NORMAL, 0, 2, col, TEXT_SKIP_DRAW, str);
    CopyWindowToVram(win, COPYWIN_GFX);
}

static void PrintFieldValue(struct DebugWallpaperEditor *editor, int win, bool32 sel)
{
    u8 buf[8];
    u8 col[3] = {1, 2, 3};
    int digits, val;

    if (sel)
    {
        col[1] = 4;
        col[2] = 5;
    }

    val = GetWinValue(editor, win);
    digits = GetWinDigits(win);

    if (win == CHAR_WIN || win == SCRN_WIN)
    {
        val++;
    }

    FillWindowPixelBuffer(win, 0x11);
    ConvertIntToDecimalStringN(buf, val, STR_CONV_MODE_LEADING_ZEROS, digits);
    AddTextPrinterParameterized3(win, FONT_NORMAL, 0, 2, col, TEXT_SKIP_DRAW, buf);
    CopyWindowToVram(win, COPYWIN_GFX);
}

static void GetIdDigits(int *val, u16 id)
{
    int k;

    for (k = 10000; k > 0; k /= 10)
    {
        *val = id / k;
        id -= ((*val) * k);
        val++;
    }
}

static void PrintTrainerIdDigits(struct DebugWallpaperEditor *editor, int win)
{
    int val[5];
    int i;
    u8 buf[2];
    u8 col[3];

    FillWindowPixelBuffer(win, 0x11);
    GetIdDigits(val, editor->id);
    buf[1] = EOS;
    for (i = 0; i < 5; i++)
    {
        buf[0] = CHAR_0 + val[i];
        if (i == editor->idDigit)
        {
            col[0] = 1;
            col[1] = 4;
            col[2] = 5;
        }
        else
        {
            col[0] = 1;
            col[1] = 2;
            col[2] = 3;
        }
        AddTextPrinterParameterized3(win, FONT_NORMAL, i * 8, 2, col, TEXT_SKIP_DRAW, buf);
    }
    CopyWindowToVram(win, COPYWIN_GFX);
}

static void EditorSelectItem(struct DebugWallpaperEditor *editor)
{
    enum
    {
        ID_SEL_MINUS = WIN_MAX + 1,
        ID_SEL_PLUS,
    };

    static const struct
    {
        u16 now;
        u16 nextUp;
        u16 nextDown;
        u16 nextLeft;
        u16 nextRight;
    } keymap[] = {
        {COL1R_WIN, KETTEISTR_WIN, COL2R_WIN, COL1B_WIN, COL1G_WIN},
        {COL1G_WIN, KETTEISTR_WIN, COL2G_WIN, COL1R_WIN, COL1B_WIN},
        {COL1B_WIN, KETTEISTR_WIN, COL2B_WIN, COL1G_WIN, COL1R_WIN},

        {COL2R_WIN, COL1R_WIN, CHAR_WIN, COL2B_WIN, COL2G_WIN},
        {COL2G_WIN, COL1G_WIN, SCRN_WIN, COL2R_WIN, COL2B_WIN},
        {COL2B_WIN, COL1B_WIN, SCRN_WIN, COL2G_WIN, COL2R_WIN},

        {CHAR_WIN, COL2R_WIN, ID_WIN, SCRN_WIN, SCRN_WIN},
        {SCRN_WIN, COL2G_WIN, ID_WIN, CHAR_WIN, CHAR_WIN},

        {ID_WIN, CHAR_WIN, KETTEISTR_WIN, ID_SEL_MINUS, ID_SEL_PLUS},
        {KETTEISTR_WIN, ID_WIN, COL1R_WIN, WIN_MAX, WIN_MAX},
    };

    int i, next;

    for (i = 0; i < ARRAY_COUNT(keymap); i++)
    {
        if (keymap[i].now == editor->selectedItem)
        {
            break;
        }
    }
    if (i == ARRAY_COUNT(keymap))
    {
        return;
    }

    do
    {
        next = WIN_MAX;

        if (gMain.newKeys & DPAD_UP)
        {
            next = keymap[i].nextUp;
            break;
        }
        if (gMain.newKeys & DPAD_DOWN)
        {
            next = keymap[i].nextDown;
            break;
        }
        if (gMain.newKeys & DPAD_LEFT)
        {
            next = keymap[i].nextLeft;
            break;
        }
        if (gMain.newKeys & DPAD_RIGHT)
        {
            next = keymap[i].nextRight;
            break;
        }

        if (gMain.newAndRepeatedKeys & A_BUTTON)
        {
            if (editor->selectedItem == KETTEISTR_WIN)
            {
                editor->seq = SEQ_OUTPUT;
                return;
            }
            ModifyFieldValue(editor, editor->selectedItem, 1);
            return;
        }
        if (gMain.newAndRepeatedKeys & B_BUTTON)
        {
            if (editor->selectedItem == KETTEISTR_WIN)
            {
                return;
            }
            ModifyFieldValue(editor, editor->selectedItem, -1);
            return;
        }

        if (gMain.newKeys & SELECT_BUTTON)
        {
            CopyDebugPassword(editor->pwd);
            return;
        }

        if (gMain.newKeys & START_BUTTON)
        {
            editor->seq = SEQ_FADEOUT;
            return;
        }

    } while (0);

    if (next == WIN_MAX)
    {
        return;
    }

    if ((next != ID_SEL_MINUS) && (next != ID_SEL_PLUS))
    {
        switch (editor->selectedItem)
        {
        case KETTEISTR_WIN:
            PrintFixedLabel(KETTEISTR_WIN, FALSE);
            break;

        default:
            PrintFieldValue(editor, editor->selectedItem, FALSE);
            break;
        }
    }

    switch (next)
    {
    case KETTEISTR_WIN:
        PrintFixedLabel(KETTEISTR_WIN, TRUE);
        break;

    case ID_WIN:
        editor->idDigit = 4;
        PrintTrainerIdDigits(editor, ID_WIN);
        break;

    case ID_SEL_MINUS:
        if (editor->idDigit)
        {
            editor->idDigit--;
            PrintTrainerIdDigits(editor, ID_WIN);
        }
        return;

    case ID_SEL_PLUS:
        if (editor->idDigit < 4)
        {
            editor->idDigit++;
            PrintTrainerIdDigits(editor, ID_WIN);
        }
        return;

    default:
        PrintFieldValue(editor, next, TRUE);
        break;
    }

    editor->selectedItem = next;
}

static void EditorOutput(struct DebugWallpaperEditor *editor)
{
    u16 col1, col2;

    col1 = RGB(editor->col1R, editor->col1G, editor->col1B);
    col2 = RGB(editor->col2R, editor->col2G, editor->col2B);

    EncodeDebugWallpaperPassword(col1, col2, editor->iconId, editor->patternId, editor->id, editor->pwd);

    FillWindowPixelBuffer(PWD_WIN, 0x11);
    AddTextPrinterParameterized(PWD_WIN, FONT_NORMAL, editor->pwd, 0, 2, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(PWD_WIN, COPYWIN_GFX);

    editor->seq = SEQ_SELECTITEM;
}

static void EditorFadeOut(struct DebugWallpaperEditor *editor)
{
    BeginNormalPaletteFade(0xffffffff, -1, 0, 16, 0);
    editor->seq = SEQ_QUIT;
}

static void EditorQuit(struct DebugWallpaperEditor *editor)
{
    if (gPaletteFade.active == 0)
    {
        u16 taskId = editor->taskId;

        FreeAllWindowBuffers();
        Free(editor);
        DestroyTask(taskId);
        SetMainCallback2(CB2_ReturnToField);
    }
}

static u16 *GetWinValuePtr(struct DebugWallpaperEditor *editor, int win)
{
    switch (win)
    {
    case COL1R_WIN:
        return &(editor->col1R);
    case COL1G_WIN:
        return &(editor->col1G);
    case COL1B_WIN:
        return &(editor->col1B);
    case COL2R_WIN:
        return &(editor->col2R);
    case COL2G_WIN:
        return &(editor->col2G);
    case COL2B_WIN:
        return &(editor->col2B);
    case CHAR_WIN:
        return &(editor->iconId);
    case SCRN_WIN:
        return &(editor->patternId);
    case ID_WIN:
        return &(editor->id);

    default:
        return NULL;
    }
}

static u16 GetWinValue(struct DebugWallpaperEditor *editor, int win)
{
    u16 *ptr = GetWinValuePtr(editor, win);
    if (ptr)
    {
        return *ptr;
    }
    return 0;
}

static u16 GetWinDigits(int win)
{
    if (win == ID_WIN)
    {
        return 5;
    }
    return 2;
}

static u16 GetMaxValue(int win)
{
    switch (win)
    {
    case CHAR_WIN:
        return 30 - 1;
    case SCRN_WIN:
        return 16 - 1;

    case COL1R_WIN:
    case COL1G_WIN:
    case COL1B_WIN:
    case COL2R_WIN:
    case COL2G_WIN:
    case COL2B_WIN:
        return 31;

    default:
        return 0;
    }
}

static void ModifyFieldValue(struct DebugWallpaperEditor *editor, int win, int val)
{
    u16 *ptr;

    if (win == ID_WIN)
    {
        ModifyTrainerIdDigit(editor, win, val);
        return;
    }

    ptr = GetWinValuePtr(editor, win);

    if (val < 0)
    {
        if ((*ptr) >= (-val))
        {
            *ptr += val;
        }
        else
        {
            *ptr = 0;
        }
    }
    else
    {
        u16 max = GetMaxValue(win);
        *ptr += val;
        if ((*ptr) > max)
        {
            *ptr = max;
        }
    }

    PrintFieldValue(editor, win, TRUE);

    if ((win >= COL1R_WIN) && (win <= COL1B_WIN))
    {
        u16 col = RGB(editor->col1R, editor->col1G, editor->col1B);
        LoadPalette(&col, 0 + 14, 2);
    }
    if ((win >= COL2R_WIN) && (win <= COL2B_WIN))
    {
        u16 col = RGB(editor->col2R, editor->col2G, editor->col2B);
        LoadPalette(&col, 0 + 15, 2);
    }
}

static void ModifyTrainerIdDigit(struct DebugWallpaperEditor *editor, int win, int val)
{
    int pl[5];
    int i, place;
    int id;

    GetIdDigits(pl, editor->id);

    if (val > 0)
    {
        if (pl[editor->idDigit] < 9)
        {
            pl[editor->idDigit]++;
        }
    }
    else
    {
        if (pl[editor->idDigit])
        {
            pl[editor->idDigit]--;
        }
    }

    id = 0;
    for (i = 0, place = 10000; place > 0; place /= 10, i++)
    {
        id += (place * pl[i]);
    }

    if (id > 0xffff)
    {
        id = 0xffff;
    }

    editor->id = id;

    PrintTrainerIdDigits(editor, win);
}

static void CopyDebugPassword(const u8 *pwd)
{
    if (*pwd != EOS)
    {
        u8 *cp;
        PlaySE(SE_SELECT);
        cp = StringCopy(gSaveBlock1Ptr->waldaPhrase.text, pwd);
        *(--cp) = EOS;
    }
}

static void EncodeDebugWallpaperPassword(u16 col1, u16 col2, u8 iconId, u8 patternId, u16 id, u8 *dst)
{
    int i;
    u8 buf[9];

    memcpy(buf + 0, &col1, 2);
    memcpy(buf + 2, &col2, 2);
    buf[4] = iconId;
    buf[5] = patternId;
    buf[6] = buf[0] ^ buf[2] ^ buf[4] ^ (id >> 8);
    buf[7] = buf[1] ^ buf[3] ^ buf[5] ^ (id & 0xff);
    buf[8] = Random() & 0xff;

    MaskWallpaperData(buf, 8, ((buf[8] & 0xf0) >> 4));
    RotateWallpaperDataRight(buf, 8, (buf[8] & 0x0f));
    RotateWallpaperDataRight(buf, 9, 21);

    for (i = 0; i < 14; i++)
        dst[i] = sWaldaLettersTable[GetWallpaperDataBits(buf, i * 5, 5)];
    dst[14] = sWaldaLettersTable[GetWallpaperDataBits(buf, 0, 3) | (GetWallpaperDataBits(buf, 14 * 5, 2) << 3)];
    dst[WALDA_PHRASE_LENGTH] = EOS;
}

static void RotateWallpaperDataRight(u8 *dat, u32 size, u32 num)
{
    u8 nextBit, bit;
    u32 i;

    while (num--)
    {
        bit = (dat[size - 1] & 1) << 7;

        for (i = 0; i < size; i++)
        {
            nextBit = (dat[i] & 1) << 7;
            dat[i] >>= 1;
            dat[i] |= bit;
            bit = nextBit;
        }
    }
}
#endif // DEBUG

static u32 GetWallpaperDataBits(const u8 *data, u32 offset, u32 numBits)
{
    u32 bits, i;

    for (bits = 0, i = 0; i < numBits; i++)
    {
        bits <<= 1;
        bits |= GetWallpaperDataBit(data, offset + i);
    }

    return bits;
}
