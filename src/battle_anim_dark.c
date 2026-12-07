#include "global.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "contest.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "palette.h"
#include "scanline_effect.h"
#include "trig.h"
#include "util.h"
#include "constants/rgb.h"

static void AnimUnusedBagSteal(struct Sprite *);
static void AnimUnusedBagSteal_Step(struct Sprite *);
static void AnimBite(struct Sprite *);
static void AnimTearDrop(struct Sprite *);
static void AnimTask_AttackerFadeToInvisible_Step(u8);
static void AnimTask_AttackerFadeFromInvisible_Step(u8);
static void AnimBite_Step1(struct Sprite *);
static void AnimBite_Step2(struct Sprite *);
static void AnimTearDrop_Step(struct Sprite *);
static void AnimTask_MoveAttackerMementoShadow_Step(u8);
static void AnimTask_MoveTargetMementoShadow_Step(u8);
static void DoMementoShadowEffect(struct Task *);
static void SetAllBattlersSpritePriority(u8);

// Unused
static const struct SpriteTemplate sUnusedBagStealSpriteTemplate =
{
    .tileTag = ANIM_TAG_TIED_BAG,
    .paletteTag = ANIM_TAG_TIED_BAG,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimUnusedBagSteal,
};

static const union AffineAnimCmd sAffineAnim_Bite_0[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_Bite_1[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 32, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_Bite_2[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 64, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_Bite_3[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 96, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_Bite_4[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, -128, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_Bite_5[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, -96, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_Bite_6[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, -64, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_Bite_7[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, -32, 1),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gAffineAnims_Bite[] =
{
    sAffineAnim_Bite_0,
    sAffineAnim_Bite_1,
    sAffineAnim_Bite_2,
    sAffineAnim_Bite_3,
    sAffineAnim_Bite_4,
    sAffineAnim_Bite_5,
    sAffineAnim_Bite_6,
    sAffineAnim_Bite_7,
};

const struct SpriteTemplate gSharpTeethSpriteTemplate =
{
    .tileTag = ANIM_TAG_SHARP_TEETH,
    .paletteTag = ANIM_TAG_SHARP_TEETH,
    .oam = &gOamData_AffineNormal_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gAffineAnims_Bite,
    .callback = AnimBite,
};

const struct SpriteTemplate gClampJawSpriteTemplate =
{
    .tileTag = ANIM_TAG_CLAMP,
    .paletteTag = ANIM_TAG_CLAMP,
    .oam = &gOamData_AffineNormal_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gAffineAnims_Bite,
    .callback = AnimBite,
};

static const union AffineAnimCmd sAffineAnim_TearDrop_0[] =
{
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, 80, 0),
    AFFINEANIMCMD_FRAME(0x0, 0x0, -2, 8),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_TearDrop_1[] =
{
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, -80, 0),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 2, 8),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_TearDrop[] =
{
    sAffineAnim_TearDrop_0,
    sAffineAnim_TearDrop_1,
};

const struct SpriteTemplate gTearDropSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_BUBBLES,
    .paletteTag = ANIM_TAG_SMALL_BUBBLES,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_TearDrop,
    .callback = AnimTearDrop,
};

#define tStepDelay data[0]
#define tBlend     data[1]
#define tTimer     data[2]

void AnimTask_AttackerFadeToInvisible(u8 taskId)
{
    CMD_ARGS(stepDelay);

    int battler;
    gTasks[taskId].tStepDelay = cmd->stepDelay;
    battler = gBattleAnimAttacker;
    gTasks[taskId].tBlend = 16;
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16, 0));
    if (GetBattlerSpriteBGPriorityRank(battler) == 1)
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG1);
    else
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG2);

    gTasks[taskId].func = AnimTask_AttackerFadeToInvisible_Step;
}

static void AnimTask_AttackerFadeToInvisible_Step(u8 taskId)
{
    u8 blendA = gTasks[taskId].tBlend >> 8;
    u8 blendB = gTasks[taskId].tBlend;
    if (gTasks[taskId].tTimer == (u8)gTasks[taskId].tStepDelay)
    {
        blendA++;
        blendB--;
        gTasks[taskId].tBlend = BLDALPHA_BLEND(blendB, blendA);
        SetGpuReg(REG_OFFSET_BLDALPHA, gTasks[taskId].tBlend);
        gTasks[taskId].tTimer = 0;
        if (blendA == 16)
        {
            gSprites[gBattlerSpriteIds[gBattleAnimAttacker]].invisible = TRUE;
            DestroyAnimVisualTask(taskId);
        }
    }
    else
    {
        gTasks[taskId].tTimer++;
    }
}

void AnimTask_AttackerFadeFromInvisible(u8 taskId)
{
    CMD_ARGS(stepDelay);

    gTasks[taskId].tStepDelay = cmd->stepDelay;
    gTasks[taskId].tBlend = BLDALPHA_BLEND(0, 16);
    gTasks[taskId].func = AnimTask_AttackerFadeFromInvisible_Step;
    SetGpuReg(REG_OFFSET_BLDALPHA, gTasks[taskId].tBlend);
}

static void AnimTask_AttackerFadeFromInvisible_Step(u8 taskId)
{
    u8 blendA = gTasks[taskId].tBlend >> 8;
    u8 blendB = gTasks[taskId].tBlend;
    if (gTasks[taskId].tTimer == (u8)gTasks[taskId].tStepDelay)
    {
        blendA--;
        blendB++;
        gTasks[taskId].tBlend = (blendA << 8) | blendB;
        SetGpuReg(REG_OFFSET_BLDALPHA, gTasks[taskId].tBlend);
        gTasks[taskId].tTimer = 0;
        if (blendA == 0)
        {
            SetGpuReg(REG_OFFSET_BLDCNT, 0);
            SetGpuReg(REG_OFFSET_BLDALPHA, 0);
            DestroyAnimVisualTask(taskId);
        }
    }
    else
    {
        gTasks[taskId].tTimer++;
    }
}

#undef tStepDelay
#undef tBlend
#undef tTimer

void AnimTask_InitAttackerFadeFromInvisible(u8 taskId)
{
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
    if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG1);
    else
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG2);

    DestroyAnimVisualTask(taskId);
}

