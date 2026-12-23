#include "global.h"
#ifdef DEBUG
#include "debug_menu_internal.h"
#include "new_game.h"
#include "load_save.h"
#include "constants/region_map_sections.h"
#include "constants/species.h"
#include "constants/items.h"
#endif
#include "berry.h"
#include "battle_tower.h"
#include "easy_chat.h"
#include "event_data.h"
#include "mail.h"
#include "mystery_event_script.h"
#include "pokedex.h"
#include "pokemon.h"
#include "give_gift_ribbon_to_party.h"
#include "script.h"
#include "strings.h"
#include "string_util.h"
#include "text.h"
#include "util.h"
#include "mystery_event_msg.h"
#include "pokemon_storage_system.h"

extern ScrCmdFunc gMysteryEventScriptCmdTable[];
extern ScrCmdFunc gMysteryEventScriptCmdTableEnd[];

// 0x1 in FireRed, 0x2 in LeafGreen, 0x80 in Ruby, 0x100 in Sapphire
#define VERSION_MASK (1 << 9)

#define mScriptBase data[0]
#define mOffset data[1]
#define mStatus data[2]
#define mValid data[3]

EWRAM_DATA static struct ScriptContext sMysteryEventScriptContext = {0};

static bool32 CheckCompatibility(u16 unk0, u32 unk1, u16 unk2, u32 version)
{
    // 0x1 in English FRLG, 0x2 in English RS, 0x4 in German RS
    if (!(unk0 & 0x1))
        return FALSE;

    // Same as above
    if (!(unk1 & 0x1))
        return FALSE;

    // 0x1 in FRLG, 0x4 in RS
    if (!(unk2 & 0x4))
        return FALSE;

    if (!(version & VERSION_MASK))
        return FALSE;

    return TRUE;
}

static void SetIncompatible(void)
{
    StringExpandPlaceholders(gStringVar4, gText_MysteryEventCantBeUsed);
    SetMysteryEventScriptStatus(MEVENT_STATUS_FAILURE);
}

static void InitMysteryEventScript(struct ScriptContext *ctx, u8 *script)
{
    InitScriptContext(ctx, gMysteryEventScriptCmdTable, gMysteryEventScriptCmdTableEnd);
    SetupBytecodeScript(ctx, script);
    ctx->mScriptBase = (u32)script;
    ctx->mOffset = 0;
    ctx->mStatus = MEVENT_STATUS_LOAD_OK;
    ctx->mValid = FALSE;
}

static bool32 RunMysteryEventScriptCommand(struct ScriptContext *ctx)
{
    if (RunScriptCommand(ctx) && ctx->mValid)
        return TRUE;
    else
        return FALSE;
}

void InitMysteryEventScriptContext(u8 *script)
{
    InitMysteryEventScript(&sMysteryEventScriptContext, script);
}

bool32 RunMysteryEventScriptContextCommand(u32 *status)
{
    bool32 ret = RunMysteryEventScriptCommand(&sMysteryEventScriptContext);
    *status = sMysteryEventScriptContext.mStatus;

    return ret;
}

u32 RunMysteryEventScript(u8 *script)
{
    struct ScriptContext *ctx = &sMysteryEventScriptContext;
    InitMysteryEventScript(ctx, script);
    while (RunMysteryEventScriptCommand(ctx));

    return ctx->mStatus;
}

void SetMysteryEventScriptStatus(u32 status)
{
    sMysteryEventScriptContext.mStatus = status;
}

#ifdef DEBUG
static u32 ReadEventWord(const u8 *data)
{
    return data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
}

static void WriteEventWord(u8 *data, u32 value)
{
    data[0] = value & 0xff;
    data[1] = (value >> 8) & 0xff;
    data[2] = (value >> 16) & 0xff;
    data[3] = (value >> 24) & 0xff;
}
#endif

static int CalcRecordMixingGiftChecksum(void)
{
    unsigned int i;
    int sum = 0;
    u8 *data = (u8 *)(&gSaveBlock1Ptr->recordMixingGift.data);

    for (i = 0; i < sizeof(gSaveBlock1Ptr->recordMixingGift.data); i++)
        sum += data[i];

    return sum;
}

