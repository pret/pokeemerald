#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "gpu_regs.h"
#include "palette.h"
#include "constants/rgb.h"
#include "scanline_effect.h"
#include "constants/songs.h"
#include "sound.h"
#include "trig.h"
#include "util.h"

static void AnimConfuseRayBallBounce(struct Sprite *);
static void AnimConfuseRayBallBounce_Step1(struct Sprite *);
static void AnimConfuseRayBallBounce_Step2(struct Sprite *);
static void UpdateConfuseRayBallBlend(struct Sprite *);
static void AnimConfuseRayBallSpiral(struct Sprite *);
static void AnimConfuseRayBallSpiral_Step(struct Sprite *);
static void AnimTask_NightShadeClone_Step1(u8 taskId);
static void AnimTask_NightShadeClone_Step2(u8 taskId);
static void AnimShadowBall(struct Sprite *);
static void AnimShadowBall_Step(struct Sprite *);
static void AnimLick(struct Sprite *);
static void AnimLick_Step(struct Sprite *);
static void AnimTask_NightmareClone_Step(u8 taskId);
static void AnimTask_SpiteTargetShadow_Step1(u8 taskId);
static void AnimTask_SpiteTargetShadow_Step2(u8 taskId);
static void AnimTask_SpiteTargetShadow_Step3(u8 taskId);
static void AnimDestinyBondWhiteShadow(struct Sprite *);
static void AnimDestinyBondWhiteShadow_Step(struct Sprite *);
static void AnimTask_DestinyBondWhiteShadow_Step(u8 taskId);
static void AnimTask_CurseStretchingBlackBg_Step1(u8 taskId);
static void AnimTask_CurseStretchingBlackBg_Step2(u8 taskId);
static void AnimCurseNail(struct Sprite *);
static void AnimCurseNail_Step1(struct Sprite *);
static void AnimCurseNail_Step2(struct Sprite *);
static void AnimCurseNail_End(struct Sprite *);
static void AnimGhostStatusSprite(struct Sprite *);
static void AnimGhostStatusSprite_Step(struct Sprite *);
static void AnimTask_GrudgeFlames_Step(u8 taskId);
static void AnimGrudgeFlame(struct Sprite *);

static const union AffineAnimCmd sAffineAnim_ConfuseRayBallBounce[] =
{
    AFFINEANIMCMD_FRAME(0x1E, 0x1E, 10, 5),
    AFFINEANIMCMD_FRAME(0xFFE2, 0xFFE2, 10, 5),
    AFFINEANIMCMD_JUMP(0),
};

static const union AffineAnimCmd *const sAffineAnims_ConfuseRayBallBounce[] =
{
    sAffineAnim_ConfuseRayBallBounce,
};

const struct SpriteTemplate gConfuseRayBallBounceSpriteTemplate =
{
    .tileTag = ANIM_TAG_YELLOW_BALL,
    .paletteTag = ANIM_TAG_YELLOW_BALL,
    .oam = &gOamData_AffineDouble_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_ConfuseRayBallBounce,
    .callback = AnimConfuseRayBallBounce,
};

const struct SpriteTemplate gConfuseRayBallSpiralSpriteTemplate =
{
    .tileTag = ANIM_TAG_YELLOW_BALL,
    .paletteTag = ANIM_TAG_YELLOW_BALL,
    .oam = &gOamData_AffineOff_ObjBlend_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimConfuseRayBallSpiral,
};

static const union AffineAnimCmd sAffineAnim_ShadowBall[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 10, 1),
    AFFINEANIMCMD_JUMP(0),
};

static const union AffineAnimCmd *const sAffineAnims_ShadowBall[] =
{
    sAffineAnim_ShadowBall,
};

const struct SpriteTemplate gShadowBallSpriteTemplate =
{
    .tileTag = ANIM_TAG_SHADOW_BALL,
    .paletteTag = ANIM_TAG_SHADOW_BALL,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_ShadowBall,
    .callback = AnimShadowBall,
};

