#include "global.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "random.h"
#include "scanline_effect.h"
#include "task.h"
#include "trig.h"
#include "constants/rgb.h"

static void AnimBonemerangProjectile(struct Sprite *);
static void AnimBoneHitProjectile(struct Sprite *);
static void AnimDirtScatter(struct Sprite *);
static void AnimMudSportDirt(struct Sprite *);
static void AnimDirtPlumeParticle(struct Sprite *);
static void AnimDirtPlumeParticle_Step(struct Sprite *);
static void AnimDigDirtMound(struct Sprite *);
static void AnimBonemerangProjectile_Step(struct Sprite *);
static void AnimBonemerangProjectile_End(struct Sprite *);
static void AnimMudSportDirtRising(struct Sprite *);
static void AnimMudSportDirtFalling(struct Sprite *);
static void AnimTask_DigBounceMovement(u8);
static void AnimTask_DigEndBounceMovementSetInvisible(u8);
static void AnimTask_DigSetVisibleUnderground(u8);
static void AnimTask_DigRiseUpFromHole(u8);
static void SetDigScanlineEffect(u8, s16, s16);
static void AnimTask_ShakePlatforms(u8);
static void AnimTask_ShakeBattlers(u8);
static void SetBattlersXOffsetForShake(struct Task *);
static void WaitForFissureCompletion(u8);

static const union AffineAnimCmd sAffineAnim_Bonemerang[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 15, 1),
    AFFINEANIMCMD_JUMP(0),
};

static const union AffineAnimCmd sAffineAnim_SpinningBone[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 20, 1),
    AFFINEANIMCMD_JUMP(0),
};

static const union AffineAnimCmd *const sAffineAnims_Bonemerang[] =
{
    sAffineAnim_Bonemerang,
};

static const union AffineAnimCmd *const sAffineAnims_SpinningBone[] =
{
    sAffineAnim_SpinningBone,
};

const struct SpriteTemplate gBonemerangSpriteTemplate =
{
    .tileTag = ANIM_TAG_BONE,
    .paletteTag = ANIM_TAG_BONE,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_Bonemerang,
    .callback = AnimBonemerangProjectile,
};

const struct SpriteTemplate gSpinningBoneSpriteTemplate =
{
    .tileTag = ANIM_TAG_BONE,
    .paletteTag = ANIM_TAG_BONE,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_SpinningBone,
    .callback = AnimBoneHitProjectile,
};

const struct SpriteTemplate gSandAttackDirtSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUD_SAND,
    .paletteTag = ANIM_TAG_MUD_SAND,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDirtScatter,
};

static const union AnimCmd sAnim_MudSlapMud[] =
{
    ANIMCMD_FRAME(1, 1),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_MudSlapMud[] =
{
    sAnim_MudSlapMud,
};

const struct SpriteTemplate gMudSlapMudSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUD_SAND,
    .paletteTag = ANIM_TAG_MUD_SAND,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = sAnims_MudSlapMud,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDirtScatter,
};

const struct SpriteTemplate gMudsportMudSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUD_SAND,
    .paletteTag = ANIM_TAG_MUD_SAND,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMudSportDirt,
};

const struct SpriteTemplate gDirtPlumeSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUD_SAND,
    .paletteTag = ANIM_TAG_MUD_SAND,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDirtPlumeParticle,
};

const struct SpriteTemplate gDirtMoundSpriteTemplate =
{
    .tileTag = ANIM_TAG_DIRT_MOUND,
    .paletteTag = ANIM_TAG_DIRT_MOUND,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDigDirtMound,
};

// Moves a bone projectile towards the target mon, which moves like
// a boomerang. After hitting the target mon, it comes back to the user.
static void AnimBonemerangProjectile(struct Sprite *sprite)
{
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sTransl_Duration = 20;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sTransl_ArcAmpl = -40;
    InitAnimArcTranslation(sprite);
    sprite->callback = AnimBonemerangProjectile_Step;
}

static void AnimBonemerangProjectile_Step(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
    {
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->y2 = 0;
        sprite->x2 = 0;
        sprite->sTransl_Duration = 20;
        sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        sprite->sTransl_ArcAmpl = 40;
        InitAnimArcTranslation(sprite);
        sprite->callback = AnimBonemerangProjectile_End;
    }
}

static void AnimBonemerangProjectile_End(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
        DestroyAnimSprite(sprite);
}

// Moves a bone projectile towards the target mon, starting right next to
// the target mon.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: target x pixel offset
// arg 3: target y pixel offset
// arg 4: duration
static void AnimBoneHitProjectile(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration);

    InitSpritePosToAnimTarget(sprite, TRUE);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->targetX;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

