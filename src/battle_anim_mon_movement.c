#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"

static void AnimTask_ShakeMon_Step(u8 taskId);
static void AnimTask_ShakeMon2_Step(u8 taskId);
static void AnimTask_ShakeMonInPlace_Step(u8 taskId);
static void AnimTask_ShakeAndSinkMon_Step(u8 taskId);
static void AnimTask_TranslateMonElliptical_Step(u8 taskId);
static void DoHorizontalLunge(struct Sprite *sprite);
static void ReverseHorizontalLungeDirection(struct Sprite *sprite);
static void DoVerticalDip(struct Sprite *sprite);
static void ReverseVerticalDipDirection(struct Sprite *sprite);
static void SlideMonToOriginalPos(struct Sprite *sprite);
static void SlideMonToOriginalPos_Step(struct Sprite *sprite);
static void SlideMonToOffset(struct Sprite *sprite);
static void SlideMonToOffsetAndBack(struct Sprite *sprite);
static void SlideMonToOffsetAndBack_End(struct Sprite *sprite);
static void AnimTask_WindUpLunge_Step1(u8 taskId);
static void AnimTask_WindUpLunge_Step2(u8 taskId);
static void AnimTask_SwayMonStep(u8 taskId);
static void AnimTask_ScaleMonAndRestore_Step(u8 taskId);
static void AnimTask_RotateMonSpriteToSide_Step(u8 taskId);
static void AnimTask_ShakeTargetBasedOnMovePowerOrDmg_Step(u8 taskId);
static void AnimTask_SlideOffScreen_Step(u8 taskId);

const struct SpriteTemplate gHorizontalLungeSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = DoHorizontalLunge,
};

const struct SpriteTemplate gVerticalDipSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = DoVerticalDip,
};

const struct SpriteTemplate gSlideMonToOriginalPosSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SlideMonToOriginalPos,
};

const struct SpriteTemplate gSlideMonToOffsetSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SlideMonToOffset,
};

const struct SpriteTemplate gSlideMonToOffsetAndBackSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SlideMonToOffsetAndBack,
};

#define tSpriteId  data[0]
#define tNumShakes data[1]
#define tDelay     data[2]
#define tTimer     data[3]
#define tX         data[4]
#define tY         data[5]

// Task to facilitate simple shaking of a pokemon's picture in battle.
// The shaking alternates between the original position and the target position.
// arg 0: anim battler
// arg 1: x pixel offset
// arg 2: y pixel offset
// arg 3: num times to shake
// arg 4: frame delay
void AnimTask_ShakeMon(u8 taskId)
{
    CMD_ARGS(battler, x, y, numShakes, delay);

    u8 spriteId;
    spriteId = GetAnimBattlerSpriteId(cmd->battler);
    if (spriteId == SPRITE_NONE)
    {
        DestroyAnimVisualTask(taskId);
        return;
    }
    gSprites[spriteId].x2 = cmd->x;
    gSprites[spriteId].y2 = cmd->y;
    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].tNumShakes = cmd->numShakes;
    gTasks[taskId].tDelay = cmd->delay;
    gTasks[taskId].tTimer = cmd->delay;
    gTasks[taskId].tX = cmd->x;
    gTasks[taskId].tY = cmd->y;
    gTasks[taskId].func = AnimTask_ShakeMon_Step;
    gTasks[taskId].func(taskId);
}

static void AnimTask_ShakeMon_Step(u8 taskId)
{
    if (gTasks[taskId].tTimer == 0)
    {
        if (gSprites[gTasks[taskId].tSpriteId].x2 == 0)
        {
            gSprites[gTasks[taskId].tSpriteId].x2 = gTasks[taskId].tX;
        }
        else
        {
            gSprites[gTasks[taskId].tSpriteId].x2 = 0;
        }
        if (gSprites[gTasks[taskId].tSpriteId].y2 == 0)
        {
            gSprites[gTasks[taskId].tSpriteId].y2 = gTasks[taskId].tY;
        }
        else
        {
            gSprites[gTasks[taskId].tSpriteId].y2 = 0;
        }
        gTasks[taskId].tTimer = gTasks[taskId].tDelay;
        if (--gTasks[taskId].tNumShakes == 0)
        {
            gSprites[gTasks[taskId].tSpriteId].x2 = 0;
            gSprites[gTasks[taskId].tSpriteId].y2 = 0;
            DestroyAnimVisualTask(taskId);
            return;
        }
    }
    else
    {
        gTasks[taskId].tTimer--;
    }
}