static const union AnimCmd sAnim_Lick[] =
{
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_FRAME(8, 2),
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_FRAME(24, 2),
    ANIMCMD_FRAME(32, 2),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_Lick[] =
{
    sAnim_Lick,
};

const struct SpriteTemplate gLickSpriteTemplate =
{
    .tileTag = ANIM_TAG_LICK,
    .paletteTag = ANIM_TAG_LICK,
    .oam = &gOamData_AffineOff_ObjNormal_16x32,
    .anims = sAnims_Lick,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimLick,
};

static const union AffineAnimCmd sAffineAnim_Unused[] =
{
    AFFINEANIMCMD_FRAME(0x200, 0x200, 0, 0),
    AFFINEANIMCMD_END,
};

// Unused
static const union AffineAnimCmd *const sAffineAnims_Unused[] =
{
    sAffineAnim_Unused,
};

const struct SpriteTemplate gDestinyBondWhiteShadowSpriteTemplate =
{
    .tileTag = ANIM_TAG_WHITE_SHADOW,
    .paletteTag = ANIM_TAG_WHITE_SHADOW,
    .oam = &gOamData_AffineOff_ObjBlend_64x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDestinyBondWhiteShadow,
};

const struct SpriteTemplate gCurseNailSpriteTemplate =
{
    .tileTag = ANIM_TAG_NAIL,
    .paletteTag = ANIM_TAG_NAIL,
    .oam = &gOamData_AffineOff_ObjBlend_32x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimCurseNail,
};

const struct SpriteTemplate gCurseGhostSpriteTemplate =
{
    .tileTag = ANIM_TAG_GHOSTLY_SPIRIT,
    .paletteTag = ANIM_TAG_GHOSTLY_SPIRIT,
    .oam = &gOamData_AffineOff_ObjBlend_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimGhostStatusSprite,
};

const struct SpriteTemplate gNightmareDevilSpriteTemplate =
{
    .tileTag = ANIM_TAG_DEVIL,
    .paletteTag = ANIM_TAG_DEVIL,
    .oam = &gOamData_AffineOff_ObjBlend_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimGhostStatusSprite,
};

static const union AnimCmd sAnim_GrudgeFlame[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(8, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(24, 4),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnims_GrudgeFlame[] =
{
    sAnim_GrudgeFlame,
};

const struct SpriteTemplate gGrudgeFlameSpriteTemplate =
{
    .tileTag = ANIM_TAG_PURPLE_FLAME,
    .paletteTag = ANIM_TAG_PURPLE_FLAME,
    .oam = &gOamData_AffineOff_ObjBlend_16x32,
    .anims = sAnims_GrudgeFlame,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimGrudgeFlame,
};

#define sAngle      data[5]
#define sBlend      data[6] // Above 0xFF while waiting
#define sBlendTimer data[7] // Bit 8 set while fading in

static void AnimConfuseRayBallBounce(struct Sprite *sprite)
{
    CMD_ARGS(x, y, speed);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sTransl_Speed = cmd->speed;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    InitAnimLinearTranslationWithSpeed(sprite);
    sprite->callback = AnimConfuseRayBallBounce_Step1;
    sprite->sBlend = 16;
    SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL));
    SetGpuReg(REG_OFFSET_BLDALPHA, sprite->sBlend);
}

static void AnimConfuseRayBallBounce_Step1(struct Sprite *sprite)
{
    s16 previousAngle, angle;
    UpdateConfuseRayBallBlend(sprite);
    if (AnimTranslateLinear(sprite))
    {
        sprite->callback = AnimConfuseRayBallBounce_Step2;
        return;
    }
    sprite->x2 += Sin(sprite->sAngle, 10);
    sprite->y2 += Cos(sprite->sAngle, 15);
    previousAngle = sprite->sAngle;
    sprite->sAngle = (sprite->sAngle + 5) & 0xFF;
    angle = sprite->sAngle;
    if ((previousAngle == 0 || previousAngle > 196) && angle > 0)
        PlaySE12WithPanning(SE_M_CONFUSE_RAY, gAnimCustomPanning);
}

static void AnimConfuseRayBallBounce_Step2(struct Sprite *sprite)
{
    s16 previousAngle;
    s16 angle;
    sprite->sTransl_Duration = 1;
    AnimTranslateLinear(sprite);
    sprite->x2 += Sin(sprite->sAngle, 10);
    sprite->y2 += Cos(sprite->sAngle, 15);

    previousAngle = sprite->sAngle;
    sprite->sAngle = (sprite->sAngle + 5) & 0xFF;
    angle = sprite->sAngle;

    if (previousAngle == 0 || previousAngle > 196)
    {
        if (angle > 0)
            PlaySE(SE_M_CONFUSE_RAY);
    }

    if (sprite->sBlend == 0)
    {
        sprite->invisible = TRUE;
        sprite->callback = DestroyAnimSpriteAndDisableBlend;
    }
    else
    {
        UpdateConfuseRayBallBlend(sprite);
    }
}

static void UpdateConfuseRayBallBlend(struct Sprite *sprite)
{
    if (sprite->sBlend > 0xFF)
    {
        if (++sprite->sBlend == 0x10d)
            sprite->sBlend = 0;
        return;
    }

    if ((sprite->sBlendTimer++ & 0xFF) == 0)
    {
        sprite->sBlendTimer &= 0xff00;
        if ((sprite->sBlendTimer & 0x100) != 0)
            sprite->sBlend++;
        else
            sprite->sBlend--;

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlend, 16 - sprite->sBlend));
        if (sprite->sBlend == 0 || sprite->sBlend == 16)
            sprite->sBlendTimer ^= 0x100;
        if (sprite->sBlend == 0)
            sprite->sBlend = 0x100;
    }
}

#undef sAngle
#undef sBlend
#undef sBlendTimer

static void AnimConfuseRayBallSpiral(struct Sprite *sprite)
{
    InitSpritePosToAnimTarget(sprite, TRUE);
    sprite->callback = AnimConfuseRayBallSpiral_Step;
    sprite->callback(sprite);
}

#define sAngle data[0]
#define sFallY data[2] // 8 bits of fraction
#define sTimer data[7]

static void AnimConfuseRayBallSpiral_Step(struct Sprite *sprite)
{
    u16 temp1;
    sprite->x2 = Sin(sprite->sAngle, 32);
    sprite->y2 = Cos(sprite->sAngle, 8);
    temp1 = sprite->sAngle - 65;
    if (temp1 <= 130)
        sprite->oam.priority = 2;
    else
        sprite->oam.priority = 1;
    sprite->sAngle = (sprite->sAngle + 19) & 0xFF;
    sprite->sFallY += 80;
    sprite->y2 += sprite->sFallY >> 8;
    sprite->sTimer += 1;
    if (sprite->sTimer == 61)
        DestroyAnimSprite(sprite);
}

#undef sAngle
#undef sFallY
#undef sTimer

#define tScale  data[0]
#define tDelay  data[1]
#define tBlendA data[2]
#define tBlendB data[3]
#define tTimer  data[10]

