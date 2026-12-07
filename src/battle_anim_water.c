#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "palette.h"
#include "random.h"
#include "scanline_effect.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"
#include "util.h"
#include "constants/battle.h"
#include "constants/rgb.h"

static void AnimRainDrop(struct Sprite *);
static void AnimRainDrop_Step(struct Sprite *);
static void AnimWaterBubbleProjectile(struct Sprite *);
static void AnimWaterBubbleProjectile_Step1(struct Sprite *);
static void AnimWaterBubbleProjectile_Step2(struct Sprite *);
static void AnimWaterBubbleProjectile_Step3(struct Sprite *);
static void AnimAuroraBeamRings(struct Sprite *);
static void AnimAuroraBeamRings_Step(struct Sprite *);
static void AnimToTargetInSinWave(struct Sprite *);
static void AnimToTargetInSinWave_Step(struct Sprite *);
static void AnimHydroCannonCharge(struct Sprite *);
static void AnimHydroCannonCharge_Step(struct Sprite *);
static void AnimHydroCannonBeam(struct Sprite *);
static void AnimWaterGunDroplet(struct Sprite *);
static void AnimSmallBubblePair(struct Sprite *);
static void AnimSmallBubblePair_Step(struct Sprite *);
static void AnimSmallDriftingBubbles(struct Sprite *);
static void AnimSmallDriftingBubbles_Step(struct Sprite *);
static void AnimSmallWaterOrb(struct Sprite *);
static void AnimWaterSpoutRain(struct Sprite *);
static void AnimWaterSpoutRainHit(struct Sprite *);
static void AnimWaterSportDroplet(struct Sprite *);
static void AnimWaterSportDroplet_Step(struct Sprite *);
static void AnimWaterPulseBubble(struct Sprite *);
static void AnimWaterPulseBubble_Step(struct Sprite *);
static void AnimWaterPulseRingBubble(struct Sprite *);
static void AnimWaterPulseRing_Step(struct Sprite *);
static void AnimTask_RotateAuroraRingColors_Step(u8);
static void AnimTask_RunSinAnimTimer(u8);
static void AnimTask_CreateSurfWave_Step1(u8);
static void AnimTask_CreateSurfWave_Step2(u8);
static void AnimTask_SurfWaveScanlineEffect(u8);
static void AnimTask_WaterSpoutLaunch_Step(u8);
static void AnimTask_WaterSpoutRain_Step(u8);
static u8 GetWaterSpoutPowerForAnim(void);
static void CreateWaterSpoutLaunchDroplets(struct Task *, u8);
static void CreateWaterSpoutRainDroplet(struct Task *, u8);
static void AnimTask_WaterSport_Step(u8);
static void CreateWaterSportDroplet(struct Task *);
static void CreateWaterPulseRingBubbles(struct Sprite *, int, int);

static const u8 sUnusedWater_Gfx[] = INCGFX_U8("graphics/battle_anims/unused/water_gfx.png", ".4bpp");
static const u8 sUnusedWater[] = INCBIN_U8("graphics/battle_anims/unused/water.bin");

static const union AnimCmd sAnim_RainDrop[] =
{
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_FRAME(8, 2),
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_FRAME(24, 6),
    ANIMCMD_FRAME(32, 2),
    ANIMCMD_FRAME(40, 2),
    ANIMCMD_FRAME(48, 2),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_RainDrop[] =
{
    sAnim_RainDrop,
};

const struct SpriteTemplate gRainDropSpriteTemplate =
{
    .tileTag = ANIM_TAG_RAIN_DROPS,
    .paletteTag = ANIM_TAG_RAIN_DROPS,
    .oam = &gOamData_AffineOff_ObjNormal_16x32,
    .anims = sAnims_RainDrop,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRainDrop,
};

static const union AffineAnimCmd sAffineAnim_WaterBubbleProjectile[] =
{
    AFFINEANIMCMD_FRAME(0xFFFB, 0xFFFB, 0, 10),
    AFFINEANIMCMD_FRAME(0x5, 0x5, 0, 10),
    AFFINEANIMCMD_JUMP(0),
};

static const union AffineAnimCmd *const sAffineAnims_WaterBubbleProjectile[] =
{
    sAffineAnim_WaterBubbleProjectile,
};

static const union AnimCmd sAnim_WaterBubbleProjectile[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_FRAME(4, 5),
    ANIMCMD_FRAME(8, 5),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_WaterBubbleProjectile[] =
{
    sAnim_WaterBubbleProjectile,
};

const struct SpriteTemplate gWaterBubbleProjectileSpriteTemplate =
{
    .tileTag = ANIM_TAG_BUBBLE,
    .paletteTag = ANIM_TAG_BUBBLE,
    .oam = &gOamData_AffineNormal_ObjBlend_16x16,
    .anims = sAnims_WaterBubbleProjectile,
    .images = NULL,
    .affineAnims = sAffineAnims_WaterBubbleProjectile,
    .callback = AnimWaterBubbleProjectile,
};

static const union AnimCmd sAnim_AuroraBeamRing_0[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_AuroraBeamRing_1[] =
{
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_AuroraBeamRing[] =
{
    sAnim_AuroraBeamRing_0,
    sAnim_AuroraBeamRing_1,
};

static const union AffineAnimCmd sAffineAnim_AuroraBeamRing[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 1),
    AFFINEANIMCMD_FRAME(0x60, 0x60, 0, 1),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_AuroraBeamRing[] =
{
    sAffineAnim_AuroraBeamRing,
};

const struct SpriteTemplate gAuroraBeamRingSpriteTemplate =
{
    .tileTag = ANIM_TAG_RAINBOW_RINGS,
    .paletteTag = ANIM_TAG_RAINBOW_RINGS,
    .oam = &gOamData_AffineDouble_ObjNormal_8x16,
    .anims = sAnims_AuroraBeamRing,
    .images = NULL,
    .affineAnims = sAffineAnims_AuroraBeamRing,
    .callback = AnimAuroraBeamRings,
};

static const union AnimCmd sAnim_WaterMudOrb[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_FRAME(8, 1),
    ANIMCMD_FRAME(12, 1),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gAnims_WaterMudOrb[] =
{
    sAnim_WaterMudOrb,
};

const struct SpriteTemplate gHydroPumpOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_WATER_ORB,
    .paletteTag = ANIM_TAG_WATER_ORB,
    .oam = &gOamData_AffineOff_ObjBlend_16x16,
    .anims = gAnims_WaterMudOrb,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimToTargetInSinWave,
};

const struct SpriteTemplate gMudShotOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_BROWN_ORB,
    .paletteTag = ANIM_TAG_BROWN_ORB,
    .oam = &gOamData_AffineOff_ObjBlend_16x16,
    .anims = gAnims_WaterMudOrb,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimToTargetInSinWave,
};

const struct SpriteTemplate gSignalBeamRedOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_GLOWY_RED_ORB,
    .paletteTag = ANIM_TAG_GLOWY_RED_ORB,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimToTargetInSinWave,
};

const struct SpriteTemplate gSignalBeamGreenOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_GLOWY_GREEN_ORB,
    .paletteTag = ANIM_TAG_GLOWY_GREEN_ORB,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimToTargetInSinWave,
};

static const union AnimCmd sAnim_FlamethrowerFlame[] =
{
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_FRAME(32, 2),
    ANIMCMD_FRAME(48, 2),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnims_FlamethrowerFlame[] =
{
    sAnim_FlamethrowerFlame,
};

const struct SpriteTemplate gFlamethrowerFlameSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_EMBER,
    .paletteTag = ANIM_TAG_SMALL_EMBER,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_FlamethrowerFlame,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimToTargetInSinWave,
};

const struct SpriteTemplate gPsywaveRingSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLUE_RING,
    .paletteTag = ANIM_TAG_BLUE_RING,
    .oam = &gOamData_AffineDouble_ObjNormal_16x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gGrowingRingAffineAnimTable,
    .callback = AnimToTargetInSinWave,
};