static bool32 IsRecordMixingGiftValid(void)
{
    struct RecordMixingGiftData *data = &gSaveBlock1Ptr->recordMixingGift.data;
    int checksum = CalcRecordMixingGiftChecksum();

    if (data->unk0 == 0
        || data->quantity == 0
        || data->itemId == 0
        || checksum == 0
        || checksum != gSaveBlock1Ptr->recordMixingGift.checksum)
        return FALSE;
    else
        return TRUE;
}

static void ClearRecordMixingGift(void)
{
    CpuFill16(0, &gSaveBlock1Ptr->recordMixingGift, sizeof(gSaveBlock1Ptr->recordMixingGift));
}

static void SetRecordMixingGift(u8 unk, u8 quantity, u16 itemId)
{
    if (!unk || !quantity || !itemId)
    {
        ClearRecordMixingGift();
    }
    else
    {
        gSaveBlock1Ptr->recordMixingGift.data.unk0 = unk;
        gSaveBlock1Ptr->recordMixingGift.data.quantity = quantity;
        gSaveBlock1Ptr->recordMixingGift.data.itemId = itemId;
        gSaveBlock1Ptr->recordMixingGift.checksum = CalcRecordMixingGiftChecksum();
    }
}

u16 GetRecordMixingGift(void)
{
    struct RecordMixingGiftData *data = &gSaveBlock1Ptr->recordMixingGift.data;

    if (!IsRecordMixingGiftValid())
    {
        ClearRecordMixingGift();
        return 0;
    }
    else
    {
        u16 itemId = data->itemId;
        data->quantity--;
        if (data->quantity == 0)
            ClearRecordMixingGift();
        else
            gSaveBlock1Ptr->recordMixingGift.checksum = CalcRecordMixingGiftChecksum();

        return itemId;
    }
}

bool8 MEScrCmd_end(struct ScriptContext *ctx)
{
    StopScript(ctx);
    return TRUE;
}

bool8 MEScrCmd_checkcompat(struct ScriptContext *ctx)
{
    u16 unk0;
    u32 unk1;
    u16 unk2;
    u32 version;

    ctx->mOffset = ScriptReadWord(ctx);
    unk0 = ScriptReadHalfword(ctx);
    unk1 = ScriptReadWord(ctx);
    unk2 = ScriptReadHalfword(ctx);
    version = ScriptReadWord(ctx);

    if (CheckCompatibility(unk0, unk1, unk2, version) == TRUE)
        ctx->mValid = TRUE;
    else
        SetIncompatible();

    return TRUE;
}

bool8 MEScrCmd_nop(struct ScriptContext *ctx)
{
    return FALSE;
}

bool8 MEScrCmd_setstatus(struct ScriptContext *ctx)
{
    u8 status = ScriptReadByte(ctx);
    ctx->mStatus = status;
    return FALSE;
}

bool8 MEScrCmd_setmsg(struct ScriptContext *ctx)
{
    u8 status = ScriptReadByte(ctx);
    u8 *str = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    if (status == MEVENT_STATUS_FF || status == ctx->mStatus)
        StringExpandPlaceholders(gStringVar4, str);
    return FALSE;
}

bool8 MEScrCmd_runscript(struct ScriptContext *ctx)
{
    u8 *script = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    RunScriptImmediately(script);
    return FALSE;
}

bool8 MEScrCmd_setenigmaberry(struct ScriptContext *ctx)
{
    u8 *str;
    const u8 *message;
    bool32 haveBerry = IsEnigmaBerryValid();
    u8 *berry = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    StringCopyN(gStringVar1, gSaveBlock1Ptr->enigmaBerry.berry.name, BERRY_NAME_LENGTH + 1);
    SetEnigmaBerry(berry);
    StringCopyN(gStringVar2, gSaveBlock1Ptr->enigmaBerry.berry.name, BERRY_NAME_LENGTH + 1);

    if (!haveBerry)
    {
        str = gStringVar4;
        message = gText_MysteryEventBerry;
    }
    else if (StringCompare(gStringVar1, gStringVar2))
    {
        str = gStringVar4;
        message = gText_MysteryEventBerryTransform;
    }
    else
    {
        str = gStringVar4;
        message = gText_MysteryEventBerryObtained;
    }

    StringExpandPlaceholders(str, message);

    ctx->mStatus = MEVENT_STATUS_SUCCESS;

    if (IsEnigmaBerryValid() == TRUE)
        VarSet(VAR_ENIGMA_BERRY_AVAILABLE, 1);
    else
        ctx->mStatus = MEVENT_STATUS_LOAD_ERROR;

    return FALSE;
}