// Task to facilitate simple shaking of a pokemon's picture in battle.
// The shaking alternates between the positive and negative versions of the specified pixel offsets.
// arg 0: anim battler
// arg 1: x pixel offset
// arg 2: y pixel offset
// arg 3: num times to shake
// arg 4: frame delay
void AnimTask_ShakeMon2(u8 taskId)
{
    CMD_ARGS(battler, x, y, numShakes, delay);

    u8 spriteId;
    bool8 abort = FALSE;
    u8 battler;

    if (cmd->battler < MAX_BATTLERS_COUNT)
    {
        spriteId = GetAnimBattlerSpriteId(cmd->battler);
        if (spriteId == SPRITE_NONE)
            abort = TRUE;
    }
    else if (cmd->battler != ANIM_ATTACKER_FORCE)
    {
        switch (cmd->battler)
        {
        case ANIM_PLAYER_LEFT:
            battler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
            break;
        case ANIM_PLAYER_RIGHT:
            battler = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
            break;
        case ANIM_OPPONENT_LEFT:
            battler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
            break;
        case ANIM_OPPONENT_RIGHT:
        default:
            battler = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
            break;
        }

        if (IsBattlerSpriteVisible(battler) == FALSE)
            abort = TRUE;

        spriteId = gBattlerSpriteIds[battler];
    }
    else
    {
        spriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    }

    if (abort)
    {
        DestroyAnimVisualTask(taskId);
        return;
    }

    gSprites[spriteId].x2 = cmd->x;
    gSprites[spriteId].y2 = cmd->y;
    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].tNumShakes = cmd->numShakes;
    gTasks[taskId].tDelay = cmd->delay;
    gTasks[taskId].tTimer = cmd->delay;
    gTasks[taskId].tX = cmd->x;
    gTasks[taskId].tY = cmd->y;
    gTasks[taskId].func = AnimTask_ShakeMon2_Step;
    gTasks[taskId].func(taskId);
}

static void AnimTask_ShakeMon2_Step(u8 taskId)
{
    if (gTasks[taskId].tTimer == 0)
    {
        if (gSprites[gTasks[taskId].tSpriteId].x2 == gTasks[taskId].tX)
            gSprites[gTasks[taskId].tSpriteId].x2 = -gTasks[taskId].tX;
        else
            gSprites[gTasks[taskId].tSpriteId].x2 = gTasks[taskId].tX;

        if (gSprites[gTasks[taskId].tSpriteId].y2 == gTasks[taskId].tY)
            gSprites[gTasks[taskId].tSpriteId].y2 = -gTasks[taskId].tY;
        else
            gSprites[gTasks[taskId].tSpriteId].y2 = gTasks[taskId].tY;

        gTasks[taskId].tTimer = gTasks[taskId].tDelay;
        if (--gTasks[taskId].tNumShakes == 0)
        {
            gSprites[gTasks[taskId].tSpriteId].x2 = 0;
            gSprites[gTasks[taskId].tSpriteId].y2 = 0;
            DestroyAnimVisualTask(taskId);
            return;
        }
    }
    else
    {
        gTasks[taskId].tTimer--;
    }
}

#undef tSpriteId
#undef tNumShakes
#undef tDelay
#undef tTimer
#undef tX
#undef tY

#define tSpriteId   data[0]
#define tShakeCount data[1]
#define tNumShakes  data[2]
#define tTimer      data[3]
#define tDelay      data[4]
#define tX          data[5]
#define tY          data[6]

// Task to facilitate simple shaking of a pokemon's picture in battle.
// The shaking alternates between the positive and negative versions of the specified pixel offsets
// with respect to the current location of the mon's picture.
// arg 0: battler
// arg 1: x offset
// arg 2: y offset
// arg 3: num shakes
// arg 4: delay
void AnimTask_ShakeMonInPlace(u8 taskId)
{
    CMD_ARGS(battler, x, y, numShakes, delay);

    u8 spriteId = GetAnimBattlerSpriteId(cmd->battler);
    if (spriteId == SPRITE_NONE)
    {
        DestroyAnimVisualTask(taskId);
        return;
    }

    gSprites[spriteId].x2 += cmd->x;
    gSprites[spriteId].y2 += cmd->y;
    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].tShakeCount = 0;
    gTasks[taskId].tNumShakes = cmd->numShakes;
    gTasks[taskId].tTimer = 0;
    gTasks[taskId].tDelay = cmd->delay;
    gTasks[taskId].tX = cmd->x * 2;
    gTasks[taskId].tY = cmd->y * 2;
    gTasks[taskId].func = AnimTask_ShakeMonInPlace_Step;
    gTasks[taskId].func(taskId);
}

static void AnimTask_ShakeMonInPlace_Step(u8 taskId)
{
    if (gTasks[taskId].tTimer == 0)
    {
        if (gTasks[taskId].tShakeCount & 1)
        {
            gSprites[gTasks[taskId].tSpriteId].x2 += gTasks[taskId].tX;
            gSprites[gTasks[taskId].tSpriteId].y2 += gTasks[taskId].tY;
        }
        else
        {
            gSprites[gTasks[taskId].tSpriteId].x2 -= gTasks[taskId].tX;
            gSprites[gTasks[taskId].tSpriteId].y2 -= gTasks[taskId].tY;
        }
        gTasks[taskId].tTimer = gTasks[taskId].tDelay;
        if (++gTasks[taskId].tShakeCount >= gTasks[taskId].tNumShakes)
        {
            if (gTasks[taskId].tShakeCount & 1)
            {
                gSprites[gTasks[taskId].tSpriteId].x2 += gTasks[taskId].tX / 2;
                gSprites[gTasks[taskId].tSpriteId].y2 += gTasks[taskId].tY / 2;
            }
            else
            {
                gSprites[gTasks[taskId].tSpriteId].x2 -= gTasks[taskId].tX / 2;
                gSprites[gTasks[taskId].tSpriteId].y2 -= gTasks[taskId].tY / 2;
            }
            DestroyAnimVisualTask(taskId);
            return;
        }
    }
    else
    {
        gTasks[taskId].tTimer--;
    }
}

#undef tSpriteId
#undef tShakeCount
#undef tNumShakes
#undef tTimer
#undef tDelay
#undef tX
#undef tY

