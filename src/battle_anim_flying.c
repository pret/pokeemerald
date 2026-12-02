#include "global.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "palette.h"
#include "trig.h"
#include "constants/battle_anim.h"
#include "constants/rgb.h"
#include "random.h"

extern const struct SpriteTemplate gFlashingHitSplatSpriteTemplate;

static void AnimEllipticalGust(struct Sprite *);
static void AnimEllipticalGust_Step(struct Sprite *);
static void AnimGustToTarget(struct Sprite *);
static void AnimGustToTarget_Step(struct Sprite *);
static void AnimAirWaveCrescent(struct Sprite *);
static void AnimFlyBallUp(struct Sprite *);
static void AnimFlyBallUp_Step(struct Sprite *);
static void AnimFlyBallAttack(struct Sprite *);
static void AnimFlyBallAttack_Step(struct Sprite *);
static void AnimFallingFeather(struct Sprite *);
static void AnimFallingFeather_Step(struct Sprite *);
static void AnimWhirlwindLine_Step(struct Sprite *);
static void AnimUnusedBubbleThrow(struct Sprite *);
static void AnimWhirlwindLine(struct Sprite *);
static void AnimBounceBallShrink(struct Sprite *);
static void AnimBounceBallLand(struct Sprite *);
static void AnimDiveBall(struct Sprite *);
static void AnimDiveBall_Step1(struct Sprite *);
static void AnimDiveBall_Step2(struct Sprite *);
static void AnimDiveWaterSplash(struct Sprite *);
static void AnimSprayWaterDroplet(struct Sprite *);
static void AnimSprayWaterDroplet_Step(struct Sprite *);
static void AnimUnusedFlashingLight(struct Sprite *);
static void AnimUnusedFlashingLight_Step(struct Sprite *);
static void AnimSkyAttackBird(struct Sprite *);
static void AnimSkyAttackBird_Step(struct Sprite *);
static void AnimTask_AnimateGustTornadoPalette_Step(u8);


const struct SpriteTemplate gEllipticalGustSpriteTemplate =
{
    .tileTag = ANIM_TAG_GUST,
    .paletteTag = ANIM_TAG_GUST,
    .oam = &gOamData_AffineOff_ObjNormal_32x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimEllipticalGust,
};

static const union AffineAnimCmd sAffineAnim_GustToTarget[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0xA, 0x0, 0, 24),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_GustToTarget[] =
{
    sAffineAnim_GustToTarget,
};

const struct SpriteTemplate gGustToTargetSpriteTemplate =
{
    .tileTag = ANIM_TAG_GUST,
    .paletteTag = ANIM_TAG_GUST,
    .oam = &gOamData_AffineNormal_ObjNormal_32x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_GustToTarget,
    .callback = AnimGustToTarget,
};

