#include "global.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "constants/rgb.h"
#include "trig.h"
#include "constants/songs.h"
#include "sound.h"

static void AnimLightning(struct Sprite *);
static void AnimLightning_Step(struct Sprite *);
static void AnimUnusedSpinningFist(struct Sprite *);
static void AnimUnusedSpinningFist_Step(struct Sprite *);
static void AnimUnusedCirclingShock(struct Sprite *);
static void AnimSparkElectricity(struct Sprite *);
static void AnimZapCannonSpark(struct Sprite *);
static void AnimZapCannonSpark_Step(struct Sprite *);
static void AnimThunderboltOrb(struct Sprite *);
static void AnimThunderboltOrb_Step(struct Sprite *);
static void AnimSparkElectricityFlashing(struct Sprite *);
static void AnimSparkElectricityFlashing_Step(struct Sprite *);
static void AnimElectricity(struct Sprite *);
static void AnimTask_ElectricBolt_Step(u8 taskId);
static void AnimElectricBoltSegment(struct Sprite *);
static void AnimThunderWave(struct Sprite *);
static void AnimThunderWave_Step(struct Sprite *);
static void AnimTask_ElectricChargingParticles_Step(u8 taskId);
static void AnimElectricChargingParticles(struct Sprite *);
static void AnimElectricChargingParticles_Step(struct Sprite *);
static void AnimGrowingChargeOrb(struct Sprite *);
static void AnimElectricPuff(struct Sprite *);
static void AnimVoltTackleOrbSlide(struct Sprite *);
static void AnimVoltTackleOrbSlide_Step(struct Sprite *);
static bool8 CreateVoltTackleBolt(struct Task *task, u8 taskId);
static void AnimVoltTackleBolt(struct Sprite *);
static void AnimGrowingShockWaveOrb(struct Sprite *);
static bool8 CreateShockWaveBoltSprite(struct Task *task, u8 taskId);
static void AnimShockWaveProgressingBolt(struct Sprite *);
static bool8 CreateShockWaveLightningSprite(struct Task *task, u8 taskId);
static void AnimShockWaveLightning(struct Sprite *sprite);

// Directions for shaking up/down or left/right in AnimTask_ShakeTargetInPattern
// Only first 10 values are ever accessed.
// First pattern results in larger shakes, second results in faster oscillation
static const s8 sShakeDirsPattern0[16] =
{
    -1, -1, 0, 1, 1, 0, 0, -1, -1, 1, 1, 0, 0, -1, 0, 1,
};

static const s8 sShakeDirsPattern1[16] =
{
    -1, 0, 1, 0, -1, 1, 0, -1, 0, 1, 0, -1, 0, 1, 0, 1,
};

static const union AnimCmd sAnim_Lightning[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(32, 8),
    ANIMCMD_FRAME(48, 5),
    ANIMCMD_FRAME(64, 5),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_Lightning[] =
{
    sAnim_Lightning,
};

const struct SpriteTemplate gLightningSpriteTemplate =
{
    .tileTag = ANIM_TAG_LIGHTNING,
    .paletteTag = ANIM_TAG_LIGHTNING,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_Lightning,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimLightning,
};

static const union AffineAnimCmd sAffineAnim_UnusedSpinningFist[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 20),
    AFFINEANIMCMD_FRAME(0x0, 0x0, -16, 60),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_UnusedSpinningFist[] =
{
    sAffineAnim_UnusedSpinningFist,
};

// Unused
static const struct SpriteTemplate sUnusedSpinningFistSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_UnusedSpinningFist,
    .callback = AnimUnusedSpinningFist,
};

static const union AnimCmd sAnim_UnusedCirclingShock[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(32, 5),
    ANIMCMD_FRAME(48, 5),
    ANIMCMD_FRAME(64, 5),
    ANIMCMD_FRAME(80, 5),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnims_UnusedCirclingShock[] =
{
    sAnim_UnusedCirclingShock,
};

// Unused
static const struct SpriteTemplate sUnusedCirclingShockSpriteTemplate =
{
    .tileTag = ANIM_TAG_SHOCK,
    .paletteTag = ANIM_TAG_SHOCK,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_UnusedCirclingShock,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimUnusedCirclingShock,
};

const struct SpriteTemplate gSparkElectricitySpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARK_2,
    .paletteTag = ANIM_TAG_SPARK_2,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSparkElectricity,
};

const struct SpriteTemplate gZapCannonBallSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLACK_BALL_2,
    .paletteTag = ANIM_TAG_BLACK_BALL_2,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = TranslateAnimSpriteToTargetMonLocation,
};

static const union AffineAnimCmd sAffineAnim_FlashingSpark[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 20, 1),
    AFFINEANIMCMD_JUMP(0),
};

static const union AffineAnimCmd *const sAffineAnims_FlashingSpark[] =
{
    sAffineAnim_FlashingSpark,
};

const struct SpriteTemplate gZapCannonSparkSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARK_2,
    .paletteTag = ANIM_TAG_SPARK_2,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_FlashingSpark,
    .callback = AnimZapCannonSpark,
};