#define sBounceAngle     data[5]
#define sBounceAmplitude data[6] // Grows by 20 per bounce
#define sBounceCount     data[7]

static void AnimUnusedBagSteal(struct Sprite *sprite)
{
    sprite->sTransl_InitX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sTransl_Duration = 0x7E;
    InitSpriteDataForLinearTranslation(sprite);
    sprite->sTransl_X = -sprite->sTransl_StepX;
    sprite->sTransl_Y = -sprite->sTransl_StepY;
    sprite->sBounceAmplitude = 0xFFD8;
    sprite->callback = AnimUnusedBagSteal_Step;
    sprite->callback(sprite);
}

static void AnimUnusedBagSteal_Step(struct Sprite *sprite)
{
    sprite->sTransl_X += sprite->sTransl_StepX;
    sprite->sTransl_Y += sprite->sTransl_StepY;
    sprite->x2 = sprite->sTransl_X >> 8;
    sprite->y2 = sprite->sTransl_Y >> 8;
    if (sprite->sBounceCount == 0)
    {
        sprite->sTransl_X += sprite->sTransl_StepX;
        sprite->sTransl_Y += sprite->sTransl_StepY;
        sprite->x2 = sprite->sTransl_X >> 8;
        sprite->y2 = sprite->sTransl_Y >> 8;
        sprite->sTransl_Duration--;
    }

    sprite->y2 += Sin(sprite->sBounceAngle, sprite->sBounceAmplitude);
    sprite->sBounceAngle = (sprite->sBounceAngle + 3) & 0xFF;
    if (sprite->sBounceAngle > 0x7F)
    {
        sprite->sBounceAngle = 0;
        sprite->sBounceAmplitude += 20;
        sprite->sBounceCount++;
    }

    if (--sprite->sTransl_Duration == 0)
        DestroyAnimSprite(sprite);
}

#undef sBounceAngle
#undef sBounceAmplitude
#undef sBounceCount

#define sSpeedX       data[0]
#define sSpeedY       data[1]
#define sHalfDuration data[2]
#define sTimer        data[3]
#define sX            data[4] // 8 bits of fraction
#define sY            data[5] // 8 bits of fraction

// Move sprite inward for Bite/Crunch and Clamp
static void AnimBite(struct Sprite *sprite)
{
    CMD_ARGS(x, y, animation, xVelocity, yVelocity, halfDuration);

    sprite->x += cmd->x;
    sprite->y += cmd->y;
    StartSpriteAffineAnim(sprite, cmd->animation);
    sprite->sSpeedX = cmd->xVelocity;
    sprite->sSpeedY = cmd->yVelocity;
    sprite->sHalfDuration = cmd->halfDuration;
    sprite->callback = AnimBite_Step1;
}

static void AnimBite_Step1(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x2 = sprite->sX >> 8;
    sprite->y2 = sprite->sY >> 8;
    if (++sprite->sTimer == sprite->sHalfDuration)
        sprite->callback = AnimBite_Step2;
}