static const union AnimCmd sAffineAnim_AirWaveCrescent[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(0, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 3, .vFlip = TRUE),
    ANIMCMD_FRAME(0, 3, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAffineAnims_AirWaveCrescent[] =
{
    sAffineAnim_AirWaveCrescent,
};

const struct SpriteTemplate gAirWaveCrescentSpriteTemplate =
{
    .tileTag = ANIM_TAG_AIR_WAVE_2,
    .paletteTag = ANIM_TAG_AIR_WAVE_2,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = sAffineAnims_AirWaveCrescent,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimAirWaveCrescent,
};

static const union AffineAnimCmd sAffineAnim_FlyBallUp[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x28, 0x0, 0, 6),
    AFFINEANIMCMD_FRAME(0x0, 0xFFE0, 0, 5),
    AFFINEANIMCMD_FRAME(0xFFF0, 0x20, 0, 10),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_FlyBallUp[] =
{
    sAffineAnim_FlyBallUp,
};

static const union AffineAnimCmd sAffineAnim_FlyBallAttack_0[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 50, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_FlyBallAttack_1[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, -40, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_FlyBallAttack[] =
{
    sAffineAnim_FlyBallAttack_0,
    sAffineAnim_FlyBallAttack_1,
};

const struct SpriteTemplate gFlyBallUpSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROUND_SHADOW,
    .paletteTag = ANIM_TAG_ROUND_SHADOW,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_FlyBallUp,
    .callback = AnimFlyBallUp,
};

const struct SpriteTemplate gFlyBallAttackSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROUND_SHADOW,
    .paletteTag = ANIM_TAG_ROUND_SHADOW,
    .oam = &gOamData_AffineNormal_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_FlyBallAttack,
    .callback = AnimFlyBallAttack,
};

static const union AnimCmd sAnim_FallingFeather_0[] =
{
    ANIMCMD_FRAME(0, 0),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_FallingFeather_1[] =
{
    ANIMCMD_FRAME(16, 0, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_FallingFeather[] =
{
    sAnim_FallingFeather_0,
    sAnim_FallingFeather_1,
};

const struct SpriteTemplate gFallingFeatherSpriteTemplate =
{
    .tileTag = ANIM_TAG_WHITE_FEATHER,
    .paletteTag = ANIM_TAG_WHITE_FEATHER,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = sAnims_FallingFeather,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFallingFeather,
};

// Unused
static const struct SpriteTemplate sUnusedBubbleThrowSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_BUBBLES,
    .paletteTag = ANIM_TAG_SMALL_BUBBLES,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimUnusedBubbleThrow,
};

static const union AnimCmd sAnim_WhirlwindLines[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_FRAME(8, 1),
    ANIMCMD_FRAME(16, 1),
    ANIMCMD_FRAME(8, 1, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 1, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_WhirlwindLines[] =
{
    sAnim_WhirlwindLines,
};

const struct SpriteTemplate gWhirlwindLineSpriteTemplate =
{
    .tileTag = ANIM_TAG_WHIRLWIND_LINES,
    .paletteTag = ANIM_TAG_WHIRLWIND_LINES,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = sAnims_WhirlwindLines,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimWhirlwindLine,
};

static const union AffineAnimCmd sAffineAnim_BounceBallShrink[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x28, 0x0, 0, 6),
    AFFINEANIMCMD_FRAME(0x0, 0xFFE0, 0, 5),
    AFFINEANIMCMD_FRAME(0xFFEC, 0x0, 0, 7),
    AFFINEANIMCMD_FRAME(0xFFEC, 0xFFEC, 0, 5),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_BounceBallShrink[] =
{
    sAffineAnim_BounceBallShrink,
};

const struct SpriteTemplate gBounceBallShrinkSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROUND_SHADOW,
    .paletteTag = ANIM_TAG_ROUND_SHADOW,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_BounceBallShrink,
    .callback = AnimBounceBallShrink,
};

static const union AffineAnimCmd sAffineAnim_BounceBallLand[] =
{
    AFFINEANIMCMD_FRAME(0xA0, 0x100, 0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_BounceBallLand[] =
{
    sAffineAnim_BounceBallLand,
};

const struct SpriteTemplate gBounceBallLandSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROUND_SHADOW,
    .paletteTag = ANIM_TAG_ROUND_SHADOW,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_BounceBallLand,
    .callback = AnimBounceBallLand,
};

static const union AffineAnimCmd sAffineAnim_DiveBall[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x28, 0x0, 0, 6),
    AFFINEANIMCMD_FRAME(0x0, 0xFFE0, 0, 5),
    AFFINEANIMCMD_FRAME(0xFFF0, 0x20, 0, 10),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_DiveBall[] =
{
    sAffineAnim_DiveBall,
};

const struct SpriteTemplate gDiveBallSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROUND_SHADOW,
    .paletteTag = ANIM_TAG_ROUND_SHADOW,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_DiveBall,
    .callback = AnimDiveBall,
};

static const union AffineAnimCmd sAnim_Unused[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x0, 0, 0),
    AFFINEANIMCMD_FRAME(0x0, 0x20, 0, 12),
    AFFINEANIMCMD_FRAME(0x0, 0xFFE0, 0, 11),
    AFFINEANIMCMD_END,
};

// Unused
static const union AffineAnimCmd *const sAnims_Unused[] =
{
    sAnim_Unused,
};

const struct SpriteTemplate gDiveWaterSplashSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPLASH,
    .paletteTag = ANIM_TAG_SPLASH,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDiveWaterSplash,
};

const struct SpriteTemplate gSprayWaterDropletSpriteTemplate =
{
    .tileTag = ANIM_TAG_SWEAT_BEAD,
    .paletteTag = ANIM_TAG_SWEAT_BEAD,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSprayWaterDroplet,
};

// Unused
static const struct SpriteTemplate sUnusedFlashingLightSpriteTemplate =
{
    .tileTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .paletteTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .oam = &gOamData_AffineOff_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimUnusedFlashingLight,
};

const struct SpriteTemplate gSkyAttackBirdSpriteTemplate =
{
    .tileTag = ANIM_TAG_BIRD,
    .paletteTag = ANIM_TAG_BIRD,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSkyAttackBird,
};


#define sTimer data[0]
#define sAngle data[1]

static void AnimEllipticalGust(struct Sprite *sprite)
{
    InitSpritePosToAnimTarget(sprite, FALSE);
    sprite->y += 20;
    sprite->sAngle = 191;
    sprite->callback = AnimEllipticalGust_Step;
    sprite->callback(sprite);
}

static void AnimEllipticalGust_Step(struct Sprite *sprite)
{
    sprite->x2 = Sin(sprite->sAngle, 32);
    sprite->y2 = Cos(sprite->sAngle, 8);
    sprite->sAngle += 5;
    sprite->sAngle &= 0xFF;
    if (++sprite->sTimer == 71)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sAngle

#define tDuration   data[0]
#define tStepDelay  data[1]
#define tPaletteNum data[2]
#define tTimer      data[10]

// Animates the palette on the gust tornado to make it look like its spinning
void AnimTask_AnimateGustTornadoPalette(u8 taskId)
{
    CMD_ARGS(stepDelay, duration);

    gTasks[taskId].tDuration = cmd->duration;
    gTasks[taskId].tStepDelay = cmd->stepDelay;
    gTasks[taskId].tPaletteNum = IndexOfSpritePaletteTag(ANIM_TAG_GUST);
    gTasks[taskId].func = AnimTask_AnimateGustTornadoPalette_Step;
}

static void AnimTask_AnimateGustTornadoPalette_Step(u8 taskId)
{
    u8 data2;
    u16 temp;
    int i, base;

    if (gTasks[taskId].tTimer++ == gTasks[taskId].tStepDelay)
    {
        gTasks[taskId].tTimer = 0;
        data2 = gTasks[taskId].tPaletteNum;
        temp = gPlttBufferFaded[OBJ_PLTT_ID(data2) + 8];
        i = 7;
        base = PLTT_ID(data2);

        for (; i > 0; i--)
        {
            gPlttBufferFaded[base + OBJ_PLTT_OFFSET + 1 + i] = gPlttBufferFaded[base + OBJ_PLTT_OFFSET + i];
        }

        gPlttBufferFaded[base + OBJ_PLTT_OFFSET + 1] = temp;
    }

    if (--gTasks[taskId].tDuration == 0)
        DestroyAnimVisualTask(taskId);
}

#undef tDuration
#undef tStepDelay
#undef tPaletteNum
#undef tTimer

static void AnimGustToTarget(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->targetX;
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    InitAnimLinearTranslation(sprite);
    sprite->callback = RunStoredCallbackWhenAffineAnimEnds;
    StoreSpriteCallbackInData6(sprite, AnimGustToTarget_Step);
}

static void AnimGustToTarget_Step(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
        DestroyAnimSprite(sprite);
}

static void AnimAirWaveCrescent(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration, animFrame, targetBoth);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        cmd->x = -cmd->x;
        cmd->y = -cmd->y;
        cmd->targetX = -cmd->targetX;
        cmd->targetY = -cmd->targetY;
    }

    if (IsContest())
    {
        cmd->y = -cmd->y;
        cmd->targetY = -cmd->targetY;
    }

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->x += cmd->x;
    sprite->y += cmd->y;
    sprite->sTransl_Duration = cmd->duration;

    if (cmd->targetBoth == 0)
    {
        sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    }
    else
    {
        SetAverageBattlerPositions(gBattleAnimTarget, TRUE, &sprite->sTransl_DestX, &sprite->sTransl_DestY);
    }

    sprite->sTransl_DestX = sprite->sTransl_DestX + cmd->targetX;
    sprite->sTransl_DestY = sprite->sTransl_DestY + cmd->targetY;
    sprite->callback = StartAnimLinearTranslation;

    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    SeekSpriteAnim(sprite, cmd->animFrame);
}

#define sDelay data[0]
#define sAccel data[1]
#define sSpeed data[2] // 8 bits of fraction

static void AnimFlyBallUp(struct Sprite *sprite)
{
    CMD_ARGS(x, y, delay, accel);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sDelay = cmd->delay;
    sprite->sAccel = cmd->accel;
    sprite->callback = AnimFlyBallUp_Step;
    gSprites[GetAnimBattlerSpriteId(ANIM_ATTACKER)].invisible = TRUE;
}

static void AnimFlyBallUp_Step(struct Sprite *sprite)
{
    if (sprite->sDelay > 0)
    {
        sprite->sDelay--;
    }
    else
    {
        sprite->sSpeed += sprite->sAccel;
        sprite->y2 -= (sprite->sSpeed >> 8);
    }

    if (sprite->y + sprite->y2 < -32)
        DestroyAnimSprite(sprite);
}

#undef sDelay
#undef sAccel
#undef sSpeed

static void AnimFlyBallAttack(struct Sprite *sprite)
{
    CMD_ARGS(duration);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        sprite->x = DISPLAY_WIDTH + 32;
        sprite->y = -32;
        StartSpriteAffineAnim(sprite, 1);
    }
    else
    {
        sprite->x = -32;
        sprite->y = -32;
    }

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);

    InitAnimLinearTranslation(sprite);
    sprite->callback = AnimFlyBallAttack_Step;
}

