#include "global.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "palette.h"
#include "sound.h"
#include "task.h"
#include "trig.h"
#include "constants/rgb.h"
#include "constants/songs.h"

static void AnimFallingRock(struct Sprite *);
static void AnimFallingRock_Step(struct Sprite *);
static void AnimRockFragment(struct Sprite *);
static void AnimFlyingSandCrescent(struct Sprite *);
static void AnimRaiseSprite(struct Sprite *);
static void AnimTask_Rollout_Step(u8 taskId);
static void AnimRolloutParticle(struct Sprite *);
static void AnimRockTomb(struct Sprite *);
static void AnimRockTomb_Step(struct Sprite *sprite);
static void AnimRockBlastRock(struct Sprite *);
static void AnimRockScatter(struct Sprite *);
static void AnimRockScatter_Step(struct Sprite *sprite);
static void AnimParticleInVortex(struct Sprite *);
static void AnimParticleInVortex_Step(struct Sprite *sprite);
static void AnimTask_LoadSandstormBackground_Step(u8 taskId);
static void CreateRolloutDirtSprite(struct Task *task);
static u8 GetRolloutCounter(void);

static const union AnimCmd sAnim_FlyingRock_0[] =
{
    ANIMCMD_FRAME(32, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_FlyingRock_1[] =
{
    ANIMCMD_FRAME(48, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_FlyingRock_2[] =
{
    ANIMCMD_FRAME(64, 1),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_FlyingRock[] =
{
    sAnim_FlyingRock_0,
    sAnim_FlyingRock_1,
    sAnim_FlyingRock_2,
};

const struct SpriteTemplate gFallingRockSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_FlyingRock,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFallingRock,
};

const struct SpriteTemplate gRockFragmentSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_FlyingRock,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRockFragment,
};

const struct SpriteTemplate gSwirlingDirtSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUD_SAND,
    .paletteTag = ANIM_TAG_MUD_SAND,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimParticleInVortex,
};

static const union AffineAnimCmd sAffineAnim_Whirlpool[] =
{
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, 0, 0),
    AFFINEANIMCMD_FRAME(0x2, 0xFFFD, 0, 5),
    AFFINEANIMCMD_FRAME(0xFFFE, 0x3, 0, 5),
    AFFINEANIMCMD_JUMP(1),
};

static const union AffineAnimCmd *const sAffineAnims_Whirlpool[] =
{
    sAffineAnim_Whirlpool,
};

const struct SpriteTemplate gWhirlpoolSpriteTemplate =
{
    .tileTag = ANIM_TAG_WATER_ORB,
    .paletteTag = ANIM_TAG_WATER_ORB,
    .oam = &gOamData_AffineNormal_ObjBlend_16x16,
    .anims = gAnims_WaterMudOrb,
    .images = NULL,
    .affineAnims = sAffineAnims_Whirlpool,
    .callback = AnimParticleInVortex,
};

const struct SpriteTemplate gFireSpinSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_EMBER,
    .paletteTag = ANIM_TAG_SMALL_EMBER,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gAnims_BasicFire,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimParticleInVortex,
};

const struct SpriteTemplate gFlyingSandCrescentSpriteTemplate =
{
    .tileTag = ANIM_TAG_FLYING_DIRT,
    .paletteTag = ANIM_TAG_FLYING_DIRT,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFlyingSandCrescent,
};

static const struct Subsprite sFlyingSandSubsprites[] =
{
    {.x = -16, .y = 0, .shape = SPRITE_SHAPE(32x16), .size = SPRITE_SIZE(32x16), .tileOffset = 0, .priority = 1},
    {.x =  16, .y = 0, .shape = SPRITE_SHAPE(32x16), .size = SPRITE_SIZE(32x16), .tileOffset = 8, .priority = 1},
};

static const struct SubspriteTable sFlyingSandSubspriteTable[] =
{
    {ARRAY_COUNT(sFlyingSandSubsprites), sFlyingSandSubsprites},
};