bool8 MEScrCmd_giveribbon(struct ScriptContext *ctx)
{
    u8 index = ScriptReadByte(ctx);
    u8 ribbonId = ScriptReadByte(ctx);
    GiveGiftRibbonToParty(index, ribbonId);
    StringExpandPlaceholders(gStringVar4, gText_MysteryEventSpecialRibbon);
    ctx->mStatus = MEVENT_STATUS_SUCCESS;
    return FALSE;
}

bool8 MEScrCmd_initramscript(struct ScriptContext *ctx)
{
    u8 mapGroup = ScriptReadByte(ctx);
    u8 mapNum = ScriptReadByte(ctx);
    u8 objectId = ScriptReadByte(ctx);
    u8 *script = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    u8 *scriptEnd = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    InitRamScript(script, scriptEnd - script, mapGroup, mapNum, objectId);
    return FALSE;
}

bool8 MEScrCmd_givenationaldex(struct ScriptContext *ctx)
{
    EnableNationalPokedex();
    StringExpandPlaceholders(gStringVar4, gText_MysteryEventNationalDex);
    ctx->mStatus = MEVENT_STATUS_SUCCESS;
    return FALSE;
}

bool8 MEScrCmd_addrareword(struct ScriptContext *ctx)
{
    UnlockTrendySaying(ScriptReadByte(ctx));
    StringExpandPlaceholders(gStringVar4, gText_MysteryEventRareWord);
    ctx->mStatus = MEVENT_STATUS_SUCCESS;
    return FALSE;
}

bool8 MEScrCmd_setrecordmixinggift(struct ScriptContext *ctx)
{
    u8 unk = ScriptReadByte(ctx);
    u8 quantity = ScriptReadByte(ctx);
    u16 itemId = ScriptReadHalfword(ctx);
    SetRecordMixingGift(unk, quantity, itemId);
    return FALSE;
}

bool8 MEScrCmd_givepokemon(struct ScriptContext *ctx)
{
    struct Mail mail;
    struct Pokemon pokemon;
    u16 species;
    u16 heldItem;
    u32 data = ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase;
    void *pokemonPtr = (void *)data;
    void *mailPtr = (void *)(data + sizeof(struct Pokemon));

    pokemon = *(struct Pokemon *)pokemonPtr;
    species = GetMonData(&pokemon, MON_DATA_SPECIES_OR_EGG);

    if (species == SPECIES_EGG)
        StringCopyN(gStringVar1, gText_EggNickname, POKEMON_NAME_LENGTH + 1);
    else
        StringCopyN(gStringVar1, gText_Pokemon, POKEMON_NAME_LENGTH + 1);

    if (gPlayerPartyCount == PARTY_SIZE)
    {
        StringExpandPlaceholders(gStringVar4, gText_MysteryEventFullParty);
        ctx->mStatus = MEVENT_STATUS_FAILURE;
    }
    else
    {
        memcpy(&gPlayerParty[PARTY_SIZE - 1], pokemonPtr, sizeof(struct Pokemon));
        memcpy(&mail, mailPtr, sizeof(struct Mail));

        if (species != SPECIES_EGG)
        {
            u16 pokedexNum = SpeciesToNationalPokedexNum(species);
            GetSetPokedexFlag(pokedexNum, FLAG_SET_SEEN);
            GetSetPokedexFlag(pokedexNum, FLAG_SET_CAUGHT);
        }

        heldItem = GetMonData(&gPlayerParty[PARTY_SIZE - 1], MON_DATA_HELD_ITEM);
        if (ItemIsMail(heldItem))
            GiveMailToMon(&gPlayerParty[PARTY_SIZE - 1], &mail);
        CompactPartySlots();
        CalculatePlayerPartyCount();
        StringExpandPlaceholders(gStringVar4, gText_MysteryEventSentOver);
        ctx->mStatus = MEVENT_STATUS_SUCCESS;
    }

    return FALSE;
}

