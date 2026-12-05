#include "global.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "scanline_effect.h"
#include "task.h"
#include "trig.h"
#include "constants/rgb.h"

static void AnimMonMoveCircular(struct Sprite *);
static void AnimMonMoveCircular_Step(struct Sprite *);
static void AnimOutrageFlame(struct Sprite *);
static void AnimDragonRageFirePlume(struct Sprite *);
static void AnimDragonFireToTarget(struct Sprite *);
static void AnimDragonDanceOrb(struct Sprite *);
static void AnimDragonDanceOrb_Step(struct Sprite *);
static void AnimOverheatFlame(struct Sprite *);
static void AnimOverheatFlame_Step(struct Sprite *);
static void AnimTask_DragonDanceWaver_Step(u8);
static void UpdateDragonDanceScanlineEffect(struct Task *);

EWRAM_DATA static u16 sUnusedOverheatData[7] = {0};

// Unused
static const struct SpriteTemplate sMonMoveCircularSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMonMoveCircular,
};

static const union AnimCmd sAnim_OutrageOverheatFire_0[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(48, 4),
    ANIMCMD_FRAME(64, 4),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnims_OutrageOverheatFire[] =
{
    sAnim_OutrageOverheatFire_0,
};

const struct SpriteTemplate gOutrageFlameSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_EMBER,
    .paletteTag = ANIM_TAG_SMALL_EMBER,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_OutrageOverheatFire,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimOutrageFlame,
};

