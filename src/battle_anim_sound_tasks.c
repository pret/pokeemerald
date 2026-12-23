#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "contest.h"
#include "sound.h"
#include "task.h"
#include "constants/battle_anim.h"

static void SoundTask_FireBlast_Step1(u8 taskId);
static void SoundTask_FireBlast_Step2(u8 taskId);
static void SoundTask_LoopSEAdjustPanning_Step(u8 taskId);
static void SoundTask_PlayDoubleCry_Step(u8 taskId);
static void SoundTask_PlayCryWithEcho_Step(u8 taskId);
static void SoundTask_AdjustPanningVar_Step(u8 taskId);

#define tLoopSongId   data[0]
#define tEndSongId    data[1]
#define tPan          data[2]
#define tTargetPan    data[3]
#define tPanIncrement data[4]
#define tTimer        data[10]
#define tCounter      data[11]

// Loops the specified sound effect and pans from the
// attacker to the target. The second specified sound effect
// is played at the very end. This task is effectively
// hardcoded to the move FIRE_BLAST due to the baked-in
// durations.
// arg 0: looped sound effect
// arg 1: ending sound effect
void SoundTask_FireBlast(u8 taskId)
{
    CMD_ARGS(loopSongId, endSongId);

    s8 pan1, pan2, panIncrement;

    gTasks[taskId].tLoopSongId = cmd->loopSongId;
    gTasks[taskId].tEndSongId = cmd->endSongId;

    pan1 = BattleAnimAdjustPanning(SOUND_PAN_ATTACKER);
    pan2 = BattleAnimAdjustPanning(SOUND_PAN_TARGET);
    panIncrement = CalculatePanIncrement(pan1, pan2, 2);

    gTasks[taskId].tPan = pan1;
    gTasks[taskId].tTargetPan = pan2;
    gTasks[taskId].tPanIncrement = panIncrement;
    gTasks[taskId].tTimer = 10;

    gTasks[taskId].func = SoundTask_FireBlast_Step1;
}

static void SoundTask_FireBlast_Step1(u8 taskId)
{
    s16 pan = gTasks[taskId].tPan;
    s8 panIncrement = gTasks[taskId].tPanIncrement;

    if (gTasks[taskId].tCounter++ == 110)
    {
        gTasks[taskId].tTimer = 5;
        gTasks[taskId].tCounter = 0;
        gTasks[taskId].func = SoundTask_FireBlast_Step2;
        return;
    }
    if (gTasks[taskId].tTimer++ == 10)
    {
        gTasks[taskId].tTimer = 0;
        PlaySE12WithPanning(gTasks[taskId].tLoopSongId, pan);
    }
    pan += panIncrement;
    pan = KeepPanInRange(pan);
    gTasks[taskId].tPan = pan;
}

static void SoundTask_FireBlast_Step2(u8 taskId)
{
    if (++gTasks[taskId].tTimer == 6)
    {
        s8 pan;

        gTasks[taskId].tTimer = 0;
        pan = BattleAnimAdjustPanning(SOUND_PAN_TARGET);
        PlaySE12WithPanning(gTasks[taskId].tEndSongId, pan);
        if (++gTasks[taskId].tCounter == 2)
            DestroyAnimSoundTask(taskId);
    }
}

#undef tLoopSongId
#undef tEndSongId
#undef tPan
#undef tTargetPan
#undef tPanIncrement
#undef tTimer
#undef tCounter

#define tSongId       data[0]
#define tSourcePan    data[1]
#define tTargetPan    data[2]
#define tPanIncrement data[3]
#define tNumPlays     data[4]
#define tPanStepDelay data[5]
#define tPlayDelay    data[6]
#define tPanTimer     data[10]
#define tPan          data[11]
#define tPlayTimer    data[12]