static const union AnimCmd sAnim_ThunderboltOrb[] =
{
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_FRAME(16, 6),
    ANIMCMD_FRAME(32, 6),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnims_ThunderboltOrb[] =
{
    sAnim_ThunderboltOrb,
};

static const union AffineAnimCmd sAffineAnim_ThunderboltOrb[] =
{
    AFFINEANIMCMD_FRAME(0xE8, 0xE8, 0, 0),
    AFFINEANIMCMD_FRAME(0xFFF8, 0xFFF8, 0, 10),
    AFFINEANIMCMD_FRAME(0x8, 0x8, 0, 10),
    AFFINEANIMCMD_JUMP(1),
};

static const union AffineAnimCmd *const sAffineAnims_ThunderboltOrb[] =
{
    sAffineAnim_ThunderboltOrb,
};

const struct SpriteTemplate gThunderboltOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_SHOCK_3,
    .paletteTag = ANIM_TAG_SHOCK_3,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = sAnims_ThunderboltOrb,
    .images = NULL,
    .affineAnims = sAffineAnims_ThunderboltOrb,
    .callback = AnimThunderboltOrb,
};

const struct SpriteTemplate gSparkElectricityFlashingSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARK_2,
    .paletteTag = ANIM_TAG_SPARK_2,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_FlashingSpark,
    .callback = AnimSparkElectricityFlashing,
};

const struct SpriteTemplate gElectricitySpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARK_2,
    .paletteTag = ANIM_TAG_SPARK_2,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimElectricity,
};

const struct SpriteTemplate gElectricBoltSegmentSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARK,
    .paletteTag = ANIM_TAG_SPARK,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimElectricBoltSegment,
};

const struct SpriteTemplate gThunderWaveSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARK_H,
    .paletteTag = ANIM_TAG_SPARK_H,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimThunderWave,
};

static const s8 sElectricChargingParticleCoordOffsets[][2] =
{
    { 58, -60},
    {-56, -36},
    {  8, -56},
    {-16,  56},
    { 58, -10},
    {-58,  10},
    { 48, -18},
    {-8,   56},
    { 16, -56},
    {-58, -42},
    { 58,  30},
    {-48,  40},
    { 12, -48},
    { 48, -12},
    {-56,  18},
    { 48,  48},
};

static const union AnimCmd sAnim_ElectricChargingParticles_0[] =
{
    ANIMCMD_FRAME(3, 1),
    ANIMCMD_FRAME(2, 1),
    ANIMCMD_FRAME(1, 1),
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_ElectricChargingParticles_1[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(1, 5),
    ANIMCMD_FRAME(2, 5),
    ANIMCMD_FRAME(3, 5),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_ElectricChargingParticles[] =
{
    sAnim_ElectricChargingParticles_0,
    sAnim_ElectricChargingParticles_1,
};

const struct SpriteTemplate gElectricChargingParticlesSpriteTemplate =
{
    .tileTag = ANIM_TAG_ELECTRIC_ORBS,
    .paletteTag = ANIM_TAG_ELECTRIC_ORBS,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = sAnims_ElectricChargingParticles,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const union AffineAnimCmd sAffineAnim_GrowingElectricOrb_0[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x10, 0, 0),
    AFFINEANIMCMD_FRAME(0x4, 0x4, 0, 60),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_LOOP(0),
    AFFINEANIMCMD_FRAME(0xFFFC, 0xFFFC, 0, 5),
    AFFINEANIMCMD_FRAME(0x4, 0x4, 0, 5),
    AFFINEANIMCMD_LOOP(10),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_GrowingElectricOrb_1[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x10, 0, 0),
    AFFINEANIMCMD_FRAME(0x8, 0x8, 0, 30),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0xFFFC, 0xFFFC, 0, 5),
    AFFINEANIMCMD_FRAME(0x4, 0x4, 0, 5),
    AFFINEANIMCMD_JUMP(3),
};

static const union AffineAnimCmd sAffineAnim_GrowingElectricOrb_2[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x10, 0, 0),
    AFFINEANIMCMD_FRAME(0x8, 0x8, 0, 30),
    AFFINEANIMCMD_FRAME(0xFFF8, 0xFFF8, 0, 30),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_GrowingElectricOrb[] =
{
    sAffineAnim_GrowingElectricOrb_0,
    sAffineAnim_GrowingElectricOrb_1,
    sAffineAnim_GrowingElectricOrb_2,
};

const struct SpriteTemplate gGrowingChargeOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .paletteTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .oam = &gOamData_AffineNormal_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_GrowingElectricOrb,
    .callback = AnimGrowingChargeOrb,
};