// Moves a small dirt projectile towards the target mon.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: duration
// arg 3: target x pixel offset
// arg 4: target y pixel offset
static void AnimDirtScatter(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration);

    u8 targetXPos, targetYPos;
    s16 xOffset, yOffset;

    InitSpritePosToAnimAttacker(sprite, TRUE);

    targetXPos = GetBattlerSpriteCoord2(gBattleAnimTarget, BATTLER_COORD_X_2);
    targetYPos = GetBattlerSpriteCoord2(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);

    xOffset = Random2() & 0x1F;
    yOffset = Random2() & 0x1F;
    if (xOffset > 16)
        xOffset = 16 - xOffset;
    if (yOffset > 16)
        yOffset = 16 - yOffset;

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = targetXPos + xOffset;
    sprite->sTransl_DestY = targetYPos + yOffset;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
}

#define sDirectionX data[0] // 1 or -1
#define sMoveTimer  data[1]

// Moves a particle of dirt in the Mud Sport animation.
// The dirt can either be rising upward, or falling down.
// arg 0: 0 = dirt is rising into the air, 1 = dirt is falling down
// arg 1: initial x pixel offset
// arg 2: initial y pixel offset
static void AnimMudSportDirt(struct Sprite *sprite)
{
    CMD_ARGS(falling, x, y);

    sprite->oam.tileNum++;
    if (cmd->falling == 0)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
        sprite->sDirectionX = cmd->x > 0 ? 1 : -1;
        sprite->callback = AnimMudSportDirtRising;
    }
    else
    {
        sprite->x = cmd->x;
        sprite->y = cmd->y;
        sprite->y2 = -cmd->y;
        sprite->callback = AnimMudSportDirtFalling;
    }
}

static void AnimMudSportDirtRising(struct Sprite *sprite)
{
    if (++sprite->sMoveTimer > 1)
    {
        sprite->sMoveTimer = 0;
        sprite->x += sprite->sDirectionX;
    }

    sprite->y -= 4;
    if (sprite->y < -4)
        DestroyAnimSprite(sprite);
}

#undef sDirectionX
#undef sMoveTimer

#define sState        data[0]
#define sFlickerTimer data[1]
#define sFlickerCount data[2]

static void AnimMudSportDirtFalling(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->y2 += 4;
        if (sprite->y2 >= 0)
        {
            sprite->y2 = 0;
            sprite->sState++;
        }
        break;
    case 1:
        if (++sprite->sFlickerTimer > 0)
        {
            sprite->sFlickerTimer = 0;
            sprite->invisible ^= 1;
            if (++sprite->sFlickerCount == 10)
                DestroyAnimSprite(sprite);
        }
        break;
    }
}

#undef sState
#undef sFlickerTimer
#undef sFlickerCount

#define tState          data[0]
#define tSinIndex       data[2]
#define tDepth          data[3]
#define tTimer          data[4]
#define tOffsetY        data[5]
#define tSpriteId       data[10]
#define tBgPriorityRank data[11]
#define tBgX            data[12]
#define tBgY            data[13]
#define tScanlineTop    data[14]
#define tScanlineBottom data[15]

void AnimTask_DigDownMovement(u8 taskId)
{
    CMD_ARGS(stage);

    struct Task *task = &gTasks[taskId];

    if (cmd->stage == FALSE)
        task->func = AnimTask_DigBounceMovement;
    else
        task->func = AnimTask_DigEndBounceMovementSetInvisible;

    task->func(taskId);
}