void SoundTask_LoopSEAdjustPanning(u8 taskId)
{
    CMD_ARGS(songId, sourcePan, targetPan, panIncrement, numPlays, panStepDelay, playDelay);

    u16 songId = cmd->songId;
    s8 targetPan = cmd->targetPan;
    s8 panIncrement = cmd->panIncrement;
    u8 numPlays = cmd->numPlays;
    u8 panStepDelay = cmd->panStepDelay;
    u8 playDelay = cmd->playDelay;
    s8 sourcePan = BattleAnimAdjustPanning(cmd->sourcePan);

    targetPan = BattleAnimAdjustPanning(targetPan);
    panIncrement = CalculatePanIncrement(sourcePan, targetPan, panIncrement);

    gTasks[taskId].tSongId = songId;
    gTasks[taskId].tSourcePan = sourcePan;
    gTasks[taskId].tTargetPan = targetPan;
    gTasks[taskId].tPanIncrement = panIncrement;
    gTasks[taskId].tNumPlays = numPlays;
    gTasks[taskId].tPanStepDelay = panStepDelay;
    gTasks[taskId].tPlayDelay = playDelay;
    gTasks[taskId].tPanTimer = 0;
    gTasks[taskId].tPan = sourcePan;
    gTasks[taskId].tPlayTimer = playDelay;

    gTasks[taskId].func = SoundTask_LoopSEAdjustPanning_Step;
    gTasks[taskId].func(taskId);
}

static void SoundTask_LoopSEAdjustPanning_Step(u8 taskId)
{
    if (gTasks[taskId].tPlayTimer++ == gTasks[taskId].tPlayDelay)
    {
        gTasks[taskId].tPlayTimer = 0;
        PlaySE12WithPanning(gTasks[taskId].tSongId, gTasks[taskId].tPan);
        if (--gTasks[taskId].tNumPlays == 0)
        {
            DestroyAnimSoundTask(taskId);
            return;
        }
    }
    if (gTasks[taskId].tPanTimer++ == gTasks[taskId].tPanStepDelay)
    {
        gTasks[taskId].tPanTimer = 0;
        gTasks[taskId].tPan += gTasks[taskId].tPanIncrement;
        gTasks[taskId].tPan = KeepPanInRange(gTasks[taskId].tPan);
    }
}

#undef tSongId
#undef tSourcePan
#undef tTargetPan
#undef tPanIncrement
#undef tNumPlays
#undef tPanStepDelay
#undef tPlayDelay
#undef tPanTimer
#undef tPan
#undef tPlayTimer

void SoundTask_PlayCryHighPitch(u8 taskId)
{
    CMD_ARGS(battler);

    u16 species = 0;
    s8 pan = BattleAnimAdjustPanning(SOUND_PAN_ATTACKER);
    if (IsContest())
    {
        if (cmd->battler == ANIM_ATTACKER)
            species = gContestResources->moveAnim->species;
    // Destroying the task twice (here and at end of function)
    // results in an incorrect value for gAnimVisualTaskCount
    #ifndef BUGFIX
        else
            DestroyAnimVisualTask(taskId);
    #endif
    }
    else
    {
        u8 battler;

        // Get wanted battler.
        if (cmd->battler == ANIM_ATTACKER)
            battler = gBattleAnimAttacker;
        else if (cmd->battler == ANIM_TARGET)
            battler = gBattleAnimTarget;
        else if (cmd->battler == ANIM_ATK_PARTNER)
            battler = BATTLE_PARTNER(gBattleAnimAttacker);
        else
            battler = BATTLE_PARTNER(gBattleAnimTarget);

        // Check if battler is visible.
        if ((cmd->battler == ANIM_TARGET || cmd->battler == ANIM_DEF_PARTNER) && !IsBattlerSpriteVisible(battler))
        {
            DestroyAnimVisualTask(taskId);
            return;
        }

        if (GetBattlerSide(battler) != B_SIDE_PLAYER)
            species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
        else
            species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
    }

    if (species != SPECIES_NONE)
        PlayCry_ByMode(species, pan, CRY_MODE_HIGH_PITCH);

    DestroyAnimVisualTask(taskId);
}

#define tMode    data[0]
#define tSpecies data[1]
#define tPan     data[2]
#define tTimer   data[9]

