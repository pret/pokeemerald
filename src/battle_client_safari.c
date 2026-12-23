#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_client.h"
#include "battle_interface.h"
#include "battle_message.h"
#include "bg.h"
#include "data.h"
#include "item_menu.h"
#include "link.h"
#include "main.h"
#include "m4a.h"
#include "palette.h"
#include "pokeball.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "reshow_battle_screen.h"
#include "sound.h"
#include "task.h"
#include "text.h"
#include "util.h"
#include "window.h"
#include "constants/battle_anim.h"
#include "constants/songs.h"
#include "constants/rgb.h"

static void SafariHandleGetMonData(void);
static void SafariHandleGetRawMonData(void);
static void SafariHandleSetMonData(void);
static void SafariHandleSetRawMonData(void);
static void SafariHandleLoadMonSprite(void);
static void SafariHandleSwitchInAnim(void);
static void SafariHandleReturnMonToBall(void);
static void SafariHandleDrawTrainerPic(void);
static void SafariHandleTrainerSlide(void);
static void SafariHandleTrainerSlideBack(void);
static void SafariHandleFaintAnimation(void);
static void SafariHandlePartyFainted(void);
static void SafariHandleSuccessBallThrowAnim(void);
static void SafariHandleBallThrowAnim(void);
static void SafariHandleLevelUp(void);
static void SafariHandleMoveAnimation(void);
static void SafariHandlePrintString(void);
static void SafariHandlePrintSelectionString(void);
static void SafariHandleChooseAction(void);
static void SafariHandleYesNoBox(void);
static void SafariHandleChooseMove(void);
static void SafariHandleChooseItem(void);
static void SafariHandleChoosePokemon(void);
static void SafariHandleRunAway(void);
static void SafariHandleHealthBarUpdate(void);
static void SafariHandleExpUpdate(void);
static void SafariHandleStatusIconUpdate(void);
static void SafariHandleStatusAnimation(void);
static void SafariHandleStatusXor(void);
static void SafariHandleDataTransfer(void);
static void SafariHandleDMA3Transfer(void);
static void SafariHandlePlayBGM(void);
static void SafariHandleCryTransfer(void);
static void SafariHandleSelection(void);
static void SafariHandleChosenMon(void);
static void SafariHandleChosenItem(void);
static void SafariHandleChosenBall(void);
static void SafariHandleClearAnimLoopCount(void);
static void SafariHandleSetAnimLoopCount(void);
static void SafariHandleClearAnimFlag(void);
static void SafariHandleToggleAnimFlag(void);
static void SafariHandleHitAnimation(void);
static void SafariHandleHideHealthbox(void);
static void SafariHandlePlaySE(void);
static void SafariHandlePlayFanfareOrBGM(void);
static void SafariHandleFaintingCry(void);
static void SafariHandleIntroSlide(void);
static void SafariHandleIntroTrainerBallThrow(void);
static void SafariHandleDrawPartyStatusSummary(void);
static void SafariHandleHidePartyStatusSummary(void);
static void SafariHandleEndBounceEffect(void);
static void SafariHandleSpriteInvisibility(void);
static void SafariHandleBattleAnimation(void);
static void SafariHandleLinkStandbyMsg(void);
static void SafariHandleResetActionMoveSelection(void);
static void SafariHandleEndLinkBattle(void);
static void SafariCmdEnd(void);

static void SafariBufferRunCommand(void);
static void SafariBufferExecCompleted(void);
static void CompleteWhenChosePokeblock(void);