static void AnimBite_Step2(struct Sprite *sprite)
{
    sprite->sX -= sprite->sSpeedX;
    sprite->sY -= sprite->sSpeedY;
    sprite->x2 = sprite->sX >> 8;
    sprite->y2 = sprite->sY >> 8;
    if (--sprite->sTimer == 0)
        DestroySpriteAndMatrix(sprite);
}

#undef sSpeedX
#undef sSpeedY
#undef sHalfDuration
#undef sTimer
#undef sX
#undef sY

// Launches a tear drop away from the battler. Used by Fake Tears
static void AnimTearDrop(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, type);

    u8 battler;
    s8 xOffset;

    if (cmd->relativeTo == ANIM_ATTACKER)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    xOffset = 20;
    sprite->oam.tileNum += 4;

    switch (cmd->type)
    {
    case 0:
        sprite->x = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_RIGHT) - 8;
        sprite->y = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_TOP) + 8;
        break;
    case 1:
        sprite->x = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_RIGHT) - 14;
        sprite->y = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_TOP) + 16;
        break;
    case 2:
        sprite->x = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_LEFT) + 8;
        sprite->y = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_TOP) + 8;
        StartSpriteAffineAnim(sprite, 1);
        xOffset = -20;
        break;
    case 3:
        sprite->x = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_LEFT) + 14;
        sprite->y = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_TOP) + 16;
        StartSpriteAffineAnim(sprite, 1);
        xOffset = -20;
        break;
    }

    sprite->sTransl_Duration = 32;
    sprite->sTransl_DestX = sprite->x + xOffset;
    sprite->sTransl_DestY = sprite->y + 12;
    sprite->sTransl_ArcAmpl = -12;

    InitAnimArcTranslation(sprite);
    sprite->callback = AnimTearDrop_Step;
}

static void AnimTearDrop_Step(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
        DestroySpriteAndMatrix(sprite);
}

#define tState          data[0]
#define tTimer          data[1]
#define tBlendCount     data[2]
#define tBgPriorityRank data[3]
#define tShadowTop      data[4]
#define tShadowBottom   data[5]
#define tMonTop         data[6]
#define tMonBottom      data[7]
#define tShadowTopEnd   data[8]
#define tBgY            data[10]
#define tBlendA         data[11]
#define tBlendB         data[12]
#define tMonHeight      data[13]
#define tWinLeft        data[14]
#define tWinRight       data[15]

void AnimTask_MoveAttackerMementoShadow(u8 taskId)
{
    struct ScanlineEffectParams scanlineParams;
    struct BattleAnimBgData animBg;
    u16 i;
    u8 pos;
    int windowBgMask;
    struct Task *task = &gTasks[taskId];

    task->tMonBottom = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + 31;
    task->tMonTop = GetBattlerSpriteCoordAttr(gBattleAnimAttacker, BATTLER_COORD_ATTR_TOP) - 7;
    task->tShadowBottom = task->tMonBottom;
    task->tShadowTop = task->tMonTop;
    task->tMonHeight = (task->tMonBottom - task->tMonTop) << 8;

    pos = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
    task->tWinLeft = pos - 32;
    task->tWinRight = pos + 32;

    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        task->tShadowTopEnd = -12;
    else
        task->tShadowTopEnd = -64;

    task->tBgPriorityRank = GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker);
    if (task->tBgPriorityRank == 1)
    {
        GetBattleAnimBg1Data(&animBg);
        task->tBgY = gBattle_BG1_Y;
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG1);
        FillPalette(RGB_BLACK, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);
        scanlineParams.dmaDest = &REG_BG1VOFS;
        windowBgMask = WINOUT_WIN01_BG1;
        if (!IsContest())
            gBattle_BG2_X += DISPLAY_WIDTH;
    }
    else
    {
        task->tBgY = gBattle_BG2_Y;
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG2);
        FillPalette(RGB_BLACK, BG_PLTT_ID(9), PLTT_SIZE_4BPP);
        scanlineParams.dmaDest = &REG_BG2VOFS;
        windowBgMask = WINOUT_WIN01_BG2;
        if (!IsContest())
            gBattle_BG1_X += DISPLAY_WIDTH;
    }

    scanlineParams.dmaControl = SCANLINE_EFFECT_DMACNT_16BIT;
    scanlineParams.initState = 1;
    scanlineParams.unused9 = 0;
    task->tBlendA = 0;
    task->tBlendB = 16;
    task->tState = 0;
    task->tTimer = 0;
    task->tBlendCount = 0;
    SetAllBattlersSpritePriority(3);
    for (i = 0; i < 112; i++)
    {
        gScanlineEffectRegBuffers[0][i] = task->tBgY;
        gScanlineEffectRegBuffers[1][i] = task->tBgY;
    }

    ScanlineEffect_SetParams(scanlineParams);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR | (windowBgMask ^ (WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR)));
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR);
    gBattle_WIN0H = (task->tWinLeft << 8) | task->tWinRight;
    gBattle_WIN0V = DISPLAY_HEIGHT;

    task->func = AnimTask_MoveAttackerMementoShadow_Step;
}