void SoundTask_PlayDoubleCry(u8 taskId)
{
    CMD_ARGS(battler, mode);

    u16 species = 0;
    s8 pan = BattleAnimAdjustPanning(SOUND_PAN_ATTACKER);
    if (IsContest())
    {
        if (cmd->battler == ANIM_ATTACKER)
            species = gContestResources->moveAnim->species;
    // Destroying the task twice (here and at end of function)
    // results in an incorrect value for gAnimVisualTaskCount
    #ifndef BUGFIX
        else
            DestroyAnimVisualTask(taskId);
    #endif
    }
    else
    {
        u8 battler;

        // Get wanted battler.
        if (cmd->battler == ANIM_ATTACKER)
            battler = gBattleAnimAttacker;
        else if (cmd->battler == ANIM_TARGET)
            battler = gBattleAnimTarget;
        else if (cmd->battler == ANIM_ATK_PARTNER)
            battler = BATTLE_PARTNER(gBattleAnimAttacker);
        else
            battler = BATTLE_PARTNER(gBattleAnimTarget);

        // Check if battler is visible.
        if ((cmd->battler == ANIM_TARGET || cmd->battler == ANIM_DEF_PARTNER) && !IsBattlerSpriteVisible(battler))
        {
            DestroyAnimVisualTask(taskId);
            return;
        }

        if (GetBattlerSide(battler) != B_SIDE_PLAYER)
            species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
        else
            species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
    }

    gTasks[taskId].tMode = cmd->mode;
    gTasks[taskId].tSpecies = species;
    gTasks[taskId].tPan = pan;

    if (species != SPECIES_NONE)
    {
        if (cmd->mode == DOUBLE_CRY_GROWL)
            PlayCry_ByMode(species, pan, CRY_MODE_GROWL_1);
        else // DOUBLE_CRY_ROAR
            PlayCry_ByMode(species, pan, CRY_MODE_ROAR_1);

        gTasks[taskId].func = SoundTask_PlayDoubleCry_Step;
    }
    else
    {
        DestroyAnimVisualTask(taskId);
    }
}

static void SoundTask_PlayDoubleCry_Step(u8 taskId)
{
    u16 species = gTasks[taskId].tSpecies;
    s8 pan = gTasks[taskId].tPan;

    if (gTasks[taskId].tTimer < 2)
    {
        gTasks[taskId].tTimer++;
    }
    else
    {
        if (gTasks[taskId].tMode == DOUBLE_CRY_GROWL)
        {
            if (!IsCryPlaying())
            {
                PlayCry_ByMode(species, pan, CRY_MODE_GROWL_2);
                DestroyAnimVisualTask(taskId);
            }
        }
        else // DOUBLE_CRY_ROAR
        {
            if (!IsCryPlaying())
            {
                PlayCry_ByMode(species, pan, CRY_MODE_ROAR_2);
                DestroyAnimVisualTask(taskId);
            }
        }
    }
}

void SoundTask_WaitForCry(u8 taskId)
{
    if (gTasks[taskId].tTimer < 2)
    {
        gTasks[taskId].tTimer++;
    }
    else
    {
        if (!IsCryPlaying())
            DestroyAnimVisualTask(taskId);
    }
}

#undef tMode
#undef tSpecies
#undef tPan
#undef tTimer


#define tSpecies data[1]
#define tPan     data[2]
#define tState   data[9]
#define tLastCry data[10] // If it's not the last cry, don't try to restore the BGM, because another is coming

void SoundTask_PlayCryWithEcho(u8 taskId)
{
    CMD_ARGS(lastCry);

    u16 species;
    s8 pan;

    gTasks[taskId].tLastCry = cmd->lastCry;
    pan = BattleAnimAdjustPanning(SOUND_PAN_ATTACKER);

    if (IsContest())
        species = gContestResources->moveAnim->species;
    else
        species = gAnimBattlerSpecies[gBattleAnimAttacker];

    gTasks[taskId].tSpecies = species;
    gTasks[taskId].tPan = pan;

    if (species != SPECIES_NONE)
        gTasks[taskId].func = SoundTask_PlayCryWithEcho_Step;
    else
        DestroyAnimVisualTask(taskId);
}