static void (*const sSafariBufferCommands[CLIENT_CMDS_COUNT])(void) =
{
    [CLIENT_GETMONDATA]               = SafariHandleGetMonData,
    [CLIENT_GETRAWMONDATA]            = SafariHandleGetRawMonData,
    [CLIENT_SETMONDATA]               = SafariHandleSetMonData,
    [CLIENT_SETRAWMONDATA]            = SafariHandleSetRawMonData,
    [CLIENT_LOADMONSPRITE]            = SafariHandleLoadMonSprite,
    [CLIENT_SWITCHINANIM]             = SafariHandleSwitchInAnim,
    [CLIENT_RETURNMONTOBALL]          = SafariHandleReturnMonToBall,
    [CLIENT_DRAWTRAINERPIC]           = SafariHandleDrawTrainerPic,
    [CLIENT_TRAINERSLIDE]             = SafariHandleTrainerSlide,
    [CLIENT_TRAINERSLIDEBACK]         = SafariHandleTrainerSlideBack,
    [CLIENT_FAINTANIMATION]           = SafariHandleFaintAnimation,
    [CLIENT_PARTYFAINTED]             = SafariHandlePartyFainted,
    [CLIENT_SUCCESSBALLTHROWANIM]     = SafariHandleSuccessBallThrowAnim,
    [CLIENT_BALLTHROWANIM]            = SafariHandleBallThrowAnim,
    [CLIENT_LEVELUP]                  = SafariHandleLevelUp,
    [CLIENT_MOVEANIMATION]            = SafariHandleMoveAnimation,
    [CLIENT_PRINTSTRING]              = SafariHandlePrintString,
    [CLIENT_PRINTSTRINGPLAYERONLY]    = SafariHandlePrintSelectionString,
    [CLIENT_CHOOSEACTION]             = SafariHandleChooseAction,
    [CLIENT_YESNOBOX]                 = SafariHandleYesNoBox,
    [CLIENT_CHOOSEMOVE]               = SafariHandleChooseMove,
    [CLIENT_OPENBAG]                  = SafariHandleChooseItem,
    [CLIENT_CHOOSEPOKEMON]            = SafariHandleChoosePokemon,
    [CLIENT_RUNAWAY]                  = SafariHandleRunAway,
    [CLIENT_HEALTHBARUPDATE]          = SafariHandleHealthBarUpdate,
    [CLIENT_EXPUPDATE]                = SafariHandleExpUpdate,
    [CLIENT_STATUSICONUPDATE]         = SafariHandleStatusIconUpdate,
    [CLIENT_STATUSANIMATION]          = SafariHandleStatusAnimation,
    [CLIENT_STATUSXOR]                = SafariHandleStatusXor,
    [CLIENT_DATATRANSFER]             = SafariHandleDataTransfer,
    [CLIENT_DMA3TRANSFER]             = SafariHandleDMA3Transfer,
    [CLIENT_PLAYBGM]                  = SafariHandlePlayBGM,
    [CLIENT_CRYTRANSFER]              = SafariHandleCryTransfer,
    [CLIENT_SELECTION]                = SafariHandleSelection,
    [CLIENT_CHOSENMON]                = SafariHandleChosenMon,
    [CLIENT_CHOSENITEM]               = SafariHandleChosenItem,
    [CLIENT_CHOSENBALL]               = SafariHandleChosenBall,
    [CLIENT_CLEARANIMLOOPCOUNT]       = SafariHandleClearAnimLoopCount,
    [CLIENT_SETANIMLOOPCOUNT]         = SafariHandleSetAnimLoopCount,
    [CLIENT_CLEARANIMFLAG]            = SafariHandleClearAnimFlag,
    [CLIENT_TOGGLEANIMFLAG]           = SafariHandleToggleAnimFlag,
    [CLIENT_HITANIMATION]             = SafariHandleHitAnimation,
    [CLIENT_HIDEHEALTHBOX]            = SafariHandleHideHealthbox,
    [CLIENT_PLAYSE]                   = SafariHandlePlaySE,
    [CLIENT_PLAYFANFAREORBGM]         = SafariHandlePlayFanfareOrBGM,
    [CLIENT_FAINTINGCRY]              = SafariHandleFaintingCry,
    [CLIENT_INTROSLIDE]               = SafariHandleIntroSlide,
    [CLIENT_INTROTRAINERBALLTHROW]    = SafariHandleIntroTrainerBallThrow,
    [CLIENT_DRAWPARTYSTATUSSUMMARY]   = SafariHandleDrawPartyStatusSummary,
    [CLIENT_HIDEPARTYSTATUSSUMMARY]   = SafariHandleHidePartyStatusSummary,
    [CLIENT_ENDBOUNCE]                = SafariHandleEndBounceEffect,
    [CLIENT_SPRITEINVISIBILITY]       = SafariHandleSpriteInvisibility,
    [CLIENT_BATTLEANIMATION]          = SafariHandleBattleAnimation,
    [CLIENT_LINKSTANDBYMSG]           = SafariHandleLinkStandbyMsg,
    [CLIENT_RESETACTIONMOVESELECTION] = SafariHandleResetActionMoveSelection,
    [CLIENT_ENDLINKBATTLE]            = SafariHandleEndLinkBattle,
    [CLIENT_TERMINATOR_NOP]           = SafariCmdEnd
};

static void UNUSED SpriteCB_Null4(void)
{
}

void SetClientToSafari(void)
{
    gBattlerClientFuncs[gActiveBattler] = SafariBufferRunCommand;
}