static const union AffineAnimCmd sAffineAnim_HydroCannonCharge[] =
{
    AFFINEANIMCMD_FRAME(0x3, 0x3, 10, 50),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 10),
    AFFINEANIMCMD_FRAME(0xFFEC, 0xFFEC, -10, 20),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_HydroCannonBeam[] =
{
    AFFINEANIMCMD_FRAME(0x150, 0x150, 0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_HydroCannonCharge[] =
{
    sAffineAnim_HydroCannonCharge,
};

static const union AffineAnimCmd *const sAffineAnims_HydroCannonBeam[] =
{
    sAffineAnim_HydroCannonBeam,
};

const struct SpriteTemplate gHydroCannonChargeSpriteTemplate =
{
    .tileTag = ANIM_TAG_WATER_ORB,
    .paletteTag = ANIM_TAG_WATER_ORB,
    .oam = &gOamData_AffineDouble_ObjBlend_16x16,
    .anims = gAnims_WaterMudOrb,
    .images = NULL,
    .affineAnims = sAffineAnims_HydroCannonCharge,
    .callback = AnimHydroCannonCharge,
};

const struct SpriteTemplate gHydroCannonBeamSpriteTemplate =
{
    .tileTag = ANIM_TAG_WATER_ORB,
    .paletteTag = ANIM_TAG_WATER_ORB,
    .oam = &gOamData_AffineDouble_ObjBlend_16x16,
    .anims = gAnims_WaterMudOrb,
    .images = NULL,
    .affineAnims = sAffineAnims_HydroCannonBeam,
    .callback = AnimHydroCannonBeam,
};

static const union AnimCmd sAnim_WaterBubble[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_WaterGunDroplet[] =
{
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END,
};

const union AnimCmd *const gAnims_WaterBubble[] =
{
    sAnim_WaterBubble,
};

static const union AnimCmd *const sAnims_WaterGunDroplet[] =
{
    sAnim_WaterGunDroplet,
};

const struct SpriteTemplate gWaterGunProjectileSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_BUBBLES,
    .paletteTag = ANIM_TAG_SMALL_BUBBLES,
    .oam = &gOamData_AffineOff_ObjBlend_16x16,
    .anims = gAnims_WaterBubble,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimThrowProjectile,
};

const struct SpriteTemplate gWaterGunDropletSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_BUBBLES,
    .paletteTag = ANIM_TAG_SMALL_BUBBLES,
    .oam = &gOamData_AffineDouble_ObjBlend_16x16,
    .anims = sAnims_WaterGunDroplet,
    .images = NULL,
    .affineAnims = gAffineAnims_Droplet,
    .callback = AnimWaterGunDroplet,
};

const struct SpriteTemplate gSmallBubblePairSpriteTemplate =
{
    .tileTag = ANIM_TAG_ICE_CRYSTALS, // ice_crystals_4, which are bubbles
    .paletteTag = ANIM_TAG_ICE_CRYSTALS,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gAnims_SmallBubblePair,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSmallBubblePair,
};

const struct SpriteTemplate gSmallDriftingBubblesSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_BUBBLES,
    .paletteTag = ANIM_TAG_SMALL_BUBBLES,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSmallDriftingBubbles,
};

// Used by Water Spout / Water Sport
const struct SpriteTemplate gSmallWaterOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_GLOWY_BLUE_ORB,
    .paletteTag = ANIM_TAG_GLOWY_BLUE_ORB,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSmallWaterOrb,
};

static const union AnimCmd sAnim_WaterPulseBubble_0[] =
{
    ANIMCMD_FRAME(8, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_WaterPulseBubble_1[] =
{
    ANIMCMD_FRAME(9, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_WeatherBallWaterDown[] =
{
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_WaterPulseBubble[] =
{
    sAnim_WaterPulseBubble_0,
    sAnim_WaterPulseBubble_1,
};

static const union AnimCmd *const sAnims_WeatherBallWaterDown[] =
{
    sAnim_WeatherBallWaterDown,
};

static const union AffineAnimCmd sAffineAnim_WaterPulseRingBubble_0[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0xFFF6, 0xFFF6, 0, 15),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_WaterPulseRingBubble_1[] =
{
    AFFINEANIMCMD_FRAME(0xE0, 0xE0, 0, 0),
    AFFINEANIMCMD_FRAME(0xFFF8, 0xFFF8, 0, 15),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_WeatherBallWaterDown[] =
{
    AFFINEANIMCMD_FRAME(0x150, 0x150, 0, 0),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 15),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_WaterPulseRingBubble[] =
{
    sAffineAnim_WaterPulseRingBubble_0,
    sAffineAnim_WaterPulseRingBubble_1,
};

static const union AffineAnimCmd *const sAffineAnims_WeatherBallWaterDown[] =
{
    sAffineAnim_WeatherBallWaterDown,
};

const struct SpriteTemplate gWaterPulseBubbleSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_BUBBLES,
    .paletteTag = ANIM_TAG_SMALL_BUBBLES,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = sAnims_WaterPulseBubble,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimWaterPulseBubble,
};

const struct SpriteTemplate gWaterPulseRingBubbleSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_BUBBLES,
    .paletteTag = ANIM_TAG_SMALL_BUBBLES,
    .oam = &gOamData_AffineNormal_ObjNormal_8x8,
    .anims = sAnims_WaterPulseBubble,
    .images = NULL,
    .affineAnims = sAffineAnims_WaterPulseRingBubble,
    .callback = AnimWaterPulseRingBubble,
};

const struct SpriteTemplate gWeatherBallWaterDownSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_BUBBLES,
    .paletteTag = ANIM_TAG_SMALL_BUBBLES,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = sAnims_WeatherBallWaterDown,
    .images = NULL,
    .affineAnims = sAffineAnims_WeatherBallWaterDown,
    .callback = AnimWeatherBallDown,
};

#define tRaindropSpawnTimer    data[0]
#define tRaindropUnused        data[1]
#define tRaindropSpawnInterval data[2]
#define tRaindropSpawnDuration data[3] // number of frames over which we spawn raindrops

void AnimTask_CreateRaindrops(u8 taskId)
{
    CMD_ARGS(unused, spawnInterval, spawnDuration);

    u8 x, y;

    if (gTasks[taskId].tRaindropSpawnTimer == 0)
    {
        gTasks[taskId].tRaindropUnused        = cmd->unused;
        gTasks[taskId].tRaindropSpawnInterval = cmd->spawnInterval;
        gTasks[taskId].tRaindropSpawnDuration = cmd->spawnDuration;
    }
    gTasks[taskId].tRaindropSpawnTimer++;
    if (gTasks[taskId].tRaindropSpawnTimer % gTasks[taskId].tRaindropSpawnInterval == 1)
    {
        x = Random2() % DISPLAY_WIDTH;
        y = Random2() % (DISPLAY_HEIGHT / 2);
        CreateSprite(&gRainDropSpriteTemplate, x, y, 4);
    }
    if (gTasks[taskId].tRaindropSpawnTimer == gTasks[taskId].tRaindropSpawnDuration)
        DestroyAnimVisualTask(taskId);
}

#undef tRaindropSpawnTimer
#undef tRaindropUnused
#undef tRaindropSpawnInterval
#undef tRaindropSpawnDuration

static void AnimRainDrop(struct Sprite *sprite)
{
    sprite->callback = AnimRainDrop_Step;
}

#define sTimer data[0]

static void AnimRainDrop_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer <= 13)
    {
        //
        // Make the raindrop fall, but only until it reaches the
        // impact/splash frames of its animation.
        //
        sprite->x2++;
        sprite->y2 += 4;
    }
    if (sprite->animEnded)
        DestroySprite(sprite);
}

#undef sTimer

#define sHelperSpriteId data[5]

// Data of the helper sprite that holds the wave parameters
#define sAmplitudeX data[0]
#define sAmplitudeY data[1]
#define sAngleSpeed data[2]
#define sAngle      data[3] // 8 bits of fraction
#define sDuration   data[4]

// For water bubbles that move to a dest, as in Bubble/Bubblebeam
static void AnimWaterBubbleProjectile(struct Sprite *sprite)
{
    CMD_ARGS(x, y, amplitudeX, amplitudeY, angle, angleSpeed, duration);

    u8 spriteId;

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) - cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
        sprite->animPaused = TRUE;
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
        sprite->animPaused = TRUE;
    }
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->amplitudeX = -cmd->amplitudeX;
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    InitAnimLinearTranslation(sprite);
    spriteId = CreateInvisibleSpriteWithCallback(SpriteCallbackDummy);
    sprite->sHelperSpriteId = spriteId;
    sprite->x -= Sin((u8)cmd->angle, cmd->amplitudeX);
    sprite->y -= Cos((u8)cmd->angle, cmd->amplitudeY);
    gSprites[spriteId].sAmplitudeX = cmd->amplitudeX;
    gSprites[spriteId].sAmplitudeY = cmd->amplitudeY;
    gSprites[spriteId].sAngleSpeed = cmd->angleSpeed;
    gSprites[spriteId].sAngle = (u8)cmd->angle * 256;
    gSprites[spriteId].sDuration = cmd->duration;
    sprite->callback = AnimWaterBubbleProjectile_Step1;
    sprite->callback(sprite);
}