static void AnimFlyBallAttack_Step(struct Sprite *sprite)
{
    sprite->sTransl_Duration = 1;
    AnimTranslateLinear(sprite);
    if (((u16)sprite->sTransl_X >> 8) > 200)
    {
        sprite->x += sprite->x2;
        sprite->x2 = 0;
        sprite->sTransl_X &= 0xFF;
    }

    if (sprite->x + sprite->x2 < -32
     || sprite->x + sprite->x2 > DISPLAY_WIDTH + 32
     || sprite->y + sprite->y2 > DISPLAY_HEIGHT)
    {
        gSprites[GetAnimBattlerSpriteId(ANIM_ATTACKER)].invisible = FALSE;
        DestroyAnimSprite(sprite);
    }
}

void DestroyAnimSpriteAfterTimer(struct Sprite *sprite)
{
    if (sprite->sWait_Duration-- <= 0)
    {
        if (sprite->oam.affineMode & ST_OAM_AFFINE_ON_MASK)
        {
            FreeOamMatrix(sprite->oam.matrixNum);
            sprite->oam.affineMode = ST_OAM_AFFINE_OFF;
        }

        DestroySprite(sprite);
        gAnimVisualTaskCount--;
    }
}

struct FeatherDanceData
{
    u16 waiting:1;
    u16 swayAmplitudeIndex:1;
    u16 adjustPriorityOnFlip:1;
    u16 flipPending:1;
    u16 previousQuadrant:4;
    u16 waitTimer:8;
    u16 swayPhase;
    s16 swayRate; // The high bit selects decreasing phase.
    u16 fallSpeed;
    u16 yFixed; // Screen Y with eight fractional bits.
    u16 baseRotation;
    u8 swayAmplitudes[2];
    u16 inFront:1;
    u16 stopY:15;
};