bool8 MEScrCmd_addtrainer(struct ScriptContext *ctx)
{
    u32 data = ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase;
    memcpy(&gSaveBlock2Ptr->frontier.ereaderTrainer, (void *)data, sizeof(gSaveBlock2Ptr->frontier.ereaderTrainer));
    ValidateEReaderTrainer();
    StringExpandPlaceholders(gStringVar4, gText_MysteryEventNewTrainer);
    ctx->mStatus = MEVENT_STATUS_SUCCESS;
    return FALSE;
}

bool8 MEScrCmd_enableresetrtc(struct ScriptContext *ctx)
{
    EnableResetRTC();
    StringExpandPlaceholders(gStringVar4, gText_InGameClockUsable);
    ctx->mStatus = MEVENT_STATUS_SUCCESS;
    return FALSE;
}

bool8 MEScrCmd_checksum(struct ScriptContext *ctx)
{
    int checksum = ScriptReadWord(ctx);
    u8 *data = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    u8 *dataEnd = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    if (checksum != CalcByteArraySum(data, dataEnd - data))
    {
        ctx->mValid = FALSE;
        ctx->mStatus = MEVENT_STATUS_LOAD_ERROR;
    }
    return TRUE;
}

bool8 MEScrCmd_crc(struct ScriptContext *ctx)
{
    int crc = ScriptReadWord(ctx);
    u8 *data = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    u8 *dataEnd = (u8 *)(ScriptReadWord(ctx) - ctx->mOffset + ctx->mScriptBase);
    if (crc != CalcCRC16(data, dataEnd - data))
    {
        ctx->mValid = FALSE;
        ctx->mStatus = MEVENT_STATUS_LOAD_ERROR;
    }
    return TRUE;
}

#ifdef DEBUG
extern const u8 gDebugEventEonTicket[];
extern const u8 gDebugEventEonTicketEnd[];
extern const u8 gDebugEventGiftMonScript[];
extern const u8 gDebugEventGiftMonScriptEnd[];
extern const u8 gDebugEventRibbon[];
extern const u8 gDebugEventRibbonEnd[];
extern const u8 gDebugEventBerryData[];
extern const u8 gDebugEventBerry[];
extern const u8 gDebugEventBerryEnd[];
extern const u8 gDebugEventNationalDex[];
extern const u8 gDebugEventNationalDexEnd[];
extern const u8 gDebugEventRareWord[];
extern const u8 gDebugEventRareWordEnd[];
extern const u8 gDebugEventGiftMon[];
extern const u8 gDebugEventGiftMonEnd[];
extern const u8 gDebugEventMonData[];
extern const u8 gDebugEventMailData[];
extern const u8 gDebugEventResetRtc[];
extern const u8 gDebugEventResetRtcEnd[];
extern const u8 gDebugEventGymBerry[];
extern const u8 gDebugEventGymBerryEnd[];
extern const u8 gDebugEventDecoration[];
extern const u8 gDebugEventDecorationEnd[];
extern const u8 gDebugEventTrainer[];
extern const u8 gDebugEventTrainerData[];
extern const u8 gDebugEventTrainerEnd[];
extern const u8 gDebugEventItem[];
extern const u8 gDebugEventItemEnd[];
extern const u8 gDebugEventItemCommand[];
static int SetEventChecksum(u8 *data, const u8 *rom)
{
    u32 start, end;
    u32 sum;
    if (data[0] != 0x01)
        return FALSE;
    if (data[17] != 0x0f)
        return FALSE;
    if (ReadEventWord(&data[18]) != 0)
        return FALSE;
    start = ReadEventWord(&data[22]) - (u32)rom + (u32)data;
    end = ReadEventWord(&data[26]) - (u32)rom + (u32)data;
    sum = CalcByteArraySum((const u8 *)start, end - start);
    WriteEventWord(&data[18], sum);
    return TRUE;
}