// Creates a large transparent clone of the attacker centered on their position which shrinks to original size
void AnimTask_NightShadeClone(u8 taskId)
{
    CMD_ARGS(delay);

    u8 spriteId;
    SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL));
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 0x10));
    spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_BLEND);
    SetSpriteRotScale(spriteId, 128, 128, 0);
    gSprites[spriteId].invisible = FALSE;
    gTasks[taskId].tScale = 128;
    gTasks[taskId].tDelay = cmd->delay;
    gTasks[taskId].tBlendA = 0;
    gTasks[taskId].tBlendB = 16;
    gTasks[taskId].func = AnimTask_NightShadeClone_Step1;
}

static void AnimTask_NightShadeClone_Step1(u8 taskId)
{
    if (++gTasks[taskId].tTimer == 3)
    {
        gTasks[taskId].tTimer = 0;
        gTasks[taskId].tBlendA += 1;
        gTasks[taskId].tBlendB -= 1;
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlendA, gTasks[taskId].tBlendB));
        if (gTasks[taskId].tBlendA == 9)
            gTasks[taskId].func = AnimTask_NightShadeClone_Step2;
    }
}

static void AnimTask_NightShadeClone_Step2(u8 taskId)
{
    u8 spriteId;
    if (gTasks[taskId].tDelay > 0)
    {
        gTasks[taskId].tDelay -= 1;
        return;
    }

    spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    gTasks[taskId].tScale += 8;
    if (gTasks[taskId].tScale <= 0xFF)
    {
        SetSpriteRotScale(spriteId, gTasks[taskId].tScale, gTasks[taskId].tScale, 0);
    }
    else
    {
        ResetSpriteRotScale(spriteId);
        DestroyAnimVisualTask(taskId);
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    }
}

#undef tScale
#undef tDelay
#undef tBlendA
#undef tBlendB
#undef tTimer

#define sState     data[0]
#define sDuration1 data[1]
#define sTargetX   data[1]
#define sDuration2 data[2]
#define sTargetY   data[2]
#define sDuration3 data[3]
#define sX         data[4] // 4 bits of fraction
#define sY         data[5] // 4 bits of fraction
#define sSpeedX    data[6]
#define sSpeedY    data[7]

// Spins a sprite towards the target, pausing in the middle.
// Used in Shadow Ball.
// arg 0: duration step 1 (attacker -> center)
// arg 1: duration step 2 (spin center)
// arg 2: duration step 3 (center -> target)
static void AnimShadowBall(struct Sprite *sprite)
{
    CMD_ARGS(toCenterDuration, spinDuration, toTargetDuration);

    s16 oldPosX = sprite->x;
    s16 oldPosY = sprite->y;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sState = 0;
    sprite->sDuration1 = cmd->toCenterDuration;
    sprite->sDuration2 = cmd->spinDuration;
    sprite->sDuration3 = cmd->toTargetDuration;
    sprite->sX = sprite->x << 4;
    sprite->sY = sprite->y << 4;
    sprite->sSpeedX = ((oldPosX - sprite->x) << 4) / (cmd->toCenterDuration << 1);
    sprite->sSpeedY = ((oldPosY - sprite->y) << 4) / (cmd->toCenterDuration << 1);
    sprite->callback = AnimShadowBall_Step;
}

static void AnimShadowBall_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->sX += sprite->sSpeedX;
        sprite->sY += sprite->sSpeedY;
        sprite->x = sprite->sX >> 4;
        sprite->y = sprite->sY >> 4;
        if (--sprite->sDuration1 <= 0)
            sprite->sState += 1;
        break;
    case 1:
        if (--sprite->sDuration2 <= 0)
        {
            sprite->sTargetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
            sprite->sTargetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
            sprite->sX = sprite->x << 4;
            sprite->sY = sprite->y << 4;
            sprite->sSpeedX = ((sprite->sTargetX - sprite->x) << 4) / sprite->sDuration3;
            sprite->sSpeedY = ((sprite->sTargetY - sprite->y) << 4) / sprite->sDuration3;
            sprite->sState += 1;
        }
        break;
    case 2:
        sprite->sX += sprite->sSpeedX;
        sprite->sY += sprite->sSpeedY;
        sprite->x = sprite->sX >> 4;
        sprite->y = sprite->sY >> 4;
        if (--sprite->sDuration3 <= 0)
        {
            sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
            sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
            sprite->sState += 1;
        }
        break;
    case 3:
        DestroySpriteAndMatrix(sprite);
        break;
    }
}

#undef sState
#undef sDuration1
#undef sTargetX
#undef sDuration2
#undef sTargetY
#undef sDuration3
#undef sX
#undef sY
#undef sSpeedX
#undef sSpeedY

static void AnimLick(struct Sprite *sprite)
{
    InitSpritePosToAnimTarget(sprite, TRUE);
    sprite->callback = AnimLick_Step;
}

#define sState        data[0]
#define sTimer        data[1]
#define sFlickerCount data[2]

static void AnimLick_Step(struct Sprite *sprite)
{
    bool8 toggleVisibility = FALSE;
    bool8 finished = FALSE;

    if (!sprite->animEnded)
        return;
    if (!sprite->invisible)
        sprite->invisible = TRUE;
    switch (sprite->sState)
    {
    case 0:
        if (sprite->sTimer == 2)
            toggleVisibility++;
        break;
    case 1:
        if (sprite->sTimer == 4)
            toggleVisibility++;
        break;
    default:
        finished++;
        break;
    }
    if (toggleVisibility)
    {
        sprite->invisible ^= 1;
        sprite->sFlickerCount++;
        sprite->sTimer = 0;
        if (sprite->sFlickerCount == 5)
        {
            sprite->sFlickerCount = 0;
            sprite->sState++;
        }
    }
    else if (finished)
    {
        DestroyAnimSprite(sprite);
    }
    else
    {
        sprite->sTimer++;
    }
}