static void AnimTask_DigBounceMovement(u8 taskId)
{
    u8 y;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        task->tBgPriorityRank = GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker);
        if (task->tBgPriorityRank == 1)
        {
            task->tBgX = gBattle_BG1_X;
            task->tBgY = gBattle_BG1_Y;
        }
        else
        {
            task->tBgX = gBattle_BG2_X;
            task->tBgY = gBattle_BG2_Y;
        }

        y = GetBattlerYCoordWithElevation(gBattleAnimAttacker);
        task->tScanlineTop = y - 32;
        task->tScanlineBottom = y + 32;
        if (task->tScanlineTop < 0)
            task->tScanlineTop = 0;

        gSprites[task->tSpriteId].invisible = TRUE;
        task->tState++;
        break;
    case 1:
        SetDigScanlineEffect(task->tBgPriorityRank, task->tScanlineTop, task->tScanlineBottom);
        task->tState++;
        break;
    case 2:
        task->tSinIndex = (task->tSinIndex + 6) & 0x7F;
        if (++task->tTimer > 2)
        {
            task->tTimer = 0;
            task->tDepth++;
        }

        task->tOffsetY = task->tDepth + (gSineTable[task->tSinIndex] >> 4);
        if (task->tBgPriorityRank == 1)
            gBattle_BG1_Y = task->tBgY - task->tOffsetY;
        else
            gBattle_BG2_Y = task->tBgY - task->tOffsetY;

        if (task->tOffsetY > 63)
        {
            task->tOffsetY = 120 - task->tScanlineTop;
            if (task->tBgPriorityRank == 1)
                gBattle_BG1_Y = task->tBgY - task->tOffsetY;
            else
                gBattle_BG2_Y = task->tBgY - task->tOffsetY;

            gSprites[task->tSpriteId].x2 = DISPLAY_WIDTH + 32 - gSprites[task->tSpriteId].x;
            task->tState++;
        }
        break;
    case 3:
        gScanlineEffect.state = 3;
        task->tState++;
        break;
    case 4:
        DestroyAnimVisualTask(taskId);
        gSprites[task->tSpriteId].invisible = TRUE;
        break;
    }
}

static void AnimTask_DigEndBounceMovementSetInvisible(u8 taskId)
{
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    gSprites[spriteId].invisible = TRUE;
    gSprites[spriteId].x2 = 0;
    gSprites[spriteId].y2 = 0;

    if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
        gBattle_BG1_Y = 0;
    else
        gBattle_BG2_Y = 0;

    DestroyAnimVisualTask(taskId);
}

void AnimTask_DigUpMovement(u8 taskId)
{
    CMD_ARGS(stage);

    struct Task *task = &gTasks[taskId];

    if (cmd->stage == FALSE)
        task->func = AnimTask_DigSetVisibleUnderground;
    else
        task->func = AnimTask_DigRiseUpFromHole;

    task->func(taskId);
}

static void AnimTask_DigSetVisibleUnderground(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        gSprites[task->tSpriteId].invisible = FALSE;
        gSprites[task->tSpriteId].x2 = 0;
        gSprites[task->tSpriteId].y2 = DISPLAY_HEIGHT - gSprites[task->tSpriteId].y;
        task->tState++;
        break;
    case 1:
        DestroyAnimVisualTask(taskId);
    }
}

static void AnimTask_DigRiseUpFromHole(u8 taskId)
{
    u8 y;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        task->tBgPriorityRank = GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker);
        if (task->tBgPriorityRank == 1)
            task->tBgX = gBattle_BG1_X;
        else
            task->tBgX = gBattle_BG2_X;

        y = GetBattlerYCoordWithElevation(gBattleAnimAttacker);
task->tScanlineTop = y - 32;
task->tScanlineBottom = y + 32;
        task->tState++;
        break;
    case 1:
        SetDigScanlineEffect(task->tBgPriorityRank, 0, task->tScanlineBottom);
        task->tState++;
        break;
    case 2:
        gSprites[task->tSpriteId].y2 = 96;
        task->tState++;
        break;
    case 3:
        gSprites[task->tSpriteId].y2 -= 8;
        if (gSprites[task->tSpriteId].y2 == 0)
        {
            gScanlineEffect.state = 3;
            task->tState++;
        }
        break;
    case 4:
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tSinIndex
#undef tDepth
#undef tTimer
#undef tOffsetY
#undef tSpriteId
#undef tBgPriorityRank
#undef tBgX
#undef tBgY
#undef tScanlineTop
#undef tScanlineBottom

static void SetDigScanlineEffect(u8 useBG1, s16 y, s16 endY)
{
    s16 bgX;
    struct ScanlineEffectParams scanlineParams;

    if (useBG1 == 1)
    {
        bgX = gBattle_BG1_X;
        scanlineParams.dmaDest = &REG_BG1HOFS;
    }
    else
    {
        bgX = gBattle_BG2_X;
        scanlineParams.dmaDest = &REG_BG2HOFS;
    }

    if (y < 0)
        y = 0;

    for (; y < endY; y++)
    {
        gScanlineEffectRegBuffers[0][y] = bgX;
        gScanlineEffectRegBuffers[1][y] = bgX;
    }

    while (y < DISPLAY_HEIGHT)
    {
        gScanlineEffectRegBuffers[0][y] = bgX + DISPLAY_WIDTH;
        gScanlineEffectRegBuffers[1][y] = bgX + DISPLAY_WIDTH;
        y++;
    }

    scanlineParams.dmaControl = SCANLINE_EFFECT_DMACNT_16BIT;
    scanlineParams.initState = 1;
    scanlineParams.unused9 = 0;
    ScanlineEffect_SetParams(scanlineParams);
}