#define tSpriteId  data[0]
#define tX         data[1]
#define tDelay     data[2]
#define tSinkSpeed data[3]
#define tDuration  data[4]
#define tTimer     data[8]
#define tSinkY     data[9]

// Shakes a mon bg horizontally and moves it downward linearly.
// arg 0: battler
// arg 1: x offset
// arg 2: frame delay between each movement
// arg 3: downward speed (subpixel)
// arg 4: duration
void AnimTask_ShakeAndSinkMon(u8 taskId)
{
    CMD_ARGS(battler, x, delay, sinkSpeed, duration);

    u8 spriteId = GetAnimBattlerSpriteId(cmd->battler);
    gSprites[spriteId].x2 = cmd->x;
    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].tX = cmd->x;
    gTasks[taskId].tDelay = cmd->delay;
    gTasks[taskId].tSinkSpeed = cmd->sinkSpeed;
    gTasks[taskId].tDuration = cmd->duration;
    gTasks[taskId].func = AnimTask_ShakeAndSinkMon_Step;
    gTasks[taskId].func(taskId);
}

static void AnimTask_ShakeAndSinkMon_Step(u8 taskId)
{
    u8 spriteId = gTasks[taskId].tSpriteId;
    s16 x = gTasks[taskId].tX;
    if (gTasks[taskId].tDelay == gTasks[taskId].tTimer++)
    {
        gTasks[taskId].tTimer = 0;
        if (gSprites[spriteId].x2 == x)
            x = -x;

        gSprites[spriteId].x2 += x;
    }

    gTasks[taskId].tX = x;
    gTasks[taskId].tSinkY += gTasks[taskId].tSinkSpeed;
    gSprites[spriteId].y2 = gTasks[taskId].tSinkY >> 8;
    if (--gTasks[taskId].tDuration == 0)
    {
        DestroyAnimVisualTask(taskId);
        return;
    }
}

#undef tSpriteId
#undef tX
#undef tDelay
#undef tSinkSpeed
#undef tDuration
#undef tTimer
#undef tSinkY

#define tSpriteId data[0]
#define tWidth    data[1]
#define tHeight   data[2]
#define tNumLoops data[3]
#define tSpeed    data[4]
#define tAngle    data[5]

// Moves a mon bg picture along an elliptical path that begins
// and ends at the mon's origin location.
// arg 0: battler
// arg 1: ellipse width
// arg 2: ellipse height
// arg 3: num loops
// arg 4: speed (valid values are 0-5)
void AnimTask_TranslateMonElliptical(u8 taskId)
{
    CMD_ARGS(battler, width, height, numLoops, speed);

    u8 i;
    u8 wavePeriod = 1;
    u8 spriteId = GetAnimBattlerSpriteId(cmd->battler);
    if (cmd->speed > 5)
        cmd->speed = 5;

    for (i = 0; i < cmd->speed; i++)
    {
        wavePeriod <<= 1;
    }

    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].tWidth = cmd->width;
    gTasks[taskId].tHeight = cmd->height;
    gTasks[taskId].tNumLoops = cmd->numLoops;
    gTasks[taskId].tSpeed = wavePeriod;
    gTasks[taskId].func = AnimTask_TranslateMonElliptical_Step;
    gTasks[taskId].func(taskId);
}

static void AnimTask_TranslateMonElliptical_Step(u8 taskId)
{
    u8 spriteId = gTasks[taskId].tSpriteId;
    gSprites[spriteId].x2 = Sin(gTasks[taskId].tAngle, gTasks[taskId].tWidth);
    gSprites[spriteId].y2 = -Cos(gTasks[taskId].tAngle, gTasks[taskId].tHeight);
    gSprites[spriteId].y2 += gTasks[taskId].tHeight;
    gTasks[taskId].tAngle = (gTasks[taskId].tAngle + gTasks[taskId].tSpeed) & 0xFF;
    if (gTasks[taskId].tAngle == 0)
        gTasks[taskId].tNumLoops--;
    if (gTasks[taskId].tNumLoops == 0)
    {
        gSprites[spriteId].x2 = 0;
        gSprites[spriteId].y2 = 0;
        DestroyAnimVisualTask(taskId);
    }
}

#undef tSpriteId
#undef tWidth
#undef tHeight
#undef tNumLoops
#undef tSpeed
#undef tAngle

// Moves a mon bg picture along an elliptical path that begins
// and ends at the mon's origin location. Reverses the direction
// of the path if it's not on the player's side of the battle.
// arg 0: battler
// arg 1: ellipse width
// arg 2: ellipse height
// arg 3: num loops
// arg 4: speed (valid values are 0-5)
void AnimTask_TranslateMonEllipticalRespectSide(u8 taskId)
{
    CMD_ARGS(battler, width);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->width = -cmd->width;

    AnimTask_TranslateMonElliptical(taskId);
}

#define sDuration data[4]

// Performs a simple horizontal lunge, where the mon moves
// horizontally, and then moves back in the opposite direction.
// arg 0: duration of single lunge direction
// arg 1: x pixel delta that is applied each frame
static void DoHorizontalLunge(struct Sprite *sprite)
{
    CMD_ARGS(duration, speedX);

    sprite->invisible = TRUE;
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->sLinear_SpeedX = -cmd->speedX;
    else
        sprite->sLinear_SpeedX = cmd->speedX;

    sprite->sLinear_Steps = cmd->duration;
    sprite->sLinear_SpeedY = 0;
    sprite->sLinear_SpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    sprite->sDuration = cmd->duration;
    StoreSpriteCallbackInData6(sprite, ReverseHorizontalLungeDirection);
    sprite->callback = TranslateSpriteLinearById;
}