static void SoundTask_PlayCryWithEcho_Step(u8 taskId)
{
    u16 species = gTasks[taskId].tSpecies;
    s8 pan = gTasks[taskId].tPan;

    switch (gTasks[taskId].tState)
    {
    case 0:
        StopCryAndClearCrySongs();
        gTasks[taskId].tState++;
        break;
    case 2:
        PlayCry_DuckNoRestore(species, pan, CRY_MODE_ECHO_START);
        gTasks[taskId].tState++;
        break;
    case 1:
    case 3:
    case 4:
        // Wait a few frames before checking whether the cry is still playing
        gTasks[taskId].tState++;
        break;
    case 5:
        if (!IsCryPlaying())
        {
            StopCryAndClearCrySongs();
            gTasks[taskId].tState++;
        }
        break;
    default:
        if (!gTasks[taskId].tLastCry)
            PlayCry_DuckNoRestore(species, pan, CRY_MODE_ECHO_END);
        else
            PlayCry_ByMode(species, pan, CRY_MODE_ECHO_END);
        DestroyAnimVisualTask(taskId);
        return;
    }
}

#undef tSpecies
#undef tPan
#undef tState
#undef tLastCry

void SoundTask_PlaySE1WithPanning(u8 taskId)
{
    CMD_ARGS(songId, pan);

    u16 songId = cmd->songId;
    s8 pan = BattleAnimAdjustPanning(cmd->pan);

    PlaySE1WithPanning(songId, pan);
    DestroyAnimVisualTask(taskId);
}

void SoundTask_PlaySE2WithPanning(u8 taskId)
{
    CMD_ARGS(songId, pan);

    u16 songId = cmd->songId;
    s8 pan = BattleAnimAdjustPanning(cmd->pan);

    PlaySE2WithPanning(songId, pan);
    DestroyAnimVisualTask(taskId);
}

#define tSourcePan    data[1]
#define tTargetPan    data[2]
#define tPanIncrement data[3]
#define tPanStepDelay data[5]
#define tPanTimer     data[10]
#define tPan          data[11]

// Adjusts panning and assigns it to gAnimCustomPanning. Doesnt play sound.
// Used by Confuse Ray and Will-O-Wisp (see uses of gAnimCustomPanning)
void SoundTask_AdjustPanningVar(u8 taskId)
{
    CMD_ARGS(sourcePan, targetPan, panIncrement, panStepDelay);

    s8 targetPan = cmd->targetPan;
    s8 panIncrement = cmd->panIncrement;
    u16 panStepDelay = cmd->panStepDelay;
    s8 sourcePan = BattleAnimAdjustPanning(cmd->sourcePan);

    targetPan = BattleAnimAdjustPanning(targetPan);
    panIncrement = CalculatePanIncrement(sourcePan, targetPan, panIncrement);

    gTasks[taskId].tSourcePan = sourcePan;
    gTasks[taskId].tTargetPan = targetPan;
    gTasks[taskId].tPanIncrement = panIncrement;
    gTasks[taskId].tPanStepDelay = panStepDelay;
    gTasks[taskId].tPanTimer = 0;
    gTasks[taskId].tPan = sourcePan;

    gTasks[taskId].func = SoundTask_AdjustPanningVar_Step;
    gTasks[taskId].func(taskId);
}

static void SoundTask_AdjustPanningVar_Step(u8 taskId)
{
    // These are unused, but loading them is needed to match
    s16 UNUSED pan = gTasks[taskId].tPan;
    s16 UNUSED targetPan = gTasks[taskId].tTargetPan;
    s8 UNUSED panIncrement = gTasks[taskId].tPanIncrement;

    if (gTasks[taskId].tPanTimer++ == gTasks[taskId].tPanStepDelay)
    {
        gTasks[taskId].tPanTimer = 0;
        gTasks[taskId].tPan += gTasks[taskId].tPanIncrement;
        gTasks[taskId].tPan = KeepPanInRange(gTasks[taskId].tPan);
    }
    gAnimCustomPanning = gTasks[taskId].tPan;
    if (gTasks[taskId].tPan == gTasks[taskId].tTargetPan)
        DestroyAnimVisualTask(taskId);
}

#undef tSourcePan
#undef tTargetPan
#undef tPanIncrement
#undef tPanStepDelay
#undef tPanTimer
#undef tPan