#define START_FEATHER_WAIT(data)                \
{                                               \
    (data)->waiting = 1;                        \
    (data)->waitTimer = 0;                      \
}

// Flip the feather to face its new direction of travel
#define FLIP_FEATHER(sprite)                    \
{                                               \
    (sprite)->hFlip ^= 1;                       \
    (sprite)->animNum = (sprite)->hFlip;        \
    (sprite)->animBeginning = TRUE;             \
    (sprite)->animEnded = FALSE;                \
}

// Move the feather in front of or behind the battler as it sways past
#define SWAP_FEATHER_PRIORITY(sprite, data)     \
{                                               \
    if ((data)->adjustPriorityOnFlip)           \
    {                                           \
        if (!IsContest())                       \
        {                                       \
            if (!(data)->inFront)               \
            {                                   \
                (sprite)->oam.priority--;       \
                (data)->inFront ^= 1;           \
            }                                   \
            else                                \
            {                                   \
                (sprite)->oam.priority++;       \
                (data)->inFront ^= 1;           \
            }                                   \
        }                                       \
        else                                    \
        {                                       \
            if (!(data)->inFront)               \
            {                                   \
                (sprite)->subpriority -= 12;    \
                (data)->inFront ^= 1;           \
            }                                   \
            else                                \
            {                                   \
                (sprite)->subpriority += 12;    \
                (data)->inFront ^= 1;           \
            }                                   \
        }                                       \
    }                                           \
}

