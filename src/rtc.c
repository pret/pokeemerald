#include "global.h"
#include "rtc.h"
#include "string_util.h"
#include "text.h"

// iwram bss
static u16 sErrorStatus;
static struct SiiRtcInfo sRtc;
static u8 sProbeResult;
static u16 sSavedIme;

// iwram common
COMMON_DATA struct Time gLocalTime = {0};

// const rom

static const struct SiiRtcInfo sRtcDummy = {0, MONTH_JAN, 1}; // 2000 Jan 1

static const s32 sNumDaysInMonths[MONTH_COUNT] =
{
    [MONTH_JAN - 1] = 31,
    [MONTH_FEB - 1] = 28,
    [MONTH_MAR - 1] = 31,
    [MONTH_APR - 1] = 30,
    [MONTH_MAY - 1] = 31,
    [MONTH_JUN - 1] = 30,
    [MONTH_JUL - 1] = 31,
    [MONTH_AUG - 1] = 31,
    [MONTH_SEP - 1] = 30,
    [MONTH_OCT - 1] = 31,
    [MONTH_NOV - 1] = 30,
    [MONTH_DEC - 1] = 31,
};

void RtcDisableInterrupts(void)
{
    sSavedIme = REG_IME;
    REG_IME = 0;
}

void RtcRestoreInterrupts(void)
{
    REG_IME = sSavedIme;
}

s32 ConvertBcdToBinary(u8 bcd)
{
    if (bcd >= 0xA0 || (bcd & 0xF) >= 10)
        return 0xFF;
    return ((bcd >> 4) & 0xF) * 10 + (bcd & 0xF);
}

bool8 IsLeapYear(u32 year)
{
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
        return TRUE;

    return FALSE;
}

u16 ConvertDateToDayCount(u8 year, u8 month, u8 day)
{
    s32 i;
    u16 dayCount = 0;

    for (i = year - 1; i >= 0; i--)
    {
        dayCount += 365;

        if (IsLeapYear(i) == TRUE)
            dayCount++;
    }

    for (i = 0; i < month - 1; i++)
        dayCount += sNumDaysInMonths[i];

    if (month > MONTH_FEB && IsLeapYear(year) == TRUE)
        dayCount++;

    dayCount += day;

    return dayCount;
}

u16 RtcGetDayCount(struct SiiRtcInfo *rtc)
{
    u8 year = ConvertBcdToBinary(rtc->year);
    u8 month = ConvertBcdToBinary(rtc->month);
    u8 day = ConvertBcdToBinary(rtc->day);
    return ConvertDateToDayCount(year, month, day);
}

void RtcInit(void)
{
    sErrorStatus = 0;

    RtcDisableInterrupts();
    SiiRtcUnprotect();
    sProbeResult = SiiRtcProbe();
    RtcRestoreInterrupts();

    if ((sProbeResult & 0xF) != 1)
    {
        sErrorStatus = RTC_INIT_ERROR;
        return;
    }

    if (sProbeResult & 0xF0)
        sErrorStatus = RTC_INIT_WARNING;
    else
        sErrorStatus = 0;

    RtcGetRawInfo(&sRtc);
    sErrorStatus = RtcCheckInfo(&sRtc);
}

u16 RtcGetErrorStatus(void)
{
    return sErrorStatus;
}

void RtcGetInfo(struct SiiRtcInfo *rtc)
{
    if (sErrorStatus & RTC_ERR_FLAG_MASK)
        *rtc = sRtcDummy;
    else
        RtcGetRawInfo(rtc);
}

void RtcGetDateTime(struct SiiRtcInfo *rtc)
{
    RtcDisableInterrupts();
    SiiRtcGetDateTime(rtc);
    RtcRestoreInterrupts();
}

void RtcGetStatus(struct SiiRtcInfo *rtc)
{
    RtcDisableInterrupts();
    SiiRtcGetStatus(rtc);
    RtcRestoreInterrupts();
}

void RtcGetRawInfo(struct SiiRtcInfo *rtc)
{
    RtcGetStatus(rtc);
    RtcGetDateTime(rtc);
}