static void AnimWaterBubbleProjectile_Step1(struct Sprite *sprite)
{
    u8 otherSpriteId = sprite->sHelperSpriteId;
    u8 timer = gSprites[otherSpriteId].sDuration;
    u16 trigIndex = gSprites[otherSpriteId].sAngle;

    sprite->sTransl_Duration = 1;
    AnimTranslateLinear(sprite);
    sprite->x2 += Sin(trigIndex >> 8, gSprites[otherSpriteId].sAmplitudeX);
    sprite->y2 += Cos(trigIndex >> 8, gSprites[otherSpriteId].sAmplitudeY);
    gSprites[otherSpriteId].sAngle = trigIndex + gSprites[otherSpriteId].sAngleSpeed;
    if (--timer != 0)
    {
        gSprites[otherSpriteId].sDuration = timer;
    }
    else
    {
        sprite->callback = AnimWaterBubbleProjectile_Step2;
        DestroySprite(&gSprites[otherSpriteId]);
    }
}

#undef sAmplitudeX
#undef sAmplitudeY
#undef sAngleSpeed
#undef sAngle
#undef sDuration

#undef sHelperSpriteId

static void AnimWaterBubbleProjectile_Step2(struct Sprite *sprite)
{
    sprite->animPaused = FALSE;
    sprite->callback = RunStoredCallbackWhenAnimEnds;
    StoreSpriteCallbackInData6(sprite, AnimWaterBubbleProjectile_Step3);
}

static void AnimWaterBubbleProjectile_Step3(struct Sprite *sprite)
{
    sprite->sWait_Duration = 10;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
}

static void AnimAuroraBeamRings(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration);

    s16 unkArg;

    InitSpritePosToAnimAttacker(sprite, TRUE);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        unkArg = -cmd->targetX;
    else
        unkArg = cmd->targetX;
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + unkArg;
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    InitAnimLinearTranslation(sprite);
    sprite->callback = AnimAuroraBeamRings_Step;
    sprite->affineAnimPaused = TRUE;
    sprite->callback(sprite);
}

static void AnimAuroraBeamRings_Step(struct Sprite *sprite)
{
    if ((u16)gBattleAnimArgs[7] == 0xFFFF)
    {
        StartSpriteAnim(sprite, 1);
        sprite->affineAnimPaused = FALSE;
    }
    if (AnimTranslateLinear(sprite))
        DestroyAnimSprite(sprite);
}

#define tDuration data[0]
#define tPalIndex data[2]
#define tTimer    data[10]
#define tCounter  data[11]

// Updates the palette on the rainbow rings used in Aurora Beam to make them appear to be rotating counterclockwise
void AnimTask_RotateAuroraRingColors(u8 taskId)
{
    CMD_ARGS(duration);

    gTasks[taskId].tDuration = cmd->duration;
    gTasks[taskId].tPalIndex = OBJ_PLTT_ID(IndexOfSpritePaletteTag(ANIM_TAG_RAINBOW_RINGS));
    gTasks[taskId].func = AnimTask_RotateAuroraRingColors_Step;
}

static void AnimTask_RotateAuroraRingColors_Step(u8 taskId)
{
    int i;
    u16 palIndex;

    if (++gTasks[taskId].tTimer == 3)
    {
        u16 rgbBuffer;
        gTasks[taskId].tTimer = 0;
        palIndex = gTasks[taskId].tPalIndex + 1;
        rgbBuffer = gPlttBufferFaded[palIndex];
        for (i = 1; i < 8; i++)
            gPlttBufferFaded[palIndex + i - 1] = gPlttBufferFaded[palIndex + i];
        gPlttBufferFaded[palIndex + 7] = rgbBuffer;
    }
    if (++gTasks[taskId].tCounter == gTasks[taskId].tDuration)
        DestroyAnimVisualTask(taskId);
}

#undef tDuration
#undef tPalIndex
#undef tTimer
#undef tCounter

#define sAngleSpeed data[5]
#define sAngle      data[6] // 8 bits of fraction
#define sAmplitude  data[7]

// For animating undulating beam attacks (e.g. Flamethrower, Hydro Pump, Signal Beam)
static void AnimToTargetInSinWave(struct Sprite *sprite)
{
    CMD_ARGS(x, y, unused2, amplitude);

    u16 retArg;

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sTransl_Duration = 30;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    InitAnimLinearTranslation(sprite);
    sprite->sAngleSpeed = 0xD200 / sprite->sTransl_Duration;
    sprite->sAmplitude = cmd->amplitude;
    retArg = gBattleAnimArgs[7];
    if (gBattleAnimArgs[7] > 127)
    {
        sprite->sAngle = (retArg - 127) * 256;
        sprite->sAmplitude = -sprite->sAmplitude;
    }
    else
    {
        sprite->sAngle = retArg * 256;
    }
    sprite->callback = AnimToTargetInSinWave_Step;
    sprite->callback(sprite);
}