static void AnimFallingFeather(struct Sprite *sprite)
{
    CMD_ARGS(x, y, phaseAndRotation, swayRate, fallSpeed, swayAmplitudes, stopY, flags);

    u8 battler, matrixNum, sinIndex;
    s16 spriteCoord;
    struct FeatherDanceData *data = (struct FeatherDanceData *)sprite->data;

    if (cmd->flags & 0x100)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    if (GetBattlerSide(battler) == B_SIDE_PLAYER)
        cmd->x = -cmd->x;
    sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X) + cmd->x;

    // spriteCoord is reused below for the sine of the rotation
    spriteCoord = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y);
    sprite->y = spriteCoord + cmd->y;
    data->yFixed = sprite->y << 8;
    data->stopY = spriteCoord + cmd->stopY;

    data->adjustPriorityOnFlip = 1;
    data->swayPhase = cmd->phaseAndRotation & 0xFF;
    data->baseRotation = (u16)cmd->phaseAndRotation >> 8;
    data->swayRate = cmd->swayRate;
    data->fallSpeed = cmd->fallSpeed;
    *(u16 *)(data->swayAmplitudes) = cmd->swayAmplitudes;

    if (data->swayPhase >= 64 && data->swayPhase < 192)
    {
        if (!IsContest())
            sprite->oam.priority = GetBattlerSpriteBGPriority(battler) + 1;
        else
            sprite->oam.priority = GetBattlerSpriteBGPriority(battler);
        data->inFront = 0;
        if (!(data->swayRate & 0x8000))
            FLIP_FEATHER(sprite);
    }
    else
    {
        sprite->oam.priority = GetBattlerSpriteBGPriority(battler);
        data->inFront = 1;
        if (data->swayRate & 0x8000)
            FLIP_FEATHER(sprite);
    }

    data->previousQuadrant = data->swayPhase / 64;
    sprite->x2 = (gSineTable[data->swayPhase] * (s32)data->swayAmplitudes[0]) >> 8;

    matrixNum = sprite->oam.matrixNum;
    sinIndex = ((-sprite->x2 >> 1) + data->baseRotation) & 0xFF;
    spriteCoord = gSineTable[sinIndex];
    gOamMatrices[matrixNum].a = gOamMatrices[matrixNum].d = gSineTable[sinIndex + 64];
    gOamMatrices[matrixNum].b = spriteCoord;
    gOamMatrices[matrixNum].c = -spriteCoord;

    sprite->callback = AnimFallingFeather_Step;
}