static int SetEventCRC(u8 *data, const u8 *rom)
{
    u32 start, end;
    u32 crc;
    if (data[0] != 0x01)
        return FALSE;
    if (data[17] != 0x10)
        return FALSE;
    if (ReadEventWord(&data[18]) != 0)
        return FALSE;
    start = ReadEventWord(&data[22]) - (u32)rom + (u32)data;
    end = ReadEventWord(&data[26]) - (u32)rom + (u32)data;
    crc = CalcCRC16((const u8 *)start, end - start);
    WriteEventWord(&data[18], crc);
    return TRUE;
}

static u32 MakeEonTicketEvent(u8 *dst)
{
    u32 size;
    size = gDebugEventEonTicketEnd - gDebugEventEonTicket;
    memcpy(dst, gDebugEventEonTicket, size);
    SetEventCRC(dst, gDebugEventEonTicket);
    return size;
}

static u32 MakeRibbonEvent(u8 *dst)
{
    u32 size;
    size = gDebugEventRibbonEnd - gDebugEventRibbon;
    memcpy(dst, gDebugEventRibbon, size);
    SetEventCRC(dst, gDebugEventRibbon);
    return size;
}

static u32 MakeRareWordEvent(u8 *dst)
{
    u32 size;
    size = gDebugEventRareWordEnd - gDebugEventRareWord;
    memcpy(dst, gDebugEventRareWord, size);
    SetEventCRC(dst, gDebugEventRareWord);
    return size;
}

static u32 MakeNationalDexEvent(u8 *dst)
{
    u32 size;
    size = gDebugEventNationalDexEnd - gDebugEventNationalDex;
    memcpy(dst, gDebugEventNationalDex, size);
    SetEventCRC(dst, gDebugEventNationalDex);
    return size;
}

static u32 MakeResetRtcEvent(u8 *dst)
{
    u32 size;
    size = gDebugEventResetRtcEnd - gDebugEventResetRtc;
    memcpy(dst, gDebugEventResetRtc, size);
    return size;
}

static u32 MakeGymBerryEvent(u8 *dst)
{
    u32 size;
    size = gDebugEventGymBerryEnd - gDebugEventGymBerry;
    memcpy(dst, gDebugEventGymBerry, size);
    SetEventChecksum(dst, gDebugEventGymBerry);
    return size;
}

static u32 MakeDecorationEvent(u8 *dst)
{
    u32 size;
    // The donor subtracts the end address from itself and sends an empty decoration.
    size = gDebugEventDecorationEnd - gDebugEventDecoration;
    memcpy(dst, gDebugEventDecoration, size);
    SetEventCRC(dst, gDebugEventDecoration);
    return size;
}

static u32 MakeItemEvent(u8 *dst, u16 itemId)
{
    u32 size;
    u8 *item;
    size = gDebugEventItemEnd - gDebugEventItem;
    memcpy(dst, gDebugEventItem, size);
    item = gDebugEventItemCommand - gDebugEventItem + dst;
    item += 3;
    item[0] = itemId & 0xff;
    item[1] = (itemId >> 8) & 0xff;
    SetEventCRC(dst, gDebugEventItem);
    return size;
}

static u32 MakePotionEvent(u8 *dst)
{
    return MakeItemEvent(dst, ITEM_POTION);
}

static u32 MakePokeBallEvent(u8 *dst)
{
    return MakeItemEvent(dst, ITEM_POKE_BALL);
}

static u32 MakeCheriBerryEvent(u8 *dst)
{
    return MakeItemEvent(dst, ITEM_CHERI_BERRY);
}

static u32 MakeTM01Event(u8 *dst)
{
    return MakeItemEvent(dst, ITEM_TM01);
}

static const u8 sSampleBerryName[] = _("EXTERN");
static u32 MakeEnigmaBerryEvent(u8 *dst)
{
    int i;
    u32 size;
    u8 *seed;
    u8 *src;
    src = (u8 *)&gSaveBlock1Ptr->enigmaBerry;
    seed = gDebugEventBerryData - gDebugEventBerry + dst;
    size = (u32)gDebugEventBerryEnd - (u32)gDebugEventBerry;
    SetDebugEnigmaBerry(sSampleBerryName, 0, 0);
    for (i = 0; i < 0x1000; i++)
        dst[i] = 0;
    for (i = 0; i < size; i++)
        dst[i] = gDebugEventBerry[i];
    // The e-Reader reserves 0x530 bytes. Emerald only stores the smaller berry structure.
    for (i = 0; i < sizeof(gSaveBlock1Ptr->enigmaBerry); i++)
        seed[i] = src[i];

    ClearEnigmaBerries();
    SetEventChecksum(dst, gDebugEventBerry);
    return size;
}