static void AnimToTargetInSinWave_Step(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
        DestroyAnimSprite(sprite);
    sprite->y2 += Sin(sprite->sAngle >> 8, sprite->sAmplitude);
    if ((sprite->sAngle + sprite->sAngleSpeed) >> 8 > 127)
    {
        sprite->sAngle = 0;
        sprite->sAmplitude = -sprite->sAmplitude;
    }
    else
    {
        sprite->sAngle += sprite->sAngleSpeed;
    }
}

#undef sAngleSpeed
#undef sAngle
#undef sAmplitude

#define tDuration data[0]

void AnimTask_StartSinAnimTimer(u8 taskId)
{
    CMD_ARGS(duration);

    gTasks[taskId].tDuration = cmd->duration;
    gBattleAnimArgs[7] = 0;
    gTasks[taskId].func = AnimTask_RunSinAnimTimer;
}

static void AnimTask_RunSinAnimTimer(u8 taskId)
{
    gBattleAnimArgs[7] = (gBattleAnimArgs[7] + 3) & 0xFF;
    if (--gTasks[taskId].tDuration == 0)
        DestroyAnimVisualTask(taskId);
}

#undef tDuration

// Flashing blue orbs grow in size near the attacker. First stage of Hydro Cannon
static void AnimHydroCannonCharge(struct Sprite *sprite)
{
    u8 priority;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
    sprite->y2 = -10;
    priority = GetBattlerSpriteSubpriority(gBattleAnimAttacker);
    if (!IsContest())
    {
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        {
            sprite->x2 = 10;
            sprite->subpriority = priority + 2;
        }
        else
        {
            sprite->x2 = -10;
            sprite->subpriority = priority - 2;
        }
    }
    else
    {
        sprite->x2 = -10;
        sprite->subpriority = priority + 2;
    }
    sprite->callback = AnimHydroCannonCharge_Step;
}

static void AnimHydroCannonCharge_Step(struct Sprite *sprite)
{
    if (sprite->affineAnimEnded)
        DestroyAnimSprite(sprite);
}

// Flashing blue orbs move from the attacker to the target. Second stage of Hydro Cannon
static void AnimHydroCannonBeam(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration, locationFlags);

    bool8 respectMonPicOffsets;
    u8 coordType;
    if (GetBattlerSide(gBattleAnimAttacker) == GetBattlerSide(gBattleAnimTarget))
    {
        cmd->x *= -1;
        if (GetBattlerPosition(gBattleAnimAttacker) == B_POSITION_PLAYER_LEFT || GetBattlerPosition(gBattleAnimAttacker) == B_POSITION_OPPONENT_LEFT)
            cmd->x *= -1;
    }
    if ((cmd->locationFlags & 0xFF00) == 0)
        respectMonPicOffsets = TRUE;
    else
        respectMonPicOffsets = FALSE;
    if ((u8)cmd->locationFlags == 0)
        coordType = BATTLER_COORD_Y_PIC_OFFSET;
    else
        coordType = BATTLER_COORD_Y;
    InitSpritePosToAnimAttacker(sprite, respectMonPicOffsets);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->targetX;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, coordType) + cmd->targetY;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

// Water droplet appears and drips down. Used by Water Gun on impact
static void AnimWaterGunDroplet(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, unused3, duration);

    InitSpritePosToAnimTarget(sprite, TRUE);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = sprite->x + cmd->targetX;
    sprite->sTransl_DestY = sprite->y + cmd->duration;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sAngle    data[0]
#define sRiseY    data[1] // 8 bits of fraction
#define sDuration data[7]

static void AnimSmallBubblePair(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, relativeTo);

    if (cmd->relativeTo != ANIM_ATTACKER)
        InitSpritePosToAnimTarget(sprite, TRUE);
    else
        InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimSmallBubblePair_Step;
}

static void AnimSmallBubblePair_Step(struct Sprite *sprite)
{
    sprite->sAngle = (sprite->sAngle + 11) & 0xFF;
    sprite->x2 = Sin(sprite->sAngle, 4);
    sprite->sRiseY += 48;
    sprite->y2 = -(sprite->sRiseY >> 8);
    if (--sprite->sDuration == -1)
        DestroyAnimSprite(sprite);
}

#undef sAngle
#undef sRiseY
#undef sDuration

// The wave task reuses its horizontal scroll step as the cleanup state.
#define tScrollXStep            data[0]
#define tScrollYStep            data[1]
#define tAccumulatedScrollY     data[2] // The task accumulates this value without reading it.
#define tBlendStep              data[3]
#define tFadeOutAlpha           data[4]
#define tPaletteCycleTimer      data[5]
#define tBlendUpdateTimer       data[6]
#define tScanlineTaskId         data[15]
#define tBgCleared              data[0]

// The scanline task applies a separate blend value inside and outside the wave.
#define tScanlineState          data[0]
#define tWaveBlend              data[1]
#define tOutsideWaveBlend       data[2]
#define tExpandWaveDown         data[3]
#define tWaveTop                data[4]
#define tWaveBottom             data[5]
#define tStopScanlineEffect     data[15]

void AnimTask_CreateSurfWave(u8 taskId)
{
    CMD_ARGS(palette);

    struct BattleAnimBgData animBg;
    u8 scanlineTaskId;
    u16 *x;
    u16 *y;

    x = &gBattle_BG1_X;
    y = &gBattle_BG1_Y;

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
    SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
    SetAnimBgAttribute(1, BG_ANIM_SCREEN_SIZE, 1);
    GetBattleAnimBg1Data(&animBg);
    if (!IsContest())
    {
        SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 1);
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT)
            AnimLoadCompressedBgTilemap(animBg.bgId, gBattleAnimBgTilemap_SurfOpponent);
        else
            AnimLoadCompressedBgTilemap(animBg.bgId, gBattleAnimBgTilemap_SurfPlayer);
    }
    else
    {
        AnimLoadCompressedBgTilemapHandleContest(&animBg, gBattleAnimBgTilemap_SurfContest, TRUE);
    }
    AnimLoadCompressedBgGfx(animBg.bgId, gBattleAnimBgImage_Surf, animBg.tilesOffset);
    if (cmd->palette == ANIM_SURF_PAL_SURF)
        LoadCompressedPalette(gBattleAnimBgPalette_Surf, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);
    else
        LoadCompressedPalette(gBattleAnimBackgroundImageMuddyWater_Pal, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);
    scanlineTaskId = CreateTask(AnimTask_SurfWaveScanlineEffect, gTasks[taskId].priority + 1);
    gTasks[taskId].tScanlineTaskId = scanlineTaskId;
    gTasks[scanlineTaskId].tScanlineState = 0;
    gTasks[scanlineTaskId].tWaveBlend = 0x1000;
    gTasks[scanlineTaskId].tOutsideWaveBlend = 0x1000;
    if (IsContest())
    {
        *x = -80;
        *y = -48;
        gTasks[taskId].tScrollXStep = 2;
        gTasks[taskId].tScrollYStep = 1;
        gTasks[scanlineTaskId].tExpandWaveDown = 0;
    }
    else if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT)
    {
        *x = -224;
        *y = 256;
        gTasks[taskId].tScrollXStep = 2;
        gTasks[taskId].tScrollYStep = -1;
        gTasks[scanlineTaskId].tExpandWaveDown = 1;
    }
    else
    {
        *x = 0;
        *y = -48;
        gTasks[taskId].tScrollXStep = -2;
        gTasks[taskId].tScrollYStep = 1;
        gTasks[scanlineTaskId].tExpandWaveDown = 0;
    }
    SetGpuReg(REG_OFFSET_BG1HOFS, *x);
    SetGpuReg(REG_OFFSET_BG1VOFS, *y);
    if (gTasks[scanlineTaskId].tExpandWaveDown == 0)
    {
        gTasks[scanlineTaskId].tWaveTop = 48;
        gTasks[scanlineTaskId].tWaveBottom = 112;
    }
    else
    {
        gTasks[scanlineTaskId].tWaveTop = 0;
        gTasks[scanlineTaskId].tWaveBottom = 0;
    }
    gTasks[taskId].tBlendUpdateTimer = 1;
    gTasks[taskId].func = AnimTask_CreateSurfWave_Step1;
}