#undef sState
#undef sTimer
#undef sFlickerCount

#define tCloneSpriteId data[0]
#define tTimer         data[1]
#define tBlendA        data[2]
#define tBlendB        data[3]
#define tState         data[4]
#define tBlendPhase    data[5]
#define tEndTimer      data[6]

// Creates a transparent clone of the target which drifts up and away to the side
void AnimTask_NightmareClone(u8 taskId)
{
    struct Task *task;

    task = &gTasks[taskId];
    task->tCloneSpriteId = CloneBattlerSpriteWithBlend(ANIM_TARGET);
    if (task->tCloneSpriteId < 0)
    {
        DestroyAnimVisualTask(taskId);
        return;
    }
    task->tTimer = 0;
    task->tBlendA = 15;
    task->tBlendB = 2;
    task->tState = 0;
    SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL));
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
    gSprites[task->tCloneSpriteId].sLinear_Steps = 80;
    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
    {
        gSprites[task->tCloneSpriteId].sLinear_SpeedX = -144;
        gSprites[task->tCloneSpriteId].sLinear_SpeedY = 112;
    }
    else
    {
        gSprites[task->tCloneSpriteId].sLinear_SpeedX = 144;
        gSprites[task->tCloneSpriteId].sLinear_SpeedY = -112;
    }
    gSprites[task->tCloneSpriteId].sLinear_X = 0;
    gSprites[task->tCloneSpriteId].sLinear_Y = 0;
    StoreSpriteCallbackInData6(&gSprites[task->tCloneSpriteId], SpriteCallbackDummy);
    gSprites[task->tCloneSpriteId].callback = TranslateSpriteLinearFixedPoint;
    task->func = AnimTask_NightmareClone_Step;
}

static void AnimTask_NightmareClone_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tTimer += 1;
        task->tBlendPhase = task->tTimer & 3;
        if (task->tBlendPhase == 1)
        {
            if (task->tBlendA > 0)
                task->tBlendA -= 1;
        }
        if (task->tBlendPhase == 3)
        {
            if (task->tBlendB < 16)
                task->tBlendB += 1;
        }
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
        if (task->tBlendA == 0 && task->tBlendB == 16)
        {
            if (task->tTimer > 80)
            {
                DestroySpriteWithActiveSheet(&gSprites[task->tCloneSpriteId]);
                task->tState = 1;
            }
        }
        break;
    case 1:
        if (++task->tEndTimer > 1)
        {
            SetGpuReg(REG_OFFSET_BLDCNT, 0);
            SetGpuReg(REG_OFFSET_BLDALPHA, 0);
            task->tState += 1;
        }
        break;
    case 2:
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tCloneSpriteId
#undef tTimer
#undef tBlendA
#undef tBlendB
#undef tState
#undef tBlendPhase
#undef tEndTimer

#define tCloneSpriteId   data[0]
#define tSinIndex        data[1]
#define tBlendA          data[2]
#define tBlendB          data[3]
#define tPalIndex        data[4]
#define tBlendPhase      data[5]
#define tScanlineTaskId  data[10]
#define tTargetSpriteId  data[13]
#define tClonePalIndex   data[14]
#define tBattlerSpriteId data[14]
#define tState           data[15]

// Creates a blended copy of the target that wavers in front of them
void AnimTask_SpiteTargetShadow(u8 taskId)
{
    struct Task *task;

    task = &gTasks[taskId];
    task->tState = 0;
    task->func = AnimTask_SpiteTargetShadow_Step1;
    task->func(taskId);
}

static void AnimTask_SpiteTargetShadow_Step1(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u8 position = GetBattlerSpriteBGPriorityRank(gBattleAnimTarget);
    switch (task->tState)
    {
    case 0:
        task->tClonePalIndex = AllocSpritePalette(ANIM_TAG_BENT_SPOON);
        if (task->tClonePalIndex == 0xFF || task->tClonePalIndex == 0xF)
        {
            DestroyAnimVisualTask(taskId);
            return;
        }
        task->tCloneSpriteId = CloneBattlerSpriteWithBlend(ANIM_TARGET);
        if (task->tCloneSpriteId < 0)
        {
            FreeSpritePaletteByTag(ANIM_TAG_BENT_SPOON);
            DestroyAnimVisualTask(taskId);
            return;
        }
        gSprites[task->tCloneSpriteId].oam.paletteNum = task->tClonePalIndex;
        gSprites[task->tCloneSpriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
        gSprites[task->tCloneSpriteId].oam.priority = 3;
        // Keep the clone hidden if the target was already hidden (e.g. by Fly or Dig) before the effect began
        gSprites[task->tCloneSpriteId].invisible = gBattleSpritesDataPtr->battlerData[gBattleAnimTarget].invisible;
        task->tSinIndex = 0;
        task->tBlendA = 0;
        task->tBlendB = 16;
        task->tTargetSpriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
        task->tPalIndex = OBJ_PLTT_ID2(gSprites[task->tTargetSpriteId].oam.paletteNum);
        if (position == 1)
            ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG1_ON);
        else
            ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);
        break;
    case 1:
        task->tClonePalIndex = OBJ_PLTT_ID2(task->tClonePalIndex);
        CpuCopy32(&gPlttBufferUnfaded[task->tPalIndex], &gPlttBufferFaded[task->tClonePalIndex], PLTT_SIZE_4BPP);
        BlendPalette(task->tPalIndex, 16, 10, RGB(13, 0, 15));
        break;
    case 2:
    {
        s16 startLine;

        startLine = gSprites[task->tTargetSpriteId].y + gSprites[task->tTargetSpriteId].y2 - 32;
        if (startLine < 0)
            startLine = 0;
        if (position == 1)
            task->tScanlineTaskId = ScanlineEffect_InitWave(startLine, startLine + 64, 2, 6, 0, SCANLINE_EFFECT_REG_BG1HOFS, TRUE);
        else
            task->tScanlineTaskId = ScanlineEffect_InitWave(startLine, startLine + 64, 2, 6, 0, SCANLINE_EFFECT_REG_BG2HOFS, TRUE);
        break;
    }
    case 3:
        if (position == 1)
            SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL | BLDCNT_TGT1_BG1));
        else
            SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL | BLDCNT_TGT1_BG2));
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 0x10));
        break;
    case 4:
        if (position == 1)
            SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG1_ON);
        else
            SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);
        task->func = AnimTask_SpiteTargetShadow_Step2;
        break;
    }
    task->tState++;
}