static void ReverseHorizontalLungeDirection(struct Sprite *sprite)
{
    sprite->sLinear_Steps = sprite->sDuration;
    sprite->sLinear_SpeedX = -sprite->sLinear_SpeedX;
    sprite->callback = TranslateSpriteLinearById;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#undef sDuration

#define sDuration data[4]

// Performs a simple vertical dipping motion, where moves vertically, and then
// moves back in the opposite direction.
// arg 0: duration of single dip direction
// arg 1: y pixel delta that is applied each frame
// arg 2: battler
static void DoVerticalDip(struct Sprite *sprite)
{
    CMD_ARGS(duration, speedY, battler);

    u8 spriteId;
    sprite->invisible = TRUE;
    spriteId = GetAnimBattlerSpriteId(cmd->battler);
    sprite->sLinear_Steps = cmd->duration;
    sprite->sLinear_SpeedX = 0;
    sprite->sLinear_SpeedY = cmd->speedY;
    sprite->sLinear_SpriteId = spriteId;
    sprite->sDuration = cmd->duration;
    StoreSpriteCallbackInData6(sprite, ReverseVerticalDipDirection);
    sprite->callback = TranslateSpriteLinearById;
}

static void ReverseVerticalDipDirection(struct Sprite *sprite)
{
    sprite->sLinear_Steps = sprite->sDuration;
    sprite->sLinear_SpeedY = -sprite->sLinear_SpeedY;
    sprite->callback = TranslateSpriteLinearById;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#undef sDuration

#define sMonOffsetX     data[5]
#define sMonOffsetY     data[6]
#define sDirAndSpriteId data[7] // Direction in the low byte, mon sprite id in the high byte

// Linearly slides a mon's bg picture back to its original sprite position.
// The sprite parameter is a dummy sprite used for facilitating the movement with its callback.
// arg 0: 1 = target or 0 = attacker
// arg 1: direction (0 = horizontal and vertical, 1 = horizontal only, 2 = vertical only)
// arg 2: duration
static void SlideMonToOriginalPos(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, direction, duration);

    u32 monSpriteId;
    if (!cmd->onTarget)
        monSpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    else
        monSpriteId = gBattlerSpriteIds[gBattleAnimTarget];

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = gSprites[monSpriteId].x + gSprites[monSpriteId].x2;
    sprite->sTransl_DestX = gSprites[monSpriteId].x;
    sprite->sTransl_InitY = gSprites[monSpriteId].y + gSprites[monSpriteId].y2;
    sprite->sTransl_DestY = gSprites[monSpriteId].y;
    InitSpriteDataForLinearTranslation(sprite);
    sprite->sTransl_X = 0;
    sprite->sTransl_Y = 0;
    sprite->sMonOffsetX = gSprites[monSpriteId].x2;
    sprite->sMonOffsetY = gSprites[monSpriteId].y2;
    sprite->invisible = TRUE;

    if (cmd->direction == 1)
        sprite->sTransl_StepY = 0;
    else if (cmd->direction == 2)
        sprite->sTransl_StepX = 0;

    sprite->sDirAndSpriteId = cmd->direction;
    sprite->sDirAndSpriteId |= monSpriteId << 8;
    sprite->callback = SlideMonToOriginalPos_Step;
}

static void SlideMonToOriginalPos_Step(struct Sprite *sprite)
{
    struct Sprite *monSprite;
    u8 lo;

    lo = sprite->sDirAndSpriteId & 0xff;
    monSprite = &gSprites[sprite->sDirAndSpriteId >> 8];
    if (sprite->sTransl_Duration == 0)
    {
        if (lo == 1 || lo == 0)
            monSprite->x2 = 0;
        if (lo == 2 || lo == 0)
            monSprite->y2 = 0;
        DestroyAnimSprite(sprite);
        return;
    }
    sprite->sTransl_Duration--;
    sprite->sTransl_X += sprite->sTransl_StepX;
    sprite->sTransl_Y += sprite->sTransl_StepY;
    monSprite->x2 = sprite->sMonOffsetX + (sprite->sTransl_X >> 8);
    monSprite->y2 = sprite->sMonOffsetY + (sprite->sTransl_Y >> 8);
}

#undef sMonOffsetX
#undef sMonOffsetY
#undef sDirAndSpriteId

// Linearly translates a mon to a target offset. The horizontal offset
// is mirrored for the opponent's Pokémon, and the vertical offset
// is only mirrored if arg 3 is set to 1.
// arg 0: 0 = attacker, 1 = target
// arg 1: target x pixel offset
// arg 2: target y pixel offset
// arg 3: mirror vertical translation for opposite battle side
// arg 4: duration
static void SlideMonToOffset(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, x, y, mirrorVertical, duration);

    u8 battler;
    u8 monSpriteId;
    if (!cmd->onTarget)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    monSpriteId = gBattlerSpriteIds[battler];
    if (GetBattlerSide(battler) != B_SIDE_PLAYER)
    {
        cmd->x = -cmd->x;
        if (cmd->mirrorVertical == 1)
        {
            cmd->y = -cmd->y;
        }
    }

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = gSprites[monSpriteId].x;
    sprite->sTransl_DestX = gSprites[monSpriteId].x + cmd->x;
    sprite->sTransl_InitY = gSprites[monSpriteId].y;
    sprite->sTransl_DestY = gSprites[monSpriteId].y + cmd->y;
    InitSpriteDataForLinearTranslation(sprite);
    sprite->sLinear_X = 0;
    sprite->sLinear_Y = 0;
    sprite->sLinear_FixedPointSpriteId = monSpriteId;
    sprite->invisible = TRUE;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback = TranslateSpriteLinearByIdFixedPoint;
}