// Moves a particle of dirt in a plume of dirt. Used in Fissure and Dig.
// arg 0: which mon (0 = attacker, 1 = target)
// arg 1: which side of mon (0 = left, 1 = right)
// arg 2: target x offset
// arg 3: target y offset
// arg 4: wave amplitude
// arg 5: duration
void AnimDirtPlumeParticle(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, rightSide, targetX, targetY, arcAmplitude, duration);

    u16 battler; // Should be u8.
    s16 xOffset;

    if (cmd->relativeTo == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    xOffset = 24;
    if (cmd->rightSide == 1)
    {
        xOffset *= -1;
        cmd->targetX *= -1;
    }

    sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2) + xOffset;
    sprite->y = GetBattlerYCoordWithElevation(battler) + 30;
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = sprite->x + cmd->targetX;
    sprite->sTransl_DestY = sprite->y + cmd->targetY;
    sprite->sTransl_ArcAmpl = cmd->arcAmplitude;
    InitAnimArcTranslation(sprite);
    sprite->callback = AnimDirtPlumeParticle_Step;
}

static void AnimDirtPlumeParticle_Step(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
        DestroyAnimSprite(sprite);
}

// Displays the dirt mound seen in the move Dig for set duration.
// The dirt mound image is too large for a single sprite, so two
// sprites are lined up next to each other.
// arg 0: which mon (0 = attacker, 1 = target)
// arg 1: oam tile num (0 = left half of image, 1 = right half of image)
// arg 2: duration
static void AnimDigDirtMound(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, rightHalf, duration);

    u8 battler;

    if (cmd->relativeTo == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X) - 16 + (cmd->rightHalf * 32);
    sprite->y = GetBattlerYCoordWithElevation(battler) + 32;
    sprite->oam.tileNum += cmd->rightHalf * 8;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->sWait_Duration = cmd->duration;
    sprite->callback = WaitAnimForDuration;
}


#define tState               data[0]
#define tDelay               data[1]
#define tTimer               data[2]
#define tMaxTime             data[3]
#define tbattlerSpriteIds(i) data[9 + (i)]
#define tNumBattlers         data[13] // AnimTask_ShakeBattlers
#define tInitialX            data[13] // AnimTask_ShakePlatforms
#define tHorizOffset         data[14]
#define tInitHorizOffset     data[15]

// Shakes battler(s) or the battle platforms back and forth horizontally. Used by e.g. Earthquake, Eruption
// arg0: What to shake. 0-3 for any specific battler, MAX_BATTLERS_COUNT for all battlers, MAX_BATTLERS_COUNT + 1 for the platforms
// arg1: Shake intensity, used to calculate horizontal pixel offset (if 0, use move power instead)
// arg2: Length of time to shake for
void AnimTask_HorizontalShake(u8 taskId)
{
    CMD_ARGS(battlerSelector, intensity, duration);

    struct Task *task = &gTasks[taskId];

    task->tInitHorizOffset = 3 + (cmd->intensity ? cmd->intensity : gAnimMovePower / 10);
    task->tHorizOffset = task->tInitHorizOffset;
    task->tMaxTime = cmd->duration;
    switch (cmd->battlerSelector)
    {
    case MAX_BATTLERS_COUNT + 1: // Shake platforms
        task->tInitialX = gBattle_BG3_X;
        task->func = AnimTask_ShakePlatforms;
        break;
    case MAX_BATTLERS_COUNT: // Shake all battlers
    {
        u16 i;

        task->tNumBattlers = 0;
        for (i = 0; i < MAX_BATTLERS_COUNT; i++)
        {
            if (IsBattlerSpriteVisible(i))
            {
                task->tbattlerSpriteIds(task->tNumBattlers) = gBattlerSpriteIds[i];
                task->tNumBattlers++;
            }
        }
        task->func = AnimTask_ShakeBattlers;
        break;
    }
    default: // Shake specific battler
        task->tbattlerSpriteIds(0) = GetAnimBattlerSpriteId(cmd->battlerSelector);
        if (task->tbattlerSpriteIds(0) == SPRITE_NONE)
        {
            DestroyAnimVisualTask(taskId);
            return;
        }
        task->tNumBattlers = 1;
        task->func = AnimTask_ShakeBattlers;
        break;
    }
}