static const union AnimCmd sAnim_DragonBreathFire_0[] =
{
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_FRAME(32, 3),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd sAnim_DragonBreathFire_1[] =
{
    ANIMCMD_FRAME(16, 3, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 3, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(48, 3, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnims_DragonBreathFire[] =
{
    sAnim_DragonBreathFire_0,
    sAnim_DragonBreathFire_1,
};

static const union AffineAnimCmd sAffineAnim_DragonBreathFire_0[] =
{
    AFFINEANIMCMD_FRAME(0x50, 0x50, 127, 0),
    AFFINEANIMCMD_FRAME(0xD, 0xD, 0, 100),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_DragonBreathFire_1[] =
{
    AFFINEANIMCMD_FRAME(0x50, 0x50, 0, 0),
    AFFINEANIMCMD_FRAME(0xD, 0xD, 0, 100),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_DragonBreathFire[] =
{
    sAffineAnim_DragonBreathFire_0,
    sAffineAnim_DragonBreathFire_1,
};

const struct SpriteTemplate gDragonBreathFireSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_EMBER,
    .paletteTag = ANIM_TAG_SMALL_EMBER,
    .oam = &gOamData_AffineDouble_ObjNormal_32x32,
    .anims = sAnims_DragonBreathFire,
    .images = NULL,
    .affineAnims = sAffineAnims_DragonBreathFire,
    .callback = AnimDragonFireToTarget,
};

static const union AnimCmd sAnim_DragonRageFirePlume[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(32, 5),
    ANIMCMD_FRAME(48, 5),
    ANIMCMD_FRAME(64, 5),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_DragonRageFirePlume[] =
{
    sAnim_DragonRageFirePlume,
};

const struct SpriteTemplate gDragonRageFirePlumeSpriteTemplate =
{
    .tileTag = ANIM_TAG_FIRE_PLUME,
    .paletteTag = ANIM_TAG_FIRE_PLUME,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_DragonRageFirePlume,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDragonRageFirePlume,
};

static const union AnimCmd sAnim_DragonRageFire[] =
{
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_FRAME(32, 3),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnims_DragonRageFire[] =
{
    sAnim_DragonRageFire,
    sAnim_DragonRageFire,
};

static const union AffineAnimCmd sAffineAnim_DragonRageFire_0[] =
{
    AFFINEANIMCMD_FRAME(0x64, 0x64, 127, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_DragonRageFire_1[] =
{
    AFFINEANIMCMD_FRAME(0x64, 0x64, 0, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_DragonRageFire[] =
{
    sAffineAnim_DragonRageFire_0,
    sAffineAnim_DragonRageFire_1,
};

const struct SpriteTemplate gDragonRageFireSpitSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_EMBER,
    .paletteTag = ANIM_TAG_SMALL_EMBER,
    .oam = &gOamData_AffineDouble_ObjNormal_32x32,
    .anims = sAnims_DragonRageFire,
    .images = NULL,
    .affineAnims = sAffineAnims_DragonRageFire,
    .callback = AnimDragonFireToTarget,
};

const struct SpriteTemplate gDragonDanceOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_HOLLOW_ORB,
    .paletteTag = ANIM_TAG_HOLLOW_ORB,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDragonDanceOrb,
};

const struct SpriteTemplate gOverheatFlameSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_EMBER,
    .paletteTag = ANIM_TAG_SMALL_EMBER,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_OutrageOverheatFire,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimOverheatFlame,
};

#define sAngle       data[0]
#define sRadius      data[1]
#define sAngleSpeed  data[2]
#define sDuration    data[3]
#define sMonSpriteId data[5]

static void AnimMonMoveCircular(struct Sprite *sprite)
{
    CMD_ARGS(angleSpeed, duration);

    sprite->invisible = TRUE;
    sprite->sMonSpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    sprite->sAngle = 128;
    sprite->sRadius = 10;
    sprite->sAngleSpeed = cmd->angleSpeed;
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimMonMoveCircular_Step;

    gSprites[sprite->sMonSpriteId].y += 8;
}

static void AnimMonMoveCircular_Step(struct Sprite *sprite)
{
    if (sprite->sDuration)
    {
        sprite->sDuration--;
        gSprites[sprite->sMonSpriteId].x2 = Sin(sprite->sAngle, sprite->sRadius);
        gSprites[sprite->sMonSpriteId].y2 = Cos(sprite->sAngle, sprite->sRadius);
        sprite->sAngle += sprite->sAngleSpeed;
        if (sprite->sAngle > 255)
            sprite->sAngle -= 256;
    }
    else
    {
        gSprites[sprite->sMonSpriteId].x2 = 0;
        gSprites[sprite->sMonSpriteId].y2 = 0;
        gSprites[sprite->sMonSpriteId].y -= 8;
        sprite->callback = DestroySpriteAndMatrix;
    }
}

#undef sAngle
#undef sRadius
#undef sAngleSpeed
#undef sDuration
#undef sMonSpriteId

static void AnimOutrageFlame(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, xVelocity, yVelocity, flickerDuration);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        sprite->x -= cmd->x;
        cmd->xVelocity = -cmd->xVelocity;
        cmd->yVelocity = -cmd->yVelocity;
    }
    else
    {
        sprite->x += cmd->x;
    }

    sprite->y += cmd->y;
    sprite->sFlicker_Steps = cmd->duration;
    sprite->sFlicker_SpeedX = cmd->xVelocity;
    sprite->sFlicker_SpeedY = cmd->yVelocity;
    sprite->sFlicker_Interval = cmd->flickerDuration;
    sprite->invisible = TRUE;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
    sprite->callback = TranslateSpriteLinearAndFlicker;
}

static void StartDragonFireTranslation(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, targetX, targetY, duration);

    SetSpriteCoordsToAnimAttackerCoords(sprite);
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        sprite->x -= cmd->initialY;
        sprite->y += cmd->initialY;
        sprite->sTransl_DestX -= cmd->targetX;
        sprite->sTransl_DestY += cmd->targetY;
    }
    else
    {
        sprite->x += cmd->initialX;
        sprite->y += cmd->initialY;
        sprite->sTransl_DestX += cmd->targetX;
        sprite->sTransl_DestY += cmd->targetY;
        StartSpriteAnim(sprite, 1);
    }

    sprite->sTransl_Duration = cmd->duration;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
}

static void AnimDragonRageFirePlume(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, x, y);

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
    }

    SetAnimSpriteInitialXOffset(sprite, cmd->x);
    sprite->y += cmd->y;
    sprite->callback = RunStoredCallbackWhenAnimEnds;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
}

// For Dragon Breath and Dragon Rage
static void AnimDragonFireToTarget(struct Sprite *sprite)
{
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        StartSpriteAffineAnim(sprite, 1);

    StartDragonFireTranslation(sprite);
}

#define sState        data[0]
#define sTimer        data[3]
#define sSpeedUpTimer data[4]
#define sAngleSpeed   data[5]
#define sAngle        data[6]
#define sRadius       data[7]

static void AnimDragonDanceOrb(struct Sprite *sprite)
{
    CMD_ARGS(angle);

    u16 battlerHeight;
    u16 battlerWidth;
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sSpeedUpTimer = 0;
    sprite->sAngleSpeed = 1;
    sprite->sAngle = cmd->angle;
    battlerHeight = GetBattlerSpriteCoordAttr(gBattlerAttacker, BATTLER_COORD_ATTR_HEIGHT);
    battlerWidth = GetBattlerSpriteCoordAttr(gBattlerAttacker, BATTLER_COORD_ATTR_WIDTH);
    if (battlerHeight > battlerWidth)
        sprite->sRadius = battlerHeight / 2;
    else
        sprite->sRadius = battlerWidth / 2;
    sprite->x2 = Cos(sprite->sAngle, sprite->sRadius);
    sprite->y2 = Sin(sprite->sAngle, sprite->sRadius);
    sprite->callback = AnimDragonDanceOrb_Step;
}

static void AnimDragonDanceOrb_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->sAngle -= sprite->sAngleSpeed;
        sprite->sAngle &= 0xFF;
        sprite->x2 = Cos(sprite->sAngle, sprite->sRadius);
        sprite->y2 = Sin(sprite->sAngle, sprite->sRadius);
        if (++sprite->sSpeedUpTimer > 5)
        {
            sprite->sSpeedUpTimer = 0;
            if (sprite->sAngleSpeed < 16)
            {
                sprite->sAngleSpeed++;
                if (sprite->sAngleSpeed >= 16)
                    sprite->sAngleSpeed = 16;
            }
        }
        if (++sprite->sTimer > 0x3C)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 1:
        sprite->sAngle -= sprite->sAngleSpeed;
        sprite->sAngle &= 0xFF;
        if (sprite->sRadius < 0x96)
        {
            sprite->sRadius += 8;
            if (sprite->sRadius >= 0x96)
                sprite->sRadius = 0x96;
        }
        sprite->x2 = Cos(sprite->sAngle, sprite->sRadius);
        sprite->y2 = Sin(sprite->sAngle, sprite->sRadius);
        if (++sprite->sSpeedUpTimer > 5)
        {
            sprite->sSpeedUpTimer = 0;
            if (sprite->sAngleSpeed < 16)
            {
                sprite->sAngleSpeed++;
                if (sprite->sAngleSpeed >= 16)
                    sprite->sAngleSpeed = 16;
            }
        }
        if (++sprite->sTimer > 20)
            DestroyAnimSprite(sprite);
        break;
    }
}