#define sReturn data[6] // Overwritten by StoreSpriteCallbackInData6

static void SlideMonToOffsetAndBack(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, x, y, mirrorVertical, duration, returnToOrigin);

    u8 spriteId;
    u8 battler;
    sprite->invisible = TRUE;

    if (cmd->relativeTo == ANIM_ATTACKER)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    spriteId = gBattlerSpriteIds[battler];
    if (GetBattlerSide(battler))
    {
        cmd->x = -cmd->x;
        if (cmd->mirrorVertical == 1)
        {
            cmd->y = -cmd->y;
        }
    }
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = gSprites[spriteId].x + gSprites[spriteId].x2;
    sprite->sTransl_DestX = sprite->sTransl_InitX + cmd->x;
    sprite->sTransl_InitY = gSprites[spriteId].y + gSprites[spriteId].y2;
    sprite->sTransl_DestY = sprite->sTransl_InitY + cmd->y;
    InitSpriteDataForLinearTranslation(sprite);
    sprite->sLinear_X = gSprites[spriteId].x2 << 8;
    sprite->sLinear_Y = gSprites[spriteId].y2 << 8;
    sprite->sLinear_FixedPointSpriteId = spriteId;
    sprite->sReturn = cmd->returnToOrigin;
    if (!cmd->returnToOrigin)
    {
        StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    }
    else
    {
        StoreSpriteCallbackInData6(sprite, SlideMonToOffsetAndBack_End);
    }
    sprite->callback = TranslateSpriteLinearByIdFixedPoint;
}

#undef sReturn

static void SlideMonToOffsetAndBack_End(struct Sprite *sprite)
{
    gSprites[sprite->sLinear_FixedPointSpriteId].x2 = 0;
    gSprites[sprite->sLinear_FixedPointSpriteId].y2 = 0;
    DestroyAnimSprite(sprite);
}

#define tSpriteId      data[0]
#define tSpeedX        data[1]
#define tWaveAmplitude data[2]
#define tDuration      data[3]
#define tLungeDelay    data[4]
#define tLungeSpeedX   data[5]
#define tLungeDuration data[6]
#define tWavePeriod    data[7]
#define tWaveIndex     data[10]
#define tX             data[11]
#define tLungeX        data[12]

// Task to facilitate a two-part translation animation, in which the sprite
// is first translated in an arc to one position.  Then, it "lunges" to a target
// x offset.  Used in TAKE_DOWN, for example.
// arg 0: anim bank
// arg 1: horizontal speed (subpixel)
// arg 2: wave amplitude
// arg 3: first duration
// arg 4: delay before starting lunge
// arg 5: target x offset for lunge
// arg 6: lunge duration
void AnimTask_WindUpLunge(u8 taskId)
{
    CMD_ARGS(battler, speedX, waveAmplitude, duration, lungeDelay, lungeX, lungeDuration);

    s16 wavePeriod = 0x8000 / cmd->duration;
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        cmd->speedX = -cmd->speedX;
        cmd->lungeX = -cmd->lungeX;
    }
    gTasks[taskId].tSpriteId = GetAnimBattlerSpriteId(cmd->battler);
    gTasks[taskId].tSpeedX = (cmd->speedX << 8) / cmd->duration;
    gTasks[taskId].tWaveAmplitude = cmd->waveAmplitude;
    gTasks[taskId].tDuration = cmd->duration;
    gTasks[taskId].tLungeDelay = cmd->lungeDelay;
    gTasks[taskId].tLungeSpeedX = (cmd->lungeX << 8) / cmd->lungeDuration;
    gTasks[taskId].tLungeDuration = cmd->lungeDuration;
    gTasks[taskId].tWavePeriod = wavePeriod;
    gTasks[taskId].func = AnimTask_WindUpLunge_Step1;
}

static void AnimTask_WindUpLunge_Step1(u8 taskId)
{
    u8 spriteId;
    spriteId = gTasks[taskId].tSpriteId;
    gTasks[taskId].tX += gTasks[taskId].tSpeedX;
    gSprites[spriteId].x2 = gTasks[taskId].tX >> 8;
    gSprites[spriteId].y2 = Sin((u8)(gTasks[taskId].tWaveIndex >> 8), gTasks[taskId].tWaveAmplitude);
    gTasks[taskId].tWaveIndex += gTasks[taskId].tWavePeriod;
    if (--gTasks[taskId].tDuration == 0)
    {
        gTasks[taskId].func = AnimTask_WindUpLunge_Step2;
    }
}