static void AnimTask_ShakePlatforms(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (++task->tDelay > 1)
        {
            task->tDelay = 0;
            if ((task->tTimer & 1) == 0)
                gBattle_BG3_X = task->tInitialX + task->tInitHorizOffset;
            else
                gBattle_BG3_X = task->tInitialX - task->tInitHorizOffset;

            if (++task->tTimer == task->tMaxTime)
            {
                task->tTimer = 0;
                task->tHorizOffset--;
                task->tState++;
            }
        }
        break;
    case 1:
        if (++task->tDelay > 1)
        {
            task->tDelay = 0;
            if ((task->tTimer & 1) == 0)
                gBattle_BG3_X = task->tInitialX + task->tHorizOffset;
            else
                gBattle_BG3_X = task->tInitialX - task->tHorizOffset;

            if (++task->tTimer == 4)
            {
                task->tTimer = 0;
                if (--task->tHorizOffset == 0)
                    task->tState++;
            }
        }
        break;
    case 2:
        gBattle_BG3_X = task->tInitialX;
        DestroyAnimVisualTask(taskId);
        break;
    }
}

static void AnimTask_ShakeBattlers(u8 taskId)
{
    u16 i;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (++task->tDelay > 1)
        {
            task->tDelay = 0;
            SetBattlersXOffsetForShake(task);
            if (++task->tTimer == task->tMaxTime)
            {
                task->tTimer = 0;
                task->tHorizOffset--;
                task->tState++;
            }
        }
        break;
    case 1:
        if (++task->tDelay > 1)
        {
            task->tDelay = 0;
            SetBattlersXOffsetForShake(task);
            if (++task->tTimer == 4)
            {
                task->tTimer = 0;
                if (--task->tHorizOffset == 0)
                    task->tState++;
            }
        }
        break;
    case 2:
        for (i = 0; i < task->tNumBattlers; i++)
            gSprites[task->tbattlerSpriteIds(i)].x2 = 0;

        DestroyAnimVisualTask(taskId);
        break;
    }
}

static void SetBattlersXOffsetForShake(struct Task *task)
{
    u16 i;
    s16 xOffset;

    if ((task->tTimer & 1) == 0)
        xOffset = (task->tHorizOffset / 2) + (task->tHorizOffset & 1);
    else
        xOffset = -(task->tHorizOffset / 2);

    for (i = 0; i < task->tNumBattlers; i++)
    {
        gSprites[task->tbattlerSpriteIds(i)].x2 = xOffset;
    }
}

#undef tState
#undef tDelay
#undef tTimer
#undef tMaxTime
#undef tbattlerSpriteIds
#undef tNumBattlers
#undef tInitialX
#undef tHorizOffset
#undef tInitHorizOffset

void AnimTask_IsPowerOver99(u8 taskId)
{
#ifdef UBFIX
    gBattleAnimArgs[ARG_RET_ID] = gAnimMovePower > 99;
#else
    gBattleAnimArgs[15] = gAnimMovePower > 99;
#endif
    DestroyAnimVisualTask(taskId);
}

#define tBgX      data[1]
#define tBgY      data[2]
#define tEndValue data[3]

void AnimTask_PositionFissureBgOnBattler(u8 taskId)
{
    CMD_ARGS(battler, taskPriority, endValue);

    struct Task *newTask;
    u8 battler = (cmd->battler & ANIM_TARGET) ? gBattleAnimTarget : gBattleAnimAttacker;

    if (cmd->battler > ANIM_TARGET)
        battler = BATTLE_PARTNER(battler);

    newTask = &gTasks[CreateTask(WaitForFissureCompletion, cmd->taskPriority)];
    newTask->tBgX = (32 - GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2)) & 0x1FF;
    newTask->tBgY = (64 - GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET)) & 0xFF;
    gBattle_BG3_X = newTask->tBgX;
    gBattle_BG3_Y = newTask->tBgY;
    newTask->tEndValue = cmd->endValue;
    DestroyAnimVisualTask(taskId);
}

static void WaitForFissureCompletion(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    // Holds the BG3 offsets until gBattleAnimArgs[7]
    // is set to a special terminator value.
    if (gBattleAnimArgs[7] == task->tEndValue)
    {
        gBattle_BG3_X = 0;
        gBattle_BG3_Y = 0;
        DestroyTask(taskId);
    }
    else
    {
        gBattle_BG3_X = task->tBgX;
        gBattle_BG3_Y = task->tBgY;
    }
}

#undef tBgX
#undef tBgY
#undef tEndValue