u16 RtcCheckInfo(struct SiiRtcInfo *rtc)
{
    u16 errorFlags = 0;
    s32 year;
    s32 month;
    s32 value;

    if (rtc->status & SIIRTCINFO_POWER)
        errorFlags |= RTC_ERR_POWER_FAILURE;

    if (!(rtc->status & SIIRTCINFO_24HOUR))
        errorFlags |= RTC_ERR_12HOUR_CLOCK;

    year = ConvertBcdToBinary(rtc->year);

    if (year == 0xFF)
        errorFlags |= RTC_ERR_INVALID_YEAR;

    month = ConvertBcdToBinary(rtc->month);

    if (month == 0xFF || month == 0 || month > MONTH_COUNT)
        errorFlags |= RTC_ERR_INVALID_MONTH;

    value = ConvertBcdToBinary(rtc->day);

    if (value == 0xFF)
        errorFlags |= RTC_ERR_INVALID_DAY;

    if (month == MONTH_FEB)
    {
        if (value > IsLeapYear(year) + sNumDaysInMonths[month - 1])
            errorFlags |= RTC_ERR_INVALID_DAY;
    }
    else
    {
        if (value > sNumDaysInMonths[month - 1])
            errorFlags |= RTC_ERR_INVALID_DAY;
    }

    value = ConvertBcdToBinary(rtc->hour);

    if (value > HOURS_PER_DAY)
        errorFlags |= RTC_ERR_INVALID_HOUR;

    value = ConvertBcdToBinary(rtc->minute);

    if (value > MINUTES_PER_HOUR)
        errorFlags |= RTC_ERR_INVALID_MINUTE;

    value = ConvertBcdToBinary(rtc->second);

    if (value > SECONDS_PER_MINUTE)
        errorFlags |= RTC_ERR_INVALID_SECOND;

    return errorFlags;
}

void RtcReset(void)
{
    RtcDisableInterrupts();
    SiiRtcReset();
    RtcRestoreInterrupts();
}

