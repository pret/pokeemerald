#ifdef DEBUG
#include "global.h"
#include "constants/characters.h"
#include "debug_diagnostics.h"
#include "librfu.h"
#include "main.h"
#include "string_util.h"

static void ConvertDiagnosticText(u8 *dst, const u8 *src);

void DebugLightAssert(const char *file, u32 line, const char *expression)
{
    static const u8 sText_Assert[] = _("ASSERT");
    static const u8 sText_Line[] = _("line:");
    static const u8 sText_Expression[] = _("exp:");
    int state = 0;
    u8 *cp;

    while (1)
    {
        switch (state)
        {
        case 0:
            DebugWarningInit();
            DebugWarningPrint(4, 4, sText_Assert);
            ConvertDiagnosticText(gStringVar4, (const u8 *)file);
            DebugWarningPrint(4, 30, gStringVar4);
            cp = StringCopy(gStringVar4, sText_Line);
            ConvertIntToDecimalStringN(cp, line, STR_CONV_MODE_LEFT_ALIGN, 5);
            DebugWarningPrint(4, 50, gStringVar4);
            cp = StringCopy(gStringVar4, sText_Expression);
            ConvertDiagnosticText(gStringVar4, (const u8 *)expression);
            DebugWarningPrint(4, 70, gStringVar4);
            DebugWarningDisplay();
            state++;
            break;
        default:
            if (((*(vu16 *)REG_ADDR_KEYINPUT) & 0x000f) == 0x0000)
            {
                rfu_REQ_stopMode();
                rfu_waitREQComplete();
                DoSoftReset();
            }
            break;
        }
        VBlankIntrWait();
    }
}

static void ConvertDiagnosticText(u8 *dst, const u8 *src)
{
    static const u8 sCharReplacements[][4] = {
        {'.', 0xB8, EOS, EOS},
        {'_', CHAR_EXTRA_SYMBOL, 0x09, EOS},
        {'+', CHAR_EXTRA_SYMBOL, 0xDC, EOS},
        {'-', CHAR_EXTRA_SYMBOL, 0xDD, EOS},
        {'=', CHAR_EXTRA_SYMBOL, 0xDE, EOS},
        {'*', 0xB9, EOS, EOS},
        {'/', 0xBA, EOS, EOS},
        {'!', 0xAB, EOS, EOS},
        {'?', 0xAC, EOS, EOS},
        {' ', 0x00, EOS, EOS},
        {'(', CHAR_EXTRA_SYMBOL, 0xD4, EOS},
        {')', CHAR_EXTRA_SYMBOL, 0xD5, EOS},
        {'<', 0x08, EOS, EOS},
        {'>', CHAR_EXTRA_SYMBOL, 0xD7, EOS},
        {':', 0xF0, EOS, EOS},
        {';', CHAR_EXTRA_SYMBOL, 0xDB, EOS},
        {'[', 0xB1, EOS, EOS},
        {']', 0xB2, EOS, EOS},
        {'&', CHAR_EXTRA_SYMBOL, 0xDA, EOS},
        {'|', CHAR_EXTRA_SYMBOL, 0xD1, EOS},
        {'^', CHAR_EXTRA_SYMBOL, 0xCF, EOS},
        {'~', CHAR_EXTRA_SYMBOL, 0xD3, EOS},
        {'\0', EOS, EOS, EOS},
    };
    int i;

    while (*src != '\0')
    {
        do
        {
            if ((*src) >= 'a' && (*src) <= 'z')
            {
                *dst++ = CHAR_a + ((*src) - 'a');
                break;
            }
            if ((*src) >= 'A' && (*src) <= 'Z')
            {
                *dst++ = CHAR_A + ((*src) - 'A');
                break;
            }
            if ((*src) >= '0' && (*src) <= '9')
            {
                *dst++ = CHAR_0 + ((*src) - '0');
                break;
            }
            for (i = 0; sCharReplacements[i][0] != '\0'; i++)
            {
                if (sCharReplacements[i][0] == *src)
                {
                    dst = StringCopy(dst, &(sCharReplacements[i][1]));
                    break;
                }
            }
            if (sCharReplacements[i][0] == '\0')
            {
                *dst++ = CHAR_ELLIPSIS;
            }
        } while (0);
        src++;
    }
    *dst = EOS;
}
#endif