static const union AnimCmd sAnim_ElectricPuff[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_FRAME(32, 3),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_ElectricPuff[] =
{
    sAnim_ElectricPuff,
};

const struct SpriteTemplate gElectricPuffSpriteTemplate =
{
    .tileTag = ANIM_TAG_ELECTRICITY,
    .paletteTag = ANIM_TAG_ELECTRICITY,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_ElectricPuff,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimElectricPuff,
};

const struct SpriteTemplate gVoltTackleOrbSlideSpriteTemplate =
{
    .tileTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .paletteTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .oam = &gOamData_AffineNormal_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_GrowingElectricOrb,
    .callback = AnimVoltTackleOrbSlide,
};

static const union AnimCmd sAnim_VoltTackleBolt_0[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_VoltTackleBolt_1[] =
{
    ANIMCMD_FRAME(2, 3),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_VoltTackleBolt_2[] =
{
    ANIMCMD_FRAME(4, 3),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_VoltTackleBolt_3[] =
{
    ANIMCMD_FRAME(6, 3),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_VoltTackleBolt[] =
{
    sAnim_VoltTackleBolt_0,
    sAnim_VoltTackleBolt_1,
    sAnim_VoltTackleBolt_2,
    sAnim_VoltTackleBolt_3,
};

static const union AffineAnimCmd sAffineAnim_VoltTackleBolt[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 64, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_VoltTackleBolt[] =
{
    sAffineAnim_VoltTackleBolt,
};

const struct SpriteTemplate gVoltTackleBoltSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARK,
    .paletteTag = ANIM_TAG_SPARK,
    .oam = &gOamData_AffineDouble_ObjNormal_8x16,
    .anims = sAnims_VoltTackleBolt,
    .images = NULL,
    .affineAnims = sAffineAnims_VoltTackleBolt,
    .callback = AnimVoltTackleBolt,
};

const struct SpriteTemplate gGrowingShockWaveOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .paletteTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .oam = &gOamData_AffineNormal_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_GrowingElectricOrb,
    .callback = AnimGrowingShockWaveOrb,
};

const struct SpriteTemplate gShockWaveProgressingBoltSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARK,
    .paletteTag = ANIM_TAG_SPARK,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimShockWaveProgressingBolt,
};

#define tShakeNum    data[0]
#define tMaxShakes   data[1]
#define tShakeOffset data[2] // Never read, gBattleAnimArgs[1] is used directly instead
#define tVertical    data[3]
#define tPatternId   data[4]

// Shakes target horizontally or vertically tMaxShakes times, following a set pattern of alternations
void AnimTask_ShakeTargetInPattern(u8 taskId)
{
    CMD_ARGS(maxShakes, shakeOffset, vertical, patternId);

    s8 dir;
    u8 spriteId;

    if (gTasks[taskId].tShakeNum == 0)
    {
        gTasks[taskId].tMaxShakes = cmd->maxShakes;
        gTasks[taskId].tShakeOffset = cmd->shakeOffset;
        gTasks[taskId].tVertical = cmd->vertical;
        gTasks[taskId].tPatternId = cmd->patternId;
    }
    gTasks[taskId].tShakeNum++;

    spriteId = gBattlerSpriteIds[gBattleAnimTarget];

    if (gTasks[taskId].tPatternId == 0)
        dir = sShakeDirsPattern0[gTasks[taskId].tShakeNum % 10];
    else
        dir = sShakeDirsPattern1[gTasks[taskId].tShakeNum % 10];

    if (gTasks[taskId].tVertical == TRUE)
        gSprites[spriteId].y2 = cmd->shakeOffset * dir < 0 ? -(cmd->shakeOffset * dir) : cmd->shakeOffset * dir;
    else
        gSprites[spriteId].x2 = cmd->shakeOffset * dir;

    if (gTasks[taskId].tShakeNum == gTasks[taskId].tMaxShakes)
    {
        gSprites[spriteId].x2 = 0;
        gSprites[spriteId].y2 = 0;
        DestroyAnimVisualTask(taskId);
    }
}

#undef tShakeNum
#undef tMaxShakes
#undef tShakeOffset
#undef tVertical
#undef tPatternId

static void AnimLightning(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x -= cmd->x;
    else
        sprite->x += cmd->x;

    sprite->y += cmd->y;
    sprite->callback = AnimLightning_Step;
}

static void AnimLightning_Step(struct Sprite *sprite)
{
    if (sprite->animEnded)
        DestroyAnimSprite(sprite);
}

static void AnimUnusedSpinningFist(struct Sprite *sprite)
{
    CMD_ARGS(x);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x -= cmd->x;
    else
        sprite->x += cmd->x;

    sprite->callback = AnimUnusedSpinningFist_Step;
}

static void AnimUnusedSpinningFist_Step(struct Sprite *sprite)
{
    if (sprite->affineAnimEnded)
        DestroySpriteAndMatrix(sprite);
}

static void AnimUnusedCirclingShock(struct Sprite *sprite)
{
    CMD_ARGS(x, y, amplitude, speed, duration);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        sprite->x -= cmd->x;
        sprite->y -= cmd->y;
    }
    else
    {
        sprite->x += cmd->x;
        sprite->y += cmd->y;
    }
    sprite->sCircle_Pos = 0;
    sprite->sCircle_Amplitude = cmd->amplitude;
    sprite->sCircle_Speed = cmd->speed;
    sprite->sCircle_Duration = cmd->duration;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
    sprite->callback = TranslateSpriteInCircle;
}

static void AnimSparkElectricity(struct Sprite *sprite)
{
    CMD_ARGS(angle, radius, rotation, duration, relativeTo, useCenter, behindMon);

    u8 battler;
    u32 matrixNum;
    s16 sineVal;

    switch (cmd->relativeTo)
    {
    case ANIM_ATTACKER:
        battler = gBattleAnimAttacker;
        break;
    case ANIM_TARGET:
    default:
        battler = gBattleAnimTarget;
        break;
    case ANIM_ATK_PARTNER:
        if (!IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
            battler = gBattleAnimAttacker;
        else
            battler = BATTLE_PARTNER(gBattleAnimAttacker);
        break;
    case ANIM_DEF_PARTNER:
        if (IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
            battler = BATTLE_PARTNER(gBattleAnimTarget);
        else
            battler = gBattleAnimTarget;
        break;
    }

    if (cmd->useCenter == 0)
    {
        sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y);
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET);
    }

    sprite->x2 = (gSineTable[cmd->angle] * cmd->radius) >> 8;
    sprite->y2 = (gSineTable[cmd->angle + 64] * cmd->radius) >> 8;

    if (cmd->behindMon & 1)
        sprite->oam.priority = GetBattlerSpriteBGPriority(battler) + 1;

    matrixNum = sprite->oam.matrixNum;
    sineVal = gSineTable[cmd->rotation];

    gOamMatrices[matrixNum].a = gOamMatrices[matrixNum].d =  gSineTable[cmd->rotation + 64];
    gOamMatrices[matrixNum].b =  sineVal;
    gOamMatrices[matrixNum].c = -sineVal;

    sprite->sWait_Duration = cmd->duration;
    sprite->callback = DestroyAnimSpriteAfterTimer;
}

#define sRadius     data[5]
#define sAngleSpeed data[6]
#define sAngle      data[7]

static void AnimZapCannonSpark(struct Sprite *sprite)
{
    CMD_ARGS(x, y, radius, duration, angle, angleSpeed, tileOffset);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    InitAnimLinearTranslation(sprite);
    sprite->sRadius = cmd->radius;
    sprite->sAngleSpeed = cmd->angleSpeed;
    sprite->sAngle = cmd->angle;
    sprite->oam.tileNum += cmd->tileOffset * 4;
    sprite->callback = AnimZapCannonSpark_Step;
    sprite->callback(sprite);
}

static void AnimZapCannonSpark_Step(struct Sprite *sprite)
{
    if (!AnimTranslateLinear(sprite))
    {
        sprite->x2 += Sin(sprite->sAngle, sprite->sRadius);
        sprite->y2 += Cos(sprite->sAngle, sprite->sRadius);
        sprite->sAngle = (sprite->sAngle + sprite->sAngleSpeed) & 0xFF;
        if(!(sprite->sAngle % 3))
            sprite->invisible ^= 1;
    }
    else
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sRadius
#undef sAngleSpeed
#undef sAngle

#define sDuration     data[3]
#define sFlickerDelay data[4]
#define sFlickerTimer data[5]

static void AnimThunderboltOrb_Step(struct Sprite *sprite)
{
    if (sprite->sFlickerTimer-- == 0)
    {
        sprite->invisible ^= 1;
        sprite->sFlickerTimer = sprite->sFlickerDelay;
    }
    if (sprite->sDuration-- <= 0)
        DestroyAnimSprite(sprite);
}

static void AnimThunderboltOrb(struct Sprite *sprite)
{
    CMD_ARGS(duration, x, y, flickerDelay);

    if (IsContest() || GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
        cmd->x = -cmd->x;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->x;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    sprite->sDuration = cmd->duration;
    sprite->sFlickerDelay = cmd->flickerDelay;
    sprite->sFlickerTimer = cmd->flickerDelay;
    sprite->callback = AnimThunderboltOrb_Step;
}

#undef sDuration
#undef sFlickerDelay
#undef sFlickerTimer

#define sDuration        data[0]
#define sFlickerInterval data[4]
#define sRadius          data[5]
#define sAngleSpeed      data[6]
#define sAngle           data[7]

static void AnimSparkElectricityFlashing(struct Sprite *sprite)
{
    CMD_ARGS(x, y, radius, duration, angle, angleSpeed, tileOffset, flags);

    u8 battler;

    sprite->sDuration = cmd->duration;
    if (cmd->flags & 0x8000)
        battler = gBattleAnimTarget;
    else
        battler = gBattleAnimAttacker;

    if (IsContest() || GetBattlerSide(battler) == B_SIDE_PLAYER)
        cmd->x = -cmd->x;

    sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2) + cmd->x;
    sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;

    sprite->sFlickerInterval = cmd->flags & 0x7FFF;
    sprite->sRadius = cmd->radius;
    sprite->sAngleSpeed = cmd->angleSpeed;
    sprite->sAngle = cmd->angle;

    sprite->oam.tileNum += cmd->tileOffset * 4;
    sprite->callback = AnimSparkElectricityFlashing_Step;
    sprite->callback(sprite);
}

static void AnimSparkElectricityFlashing_Step(struct Sprite *sprite)
{
    sprite->x2 = Sin(sprite->sAngle, sprite->sRadius);
    sprite->y2 = Cos(sprite->sAngle, sprite->sRadius);

    sprite->sAngle = (sprite->sAngle + sprite->sAngleSpeed) & 0xFF;
    if (sprite->sAngle % sprite->sFlickerInterval == 0)
        sprite->invisible ^= TRUE;

    if (sprite->sDuration-- <= 0)
        DestroyAnimSprite(sprite);
}

#undef sDuration
#undef sFlickerInterval
#undef sRadius
#undef sAngleSpeed
#undef sAngle

// Electricity arcs around the target. Used for Paralysis and various electric move hits
static void AnimElectricity(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, orientation);

    InitSpritePosToAnimTarget(sprite, FALSE);
    sprite->oam.tileNum += cmd->orientation * 4;

    if (cmd->orientation == 1)
        sprite->oam.matrixNum = ST_OAM_HFLIP;
    else if (cmd->orientation == 2)
        sprite->oam.matrixNum = ST_OAM_VFLIP;

    sprite->sWait_Duration = cmd->duration;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define tX        data[0]
#define tY        data[1]
#define tBoltType data[2]
#define tFrame    data[10]

// The vertical falling thunder bolt used in Thunder Wave/Shock/Bolt
void AnimTask_ElectricBolt(u8 taskId)
{
    CMD_ARGS(x, y, boltType);

    gTasks[taskId].tX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X) + cmd->x;
    gTasks[taskId].tY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + cmd->y;
    gTasks[taskId].tBoltType = cmd->boltType;
    gTasks[taskId].func = AnimTask_ElectricBolt_Step;
}

#define sBoltType data[0] // 0 for 8x16 segments, otherwise 16x16
#define sTimer    data[1]

static void AnimTask_ElectricBolt_Step(u8 taskId)
{
    u16 tileOffset;
    u16 tileStride;
    s16 yOffset;
    u8 spriteId = 0;
    u8 segmentRequested = 0;
    u8 boltType = gTasks[taskId].tBoltType;
    s16 x = gTasks[taskId].tX;
    s16 y = gTasks[taskId].tY;

    if (!gTasks[taskId].tBoltType)
    {
        tileOffset = 0;
        tileStride = 1;
        yOffset = 16;
    }
    else
    {
        yOffset = 16;
        tileOffset = 8;
        tileStride = 4;
    }

    switch (gTasks[taskId].tFrame)
    {
    case 0:
        yOffset *= 1;
        spriteId = CreateSprite(&gElectricBoltSegmentSpriteTemplate, x, y + yOffset, 2);
        segmentRequested++;
        break;
    case 2:
        yOffset *= 2;
        tileOffset += tileStride;
        spriteId = CreateSprite(&gElectricBoltSegmentSpriteTemplate, x, y + yOffset, 2);
        segmentRequested++;
        break;
    case 4:
        yOffset *= 3;
        tileOffset += tileStride * 2;
        spriteId = CreateSprite(&gElectricBoltSegmentSpriteTemplate, x, y + yOffset, 2);
        segmentRequested++;
        break;
    case 6:
        yOffset *= 4;
        tileOffset += tileStride * 3;
        spriteId = CreateSprite(&gElectricBoltSegmentSpriteTemplate, x, y + yOffset, 2);
        segmentRequested++;
        break;
    case 8:
        yOffset *= 5;
        spriteId = CreateSprite(&gElectricBoltSegmentSpriteTemplate, x, y + yOffset, 2);
        segmentRequested++;
        break;
    case 10:
        DestroyAnimVisualTask(taskId);
        return;
    }

    if (segmentRequested)
    {
        gSprites[spriteId].oam.tileNum += tileOffset;
        gSprites[spriteId].sBoltType = boltType;
        gSprites[spriteId].callback(&gSprites[spriteId]);
    }

    gTasks[taskId].tFrame++;
}

#undef tX
#undef tY
#undef tBoltType
#undef tFrame

static void AnimElectricBoltSegment(struct Sprite *sprite)
{
    if (!sprite->sBoltType)
    {
        sprite->oam.shape = SPRITE_SHAPE(8x16);
        sprite->oam.size = SPRITE_SIZE(8x16);
    }
    else
    {
        sprite->oam.shape = SPRITE_SHAPE(16x16);
        sprite->oam.size = SPRITE_SIZE(16x16);
    }
    if (++sprite->sTimer == 15)
        DestroySprite(sprite);
}

#undef sBoltType
#undef sTimer

// The horizontal bands of electricity used in Thunder Wave
static void AnimThunderWave(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    u8 spriteId;

    sprite->x += cmd->x;
    sprite->y += cmd->y;
    spriteId = CreateSprite(&gThunderWaveSpriteTemplate, sprite->x + 32, sprite->y, sprite->subpriority);
    gSprites[spriteId].oam.tileNum += 8;
    gAnimVisualTaskCount++;
    gSprites[spriteId].callback = AnimThunderWave_Step;
    sprite->callback = AnimThunderWave_Step;
}

#define sFlickerTimer data[0]
#define sTimer        data[1]

static void AnimThunderWave_Step(struct Sprite *sprite)
{
    if (++sprite->sFlickerTimer == 3)
    {
        sprite->sFlickerTimer = 0;
        sprite->invisible ^= 1;
    }

    if (++sprite->sTimer == 51)
        DestroyAnimSprite(sprite);
}

#undef sFlickerTimer
#undef sTimer

#define tParticlesLeft   data[6]
#define tActiveSprites   data[7]
#define tSpeedUp         data[8]
#define tCoordIdx        data[9]
#define tSpeedUpTimer    data[10]
#define tSpeedUpInterval data[11]
#define tSpawnTimer      data[12]
#define tSpawnDelay      data[13]
#define tX               data[14]
#define tY               data[15]

// Animates small electric orbs moving from around the battler inward. For Charge/Shock Wave
void AnimTask_ElectricChargingParticles(u8 taskId)
{
    CMD_ARGS(relativeTo, numParticles, spawnDelay, speedUpInterval);

    struct Task *task = &gTasks[taskId];

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        task->tX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        task->tY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    }
    else
    {
        task->tX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        task->tY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    }

    task->tParticlesLeft = cmd->numParticles;
    task->tActiveSprites = 0;
    task->tSpeedUp = 0;
    task->tCoordIdx = 0;
    task->tSpeedUpTimer = 0;
    task->tSpeedUpInterval = cmd->speedUpInterval;
    task->tSpawnTimer = 0;
    task->tSpawnDelay = cmd->spawnDelay;
    task->func = AnimTask_ElectricChargingParticles_Step;
}

#define sTaskId data[5]

static void AnimTask_ElectricChargingParticles_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (task->tParticlesLeft)
    {
        if (++task->tSpawnTimer > task->tSpawnDelay)
        {
            u8 spriteId;
            task->tSpawnTimer = 0;
            spriteId = CreateSprite(&gElectricChargingParticlesSpriteTemplate, task->tX, task->tY, 2);
            if (spriteId != MAX_SPRITES)
            {
                struct Sprite *sprite = &gSprites[spriteId];
                sprite->x += sElectricChargingParticleCoordOffsets[task->tCoordIdx][0];
                sprite->y += sElectricChargingParticleCoordOffsets[task->tCoordIdx][1];

                sprite->sTransl_Duration = 40 - task->tSpeedUp * 5;
                sprite->sTransl_InitX = sprite->x;
                sprite->sTransl_DestX = task->tX;
                sprite->sTransl_InitY = sprite->y;
                sprite->sTransl_DestY = task->tY;
                sprite->sTaskId = taskId;

                InitAnimLinearTranslation(sprite);
                StoreSpriteCallbackInData6(sprite, AnimElectricChargingParticles);
                sprite->callback = RunStoredCallbackWhenAnimEnds;

                if (++task->tCoordIdx > 15)
                    task->tCoordIdx = 0;

                if (++task->tSpeedUpTimer >= task->tSpeedUpInterval)
                {
                    task->tSpeedUpTimer = 0;
                    if (task->tSpeedUp <= 5)
                        task->tSpeedUp++;
                }

                task->tActiveSprites++;
                task->tParticlesLeft--;
            }
        }
    }
    else if(task->tActiveSprites == 0)
    {
        DestroyAnimVisualTask(taskId);
    }
}

