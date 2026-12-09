#ifndef GUARD_BATTLE_CLIENT_H
#define GUARD_BATTLE_CLIENT_H

enum {
    REQUEST_ALL_BATTLE,
    REQUEST_SPECIES_BATTLE,
    REQUEST_HELDITEM_BATTLE,
    REQUEST_MOVES_PP_BATTLE,
    REQUEST_MOVE1_BATTLE,
    REQUEST_MOVE2_BATTLE,
    REQUEST_MOVE3_BATTLE,
    REQUEST_MOVE4_BATTLE,
    REQUEST_PP_DATA_BATTLE,
    REQUEST_PPMOVE1_BATTLE,
    REQUEST_PPMOVE2_BATTLE,
    REQUEST_PPMOVE3_BATTLE,
    REQUEST_PPMOVE4_BATTLE,
    REQUEST_UNUSED_13_BATTLE,
    REQUEST_UNUSED_14_BATTLE,
    REQUEST_UNUSED_15_BATTLE,
    REQUEST_UNUSED_16_BATTLE,
    REQUEST_OTID_BATTLE,
    REQUEST_EXP_BATTLE,
    REQUEST_HP_EV_BATTLE,
    REQUEST_ATK_EV_BATTLE,
    REQUEST_DEF_EV_BATTLE,
    REQUEST_SPEED_EV_BATTLE,
    REQUEST_SPATK_EV_BATTLE,
    REQUEST_SPDEF_EV_BATTLE,
    REQUEST_FRIENDSHIP_BATTLE,
    REQUEST_POKERUS_BATTLE,
    REQUEST_MET_LOCATION_BATTLE,
    REQUEST_MET_LEVEL_BATTLE,
    REQUEST_MET_GAME_BATTLE,
    REQUEST_POKEBALL_BATTLE,
    REQUEST_ALL_IVS_BATTLE,
    REQUEST_HP_IV_BATTLE,
    REQUEST_ATK_IV_BATTLE,
    REQUEST_DEF_IV_BATTLE,
    REQUEST_SPEED_IV_BATTLE,
    REQUEST_SPATK_IV_BATTLE,
    REQUEST_SPDEF_IV_BATTLE,
    REQUEST_PERSONALITY_BATTLE,
    REQUEST_CHECKSUM_BATTLE,
    REQUEST_STATUS_BATTLE,
    REQUEST_LEVEL_BATTLE,
    REQUEST_HP_BATTLE,
    REQUEST_MAX_HP_BATTLE,
    REQUEST_ATK_BATTLE,
    REQUEST_DEF_BATTLE,
    REQUEST_SPEED_BATTLE,
    REQUEST_SPATK_BATTLE,
    REQUEST_SPDEF_BATTLE,
    REQUEST_COOL_BATTLE,
    REQUEST_BEAUTY_BATTLE,
    REQUEST_CUTE_BATTLE,
    REQUEST_SMART_BATTLE,
    REQUEST_TOUGH_BATTLE,
    REQUEST_SHEEN_BATTLE,
    REQUEST_COOL_RIBBON_BATTLE,
    REQUEST_BEAUTY_RIBBON_BATTLE,
    REQUEST_CUTE_RIBBON_BATTLE,
    REQUEST_SMART_RIBBON_BATTLE,
    REQUEST_TOUGH_RIBBON_BATTLE,
};

// gBattleClientExecFlags has a bit set for each battler whose client hasn't
// finished its current command. The server waits until it's 0 to continue.
//
// Bits 0-15:  one nibble per link player, one bit per battler. Outside of
//             link battles only player 0's nibble is used.
// Bits 28-31: command sent over link, not received back yet. Once received,
//             the battler's bit is set for every player, and each player
//             clears their own bit with B_COMM_CLIENT_IS_DONE.
//
// Prefer MarkBattlerForClientExec and co. over using these directly.

#define CLIENT_EXEC_PLAYER_SHIFT(playerId) ((playerId) * MAX_BATTLERS_COUNT)
#define CLIENT_EXEC_LINK_PENDING_SHIFT     (32 - MAX_BATTLERS_COUNT)
#define CLIENT_EXEC_LINK_PENDING_ALL       (0xF << CLIENT_EXEC_LINK_PENDING_SHIFT)

#define MARK_BATTLE_CLIENT_ACTIVE_ON_LOCAL(battler) \
   gBattleClientExecFlags |= gBitTable[battler]