static const union AnimCmd sAnim_Rock_Biggest[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_Rock_Bigger[] =
{
    ANIMCMD_FRAME(16, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_Rock_Big[] =
{
    ANIMCMD_FRAME(32, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_Rock_Small[] =
{
    ANIMCMD_FRAME(48, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_Rock_Smaller[] =
{
    ANIMCMD_FRAME(64, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_Rock_Smallest[] =
{
    ANIMCMD_FRAME(80, 1),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_BasicRock[] =
{
    sAnim_Rock_Biggest,
    sAnim_Rock_Bigger,
    sAnim_Rock_Big,
    sAnim_Rock_Small,
    sAnim_Rock_Smaller,
    sAnim_Rock_Smallest,
};

const struct SpriteTemplate gAncientPowerRockSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_BasicRock,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRaiseSprite,
};

const struct SpriteTemplate gRolloutMudSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUD_SAND,
    .paletteTag = ANIM_TAG_MUD_SAND,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRolloutParticle,
};

const struct SpriteTemplate gRolloutRockSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRolloutParticle,
};

const struct SpriteTemplate gRockTombRockSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_BasicRock,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRockTomb,
};

static const union AffineAnimCmd sAffineAnim_BasicRock_0[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, -5, 5),
    AFFINEANIMCMD_JUMP(0),
};

static const union AffineAnimCmd sAffineAnim_BasicRock_1[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 5, 5),
    AFFINEANIMCMD_JUMP(0),
};

static const union AffineAnimCmd *const sAffineAnims_BasicRock[] =
{
    sAffineAnim_BasicRock_0,
    sAffineAnim_BasicRock_1,
};

const struct SpriteTemplate gRockBlastRockSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = sAnims_BasicRock,
    .images = NULL,
    .affineAnims = sAffineAnims_BasicRock,
    .callback = AnimRockBlastRock,
};

const struct SpriteTemplate gRockScatterSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = sAnims_BasicRock,
    .images = NULL,
    .affineAnims = sAffineAnims_BasicRock,
    .callback = AnimRockScatter,
};

const struct SpriteTemplate gTwisterRockSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = &sAnims_BasicRock[4],
    .images = NULL,
    .affineAnims = sAffineAnims_BasicRock,
    .callback = AnimMoveTwisterParticle,
};

const struct SpriteTemplate gWeatherBallRockDownSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROCKS,
    .paletteTag = ANIM_TAG_ROCKS,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = &sAnims_BasicRock[2],
    .images = NULL,
    .affineAnims = sAffineAnims_BasicRock,
    .callback = AnimWeatherBallDown,
};

#define sOffsetX data[5] // Also the amplitude of the bounce

static void AnimFallingRock(struct Sprite *sprite)
{
    CMD_ARGS(x, animation, offsetX, targetBoth);

    if (cmd->targetBoth != 0)
        SetAverageBattlerPositions(gBattleAnimTarget, FALSE, &sprite->x, &sprite->y);

    sprite->x += cmd->x;
    sprite->y += 14;

    StartSpriteAnim(sprite, cmd->animation);
    AnimateSprite(sprite);

    sprite->sCircle_Pos = 0;
    sprite->sCircle_Amplitude = 0;
    sprite->sCircle_Speed = 4;
    sprite->sCircle_Duration = 16;
    sprite->sCircle_AmplitudeY = -70;
    sprite->sOffsetX = cmd->offsetX;

    StoreSpriteCallbackInData6(sprite, AnimFallingRock_Step);
    sprite->callback = TranslateSpriteInEllipse;
    sprite->callback(sprite);
}

static void AnimFallingRock_Step(struct Sprite *sprite)
{
    sprite->x += sprite->sOffsetX;

    sprite->sCircle_Pos = 192;
    sprite->sCircle_Amplitude = sprite->sOffsetX;
    sprite->sCircle_Speed = 4;
    sprite->sCircle_Duration = 32;
    sprite->sCircle_AmplitudeY = -24;

    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
    sprite->callback = TranslateSpriteInEllipse;
    sprite->callback(sprite);
}