static void SafariBufferRunCommand(void)
{
    if (IS_BATTLE_CLIENT_ACTIVE_ON_LOCAL(gActiveBattler))
    {
        if (gBattleServerBuffer[gActiveBattler][0] < ARRAY_COUNT(sSafariBufferCommands))
            sSafariBufferCommands[gBattleServerBuffer[gActiveBattler][0]]();
        else
            SafariBufferExecCompleted();
    }
}

static void HandleInputChooseAction(void)
{
    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);

        switch (gActionSelectionCursor[gActiveBattler])
        {
        case 0:
            BtlClient_EmitSelection(B_COMM_FROM_CLIENT, B_ACTION_SAFARI_BALL, 0);
            break;
        case 1:
            BtlClient_EmitSelection(B_COMM_FROM_CLIENT, B_ACTION_SAFARI_POKEBLOCK, 0);
            break;
        case 2:
            BtlClient_EmitSelection(B_COMM_FROM_CLIENT, B_ACTION_SAFARI_GO_NEAR, 0);
            break;
        case 3:
            BtlClient_EmitSelection(B_COMM_FROM_CLIENT, B_ACTION_SAFARI_RUN, 0);
            break;
        }
        SafariBufferExecCompleted();
    }
    else if (JOY_NEW(DPAD_LEFT))
    {
        if (gActionSelectionCursor[gActiveBattler] & 1)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[gActiveBattler]);
            gActionSelectionCursor[gActiveBattler] ^= 1;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[gActiveBattler], 0);
        }
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if (!(gActionSelectionCursor[gActiveBattler] & 1))
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[gActiveBattler]);
            gActionSelectionCursor[gActiveBattler] ^= 1;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[gActiveBattler], 0);
        }
    }
    else if (JOY_NEW(DPAD_UP))
    {
        if (gActionSelectionCursor[gActiveBattler] & 2)
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[gActiveBattler]);
            gActionSelectionCursor[gActiveBattler] ^= 2;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[gActiveBattler], 0);
        }
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        if (!(gActionSelectionCursor[gActiveBattler] & 2))
        {
            PlaySE(SE_SELECT);
            ActionSelectionDestroyCursorAt(gActionSelectionCursor[gActiveBattler]);
            gActionSelectionCursor[gActiveBattler] ^= 2;
            ActionSelectionCreateCursorAt(gActionSelectionCursor[gActiveBattler], 0);
        }
    }
}

static void CompleteOnBattlerSpriteCallbackDummy(void)
{
    if (gSprites[gBattlerSpriteIds[gActiveBattler]].callback == SpriteCallbackDummy)
        SafariBufferExecCompleted();
}

static void CompleteOnInactiveTextPrinter(void)
{
    if (!IsTextPrinterActive(B_WIN_MSG))
        SafariBufferExecCompleted();
}

static void CompleteOnHealthboxSpriteCallbackDummy(void)
{
    if (gSprites[gHealthboxSpriteIds[gActiveBattler]].callback == SpriteCallbackDummy)
        SafariBufferExecCompleted();
}

static void SafariSetBattleEndCallbacks(void)
{
    if (!gPaletteFade.active)
    {
        gMain.inBattle = FALSE;
        gMain.callback1 = gPreBattleCallback1;
        SetMainCallback2(gMain.savedCallback);
    }
}

static void CompleteOnSpecialAnimDone(void)
{
    if (!gDoingBattleAnim || !gBattleSpritesDataPtr->healthBoxesData[gActiveBattler].specialAnimActive)
        SafariBufferExecCompleted();
}

static void SafariOpenPokeblockCase(void)
{
    if (!gPaletteFade.active)
    {
        gBattlerClientFuncs[gActiveBattler] = CompleteWhenChosePokeblock;
        FreeAllWindowBuffers();
        OpenPokeblockCaseInBattle();
    }
}

static void CompleteWhenChosePokeblock(void)
{
    if (gMain.callback2 == BattleMainCB2 && !gPaletteFade.active)
    {
        BtlClient_EmitChosenItem(B_COMM_FROM_CLIENT, gSpecialVar_ItemId);
        SafariBufferExecCompleted();
    }
}

static void CompleteOnFinishedBattleAnimation(void)
{
    if (!gBattleSpritesDataPtr->healthBoxesData[gActiveBattler].animFromTableActive)
        SafariBufferExecCompleted();
}