#define MARK_BATTLE_CLIENT_IDLE_ON_LOCAL(battler) \
   gBattleClientExecFlags &= ~gBitTable[battler]

#define IS_BATTLE_CLIENT_ACTIVE_ON_LOCAL(battler) \
   (gBattleClientExecFlags & gBitTable[battler])

#define MARK_BATTLE_CLIENT_MESSAGE_OUTBOUND_OVER_LINK(battler) \
   gBattleClientExecFlags |= gBitTable[battler] << CLIENT_EXEC_LINK_PENDING_SHIFT

#define MARK_BATTLE_CLIENT_MESSAGE_SYNCHRONIZED_OVER_LINK(battler) \
   gBattleClientExecFlags &= ~((1 << CLIENT_EXEC_LINK_PENDING_SHIFT) << (battler))

#define MARK_BATTLE_CLIENT_ACTIVE_FOR_PLAYER(battler, playerId) \
   gBattleClientExecFlags |= gBitTable[battler] << ((playerId) << 2)

#define MARK_BATTLE_CLIENT_IDLE_FOR_PLAYER(battler, playerId) \
   gBattleClientExecFlags &= ~(gBitTable[battler] << CLIENT_EXEC_PLAYER_SHIFT(playerId))

#define IS_BATTLE_CLIENT_ACTIVE_FOR_PLAYER(battler, playerId) \
   (gBattleClientExecFlags & (gBitTable[battler] << CLIENT_EXEC_PLAYER_SHIFT(playerId)))

// This actually checks if a specific client is active on any player or if
// *any* client is pending sync over link communications, but the macro name
// can only be so specific before it just gets ridiculous.
#define IS_BATTLE_CLIENT_ACTIVE_OR_PENDING_SYNC_ANYWHERE(battler) \
   (gBattleClientExecFlags & (                             \
      (gBitTable[battler] << CLIENT_EXEC_PLAYER_SHIFT(0))  \
    | CLIENT_EXEC_LINK_PENDING_ALL                         \
    | (gBitTable[battler] << CLIENT_EXEC_PLAYER_SHIFT(1))  \
    | (gBitTable[battler] << CLIENT_EXEC_PLAYER_SHIFT(2))  \
    | (gBitTable[battler] << CLIENT_EXEC_PLAYER_SHIFT(3))  \
   ))

// Special arguments for battle client functions.

enum {
   // For commands sent from the battle server to a client.
   B_COMM_FROM_SERVER, // gBattleServerBuffer

   // For replies sent from a client to the battle server.
   B_COMM_FROM_CLIENT, // gBattleClientBuffer

   // During local play, a client must directly mark itself as
   // inactive when it's done processing, whether or not it sends
   // a reply. During multiplayer, it must NOT directly mark itself
   // as inactive, but instead send one of these, with the player's
   // multiplayer ID as data.
   B_COMM_CLIENT_IS_DONE
};

enum {
    RESET_ACTION_MOVE_SELECTION,
    RESET_ACTION_SELECTION,
    RESET_MOVE_SELECTION,
};

enum {
    BALL_NO_SHAKES,
    BALL_1_SHAKE,
    BALL_2_SHAKES,
    BALL_3_SHAKES_FAIL,
    BALL_3_SHAKES_SUCCESS,
    BALL_TRAINER_BLOCK,
};

enum {
    LINK_STANDBY_MSG_STOP_BOUNCE,
    LINK_STANDBY_STOP_BOUNCE_ONLY,
    LINK_STANDBY_MSG_ONLY,
};

#define INSTANT_HP_BAR_DROP     0x7FFF

#define PARTY_SUMM_SKIP_DRAW_DELAY (1 << 7)

// Special return values in gBattleClientBuffer from battle client functions.
#define RET_VALUE_LEVELED_UP   11

struct UnusedClientStruct
{
    u8 animLoopCount:7;
    u8 animFlag:1;
};

struct HpAndStatus
{
    u16 hp;
    u32 status;
};

struct MovePPInfo
{
    u16 moves[MAX_MON_MOVES];
    u8 pp[MAX_MON_MOVES];
    u8 ppBonuses;
};

struct ChooseMoveStruct
{
    u16 moves[MAX_MON_MOVES];
    u8 currentPP[MAX_MON_MOVES];
    u8 maxPP[MAX_MON_MOVES];
    u16 species;
    u8 monTypes[2];
};