static void AnimTask_CreateSurfWave_Step1(u8 taskId)
{
    struct BattleAnimBgData animBg;
    u8 i;
    u16 lastWaveColor;
    u16 *bgX = &gBattle_BG1_X;
    u16 *bgY = &gBattle_BG1_Y;

    *bgX += gTasks[taskId].tScrollXStep;
    *bgY += gTasks[taskId].tScrollYStep;
    GetBattleAnimBg1Data(&animBg);
    gTasks[taskId].tAccumulatedScrollY += gTasks[taskId].tScrollYStep;
    if (gTasks[taskId].tPaletteCycleTimer++ == 3)
    {
        lastWaveColor = gPlttBufferFaded[BG_PLTT_ID(animBg.paletteId) + 1 + 6];
        for (i = 6; i > 0; i--)
        {
            gPlttBufferFaded[BG_PLTT_ID(animBg.paletteId) + 1 + i] = gPlttBufferFaded[BG_PLTT_ID(animBg.paletteId) + 1 + i - 1];
        }
        gPlttBufferFaded[BG_PLTT_ID(animBg.paletteId) + 1] = lastWaveColor;
        gTasks[taskId].tPaletteCycleTimer = 0;
    }
    if (++gTasks[taskId].tBlendUpdateTimer > 1)
    {
        gTasks[taskId].tBlendUpdateTimer = 0;
        if (++gTasks[taskId].tBlendStep < 14)
        {
            gTasks[gTasks[taskId].tScanlineTaskId].tWaveBlend = (s16)((gTasks[taskId].tBlendStep) | ((16 - gTasks[taskId].tBlendStep) << 8));
            gTasks[taskId].tFadeOutAlpha++;
        }
        if (gTasks[taskId].tBlendStep > 54)
        {
            gTasks[taskId].tFadeOutAlpha--;
            gTasks[gTasks[taskId].tScanlineTaskId].tWaveBlend = (s16)((gTasks[taskId].tFadeOutAlpha) | ((16 - gTasks[taskId].tFadeOutAlpha) << 8));
        }
    }
    if (!(gTasks[gTasks[taskId].tScanlineTaskId].tWaveBlend & 0x1F))
    {
        gTasks[taskId].tBgCleared = gTasks[gTasks[taskId].tScanlineTaskId].tWaveBlend & 0x1F;
        gTasks[taskId].func = AnimTask_CreateSurfWave_Step2;
    }
}

static void AnimTask_CreateSurfWave_Step2(u8 taskId)
{
    u16 *bgX = &gBattle_BG1_X;
    u16 *bgY = &gBattle_BG1_Y;
    if (gTasks[taskId].tBgCleared == 0)
    {
        ClearBattleAnimBg(1);
        ClearBattleAnimBg(2);
        gTasks[taskId].tBgCleared++;
    }
    else
    {
        if (!IsContest())
            SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 0);
        *bgX = 0;
        *bgY = 0;
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 0));
        gTasks[gTasks[taskId].tScanlineTaskId].tStopScanlineEffect = -1;
        DestroyAnimVisualTask(taskId);
    }
}

static void AnimTask_SurfWaveScanlineEffect(u8 taskId)
{
    s16 i;
    struct ScanlineEffectParams params;
    struct Task *task = &gTasks[taskId];

    switch (task->tScanlineState)
    {
    case 0:
        for (i = 0; i < task->tWaveTop; i++)
            gScanlineEffectRegBuffers[0][i] = gScanlineEffectRegBuffers[1][i] = task->tOutsideWaveBlend;
        for (i = task->tWaveTop; i < task->tWaveBottom; i++)
            gScanlineEffectRegBuffers[0][i] = gScanlineEffectRegBuffers[1][i] = task->tWaveBlend;
        for (i = task->tWaveBottom; i < 160; i++)
            gScanlineEffectRegBuffers[0][i] = gScanlineEffectRegBuffers[1][i] = task->tOutsideWaveBlend;

        if (task->tWaveTop == 0)
            gScanlineEffectRegBuffers[0][i] = gScanlineEffectRegBuffers[1][i] = task->tWaveBlend;
        else
            gScanlineEffectRegBuffers[0][i] = gScanlineEffectRegBuffers[1][i] = task->tOutsideWaveBlend;

        params.dmaDest = &REG_BLDALPHA;
        params.dmaControl = SCANLINE_EFFECT_DMACNT_16BIT;
        params.initState = 1;
        params.unused9 = 0;
        ScanlineEffect_SetParams(params);
        task->tScanlineState++;
        break;
    case 1:
        if (task->tExpandWaveDown == 0)
        {
            if (--task->tWaveTop <= 0)
            {
                task->tWaveTop = 0;
                task->tScanlineState++;
            }
        }
        else if (++task->tWaveBottom > 111)
        {
            task->tScanlineState++;
        }

        for (i = 0; i < task->tWaveTop; i++)
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = task->tOutsideWaveBlend;
        for (i = task->tWaveTop; i < task->tWaveBottom; i++)
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = task->tWaveBlend;
        for (i = task->tWaveBottom; i < 160; i++)
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = task->tOutsideWaveBlend;
        break;
    case 2:
        for (i = 0; i < task->tWaveTop; i++)
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = task->tOutsideWaveBlend;
        for (i = task->tWaveTop; i < task->tWaveBottom; i++)
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = task->tWaveBlend;
        for (i = task->tWaveBottom; i < 160; i++)
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][i] = task->tOutsideWaveBlend;

        if (task->tStopScanlineEffect == -1)
        {
            ScanlineEffect_Stop();
            DestroyTask(taskId);
        }
        break;
    }
}

#undef tScrollXStep
#undef tScrollYStep
#undef tAccumulatedScrollY
#undef tBlendStep
#undef tFadeOutAlpha
#undef tPaletteCycleTimer
#undef tBlendUpdateTimer
#undef tScanlineTaskId
#undef tBgCleared
#undef tScanlineState
#undef tWaveBlend
#undef tOutsideWaveBlend
#undef tExpandWaveDown
#undef tWaveTop
#undef tWaveBottom
#undef tStopScanlineEffect

#define sTimer  data[0]
#define sSpeedX data[1] // Bit 0 set if moving left
#define sSpeedY data[2]
#define sX      data[3] // 8 bits of fraction
#define sY      data[4] // 8 bits of fraction