static const u8 sSampleOT[] = _("ENGLISH");
static const u8 sSampleNickname[] = _("TOURNAMENT");
static const u32 sSampleTrainerId = 9999;
static const u8 sSampleTrainerName[] = _("CARD-E");
static const u8 UNUSED sSampleMonName[] = _("POKEKKO");
static void MakeSampleMon(struct Pokemon *mon, u16 species, u8 level, u16 itemId)
{
    u32 buf;
    ZeroMonData(mon);
    CreateMon(mon, species, level, USE_RANDOM_IVS, FALSE, 0, OT_ID_PRESET, sSampleTrainerId);
    SetMonData(mon, MON_DATA_OT_NAME, sSampleOT);
    SetMonData(mon, MON_DATA_NICKNAME, sSampleNickname);
    buf = itemId;
    SetMonData(mon, MON_DATA_HELD_ITEM, (u8 *)&buf);
}

static void MakeSampleMail(struct Pokemon *mon, struct Mail *mail)
{
    u8 buf[PLAYER_NAME_LENGTH + 1];
    u16 itemId;
    u32 id;
    int i;
    ClearMail(mail);
    itemId = GetMonData(mon, MON_DATA_HELD_ITEM);
    if (ItemIsMail(itemId) == 0)
        return;
    for (i = 0; i < MAIL_WORDS_COUNT; i++)
        mail->words[i] = i + 1;
    GetMonData(mon, MON_DATA_OT_NAME, buf);
    StringCopyN(mail->playerName, buf, PLAYER_NAME_LENGTH + 1);
    id = GetMonData(mon, MON_DATA_OT_ID);
    SetTrainerId(id, mail->trainerId);
    mail->species = SpeciesToMailSpecies(GetMonData(mon, MON_DATA_SPECIES), GetMonData(mon, MON_DATA_PERSONALITY));
    mail->itemId = itemId;
}

static u32 MakeEggEvent(u8 *dst)
{
    const u8 *start = gDebugEventGiftMon;
    const u8 *end = gDebugEventGiftMonEnd;
    u32 size;
    u8 *monData;
    u8 *mailData;
    struct Pokemon *mon = gEnemyParty;
    struct Mail mail = {0};
    u8 buf[POKEMON_NAME_LENGTH + 1];
    size = (u32)end - (u32)start;
    memcpy(dst, start, size);
    MakeSampleMon(mon, SPECIES_PIKACHU, 5, 0);
    buf[0] = 1;
    SetMonData(mon, MON_DATA_IS_EGG, buf);
    buf[0] = 3;
    SetMonData(mon, MON_DATA_FRIENDSHIP, buf);
    buf[0] = METLOC_FATEFUL_ENCOUNTER;
    SetMonData(mon, MON_DATA_MET_LOCATION, buf);
    StringCopyN(buf, gText_EggNickname, POKEMON_NAME_LENGTH + 1);
    SetMonData(mon, MON_DATA_NICKNAME, buf);
    monData = gDebugEventMonData - start + dst;
    memcpy((void *)monData, (void *)mon, sizeof(struct Pokemon));
    mailData = gDebugEventMailData - start + dst;
    memcpy((void *)mailData, (void *)&mail, sizeof(struct Mail));
    // The egg uses the same CRC-checked template as the regular gift.
    SetEventCRC(dst, start);
    return size;
}

static u32 MakeGiftMonEvent(u8 *dst)
{
    const u8 *start = gDebugEventGiftMon;
    const u8 *end = gDebugEventGiftMonEnd;
    u32 size;
    u8 *monData;
    u8 *mailData;
    struct Pokemon *mon = gEnemyParty;
    struct Mail mail;
    size = (u32)end - (u32)start;
    memcpy(dst, start, size);
    MakeSampleMon(mon, SPECIES_UNOWN, 21, ITEM_DREAM_MAIL);
    MakeSampleMail(mon, &mail);
    monData = gDebugEventMonData - start + dst;
    memcpy((void *)monData, (void *)mon, sizeof(struct Pokemon));
    mailData = gDebugEventMailData - start + dst;
    memcpy((void *)mailData, (void *)&mail, sizeof(struct Mail));
    SetEventCRC(dst, start);
    return size;
}