static void AnimTask_SpiteTargetShadow_Step2(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    task->tSinIndex++;
    task->tBlendPhase = task->tSinIndex & 1;
    if (task->tBlendPhase == 0)
        task->tBlendA = gSineTable[task->tSinIndex] / 18;

    if (task->tBlendPhase == 1)
        task->tBlendB = 16 - (gSineTable[task->tSinIndex] / 18);

    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
    if (task->tSinIndex == 128)
    {
        task->tState = 0;
        task->func = AnimTask_SpiteTargetShadow_Step3;
        task->func(taskId);
    }
}

static void AnimTask_SpiteTargetShadow_Step3(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u8 rank = GetBattlerSpriteBGPriorityRank(gBattleAnimTarget);

    switch (task->tState)
    {
    case 0:
        gScanlineEffect.state = 3;
        task->tBattlerSpriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
        if (rank == 1)
            ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG1_ON);
        else
            ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);
        break;
    case 1:
        BlendPalette(task->tPalIndex, 16, 0, RGB(13, 0, 15));
        break;
    case 2:
        gSprites[task->tBattlerSpriteId].invisible = TRUE;
        DestroySpriteWithActiveSheet(&gSprites[task->tCloneSpriteId]);
        FreeSpritePaletteByTag(ANIM_TAG_BENT_SPOON);
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        if (rank == 1)
            SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG1_ON);
        else
            SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);

        DestroyAnimVisualTask(taskId);
        break;
    }

    task->tState++;
}

#undef tCloneSpriteId
#undef tSinIndex
#undef tBlendA
#undef tBlendB
#undef tPalIndex
#undef tBlendPhase
#undef tScanlineTaskId
#undef tTargetSpriteId
#undef tClonePalIndex
#undef tBattlerSpriteId
#undef tState

#define sX            data[0] // 4 bits of fraction
#define sY            data[1] // 4 bits of fraction
#define sSpeedX       data[2]
#define sSpeedY       data[3]
#define sDuration     data[4]
#define sDestX        data[5]
#define sDestY        data[6]
#define sHalfDuration data[7] // Never read

static void AnimDestinyBondWhiteShadow(struct Sprite *sprite)
{
    CMD_ARGS(fromTarget, duration);

    s16 battler1X, battler1Y;
    s16 battler2X, battler2Y;
    s16 yDiff;

    if (cmd->fromTarget == 0)
    {
        battler1X = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
        battler1Y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + 28;
        battler2X = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        battler2Y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + 28;
    }
    else
    {
        battler1X = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        battler1Y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + 28;
        battler2X = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
        battler2Y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + 28;
    }

    yDiff = battler2Y - battler1Y;
    sprite->sX = battler1X * 16;
    sprite->sY = battler1Y * 16;
    sprite->sSpeedX = ((battler2X - battler1X) * 16) / cmd->duration;
    sprite->sSpeedY = (yDiff * 16) / cmd->duration;
    sprite->sDuration = cmd->duration;
    sprite->sDestX = battler2X;
    sprite->sDestY = battler2Y;
    sprite->sHalfDuration = sprite->sDuration / 2;
    sprite->oam.priority = 2;
    sprite->x = battler1X;
    sprite->y = battler1Y;
    sprite->callback = AnimDestinyBondWhiteShadow_Step;
    sprite->invisible = TRUE;
}

static void AnimDestinyBondWhiteShadow_Step(struct Sprite *sprite)
{
    if (sprite->sDuration)
    {
        sprite->sX += sprite->sSpeedX;
        sprite->sY += sprite->sSpeedY;
        sprite->x = sprite->sX >> 4;
        sprite->y = sprite->sY >> 4;
        if (--sprite->sDuration == 0)
            sprite->sX = 0;
    }
}

#define tState          data[0]
#define tTimer          data[5]
#define tFadedIn        data[6]
#define tBlendCount     data[7]
#define tBlendA         data[8]
#define tBlendB         data[9]
#define tDelay          data[10]
#define tNumShadows     data[12]
#define tShadowSpriteId data[13]