enum
{
    CLIENT_GETMONDATA,
    CLIENT_GETRAWMONDATA,
    CLIENT_SETMONDATA,
    CLIENT_SETRAWMONDATA,
    CLIENT_LOADMONSPRITE,
    CLIENT_SWITCHINANIM,
    CLIENT_RETURNMONTOBALL,
    CLIENT_DRAWTRAINERPIC,
    CLIENT_TRAINERSLIDE,
    CLIENT_TRAINERSLIDEBACK,
    CLIENT_FAINTANIMATION,
    CLIENT_PARTYFAINTED, // Unused
    CLIENT_SUCCESSBALLTHROWANIM,
    CLIENT_BALLTHROWANIM,
    CLIENT_LEVELUP, // Unused. Was for showing stat increases; here it only counts down
    CLIENT_MOVEANIMATION,
    CLIENT_PRINTSTRING,
    CLIENT_PRINTSTRINGPLAYERONLY,
    CLIENT_CHOOSEACTION,
    CLIENT_YESNOBOX,
    CLIENT_CHOOSEMOVE,
    CLIENT_OPENBAG,
    CLIENT_CHOOSEPOKEMON,
    CLIENT_RUNAWAY, // Unused
    CLIENT_HEALTHBARUPDATE,
    CLIENT_EXPUPDATE,
    CLIENT_STATUSICONUPDATE,
    CLIENT_STATUSANIMATION,
    CLIENT_STATUSXOR,
    CLIENT_DATATRANSFER,
    CLIENT_DMA3TRANSFER,
    CLIENT_PLAYBGM,
    CLIENT_CRYTRANSFER, // Unused, does nothing
    CLIENT_SELECTION,
    CLIENT_CHOSENMON,
    CLIENT_CHOSENITEM,
    CLIENT_CHOSENBALL,
    CLIENT_CLEARANIMLOOPCOUNT, // Unused, along with the 3 below
    CLIENT_SETANIMLOOPCOUNT,
    CLIENT_CLEARANIMFLAG,
    CLIENT_TOGGLEANIMFLAG,
    CLIENT_HITANIMATION,
    CLIENT_HIDEHEALTHBOX, // Does nothing
    CLIENT_PLAYSE,
    CLIENT_PLAYFANFAREORBGM,
    CLIENT_FAINTINGCRY,
    CLIENT_INTROSLIDE,
    CLIENT_INTROTRAINERBALLTHROW,
    CLIENT_DRAWPARTYSTATUSSUMMARY,
    CLIENT_HIDEPARTYSTATUSSUMMARY,
    CLIENT_ENDBOUNCE,
    CLIENT_SPRITEINVISIBILITY,
    CLIENT_BATTLEANIMATION,
    CLIENT_LINKSTANDBYMSG,
    CLIENT_RESETACTIONMOVESELECTION,
    CLIENT_ENDLINKBATTLE,
    /*new clients should go here*/
    CLIENT_TERMINATOR_NOP,
    CLIENT_CMDS_COUNT
};

extern struct UnusedClientStruct gUnusedClientStruct;

// general functions
void HandleLinkBattleSetup(void);
void SetUpBattleVarsAndBirchZigzagoon(void);
void InitBattleClients(void);
void TryReceiveLinkBattleData(void);
void PrepareBufferDataTransferLink(u8 bufferId, u16 size, u8 *data);