static void AnimTask_WindUpLunge_Step2(u8 taskId)
{
    u8 spriteId;
    if (gTasks[taskId].tLungeDelay > 0)
    {
        gTasks[taskId].tLungeDelay--;
        return;
    }
    spriteId = gTasks[taskId].tSpriteId;
    gTasks[taskId].tLungeX += gTasks[taskId].tLungeSpeedX;
    gSprites[spriteId].x2 = (gTasks[taskId].tLungeX >> 8) + (gTasks[taskId].tX >> 8);
    if (--gTasks[taskId].tLungeDuration == 0)
        DestroyAnimVisualTask(taskId);
}

#undef tSpriteId
#undef tSpeedX
#undef tWaveAmplitude
#undef tDuration
#undef tLungeDelay
#undef tLungeSpeedX
#undef tLungeDuration
#undef tWavePeriod
#undef tWaveIndex
#undef tX
#undef tLungeX

#define tSpriteId data[0]
#define tSpeed    data[1]

// To move a mon off-screen when pushed out by Roar/Whirlwind
void AnimTask_SlideOffScreen(u8 taskId)
{
    CMD_ARGS(battler, speed);

    u8 spriteId;
    switch (cmd->battler)
    {
    case ANIM_ATTACKER:
    case ANIM_TARGET:
        spriteId = GetAnimBattlerSpriteId(cmd->battler);
        break;
    case ANIM_ATK_PARTNER:
        if (!IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
        {
            DestroyAnimVisualTask(taskId);
            return;
        }
        spriteId = gBattlerSpriteIds[BATTLE_PARTNER(gBattleAnimAttacker)];
        break;
    case ANIM_DEF_PARTNER:
        if (!IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimTarget)))
        {
            DestroyAnimVisualTask(taskId);
            return;
        }
        spriteId = gBattlerSpriteIds[BATTLE_PARTNER(gBattleAnimTarget)];
        break;
    default:
        DestroyAnimVisualTask(taskId);
        return;
    }
    gTasks[taskId].tSpriteId = spriteId;
    if (GetBattlerSide(gBattleAnimTarget) != B_SIDE_PLAYER)
    {
        gTasks[taskId].tSpeed = cmd->speed;
    }
    else
    {
        gTasks[taskId].tSpeed = -cmd->speed;
    }
    gTasks[taskId].func = AnimTask_SlideOffScreen_Step;
}

static void AnimTask_SlideOffScreen_Step(u8 taskId)
{
    u8 spriteId = gTasks[taskId].tSpriteId;
    gSprites[spriteId].x2 += gTasks[taskId].tSpeed;
    if (gSprites[spriteId].x2 + gSprites[spriteId].x < -32 || gSprites[spriteId].x2 + gSprites[spriteId].x > DISPLAY_WIDTH + 32)
    {
        DestroyAnimVisualTask(taskId);
        return;
    }
}

#undef tSpriteId
#undef tSpeed

#define tVertical   data[0]
#define tAmplitude  data[1]
#define tPeriod     data[2]
#define tNumSways   data[3]
#define tSpriteId   data[4]
#define tBattler    data[5]
#define tSinIndex   data[10]
#define tPastHalf   data[11]
#define tBeforeHalf data[12]

// Task that facilitates translating the mon bg picture back and forth
// in a swaying motion (uses Sine wave). It can sway either horizontally
// or vertically, but not both.
// arg 0: direction (0 = horizontal, 1 = vertical)
// arg 1: wave amplitude
// arg 2: wave period
// arg 3: num sways
// arg 4: which mon (0 = attacker, 1`= target)
void AnimTask_SwayMon(u8 taskId)
{
    CMD_ARGS(vertical, amplitude, period, numSways, battler);

    u8 spriteId;
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->amplitude = -cmd->amplitude;

    spriteId = GetAnimBattlerSpriteId(cmd->battler);
    gTasks[taskId].tVertical = cmd->vertical;
    gTasks[taskId].tAmplitude = cmd->amplitude;
    gTasks[taskId].tPeriod = cmd->period;
    gTasks[taskId].tNumSways = cmd->numSways;
    gTasks[taskId].tSpriteId = spriteId;

    if (cmd->battler == 0)
        gTasks[taskId].tBattler = gBattleAnimAttacker;
    else
        gTasks[taskId].tBattler = gBattleAnimTarget;

    gTasks[taskId].tBeforeHalf = 1;
    gTasks[taskId].func = AnimTask_SwayMonStep;
}

static void AnimTask_SwayMonStep(u8 taskId)
{
    u8 spriteId;
    u16 sineIndex;
    s16 sineValue;

    spriteId = gTasks[taskId].tSpriteId;
    sineIndex = gTasks[taskId].tSinIndex;
    sineIndex += gTasks[taskId].tPeriod;
    gTasks[taskId].tSinIndex = sineIndex;
    sineIndex >>= 8;
    sineValue = Sin(sineIndex, gTasks[taskId].tAmplitude);
    if (gTasks[taskId].tVertical == 0)
    {
        gSprites[spriteId].x2 = sineValue;
    }
    else
    {
        // Only move away from the opposing side, so the mon doesn't sink into the platform
        if (GetBattlerSide(gTasks[taskId].tBattler) == B_SIDE_PLAYER)
            gSprites[spriteId].y2 = abs(sineValue);
        else
            gSprites[spriteId].y2 = -abs(sineValue);
    }
    if ((sineIndex > 127 && gTasks[taskId].tPastHalf == 0 && gTasks[taskId].tBeforeHalf == 1)
     || (sineIndex < 127 && gTasks[taskId].tPastHalf == 1 && gTasks[taskId].tBeforeHalf == 0))
    {
        gTasks[taskId].tPastHalf ^= 1;
        gTasks[taskId].tBeforeHalf ^= 1;
        if (--gTasks[taskId].tNumSways == 0)
        {
            gSprites[spriteId].x2 = 0;
            gSprites[spriteId].y2 = 0;
            DestroyAnimVisualTask(taskId);
        }
    }
}