static void AnimTask_MoveAttackerMementoShadow_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            if (++task->tBlendCount & 1)
            {
                if (task->tBlendA != 12)
                    task->tBlendA++;
            }
            else
            {
                if (task->tBlendB != 8)
                    task->tBlendB--;
            }

            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));

            if (task->tBlendA == 12 && task->tBlendB == 8)
                task->tState++;
        }
        break;
    case 1:
        task->tShadowTop -= 8;
        DoMementoShadowEffect(task);

        if (task->tShadowTop < task->tShadowTopEnd)
            task->tState++;
        break;
    case 2:
        task->tShadowTop -= 8;
        DoMementoShadowEffect(task);
        task->tWinLeft += 4;
        task->tWinRight -= 4;

        if (task->tWinLeft >= task->tWinRight)
            task->tWinLeft = task->tWinRight;

        gBattle_WIN0H = (task->tWinLeft << 8) | task->tWinRight;

        if (task->tWinLeft == task->tWinRight)
            task->tState++;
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

void AnimTask_MoveTargetMementoShadow(u8 taskId)
{
    struct BattleAnimBgData animBg;
    struct ScanlineEffectParams scanlineParams;
    u8 x;
    u16 i;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (IsContest() == TRUE)
        {
            gBattle_WIN0H = 0;
            gBattle_WIN0V = 0;
            SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR);
            SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR | WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
            DestroyAnimVisualTask(taskId);
        }
        else
        {
            task->tBgPriorityRank = GetBattlerSpriteBGPriorityRank(gBattleAnimTarget);
            if (task->tBgPriorityRank == 1)
            {
                SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG1);
                gBattle_BG2_X += DISPLAY_WIDTH;
            }
            else
            {
                SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG2);
                gBattle_BG1_X += DISPLAY_WIDTH;
            }

            task->tState++;
        }
        break;
    case 1:
        if (task->tBgPriorityRank == 1)
        {
            GetBattleAnimBg1Data(&animBg);
            task->tBgY = gBattle_BG1_Y;
            FillPalette(RGB_BLACK, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);
        }
        else
        {
            task->tBgY = gBattle_BG2_Y;
            FillPalette(RGB_BLACK, BG_PLTT_ID(9), PLTT_SIZE_4BPP);
        }

        SetAllBattlersSpritePriority(3);
        task->tState++;
        break;
    case 2:
        task->tMonBottom = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + 31;
        task->tMonTop = GetBattlerSpriteCoordAttr(gBattleAnimTarget, BATTLER_COORD_ATTR_TOP) - 7;
        task->tMonHeight = (task->tMonBottom - task->tMonTop) << 8;
        x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        task->tWinLeft = x - 4;
        task->tWinRight = x + 4;

        if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
            task->tShadowTopEnd = -12;
        else
            task->tShadowTopEnd = -64;

        task->tShadowTop = task->tShadowTopEnd;
        task->tShadowBottom = task->tShadowTopEnd;
        task->tBlendA = 12;
        task->tBlendB = 8;
        task->tState++;
        break;
    case 3:
        if (task->tBgPriorityRank == 1)
            scanlineParams.dmaDest = &REG_BG1VOFS;
        else
            scanlineParams.dmaDest = &REG_BG2VOFS;

        for (i = 0; i < 112; i++)
        {
            gScanlineEffectRegBuffers[0][i] = task->tBgY + (159 - i);
            gScanlineEffectRegBuffers[1][i] = task->tBgY + (159 - i);
        }

        scanlineParams.dmaControl = SCANLINE_EFFECT_DMACNT_16BIT;
        scanlineParams.initState = 1;
        scanlineParams.unused9 = 0;
        ScanlineEffect_SetParams(scanlineParams);
        task->tState++;
        break;
    case 4:
        if (task->tBgPriorityRank == 1)
            SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR | WINOUT_WIN01_BG0 | WINOUT_WIN01_BG2 | WINOUT_WIN01_BG3 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
        else
            SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR | WINOUT_WIN01_BG0 | WINOUT_WIN01_BG1 | WINOUT_WIN01_BG3 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);

        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR);
        gBattle_WIN0H = (task->tWinLeft << 8) | task->tWinRight;
        gBattle_WIN0V = DISPLAY_HEIGHT;

        task->tState = 0;
        task->tTimer = 0;
        task->tBlendCount = 0;
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(12, 8));
        task->func = AnimTask_MoveTargetMementoShadow_Step;
        break;
    }
}