#undef sState
#undef sTimer
#undef sSpeedUpTimer
#undef sAngleSpeed
#undef sAngle
#undef sRadius

#define tState                  data[0]
#define tHoldTimer              data[1]
#define tBaseX                  data[2]
#define tTopScanline            data[3]
#define tBottomScanline         data[4]
#define tSineIndex              data[5]
#define tWaveAmplitude          data[6]
#define tAmplitudeTimer         data[7]

// Wavers the attacker back and forth. Progressing vertical wave of scanline shifts
// Used by Dragon Dance
void AnimTask_DragonDanceWaver(u8 taskId)
{
    struct ScanlineEffectParams scanlineParams;
    struct Task *task = &gTasks[taskId];
    u16 i;
    if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
    {
        scanlineParams.dmaDest = &REG_BG1HOFS;
        task->tBaseX = gBattle_BG1_X;
    }
    else
    {
        scanlineParams.dmaDest = &REG_BG2HOFS;
        task->tBaseX = gBattle_BG2_X;
    }

    scanlineParams.dmaControl = SCANLINE_EFFECT_DMACNT_16BIT;
    scanlineParams.initState = 1;
    scanlineParams.unused9 = 0;
    task->tTopScanline = GetBattlerYCoordWithElevation(gBattleAnimAttacker) - 32;
    task->tBottomScanline = task->tTopScanline + 64;
    if (task->tTopScanline < 0)
        task->tTopScanline = 0;

    for (i = task->tTopScanline; i <= task->tBottomScanline; i++)
    {
        gScanlineEffectRegBuffers[0][i] = task->tBaseX;
        gScanlineEffectRegBuffers[1][i] = task->tBaseX;
    }

    ScanlineEffect_SetParams(scanlineParams);
    task->func = AnimTask_DragonDanceWaver_Step;
}