static void AnimSmallDriftingBubbles(struct Sprite *sprite)
{
    s16 randData;
    s16 randData2;

    sprite->oam.tileNum += 8;
    InitSpritePosToAnimTarget(sprite, TRUE);
    randData = (Random2() & 0xFF) | 256;
    randData2 = (Random2() & 0x1FF);
    if (randData2 > 255)
        randData2 = 256 - randData2;
    sprite->sSpeedX = randData;
    sprite->sSpeedY = randData2;
    sprite->callback = AnimSmallDriftingBubbles_Step;
}

static void AnimSmallDriftingBubbles_Step(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    if (sprite->sSpeedX & 1)
        sprite->x2 = -(sprite->sX >> 8);
    else
        sprite->x2 = sprite->sX >> 8;
    sprite->y2 = sprite->sY >> 8;
    if (++sprite->sTimer == 21)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sSpeedX
#undef sSpeedY
#undef sX
#undef sY

#define tState            data[0]
#define tPower            data[1]
#define tActiveSprites    data[2]
#define tTimer            data[3]
#define tShakeCount       data[4]
#define tAttackerY        data[5]
#define tAttackerSpriteId data[15]

void AnimTask_WaterSpoutLaunch(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    task->tAttackerSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->tAttackerY = gSprites[task->tAttackerSpriteId].y;
    task->tPower = GetWaterSpoutPowerForAnim();
    PrepareBattlerSpriteForRotScale(task->tAttackerSpriteId, ST_OAM_OBJ_NORMAL);
    task->func = AnimTask_WaterSpoutLaunch_Step;
}

static void AnimTask_WaterSpoutLaunch_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        PrepareEruptAnimTaskData(task, task->tAttackerSpriteId, 0x100, 0x100, 0xE0, 0x200, 32);
        task->tState++;
    case 1:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            if (++task->tShakeCount & 1)
            {
                gSprites[task->tAttackerSpriteId].x2 = 3;
                gSprites[task->tAttackerSpriteId].y++;
            }
            else
            {
                gSprites[task->tAttackerSpriteId].x2 = -3;
            }
        }
        if (UpdateEruptAnimTask(task) == 0)
        {
            SetBattlerSpriteYOffsetFromYScale(task->tAttackerSpriteId);
            gSprites[task->tAttackerSpriteId].x2 = 0;
            task->tTimer = 0;
            task->tShakeCount = 0;
            task->tState++;
        }
        break;
    case 2:
        if (++task->tTimer > 4)
        {
            PrepareEruptAnimTaskData(task, task->tAttackerSpriteId, 0xE0, 0x200, 0x180, 0xE0, 8);
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 3:
        if (UpdateEruptAnimTask(task) == 0)
        {
            task->tTimer = 0;
            task->tShakeCount = 0;
            task->tState++;
        }
        break;
    case 4:
        CreateWaterSpoutLaunchDroplets(task, taskId);
        task->tState++;
    case 5:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            if (++task->tShakeCount & 1)
                gSprites[task->tAttackerSpriteId].y2 += 2;
            else
                gSprites[task->tAttackerSpriteId].y2 -= 2;
            if (task->tShakeCount == 10)
            {
                PrepareEruptAnimTaskData(task, task->tAttackerSpriteId, 0x180, 0xE0, 0x100, 0x100, 8);
                task->tTimer = 0;
                task->tShakeCount = 0;
                task->tState++;
            }
        }
        break;
    case 6:
        gSprites[task->tAttackerSpriteId].y--;
        if (UpdateEruptAnimTask(task) == 0)
        {
            ResetSpriteRotScale(task->tAttackerSpriteId);
            gSprites[task->tAttackerSpriteId].y = task->tAttackerY;
            task->tShakeCount = 0;
            task->tState++;
        }
        break;
    case 7:
        if (task->tActiveSprites == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

// Returns a value 0-3 relative to which quarter HP the attacker is in
// A higher number results in more water sprites during the Water Spout animation
static u8 GetWaterSpoutPowerForAnim(void)
{
    u8 i;
    u16 hp;
    u16 maxhp;
    u16 partyIndex;
    struct Pokemon *slot;

    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        partyIndex = gBattlerPartyIndexes[gBattleAnimAttacker];
        slot =  &gPlayerParty[partyIndex];
        maxhp = GetMonData(slot, MON_DATA_MAX_HP);
        hp = GetMonData(slot, MON_DATA_HP);
        maxhp /= 4;
    }
    else
    {
        partyIndex = gBattlerPartyIndexes[gBattleAnimAttacker];
        slot =  &gEnemyParty[partyIndex];
        maxhp = GetMonData(slot, MON_DATA_MAX_HP);
        hp = GetMonData(slot, MON_DATA_HP);
        maxhp /= 4;
    }
    for (i = 0; i < 3; i++)
    {
        if (hp < maxhp * (i + 1))
            return i;
    }
    return 3;
}

#define sState     data[0]
#define sIndex     data[1]
#define sX         data[2] // 4 bits of fraction
#define sY         data[3] // 4 bits of fraction
#define sSpeedX    data[4]
#define sSpeedY    data[5]
#define sTaskId    data[6]
#define sCountSlot data[7] // Task data slot counting the active sprites

static void CreateWaterSpoutLaunchDroplets(struct Task *task, u8 taskId)
{
    s16 i;
    s16 attackerCoordX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    s16 attackerCoordY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    s16 trigIndex = 172;
    u8 subpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker) - 1;
    s16 increment = 4 - task->tPower;
    u8 spriteId;

    if (increment <= 0)
        increment = 1;
    for (i = 0; i < 20; i += increment)
    {
        spriteId = CreateSprite(&gSmallWaterOrbSpriteTemplate, attackerCoordX, attackerCoordY, subpriority);
        if (spriteId != MAX_SPRITES)
        {
            gSprites[spriteId].sIndex = i;
            gSprites[spriteId].sX = attackerCoordX * 16;
            gSprites[spriteId].sY = attackerCoordY * 16;
            gSprites[spriteId].sSpeedX = Cos(trigIndex, 64);
            gSprites[spriteId].sSpeedY = Sin(trigIndex, 64);
            gSprites[spriteId].sTaskId = taskId;
            gSprites[spriteId].sCountSlot = 2;
            if (task->tActiveSprites & 1)
                AnimSmallWaterOrb(&gSprites[spriteId]);
            task->tActiveSprites++;
        }
        trigIndex = (trigIndex + increment * 2);
        trigIndex &= 0xFF;
    }
}

#undef tState
#undef tPower
#undef tActiveSprites
#undef tTimer
#undef tShakeCount
#undef tAttackerY
#undef tAttackerSpriteId

static void AnimSmallWaterOrb(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->sSpeedX += (sprite->sIndex % 6) * 3;
        sprite->sSpeedY += (sprite->sIndex % 3) * 3;
        sprite->sState++;
    case 1:
        sprite->sX += sprite->sSpeedX;
        sprite->sY += sprite->sSpeedY;
        sprite->x = sprite->sX >> 4;
        sprite->y = sprite->sY >> 4;
        if (sprite->x < -8 || sprite->x > 248 || sprite->y < -8 || sprite->y > 120)
        {
            gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
            DestroySprite(sprite);
        }
        break;
    }
}

#undef sState
#undef sIndex
#undef sX
#undef sY
#undef sSpeedX
#undef sSpeedY
#undef sTaskId
#undef sCountSlot