void FormatDecimalTime(u8 *dest, s32 hour, s32 minute, s32 second)
{
    dest = ConvertIntToDecimalStringN(dest, hour, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest++ = CHAR_COLON;
    dest = ConvertIntToDecimalStringN(dest, minute, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest++ = CHAR_COLON;
    dest = ConvertIntToDecimalStringN(dest, second, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest = EOS;
}

static void UNUSED FormatHexTime(u8 *dest, s32 hour, s32 minute, s32 second)
{
    dest = ConvertIntToHexStringN(dest, hour, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest++ = CHAR_COLON;
    dest = ConvertIntToHexStringN(dest, minute, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest++ = CHAR_COLON;
    dest = ConvertIntToHexStringN(dest, second, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest = EOS;
}

void FormatHexRtcTime(u8 *dest)
{
    FormatHexTime(dest, sRtc.hour, sRtc.minute, sRtc.second);
}

static void UNUSED FormatDecimalDate(u8 *dest, s32 year, s32 month, s32 day)
{
    dest = ConvertIntToDecimalStringN(dest, year, STR_CONV_MODE_LEADING_ZEROS, 4);
    *dest++ = CHAR_HYPHEN;
    dest = ConvertIntToDecimalStringN(dest, month, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest++ = CHAR_HYPHEN;
    dest = ConvertIntToDecimalStringN(dest, day, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest = EOS;
}

static void UNUSED FormatHexDate(u8 *dest, s32 year, s32 month, s32 day)
{
    dest = ConvertIntToHexStringN(dest, year, STR_CONV_MODE_LEADING_ZEROS, 4);
    *dest++ = CHAR_HYPHEN;
    dest = ConvertIntToHexStringN(dest, month, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest++ = CHAR_HYPHEN;
    dest = ConvertIntToHexStringN(dest, day, STR_CONV_MODE_LEADING_ZEROS, 2);
    *dest = EOS;
}

#ifdef DEBUG
void FormatHexRtcDate(u8 *dest)
{
    FormatHexDate(dest, sRtc.year, sRtc.month, sRtc.day);
}

void FormatDebugRtcDays(u8 *dest)
{
    u16 days = RtcGetDayCount(&sRtc);
    ConvertIntToDecimalStringN(dest, days, STR_CONV_MODE_RIGHT_ALIGN, 4);
}

void FormatHexRtcStatus(u8 *dest)
{
    ConvertIntToHexStringN(dest, sRtc.status, STR_CONV_MODE_LEADING_ZEROS, 2);
}
#endif

void RtcCalcTimeDifference(struct SiiRtcInfo *rtc, struct Time *result, struct Time *t)
{
    u16 days = RtcGetDayCount(rtc);
    result->seconds = ConvertBcdToBinary(rtc->second) - t->seconds;
    result->minutes = ConvertBcdToBinary(rtc->minute) - t->minutes;
    result->hours = ConvertBcdToBinary(rtc->hour) - t->hours;
    result->days = days - t->days;

    if (result->seconds < 0)
    {
        result->seconds += SECONDS_PER_MINUTE;
        --result->minutes;
    }

    if (result->minutes < 0)
    {
        result->minutes += MINUTES_PER_HOUR;
        --result->hours;
    }

    if (result->hours < 0)
    {
        result->hours += HOURS_PER_DAY;
        --result->days;
    }
}

void RtcCalcLocalTime(void)
{
    RtcGetInfo(&sRtc);
    RtcCalcTimeDifference(&sRtc, &gLocalTime, &gSaveBlock2Ptr->localTimeOffset);
}

void RtcInitLocalTimeOffset(s32 hour, s32 minute)
{
    RtcCalcLocalTimeOffset(0, hour, minute, 0);
}

void RtcCalcLocalTimeOffset(s32 days, s32 hours, s32 minutes, s32 seconds)
{
    gLocalTime.days = days;
    gLocalTime.hours = hours;
    gLocalTime.minutes = minutes;
    gLocalTime.seconds = seconds;
    RtcGetInfo(&sRtc);
    RtcCalcTimeDifference(&sRtc, &gSaveBlock2Ptr->localTimeOffset, &gLocalTime);
}

void CalcTimeDifference(struct Time *result, struct Time *t1, struct Time *t2)
{
    result->seconds = t2->seconds - t1->seconds;
    result->minutes = t2->minutes - t1->minutes;
    result->hours = t2->hours - t1->hours;
    result->days = t2->days - t1->days;

    if (result->seconds < 0)
    {
        result->seconds += SECONDS_PER_MINUTE;
        --result->minutes;
    }

    if (result->minutes < 0)
    {
        result->minutes += MINUTES_PER_HOUR;
        --result->hours;
    }

    if (result->hours < 0)
    {
        result->hours += HOURS_PER_DAY;
        --result->days;
    }
}

u32 RtcGetMinuteCount(void)
{
    RtcGetInfo(&sRtc);
    return (HOURS_PER_DAY * MINUTES_PER_HOUR) * RtcGetDayCount(&sRtc) + MINUTES_PER_HOUR * sRtc.hour + sRtc.minute;
}

u32 RtcGetLocalDayCount(void)
{
    return RtcGetDayCount(&sRtc);
}

#ifdef DEBUG
void RtcDebugReadInfo(void)
{
    RtcGetRawInfo(&sRtc);
}

static void RtcSetDateTime(struct SiiRtcInfo *rtc)
{
    RtcDisableInterrupts();
    SiiRtcSetDateTime(rtc);
    RtcRestoreInterrupts();
}

static s32 ConvertBinaryToBcd(u8 value)
{
    s32 bcd = 0;
    if (value >= 100)
        return 0xFF;
    bcd = Div(value, 10) << 4;
    bcd |= Mod(value, 10);
    return bcd;
}

static void IncrementBcd(u8 *value)
{
    *value = ConvertBinaryToBcd(ConvertBcdToBinary(*value) + 1);
}

static void DecrementBcd(u8 *value)
{
    s32 binary;
    binary = ConvertBcdToBinary(*value) - 1;
    if (binary < 0)
        binary = 0;
    *value = ConvertBinaryToBcd(binary);
}

static void IncRtcYear(struct SiiRtcInfo *rtc)
{
    IncrementBcd(&rtc->year);
}

static void IncRtcMonth(struct SiiRtcInfo *rtc)
{
    IncrementBcd(&rtc->month);
    if (ConvertBcdToBinary(rtc->month) <= MONTH_COUNT)
        return;
    IncrementBcd(&rtc->year);
    rtc->month = MONTH_JAN;
}

static void IncRtcDay(struct SiiRtcInfo *rtc)
{
    IncrementBcd(&rtc->day);
    if (ConvertBcdToBinary(rtc->day) <= sNumDaysInMonths[ConvertBcdToBinary(rtc->month) - 1])
        return;
    if (IsLeapYear(ConvertBcdToBinary(rtc->year))
     && ConvertBcdToBinary(rtc->month) == MONTH_FEB && ConvertBcdToBinary(rtc->day) == 29)
        return;
    rtc->day = 1;
    IncRtcMonth(rtc);
}

static void IncRtcHour(struct SiiRtcInfo *rtc)
{
    IncrementBcd(&rtc->hour);
    if (ConvertBcdToBinary(rtc->hour) < HOURS_PER_DAY)
        return;
    rtc->hour = 0;
    IncRtcDay(rtc);
}

static void IncRtcMinute(struct SiiRtcInfo *rtc)
{
    IncrementBcd(&rtc->minute);
    if (ConvertBcdToBinary(rtc->minute) < MINUTES_PER_HOUR)
        return;
    rtc->minute = 0;
    IncRtcHour(rtc);
}

static void IncRtcSecond(struct SiiRtcInfo *rtc)
{
    IncrementBcd(&rtc->second);
    if (ConvertBcdToBinary(rtc->second) < SECONDS_PER_MINUTE)
        return;
    rtc->second = 0;
    IncRtcMinute(rtc);
}

static void DecRtcSecond(struct SiiRtcInfo *rtc)
{
    DecrementBcd(&rtc->second);
}

static void DecRtcMinute(struct SiiRtcInfo *rtc)
{
    DecrementBcd(&rtc->minute);
}

static void DecRtcHour(struct SiiRtcInfo *rtc)
{
    DecrementBcd(&rtc->hour);
}

static void DecRtcDay(struct SiiRtcInfo *rtc)
{
    DecrementBcd(&rtc->day);
    if (ConvertBcdToBinary(rtc->day) == 0)
        rtc->day = 1;
}

static void DecRtcMonth(struct SiiRtcInfo *rtc)
{
    DecrementBcd(&rtc->month);
    if (ConvertBcdToBinary(rtc->month) == 0)
        rtc->month = MONTH_JAN;
}

static void DecRtcYear(struct SiiRtcInfo *rtc)
{
    DecrementBcd(&rtc->year);
}

static s32 ReadRtcYear(struct SiiRtcInfo *rtc)
{
    return ConvertBcdToBinary(rtc->year);
}

static s32 ReadRtcMonth(struct SiiRtcInfo *rtc)
{
    return ConvertBcdToBinary(rtc->month);
}

static s32 ReadRtcDay(struct SiiRtcInfo *rtc)
{
    return ConvertBcdToBinary(rtc->day);
}

static s32 ReadRtcHour(struct SiiRtcInfo *rtc)
{
    return ConvertBcdToBinary(rtc->hour);
}

static s32 ReadRtcMinute(struct SiiRtcInfo *rtc)
{
    return ConvertBcdToBinary(rtc->minute);
}

static s32 ReadRtcSecond(struct SiiRtcInfo *rtc)
{
    return ConvertBcdToBinary(rtc->second);
}

struct DebugRtcAccess
{
    s32 (*read)(struct SiiRtcInfo *);
    void (*inc)(struct SiiRtcInfo *);
    void (*dec)(struct SiiRtcInfo *);
};

static const struct DebugRtcAccess sDebugRtcAccess[] =
{
    [DEBUG_RTC_YEAR]   = {ReadRtcYear,   IncRtcYear,   DecRtcYear},
    [DEBUG_RTC_MONTH]  = {ReadRtcMonth,  IncRtcMonth,  DecRtcMonth},
    [DEBUG_RTC_DAY]    = {ReadRtcDay,    IncRtcDay,    DecRtcDay},
    [DEBUG_RTC_HOUR]   = {ReadRtcHour,   IncRtcHour,   DecRtcHour},
    [DEBUG_RTC_MINUTE] = {ReadRtcMinute, IncRtcMinute, DecRtcMinute},
    [DEBUG_RTC_SECOND] = {ReadRtcSecond, IncRtcSecond, DecRtcSecond},
};

s32 DebugRtcControl(enum DebugRtcCommand command, enum DebugRtcField field)
{
    if (field >= ARRAY_COUNT(sDebugRtcAccess))
        return 0;

    RtcGetRawInfo(&sRtc);

    switch (command)
    {
    case DEBUG_RTC_READ:
        return sDebugRtcAccess[field].read(&sRtc);
    case DEBUG_RTC_INC:
        sDebugRtcAccess[field].inc(&sRtc);
        RtcSetDateTime(&sRtc);
        break;
    case DEBUG_RTC_DEC:
        sDebugRtcAccess[field].dec(&sRtc);
        RtcSetDateTime(&sRtc);
        break;
    }
    return 0;
}
#endif