#undef sOffsetX

// Animates the rock particles that are shown on the impact for Rock Blast / Rock Smash
static void AnimRockFragment(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration, animation);

    StartSpriteAnim(sprite, cmd->animation);
    AnimateSprite(sprite);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x -= cmd->x;
    else
        sprite->x += cmd->x;

    sprite->y += cmd->y;

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = sprite->x + cmd->targetX;
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = sprite->y + cmd->targetY;

    InitSpriteDataForLinearTranslation(sprite);
    sprite->sLinear_X = 0;
    sprite->sLinear_Y = 0;

    sprite->callback = TranslateSpriteLinearFixedPoint;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
}

#define sDuration   data[0]
#define sRiseSpeed  data[1]
#define sAngleSpeed data[2]
#define sAmplitude  data[3]
#define sRiseY      data[4] // 8 bits of fraction
#define sAngle      data[5]

// Swirls particle in vortex. Used for moves like Fire Spin or Sand Tomb
static void AnimParticleInVortex(struct Sprite *sprite)
{
    CMD_ARGS(x, y, riseSpeed, duration, angleSpeed, amplitude, relativeTo);

    if (cmd->relativeTo == ANIM_ATTACKER)
        InitSpritePosToAnimAttacker(sprite, FALSE);
    else
        InitSpritePosToAnimTarget(sprite, FALSE);

    sprite->sDuration = cmd->duration;
    sprite->sRiseSpeed = cmd->riseSpeed;
    sprite->sAngleSpeed = cmd->angleSpeed;
    sprite->sAmplitude = cmd->amplitude;

    sprite->callback = AnimParticleInVortex_Step;
}

static void AnimParticleInVortex_Step(struct Sprite *sprite)
{
    sprite->sRiseY += sprite->sRiseSpeed;
    sprite->y2 = -(sprite->sRiseY >> 8);
    sprite->x2 = Sin(sprite->sAngle, sprite->sAmplitude);
    sprite->sAngle = (sprite->sAngle + sprite->sAngleSpeed) & 0xFF;

    if (--sprite->sDuration == -1)
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sDuration
#undef sRiseSpeed
#undef sAngleSpeed
#undef sAmplitude
#undef sRiseY
#undef sAngle

#define tScrollRight    data[0]
#define tBlendTimer     data[10]
#define tBlend          data[11]
#define tFullAlphaTimer data[11] // not a typo; this data field is used for multiple purposes
#define tState          data[12]

void AnimTask_LoadSandstormBackground(u8 taskId)
{
    CMD_ARGS(scrollRightIfOpponent);

    int scrollRight;
    struct BattleAnimBgData animBg;

    scrollRight = 0;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG1 | BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
    SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
    SetAnimBgAttribute(1, BG_ANIM_SCREEN_SIZE, 0);

    if (!IsContest())
        SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 1);

    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    SetGpuReg(REG_OFFSET_BG1HOFS, gBattle_BG1_X);
    SetGpuReg(REG_OFFSET_BG1VOFS, gBattle_BG1_Y);

    GetBattleAnimBg1Data(&animBg);
    AnimLoadCompressedBgGfx(animBg.bgId, gBattleAnimBgImage_Sandstorm, animBg.tilesOffset);
    AnimLoadCompressedBgTilemapHandleContest(&animBg, gBattleAnimBgTilemap_Sandstorm, FALSE);
    LoadCompressedPalette(gBattleAnimSpritePal_FlyingDirt, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);

    if (cmd->scrollRightIfOpponent && GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        scrollRight = 1;

    gTasks[taskId].tScrollRight = scrollRight;
    gTasks[taskId].func = AnimTask_LoadSandstormBackground_Step;
}

static void AnimTask_LoadSandstormBackground_Step(u8 taskId)
{
    struct BattleAnimBgData animBg;

    if (gTasks[taskId].tScrollRight == 0)
        gBattle_BG1_X += -6;
    else
        gBattle_BG1_X += 6;

    gBattle_BG1_Y += -1;

    switch (gTasks[taskId].tState)
    {
    case 0:
        if (++gTasks[taskId].tBlendTimer == 4)
        {
            gTasks[taskId].tBlendTimer = 0;
            gTasks[taskId].tBlend++;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));
            if (gTasks[taskId].tBlend == 7)
            {
                gTasks[taskId].tState++;
                gTasks[taskId].tFullAlphaTimer = 0;
            }
        }
        break;
    case 1:
        if (++gTasks[taskId].tFullAlphaTimer == 101)
        {
            gTasks[taskId].tBlend = 7;
            gTasks[taskId].tState++;
        }
        break;
    case 2:
        if (++gTasks[taskId].tBlendTimer == 4)
        {
            gTasks[taskId].tBlendTimer = 0;
            gTasks[taskId].tBlend--;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));
            if (gTasks[taskId].tBlend == 0)
            {
                gTasks[taskId].tState++;
                gTasks[taskId].tFullAlphaTimer = 0;
            }
        }
        break;
    case 3:
        GetBattleAnimBg1Data(&animBg);
        ClearBattleAnimBg(animBg.bgId);
        gTasks[taskId].tState++;
        break;
    case 4:
        if (!IsContest())
            SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 0);

        gBattle_BG1_X = 0;
        gBattle_BG1_Y = 0;
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tScrollRight
#undef tBlendTimer
#undef tBlend
#undef tFullAlphaTimer
#undef tState