#undef tVertical
#undef tAmplitude
#undef tPeriod
#undef tNumSways
#undef tSpriteId
#undef tBattler
#undef tSinIndex
#undef tPastHalf
#undef tBeforeHalf

#define tScaleDeltaX data[0]
#define tScaleDeltaY data[1]
#define tTimer       data[2]
#define tDuration    data[3]
#define tSpriteId    data[4]
#define tScaleX      data[10]
#define tScaleY      data[11]

// Scales a mon's sprite, and then scales back to its original dimensions.
// arg 0: x scale delta
// arg 1: y scale delta
// arg 2: duration
// arg 3: anim bank
// arg 4: sprite object mode
void AnimTask_ScaleMonAndRestore(u8 taskId)
{
    CMD_ARGS(scaleDeltaX, scaleDeltaY, duration, battler, objMode);

    u8 spriteId = GetAnimBattlerSpriteId(cmd->battler);
    PrepareBattlerSpriteForRotScale(spriteId, cmd->objMode);
    gTasks[taskId].tScaleDeltaX = cmd->scaleDeltaX;
    gTasks[taskId].tScaleDeltaY = cmd->scaleDeltaY;
    gTasks[taskId].tTimer = cmd->duration;
    gTasks[taskId].tDuration = cmd->duration;
    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].tScaleX = 0x100;
    gTasks[taskId].tScaleY = 0x100;
    gTasks[taskId].func = AnimTask_ScaleMonAndRestore_Step;
}

static void AnimTask_ScaleMonAndRestore_Step(u8 taskId)
{
    u8 spriteId;
    gTasks[taskId].tScaleX += gTasks[taskId].tScaleDeltaX;
    gTasks[taskId].tScaleY += gTasks[taskId].tScaleDeltaY;
    spriteId = gTasks[taskId].tSpriteId;
    SetSpriteRotScale(spriteId, gTasks[taskId].tScaleX, gTasks[taskId].tScaleY, 0);
    if (--gTasks[taskId].tTimer == 0)
    {
        if (gTasks[taskId].tDuration > 0)
        {
            gTasks[taskId].tScaleDeltaX = -gTasks[taskId].tScaleDeltaX;
            gTasks[taskId].tScaleDeltaY = -gTasks[taskId].tScaleDeltaY;
            gTasks[taskId].tTimer = gTasks[taskId].tDuration;
            gTasks[taskId].tDuration = 0;
        }
        else
        {
            ResetSpriteRotScale(spriteId);
            DestroyAnimVisualTask(taskId);
            return;
        }
    }
}

#undef tScaleDeltaX
#undef tScaleDeltaY
#undef tTimer
#undef tDuration
#undef tSpriteId
#undef tScaleX
#undef tScaleY

#define tTimer         data[1]
#define tDuration      data[2]
#define tRotation      data[3]
#define tRotationSpeed data[4]
#define tSpriteId      data[5]
#define tMode          data[6]
#define tAdjustY       data[7]

void AnimTask_RotateMonSpriteToSide(u8 taskId)
{
    CMD_ARGS(duration, rotationSpeed, battler, mode);

    u8 spriteId;
    spriteId = GetAnimBattlerSpriteId(cmd->battler);
    PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_NORMAL);
    gTasks[taskId].tTimer = 0;
    gTasks[taskId].tDuration = cmd->duration;
    if (cmd->mode != 1)
        gTasks[taskId].tRotation = 0;
    else
        gTasks[taskId].tRotation = cmd->duration * cmd->rotationSpeed;
    gTasks[taskId].tRotationSpeed = cmd->rotationSpeed;
    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].tMode = cmd->mode;
    if (IsContest())
        gTasks[taskId].tAdjustY = 1;
    else if (cmd->battler == ANIM_ATTACKER)
        gTasks[taskId].tAdjustY = (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER);
    else
        gTasks[taskId].tAdjustY = (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER);
    if (gTasks[taskId].tAdjustY && !IsContest())
    {
        gTasks[taskId].tRotation *= -1;
        gTasks[taskId].tRotationSpeed *= -1;
    }
    gTasks[taskId].func = AnimTask_RotateMonSpriteToSide_Step;
}

// Rotates mon to side and back to original position. For Peck and when a held item activates
void AnimTask_RotateMonToSideAndRestore(u8 taskId)
{
    CMD_ARGS(duration, rotationSpeed, battler, mode);

    u8 spriteId = GetAnimBattlerSpriteId(cmd->battler);
    PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_NORMAL);
    gTasks[taskId].tTimer = 0;
    gTasks[taskId].tDuration = cmd->duration;
    if (cmd->battler == ANIM_ATTACKER)
    {
        if (GetBattlerSide(gBattleAnimAttacker))
        {
            cmd->rotationSpeed = -cmd->rotationSpeed;
        }
    }
    else
    {
        if (GetBattlerSide(gBattleAnimTarget))
        {
            cmd->rotationSpeed = -cmd->rotationSpeed;
        }
    }
    if (cmd->mode != 1)
    {
        gTasks[taskId].tRotation = 0;
    }
    else
    {
        gTasks[taskId].tRotation = cmd->duration * cmd->rotationSpeed;
    }
    gTasks[taskId].tRotationSpeed = cmd->rotationSpeed;
    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].tMode = cmd->mode;
    gTasks[taskId].tAdjustY = 1;
    gTasks[taskId].tRotation *= -1;
    gTasks[taskId].tRotationSpeed *= -1;
    gTasks[taskId].func = AnimTask_RotateMonSpriteToSide_Step;
}