static void AnimElectricChargingParticles_Step(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
    {
        gTasks[sprite->sTaskId].tActiveSprites--;
        DestroySprite(sprite);
    }
}

#undef tParticlesLeft
#undef tActiveSprites
#undef tSpeedUp
#undef tCoordIdx
#undef tSpeedUpTimer
#undef tSpeedUpInterval
#undef tSpawnTimer
#undef tSpawnDelay
#undef tX
#undef tY

#undef sTaskId

static void AnimElectricChargingParticles(struct Sprite *sprite)
{
    StartSpriteAnim(sprite, 1);
    sprite->callback = AnimElectricChargingParticles_Step;
}

static void AnimGrowingChargeOrb(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo);

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    }

    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
    sprite->callback = RunStoredCallbackWhenAffineAnimEnds;
}

// The quick electric burst at the end of Charge / during the Volt Tackle hit
static void AnimElectricPuff(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, x, y);

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    }

    sprite->x2 = cmd->x;
    sprite->y2 = cmd->y;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback = RunStoredCallbackWhenAnimEnds;
}

#define sState       data[0]
#define sTimer       data[1]
#define sMonSpriteId data[6]
#define sSpeedX      data[7]

// Creates an orb of electricity that grows then slides off-screen. The attacker slides with it
static void AnimVoltTackleOrbSlide(struct Sprite *sprite)
{
    StartSpriteAffineAnim(sprite, 1);
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sMonSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    sprite->sSpeedX = 16;

    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT)
        sprite->sSpeedX *= -1;

    sprite->callback = AnimVoltTackleOrbSlide_Step;
}