static void AnimFallingFeather_Step(struct Sprite *sprite)
{
    u8 matrixNum = 0, sinIndex = 0;
    s16 sinVal = 0;
    struct FeatherDanceData *data = (struct FeatherDanceData *)sprite->data;
    if (data->waiting)
    {
        if (data->waitTimer-- > 0)
            return;
        data->waiting = 0;
        data->waitTimer = 0;
        return;
    }
    switch (data->swayPhase / 64)
    {
    case 0:
        if ((u8)data->previousQuadrant == 1) // casts to u8 here are necessary for matching
        {
            data->flipPending = 1;
            START_FEATHER_WAIT(data);
        }
        else if ((u8)data->previousQuadrant == 3)
        {
            data->swayAmplitudeIndex ^= 1;
            START_FEATHER_WAIT(data);
        }
        else if (data->flipPending)
        {
            FLIP_FEATHER(sprite);
            SWAP_FEATHER_PRIORITY(sprite, data);
            data->flipPending = 0;
        }
        data->previousQuadrant = 0;
        break;
    case 1:
        if ((u8)data->previousQuadrant == 0)
        {
            data->flipPending = 1;
            START_FEATHER_WAIT(data);
        }
        else if ((u8)data->previousQuadrant == 2)
        {
            START_FEATHER_WAIT(data);
        }
        else if (data->flipPending)
        {
            FLIP_FEATHER(sprite);
            SWAP_FEATHER_PRIORITY(sprite, data);
            data->flipPending = 0;
        }
        data->previousQuadrant = 1;
        break;
    case 2:
        if ((u8)data->previousQuadrant == 3)
        {
            data->flipPending = 1;
            START_FEATHER_WAIT(data);
        }
        else if ((u8)data->previousQuadrant == 1)
        {
            START_FEATHER_WAIT(data);
        }
        else if (data->flipPending)
        {
            FLIP_FEATHER(sprite);
            SWAP_FEATHER_PRIORITY(sprite, data);
            data->flipPending = 0;
        }
        data->previousQuadrant = 2;
        break;
    case 3:
        if ((u8)data->previousQuadrant == 2)
        {
            data->flipPending = 1;
        }
        else if ((u8)data->previousQuadrant == 0)
        {
            data->swayAmplitudeIndex ^= 1;
            START_FEATHER_WAIT(data);
        }
        else if (data->flipPending)
        {
            FLIP_FEATHER(sprite);
            SWAP_FEATHER_PRIORITY(sprite, data);
            data->flipPending = 0;
        }
        data->previousQuadrant = 3;
        break;
    }
    sprite->x2 = ((s32)data->swayAmplitudes[data->swayAmplitudeIndex] * gSineTable[data->swayPhase]) >> 8;
    matrixNum = sprite->oam.matrixNum;
    sinIndex = (-sprite->x2 >> 1) + data->baseRotation;
    sinVal = gSineTable[sinIndex];
    gOamMatrices[matrixNum].a = gOamMatrices[matrixNum].d = gSineTable[sinIndex + 64];
    gOamMatrices[matrixNum].b = sinVal;
    gOamMatrices[matrixNum].c = -sinVal;
    data->yFixed += data->fallSpeed;
    sprite->y = (s16)(data->yFixed >> 8);
    if (data->swayRate & 0x8000)
        data->swayPhase = (data->swayPhase - (data->swayRate & 0x7FFF)) & 0xFF;
    else
        data->swayPhase = (data->swayPhase + (data->swayRate & 0x7FFF)) & 0xFF;
    if (sprite->y + sprite->y2 < data->stopY)
        return;
    sprite->sWait_Duration = 0;
    sprite->callback = DestroyAnimSpriteAfterTimer;
}

static void AnimUnusedBubbleThrow(struct Sprite *sprite)
{
    sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimTarget);
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->callback = TranslateAnimSpriteToTargetMonLocation;
}

#define sAnimTimer data[0]
#define sSpeedX    data[1] // 8 bits of fraction
#define sDuration  data[7]

static void AnimWhirlwindLine(struct Sprite *sprite)
{
    CMD_ARGS(x, y, relativeTo, duration, animFrame);

    u16 offset;
    u8 mult;

    if (cmd->relativeTo == ANIM_ATTACKER)
        InitSpritePosToAnimAttacker(sprite, FALSE);
    else
        InitSpritePosToAnimTarget(sprite, FALSE);

    if ((cmd->relativeTo == ANIM_ATTACKER && GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        || (cmd->relativeTo == ANIM_TARGET && GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER))
    {
        sprite->x += 8;
    }

    SeekSpriteAnim(sprite, cmd->animFrame);
    sprite->x -= 32;
    sprite->sSpeedX = 0x0ccc;

    offset = cmd->animFrame;
    mult = 12;
    sprite->x2 += mult * offset;
    sprite->sAnimTimer = offset;
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimWhirlwindLine_Step;
}

static void AnimWhirlwindLine_Step(struct Sprite *sprite)
{
    sprite->x2 += sprite->sSpeedX >> 8;

    if (++sprite->sAnimTimer == 6)
    {
        sprite->sAnimTimer = 0;
        sprite->x2 = 0;
        StartSpriteAnim(sprite, 0);
    }

    if (--sprite->sDuration == -1)
        DestroyAnimSprite(sprite);
}

#undef sAnimTimer
#undef sSpeedX
#undef sDuration

#define tAngle data[0]

void AnimTask_DrillPeckHitSplats(u8 task)
{
    if (!(gTasks[task].tAngle % 32))
    {
        gAnimVisualTaskCount++;

        gBattleAnimArgs[0] = Sin(gTasks[task].tAngle, -13);
        gBattleAnimArgs[1] = Cos(gTasks[task].tAngle, -13);
        gBattleAnimArgs[2] = 1;
        gBattleAnimArgs[3] = 3;

        CreateSpriteAndAnimate(&gFlashingHitSplatSpriteTemplate,
                               GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2),
                               GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET),
                               3);
    }

    gTasks[task].tAngle += 8;

    if (gTasks[task].tAngle > 255)
        DestroyAnimVisualTask(task);
}