static void MakeSampleTrainerParty(void)
{
    struct Pokemon *p;
    p = gPlayerParty;
    MakeSampleMon(p + 0, SPECIES_CHARMELEON, 50, ITEM_QUICK_CLAW);
    MakeSampleMon(p + 1, SPECIES_WARTORTLE, 50, ITEM_FOCUS_BAND);
    MakeSampleMon(p + 2, SPECIES_IVYSAUR, 50, ITEM_LUM_BERRY);
}

static u32 MakeTrainerEvent(u8 *dst)
{
    u32 size, trainerAddr;
    const u8 *start = gDebugEventTrainer;
    const u8 *end = gDebugEventTrainerEnd;
    struct BattleTowerEReaderTrainer trainer = {0};
    size = (u32)end - (u32)start;
    memcpy(dst, start, size);
    SavePlayerParty();
    MakeSampleTrainerParty();
    DebugMakeEReaderTrainer(&trainer, sSampleTrainerName, sSampleTrainerId);
    LoadPlayerParty();
    trainerAddr = (u32)gDebugEventTrainerData - (u32)start + (u32)dst;
    memcpy((void *)trainerAddr, (void *)&trainer, sizeof(trainer));
    return size;
}

static const u8 sText_Ticket[] = _("Eon Ticket");
static const u8 sText_Mon[] = _("Pokémon");
static const u8 sText_Ribbon[] = _("Ribbon");
static const u8 sText_Dex[] = _("National Dex");
static const u8 sText_Word[] = _("Rare word");
static const u8 sText_Egg[] = _("Egg");
static const u8 sText_Berry[] = _("Enigma Berry");
static const u8 sText_Trainer[] = _("Trainer");
static const u8 sText_Rtc[] = _("RTC reset");
static const u8 sText_GymBerry[] = _("Gym Berry");
static const u8 sText_Decoration[] = _("Decoration");
static const u8 sText_Potion[] = _("Potion");
static const u8 sText_Ball[] = _("Poké Ball");
static const u8 sText_CheriBerry[] = _("Cheri Berry");
static const u8 sText_TM01[] = _("TM01");
const struct DebugEventSample gDebugEventSamples[] = {
    {
        sText_Ticket,
        MakeEonTicketEvent,
    },
    {
        sText_Mon,
        MakeGiftMonEvent,
    },
    {
        sText_Ribbon,
        MakeRibbonEvent,
    },
    {
        sText_Dex,
        MakeNationalDexEvent,
    },
    {
        sText_Word,
        MakeRareWordEvent,
    },
    {
        sText_Egg,
        MakeEggEvent,
    },
    {
        sText_Berry,
        MakeEnigmaBerryEvent,
    },
    {
        sText_Trainer,
        MakeTrainerEvent,
    },
    {
        sText_Rtc,
        MakeResetRtcEvent,
    },
    {
        sText_GymBerry,
        MakeGymBerryEvent,
    },
    {sText_Decoration, MakeDecorationEvent},
    {sText_Potion, MakePotionEvent},
    {sText_Ball, MakePokeBallEvent},
    {sText_CheriBerry, MakeCheriBerryEvent},
    {sText_TM01, MakeTM01Event},
};

const u8 gDebugEventSampleCount = ARRAY_COUNT(gDebugEventSamples);

// Original ROM sample ranges, including the alternate script-based Pokemon gift.
const u8 *const gDebugEventSampleRanges[][2] = {
    {gDebugEventEonTicket, gDebugEventEonTicketEnd}, {gDebugEventGiftMonScript, gDebugEventGiftMonScriptEnd},
    {gDebugEventRibbon, gDebugEventRibbonEnd},       {gDebugEventNationalDex, gDebugEventNationalDexEnd},
    {gDebugEventRareWord, gDebugEventRareWordEnd},
};
#endif