// Animates the sprites that fly diagonally across the screen
// in Sandstorm and Heat Wave.

#define sState       data[0]
#define sVelocityX   data[1] // 256ths of a pixel // init'd from gBattleAnimArgs[1]
#define sVelocityY   data[2] // 256ths of a pixel // init'd from gBattleAnimArgs[2]
#define sFractionalX data[3] // 256ths of a pixel
#define sFractionalY data[4] // 256ths of a pixel
#define sMirroredX   data[5] // init'd from gBattleAnimArgs[3]

// The fields named "velocity" are arguably more like "acceleration," 
// and the fields named "fractional" are arguably more like "velocity."
//
// ...is what I WOULD say if the "fractional" fields weren't AND'd with 
// 0xFF after every frame.

static void AnimFlyingSandCrescent(struct Sprite *sprite)
{
    CMD_ARGS(y, velocityX, velocityY, mirrorIfOpponent);

    if (sprite->sState == 0)
    {
        if (cmd->mirrorIfOpponent != 0 && GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        {
            sprite->x = DISPLAY_WIDTH + 64;
            cmd->velocityX = -cmd->velocityX;
            sprite->sMirroredX = 1;
            sprite->oam.matrixNum = ST_OAM_HFLIP;
        }
        else
        {
            sprite->x = -64;
        }

        sprite->y = cmd->y;
        SetSubspriteTables(sprite, sFlyingSandSubspriteTable);
        sprite->sVelocityX = cmd->velocityX;
        sprite->sVelocityY = cmd->velocityY;
        sprite->sState++;
    }
    else
    {
        sprite->sFractionalX += sprite->sVelocityX;
        sprite->sFractionalY += sprite->sVelocityY;
        sprite->x2 += (sprite->sFractionalX >> 8);
        sprite->y2 += (sprite->sFractionalY >> 8);
        sprite->sFractionalX &= 0xFF;
        sprite->sFractionalY &= 0xFF;

        if (sprite->sMirroredX == 0)
        {
            if (sprite->x + sprite->x2 > DISPLAY_WIDTH + 32)
            {
                sprite->callback = DestroyAnimSprite;
            }
        }
        else if (sprite->x + sprite->x2 < -32)
        {
            sprite->callback = DestroyAnimSprite;
        }
    }
}

#undef sState
#undef sVelocityX
#undef sVelocityY
#undef sFractionalX
#undef sFractionalY
#undef sMirroredX

// Animates the rising rocks in Ancient Power.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: terminal y offset
// arg 3: duration
// arg 4: sprite size [1,5]
static void AnimRaiseSprite(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetY, duration, animation);

    StartSpriteAnim(sprite, cmd->animation);
    InitSpritePosToAnimAttacker(sprite, FALSE);

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = sprite->x;
    sprite->sTransl_DestY = sprite->y + cmd->targetY;

    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define tRolloutState           data[0]
#define tRolloutTurn            data[1]
#define tDirtX                  data[2]
#define tDirtY                  data[3]
#define tTravelXStep            data[4]
#define tTravelYStep            data[5]
#define tBattlerXOffset         data[6]
#define tBattlerYOffset         data[7]
#define tTravelFramesLeft       data[8]
#define tRolloutTimer           data[9]
#define tDirtSpawnDelay         data[10]
#define tWaitCount              data[11]
#define tDirtDirection          data[12]
#define tPan                    data[13]
#define tPanStep                data[14]
#define tRolloutSpriteId        data[15]

void AnimTask_Rollout(u8 taskId)
{
    u16 startX, startY, targetX, targetY;
    u8 rolloutCounter;
    s16 startPan, targetPan;
    struct Task *task;

    task = &gTasks[taskId];

    startX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    startY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + 24;
    targetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    targetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + 24;

    if (BATTLE_PARTNER(gBattleAnimAttacker) == gBattleAnimTarget)
        targetY = startY;

    rolloutCounter = GetRolloutCounter();
    if (rolloutCounter == 1)
        task->tTravelFramesLeft = 32;
    else
        task->tTravelFramesLeft = 48 - (rolloutCounter * 8);

    task->tRolloutState = 0;
    task->tWaitCount = 0;
    task->tRolloutTimer = 0;
    task->tDirtDirection = 1;
    task->tDirtSpawnDelay = (task->tTravelFramesLeft / 8) - 1;
    task->tDirtX = startX * 8;
    task->tDirtY = startY * 8;
    task->tTravelXStep = ((targetX - startX) * 8) / task->tTravelFramesLeft;
    task->tTravelYStep = ((targetY - startY) * 8) / task->tTravelFramesLeft;
    task->tBattlerXOffset = 0;
    task->tBattlerYOffset = 0;

    startPan = BattleAnimAdjustPanning(SOUND_PAN_ATTACKER);
    targetPan = BattleAnimAdjustPanning(SOUND_PAN_TARGET);

    task->tPan = startPan;
    task->tPanStep = (targetPan - startPan) / task->tTravelFramesLeft;
    task->tRolloutTurn = rolloutCounter;
    task->tRolloutSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);

    task->func = AnimTask_Rollout_Step;
}