#undef tAngle

#define sState data[0]

static void AnimBounceBallShrink(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        InitSpritePosToAnimAttacker(sprite, TRUE);
        gSprites[GetAnimBattlerSpriteId(ANIM_ATTACKER)].invisible = TRUE;
        ++sprite->sState;
        break;
    case 1:
        if (sprite->affineAnimEnded)
            DestroyAnimSprite(sprite);
        break;
    }
}

static void AnimBounceBallLand(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
        sprite->y2 = -sprite->y - 32;
        sprite->sState++;
        break;
    case 1:
        sprite->y2 += 10;
        if (sprite->y2 >= 0)
            ++sprite->sState;
        break;
    case 2:
        sprite->y2 -= 10;
        if (sprite->y + sprite->y2 < -32)
        {
            gSprites[GetAnimBattlerSpriteId(ANIM_ATTACKER)].invisible = FALSE;
            DestroyAnimSprite(sprite);
        }
        break;
    }
}

#undef sState

#define sDelay data[0]
#define sAccel data[1]
#define sSpeed data[2] // 8 bits of fraction
#define sTimer data[3]

static void AnimDiveBall(struct Sprite *sprite)
{
    CMD_ARGS(x, y, delay, accel);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sDelay = cmd->delay;
    sprite->sAccel = cmd->accel;
    sprite->callback = AnimDiveBall_Step1;
    gSprites[GetAnimBattlerSpriteId(ANIM_ATTACKER)].invisible = TRUE;
}

void AnimDiveBall_Step1(struct Sprite *sprite)
{
    if (sprite->sDelay > 0)
    {
        sprite->sDelay--;
    }
    else if (sprite->y + sprite->y2 > -32)
    {
        sprite->sSpeed += sprite->sAccel;
        sprite->y2 -= (sprite->sSpeed >> 8);
    }
    else
    {
        sprite->invisible = TRUE;
        if (sprite->sTimer++ > 20)
            sprite->callback = AnimDiveBall_Step2;
    }
}

static void AnimDiveBall_Step2(struct Sprite *sprite)
{
    sprite->y2 += sprite->sSpeed >> 8;

    if (sprite->y + sprite->y2 > -32)
        sprite->invisible = FALSE;

    if (sprite->y2 > 0)
        DestroyAnimSprite(sprite);
}

#undef sDelay
#undef sAccel
#undef sSpeed
#undef sTimer

#define sState  data[0]
#define sScaleY data[1]
#define sTimer  data[2]

static void AnimDiveWaterSplash(struct Sprite *sprite)
{
    CMD_ARGS(onTarget);

    u32 matrixNum;
    int t1, t2;

    switch (sprite->sState)
    {
    case 0:
        if (!cmd->onTarget)
        {
            sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
            sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
        }
        else
        {
            sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
            sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
        }

        sprite->sScaleY = 0x200;

        TrySetSpriteRotScale(sprite, FALSE, 0x100, sprite->sScaleY, 0);
        sprite->sState++;
        break;
    case 1:
        if (sprite->sTimer <= 11)
            sprite->sScaleY -= 40;
        else
            sprite->sScaleY += 40;

        sprite->sTimer++;

        TrySetSpriteRotScale(sprite, FALSE, 0x100, sprite->sScaleY, 0);

        matrixNum = sprite->oam.matrixNum;

        t1 = 0x3D00;
        t2 = t1 / gOamMatrices[matrixNum].d + 1;

        if (t2 > 128)
            t2 = 128;

        t2 = (64 - t2) / 2;
        sprite->y2 = t2;

        if (sprite->sTimer == 24)
        {
            ResetSpriteRotScale_PreserveAffine(sprite);
            DestroyAnimSprite(sprite);
        }
        break;
    }
}