static void AnimVoltTackleOrbSlide_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (++sprite->sTimer > 40)
            sprite->sState++;
        break;
    case 1:
        sprite->x += sprite->sSpeedX;
        gSprites[sprite->sMonSpriteId].x2 += sprite->sSpeedX;
        if ((u16)(sprite->x + 80) > 400)
            DestroySpriteAndMatrix(sprite);
    }
}

#undef sState
#undef sTimer
#undef sMonSpriteId
#undef sSpeedX

#define tState        data[0]
#define tTimer        data[1]
#define tFlickerCount data[2]
#define tSpeed        data[13]
#define tX            data[14]
#define tSpriteId     data[15]

void AnimTask_VoltTackleAttackerReappear(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        task->tX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        {
            task->tX = -32;
            task->tSpeed = 2;
        }
        else
        {
            task->tX = 32;
            task->tSpeed = -2;
        }

        gSprites[task->tSpriteId].x2 = task->tX;
        task->tState++;
        break;
    case 1:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            gSprites[task->tSpriteId].invisible ^= 1;

            if (task->tX)
            {
                task->tX += task->tSpeed;
                gSprites[task->tSpriteId].x2 = task->tX;
            }
            else
            {
                task->tState++;
            }

        }
        break;
    case 2:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            gSprites[task->tSpriteId].invisible ^= 1;

            if (++task->tFlickerCount == 8)
                task->tState++;
        }
        break;
    case 3:
        gSprites[task->tSpriteId].invisible = FALSE;
        DestroyAnimVisualTask(taskId);
    }
}