static void AnimTask_DragonDanceWaver_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        if (++task->tAmplitudeTimer > 1)
        {
            task->tAmplitudeTimer = 0;
            if (++task->tWaveAmplitude == 3)
                task->tState++;
        }
        UpdateDragonDanceScanlineEffect(task);
        break;
    case 1:
        if (++task->tHoldTimer > 60)
            task->tState++;
        UpdateDragonDanceScanlineEffect(task);
        break;
    case 2:
        if (++task->tAmplitudeTimer > 1)
        {
            task->tAmplitudeTimer = 0;
            if (--task->tWaveAmplitude == 0)
                task->tState++;
        }
        UpdateDragonDanceScanlineEffect(task);
        break;
    case 3:
        gScanlineEffect.state = 3;
        task->tState++;
        break;
    case 4:
        DestroyAnimVisualTask(taskId);
        break;
    }
}

static void UpdateDragonDanceScanlineEffect(struct Task *task)
{
    u16 sineIndex = task->tSineIndex;
    u16 i;
    for (i = task->tTopScanline; i <= task->tBottomScanline; i++)
    {
        gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = ((gSineTable[sineIndex] * task->tWaveAmplitude) >> 7) + task->tBaseX;
        sineIndex = (sineIndex + 8) & 0xFF;
    }

    task->tSineIndex = (task->tSineIndex + 9) & 0xFF;
}

#undef tState
#undef tHoldTimer
#undef tBaseX
#undef tTopScanline
#undef tBottomScanline
#undef tSineIndex
#undef tWaveAmplitude
#undef tAmplitudeTimer

#define sTimer    data[0]
#define sSpeedX   data[1]
#define sSpeedY   data[2]
#define sDuration data[3]
#define sX        data[4] // Tenths of a pixel
#define sY        data[5] // Tenths of a pixel

static void AnimOverheatFlame(struct Sprite *sprite)
{
    CMD_ARGS(speed, angle, xAmplitude, duration, y);

    int i;
    int yAmplitude = (cmd->xAmplitude * 3) / 5;
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    sprite->sSpeedX = Cos(cmd->angle, cmd->xAmplitude);
    sprite->sSpeedY = Sin(cmd->angle, yAmplitude);
    sprite->x += sprite->sSpeedX * cmd->speed;
    sprite->y += sprite->sSpeedY * cmd->speed;
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimOverheatFlame_Step;
    for (i = 0; i < 7; i++)
        sUnusedOverheatData[i] = sprite->data[i];
}

static void AnimOverheatFlame_Step(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x2 = sprite->sX / 10;
    sprite->y2 = sprite->sY / 10;
    if (++sprite->sTimer > sprite->sDuration)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sSpeedX
#undef sSpeedY
#undef sDuration
#undef sX
#undef sY