#undef sState
#undef sScaleY
#undef sTimer

#define sSpeedX  data[0] // 8 bits of fraction
#define sSpeedY  data[1] // 8 bits of fraction
#define sFlipped data[2]
#define sTimer   data[3]

// Launches a water droplet away from the specified battler. Used by Astonish and Dive
static void AnimSprayWaterDroplet(struct Sprite *sprite)
{
    CMD_ARGS(flipped, onTarget);

    int v1 = 0x1ff & Random2();
    int v2 = 0x7f & Random2();

    if (v1 % 2)
        sprite->sSpeedX = 736 + v1;
    else
        sprite->sSpeedX = 736 - v1;

    if (v2 % 2)
        sprite->sSpeedY = 896 + v2;
    else
        sprite->sSpeedY = 896 - v2;

    sprite->sFlipped = cmd->flipped;

    if (sprite->sFlipped)
        sprite->oam.matrixNum = ST_OAM_HFLIP;

    if (cmd->onTarget == 0)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + 32;
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + 32;
    }

    sprite->callback = AnimSprayWaterDroplet_Step;
}

static void AnimSprayWaterDroplet_Step(struct Sprite *sprite)
{
    if (sprite->sFlipped == 0)
    {
        sprite->x2 += sprite->sSpeedX >> 8;
        sprite->y2 -= sprite->sSpeedY >> 8;
    }
    else
    {
        sprite->x2 -= sprite->sSpeedX >> 8;
        sprite->y2 -= sprite->sSpeedY >> 8;
    }

    sprite->sSpeedX = sprite->sSpeedX;
    sprite->sSpeedY -= 32;

    if (sprite->sSpeedX < 0)
        sprite->sSpeedX = 0;

    if (++sprite->sTimer == 31)
        DestroyAnimSprite(sprite);
}

#undef sSpeedX
#undef sSpeedY
#undef sFlipped
#undef sTimer

#define sState      data[0]
#define sTimer      data[1]
#define sFlashCount data[2]

static void AnimUnusedFlashingLight(struct Sprite *sprite)
{
    sprite->data[6] = 0;
    sprite->data[7] = 64;
    sprite->callback = AnimUnusedFlashingLight_Step;
}

static void AnimUnusedFlashingLight_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (++sprite->sTimer > 8)
        {
            sprite->sTimer = 0;
            sprite->invisible ^= 1;
            if (++sprite->sFlashCount > 5 && sprite->invisible)
                sprite->sState++;
        }
        break;
    case 1:
        DestroyAnimSprite(sprite);
        break;
    }
}

#undef sState
#undef sTimer
#undef sFlashCount

#define sX      data[4] // 4 bits of fraction
#define sY      data[5] // 4 bits of fraction
#define sSpeedX data[6]
#define sSpeedY data[7]

static void AnimSkyAttackBird(struct Sprite *sprite)
{
    u16 rotation;
    s16 posx = sprite->x;
    s16 posy = sprite->y;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);

    sprite->sX = sprite->x << 4;
    sprite->sY = sprite->y << 4;

    sprite->sSpeedX = ((posx - sprite->x) << 4) / 12;
    sprite->sSpeedY = ((posy - sprite->y) << 4) / 12;

    rotation = ArcTan2Neg(posx - sprite->x, posy - sprite->y);
    rotation -= 16384;

    TrySetSpriteRotScale(sprite, TRUE, 0x100, 0x100, rotation);

    sprite->callback = AnimSkyAttackBird_Step;
}

void AnimSkyAttackBird_Step(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;

    sprite->x = sprite->sX >> 4;
    sprite->y = sprite->sY >> 4;

    if (sprite->x > DISPLAY_WIDTH + 45 || sprite->x < -45
     || sprite->y > 157 || sprite->y < -45)
        DestroySpriteAndMatrix(sprite);
}

#undef sX
#undef sY
#undef sSpeedX
#undef sSpeedY

static void UNUSED AnimTask_SetAttackerVisibility(u8 taskId)
{
    CMD_ARGS(visible);

    if (cmd->visible == 0)
    {
        u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        gSprites[spriteId].invisible = TRUE;
    }
    else
    {
        u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        gSprites[spriteId].invisible = FALSE;
    }
    DestroyAnimVisualTask(taskId);
}