static void AnimTask_RotateMonSpriteToSide_Step(u8 taskId)
{
    gTasks[taskId].tRotation += gTasks[taskId].tRotationSpeed;
    SetSpriteRotScale(gTasks[taskId].tSpriteId, 0x100, 0x100, gTasks[taskId].tRotation);
    if (gTasks[taskId].tAdjustY)
    {
        SetBattlerSpriteYOffsetFromRotation(gTasks[taskId].tSpriteId);
    }
    if (++gTasks[taskId].tTimer >= gTasks[taskId].tDuration)
    {
        switch (gTasks[taskId].tMode)
        {
        case 1:
            ResetSpriteRotScale(gTasks[taskId].tSpriteId);
        case 0:
        default:
            DestroyAnimVisualTask(taskId);
            return;
        case 2:
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tRotationSpeed *= -1;
            gTasks[taskId].tMode = 1;
            break;
        }
    }
}

#undef tTimer
#undef tDuration
#undef tRotation
#undef tRotationSpeed
#undef tSpriteId
#undef tMode
#undef tAdjustY

#define tTimer        data[0]
#define tDelay        data[1]
#define tNumShakes    data[2]
#define tSpriteId     data[7]
#define tInitialX     data[8]
#define tInitialY     data[9]
#define tShakeX       data[10]
#define tShakeY       data[11]
#define tShakeToggle  data[12]
#define tXOffsetRight data[13]
#define tXOffsetLeft  data[14]
#define tMagnitude    data[15]

void AnimTask_ShakeTargetBasedOnMovePowerOrDmg(u8 taskId)
{
    CMD_ARGS(useDamage, delay, numShakes, shakeX, shakeY);

    if (!cmd->useDamage)
    {
        gTasks[taskId].tMagnitude = gAnimMovePower / 12;
        if (gTasks[taskId].tMagnitude < 1)
        {
            gTasks[taskId].tMagnitude = 1;
        }
        if (gTasks[taskId].tMagnitude > 16)
        {
            gTasks[taskId].tMagnitude = 16;
        }
    }
    else
    {
        gTasks[taskId].tMagnitude = gAnimMoveDmg / 12;
        if (gTasks[taskId].tMagnitude < 1)
        {
            gTasks[taskId].tMagnitude = 1;
        }
        if (gTasks[taskId].tMagnitude > 16)
        {
            gTasks[taskId].tMagnitude = 16;
        }
    }
    gTasks[taskId].tXOffsetLeft = gTasks[taskId].tMagnitude / 2;
    gTasks[taskId].tXOffsetRight = gTasks[taskId].tXOffsetLeft + (gTasks[taskId].tMagnitude & 1);
    gTasks[taskId].tShakeToggle = 0;
    gTasks[taskId].tShakeX = cmd->shakeX;
    gTasks[taskId].tShakeY = cmd->shakeY;
    gTasks[taskId].tSpriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
    gTasks[taskId].tInitialX = gSprites[gTasks[taskId].tSpriteId].x2;
    gTasks[taskId].tInitialY = gSprites[gTasks[taskId].tSpriteId].y2;
    gTasks[taskId].tTimer = 0;
    gTasks[taskId].tDelay = cmd->delay;
    gTasks[taskId].tNumShakes = cmd->numShakes;
    gTasks[taskId].func = AnimTask_ShakeTargetBasedOnMovePowerOrDmg_Step;
}

static void AnimTask_ShakeTargetBasedOnMovePowerOrDmg_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    if (++task->tTimer > task->tDelay)
    {
        task->tTimer = 0;
        task->tShakeToggle = (task->tShakeToggle + 1) & 1;
        if (task->tShakeX)
        {
            if (task->tShakeToggle)
            {
                gSprites[task->tSpriteId].x2 = task->tInitialX + task->tXOffsetRight;
            }
            else
            {
                gSprites[task->tSpriteId].x2 = task->tInitialX - task->tXOffsetLeft;
            }
        }
        if (task->tShakeY)
        {
            if (task->tShakeToggle)
            {
                gSprites[task->tSpriteId].y2 = task->tMagnitude;
            }
            else
            {
                gSprites[task->tSpriteId].y2 = 0;
            }
        }
        if (!--task->tNumShakes)
        {
            gSprites[task->tSpriteId].x2 = 0;
            gSprites[task->tSpriteId].y2 = 0;
            DestroyAnimVisualTask(taskId);
            return;
        }
    }
}

#undef tTimer
#undef tDelay
#undef tNumShakes
#undef tSpriteId
#undef tInitialX
#undef tInitialY
#undef tShakeX
#undef tShakeY
#undef tShakeToggle
#undef tXOffsetRight
#undef tXOffsetLeft
#undef tMagnitude