#undef tState
#undef tTimer
#undef tFlickerCount
#undef tSpeed
#undef tX
#undef tSpriteId

#define tState         data[0]
#define tDirection     data[1]
#define tTimer         data[2]
#define tX             data[3]
#define tEndX          data[4]
#define tY             data[5]
#define tAnimNum       data[6]
#define tActiveSprites data[7]

// The horizontal bolts of electricity for Volt Tackle
void AnimTask_VoltTackleBolt(u8 taskId)
{
    CMD_ARGS(boltId);

    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tDirection = GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER ? 1 : -1;
        switch (cmd->boltId)
        {
        case 0:
            task->tX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
            task->tY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
            task->tEndX = (task->tDirection * 128) + 120;
            break;
        case 4:
            task->tX = 120 - (task->tDirection * 128);
            task->tY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
            task->tEndX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) - (task->tDirection * 32);
            break;
        default:
            if (cmd->boltId & 1)
            {
                task->tX = 256;
                task->tEndX = -16;
            }
            else
            {
                task->tX = -16;
                task->tEndX = 256;
            }
            if (task->tDirection == 1)
            {
                task->tY = 80 - cmd->boltId * 10;
            }
            else
            {
                s16 temp;

                task->tY = cmd->boltId * 10 + 40;
                temp = task->tX;
                task->tX = task->tEndX;
                task->tEndX = temp;
            }
            break;
        }
        if (task->tX < task->tEndX)
        {
            task->tDirection = 1;
            task->tAnimNum = 0;
        }
        else
        {
            task->tDirection = -1;
            task->tAnimNum = 3;
        }
        task->tState++;
        break;
    case 1:
        if (++task->tTimer > 0)
        {
            task->tTimer = 0;
            // Two bolts are added per frame to speed it up
            if (CreateVoltTackleBolt(task, taskId))
            {
                task->tState++;
                break;
            }
            if (CreateVoltTackleBolt(task, taskId))
            {
                task->tState++;
                break;
            }
        }
        break;
    case 2:
        if (task->tActiveSprites == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

#define sTimer     data[0]
#define sTaskId    data[6]
#define sCountSlot data[7] // Task data slot counting the active sprites

static bool8 CreateVoltTackleBolt(struct Task *task, u8 taskId)
{
    u8 spriteId = CreateSprite(&gVoltTackleBoltSpriteTemplate, task->tX, task->tY, 35);
    if (spriteId != MAX_SPRITES)
    {
        gSprites[spriteId].sTaskId = taskId;
        gSprites[spriteId].sCountSlot = 7;
        task->tActiveSprites++;
    }
    task->tAnimNum += task->tDirection;
    if (task->tAnimNum < 0)
        task->tAnimNum = 3;
    if (task->tAnimNum > 3)
        task->tAnimNum = 0;
    task->tX += task->tDirection * 16;
    if ((task->tDirection == 1 && task->tX >= task->tEndX)
     || (task->tDirection == -1 && task->tX <= task->tEndX))
        return TRUE;
    return FALSE;
}

#undef tState
#undef tDirection
#undef tTimer
#undef tX
#undef tEndX
#undef tY
#undef tAnimNum
#undef tActiveSprites

static void AnimVoltTackleBolt(struct Sprite *sprite)
{
    if (++sprite->sTimer > 12)
    {
        gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
        FreeOamMatrix(sprite->oam.matrixNum);
        DestroySprite(sprite);
    }
}

#undef sTimer
#undef sTaskId
#undef sCountSlot

#define sState data[0]

static void AnimGrowingShockWaveOrb(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        StartSpriteAffineAnim(sprite, 2);
        sprite->sState++;
        break;
    case 1:
        if (sprite->affineAnimEnded)
            DestroySpriteAndMatrix(sprite);
        break;
    }
}