void AnimTask_DestinyBondWhiteShadow(u8 taskId)
{
    CMD_ARGS(delay, duration);

    struct Task *task = &gTasks[taskId];
    s16 baseX, baseY, x, y, battler;
    u8 spriteId;

    SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL));
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 0x10));
    task->tTimer = 0;
    task->tFadedIn = 0;
    task->tBlendCount = 0;
    task->tBlendA = 0;
    task->tBlendB = 16;
    task->tDelay = cmd->delay;
    baseX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    baseY = GetBattlerSpriteCoordAttr(gBattleAnimAttacker, BATTLER_COORD_ATTR_BOTTOM);
    if (!IsContest())
    {
        for (battler = 0; battler < MAX_BATTLERS_COUNT; battler++)
        {
            if (battler == gBattleAnimAttacker)
                continue;
            if (battler == BATTLE_PARTNER(gBattleAnimAttacker))
                continue;
            if (IsBattlerSpriteVisible(battler))
            {
                spriteId = CreateSprite(&gDestinyBondWhiteShadowSpriteTemplate, baseX, baseY, 55);
                if (spriteId != MAX_SPRITES)
                {
                    x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2);
                    y = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_BOTTOM);
                    gSprites[spriteId].sX = baseX << 4;
                    gSprites[spriteId].sY = baseY << 4;
                    gSprites[spriteId].sSpeedX = ((x - baseX) << 4) / cmd->duration;
                    gSprites[spriteId].sSpeedY = ((y - baseY) << 4) / cmd->duration;
                    gSprites[spriteId].sDuration = cmd->duration;
                    gSprites[spriteId].sDestX = x;
                    gSprites[spriteId].sDestY = y;
                    gSprites[spriteId].callback = AnimDestinyBondWhiteShadow_Step;
                    task->data[task->tNumShadows + 13] = spriteId;
                    task->tNumShadows++;
                }
            }
        }
    }
    else
    {
        spriteId = CreateSprite(&gDestinyBondWhiteShadowSpriteTemplate, baseX, baseY, 55);
        if (spriteId != MAX_SPRITES)
        {
            x = 48;
            y = 40;
            gSprites[spriteId].sX = baseX << 4;
            gSprites[spriteId].sY = baseY << 4;
            gSprites[spriteId].sSpeedX = ((x - baseX) << 4) / cmd->duration;
            gSprites[spriteId].sSpeedY = ((y - baseY) << 4) / cmd->duration;
            gSprites[spriteId].sDuration = cmd->duration;
            gSprites[spriteId].sDestX = x;
            gSprites[spriteId].sDestY = y;
            gSprites[spriteId].callback = AnimDestinyBondWhiteShadow_Step;
            task->tShadowSpriteId = spriteId;
            task->tNumShadows = 1;
        }
    }
    task->func = AnimTask_DestinyBondWhiteShadow_Step;
}

#undef sX
#undef sY
#undef sSpeedX
#undef sSpeedY
#undef sDuration
#undef sDestX
#undef sDestY
#undef sHalfDuration

static void AnimTask_DestinyBondWhiteShadow_Step(u8 taskId)
{
    u16 i;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (task->tFadedIn == 0)
        {
            if (++task->tTimer > 1)
            {
                task->tTimer = 0;
                task->tBlendCount++;
                if (task->tBlendCount & 1)
                {
                    if (task->tBlendA < 16)
                        task->tBlendA++;
                }
                else
                {
                    if (task->tBlendB)
                        task->tBlendB--;
                }

                SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
                if (task->tBlendCount >= 24)
                {
                    task->tBlendCount = 0;
                    task->tFadedIn = 1;
                }
            }
        }

        if (task->tDelay)
            task->tDelay--;
        else if (task->tFadedIn)
            task->tState++;
        break;
    case 1:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            task->tBlendCount++;
            if (task->tBlendCount & 1)
            {
                if (task->tBlendA)
                    task->tBlendA--;
            }
            else
            {
                if (task->tBlendB < 16)
                    task->tBlendB++;
            }

            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
            if (task->tBlendA == 0 && task->tBlendB == 16)
            {
                for (i = 0; i < task->tNumShadows; i++)
                    DestroySprite(&gSprites[task->data[i + 13]]);

                task->tState++;
            }
        }
        break;
    case 2:
        if (++task->tTimer > 0)
            task->tState++;
        break;
    case 3:
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tTimer
#undef tFadedIn
#undef tBlendCount
#undef tBlendA
#undef tBlendB
#undef tDelay
#undef tNumShadows
#undef tShadowSpriteId

#define tStep           data[0]
#define tLeftDistance   data[1]
#define tRightDistance  data[2]
#define tTopDistance    data[3]
#define tBottomDistance data[4]
#define tStartX         data[5]
#define tStartY         data[6]

void AnimTask_CurseStretchingBlackBg(u8 taskId)
{
    s16 startX, startY;
    s16 leftDistance, topDistance, bottomDistance, rightDistance;

    gBattle_WIN0H = 0;
    gBattle_WIN0V = 0;
    SetGpuReg(REG_OFFSET_WININ, ((WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR) |
                                    (WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR)));
    SetGpuReg(REG_OFFSET_WINOUT, ((WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ) |
                                    (WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR)));
    SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_DARKEN));
    SetGpuReg(REG_OFFSET_BLDY, 16);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER || IsContest())
        startX = 40;
    else
        startX = 200;

    gBattle_WIN0H = WIN_RANGE(startX, startX);
    startY = 40;
    gBattle_WIN0V = WIN_RANGE(startY, startY);

    leftDistance = startX;
    rightDistance = DISPLAY_WIDTH - startX;
    topDistance = startY;
    bottomDistance = 72;
    gTasks[taskId].tLeftDistance = leftDistance;
    gTasks[taskId].tRightDistance = rightDistance;
    gTasks[taskId].tTopDistance = topDistance;
    gTasks[taskId].tBottomDistance = bottomDistance;
    gTasks[taskId].tStartX = startX;
    gTasks[taskId].tStartY = startY;
    gTasks[taskId].func = AnimTask_CurseStretchingBlackBg_Step1;
}