static void SafariBufferExecCompleted(void)
{
    gBattlerClientFuncs[gActiveBattler] = SafariBufferRunCommand;
    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
    {
        u8 playerId = GetMultiplayerId();

        PrepareBufferDataTransferLink(B_COMM_CLIENT_IS_DONE, 4, &playerId);
        gBattleServerBuffer[gActiveBattler][0] = CLIENT_TERMINATOR_NOP;
    }
    else
    {
        MARK_BATTLE_CLIENT_IDLE_ON_LOCAL(gActiveBattler);
    }
}

static void UNUSED CompleteOnFinishedStatusAnimation(void)
{
    if (!gBattleSpritesDataPtr->healthBoxesData[gActiveBattler].statusAnimActive)
        SafariBufferExecCompleted();
}

static void SafariHandleGetMonData(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleGetRawMonData(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleSetMonData(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleSetRawMonData(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleLoadMonSprite(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleSwitchInAnim(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleReturnMonToBall(void)
{
    SafariBufferExecCompleted();
}

#define sSpeedX data[0]

static void SafariHandleDrawTrainerPic(void)
{
    DecompressTrainerBackPic(gSaveBlock2Ptr->playerGender, gActiveBattler);
    SetMultiuseSpriteTemplateToTrainerBack(gSaveBlock2Ptr->playerGender, GetBattlerPosition(gActiveBattler));
    gBattlerSpriteIds[gActiveBattler] = CreateSprite(
      &gMultiuseSpriteTemplate,
      80,
      (8 - gTrainerBackPicCoords[gSaveBlock2Ptr->playerGender].size) * 4 + 80,
      30);
    gSprites[gBattlerSpriteIds[gActiveBattler]].oam.paletteNum = gActiveBattler;
    gSprites[gBattlerSpriteIds[gActiveBattler]].x2 = DISPLAY_WIDTH;
    gSprites[gBattlerSpriteIds[gActiveBattler]].sSpeedX = -2;
    gSprites[gBattlerSpriteIds[gActiveBattler]].callback = SpriteCB_TrainerSlideIn;
    gBattlerClientFuncs[gActiveBattler] = CompleteOnBattlerSpriteCallbackDummy;
}

#undef sSpeedX

static void SafariHandleTrainerSlide(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleTrainerSlideBack(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleFaintAnimation(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandlePartyFainted(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleSuccessBallThrowAnim(void)
{
    gBattleSpritesDataPtr->animationData->ballThrowCaseId = BALL_3_SHAKES_SUCCESS;
    gDoingBattleAnim = TRUE;
    InitAndLaunchSpecialAnimation(gActiveBattler, gActiveBattler, GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT), B_ANIM_BALL_THROW_WITH_TRAINER);
    gBattlerClientFuncs[gActiveBattler] = CompleteOnSpecialAnimDone;
}

static void SafariHandleBallThrowAnim(void)
{
    u8 ballThrowCaseId = gBattleServerBuffer[gActiveBattler][1];

    gBattleSpritesDataPtr->animationData->ballThrowCaseId = ballThrowCaseId;
    gDoingBattleAnim = TRUE;
    InitAndLaunchSpecialAnimation(gActiveBattler, gActiveBattler, GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT), B_ANIM_BALL_THROW_WITH_TRAINER);
    gBattlerClientFuncs[gActiveBattler] = CompleteOnSpecialAnimDone;
}

static void SafariHandleLevelUp(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleMoveAnimation(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandlePrintString(void)
{
    u16 *stringId;

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    stringId = (u16 *)(&gBattleServerBuffer[gActiveBattler][2]);
    BufferStringBattle(*stringId);
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_MSG);
    gBattlerClientFuncs[gActiveBattler] = CompleteOnInactiveTextPrinter;
}

static void SafariHandlePrintSelectionString(void)
{
    if (GetBattlerSide(gActiveBattler) == B_SIDE_PLAYER)
        SafariHandlePrintString();
    else
        SafariBufferExecCompleted();
}

static void HandleChooseActionAfterDma3(void)
{
    if (!IsDma3ManagerBusyWithBgCopy())
    {
        gBattle_BG0_X = 0;
        gBattle_BG0_Y = DISPLAY_HEIGHT;
        gBattlerClientFuncs[gActiveBattler] = HandleInputChooseAction;
    }
}

static void SafariHandleChooseAction(void)
{
    s32 i;

    gBattlerClientFuncs[gActiveBattler] = HandleChooseActionAfterDma3;
    BattlePutTextOnWindow(gText_SafariZoneMenu, B_WIN_ACTION_MENU);

    for (i = 0; i < 4; i++)
        ActionSelectionDestroyCursorAt(i);

    ActionSelectionCreateCursorAt(gActionSelectionCursor[gActiveBattler], 0);
    BattleStringExpandPlaceholdersToDisplayedString(gText_WhatWillPkmnDo2);
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_ACTION_PROMPT);
}

static void SafariHandleYesNoBox(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleChooseMove(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleChooseItem(void)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
    gBattlerClientFuncs[gActiveBattler] = SafariOpenPokeblockCase;
    gBattlerInMenuId = gActiveBattler;
}

static void SafariHandleChoosePokemon(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleRunAway(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleHealthBarUpdate(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleExpUpdate(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleStatusIconUpdate(void)
{
    UpdateHealthboxAttribute(gHealthboxSpriteIds[gActiveBattler], &gPlayerParty[gBattlerPartyIndexes[gActiveBattler]], HEALTHBOX_SAFARI_BALLS_TEXT);
    SafariBufferExecCompleted();
}

static void SafariHandleStatusAnimation(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleStatusXor(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleDataTransfer(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleDMA3Transfer(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandlePlayBGM(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleCryTransfer(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleSelection(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleChosenMon(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleChosenItem(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleChosenBall(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleClearAnimLoopCount(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleSetAnimLoopCount(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleClearAnimFlag(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleToggleAnimFlag(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleHitAnimation(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleHideHealthbox(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandlePlaySE(void)
{
    s8 pan;

    if (GetBattlerSide(gActiveBattler) == B_SIDE_PLAYER)
        pan = SOUND_PAN_ATTACKER;
    else
        pan = SOUND_PAN_TARGET;

    PlaySE12WithPanning(gBattleServerBuffer[gActiveBattler][1] | (gBattleServerBuffer[gActiveBattler][2] << 8), pan);
    SafariBufferExecCompleted();
}

static void SafariHandlePlayFanfareOrBGM(void)
{
    if (gBattleServerBuffer[gActiveBattler][3])
    {
        BattleStopLowHpSound();
        PlayBGM(gBattleServerBuffer[gActiveBattler][1] | (gBattleServerBuffer[gActiveBattler][2] << 8));
    }
    else
    {
        PlayFanfare(gBattleServerBuffer[gActiveBattler][1] | (gBattleServerBuffer[gActiveBattler][2] << 8));
    }

    SafariBufferExecCompleted();
}

static void SafariHandleFaintingCry(void)
{
    u16 species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[gActiveBattler]], MON_DATA_SPECIES);

    PlayCry_Normal(species, 25);
    SafariBufferExecCompleted();
}

static void SafariHandleIntroSlide(void)
{
    HandleIntroSlide(gBattleServerBuffer[gActiveBattler][1]);
    gIntroSlideFlags |= 1;
    SafariBufferExecCompleted();
}

static void SafariHandleIntroTrainerBallThrow(void)
{
    UpdateHealthboxAttribute(gHealthboxSpriteIds[gActiveBattler], &gPlayerParty[gBattlerPartyIndexes[gActiveBattler]], HEALTHBOX_SAFARI_ALL_TEXT);
    StartHealthboxSlideIn(gActiveBattler);
    SetHealthboxSpriteVisible(gHealthboxSpriteIds[gActiveBattler]);
    gBattlerClientFuncs[gActiveBattler] = CompleteOnHealthboxSpriteCallbackDummy;
}

static void SafariHandleDrawPartyStatusSummary(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleHidePartyStatusSummary(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleEndBounceEffect(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleSpriteInvisibility(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleBattleAnimation(void)
{
    u8 animationId = gBattleServerBuffer[gActiveBattler][1];
    u16 argument = gBattleServerBuffer[gActiveBattler][2] | (gBattleServerBuffer[gActiveBattler][3] << 8);

    if (TryHandleLaunchBattleTableAnimation(gActiveBattler, gActiveBattler, gActiveBattler, animationId, argument))
        SafariBufferExecCompleted();
    else
        gBattlerClientFuncs[gActiveBattler] = CompleteOnFinishedBattleAnimation;
}

static void SafariHandleLinkStandbyMsg(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleResetActionMoveSelection(void)
{
    SafariBufferExecCompleted();
}

static void SafariHandleEndLinkBattle(void)
{
    gBattleOutcome = gBattleServerBuffer[gActiveBattler][1];
    FadeOutMapMusic(5);
    BeginFastPaletteFade(3);
    SafariBufferExecCompleted();
    if ((gBattleTypeFlags & BATTLE_TYPE_LINK) && !(gBattleTypeFlags & BATTLE_TYPE_IS_MASTER))
        gBattlerClientFuncs[gActiveBattler] = SafariSetBattleEndCallbacks;
}

static void SafariCmdEnd(void)
{
}