#define tState         data[0]
#define tPower         data[1]
#define tSpawnTimer    data[2]
#define tMinX          data[4]
#define tXRange        data[5]
#define tBaseY         data[6]
#define tX             data[7]
#define tSinIndex      data[8]
#define tActiveSprites data[9]
#define tDropletHit    data[10]
#define tNumDroplets   data[11]
#define tMaxDroplets   data[12]
#define tShakeStarted  data[13]

void AnimTask_WaterSpoutRain(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    task->tPower = GetWaterSpoutPowerForAnim();
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        task->tMinX = 136;
        task->tBaseY = 40;
    }
    else
    {
        task->tMinX = 16;
        task->tBaseY = 80;
    }
    task->tXRange = 98;
    task->tX = task->tMinX + 49;
    task->tMaxDroplets = task->tPower * 5 + 5;
    task->func = AnimTask_WaterSpoutRain_Step;
}

static void AnimTask_WaterSpoutRain_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u8 taskId2;

    switch (task->tState)
    {
    case 0:
        if (++task->tSpawnTimer > 2)
        {
            task->tSpawnTimer = 0;
            CreateWaterSpoutRainDroplet(task, taskId);
        }
        if (task->tDropletHit != 0 && task->tShakeStarted == 0)
        {
            gBattleAnimArgs[0] = ANIM_TARGET;
            gBattleAnimArgs[1] = 0;
            gBattleAnimArgs[2] = 12;
            taskId2 = CreateTask(AnimTask_HorizontalShake, 80);
            if (taskId2 != TASK_NONE)
            {
                gTasks[taskId2].func(taskId2);
                gAnimVisualTaskCount++;
            }
            gBattleAnimArgs[0] = ANIM_DEF_PARTNER;
            taskId2 = CreateTask(AnimTask_HorizontalShake, 80);
            if (taskId2 != TASK_NONE)
            {
                gTasks[taskId2].func(taskId2);
                gAnimVisualTaskCount++;
            }
            task->tShakeStarted = 1;
        }
        if (task->tNumDroplets >= task->tMaxDroplets)
            task->tState++;
        break;
    case 1:
        if (task->tActiveSprites == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

#define sState     data[0]
#define sDestY     data[5]
#define sTaskId    data[6]
#define sCountSlot data[7] // Task data slot counting the active sprites

static void CreateWaterSpoutRainDroplet(struct Task *task, u8 taskId)
{
    u16 yPosArg = ((gSineTable[task->tSinIndex] + 3) >> 4) + task->tBaseY;
    u8 spriteId = CreateSprite(&gSmallWaterOrbSpriteTemplate, task->tX, 0, 0);

    if (spriteId != MAX_SPRITES)
    {
        gSprites[spriteId].callback = AnimWaterSpoutRain;
        gSprites[spriteId].sDestY = yPosArg;
        gSprites[spriteId].sTaskId = taskId;
        gSprites[spriteId].sCountSlot = 9;
        task->tActiveSprites++;
    }
    task->tNumDroplets++;
    task->tSinIndex = (task->tSinIndex + 39) & 0xFF;
    task->tX = (ISO_RANDOMIZE2(task->tX) % task->tXRange) + task->tMinX;
}

#define sHitSpriteId data[1]

static void AnimWaterSpoutRain(struct Sprite *sprite)
{
    if (sprite->sState == 0)
    {
        sprite->y += 8;
        if (sprite->y >= sprite->sDestY)
        {
            gTasks[sprite->sTaskId].tDropletHit = 1;
            sprite->sHitSpriteId = CreateSprite(&gWaterHitSplatSpriteTemplate, sprite->x, sprite->y, 1);
            if (sprite->sHitSpriteId != MAX_SPRITES)
            {
                StartSpriteAffineAnim(&gSprites[sprite->sHitSpriteId], 3);
                gSprites[sprite->sHitSpriteId].sTaskId = sprite->sTaskId;
                gSprites[sprite->sHitSpriteId].sCountSlot = sprite->sCountSlot;
                gSprites[sprite->sHitSpriteId].callback = AnimWaterSpoutRainHit;
            }
            DestroySprite(sprite);
        }
    }
}

#undef tState
#undef tPower
#undef tSpawnTimer
#undef tMinX
#undef tXRange
#undef tBaseY
#undef tX
#undef tSinIndex
#undef tActiveSprites
#undef tDropletHit
#undef tNumDroplets
#undef tMaxDroplets
#undef tShakeStarted

#undef sHitSpriteId

#define sFlickerTimer data[1]
#define sFlickerCount data[2]

static void AnimWaterSpoutRainHit(struct Sprite *sprite)
{
    if (++sprite->sFlickerTimer > 1)
    {
        sprite->sFlickerTimer = 0;
        sprite->invisible ^= 1;
        if (++sprite->sFlickerCount == 12)
        {
            gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
            FreeOamMatrix(sprite->oam.matrixNum);
            DestroySprite(sprite);
        }
    }
}

#undef sFlickerTimer
#undef sFlickerCount

#undef sState
#undef sDestY
#undef sTaskId
#undef sCountSlot

#define tState         data[0]
#define tTimer         data[1]
#define tSpawnTimer    data[2]
#define tAttackerX     data[3]
#define tAttackerY     data[4]
#define tDestX         data[5]
#define tDestY         data[6]
#define tDirection     data[7]
#define tActiveSprites data[8]
#define tArcAmplitude  data[9]
#define tDropletHit    data[10]
#define tPasses        data[12]
#define tDone          data[13]

void AnimTask_WaterSport(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    task->tAttackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    task->tAttackerY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    task->tDirection = (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER) ? 1 : -1;
    if (IsContest())
        task->tDirection *= -1;
    task->tDestX = task->tAttackerX + task->tDirection * 8;
    task->tDestY = task->tAttackerY - task->tDirection * 8;
    task->tArcAmplitude = -32;
    task->tTimer = 0;
    task->tState = 0;
    task->func = AnimTask_WaterSport_Step;
}

static void AnimTask_WaterSport_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        CreateWaterSportDroplet(task);
        if (task->tDropletHit != 0)
            task->tState++;
        break;
    case 1:
        CreateWaterSportDroplet(task);
        if (++task->tTimer > 16)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 2:
        CreateWaterSportDroplet(task);
        task->tDestX += task->tDirection * 6;
        if (!(task->tDestX >= -16 && task->tDestX <= 256))
        {
            if (++task->tPasses > 2)
            {
                task->tDone = 1;
                task->tState = 6;
                task->tTimer = 0;
            }
            else
            {
                task->tTimer = 0;
                task->tState++;
            }
        }
        break;
    case 3:
        CreateWaterSportDroplet(task);
        task->tDestY -= task->tDirection * 2;
        if (++task->tTimer > 7)
            task->tState++;
        break;
    case 4:
        CreateWaterSportDroplet(task);
        task->tDestX -= task->tDirection * 6;
        if (!(task->tDestX >= -16 && task->tDestX <= 256))
        {
            task->tPasses++;
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 5:
        CreateWaterSportDroplet(task);
        task->tDestY -= task->tDirection * 2;
        if (++task->tTimer > 7)
            task->tState = 2;
        break;
    case 6:
        if (task->tActiveSprites == 0)
            task->tState++;
        break;
    default:
        DestroyAnimVisualTask(taskId);
        break;
    }
}

static void CreateWaterSportDroplet(struct Task *task)
{
    u8 spriteId;

    if (++task->tSpawnTimer > 1)
    {
        task->tSpawnTimer = 0;
        spriteId = CreateSprite(&gSmallWaterOrbSpriteTemplate, task->tAttackerX, task->tAttackerY, 10);
        if (spriteId != MAX_SPRITES)
        {
            gSprites[spriteId].sTransl_Duration = 16;
            gSprites[spriteId].sTransl_DestX = task->tDestX;
            gSprites[spriteId].sTransl_DestY = task->tDestY;
            gSprites[spriteId].sTransl_ArcAmpl = task->tArcAmplitude;
            InitAnimArcTranslation(&gSprites[spriteId]);
            gSprites[spriteId].callback = AnimWaterSportDroplet;
            task->tActiveSprites++;
        }
    }
}

static void AnimWaterSportDroplet(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
    {
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->sTransl_Duration = 6;
        sprite->sTransl_DestX = (Random2() & 0x1F) - 16 + sprite->x;
        sprite->sTransl_DestY = (Random2() & 0x1F) - 16 + sprite->y;
        sprite->sTransl_ArcAmpl = -((Random2() & 7) + 1);
        InitAnimArcTranslation(sprite);
        sprite->callback = AnimWaterSportDroplet_Step;
    }
}

static void AnimWaterSportDroplet_Step(struct Sprite *sprite)
{
    u16 i;

    if (TranslateAnimHorizontalArc(sprite))
    {
        for (i = 0; i < NUM_TASKS; i++)
        {
            if (gTasks[i].func == AnimTask_WaterSport_Step)
            {
                gTasks[i].tDropletHit = 1;
                gTasks[i].tActiveSprites--;
                DestroySprite(sprite);
            }
        }
    }
}

#undef tState
#undef tTimer
#undef tSpawnTimer
#undef tAttackerX
#undef tAttackerY
#undef tDestX
#undef tDestY
#undef tDirection
#undef tActiveSprites
#undef tArcAmplitude
#undef tDropletHit
#undef tPasses
#undef tDone

#define sRiseSpeed  data[0]
#define sAngleSpeed data[1]
#define sAmplitude  data[2]
#define sDuration   data[3]
#define sRiseY      data[4] // Tenths of a pixel
#define sAngle      data[5]

static void AnimWaterPulseBubble(struct Sprite *sprite)
{
    CMD_ARGS(x, y, riseSpeed, angleSpeed, amplitude, duration);

    sprite->x = cmd->x;
    sprite->y = cmd->y;
    sprite->sRiseSpeed = cmd->riseSpeed;
    sprite->sAngleSpeed = cmd->angleSpeed;
    sprite->sAmplitude = cmd->amplitude;
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimWaterPulseBubble_Step;
}

static void AnimWaterPulseBubble_Step(struct Sprite *sprite)
{
    sprite->sRiseY -= sprite->sRiseSpeed;
    sprite->y2 = sprite->sRiseY / 10;
    sprite->sAngle = (sprite->sAngle + sprite->sAngleSpeed) & 0xFF;
    sprite->x2 = Sin(sprite->sAngle, sprite->sAmplitude);
    if (--sprite->sDuration == 0)
        DestroyAnimSprite(sprite);
}

#undef sRiseSpeed
#undef sAngleSpeed
#undef sAmplitude
#undef sDuration
#undef sRiseY
#undef sAngle

// Data of the bubbles created by CreateWaterPulseRingBubbles
#define sDuration data[0]
#define sSpeedX   data[1]
#define sSpeedY   data[2]
#define sX        data[3] // 7 bits of fraction
#define sY        data[4] // 7 bits of fraction

static void AnimWaterPulseRingBubble(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x2 = sprite->sX >> 7;
    sprite->y2 = sprite->sY >> 7;
    if (--sprite->sDuration == 0)
    {
        FreeSpriteOamMatrix(sprite);
        DestroySprite(sprite);
    }
}

#define sTimer          data[0]
#define sDestX          data[1]
#define sDestY          data[2]
#define sRingDuration   data[3]
#define sBubbleInterval data[4]
#define sBubbleTimer    data[5]

void AnimWaterPulseRing(struct Sprite *sprite)
{
    CMD_ARGS(x, y, ringDuration, bubbleInterval);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sDestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sDestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sRingDuration = cmd->ringDuration;
    sprite->sBubbleInterval = cmd->bubbleInterval;
    sprite->callback = AnimWaterPulseRing_Step;
}

static void AnimWaterPulseRing_Step(struct Sprite *sprite)
{
    int xDiff = sprite->sDestX - sprite->x;
    int yDiff = sprite->sDestY - sprite->y;

    sprite->x2 = (sprite->sTimer * xDiff) / sprite->sRingDuration;
    sprite->y2 = (sprite->sTimer * yDiff) / sprite->sRingDuration;
    if (++sprite->sBubbleTimer == sprite->sBubbleInterval)
    {
        sprite->sBubbleTimer = 0;
        CreateWaterPulseRingBubbles(sprite, xDiff, yDiff);
    }
    if (sprite->sRingDuration == sprite->sTimer)
        DestroyAnimSprite(sprite);
    sprite->sTimer++;
}

static void CreateWaterPulseRingBubbles(struct Sprite *sprite, int xDiff, int yDiff)
{
    s16 combinedX;
    s16 combinedY;
    s16 i;
    s16 bubbleOffset;
    s16 verticalDirection = 1; // The original routine sets this direction but never reads it.
    s16 bubbleSpeedY;
    s16 bubbleSpeedX;
    u8 spriteId;

    bubbleOffset = sprite->sTimer / 2;
    combinedX = sprite->x + sprite->x2;
    combinedY = sprite->y + sprite->y2;
    if (yDiff < 0)
        verticalDirection *= -1;
    bubbleSpeedY = yDiff + (Random2() % 10) - 5;
    bubbleSpeedX = -xDiff + (Random2() % 10) - 5;

    for (i = 0; i < 1; i++)
    {
        spriteId = CreateSprite(&gWaterPulseRingBubbleSpriteTemplate, combinedX, combinedY + bubbleOffset, 130);
        gSprites[spriteId].sDuration = 20;
        gSprites[spriteId].sSpeedX = bubbleSpeedY;
        gSprites[spriteId].subpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker) - 1;
        if (bubbleSpeedX < 0)
            gSprites[spriteId].sSpeedY = -bubbleSpeedX;
        else
            gSprites[spriteId].sSpeedY = bubbleSpeedX;
    }
    for (i = 0; i < 1; i++)
    {
        spriteId = CreateSprite(&gWaterPulseRingBubbleSpriteTemplate, combinedX, combinedY - bubbleOffset, 130);
        gSprites[spriteId].sDuration = 20;
        gSprites[spriteId].sSpeedX = bubbleSpeedY;
        gSprites[spriteId].subpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker) - 1;
        if (bubbleSpeedX > 0)
            gSprites[spriteId].sSpeedY = -bubbleSpeedX;
        else
            gSprites[spriteId].sSpeedY = bubbleSpeedX;
    }
}

#undef sDuration
#undef sSpeedX
#undef sSpeedY
#undef sX
#undef sY

#undef sTimer
#undef sDestX
#undef sDestY
#undef sRingDuration
#undef sBubbleInterval
#undef sBubbleTimer