static void AnimTask_CurseStretchingBlackBg_Step1(u8 taskId)
{
    s16 step;
    s16 leftDistance, rightDistance, topDistance, bottomDistance;
    s16 startX, startY;
    u16 left, right, top, bottom;
    u16 selectedPalettes;

    step = gTasks[taskId].tStep;
    gTasks[taskId].tStep++;
    leftDistance = gTasks[taskId].tLeftDistance;
    rightDistance = gTasks[taskId].tRightDistance;
    topDistance = gTasks[taskId].tTopDistance;
    bottomDistance = gTasks[taskId].tBottomDistance;
    startX = gTasks[taskId].tStartX;
    startY = gTasks[taskId].tStartY;

    if (step < 16)
    {
        left   = startX - (leftDistance   * 0.0625) * step;
        right  = startX + (rightDistance  * 0.0625) * step;
        top    = startY - (topDistance    * 0.0625) * step;
        bottom = startY + (bottomDistance * 0.0625) * step;
    }
    else
    {
        left = 0;
        right = DISPLAY_WIDTH;
        top = 0;
        bottom = 112;
        selectedPalettes = GetBattlePalettesMask(TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE);
        BeginNormalPaletteFade(selectedPalettes, 0, 16, 16, RGB_BLACK);
        gTasks[taskId].func = AnimTask_CurseStretchingBlackBg_Step2;
    }

    gBattle_WIN0H = WIN_RANGE(left, right);
    gBattle_WIN0V = WIN_RANGE(top, bottom);
}

#undef tStep
#undef tLeftDistance
#undef tRightDistance
#undef tTopDistance
#undef tBottomDistance
#undef tStartX
#undef tStartY

static void AnimTask_CurseStretchingBlackBg_Step2(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        gBattle_WIN0H = 0;
        gBattle_WIN0V = 0;
        SetGpuReg(REG_OFFSET_WININ, ((WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR) |
                                        (WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR)));
        SetGpuReg(REG_OFFSET_WINOUT, ((WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR) |
                                        (WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR)));
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDY, 0);
        DestroyAnimVisualTask(taskId);
    }
}

#define sDelay     data[0]
#define sSpeedX    data[1]
#define sMoveCount data[2]

static void AnimCurseNail(struct Sprite *sprite)
{
    s16 xDelta;
    s16 xDelta2;

    InitSpritePosToAnimAttacker(sprite, TRUE);
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        xDelta = 24;
        xDelta2 = -2;
        sprite->oam.matrixNum = ST_OAM_HFLIP;
    }
    else
    {
        xDelta = -24;
        xDelta2 = 2;
    }

    sprite->x += xDelta;
    sprite->sSpeedX = xDelta2;
    sprite->sDelay = 60;
    sprite->callback = AnimCurseNail_Step1;
}

static void AnimCurseNail_Step1(struct Sprite *sprite)
{
    if (sprite->sDelay > 0)
    {
        sprite->sDelay--;
        return;
    }
    sprite->x2 += sprite->sSpeedX;
    if (sprite->x2 >= 8 || sprite->x2 <= -8)
    {
        sprite->x += sprite->x2;
        sprite->x2 = 0;
        sprite->oam.tileNum += 8;
        sprite->sMoveCount++;
        if (sprite->sMoveCount == 3)
        {
            sprite->sWait_Duration = 30;
            sprite->callback = WaitAnimForDuration;
            StoreSpriteCallbackInData6(sprite, AnimCurseNail_Step2);
        }
        else
        {
            sprite->sDelay = 40;
        }
    }
}

#undef sDelay
#undef sSpeedX
#undef sMoveCount

#define sState      data[0]
#define sBlendTimer data[1]
#define sBlend      data[2]

static void AnimCurseNail_Step2(struct Sprite *sprite)
{
    if (sprite->sState == 0)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL));
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16, 0));
        sprite->sState++;
        sprite->sBlendTimer = 0;
        sprite->sBlend = 0;
    }
    else if (sprite->sBlendTimer < 2)
    {
        sprite->sBlendTimer++;
    }
    else
    {
        sprite->sBlendTimer = 0;
        sprite->sBlend++;
        SetGpuReg(REG_OFFSET_BLDALPHA, (16 - sprite->sBlend) | (sprite->sBlend << 8));
        if (sprite->sBlend == 16)
        {
            sprite->invisible = TRUE;
            sprite->callback = AnimCurseNail_End;
        }
    }
}

#undef sState
#undef sBlendTimer
#undef sBlend

static void AnimCurseNail_End(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    gBattle_WIN0H = 0;
    gBattle_WIN0V = 0;
    DestroyAnimSprite(sprite);
}

#define sAngle     data[0]
#define sRiseY     data[1] // 8 bits of fraction
#define sFadeTimer data[2] // Never read
#define sBlend     data[6]
#define sTimer     data[7]