// emitters
void BtlClient_EmitGetMonData(u8 bufferId, u8 requestId, u8 monToCheck);
void BtlClient_EmitSetMonData(u8 bufferId, u8 requestId, u8 monToCheck, u8 bytes, void *data);
void BtlClient_EmitLoadMonSprite(u8 bufferId);
void BtlClient_EmitSwitchInAnim(u8 bufferId, u8 partyId, bool8 dontClearSubstituteBit);
void BtlClient_EmitReturnMonToBall(u8 bufferId, bool8 skipAnim);
void BtlClient_EmitDrawTrainerPic(u8 bufferId);
void BtlClient_EmitTrainerSlide(u8 bufferId);
void BtlClient_EmitTrainerSlideBack(u8 bufferId);
void BtlClient_EmitFaintAnimation(u8 bufferId);
void BtlClient_EmitBallThrowAnim(u8 bufferId, u8 caseId);
void BtlClient_EmitMoveAnimation(u8 bufferId, u16 move, u8 turnOfMove, u16 movePower, s32 dmg, u8 friendship, struct DisableStruct *disableStructPtr, u8 multihit);
void BtlClient_EmitPrintString(u8 bufferId, u16 stringId);
void BtlClient_EmitPrintSelectionString(u8 bufferId, u16 stringId);
void BtlClient_EmitChooseAction(u8 bufferId, u8 action, u16 itemId);
void BtlClient_EmitYesNoBox(u8 bufferId);
void BtlClient_EmitChooseMove(u8 bufferId, bool8 isDoubleBattle, bool8 noPPNumber, struct ChooseMoveStruct *movePPData);
void BtlClient_EmitChooseItem(u8 bufferId, u8 *battlePartyOrder);
void BtlClient_EmitChoosePokemon(u8 bufferId, u8 caseId, u8 slotId, u8 abilityId, u8 *data);
// BUG: Game Freak declared these with a u16 argument but defined them with an
// s16 one. The s16 casts in the definitions reproduce that.
#ifdef UBFIX
void BtlClient_EmitHealthBarUpdate(u8 bufferId, s16 hpValue);
void BtlClient_EmitExpUpdate(u8 bufferId, u8 partyId, s16 expPoints);
#else
void BtlClient_EmitHealthBarUpdate(u8 bufferId, u16 hpValue);
void BtlClient_EmitExpUpdate(u8 bufferId, u8 partyId, u16 expPoints);
#endif
void BtlClient_EmitStatusIconUpdate(u8 bufferId, u32 status1, u32 status2);
void BtlClient_EmitStatusAnimation(u8 bufferId, bool8 status2, u32 status);
void BtlClient_EmitDataTransfer(u8 bufferId, u16 size, void *data);
void BtlClient_EmitSelection(u8 bufferId, u8 selection, u16 data);
void BtlClient_EmitChosenMon(u8 bufferId, u8 partyId, u8 *battlePartyOrder);
void BtlClient_EmitChosenItem(u8 bufferId, u16 itemId);
void BtlClient_EmitChosenBall(u8 bufferId, u16 ballId);
void BtlClient_EmitHitAnimation(u8 bufferId);
void BtlClient_EmitHideHealthbox(u8 bufferId);
void BtlClient_EmitPlaySE(u8 bufferId, u16 songId);
void BtlClient_EmitPlayFanfareOrBGM(u8 bufferId, u16 songId, bool8 playBGM);
void BtlClient_EmitFaintingCry(u8 bufferId);
void BtlClient_EmitIntroSlide(u8 bufferId, u8 environmentId);
void BtlClient_EmitIntroTrainerBallThrow(u8 bufferId);
void BtlClient_EmitDrawPartyStatusSummary(u8 bufferId, struct HpAndStatus *hpAndStatus, u8 flags);
void BtlClient_EmitHidePartyStatusSummary(u8 bufferId);
void BtlClient_EmitEndBounceEffect(u8 bufferId);
void BtlClient_EmitSpriteInvisibility(u8 bufferId, bool8 isInvisible);
void BtlClient_EmitBattleAnimation(u8 bufferId, u8 animationId, u16 argument);
void BtlClient_EmitLinkStandbyMsg(u8 bufferId, u8 mode, bool32 record);
void BtlClient_EmitResetActionMoveSelection(u8 bufferId, u8 caseId);
void BtlClient_EmitEndLinkBattle(u8 bufferId, u8 battleOutcome);

// player client
void SetClientToPlayer(void);
void BattleClientDummy(void);
void PlayerHandleGetRawMonData(void);
void SetBattleEndCallbacks(void);
void SpriteCB_FreePlayerSpriteLoadMonSprite(struct Sprite *sprite);
void CB2_SetUpReshowBattleScreenAfterMenu(void);
void CB2_SetUpReshowBattleScreenAfterMenu2(void);
void Task_PlayerClient_RestoreBgmAfterCry(u8 taskId);
void ActionSelectionCreateCursorAt(u8 cursorPosition, u8 baseTileNum);
void ActionSelectionDestroyCursorAt(u8 cursorPosition);
void InitMoveSelectionsVarsAndStrings(void);

// recorded player client
void SetClientToRecordedPlayer(void);

// opponent client
void SetClientToOpponent(void);

// player partner client
void SetClientToPlayerPartner(void);

// safari client
void SetClientToSafari(void);

// wally client
void SetClientToWally(void);

// recorded opponent client
void SetClientToRecordedOpponent(void);

// link opponent
void SetClientToLinkOpponent(void);

// link partner
void SetClientToLinkPartner(void);

#endif // GUARD_BATTLE_CLIENT_H