static void AnimTask_MoveTargetMementoShadow_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tShadowBottom += 8;
        if (task->tShadowBottom >=  task->tMonBottom)
            task->tShadowBottom = task->tMonBottom;

        DoMementoShadowEffect(task);
        if (task->tShadowBottom == task->tMonBottom)
            task->tState++;
        break;
    case 1:
        if (task->tWinRight - task->tWinLeft < 0x40)
        {
            task->tWinLeft -= 4;
            task->tWinRight += 4;
        }
        else
        {
            task->tTimer = 1;
        }

        gBattle_WIN0H = (task->tWinLeft << 8) | task->tWinRight;
        task->tShadowTop += 8;
        if (task->tShadowTop >= task->tMonTop)
            task->tShadowTop = task->tMonTop;

        DoMementoShadowEffect(task);
        if (task->tShadowTop == task->tMonTop && task->tTimer)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 2:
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
                task->tState++;
        }
        break;
    case 3:
        gScanlineEffect.state = 3;
        task->tState++;
        break;
    case 4:
        gBattle_WIN0H = 0;
        gBattle_WIN0V = 0;
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR | WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

static void DoMementoShadowEffect(struct Task *task)
{
    int sourceYStep, sourceYFixed;
    s16 shadowHeight;
    s16 i;
    int offscreenYScroll;

    shadowHeight = task->tShadowBottom - task->tShadowTop;
    if (shadowHeight != 0)
    {
        sourceYStep = task->tMonHeight / shadowHeight;
        sourceYFixed = task->tMonTop << 8;

        for (i = 0; i < task->tShadowTop; i++)
        {
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = task->tBgY - (i - 159);
        }

        for (i = task->tShadowTop; i <= task->tShadowBottom; i++)
        {
            if (i >= 0)
            {
                s16 yOffset = (sourceYFixed >> 8) - i;
                gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = yOffset + task->tBgY;
            }

            sourceYFixed += sourceYStep;
        }

        offscreenYScroll = task->tBgY - (i - 159);
        while (i < task->tMonBottom)
        {
            if (i >= 0)
            {
                gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = offscreenYScroll;
                offscreenYScroll--;
            }
            i++;
        }
    }
    else
    {
        offscreenYScroll = task->tBgY + 159;
        for (i = 0; i < 112; i++)
        {
            gScanlineEffectRegBuffers[0][i] = offscreenYScroll;
            gScanlineEffectRegBuffers[1][i] = offscreenYScroll;
            offscreenYScroll--;
        }
    }
}

#undef tState
#undef tTimer
#undef tBlendCount
#undef tBgPriorityRank
#undef tShadowTop
#undef tShadowBottom
#undef tMonTop
#undef tMonBottom
#undef tShadowTopEnd
#undef tBgY
#undef tBlendA
#undef tBlendB
#undef tMonHeight
#undef tWinLeft
#undef tWinRight

static void SetAllBattlersSpritePriority(u8 priority)
{
    u16 i;

    for (i = 0; i < MAX_BATTLERS_COUNT; i++)
    {
        u8 spriteId = GetAnimBattlerSpriteId(i);
        if (spriteId != SPRITE_NONE)
            gSprites[spriteId].oam.priority = priority;
    }
}

void AnimTask_InitMementoShadow(u8 taskId)
{
    bool8 toBG2;
    if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
        toBG2 = FALSE;
    else
        toBG2 = TRUE;
    MoveBattlerSpriteToBG(gBattleAnimAttacker, toBG2, TRUE);
    gSprites[gBattlerSpriteIds[gBattleAnimAttacker]].invisible = FALSE;
    if (IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
    {
        MoveBattlerSpriteToBG(BATTLE_PARTNER(gBattleAnimAttacker), toBG2 ^ 1, TRUE);
        gSprites[gBattlerSpriteIds[BATTLE_PARTNER(gBattleAnimAttacker)]].invisible = FALSE;
    }
    DestroyAnimVisualTask(taskId);
}

void AnimTask_MementoHandleBg(u8 taskId)
{
    bool8 toBG2;
    if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
        toBG2 = FALSE;
    else
        toBG2 = TRUE;
    ResetBattleAnimBg(toBG2);
    if (IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
        ResetBattleAnimBg(toBG2 ^ 1);
    DestroyAnimVisualTask(taskId);
}