static void AnimGhostStatusSprite(struct Sprite *sprite)
{
    u16 coeffB, coeffA;

    sprite->x2 = Sin(sprite->sAngle, 12);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x2 = -sprite->x2;
    sprite->sAngle = (sprite->sAngle + 6) & 0xFF;
    sprite->sRiseY += 0x100;
    sprite->y2 = -(sprite->sRiseY >> 8);
    sprite->sTimer++;
    if (sprite->sTimer == 1)
    {
        sprite->sBlend = 0x050B;
        SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL));
        SetGpuReg(REG_OFFSET_BLDALPHA, sprite->sBlend);
    }
    else if (sprite->sTimer > 30)
    {
        sprite->sFadeTimer++;
        coeffB = sprite->sBlend >> 8;
        coeffA = sprite->sBlend & 0xFF;
        if (++coeffB > 16)
            coeffB = 16;
        if ((s16)--coeffA < 0)
            coeffA = 0;
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(coeffA, coeffB));
        sprite->sBlend = BLDALPHA_BLEND(coeffA, coeffB);
        if (coeffB == 16 && coeffA == 0)
        {
            sprite->invisible = TRUE;
            sprite->callback = AnimGhostStatusSprite_Step;
        }
    }
}

#undef sAngle
#undef sRiseY
#undef sFadeTimer
#undef sBlend
#undef sTimer

static void AnimGhostStatusSprite_Step(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    DestroyAnimSprite(sprite);
}

#define tState         data[0]
#define tTimer         data[1]
#define tBlendA        data[3]
#define tBlendB        data[4]
#define tBgPriority    data[5]
#define tSubpriority   data[6]
#define tActiveSprites data[7]
#define tFlamesDone    data[8]
#define tX             data[9]
#define tY             data[10]
#define tAmplitude     data[11]

void AnimTask_GrudgeFlames(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    task->tState = 0;
    task->tTimer = 16;
    task->tX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    task->tY = GetBattlerYCoordWithElevation(gBattleAnimAttacker);
    task->tAmplitude = (GetBattlerSpriteCoordAttr(gBattleAnimAttacker, BATTLER_COORD_ATTR_WIDTH) / 2) + 8;
    task->tActiveSprites = 0;
    task->tBgPriority = GetBattlerSpriteBGPriority(gBattleAnimAttacker);
    task->tSubpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker) - 2;
    task->tBlendA = 0;
    task->tBlendB = 16;
    SetGpuReg(REG_OFFSET_BLDCNT, (BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL));
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 0x10));
    task->tFlamesDone = 0;
    task->func = AnimTask_GrudgeFlames_Step;
}

#define GRUDGE_FLAME_COUNT 6

#define sTaskId           data[0]
#define sAttackerIsPlayer data[1] // Turns the other way if set
#define sAngle            data[2]
#define sAmplitude        data[3]
#define sTimer            data[5]
#define sBobAngle         data[6]

static void AnimTask_GrudgeFlames_Step(u8 taskId)
{
    u16 i;
    u8 spriteId;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        for (i = 0; i < GRUDGE_FLAME_COUNT; i++)
        {
            spriteId = CreateSprite(&gGrudgeFlameSpriteTemplate, task->tX, task->tY, task->tSubpriority);
            if (spriteId != MAX_SPRITES)
            {
                gSprites[spriteId].sTaskId = taskId;
                gSprites[spriteId].sAttackerIsPlayer = GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER;

                gSprites[spriteId].sAngle = (i * (256 / GRUDGE_FLAME_COUNT)) & 0xFF;
                gSprites[spriteId].sAmplitude = task->tAmplitude;
                gSprites[spriteId].sTimer = i * 6;
                task->tActiveSprites++;
            }
        }

        task->tState++;
        break;
    case 1:
        if (++task->tTimer & 1)
        {
            if (task->tBlendA < 14)
                task->tBlendA++;
        }
        else
        {
            if (task->tBlendB > 4)
                task->tBlendB--;
        }

        if (task->tBlendA == 14 && task->tBlendB == 4)
        {
            task->tTimer = 0;
            task->tState++;
        }

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
        break;
    case 2:
        if (++task->tTimer > 30)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 3:
        if (++task->tTimer & 1)
        {
            if (task->tBlendA > 0)
                task->tBlendA--;
        }
        else
        {
            if (task->tBlendB < 16)
                task->tBlendB++;
        }

        if (task->tBlendA == 0 && task->tBlendB == 16)
        {
            task->tFlamesDone = 1;
            task->tState++;
        }

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
        break;
    case 4:
        if (task->tActiveSprites == 0)
            task->tState++;
        break;
    case 5:
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

static void AnimGrudgeFlame(struct Sprite *sprite)
{
    u16 index;

    if (sprite->sAttackerIsPlayer == 0)
        sprite->sAngle += 2;
    else
        sprite->sAngle -= 2;

    sprite->sAngle &= 0xFF;
    sprite->x2 = Sin(sprite->sAngle, sprite->sAmplitude);

    index = sprite->sAngle - 65;
    if (index < 127)
        sprite->oam.priority = gTasks[sprite->sTaskId].tBgPriority + 1;
    else
        sprite->oam.priority = gTasks[sprite->sTaskId].tBgPriority;

    sprite->sTimer++;
    sprite->sBobAngle = (sprite->sTimer * 8) & 0xFF;
    sprite->y2 = Sin(sprite->sBobAngle, 7);
    if (gTasks[sprite->sTaskId].tFlamesDone)
    {
        gTasks[sprite->sTaskId].tActiveSprites--;
        DestroySprite(sprite);
    }
}

#undef tState
#undef tTimer
#undef tBlendA
#undef tBlendB
#undef tBgPriority
#undef tSubpriority
#undef tActiveSprites
#undef tFlamesDone
#undef tX
#undef tY
#undef tAmplitude

#undef sTaskId
#undef sAttackerIsPlayer
#undef sAngle
#undef sAmplitude
#undef sTimer
#undef sBobAngle