#undef sState

#define tState         data[0]
#define tTimer         data[1]
#define tSegments      data[2]
#define tActiveSprites data[3]
#define tTileOffset    data[4]
#define tDirection     data[5]
#define tX             data[6]
#define tY             data[7]
#define tEndY          data[8]
#define tStepX         data[9]
#define tTargetX       data[10]
#define tDelay         data[11]
#define tPanStart      data[12]
#define tPanEnd        data[13]
#define tPan           data[14]
#define tPanStep       data[15]

// Thin bolt of electricity that moves up and down toward the target. Used by Shock Wave
void AnimTask_ShockWaveProgressingBolt(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        task->tY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        task->tEndY = 4;
        task->tTargetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        task->tStepX = (task->tTargetX - task->tX) / 5;
        task->tTileOffset = 7;
        task->tDirection = -1;
        task->tDelay = 12;
        task->tPanStart = BattleAnimAdjustPanning(SOUND_PAN_ATTACKER);
        task->tPanEnd = BattleAnimAdjustPanning(SOUND_PAN_TARGET);
        task->tPan = task->tPanStart;
        task->tPanStep = (task->tPanEnd - task->tPanStart) / 3;
        task->tState++;
        break;
    case 1:
        if (++task->tTimer > 0)
        {
            task->tTimer = 0;
            if (CreateShockWaveBoltSprite(task, taskId))
            {
                if (task->tSegments == 5)
                    task->tState = 3;
                else
                    task->tState++;
            }
        }

        if (task->tDelay)
            task->tDelay--;
        break;
    case 2:
        if (task->tDelay)
            task->tDelay--;

        if (++task->tTimer > 4)
        {
            task->tTimer = 0;
            if (task->tSegments & 1)
            {
                task->tY = 4;
                task->tEndY = 68;
                task->tTileOffset = 0;
                task->tDirection = 1;
            }
            else
            {
                task->tY = 68;
                task->tEndY = 4;
                task->tTileOffset = 7;
                task->tDirection = -1;
            }

            if (task->tDelay)
                task->tState = 4;
            else
                task->tState = 1;
        }
        break;
    case 3:
        if (task->tActiveSprites == 0)
            DestroyAnimVisualTask(taskId);
        break;
    case 4:
        if (task->tDelay)
            task->tDelay--;
        else
            task->tState = 1;
        break;
    }
}