static void AnimTask_Rollout_Step(u8 taskId)
{
    struct Task *task;

    task = &gTasks[taskId];

    switch (task->tRolloutState)
    {
    case 0:
        task->tBattlerXOffset -= task->tTravelXStep;
        task->tBattlerYOffset -= task->tTravelYStep;
        gSprites[task->tRolloutSpriteId].x2 = task->tBattlerXOffset >> 3;
        gSprites[task->tRolloutSpriteId].y2 = task->tBattlerYOffset >> 3;

        if (++task->tRolloutTimer == 10)
        {
            // Count down the pause before reusing this slot to track dirt sprites.
            task->tWaitCount = 20;
            task->tRolloutState++;
        }

        PlaySE12WithPanning(SE_M_HEADBUTT, task->tPan);
        break;
    case 1:
        if (--task->tWaitCount == 0)
            task->tRolloutState++;
        break;
    case 2:
        if (--task->tRolloutTimer != 0)
        {
            task->tBattlerXOffset += task->tTravelXStep;
            task->tBattlerYOffset += task->tTravelYStep;
        }
        else
        {
            task->tBattlerXOffset = 0;
            task->tBattlerYOffset = 0;
            task->tRolloutState++;
        }

        gSprites[task->tRolloutSpriteId].x2 = task->tBattlerXOffset >> 3;
        gSprites[task->tRolloutSpriteId].y2 = task->tBattlerYOffset >> 3;
        break;
    case 3:
        task->tDirtX += task->tTravelXStep;
        task->tDirtY += task->tTravelYStep;
        if (++task->tRolloutTimer >= task->tDirtSpawnDelay)
        {
            task->tRolloutTimer = 0;
            CreateRolloutDirtSprite(task);
            task->tPan += task->tPanStep;
            PlaySE12WithPanning(SE_M_DIG, task->tPan);
        }

        if (--task->tTravelFramesLeft == 0)
        {
            task->tRolloutState++;
        }
        break;
    case 4:
        if (task->tWaitCount == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

static void CreateRolloutDirtSprite(struct Task *task)
{
    const struct SpriteTemplate *spriteTemplate;
    int tileOffset;
    u16 x, y;
    u8 spriteId;

    switch (task->tRolloutTurn)
    {
    case 1:
        spriteTemplate = &gRolloutMudSpriteTemplate;
        tileOffset = 0;
        break;
    case 2:
    case 3:
        spriteTemplate = &gRolloutRockSpriteTemplate;
        tileOffset = 80;
        break;
    case 4:
        spriteTemplate = &gRolloutRockSpriteTemplate;
        tileOffset = 64;
        break;
    case 5:
        spriteTemplate = &gRolloutRockSpriteTemplate;
        tileOffset = 48;
        break;
    default:
        return;
    }

    x = task->tDirtX >> 3;
    y = task->tDirtY >> 3;
    x += (task->tDirtDirection * 4);

    spriteId = CreateSprite(spriteTemplate, x, y, 35);
    if (spriteId != MAX_SPRITES)
    {
        gSprites[spriteId].sTransl_Duration = 18;
        gSprites[spriteId].sTransl_DestX = ((task->tDirtDirection * 20) + x) + (task->tRolloutTurn * 3);
        gSprites[spriteId].sTransl_DestY = y;
        gSprites[spriteId].sTransl_ArcAmpl = -16 - (task->tRolloutTurn * 2);
        gSprites[spriteId].oam.tileNum += tileOffset;

        InitAnimArcTranslation(&gSprites[spriteId]);
        task->tWaitCount++;
    }

    task->tDirtDirection *= -1;
}

static void AnimRolloutParticle(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
    {
        u8 taskId = FindTaskIdByFunc(AnimTask_Rollout_Step);
        if (taskId != TASK_NONE)
            gTasks[taskId].tWaitCount--;

        DestroySprite(sprite);
    }
}

#undef tRolloutState
#undef tRolloutTurn
#undef tDirtX
#undef tDirtY
#undef tTravelXStep
#undef tTravelYStep
#undef tBattlerXOffset
#undef tBattlerYOffset
#undef tTravelFramesLeft
#undef tRolloutTimer
#undef tDirtSpawnDelay
#undef tWaitCount
#undef tDirtDirection
#undef tPan
#undef tPanStep
#undef tRolloutSpriteId

static u8 GetRolloutCounter(void)
{
    u8 rolloutTurn = gAnimDisableStructPtr->rolloutTimerStartValue - gAnimDisableStructPtr->rolloutTimer;
    u8 zeroBasedTurn = rolloutTurn - 1;
    if (zeroBasedTurn > 4)
        rolloutTurn = 1;

    return rolloutTurn;
}

#define sFallSpeed data[0]
#define sDuration  data[1]
#define sOffsetY   data[2]
#define sFallY     data[3] // Starts negative, falls to 0

static void AnimRockTomb(struct Sprite *sprite)
{
    CMD_ARGS(x, y, fallDistance, duration, animation);

    StartSpriteAnim(sprite, cmd->animation);

    sprite->x2 = cmd->x;
    sprite->sOffsetY = cmd->y;
    sprite->sFallY -= cmd->fallDistance;
    sprite->sFallSpeed = 3;
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimRockTomb_Step;
    sprite->invisible = TRUE;
}

static void AnimRockTomb_Step(struct Sprite *sprite)
{
    sprite->invisible = FALSE;
    if (sprite->sFallY != 0)
    {
        sprite->y2 = sprite->sOffsetY + sprite->sFallY;
        sprite->sFallY += sprite->sFallSpeed;
        sprite->sFallSpeed++;
        if (sprite->sFallY > 0)
        {
            sprite->sFallY = 0;
        }
    }
    else
    {
        if (--sprite->sDuration == 0)
            DestroyAnimSprite(sprite);
    }
}

#undef sFallSpeed
#undef sDuration
#undef sOffsetY
#undef sFallY

static void AnimRockBlastRock(struct Sprite *sprite)
{
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT)
        StartSpriteAffineAnim(sprite, 1);

    TranslateAnimSpriteToTargetMonLocation(sprite);
}

#define sAngle     data[0]
#define sSpeedX    data[1]
#define sSpeedY    data[2]
#define sX         data[3]
#define sY         data[4]
#define sArcHeight data[5]

static void AnimRockScatter(struct Sprite *sprite)
{
    CMD_ARGS(x, y, arcHeight, animation);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
    sprite->x += cmd->x;
    sprite->y += cmd->y;

    sprite->sSpeedX = cmd->x;
    sprite->sSpeedY = cmd->y;
    sprite->sArcHeight = cmd->arcHeight;

    StartSpriteAnim(sprite, cmd->animation);
    sprite->callback = AnimRockScatter_Step;
}

static void AnimRockScatter_Step(struct Sprite *sprite)
{
    sprite->sAngle += 8;
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;

    sprite->x2 += sprite->sX / 40;
    sprite->y2 -= Sin(sprite->sAngle, sprite->sArcHeight);

    if (sprite->sAngle > 140)
        DestroyAnimSprite(sprite);
}

#undef sAngle
#undef sSpeedX
#undef sSpeedY
#undef sX
#undef sY
#undef sArcHeight

void AnimTask_GetSeismicTossDamageLevel(u8 taskId)
{
    if (gAnimMoveDmg < 33)
        gBattleAnimArgs[ARG_RET_ID] = 0;
    if ((u32)gAnimMoveDmg - 33 < 33)
        gBattleAnimArgs[ARG_RET_ID] = 1;
    if (gAnimMoveDmg > 65)
        gBattleAnimArgs[ARG_RET_ID] = 2;

    DestroyAnimVisualTask(taskId);
}

#define tTimer data[0]
#define tSpeed data[1]

void AnimTask_MoveSeismicTossBg(u8 taskId)
{
    if (gTasks[taskId].tTimer == 0)
    {
        UpdateAnimBg3ScreenSize(FALSE);
        gTasks[taskId].tSpeed = 200;
    }

    gBattle_BG3_Y += gTasks[taskId].tSpeed / 10;
    gTasks[taskId].tSpeed -= 3;

    if (gTasks[taskId].tTimer == 120)
    {
        UpdateAnimBg3ScreenSize(TRUE);
        DestroyAnimVisualTask(taskId);
    }

    gTasks[taskId].tTimer++;
}

#undef tTimer
#undef tSpeed

#define tInitialized data[0]
#define tAngle       data[1]
#define tBaseY       data[2]

void AnimTask_SeismicTossBgAccelerateDownAtEnd(u8 taskId)
{
    if (gTasks[taskId].tInitialized == 0)
    {
        UpdateAnimBg3ScreenSize(FALSE);
        gTasks[taskId].tInitialized++;
        gTasks[taskId].tBaseY = gBattle_BG3_Y;
    }

    gTasks[taskId].tAngle += 80;
    gTasks[taskId].tAngle &= 0xFF;
    gBattle_BG3_Y = gTasks[taskId].tBaseY + Cos(4, gTasks[taskId].tAngle);

    if (gBattleAnimArgs[7] == 0xFFF)
    {
        gBattle_BG3_Y = 0;
        UpdateAnimBg3ScreenSize(TRUE);
        DestroyAnimVisualTask(taskId);
    }
}

#undef tInitialized
#undef tAngle
#undef tBaseY