#define sTimer     data[0]
#define sTaskId    data[6]
#define sCountSlot data[7] // Task data slot counting the active sprites

static bool8 CreateShockWaveBoltSprite(struct Task *task, u8 taskId)
{
    u8 spriteId = CreateSprite(&gShockWaveProgressingBoltSpriteTemplate, task->tX, task->tY, 35);
    if (spriteId != MAX_SPRITES)
    {
        gSprites[spriteId].oam.tileNum += task->tTileOffset;
        task->tTileOffset += task->tDirection;
        if (task->tTileOffset < 0)
            task->tTileOffset = 7;
        if (task->tTileOffset > 7)
            task->tTileOffset = 0;

        gSprites[spriteId].sTaskId = taskId;
        gSprites[spriteId].sCountSlot = 3;
        task->tActiveSprites++;
    }

    if (task->tTileOffset == 0 && task->tDirection > 0)
    {
        task->tPan += task->tPanStep;
        PlaySE12WithPanning(SE_M_THUNDERBOLT, task->tPan);
    }

    if ((task->tDirection < 0 && task->tY <= task->tEndY)
        || (task->tDirection > 0 && task->tY >= task->tEndY))
    {
        task->tSegments++;
        task->tX += task->tStepX;
        return TRUE;
    }
    else
    {
        task->tY += task->tDirection * 8;
        return FALSE;
    }
}

#undef tState
#undef tTimer
#undef tSegments
#undef tActiveSprites
#undef tTileOffset
#undef tDirection
#undef tX
#undef tY
#undef tEndY
#undef tStepX
#undef tTargetX
#undef tDelay
#undef tPanStart
#undef tPanEnd
#undef tPan
#undef tPanStep

// Just runs timer for sprite. See AnimTask_ShockWaveProgressingBolt
static void AnimShockWaveProgressingBolt(struct Sprite *sprite)
{
    if (++sprite->sTimer > 12)
    {
        gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
        DestroySprite(sprite);
    }
}

#undef sTimer
#undef sTaskId
#undef sCountSlot

#define SHOCK_WAVE_ACTIVE_SPRITES_SLOT 10
#define tState                  data[0]
#define tSpawnTimer             data[1]
#define tActiveSprites          data[SHOCK_WAVE_ACTIVE_SPRITES_SLOT]
#define tSubpriority            data[12]
#define tBoltX                  data[13]
#define tBoltY                  data[14]
#define tLastBoltY              data[15]

#define sTaskId    data[6]
#define sCountSlot data[7]

void AnimTask_ShockWaveLightning(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tLastBoltY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + 32;
        task->tBoltY = task->tLastBoltY;
        while (task->tBoltY > 16)
        {
            task->tBoltY -= 32;
        }

        task->tBoltX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        task->tSubpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) - 2;
        task->tState++;
        break;
    case 1:
        if (++task->tSpawnTimer > 1)
        {
            task->tSpawnTimer = 0;
            if (CreateShockWaveLightningSprite(task, taskId))
                task->tState++;
        }
        break;
    case 2:
        if (task->tActiveSprites == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

static bool8 CreateShockWaveLightningSprite(struct Task *task, u8 taskId)
{
    u8 spriteId = CreateSprite(&gLightningSpriteTemplate, task->tBoltX, task->tBoltY, task->tSubpriority);

    if (spriteId != MAX_SPRITES)
    {
        gSprites[spriteId].callback = AnimShockWaveLightning;
        gSprites[spriteId].sTaskId = taskId;
        gSprites[spriteId].sCountSlot = SHOCK_WAVE_ACTIVE_SPRITES_SLOT;
        task->tActiveSprites++;
    }
    if (task->tBoltY >= task->tLastBoltY)
        return TRUE;
    task->tBoltY += 32;
    return FALSE;
}

static void AnimShockWaveLightning(struct Sprite *sprite)
{
    if (sprite->animEnded)
    {
        gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
        DestroySprite(sprite);
    }
}

#undef tState
#undef tSpawnTimer
#undef tActiveSprites
#undef tSubpriority
#undef tBoltX
#undef tBoltY
#undef tLastBoltY

#undef sTaskId
#undef sCountSlot
#undef SHOCK_WAVE_ACTIVE_SPRITES_SLOT
