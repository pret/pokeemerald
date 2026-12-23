#include "global.h"
#include "malloc.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "battle_interface.h"
#include "decompress.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "main.h"
#include "math_util.h"
#include "palette.h"
#include "random.h"
#include "scanline_effect.h"
#include "sound.h"
#include "trig.h"
#include "util.h"
#include "constants/rgb.h"
#include "constants/songs.h"

static void AnimSlidingHit(struct Sprite *);
static void AnimWhipHit(struct Sprite *);
static void AnimFlickeringPunch(struct Sprite *);
static void AnimCuttingSlice(struct Sprite *);
static void AnimAirCutterSlice(struct Sprite *);
static void AnimSlice_Step(struct Sprite *);
static void AnimCirclingMusicNote(struct Sprite *);
static void AnimCirclingMusicNote_Step(struct Sprite *);
static void AnimProtect(struct Sprite *);
static void AnimProtect_Step(struct Sprite *);
static void AnimMilkBottle(struct Sprite *);
static void AnimMilkBottle_Step1(struct Sprite *);
static void AnimMilkBottle_Step2(struct Sprite *, int, int);
static void AnimGrantingStars(struct Sprite *);
static void AnimSparklingStars(struct Sprite *);
static void AnimBubbleBurst(struct Sprite *);
static void AnimBubbleBurst_Step(struct Sprite *);
static void AnimSleepLetterZ(struct Sprite *);
static void AnimSleepLetterZ_Step(struct Sprite *);
static void AnimLockOnTarget(struct Sprite *);
static void AnimLockOnTarget_Step1(struct Sprite *);
static void AnimLockOnTarget_Step2(struct Sprite *);
static void AnimLockOnTarget_Step3(struct Sprite *);
static void AnimLockOnTarget_Step4(struct Sprite *);
static void AnimLockOnTarget_Step5(struct Sprite *);
static void AnimLockOnTarget_Step6(struct Sprite *);
static void AnimLockOnMoveTarget(struct Sprite *);
static void AnimBowMon(struct Sprite *);
static void AnimBowMon_Step1(struct Sprite *);
static void AnimBowMon_Step1_Callback(struct Sprite *);
static void AnimBowMon_Step2(struct Sprite *);
static void AnimBowMon_Step3(struct Sprite *);
static void AnimBowMon_Step4(struct Sprite *);
static void AnimBowMon_Step3_Callback(struct Sprite *);
static void AnimTipMon(struct Sprite *);
static void AnimTipMon_Step(struct Sprite *);
static void AnimSlashSlice(struct Sprite *);
static void AnimFalseSwipeSlice(struct Sprite *);
static void AnimFalseSwipeSlice_Step1(struct Sprite *);
static void AnimFalseSwipeSlice_Step2(struct Sprite *);
static void AnimFalseSwipeSlice_Step3(struct Sprite *);
static void AnimFalseSwipePositionedSlice(struct Sprite *);
static void AnimEndureEnergy(struct Sprite *);
static void AnimEndureEnergy_Step(struct Sprite *);
static void AnimSharpenSphere(struct Sprite *);
static void AnimSharpenSphere_Step(struct Sprite *);
static void AnimConversion(struct Sprite *);
static void AnimConversion2(struct Sprite *);
static void AnimConversion2_Step(struct Sprite *);
static void AnimMoon(struct Sprite *);
static void AnimMoon_Step(struct Sprite *);
static void AnimMoonlightSparkle(struct Sprite *);
static void AnimMoonlightSparkle_Step(struct Sprite *);
static void AnimHornHit(struct Sprite *);
static void AnimHornHit_Step(struct Sprite *);
static void AnimSuperFang(struct Sprite *);
static void AnimWavyMusicNotes(struct Sprite *);
static void AnimWavyMusicNotes_Step(struct Sprite *);
static void AnimWavyMusicNotes_CalcVelocity(s16, s16, s16 *, s16 *, s8);
static void AnimFlyingMusicNotes(struct Sprite *);
static void AnimFlyingMusicNotes_Step(struct Sprite *);
static void AnimBellyDrumHand(struct Sprite *);
static void AnimSlowFlyingMusicNotes(struct Sprite *);
static void AnimSlowFlyingMusicNotes_Step(struct Sprite *);
static void AnimThoughtBubble(struct Sprite *);
static void AnimThoughtBubble_Step(struct Sprite *);
static void AnimMetronomeFinger(struct Sprite *);
static void AnimMetronomeFinger_Step(struct Sprite *);
static void AnimFollowMeFinger(struct Sprite *);
static void AnimFollowMeFinger_Step1(struct Sprite *);
static void AnimFollowMeFinger_Step2(struct Sprite *);
static void AnimTauntFinger(struct Sprite *);
static void AnimTauntFinger_Step1(struct Sprite *);
static void AnimTauntFinger_Step2(struct Sprite *);
static void AnimTask_MoonlightEndFade_Step(u8 taskId);
static void AnimTask_SkullBashPositionSet(u8);
static void AnimTask_SkullBashPositionReset(u8);
static void AnimTask_DoubleTeam_Step(u8);
static void AnimDoubleTeam(struct Sprite *);
static void AnimCirclingFinger(struct Sprite *);
static void AnimBouncingMusicNote(struct Sprite *);
static void AnimBouncingMusicNote_Step(struct Sprite *);
static void AnimVibrateBattlerBack(struct Sprite *);
static void AnimMovingClamp(struct Sprite *);
static void AnimMovingClamp_Step(struct Sprite *);
static void AnimMovingClamp_End(struct Sprite *);
static void AnimKinesisZapEnergy(struct Sprite *);
static void AnimSwordsDanceBlade(struct Sprite *);
static void AnimSwordsDanceBlade_Step(struct Sprite *);
static void AnimSonicBoomProjectile(struct Sprite *);
static void AnimAirWaveProjectile(struct Sprite *);
static void AnimAirWaveProjectile_Step1(struct Sprite *sprite);
static void AnimAirWaveProjectile_Step2(struct Sprite *sprite);
static void AnimVoidLines(struct Sprite *);
static void AnimVoidLines_Step(struct Sprite *);
static void AnimCoinThrow(struct Sprite *);
static void AnimFallingCoin(struct Sprite *);
static void AnimFallingCoin_Step(struct Sprite *);
static void AnimBulletSeed(struct Sprite *);
static void AnimBulletSeed_Step1(struct Sprite *);
static void AnimBulletSeed_Step2(struct Sprite *);
static void AnimRazorWindTornado(struct Sprite *);
static void AnimViceGripPincer(struct Sprite *);
static void AnimViceGripPincer_Step(struct Sprite *);
static void AnimGuillotinePincer(struct Sprite *);
static void AnimGuillotinePincer_Step1(struct Sprite *);
static void AnimGuillotinePincer_Step2(struct Sprite *);
static void AnimGuillotinePincer_Step3(struct Sprite *);
static void AnimBreathPuff(struct Sprite *);
static void AnimAngerMark(struct Sprite *);
static void AnimPencil(struct Sprite *);
static void AnimPencil_Step(struct Sprite *);
static void AnimBlendThinRing(struct Sprite *);
static void AnimHyperVoiceRing(struct Sprite *);
static void AnimUproarRing(struct Sprite *);
static void AnimSoftBoiledEgg(struct Sprite *);
static void AnimSoftBoiledEgg_Step1(struct Sprite *);
static void AnimSoftBoiledEgg_Step2(struct Sprite *);
static void AnimSoftBoiledEgg_Step3(struct Sprite *);
static void AnimSoftBoiledEgg_Step3_Callback1(struct Sprite *);
static void AnimSoftBoiledEgg_Step3_Callback2(struct Sprite *);
static void AnimSoftBoiledEgg_Step4(struct Sprite *);
static void AnimSoftBoiledEgg_Step4_Callback(struct Sprite *);
static void AnimSpeedDust(struct Sprite *);
static void AnimHealBellMusicNote(struct Sprite *);
static void AnimMagentaHeart(struct Sprite *);
static void AnimRedHeartProjectile(struct Sprite *);
static void AnimRedHeartProjectile_Step(struct Sprite *);
static void AnimRedHeartRising(struct Sprite *);
static void AnimRedHeartRising_Step(struct Sprite *);
static void AnimOrbitFast(struct Sprite *);
static void AnimOrbitFast_Step(struct Sprite *);
static void AnimOrbitScatter(struct Sprite *);
static void AnimOrbitScatter_Step(struct Sprite *);
static void AnimSpitUpOrb(struct Sprite *);
static void AnimSpitUpOrb_Step(struct Sprite *sprite);
static void AnimEyeSparkle(struct Sprite *);
static void AnimEyeSparkle_Step(struct Sprite *sprite);
static void AnimAngel(struct Sprite *);
static void AnimPinkHeart(struct Sprite *);
static void AnimDevil(struct Sprite *);
static void AnimFurySwipes(struct Sprite *);
static void AnimMovementWaves(struct Sprite *);
static void AnimMovementWaves_Step(struct Sprite *);
static void AnimJaggedMusicNote(struct Sprite *);
static void AnimJaggedMusicNote_Step(struct Sprite *);
static void AnimPerishSongMusicNote2(struct Sprite *);
static void AnimPerishSongMusicNote(struct Sprite *);
static void AnimPerishSongMusicNote_Step1(struct Sprite *);
static void AnimPerishSongMusicNote_Step2(struct Sprite *);
static void AnimGuardRing(struct Sprite *);
static void AnimTask_Withdraw_Step(u8);
static void AnimTask_GrowAndGrayscale_Step(u8);
static void AnimTask_Minimize_Step(u8);
static void CreateMinimizeSprite(struct Task *, u8);
static void ClonedMinizeSprite_Step(struct Sprite *);
static void AnimTask_Splash_Step(u8);
static void AnimTask_GrowAndShrink_Step(u8);
static void AnimTask_ThrashMoveMonHorizontal_Step(u8);
static void AnimTask_ThrashMoveMonVertical_Step(u8);
static void AnimTask_SketchDrawMon_Step(u8);
static void AnimTask_AttackerStretchAndDisappear_Step(u8);
static void AnimTask_ExtremeSpeedImpact_Step(u8);
static void AnimTask_ExtremeSpeedMonReappear_Step(u8);
static void AnimTask_SpeedDust_Step(u8);
static void AnimTask_FakeOut_Step1(u8);
static void AnimTask_FakeOut_Step2(u8);
static void AnimTask_HeartsBackground_Step(u8);
static void AnimTask_ScaryFace_Step(u8);
static void AnimTask_UproarDistortion_Step(u8);

static const union AnimCmd sAnim_Whip[] =
{
    ANIMCMD_FRAME(64, 3),
    ANIMCMD_FRAME(80, 3),
    ANIMCMD_FRAME(96, 3),
    ANIMCMD_FRAME(112, 6),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_Whip_Flipped[] =
{
    ANIMCMD_FRAME(64, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(80, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(96, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(112, 6, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_Whip[] =
{
    sAnim_Whip,
    sAnim_Whip_Flipped,
};

const struct SpriteTemplate gSlamHitSpriteTemplate =
{
    .tileTag = ANIM_TAG_SLAM_HIT,
    .paletteTag = ANIM_TAG_SLAM_HIT,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_Whip,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimWhipHit,
};

const struct SpriteTemplate gVineWhipSpriteTemplate =
{
    .tileTag = ANIM_TAG_WHIP_HIT,
    .paletteTag = ANIM_TAG_WHIP_HIT,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_Whip,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimWhipHit,
};

static const union AnimCmd sAnim_SlidingHit[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(48, 4),
    ANIMCMD_FRAME(64, 5),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_SlidingHit[] =
{
    sAnim_SlidingHit,
};

// Unused
static const struct SpriteTemplate sSlidingHit1SpriteTemplate =
{
    .tileTag = ANIM_TAG_HIT,
    .paletteTag = ANIM_TAG_HIT,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_SlidingHit,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSlidingHit,
};

// Unused
static const struct SpriteTemplate sSlidingHit2SpriteTemplate =
{
    .tileTag = ANIM_TAG_HIT_2,
    .paletteTag = ANIM_TAG_HIT_2,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_SlidingHit,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSlidingHit,
};

static const union AffineAnimCmd sAffineAnim_FlickeringPunch_Normal[] = {
    AFFINEANIMCMD_FRAME(256, 256, 0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_FlickeringPunch_TurnedTopLeft[] = {
    AFFINEANIMCMD_FRAME(256, 256, 32, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_FlickeringPunch_TurnedLeft[] = {
    AFFINEANIMCMD_FRAME(256, 256, 64, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_FlickeringPunch_TurnedBottomLeft[] = {
    AFFINEANIMCMD_FRAME(256, 256, 96, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_FlickeringPunch_UpsideDown[] = {
    AFFINEANIMCMD_FRAME(256, 256, -128, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_FlickeringPunch_TurnedBottomRight[] = {
    AFFINEANIMCMD_FRAME(256, 256, -96, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_FlickeringPunch_TurnedRight[] = {
    AFFINEANIMCMD_FRAME(256, 256, -64, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_FlickeringPunch_TurnedTopRight[] = {
    AFFINEANIMCMD_FRAME(256, 256, -32, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_FlickeringPunch[] = {
    sAffineAnim_FlickeringPunch_Normal,
    sAffineAnim_FlickeringPunch_TurnedTopLeft,
    sAffineAnim_FlickeringPunch_TurnedLeft,
    sAffineAnim_FlickeringPunch_TurnedBottomLeft,
    sAffineAnim_FlickeringPunch_UpsideDown,
    sAffineAnim_FlickeringPunch_TurnedBottomRight,
    sAffineAnim_FlickeringPunch_TurnedRight,
    sAffineAnim_FlickeringPunch_TurnedTopRight,
};

// Unused
static const struct SpriteTemplate sFlickeringPunchSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_FlickeringPunch,
    .callback = AnimFlickeringPunch,
};

const union AnimCmd gCuttingSliceAnimCmds[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(32, 5),
    ANIMCMD_FRAME(48, 5),
    ANIMCMD_END,
};

const union AnimCmd *const gCuttingSliceAnimTable[] =
{
    gCuttingSliceAnimCmds,
};

const struct SpriteTemplate gCuttingSliceSpriteTemplate =
{
    .tileTag = ANIM_TAG_CUT,
    .paletteTag = ANIM_TAG_CUT,
    .oam = &gOamData_AffineOff_ObjBlend_32x32,
    .anims = gCuttingSliceAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimCuttingSlice,
};

const struct SpriteTemplate gAirCutterSliceSpriteTemplate =
{
    .tileTag = ANIM_TAG_CUT,
    .paletteTag = ANIM_TAG_CUT,
    .oam = &gOamData_AffineOff_ObjBlend_32x32,
    .anims = gCuttingSliceAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimAirCutterSlice,
};

static const union AnimCmd sAnim_CirclingMusicNote_Eighth[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_BeamedEighth[] =
{
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_SlantedBeamedEighth[] =
{
    ANIMCMD_FRAME(8, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_Quarter[] =
{
    ANIMCMD_FRAME(12, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_QuarterRest[] =
{
    ANIMCMD_FRAME(16, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_EighthRest[] =
{
    ANIMCMD_FRAME(20, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_Eighth_Flipped[] =
{
    ANIMCMD_FRAME(0, 1, .vFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_BeamedEighth_Flipped[] =
{
    ANIMCMD_FRAME(4, 1, .vFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_SlantedBeamedEighth_Flipped[] =
{
    ANIMCMD_FRAME(8, 1, .vFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_CirclingMusicNote_Quarter_Flipped[] =
{
    ANIMCMD_FRAME(12, 1, .vFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_CirclingMusicNote[] =
{
    sAnim_CirclingMusicNote_Eighth,
    sAnim_CirclingMusicNote_BeamedEighth,
    sAnim_CirclingMusicNote_SlantedBeamedEighth,
    sAnim_CirclingMusicNote_Quarter,
    sAnim_CirclingMusicNote_QuarterRest,
    sAnim_CirclingMusicNote_EighthRest,
    sAnim_CirclingMusicNote_Eighth_Flipped,
    sAnim_CirclingMusicNote_BeamedEighth_Flipped,
    sAnim_CirclingMusicNote_SlantedBeamedEighth_Flipped,
    sAnim_CirclingMusicNote_Quarter_Flipped,
};

// Unused
static const struct SpriteTemplate sCirclingMusicNoteSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUSIC_NOTES,
    .paletteTag = ANIM_TAG_MUSIC_NOTES,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = sAnims_CirclingMusicNote,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimCirclingMusicNote,
};

const struct SpriteTemplate gProtectSpriteTemplate =
{
    .tileTag = ANIM_TAG_PROTECT,
    .paletteTag = ANIM_TAG_PROTECT,
    .oam = &gOamData_AffineOff_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimProtect,
};

const union AffineAnimCmd gMilkBottleAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gMilkBottleAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 2, 12),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 6),
    AFFINEANIMCMD_FRAME(0x0, 0x0, -2, 24),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 6),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 2, 12),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gMilkBottleAffineAnimTable[] =
{
    gMilkBottleAffineAnimCmds1,
    gMilkBottleAffineAnimCmds2,
};

const struct SpriteTemplate gMilkBottleSpriteTemplate =
{
    .tileTag = ANIM_TAG_MILK_BOTTLE,
    .paletteTag = ANIM_TAG_MILK_BOTTLE,
    .oam = &gOamData_AffineNormal_ObjBlend_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gMilkBottleAffineAnimTable,
    .callback = AnimMilkBottle,
};

const union AnimCmd gGrantingStarsAnimCmds[] =
{
    ANIMCMD_FRAME(0, 7),
    ANIMCMD_FRAME(16, 7),
    ANIMCMD_FRAME(32, 7),
    ANIMCMD_FRAME(48, 7),
    ANIMCMD_FRAME(64, 7),
    ANIMCMD_FRAME(80, 7),
    ANIMCMD_FRAME(96, 7),
    ANIMCMD_FRAME(112, 7),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gGrantingStarsAnimTable[] =
{
    gGrantingStarsAnimCmds,
};

const struct SpriteTemplate gGrantingStarsSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARKLE_2,
    .paletteTag = ANIM_TAG_SPARKLE_2,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gGrantingStarsAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimGrantingStars,
};

const struct SpriteTemplate gSparklingStarsSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARKLE_2,
    .paletteTag = ANIM_TAG_SPARKLE_2,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gGrantingStarsAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSparklingStars,
};

static const union AnimCmd sAnim_BubbleBurst[] =
{
    ANIMCMD_FRAME(0, 10),
    ANIMCMD_FRAME(4, 10),
    ANIMCMD_FRAME(8, 10),
    ANIMCMD_FRAME(12, 10),
    ANIMCMD_FRAME(16, 26),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(20, 5),
    ANIMCMD_FRAME(24, 15),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_BubbleBurst_Flipped[] =
{
    ANIMCMD_FRAME(0, 10, .hFlip = TRUE),
    ANIMCMD_FRAME(4, 10, .hFlip = TRUE),
    ANIMCMD_FRAME(8, 10, .hFlip = TRUE),
    ANIMCMD_FRAME(12, 10, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 26, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 5, .hFlip = TRUE),
    ANIMCMD_FRAME(20, 5, .hFlip = TRUE),
    ANIMCMD_FRAME(24, 15, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_BubbleBurst[] =
{
    sAnim_BubbleBurst,
    sAnim_BubbleBurst_Flipped,
};

// Unused
static const struct SpriteTemplate sBubbleBurstSpriteTemplate =
{
    .tileTag = ANIM_TAG_BUBBLE_BURST,
    .paletteTag = ANIM_TAG_BUBBLE_BURST,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = sAnims_BubbleBurst,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBubbleBurst,
};

const union AnimCmd gSleepLetterZAnimCmds[] =
{
    ANIMCMD_FRAME(0, 40),
    ANIMCMD_END,
};

const union AnimCmd *const gSleepLetterZAnimTable[] =
{
    gSleepLetterZAnimCmds,
};

const union AffineAnimCmd gSleepLetterZAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x14, 0x14, -30, 0),
    AFFINEANIMCMD_FRAME(0x8, 0x8, 1, 24),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gSleepLetterZAffineAnimCmds1_2[] =
{
    AFFINEANIMCMD_LOOP(0),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 1, 24),
    AFFINEANIMCMD_LOOP(10),
};

const union AffineAnimCmd gSleepLetterZAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x14, 0x14, 30, 0),
    AFFINEANIMCMD_FRAME(0x8, 0x8, -1, 24),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gSleepLetterZAffineAnimCmds2_2[] =
{
    AFFINEANIMCMD_LOOP(0),
    AFFINEANIMCMD_FRAME(0x0, 0x0, -1, 24),
    AFFINEANIMCMD_LOOP(10),
};

const union AffineAnimCmd *const gSleepLetterZAffineAnimTable[] =
{
    gSleepLetterZAffineAnimCmds1,
    gSleepLetterZAffineAnimCmds2,
};

const struct SpriteTemplate gSleepLetterZSpriteTemplate =
{
    .tileTag = ANIM_TAG_LETTER_Z,
    .paletteTag = ANIM_TAG_LETTER_Z,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gSleepLetterZAnimTable,
    .images = NULL,
    .affineAnims = gSleepLetterZAffineAnimTable,
    .callback = AnimSleepLetterZ,
};

const struct SpriteTemplate gLockOnTargetSpriteTemplate =
{
    .tileTag = ANIM_TAG_LOCK_ON,
    .paletteTag = ANIM_TAG_LOCK_ON,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimLockOnTarget,
};

const struct SpriteTemplate gLockOnMoveTargetSpriteTemplate =
{
    .tileTag = ANIM_TAG_LOCK_ON,
    .paletteTag = ANIM_TAG_LOCK_ON,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimLockOnMoveTarget,
};

const s8 gInclineMonCoordTable[][2] =
{
    { 64,  64},
    {  0, -64},
    {-64,  64},
    { 32, -32},
};

const struct SpriteTemplate gBowMonSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBowMon,
};

// Unused
// Same as BowMon above but without backing up
static const struct SpriteTemplate sTipMonSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimTipMon,
};

const union AnimCmd gSlashSliceAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(48, 4),
    ANIMCMD_END,
};

const union AnimCmd gSlashSliceAnimCmds2[] =
{
    ANIMCMD_FRAME(48, 4),
    ANIMCMD_END,
};

const union AnimCmd *const gSlashSliceAnimTable[] =
{
    gSlashSliceAnimCmds1,
    gSlashSliceAnimCmds2,
};

const struct SpriteTemplate gSlashSliceSpriteTemplate =
{
    .tileTag = ANIM_TAG_SLASH,
    .paletteTag = ANIM_TAG_SLASH,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gSlashSliceAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSlashSlice,
};

const struct SpriteTemplate gFalseSwipeSliceSpriteTemplate =
{
    .tileTag = ANIM_TAG_SLASH_2,
    .paletteTag = ANIM_TAG_SLASH_2,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gSlashSliceAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFalseSwipeSlice,
};

const struct SpriteTemplate gFalseSwipePositionedSliceSpriteTemplate =
{
    .tileTag = ANIM_TAG_SLASH_2,
    .paletteTag = ANIM_TAG_SLASH_2,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gSlashSliceAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFalseSwipePositionedSlice,
};

const union AnimCmd gEndureEnergyAnimCmds[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(8, 12),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(24, 4),
    ANIMCMD_END,
};

const union AnimCmd *const gEndureEnergyAnimTable[] =
{
    gEndureEnergyAnimCmds,
};

const struct SpriteTemplate gEndureEnergySpriteTemplate =
{
    .tileTag = ANIM_TAG_FOCUS_ENERGY,
    .paletteTag = ANIM_TAG_FOCUS_ENERGY,
    .oam = &gOamData_AffineOff_ObjNormal_16x32,
    .anims = gEndureEnergyAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimEndureEnergy,
};

const union AnimCmd gSharpenSphereAnimCmds[] =
{
    ANIMCMD_FRAME(0, 18),
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_FRAME(16, 18),
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_FRAME(16, 6),
    ANIMCMD_FRAME(32, 18),
    ANIMCMD_FRAME(16, 6),
    ANIMCMD_FRAME(32, 6),
    ANIMCMD_FRAME(48, 18),
    ANIMCMD_FRAME(32, 6),
    ANIMCMD_FRAME(48, 6),
    ANIMCMD_FRAME(64, 18),
    ANIMCMD_FRAME(48, 6),
    ANIMCMD_FRAME(64, 54),
    ANIMCMD_END,
};

const union AnimCmd *const gSharpenSphereAnimTable[] =
{
    gSharpenSphereAnimCmds,
};

const struct SpriteTemplate gSharpenSphereSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPHERE_TO_CUBE,
    .paletteTag = ANIM_TAG_SPHERE_TO_CUBE,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gSharpenSphereAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSharpenSphere,
};

const struct SpriteTemplate gOctazookaBallSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLACK_BALL,
    .paletteTag = ANIM_TAG_BLACK_BALL,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = TranslateAnimSpriteToTargetMonLocation,
};

const union AnimCmd gOctazookaAnimCmds[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_FRAME(32, 3),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_FRAME(64, 3),
    ANIMCMD_END,
};

const union AnimCmd *const gOctazookaAnimTable[] =
{
    gOctazookaAnimCmds,
};

const struct SpriteTemplate gOctazookaSmokeSpriteTemplate =
{
    .tileTag = ANIM_TAG_GRAY_SMOKE,
    .paletteTag = ANIM_TAG_GRAY_SMOKE,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gOctazookaAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

const union AnimCmd gConversionAnimCmds[] =
{
    ANIMCMD_FRAME(3, 5),
    ANIMCMD_FRAME(2, 5),
    ANIMCMD_FRAME(1, 5),
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_END,
};

const union AnimCmd *const gConversionAnimTable[] =
{
    gConversionAnimCmds,
};

const union AffineAnimCmd gConversionAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x200, 0x200, 0, 0),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gConversionAffineAnimTable[] =
{
    gConversionAffineAnimCmds,
};

const struct SpriteTemplate gConversionSpriteTemplate =
{
    .tileTag = ANIM_TAG_CONVERSION,
    .paletteTag = ANIM_TAG_CONVERSION,
    .oam = &gOamData_AffineDouble_ObjBlend_8x8,
    .anims = gConversionAnimTable,
    .images = NULL,
    .affineAnims = gConversionAffineAnimTable,
    .callback = AnimConversion,
};

const union AnimCmd gConversion2AnimCmds[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(1, 5),
    ANIMCMD_FRAME(2, 5),
    ANIMCMD_FRAME(3, 5),
    ANIMCMD_END,
};

const union AnimCmd *const gConversion2AnimTable[] =
{
    gConversion2AnimCmds,
};

const struct SpriteTemplate gConversion2SpriteTemplate =
{
    .tileTag = ANIM_TAG_CONVERSION,
    .paletteTag = ANIM_TAG_CONVERSION,
    .oam = &gOamData_AffineDouble_ObjBlend_8x8,
    .anims = gConversion2AnimTable,
    .images = NULL,
    .affineAnims = gConversionAffineAnimTable,
    .callback = AnimConversion2,
};

const struct SpriteTemplate gMoonSpriteTemplate =
{
    .tileTag = ANIM_TAG_MOON,
    .paletteTag = ANIM_TAG_MOON,
    .oam = &gOamData_AffineOff_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMoon,
};

const union AnimCmd gMoonlightSparkleAnimCmds[] =
{
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(4, 8),
    ANIMCMD_FRAME(8, 8),
    ANIMCMD_FRAME(12, 8),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gMoonlightSparkleAnimTable[] =
{
    gMoonlightSparkleAnimCmds,
};

const struct SpriteTemplate gMoonlightSparkleSpriteTemplate =
{
    .tileTag = ANIM_TAG_GREEN_SPARKLE,
    .paletteTag = ANIM_TAG_GREEN_SPARKLE,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gMoonlightSparkleAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMoonlightSparkle,
};

const union AnimCmd gHealingBlueStarAnimCmds[] =
{
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_FRAME(32, 2),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_FRAME(64, 5),
    ANIMCMD_FRAME(80, 3),
    ANIMCMD_FRAME(96, 2),
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_END,
};

const union AnimCmd *const gHealingBlueStarAnimTable[] =
{
    gHealingBlueStarAnimCmds,
};

const struct SpriteTemplate gHealingBlueStarSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLUE_STAR,
    .paletteTag = ANIM_TAG_BLUE_STAR,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gHealingBlueStarAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

const struct SpriteTemplate gHornHitSpriteTemplate =
{
    .tileTag = ANIM_TAG_HORN_HIT,
    .paletteTag = ANIM_TAG_HORN_HIT,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimHornHit,
};

const union AnimCmd gSuperFangAnimCmds[] =
{
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_FRAME(32, 2),
    ANIMCMD_FRAME(48, 2),
    ANIMCMD_END,
};

const union AnimCmd *const gSuperFangAnimTable[] =
{
    gSuperFangAnimCmds,
};

const struct SpriteTemplate gSuperFangSpriteTemplate =
{
    .tileTag = ANIM_TAG_FANG_ATTACK,
    .paletteTag = ANIM_TAG_FANG_ATTACK,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gSuperFangAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSuperFang,
};

const union AnimCmd gWavyMusicNotesAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 10),
    ANIMCMD_END,
};

const union AnimCmd gWavyMusicNotesAnimCmds2[] =
{
    ANIMCMD_FRAME(4, 10),
    ANIMCMD_END,
};

const union AnimCmd gWavyMusicNotesAnimCmds3[] =
{
    ANIMCMD_FRAME(8, 41),
    ANIMCMD_END,
};

const union AnimCmd gWavyMusicNotesAnimCmds4[] =
{
    ANIMCMD_FRAME(12, 10),
    ANIMCMD_END,
};

const union AnimCmd gWavyMusicNotesAnimCmds5[] =
{
    ANIMCMD_FRAME(16, 10),
    ANIMCMD_END,
};

const union AnimCmd gWavyMusicNotesAnimCmds6[] =
{
    ANIMCMD_FRAME(20, 10),
    ANIMCMD_END,
};

const union AnimCmd gWavyMusicNotesAnimCmds7[] =
{
    ANIMCMD_FRAME(0, 10, .vFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd gWavyMusicNotesAnimCmds8[] =
{
    ANIMCMD_FRAME(4, 10, .vFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd *const gMusicNotesAnimTable[] =
{
    gWavyMusicNotesAnimCmds1,
    gWavyMusicNotesAnimCmds2,
    gWavyMusicNotesAnimCmds3,
    gWavyMusicNotesAnimCmds4,
    gWavyMusicNotesAnimCmds5,
    gWavyMusicNotesAnimCmds6,
    gWavyMusicNotesAnimCmds7,
    gWavyMusicNotesAnimCmds8,
};

const union AffineAnimCmd gWavyMusicNotesAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0xC, 0xC, 0, 16),
    AFFINEANIMCMD_FRAME(0xFFF4, 0xFFF4, 0, 16),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gMusicNotesAffineAnimTable[] =
{
    gWavyMusicNotesAffineAnimCmds,
};

const struct SpriteTemplate gWavyMusicNotesSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUSIC_NOTES,
    .paletteTag = ANIM_TAG_MUSIC_NOTES,
    .oam = &gOamData_AffineDouble_ObjNormal_16x16,
    .anims = gMusicNotesAnimTable,
    .images = NULL,
    .affineAnims = gMusicNotesAffineAnimTable,
    .callback = AnimWavyMusicNotes,
};

const u16 gParticlesColorBlendTable[][6] =
{
    {ANIM_TAG_MUSIC_NOTES,     RGB_WHITE, RGB(31, 26, 28), RGB(31, 22, 26), RGB(31, 17, 24), RGB(31, 13, 22)},
    {ANIM_TAG_BENT_SPOON,      RGB_WHITE, RGB(25, 31, 26), RGB(20, 31, 21), RGB(15, 31, 16), RGB(10, 31, 12)},
    {ANIM_TAG_SPHERE_TO_CUBE,  RGB_WHITE, RGB(31, 31, 24), RGB(31, 31, 17), RGB(31, 31, 10), RGB(31, 31, 3)},
    {ANIM_TAG_LARGE_FRESH_EGG, RGB_WHITE, RGB(26, 28, 31), RGB(21, 26, 31), RGB(16, 24, 31), RGB(12, 22, 31)},
};

const struct SpriteTemplate gFastFlyingMusicNotesSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUSIC_NOTES,
    .paletteTag = ANIM_TAG_MUSIC_NOTES,
    .oam = &gOamData_AffineDouble_ObjNormal_16x16,
    .anims = gMusicNotesAnimTable,
    .images = NULL,
    .affineAnims = gMusicNotesAffineAnimTable,
    .callback = AnimFlyingMusicNotes,
};

const struct SpriteTemplate gBellyDrumHandSpriteTemplate =
{
    .tileTag = ANIM_TAG_PURPLE_HAND_OUTLINE,
    .paletteTag = ANIM_TAG_PURPLE_HAND_OUTLINE,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBellyDrumHand,
};

const union AffineAnimCmd gSlowFlyingMusicNotesAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0xA0, 0xA0, 0, 0),
    AFFINEANIMCMD_FRAME(0x4, 0x4, 0, 1),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd *const gSlowFlyingMusicNotesAffineAnimTable[] =
{
    gSlowFlyingMusicNotesAffineAnimCmds,
};

const struct SpriteTemplate gSlowFlyingMusicNotesSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUSIC_NOTES,
    .paletteTag = ANIM_TAG_MUSIC_NOTES,
    .oam = &gOamData_AffineDouble_ObjNormal_16x16,
    .anims = gMusicNotesAnimTable,
    .images = NULL,
    .affineAnims = gSlowFlyingMusicNotesAffineAnimTable,
    .callback = AnimSlowFlyingMusicNotes,
};

const union AnimCmd gMetronomeThroughtBubbleAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 2, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 2, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 2, .hFlip = TRUE),
    ANIMCMD_FRAME(48, 2, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd gMetronomeThroughtBubbleAnimCmds3[] =
{
    ANIMCMD_FRAME(48, 2, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 2, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 2, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 2, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd gMetronomeThroughtBubbleAnimCmds2[] =
{
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_FRAME(32, 2),
    ANIMCMD_FRAME(48, 2),
    ANIMCMD_END,
};

const union AnimCmd gMetronomeThroughtBubbleAnimCmds4[] =
{
    ANIMCMD_FRAME(48, 2),
    ANIMCMD_FRAME(32, 2),
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_END,
};

const union AnimCmd *const gMetronomeThroughtBubbleAnimTable[] =
{
    gMetronomeThroughtBubbleAnimCmds1,
    gMetronomeThroughtBubbleAnimCmds2,
    gMetronomeThroughtBubbleAnimCmds3,
    gMetronomeThroughtBubbleAnimCmds4,
};

const struct SpriteTemplate gThoughtBubbleSpriteTemplate =
{
    .tileTag = ANIM_TAG_THOUGHT_BUBBLE,
    .paletteTag = ANIM_TAG_THOUGHT_BUBBLE,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gMetronomeThroughtBubbleAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimThoughtBubble,
};

const union AffineAnimCmd gMetronomeFingerAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x10, 0, 0),
    AFFINEANIMCMD_FRAME(0x1E, 0x1E, 0, 8),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gMetronomeFingerAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 4, 11),
    AFFINEANIMCMD_FRAME(0x0, 0x0, -4, 11),
    AFFINEANIMCMD_LOOP(2),
    AFFINEANIMCMD_FRAME(0xFFE2, 0xFFE2, 0, 8),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gMetronomeFingerAffineAnimCmds2_2[] =
{
    AFFINEANIMCMD_FRAME(16, 16, 0, 0),
    AFFINEANIMCMD_FRAME(30, 30, 0, 8),
    AFFINEANIMCMD_FRAME(0, 0, 0, 16),
    AFFINEANIMCMD_LOOP(0),
    AFFINEANIMCMD_FRAME(0, 0, 4, 11),
    AFFINEANIMCMD_FRAME(0, 0, -4, 11),
    AFFINEANIMCMD_LOOP(2),
    AFFINEANIMCMD_FRAME(-30, -30, 0, 8),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gMetronomeFingerAffineAnimTable[] =
{
    gMetronomeFingerAffineAnimCmds1,
    gMetronomeFingerAffineAnimCmds2,
};

const struct SpriteTemplate gMetronomeFingerSpriteTemplate =
{
    .tileTag = ANIM_TAG_FINGER,
    .paletteTag = ANIM_TAG_FINGER,
    .oam = &gOamData_AffineDouble_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gMetronomeFingerAffineAnimTable,
    .callback = AnimMetronomeFinger,
};

const struct SpriteTemplate gFollowMeFingerSpriteTemplate =
{
    .tileTag = ANIM_TAG_FINGER,
    .paletteTag = ANIM_TAG_FINGER,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gMetronomeFingerAffineAnimTable,
    .callback = AnimFollowMeFinger,
};

const union AnimCmd gTauntFingerAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

const union AnimCmd gTauntFingerAnimCmds2[] =
{
    ANIMCMD_FRAME(0, 1, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd gTauntFingerAnimCmds3[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_END,
};

const union AnimCmd gTauntFingerAnimCmds4[] =
{
    ANIMCMD_FRAME(0, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 4, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd *const gTauntFingerAnimTable[] =
{
    gTauntFingerAnimCmds1,
    gTauntFingerAnimCmds2,
    gTauntFingerAnimCmds3,
    gTauntFingerAnimCmds4,
};

const struct SpriteTemplate gTauntFingerSpriteTemplate =
{
    .tileTag = ANIM_TAG_FINGER_2,
    .paletteTag = ANIM_TAG_FINGER_2,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gTauntFingerAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimTauntFinger,
};

// Unused
static const struct SpriteTemplate sCirclingFingerSpriteTemplate =
{
    .tileTag = ANIM_TAG_FINGER,
    .paletteTag = ANIM_TAG_FINGER,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimCirclingFinger,
};

static const union AnimCmd sAnim_BouncingMusicNote[] =
{
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END,
};

// Unused (association assumed)
static const union AnimCmd *const sAnims_BouncingMusicNote[] =
{
    sAnim_BouncingMusicNote,
};

// Unused
static const struct SpriteTemplate sBouncingMusicNoteSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUSIC_NOTES,
    .paletteTag = ANIM_TAG_MUSIC_NOTES,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBouncingMusicNote,
};

// Unused
static const struct SpriteTemplate sVibrateBattlerBackSpriteTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimVibrateBattlerBack,
};

// Unused
static const struct SpriteTemplate sMovingClampSpriteTemplate =
{
    .tileTag = ANIM_TAG_CLAMP,
    .paletteTag = ANIM_TAG_CLAMP,
    .oam = &gOamData_AffineNormal_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gAffineAnims_Bite,
    .callback = AnimMovingClamp,
};

static const union AnimCmd sAnim_SmallExplosion[] =
{
    ANIMCMD_FRAME(0, 9),
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_FRAME(32, 3),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_SmallExplosion[] =
{
    sAnim_SmallExplosion,
};

static const union AffineAnimCmd sAffineAnim_SmallExplosion[] =
{
    AFFINEANIMCMD_FRAME(0x50, 0x50, 0, 0),
    AFFINEANIMCMD_FRAME(0x9, 0x9, 0, 18),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_SmallExplosion[] =
{
    sAffineAnim_SmallExplosion,
};

// Unused
static const struct SpriteTemplate sSmallExplosionSpriteTemplate =
{
    .tileTag = ANIM_TAG_EXPLOSION_6,
    .paletteTag = ANIM_TAG_EXPLOSION_6,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = sAnims_SmallExplosion,
    .images = NULL,
    .affineAnims = sAffineAnims_SmallExplosion,
    .callback = AnimSpriteOnMonPos,
};

const union AnimCmd gKinesisZapEnergyAnimCmds[] =
{
    ANIMCMD_FRAME(0, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(8, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(24, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(40, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(48, 3, .hFlip = TRUE),
    ANIMCMD_LOOP(1),
    ANIMCMD_END,
};

const union AnimCmd *const gKinesisZapEnergyAnimTable[] =
{
    gKinesisZapEnergyAnimCmds,
};

const struct SpriteTemplate gKinesisZapEnergySpriteTemplate =
{
    .tileTag = ANIM_TAG_ALERT,
    .paletteTag = ANIM_TAG_ALERT,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = gKinesisZapEnergyAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimKinesisZapEnergy,
};

const union AffineAnimCmd gSwordsDanceBladeAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x14, 0x0, 0, 12),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 32),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gSwordsDanceBladeAffineAnimTable[] =
{
    gSwordsDanceBladeAffineAnimCmds,
};

const struct SpriteTemplate gSwordsDanceBladeSpriteTemplate =
{
    .tileTag = ANIM_TAG_SWORD,
    .paletteTag = ANIM_TAG_SWORD,
    .oam = &gOamData_AffineNormal_ObjBlend_32x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSwordsDanceBladeAffineAnimTable,
    .callback = AnimSwordsDanceBlade,
};

const struct SpriteTemplate gSonicBoomSpriteTemplate =
{
    .tileTag = ANIM_TAG_AIR_WAVE,
    .paletteTag = ANIM_TAG_AIR_WAVE,
    .oam = &gOamData_AffineDouble_ObjBlend_32x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSonicBoomProjectile,
};

const struct SpriteTemplate gAirWaveProjectileSpriteTemplate =
{
    .tileTag = ANIM_TAG_AIR_WAVE,
    .paletteTag = ANIM_TAG_AIR_WAVE,
    .oam = &gOamData_AffineOff_ObjBlend_32x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimAirWaveProjectile,
};

const union AffineAnimCmd gGrowingRingAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x20, 0x20, 0, 0),
    AFFINEANIMCMD_FRAME(0x7, 0x7, 0, -56),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gWaterPulseRingAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x5, 0x5, 0, 10),
    AFFINEANIMCMD_FRAME(0xFFF6, 0xFFF6, 0, 10),
    AFFINEANIMCMD_FRAME(0xA, 0xA, 0, 10),
    AFFINEANIMCMD_FRAME(0xFFF6, 0xFFF6, 0, 10),
    AFFINEANIMCMD_FRAME(0xA, 0xA, 0, 10),
    AFFINEANIMCMD_FRAME(0xFFF6, 0xFFF6, 0, 10),
    AFFINEANIMCMD_FRAME(0xA, 0xA, 0, 10),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gGrowingRingAffineAnimTable[] =
{
    gGrowingRingAffineAnimCmds,
};

const union AffineAnimCmd *const gWaterPulseRingAffineAnimTable[] =
{
    gWaterPulseRingAffineAnimCmds,
};

const struct SpriteTemplate gSupersonicRingSpriteTemplate =
{
    .tileTag = ANIM_TAG_GOLD_RING,
    .paletteTag = ANIM_TAG_GOLD_RING,
    .oam = &gOamData_AffineDouble_ObjNormal_16x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gGrowingRingAffineAnimTable,
    .callback = TranslateAnimSpriteToTargetMonLocation,
};

const struct SpriteTemplate gScreechRingSpriteTemplate =
{
    .tileTag = ANIM_TAG_PURPLE_RING,
    .paletteTag = ANIM_TAG_PURPLE_RING,
    .oam = &gOamData_AffineDouble_ObjNormal_16x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gGrowingRingAffineAnimTable,
    .callback = TranslateAnimSpriteToTargetMonLocation,
};

const struct SpriteTemplate gMetalSoundSpriteTemplate =
{
    .tileTag = ANIM_TAG_METAL_SOUND_WAVES,
    .paletteTag = ANIM_TAG_METAL_SOUND_WAVES,
    .oam = &gOamData_AffineDouble_ObjNormal_32x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gGrowingRingAffineAnimTable,
    .callback = TranslateAnimSpriteToTargetMonLocation,
};

const struct SpriteTemplate gWaterPulseRingSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLUE_RING_2,
    .paletteTag = ANIM_TAG_BLUE_RING_2,
    .oam = &gOamData_AffineDouble_ObjNormal_16x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gWaterPulseRingAffineAnimTable,
    .callback = AnimWaterPulseRing,
};

const struct SpriteTemplate gEggThrowSpriteTemplate =
{
    .tileTag = ANIM_TAG_LARGE_FRESH_EGG,
    .paletteTag = ANIM_TAG_LARGE_FRESH_EGG,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimThrowProjectile,
};

// Unused
static const struct SpriteTemplate sVoidLinesSpriteTemplate =
{
    .tileTag = ANIM_TAG_VOID_LINES,
    .paletteTag = ANIM_TAG_VOID_LINES,
    .oam = &gOamData_AffineOff_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimVoidLines,
};

const union AnimCmd gCoinAnimCmds[] =
{
    ANIMCMD_FRAME(8, 1),
    ANIMCMD_END,
};

const union AnimCmd *const gCoinAnimTable[] =
{
    gCoinAnimCmds,
};

const union AffineAnimCmd gFallingCoinAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 10, 1),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gFallingCoinAffineAnimTable[] =
{
    gFallingCoinAffineAnimCmds,
};

const struct SpriteTemplate gCoinThrowSpriteTemplate =
{
    .tileTag = ANIM_TAG_COIN,
    .paletteTag = ANIM_TAG_COIN,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gCoinAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimCoinThrow,
};

const struct SpriteTemplate gFallingCoinSpriteTemplate =
{
    .tileTag = ANIM_TAG_COIN,
    .paletteTag = ANIM_TAG_COIN,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gCoinAnimTable,
    .images = NULL,
    .affineAnims = gFallingCoinAffineAnimTable,
    .callback = AnimFallingCoin,
};

const union AffineAnimCmd gBulletSeedAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 20, 1),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gBulletSeedAffineAnimTable[] =
{
    gBulletSeedAffineAnimCmds,
};

const struct SpriteTemplate gBulletSeedSpriteTemplate =
{
    .tileTag = ANIM_TAG_SEED,
    .paletteTag = ANIM_TAG_SEED,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gBulletSeedAffineAnimTable,
    .callback = AnimBulletSeed,
};

const union AffineAnimCmd gRazorWindTornadoAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x4, 0x0, 0, 40),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gRazorWindTornadoAffineAnimTable[] =
{
    gRazorWindTornadoAffineAnimCmds,
};

const struct SpriteTemplate gRazorWindTornadoSpriteTemplate =
{
    .tileTag = ANIM_TAG_GUST,
    .paletteTag = ANIM_TAG_GUST,
    .oam = &gOamData_AffineNormal_ObjNormal_32x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gRazorWindTornadoAffineAnimTable,
    .callback = AnimRazorWindTornado,
};

const union AnimCmd gViceGripAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_FRAME(32, 20),
    ANIMCMD_END,
};

const union AnimCmd gViceGripAnimCmds2[] =
{
    ANIMCMD_FRAME(0, 3, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 3, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 20, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd *const gViceGripAnimTable[] =
{
    gViceGripAnimCmds1,
    gViceGripAnimCmds2,
};

const struct SpriteTemplate gViceGripSpriteTemplate =
{
    .tileTag = ANIM_TAG_CUT,
    .paletteTag = ANIM_TAG_CUT,
    .oam = &gOamData_AffineOff_ObjBlend_32x32,
    .anims = gViceGripAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimViceGripPincer,
};

const union AnimCmd gGuillotineAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_FRAME(32, 1),
    ANIMCMD_END,
};

const union AnimCmd gGuillotineAnimCmds2[] =
{
    ANIMCMD_FRAME(0, 2, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 2, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 1, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd *const gGuillotineAnimTable[] =
{
    gGuillotineAnimCmds1,
    gGuillotineAnimCmds2,
};

const struct SpriteTemplate gGuillotineSpriteTemplate =
{
    .tileTag = ANIM_TAG_CUT,
    .paletteTag = ANIM_TAG_CUT,
    .oam = &gOamData_AffineOff_ObjBlend_32x32,
    .anims = gGuillotineAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimGuillotinePincer,
};

const union AffineAnimCmd gSplashEffectAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(-6, 4, 0, 8),
    AFFINEANIMCMD_FRAME(10, -10, 0, 8),
    AFFINEANIMCMD_FRAME(-4, 6, 0, 8),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gGrowAndShrinkAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(-4, -5, 0, 12),
    AFFINEANIMCMD_FRAME(0, 0, 0, 24),
    AFFINEANIMCMD_FRAME(4, 5, 0, 12),
    AFFINEANIMCMD_END,
};

const union AnimCmd gBreathPuffAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(4, 40, .hFlip = TRUE),
    ANIMCMD_FRAME(8, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(12, 4, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd gBreathPuffAnimCmds2[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(4, 40),
    ANIMCMD_FRAME(8, 4),
    ANIMCMD_FRAME(12, 4),
    ANIMCMD_END,
};

const union AnimCmd *const gBreathPuffAnimTable[] =
{
    gBreathPuffAnimCmds1,
    gBreathPuffAnimCmds2,
};

const struct SpriteTemplate gBreathPuffSpriteTemplate =
{
    .tileTag = ANIM_TAG_BREATH,
    .paletteTag = ANIM_TAG_BREATH,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gBreathPuffAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBreathPuff,
};

const union AffineAnimCmd gAngerMarkAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0xB, 0xB, 0, 8),
    AFFINEANIMCMD_FRAME(0xFFF5, 0xFFF5, 0, 8),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gAngerMarkAffineAnimTable[] =
{
    gAngerMarkAffineAnimCmds,
};

const struct SpriteTemplate gAngerMarkSpriteTemplate =
{
    .tileTag = ANIM_TAG_ANGER,
    .paletteTag = ANIM_TAG_ANGER,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gAngerMarkAffineAnimTable,
    .callback = AnimAngerMark,
};

const union AffineAnimCmd gThrashMoveMonAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(-10, 9, 0, 7),
    AFFINEANIMCMD_FRAME(20, -20, 0, 7),
    AFFINEANIMCMD_FRAME(-20, 20, 0, 7),
    AFFINEANIMCMD_FRAME(10, -9, 0, 7),
    AFFINEANIMCMD_LOOP(2),
    AFFINEANIMCMD_END,
};

const struct SpriteTemplate gPencilSpriteTemplate =
{
    .tileTag = ANIM_TAG_PENCIL,
    .paletteTag = ANIM_TAG_PENCIL,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimPencil,
};

const struct SpriteTemplate gSnoreZSpriteTemplate =
{
    .tileTag = ANIM_TAG_SNORE_Z,
    .paletteTag = ANIM_TAG_SNORE_Z,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimTravelDiagonally,
};

const union AnimCmd gExplosionAnimCmds[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(32, 5),
    ANIMCMD_FRAME(48, 5),
    ANIMCMD_END,
};

const union AnimCmd *const gExplosionAnimTable[] =
{
    gExplosionAnimCmds,
};

const struct SpriteTemplate gExplosionSpriteTemplate =
{
    .tileTag = ANIM_TAG_EXPLOSION,
    .paletteTag = ANIM_TAG_EXPLOSION,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gExplosionAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

const union AffineAnimCmd gSoftBoiledEggAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, -8, 2),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 8, 4),
    AFFINEANIMCMD_FRAME(0x0, 0x0, -8, 2),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd gSoftBoiledEggAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gSoftBoiledEggAffineAnimCmds3[] =
{
    AFFINEANIMCMD_FRAME(0xFFF8, 0x4, 0, 8),
    AFFINEANIMCMD_LOOP(0),
    AFFINEANIMCMD_FRAME(0x10, 0xFFF8, 0, 8),
    AFFINEANIMCMD_FRAME(0xFFF0, 0x8, 0, 8),
    AFFINEANIMCMD_LOOP(1),
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 15),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gSoftBoiledEggAffineAnimTable[] =
{
    gSoftBoiledEggAffineAnimCmds1,
    gSoftBoiledEggAffineAnimCmds2,
    gSoftBoiledEggAffineAnimCmds3,
};

const struct SpriteTemplate gSoftBoiledEggSpriteTemplate =
{
    .tileTag = ANIM_TAG_BREAKING_EGG,
    .paletteTag = ANIM_TAG_BREAKING_EGG,
    .oam = &gOamData_AffineDouble_ObjBlend_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSoftBoiledEggAffineAnimTable,
    .callback = AnimSoftBoiledEgg,
};

const union AffineAnimCmd gThinRingExpandingAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x10, 0, 0),
    AFFINEANIMCMD_FRAME(0x10, 0x10, 0, 30),
    AFFINEANIMCMD_END_ALT(1),
};

const union AffineAnimCmd gThinRingExpandingAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x10, 0, 0),
    AFFINEANIMCMD_FRAME(0x20, 0x20, 0, 15),
    AFFINEANIMCMD_END_ALT(1),
};

const union AffineAnimCmd gHyperVoiceRingAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x10, 0x10, 0, 0),
    AFFINEANIMCMD_FRAME(0xB, 0xB, 0, 45),
    AFFINEANIMCMD_END_ALT(1),
};

const union AffineAnimCmd *const gThinRingExpandingAffineAnimTable[] =
{
    gThinRingExpandingAffineAnimCmds1,
    gThinRingExpandingAffineAnimCmds2,
};

const union AffineAnimCmd *const gHyperVoiceRingAffineAnimTable[] =
{
    gHyperVoiceRingAffineAnimCmds,
};

const struct SpriteTemplate gThinRingExpandingSpriteTemplate =
{
    .tileTag = ANIM_TAG_THIN_RING,
    .paletteTag = ANIM_TAG_THIN_RING,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gThinRingExpandingAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

const union AffineAnimCmd gThinRingShrinkingAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x200, 0x200, 0, 0),
    AFFINEANIMCMD_FRAME(0xFFF0, 0xFFF0, 0, 30),
    AFFINEANIMCMD_END_ALT(1),
};

const union AffineAnimCmd *const gThinRingShrinkingAffineAnimTable[] =
{
    gThinRingShrinkingAffineAnimCmds,
};

const struct SpriteTemplate gThinRingShrinkingSpriteTemplate =
{
    .tileTag = ANIM_TAG_THIN_RING,
    .paletteTag = ANIM_TAG_THIN_RING,
    .oam = &gOamData_AffineDouble_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gThinRingShrinkingAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

const struct SpriteTemplate gBlendThinRingExpandingSpriteTemplate =
{
    .tileTag = ANIM_TAG_THIN_RING,
    .paletteTag = ANIM_TAG_THIN_RING,
    .oam = &gOamData_AffineDouble_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gThinRingExpandingAffineAnimTable,
    .callback = AnimBlendThinRing,
};

const struct SpriteTemplate gHyperVoiceRingSpriteTemplate =
{
    .tileTag = ANIM_TAG_THIN_RING,
    .paletteTag = ANIM_TAG_THIN_RING,
    .oam = &gOamData_AffineDouble_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gHyperVoiceRingAffineAnimTable,
    .callback = AnimHyperVoiceRing,
};

const struct SpriteTemplate gUproarRingSpriteTemplate =
{
    .tileTag = ANIM_TAG_THIN_RING,
    .paletteTag = ANIM_TAG_THIN_RING,
    .oam = &gOamData_AffineDouble_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gThinRingExpandingAffineAnimTable,
    .callback = AnimUproarRing,
};

const union AffineAnimCmd gStretchAttackerAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(96, -13, 0, 8),
    AFFINEANIMCMD_END,
};

const union AnimCmd gSpeedDustAnimCmds[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(4, 3),
    ANIMCMD_FRAME(8, 3),
    ANIMCMD_FRAME(4, 3),
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_END,
};

const union AnimCmd *const gSpeedDustAnimTable[] =
{
    gSpeedDustAnimCmds,
};

const struct SpriteTemplate gSpeedDustSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPEED_DUST,
    .paletteTag = ANIM_TAG_SPEED_DUST,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gSpeedDustAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpeedDust,
};

const s8 gSpeedDustPosTable[][2] =
{
    {30, 28},
    {-20, 24},
    {16, 26},
    {-10, 28},
};

const union AnimCmd gBellAnimCmds[] =
{
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_FRAME(16, 6),
    ANIMCMD_FRAME(32, 15),
    ANIMCMD_FRAME(16, 6),
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_FRAME(16, 6, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 15, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 6, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_FRAME(16, 6),
    ANIMCMD_FRAME(32, 15),
    ANIMCMD_FRAME(16, 6),
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_END,
};

const union AnimCmd *const gBellAnimTable[] =
{
    gBellAnimCmds,
};

const struct SpriteTemplate gBellSpriteTemplate =
{
    .tileTag = ANIM_TAG_BELL,
    .paletteTag = ANIM_TAG_BELL,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gBellAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

#define NUM_MUSIC_NOTE_PAL_TAGS  3

static const u16 sMusicNotePaletteTagsTable[NUM_MUSIC_NOTE_PAL_TAGS] =
{
    ANIM_TAG_MUSIC_NOTES_2,
    ANIM_SPRITES_START - 1,
    ANIM_SPRITES_START - 2,
};

const struct SpriteTemplate gHealBellMusicNoteSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUSIC_NOTES_2,
    .paletteTag = ANIM_TAG_MUSIC_NOTES_2,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimHealBellMusicNote,
};

const struct SpriteTemplate gMagentaHeartSpriteTemplate =
{
    .tileTag = ANIM_TAG_MAGENTA_HEART,
    .paletteTag = ANIM_TAG_MAGENTA_HEART,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMagentaHeart,
};

static const union AffineAnimCmd sAffineAnims_StretchBattlerUp[] =
{
    AFFINEANIMCMD_FRAME(0x000A, 0xFFF3, 0x00, 0x0A),
    AFFINEANIMCMD_FRAME(0xFFF6, 0x000D, 0x00, 0x0A),
    AFFINEANIMCMD_END,
};

const struct SpriteTemplate gRedHeartProjectileSpriteTemplate =
{
    .tileTag = ANIM_TAG_RED_HEART,
    .paletteTag = ANIM_TAG_RED_HEART,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRedHeartProjectile,
};

const struct SpriteTemplate gRedHeartBurstSpriteTemplate =
{
    .tileTag = ANIM_TAG_RED_HEART,
    .paletteTag = ANIM_TAG_RED_HEART,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimParticleBurst,
};

const struct SpriteTemplate gRedHeartRisingSpriteTemplate =
{
    .tileTag = ANIM_TAG_RED_HEART,
    .paletteTag = ANIM_TAG_RED_HEART,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRedHeartRising,
};

const union AffineAnimCmd gHiddenPowerOrbAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x80, 0x80, 0, 0),
    AFFINEANIMCMD_FRAME(0x8, 0x8, 0, 1),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd *const gHiddenPowerOrbAffineAnimTable[] =
{
    gHiddenPowerOrbAffineAnimCmds,
};

const struct SpriteTemplate gHiddenPowerOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_RED_ORB,
    .paletteTag = ANIM_TAG_RED_ORB,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gHiddenPowerOrbAffineAnimTable,
    .callback = AnimOrbitFast,
};

const struct SpriteTemplate gHiddenPowerOrbScatterSpriteTemplate =
{
    .tileTag = ANIM_TAG_RED_ORB,
    .paletteTag = ANIM_TAG_RED_ORB,
    .oam = &gOamData_AffineDouble_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gHiddenPowerOrbAffineAnimTable,
    .callback = AnimOrbitScatter,
};

const union AffineAnimCmd gSpitUpOrbAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x80, 0x80, 0, 0),
    AFFINEANIMCMD_FRAME(0x8, 0x8, 0, 1),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd *const gSpitUpOrbAffineAnimTable[] =
{
    gSpitUpOrbAffineAnimCmds,
};

const struct SpriteTemplate gSpitUpOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_RED_ORB_2,
    .paletteTag = ANIM_TAG_RED_ORB_2,
    .oam = &gOamData_AffineDouble_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSpitUpOrbAffineAnimTable,
    .callback = AnimSpitUpOrb,
};

const union AnimCmd gEyeSparkleAnimCmds[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(4, 4),
    ANIMCMD_FRAME(8, 4),
    ANIMCMD_FRAME(4, 4),
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_END,
};

const union AnimCmd *const gEyeSparkleAnimTable[] =
{
    gEyeSparkleAnimCmds,
};

const struct SpriteTemplate gEyeSparkleSpriteTemplate =
{
    .tileTag = ANIM_TAG_EYE_SPARKLE,
    .paletteTag = ANIM_TAG_EYE_SPARKLE,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gEyeSparkleAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimEyeSparkle,
};

const union AnimCmd gAngelSpriteAnimCmds[] =
{
    ANIMCMD_FRAME(0, 24),
    ANIMCMD_END,
};

const union AnimCmd *const gAngelSpriteAnimTable[] =
{
    gAngelSpriteAnimCmds,
};

const struct SpriteTemplate gAngelSpriteTemplate =
{
    .tileTag = ANIM_TAG_ANGEL,
    .paletteTag = ANIM_TAG_ANGEL,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gAngelSpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimAngel,
};

const struct SpriteTemplate gPinkHeartSpriteTemplate =
{
    .tileTag = ANIM_TAG_PINK_HEART,
    .paletteTag = ANIM_TAG_PINK_HEART,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimPinkHeart,
};

const union AnimCmd gDevilAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_JUMP(0),
};

const union AnimCmd gDevilAnimCmds2[] =
{
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gDevilAnimTable[] =
{
    gDevilAnimCmds1,
    gDevilAnimCmds2,
};

const struct SpriteTemplate gDevilSpriteTemplate =
{
    .tileTag = ANIM_TAG_DEVIL,
    .paletteTag = ANIM_TAG_DEVIL,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDevilAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDevil,
};

static const union AnimCmd sAnim_FurySwipes[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(48, 4),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_FurySwipes_Flipped[] =
{
    ANIMCMD_FRAME(0, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(48, 4, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_FurySwipes[] =
{
    sAnim_FurySwipes,
    sAnim_FurySwipes_Flipped,
};

const struct SpriteTemplate gFurySwipesSpriteTemplate =
{
    .tileTag = ANIM_TAG_SWIPE,
    .paletteTag = ANIM_TAG_SWIPE,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_FurySwipes,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFurySwipes,
};

const union AnimCmd gMovementWavesAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(16, 8),
    ANIMCMD_FRAME(32, 8),
    ANIMCMD_FRAME(16, 8),
    ANIMCMD_END,
};

const union AnimCmd gMovementWavesAnimCmds2[] =
{
    ANIMCMD_FRAME(16, 8, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 8, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 8, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 8, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd *const gMovementWavesAnimTable[] =
{
    gMovementWavesAnimCmds1,
    gMovementWavesAnimCmds2,
};

const struct SpriteTemplate gMovementWavesSpriteTemplate =
{
    .tileTag = ANIM_TAG_MOVEMENT_WAVES,
    .paletteTag = ANIM_TAG_MOVEMENT_WAVES,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gMovementWavesAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMovementWaves,
};

static const union AffineAnimCmd sAffineAnims_UproarDistortion[] =
{
    AFFINEANIMCMD_FRAME(-12, 8, 0, 4),
    AFFINEANIMCMD_FRAME(20, -20, 0, 4),
    AFFINEANIMCMD_FRAME(-8, 12, 0, 4),
    AFFINEANIMCMD_END,
};

const struct SpriteTemplate gJaggedMusicNoteSpriteTemplate =
{
    .tileTag = ANIM_TAG_JAGGED_MUSIC_NOTE,
    .paletteTag = ANIM_TAG_JAGGED_MUSIC_NOTE,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimJaggedMusicNote,
};

const union AffineAnimCmd gPerishSongMusicNoteAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 5),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gPerishSongMusicNoteAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, -8, 16),
    AFFINEANIMCMD_END_ALT(1),
};

const union AffineAnimCmd gPerishSongMusicNoteAffineAnimCmds3[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x0, 8, 16),
    AFFINEANIMCMD_END_ALT(1),
};

const union AffineAnimCmd *const gPerishSongMusicNoteAffineAnimTable[] =
{
    gPerishSongMusicNoteAffineAnimCmds1,
    gPerishSongMusicNoteAffineAnimCmds2,
    gPerishSongMusicNoteAffineAnimCmds3,
};

extern const union AnimCmd *const gMusicNotesAnimTable[];
const struct SpriteTemplate gPerishSongMusicNoteSpriteTemplate =
{
    .tileTag = ANIM_TAG_MUSIC_NOTES_2,
    .paletteTag = ANIM_TAG_MUSIC_NOTES_2,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gMusicNotesAnimTable,
    .images = NULL,
    .affineAnims = gPerishSongMusicNoteAffineAnimTable,
    .callback = AnimPerishSongMusicNote,
};

const struct SpriteTemplate gPerishSongMusicNote2SpriteTemplate =
{
    .tileTag = ANIM_TAG_MUSIC_NOTES_2,
    .paletteTag = ANIM_TAG_MUSIC_NOTES_2,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gMusicNotesAnimTable,
    .images = NULL,
    .affineAnims = gPerishSongMusicNoteAffineAnimTable,
    .callback = AnimPerishSongMusicNote2,
};

const union AffineAnimCmd gGuardRingAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gGuardRingAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x200, 0x100, 0, 0),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gGuardRingAffineAnimTable[] =
{
    gGuardRingAffineAnimCmds1,
    gGuardRingAffineAnimCmds2,
};

const struct SpriteTemplate gGuardRingSpriteTemplate =
{
    .tileTag = ANIM_TAG_GUARD_RING,
    .paletteTag = ANIM_TAG_GUARD_RING,
    .oam = &gOamData_AffineDouble_ObjBlend_64x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gGuardRingAffineAnimTable,
    .callback = AnimGuardRing,
};

#define sAmplitudeX  data[1]
#define sCircleSpeed data[2]
#define sMoveSteps   data[3]
#define sAmplitudeY  data[4]

static void AnimWhipHit_WaitEnd(struct Sprite *sprite)
{
    if (sprite->animEnded)
        DestroyAnimSprite(sprite);
}

static void AnimSlidingHit(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        sprite->x -= cmd->x;
        sprite->y += cmd->y;
    }
    else
    {
        sprite->x += cmd->x;
        sprite->y += cmd->y;
    }

    sprite->callback = RunStoredCallbackWhenAnimEnds;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

static void AnimWhipHit(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        StartSpriteAnim(sprite, 1);

    sprite->callback = AnimWhipHit_WaitEnd;
    SetAnimSpriteInitialXOffset(sprite, cmd->x);
    sprite->y += cmd->y;
}

static void AnimFlickeringPunch(struct Sprite *sprite)
{
    CMD_ARGS(x, y, flickerSteps, speedX, speedY, flickerInterval, affineAnimation);

    sprite->x += cmd->x;
    sprite->y += cmd->y;
    sprite->sFlicker_Steps = cmd->flickerSteps;
    sprite->sFlicker_SpeedX = cmd->speedX;
    sprite->sFlicker_SpeedY = cmd->speedY;
    sprite->sFlicker_Interval = cmd->flickerInterval;
    StartSpriteAffineAnim(sprite, cmd->affineAnimation);
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
    sprite->callback = TranslateSpriteLinearAndFlicker;
}

#define sTimer   data[0]
#define sSpeedX  data[1]
#define sSpeedY  data[2]
#define sX       data[3] // 8 bits of fraction
#define sY       data[4] // 8 bits of fraction
#define sFlipped data[5]

// Moves the sprite in a diagonally slashing motion across the target mon.
// Used by moves such as MOVE_CUT and MOVE_AERIAL_ACE.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: slice direction; 0 = right-to-left, 1 = left-to-right
static void AnimCuttingSlice(struct Sprite *sprite)
{
    CMD_ARGS(x, y, leftToRight);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
        sprite->y += 8;

    sprite->callback = AnimSlice_Step;
    if (cmd->leftToRight == 0)
    {
        sprite->x += cmd->x;
    }
    else
    {
        sprite->x -= cmd->x;
        sprite->hFlip = 1;
    }

    sprite->y += cmd->y;
    sprite->sSpeedX -= 0x400;
    sprite->sSpeedY += 0x400;
    sprite->sFlipped = cmd->leftToRight;
    if (sprite->sFlipped == 1)
        sprite->sSpeedX = -sprite->sSpeedX;
}

static void AnimAirCutterSlice(struct Sprite *sprite)
{
    CMD_ARGS(x, y, leftToRight, targetMode);

    u8 x, y;
    switch (cmd->targetMode)
    {
    case 1:
        x = GetBattlerSpriteCoord(BATTLE_PARTNER(gBattleAnimTarget), BATTLER_COORD_X);
        y = GetBattlerSpriteCoord(BATTLE_PARTNER(gBattleAnimTarget), BATTLER_COORD_Y);
        break;
    case 2:
        x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
        if (IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimTarget)))
        {
            x = (GetBattlerSpriteCoord(BATTLE_PARTNER(gBattleAnimTarget), BATTLER_COORD_X) + x) / 2;
            y = (GetBattlerSpriteCoord(BATTLE_PARTNER(gBattleAnimTarget), BATTLER_COORD_Y) + y) / 2;
        }
        break;
    case 0:
    default:
        x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
        break;
    }

    sprite->x = x;
    sprite->y = y;
    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
        sprite->y += 8;

    sprite->callback = AnimSlice_Step;
    if (cmd->leftToRight == 0)
    {
        sprite->x += cmd->x;
    }
    else
    {
        sprite->x -= cmd->x;
        sprite->hFlip = 1;
    }

    sprite->y += cmd->y;
    sprite->sSpeedX -= 0x400;
    sprite->sSpeedY += 0x400;
    sprite->sFlipped = cmd->leftToRight;
    if (sprite->sFlipped == 1)
        sprite->sSpeedX = -sprite->sSpeedX;
}

static void AnimSlice_Step(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    if (sprite->sFlipped == 0)
        sprite->sSpeedX += 0x18;
    else
        sprite->sSpeedX -= 0x18;

    sprite->sSpeedY -= 0x18;
    sprite->x2 = sprite->sX >> 8;
    sprite->y2 = sprite->sY >> 8;
    sprite->sTimer++;
    if (sprite->sTimer == 20)
    {
        StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
        sprite->sWait_Duration = 3;
        sprite->callback = WaitAnimForDuration;
    }
}

#undef sTimer
#undef sSpeedX
#undef sSpeedY
#undef sX
#undef sY
#undef sFlipped

#define sSpriteId1    data[0]
#define sSpriteId2    data[1]
#define sTimer        data[2]
#define sFlickerCount data[3]

static void UNUSED UnusedFlickerAnim(struct Sprite *sprite)
{
    if (sprite->sTimer > 1)
    {
        if (sprite->sFlickerCount & 1)
        {
            sprite->invisible = FALSE;
            gSprites[sprite->sSpriteId1].invisible = FALSE;
            gSprites[sprite->sSpriteId2].invisible = FALSE;
        }
        else
        {
            sprite->invisible = TRUE;
            gSprites[sprite->sSpriteId1].invisible = TRUE;
            gSprites[sprite->sSpriteId2].invisible = TRUE;
        }

        sprite->sTimer = 0;
        sprite->sFlickerCount++;
    }
    else
    {
        sprite->sTimer++;
    }

    if (sprite->sFlickerCount == 10)
    {
        DestroySprite(&gSprites[sprite->sSpriteId1]);
        DestroySprite(&gSprites[sprite->sSpriteId2]);
        DestroyAnimSprite(sprite);
    }
}

#undef sSpriteId1
#undef sSpriteId2
#undef sTimer
#undef sFlickerCount

#define sAngle      data[0]
#define sAngleSpeed data[1]
#define sTimer      data[2]
#define sDuration   data[3]
#define sFallY      data[5] // 8 bits of fraction

static void AnimCirclingMusicNote(struct Sprite *sprite)
{
    CMD_ARGS(x, y, angle, angleSpeed, duration, animation);

    sprite->sAngle = cmd->angle;
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x -= cmd->x;
    else
        sprite->x += cmd->x;

    StartSpriteAnim(sprite, cmd->animation);
    sprite->sAngleSpeed = -cmd->angleSpeed;
    sprite->y += cmd->y;
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimCirclingMusicNote_Step;
    sprite->callback(sprite);
}

static void AnimCirclingMusicNote_Step(struct Sprite *sprite)
{
    sprite->x2 = Cos(sprite->sAngle, 100);
    sprite->y2 = Sin(sprite->sAngle, 20);
    if (sprite->sAngle < 128)
        sprite->subpriority = 0;
    else
        sprite->subpriority = 14;

    sprite->sAngle = (sprite->sAngle + sprite->sAngleSpeed) & 0xFF;
    sprite->sFallY += 130;
    sprite->y2 += sprite->sFallY >> 8;
    sprite->sTimer++;
    if (sprite->sTimer == sprite->sDuration)
        DestroyAnimSprite(sprite);
}

#undef sAngle
#undef sAngleSpeed
#undef sTimer
#undef sDuration
#undef sFallY

#define sDuration      data[0]
#define sPalTimer      data[1]
#define sPaletteOffset data[2]
#define sX             data[5] // 8 bits of fraction
#define sBlendTimer    data[6]
#define sBlend         data[7]

static void AnimProtect(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration);

    if (IsContest())
        cmd->y += 8;

    sprite->x = GetBattlerSpriteCoord2(gBattleAnimAttacker, BATTLER_COORD_X) + cmd->x;
    sprite->y = GetBattlerSpriteCoord2(gBattleAnimAttacker, BATTLER_COORD_Y) + cmd->y;
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER || IsContest())
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimAttacker) + 1;
    else
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimAttacker);

    sprite->sDuration = cmd->duration;
    sprite->sPaletteOffset = OBJ_PLTT_ID(IndexOfSpritePaletteTag(ANIM_TAG_PROTECT));
    sprite->sBlend = 16;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16 - sprite->sBlend, sprite->sBlend));
    sprite->callback = AnimProtect_Step;
}

static void AnimProtect_Step(struct Sprite *sprite)
{
    int i, savedPal;
    sprite->sX += 96;
    sprite->x2 = -(sprite->sX >> 8);
    if (++sprite->sPalTimer > 1)
    {
        sprite->sPalTimer = 0;
        savedPal = gPlttBufferFaded[sprite->sPaletteOffset + 1];
        for (i = 0; i < 6; i++)
            gPlttBufferFaded[sprite->sPaletteOffset + 1 + i] = gPlttBufferFaded[sprite->sPaletteOffset + 1 + i + 1];

        gPlttBufferFaded[sprite->sPaletteOffset + 7] = savedPal;
    }

    if (sprite->sBlend > 6 && sprite->sDuration > 0)
    {
        if (++sprite->sBlendTimer > 1)
        {
            sprite->sBlendTimer = 0;
            sprite->sBlend--;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16 - sprite->sBlend, sprite->sBlend));
        }
    }

    if (sprite->sDuration > 0)
    {
        sprite->sDuration--;
    }
    else if (++sprite->sBlendTimer > 1)
    {
        sprite->sBlendTimer = 0;
        sprite->sBlend++;
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16 - sprite->sBlend, sprite->sBlend));
        if (sprite->sBlend == 16)
        {
            sprite->invisible = TRUE;
            sprite->callback = DestroyAnimSpriteAndDisableBlend;
        }
    }
}

#undef sDuration
#undef sPalTimer
#undef sPaletteOffset
#undef sX
#undef sBlendTimer
#undef sBlend

#define sState     data[0]
#define sTimer     data[1]
#define sFadeTimer data[2]
#define sSwayTimer data[3]
#define sSwayX     data[4] // Ninths of a pixel
#define sBlendA    data[6]
#define sBlendB    data[7]

static void AnimMilkBottle(struct Sprite *sprite)
{
    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + 0xFFE8;
    sprite->sState = 0;
    sprite->sTimer = 0;
    sprite->sFadeTimer = 0;
    sprite->sSwayTimer = 0;
    sprite->sSwayX = 0;
    sprite->sBlendA = 0;
    sprite->sBlendB = 16;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlendA, sprite->sBlendB));
    sprite->callback = AnimMilkBottle_Step1;
}

static void AnimMilkBottle_Step1(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (++sprite->sFadeTimer > 0)
        {
            sprite->sFadeTimer = 0;
            if (((++sprite->sTimer) & 1) != 0)
            {
                if (sprite->sBlendA <= 15)
                    sprite->sBlendA++;
            }
            else if (sprite->sBlendB > 0)
            {
                sprite->sBlendB--;
            }

            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlendA, sprite->sBlendB));
            if (sprite->sBlendA == 16 && sprite->sBlendB == 0)
            {
                sprite->sTimer = 0;
                sprite->sState++;
            }
        }
        break;
    case 1:
        if (++sprite->sTimer > 8)
        {
            sprite->sTimer = 0;
            StartSpriteAffineAnim(sprite, 1);
            sprite->sState++;
        }
        break;
    case 2:
        AnimMilkBottle_Step2(sprite, 16, 4);
        if (++sprite->sTimer > 2)
        {
            sprite->sTimer = 0;
            sprite->y++;
        }

        if (++sprite->sFadeTimer <= 29)
            break;

        if (sprite->sFadeTimer & 1)
        {
            if (sprite->sBlendA > 0)
                sprite->sBlendA--;
        }
        else if (sprite->sBlendB <= 15)
        {
            sprite->sBlendB++;
        }

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlendA, sprite->sBlendB));
        if (sprite->sBlendA == 0 && sprite->sBlendB == 16)
        {
            sprite->sTimer = 0;
            sprite->sFadeTimer = 0;
            sprite->sState++;
        }
        break;
    case 3:
        sprite->invisible = TRUE;
        sprite->sState++;
        break;
    case 4:
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 0));
        DestroyAnimSprite(sprite);
        break;
    }
}

static void AnimMilkBottle_Step2(struct Sprite *sprite, int unk1, int unk2)
{
    if (sprite->sSwayTimer <= 11)
        sprite->sSwayX += 2;

    if ((u16)(sprite->sSwayTimer - 0x12) <= 0x17)
        sprite->sSwayX -= 2;

    if ((sprite->sSwayTimer) > 0x2F)
        sprite->sSwayX += 2;

    sprite->x2 = sprite->sSwayX / 9;
    sprite->y2 = sprite->sSwayX / 14;
    if (sprite->y2 < 0)
        sprite->y2 *= -1;

    sprite->sSwayTimer++;
    if (sprite->sSwayTimer > 0x3B)
        sprite->sSwayTimer = 0;
}

#undef sState
#undef sTimer
#undef sFadeTimer
#undef sSwayTimer
#undef sSwayX
#undef sBlendA
#undef sBlendB

static void AnimGrantingStars(struct Sprite *sprite)
{
    CMD_ARGS(x, y, onTarget, speedX, speedY, duration);

    if (!cmd->onTarget)
        SetSpriteCoordsToAnimAttackerCoords(sprite);

    SetAnimSpriteInitialXOffset(sprite, cmd->x);
    sprite->y += cmd->y;
    sprite->sLinear_Steps = cmd->duration;
    sprite->sLinear_SpeedX = cmd->speedX;
    sprite->sLinear_SpeedY = cmd->speedY;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback = TranslateSpriteLinearFixedPoint;
}

static void AnimSparklingStars(struct Sprite *sprite)
{
    CMD_ARGS(x, y, onTarget, speedX, speedY, duration, usePicOffsets);

    u8 battler;
    if (!cmd->onTarget)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    if (IsDoubleBattle() && IsBattlerSpriteVisible(BATTLE_PARTNER(battler)))
    {
        SetAverageBattlerPositions(battler, cmd->usePicOffsets, &sprite->x, &sprite->y);
        SetAnimSpriteInitialXOffset(sprite, cmd->x);
        sprite->y += cmd->y;
    }
    else
    {
        if (!cmd->usePicOffsets)
        {
            sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X);
            sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y) + cmd->y;
        }
        else
        {
            sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2);
            sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
        }

        SetAnimSpriteInitialXOffset(sprite, cmd->x);
    }

    sprite->sLinear_Steps = cmd->duration;
    sprite->sLinear_SpeedX = cmd->speedX;
    sprite->sLinear_SpeedY = cmd->speedY;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback = TranslateSpriteLinearFixedPoint;
}

static void AnimBubbleBurst(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    SetSpriteCoordsToAnimAttackerCoords(sprite);
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        sprite->x += cmd->x;
        sprite->y += cmd->y;
    }
    else
    {
        sprite->x -= cmd->x;
        sprite->y += cmd->y;
        StartSpriteAnim(sprite, 1);
    }

    sprite->callback = AnimBubbleBurst_Step;
}

#define sTimer     data[0]
#define sSwayTimer data[1]

static void AnimBubbleBurst_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer > 30)
    {
        sprite->y2 = (30 - sprite->sTimer) / 3;
        sprite->x2 = Sin(sprite->sSwayTimer * 4, 3);
        sprite->sSwayTimer++;
    }

    if (sprite->animEnded)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sSwayTimer

#define sRiseY     data[0] // Fortieths of a pixel
#define sTimer     data[1]
#define sDirection data[3]
#define sX         data[4] // Tenths of a pixel

static void AnimSleepLetterZ(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    SetSpriteCoordsToAnimAttackerCoords(sprite);
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        sprite->x += cmd->x;
        sprite->y += cmd->y;
        sprite->sDirection = 1;
    }
    else
    {
        sprite->x -= cmd->x;
        sprite->y += cmd->y;
        sprite->sDirection = 0xFFFF;
        StartSpriteAffineAnim(sprite, 1);
    }

    sprite->callback = AnimSleepLetterZ_Step;
}

static void AnimSleepLetterZ_Step(struct Sprite *sprite)
{
    sprite->y2 = -(sprite->sRiseY / 0x28);
    sprite->x2 = sprite->sX / 10;
    sprite->sX += sprite->sDirection * 2;
    sprite->sRiseY += sprite->sTimer;
    if (++sprite->sTimer > 60)
        DestroySpriteAndMatrix(sprite);
}

#undef sRiseY
#undef sTimer
#undef sDirection
#undef sX

static void AnimLockOnTarget(struct Sprite *sprite)
{
    sprite->x -= 32;
    sprite->y -= 32;
    sprite->sWait_Duration = 20;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, AnimLockOnTarget_Step1);
}

#define sMoveIndex data[5] // Bit 0 toggles a wait frame, move index in the high byte

static void AnimLockOnTarget_Step1(struct Sprite *sprite)
{
    switch (sprite->sMoveIndex & 1)
    {
    case 0:
        sprite->sWait_Duration = 1;
        sprite->callback = WaitAnimForDuration;
        StoreSpriteCallbackInData6(sprite, AnimLockOnTarget_Step1);
        break;
    case 1:
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->y2 = 0;
        sprite->x2 = 0;
        sprite->sTransl_Duration = 8;
        sprite->sTransl_DestX = sprite->x + gInclineMonCoordTable[sprite->sMoveIndex >> 8][0];
        sprite->sTransl_DestY = sprite->y + gInclineMonCoordTable[sprite->sMoveIndex >> 8][1];
        sprite->callback = StartAnimLinearTranslation;
        StoreSpriteCallbackInData6(sprite, AnimLockOnTarget_Step2);
        sprite->sMoveIndex += 0x100;
        PlaySE12WithPanning(SE_M_LOCK_ON, BattleAnimAdjustPanning(SOUND_PAN_TARGET));
        break;
    }

    sprite->sMoveIndex ^= 1;
}

static void AnimLockOnTarget_Step2(struct Sprite *sprite)
{
    if ((sprite->sMoveIndex >> 8) == 4)
    {
        sprite->sWait_Duration = 10;
        sprite->callback = WaitAnimForDuration;
        StoreSpriteCallbackInData6(sprite, AnimLockOnTarget_Step3);
    }
    else
    {
        sprite->callback = AnimLockOnTarget_Step1;
    }
}

#undef sMoveIndex

#define sBlend     data[1]
#define sFadingOut data[2]

static void AnimLockOnTarget_Step3(struct Sprite *sprite)
{
    s16 a;
    s16 b;
    if (sprite->oam.affineParam == 0)
    {
        sprite->sWait_Duration = 3;
        sprite->sBlend = 0;
        sprite->sFadingOut = 0;
        sprite->callback = WaitAnimForDuration;
        StoreSpriteCallbackInData6(sprite, AnimLockOnTarget_Step4);
    }
    else
    {
        switch (sprite->oam.affineParam)
        {
        case 1:
            a = -8;
            b = -8;
            break;
        case 2:
            a = -8;
            b = 8;
            break;
        case 3:
            a = 8;
            b = -8;
            break;
        default:
            a = 8;
            b = 8;
            break;
        }

        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->y2 = 0;
        sprite->x2 = 0;
        sprite->sTransl_Duration = 6;
        sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + a;
        sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + b;
        sprite->callback = StartAnimLinearTranslation;
        StoreSpriteCallbackInData6(sprite, AnimLockOnTarget_Step5);
    }
}

static void AnimLockOnTarget_Step4(struct Sprite *sprite)
{
    if (sprite->sFadingOut == 0)
    {
        if ((sprite->sBlend += 3) > 16)
            sprite->sBlend = 16;
    }
    else if ((sprite->sBlend -= 3) < 0)
    {
        sprite->sBlend = 0;
    }

    BlendPalettes(GetBattlePalettesMask(TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE), sprite->sBlend, RGB_WHITE);
    if (sprite->sBlend == 16)
    {
        int pal;
        sprite->sFadingOut++;
        pal = sprite->oam.paletteNum;
        LoadPalette(&gPlttBufferUnfaded[OBJ_PLTT_ID(pal) + 8], OBJ_PLTT_ID(pal) + 1, PLTT_SIZEOF(2));
        PlaySE12WithPanning(SE_M_LEER, BattleAnimAdjustPanning(SOUND_PAN_TARGET));
    }
    else if (sprite->sBlend == 0)
    {
        sprite->callback = AnimLockOnTarget_Step5;
    }
}

#undef sBlend
#undef sFadingOut

#define sTimer        data[0]
#define sFlickerCount data[1]

static void AnimLockOnTarget_Step5(struct Sprite *sprite)
{
    if ((u16)gBattleAnimArgs[ARG_RET_ID] == (u16)ANIM_ARG_END)
    {
        sprite->sFlickerCount = 0;
        sprite->sTimer = 0;
        sprite->callback = AnimLockOnTarget_Step6;
    }
}

static void AnimLockOnTarget_Step6(struct Sprite *sprite)
{
    if (sprite->sTimer % 3 == 0)
    {
        sprite->sFlickerCount++;
        sprite->invisible ^= 1;
    }

    sprite->sTimer++;
    if (sprite->sFlickerCount == 8)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sFlickerCount

static void AnimLockOnMoveTarget(struct Sprite *sprite)
{
    CMD_ARGS(corner);

    sprite->oam.affineParam = cmd->corner;
    if (cmd->corner == 1)
    {
        sprite->x -= 0x18;
        sprite->y -= 0x18;
    }
    else if (cmd->corner == 2)
    {
        sprite->x -= 0x18;
        sprite->y += 0x18;
        sprite->oam.matrixNum = ST_OAM_VFLIP;
    }
    else if (cmd->corner == 3)
    {
        sprite->x += 0x18;
        sprite->y -= 0x18;
        sprite->oam.matrixNum = ST_OAM_HFLIP;
    }
    else
    {
        sprite->x += 0x18;
        sprite->y += 0x18;
        sprite->oam.matrixNum = ST_OAM_HFLIP | ST_OAM_VFLIP;
    }

    sprite->oam.tileNum += 16;
    sprite->callback = AnimLockOnTarget;
    sprite->callback(sprite);
}

#define sTimer         data[0]
#define sMonSpriteId   data[3]
#define sRotationSpeed data[4]
#define sRotation      data[5]
#define sAttackerSide  data[6] // Never read

static void AnimBowMon(struct Sprite *sprite)
{
    CMD_ARGS(stage);

    sprite->invisible = TRUE;
    sprite->sTimer = 0;
    switch (cmd->stage)
    {
    case 0:
        sprite->callback = AnimBowMon_Step1;
        break;
    case 1:
        sprite->callback = AnimBowMon_Step2;
        break;
    case 2:
        sprite->callback = AnimBowMon_Step3;
        break;
    default:
        sprite->callback = AnimBowMon_Step4;
        break;
    }
}

static void AnimBowMon_Step1(struct Sprite *sprite)
{
    sprite->sLinear_Steps = 6;
    sprite->sLinear_SpeedX = (GetBattlerSide(gBattleAnimAttacker)) ? 2 : -2;
    sprite->sLinear_SpeedY = 0;
    sprite->sLinear_SpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    StoreSpriteCallbackInData6(sprite, AnimBowMon_Step1_Callback);
    sprite->callback = TranslateSpriteLinearById;
}

static void AnimBowMon_Step1_Callback(struct Sprite *sprite)
{
    if (sprite->sTimer == 0)
    {
        sprite->sMonSpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
        PrepareBattlerSpriteForRotScale(sprite->sMonSpriteId, ST_OAM_OBJ_NORMAL);
        sprite->sRotationSpeed = (sprite->sAttackerSide = GetBattlerSide(gBattleAnimAttacker)) ? 0x300 : -0x300;
        sprite->sRotation = 0;
    }

    sprite->sRotation += sprite->sRotationSpeed;
    SetSpriteRotScale(sprite->sMonSpriteId, 0x100, 0x100, sprite->sRotation);
    SetBattlerSpriteYOffsetFromRotation(sprite->sMonSpriteId);
    if (++sprite->sTimer > 3)
    {
        sprite->sTimer = 0;
        sprite->callback = AnimBowMon_Step4;
    }
}

static void AnimBowMon_Step2(struct Sprite *sprite)
{
    sprite->sLinear_Steps = 4;
    sprite->sLinear_SpeedX = (GetBattlerSide(gBattleAnimAttacker)) ? -3 : 3;
    sprite->sLinear_SpeedY = 0;
    sprite->sLinear_SpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    StoreSpriteCallbackInData6(sprite, AnimBowMon_Step4);
    sprite->callback = TranslateSpriteLinearById;
}

static void AnimBowMon_Step3(struct Sprite *sprite)
{
    if (++sprite->sTimer > 8)
    {
        sprite->sTimer = 0;
        sprite->callback = AnimBowMon_Step3_Callback;
    }
}

static void AnimBowMon_Step3_Callback(struct Sprite *sprite)
{
    if (sprite->sTimer == 0)
    {
        sprite->sMonSpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
        sprite->sAttackerSide = GetBattlerSide(gBattleAnimAttacker);
        if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        {
            sprite->sRotationSpeed = 0xFC00;
            sprite->sRotation = 0xC00;
        }
        else
        {
            sprite->sRotationSpeed = 0x400;
            sprite->sRotation = 0xF400;
        }
    }

    sprite->sRotation += sprite->sRotationSpeed;
    SetSpriteRotScale(sprite->sMonSpriteId, 0x100, 0x100, sprite->sRotation);
    SetBattlerSpriteYOffsetFromRotation(sprite->sMonSpriteId);
    if (++sprite->sTimer > 2)
    {
        ResetSpriteRotScale(sprite->sMonSpriteId);
        sprite->callback = AnimBowMon_Step4;
    }
}

#undef sTimer
#undef sMonSpriteId
#undef sRotationSpeed
#undef sRotation
#undef sAttackerSide

static void AnimBowMon_Step4(struct Sprite *sprite)
{
    DestroyAnimSprite(sprite);
}

#define sState         data[0]
#define sTimer         data[1]
#define sMonSpriteId   data[2]
#define sAttackerSide  data[3]
#define sRotationSpeed data[4]
#define sRotation      data[5]

static void AnimTipMon(struct Sprite *sprite)
{
    sprite->sState = 0;
    sprite->callback = AnimTipMon_Step;
}

static void AnimTipMon_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->sTimer = 0;
        sprite->sMonSpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
        sprite->sAttackerSide = GetBattlerSide(gBattleAnimAttacker);
        sprite->sRotationSpeed = (sprite->sAttackerSide != B_SIDE_PLAYER) ? 0x200 : -0x200;
        sprite->sRotation = 0;
        PrepareBattlerSpriteForRotScale(sprite->sMonSpriteId, ST_OAM_OBJ_NORMAL);
        sprite->sState++;
        // fall through
    case 1:
        sprite->sRotation += sprite->sRotationSpeed;
        SetSpriteRotScale(sprite->sMonSpriteId, 0x100, 0x100, sprite->sRotation);
        SetBattlerSpriteYOffsetFromRotation(sprite->sMonSpriteId);
        if (++sprite->sTimer > 3)
        {
            sprite->sTimer = 0;
            sprite->sRotationSpeed *= -1;
            sprite->sState++;
        }
        break;
    case 2:
        sprite->sRotation += sprite->sRotationSpeed;
        SetSpriteRotScale(sprite->sMonSpriteId, 0x100, 0x100, sprite->sRotation);
        SetBattlerSpriteYOffsetFromRotation(sprite->sMonSpriteId);
        if (++sprite->sTimer > 3)
        {
            ResetSpriteRotScale(sprite->sMonSpriteId);
            DestroyAnimSprite(sprite);
        }
        break;
    }
}

#undef sState
#undef sTimer
#undef sMonSpriteId
#undef sAttackerSide
#undef sRotationSpeed
#undef sRotation

#define tSpriteId   data[0]
#define tSide       data[1]
#define tState      data[2]
#define tTimer      data[3]
#define tOffset     data[4]
#define tSpeed      data[5]
#define tShakeDelay data[6]

void AnimTask_SkullBashPosition(u8 taskId)
{
    CMD_ARGS(mode);

    gTasks[taskId].tSpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    gTasks[taskId].tSide = GetBattlerSide(gBattleAnimAttacker);
    gTasks[taskId].tState = 0;
    switch (cmd->mode)
    {
    case 0:
        gTasks[taskId].tState = 0;
        gTasks[taskId].tTimer = 8;
        gTasks[taskId].tOffset = 0;
        gTasks[taskId].tSpeed = 3;
        if (gTasks[taskId].tSide == B_SIDE_PLAYER)
            gTasks[taskId].tSpeed *= -1;
        gTasks[taskId].func = AnimTask_SkullBashPositionSet;
        break;
    case 1:
        gTasks[taskId].tTimer = 8;
        gTasks[taskId].tOffset = 0xC0 * 8;
        gTasks[taskId].tSpeed = 0xC0;
        if (gTasks[taskId].tSide == B_SIDE_PLAYER)
        {
            gTasks[taskId].tOffset *= -1;
            gTasks[taskId].tSpeed *= -1;
        }
        gTasks[taskId].func = AnimTask_SkullBashPositionReset;
        break;
    default:
        DestroyAnimVisualTask(taskId);
        break;
    }
}

static void AnimTask_SkullBashPositionSet(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        if (task->tTimer)
        {
            task->tOffset += task->tSpeed;
            gSprites[task->tSpriteId].x2 = task->tOffset;
            task->tTimer--;
        }
        else
        {
            task->tTimer = 8;
            task->tOffset = 0;
            task->tSpeed = (task->tSide == 0) ? -0xC0 : 0xC0;
            PrepareBattlerSpriteForRotScale(task->tSpriteId, ST_OAM_OBJ_NORMAL);
            task->tState++;
        }
        break;
    case 1:
        if (task->tTimer)
        {
            task->tOffset += task->tSpeed;
            SetSpriteRotScale(task->tSpriteId, 0x100, 0x100, task->tOffset);
            SetBattlerSpriteYOffsetFromRotation(task->tSpriteId);
            task->tTimer--;
        }
        else
        {
            task->tTimer = 8;
            task->tOffset = gSprites[task->tSpriteId].x2;
            task->tSpeed = (task->tSide == 0) ? 0x2 : -0x2;
            task->tShakeDelay = 1;
            task->tState++;
        }
        break;
    case 2:
        if (task->tTimer)
        {
            if (task->tShakeDelay)
            {
                task->tShakeDelay--;
            }
            else
            {
                if (task->tTimer & 1)
                    gSprites[task->tSpriteId].x2 = task->tOffset + task->tSpeed;
                else
                    gSprites[task->tSpriteId].x2 = task->tOffset - task->tSpeed;

                task->tShakeDelay = 1;
                task->tTimer--;
            }
        }
        else
        {
            gSprites[task->tSpriteId].x2 = task->tOffset;
            task->tTimer = 12;
            task->tState++;
        }
        break;
    case 3:
        if (task->tTimer)
        {
            task->tTimer--;
        }
        else
        {
            task->tTimer = 3;
            task->tOffset = gSprites[task->tSpriteId].x2;
            task->tSpeed = (task->tSide == 0) ? 8 : -8;
            task->tState++;
        }
        break;
    case 4:
        if (task->tTimer)
        {
            task->tOffset += task->tSpeed;
            gSprites[task->tSpriteId].x2 = task->tOffset;
            task->tTimer--;
        }
        else
        {
            DestroyAnimVisualTask(taskId);
        }
        break;
    }
}

static void AnimTask_SkullBashPositionReset(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    if (task->tTimer)
    {
        task->tOffset -= task->tSpeed;
        SetSpriteRotScale(task->tSpriteId, 0x100, 0x100, task->tOffset);
        SetBattlerSpriteYOffsetFromRotation(task->tSpriteId);
        task->tTimer--;
    }
    else
    {
        ResetSpriteRotScale(task->tSpriteId);
        DestroyAnimVisualTask(taskId);
    }
}

#undef tSpriteId
#undef tSide
#undef tState
#undef tTimer
#undef tOffset
#undef tSpeed
#undef tShakeDelay

#define sTimer        data[0]
#define sFlickerCount data[1]

static void AnimSlashSlice(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, x, y);

    if (cmd->onTarget == 0)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    }

    sprite->sTimer = 0;
    sprite->sFlickerCount = 0;
    StoreSpriteCallbackInData6(sprite, AnimFalseSwipeSlice_Step3);
    sprite->callback = RunStoredCallbackWhenAnimEnds;
}

static void AnimFalseSwipeSlice(struct Sprite *sprite)
{
    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + 0xFFD0;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    StoreSpriteCallbackInData6(sprite, AnimFalseSwipeSlice_Step1);
    sprite->callback = RunStoredCallbackWhenAnimEnds;
}

static void AnimFalseSwipePositionedSlice(struct Sprite *sprite)
{
    CMD_ARGS(x);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) - 48 + cmd->x;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    StartSpriteAnim(sprite, 1);
    sprite->sTimer = 0;
    sprite->sFlickerCount = 0;
    sprite->callback = AnimFalseSwipeSlice_Step3;
}

static void AnimFalseSwipeSlice_Step1(struct Sprite *sprite)
{
    if (++sprite->sTimer > 8)
    {
        sprite->sLinear_Steps = 12;
        sprite->sLinear_SpeedX = 8;
        sprite->sLinear_SpeedY = 0;
        StoreSpriteCallbackInData6(sprite, AnimFalseSwipeSlice_Step2);
        sprite->callback = TranslateSpriteLinear;
    }
}

static void AnimFalseSwipeSlice_Step2(struct Sprite *sprite)
{
    sprite->sTimer = 0;
    sprite->sFlickerCount = 0;
    sprite->callback = AnimFalseSwipeSlice_Step3;
}

static void AnimFalseSwipeSlice_Step3(struct Sprite *sprite)
{
    if (++sprite->sTimer > 1)
    {
        sprite->sTimer = 0;
        sprite->invisible = !sprite->invisible;
        if (++sprite->sFlickerCount > 8)
            DestroyAnimSprite(sprite);
    }
}

#undef sTimer
#undef sFlickerCount

#define sTimer        data[0]
#define sRiseInterval data[1]

static void AnimEndureEnergy(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, x, y, riseInterval);

    if (cmd->onTarget == 0)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + cmd->y;
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + cmd->y;
    }

    sprite->sTimer = 0;
    sprite->sRiseInterval = cmd->riseInterval;
    sprite->callback = AnimEndureEnergy_Step;
}

static void AnimEndureEnergy_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer > sprite->sRiseInterval)
    {
        sprite->sTimer = 0;
        sprite->y--;
    }

    sprite->y -= sprite->sTimer;
    if (sprite->animEnded)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sRiseInterval

#define sTimer         data[0]
#define sInterval      data[1]
#define sIntervalTimer data[2]
#define sShowCount     data[4]
#define sPan           data[5]

static void AnimSharpenSphere(struct Sprite *sprite)
{
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) - 12;
    sprite->sTimer = 0;
    sprite->sInterval = 2;
    sprite->sIntervalTimer = 0;
    sprite->data[3] = 0;
    sprite->sShowCount = 0;
    sprite->sPan = BattleAnimAdjustPanning(SOUND_PAN_ATTACKER);
    sprite->callback = AnimSharpenSphere_Step;
}

static void AnimSharpenSphere_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer >= sprite->sInterval)
    {
        sprite->invisible = !sprite->invisible;
        if (!sprite->invisible)
        {
            sprite->sShowCount++;
            if (!(sprite->sShowCount & 1))
                PlaySE12WithPanning(SE_M_SWAGGER2, sprite->sPan);
        }

        sprite->sTimer = 0;
        if (++sprite->sIntervalTimer > 1)
        {
            sprite->sIntervalTimer = 0;
            sprite->sInterval++;
        }
    }

    if (sprite->animEnded && sprite->sInterval > 16 && sprite->invisible)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sInterval
#undef sIntervalTimer
#undef sShowCount
#undef sPan

#define sInitialized data[0]

static void AnimConversion(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    if (sprite->sInitialized == 0)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + cmd->y;
        if (IsContest())
            sprite->y += 10;

        sprite->sInitialized++;
    }

    if ((u16)gBattleAnimArgs[ARG_RET_ID] == (u16)ANIM_ARG_END)
        DestroyAnimSprite(sprite);
}

#undef sInitialized

#define tTimer data[0]
#define tBlend data[1]
#define tState data[2]

void AnimTask_ConversionAlphaBlend(u8 taskId)
{
    if (gTasks[taskId].tState == 1)
    {
        gBattleAnimArgs[ARG_RET_ID] = ANIM_ARG_END;
        gTasks[taskId].tState++;
    }
    else if (gTasks[taskId].tState == 2)
    {
        DestroyAnimVisualTask(taskId);
    }
    else
    {
        if (++gTasks[taskId].tTimer == 4)
        {
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tBlend++;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16 - gTasks[taskId].tBlend, gTasks[taskId].tBlend));
            if (gTasks[taskId].tBlend == 16)
                gTasks[taskId].tState++;
        }
    }
}

#undef tTimer
#undef tBlend
#undef tState

#define sDelay data[0]

static void AnimConversion2(struct Sprite *sprite)
{
    CMD_ARGS(x, y, delay);

    InitSpritePosToAnimTarget(sprite, FALSE);
    sprite->animPaused = 1;
    sprite->sDelay = cmd->delay;
    sprite->callback = AnimConversion2_Step;
}

static void AnimConversion2_Step(struct Sprite *sprite)
{
    if (sprite->sDelay)
    {
        sprite->sDelay--;
    }
    else
    {
        sprite->animPaused = 0;
        sprite->sTransl_Duration = 30;
        sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        sprite->callback = StartAnimLinearTranslation;
        StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    }
}

#undef sDelay

#define tTimer data[0]
#define tBlend data[1]

void AnimTask_Conversion2AlphaBlend(u8 taskId)
{
    if (++gTasks[taskId].tTimer == 4)
    {
        gTasks[taskId].tTimer = 0;
        gTasks[taskId].tBlend++;
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));
        if (gTasks[taskId].tBlend == 16)
            DestroyAnimVisualTask(taskId);
    }
}

#undef tTimer
#undef tBlend

static void UNUSED AnimTask_HideBattlersHealthbox(u8 taskId)
{
    CMD_ARGS(hidePlayer, hideOpponent);

    u8 i;
    for (i = 0; i < gBattlersCount; i++)
    {
        if (cmd->hidePlayer == TRUE && GetBattlerSide(i) == B_SIDE_PLAYER)
            SetHealthboxSpriteInvisible(gHealthboxSpriteIds[i]);

        if (cmd->hideOpponent == TRUE && GetBattlerSide(i) == B_SIDE_OPPONENT)
            SetHealthboxSpriteInvisible(gHealthboxSpriteIds[i]);
    }

    DestroyAnimVisualTask(taskId);
}

static void UNUSED AnimTask_ShowBattlersHealthbox(u8 taskId)
{
    u8 i;
    for (i = 0; i < gBattlersCount; i++)
        SetHealthboxSpriteVisible(gHealthboxSpriteIds[i]);

    DestroyAnimVisualTask(taskId);
}

#define sDestroy data[0] // Set by AnimTask_MoonlightEndFade

static void AnimMoon(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    if (IsContest())
    {
        sprite->x = 48;
        sprite->y = 40;
    }
    else
    {
        sprite->x = cmd->x;
        sprite->y = cmd->y;
    }

    sprite->oam.shape = SPRITE_SHAPE(64x64);
    sprite->oam.size = SPRITE_SIZE(64x64);
    sprite->sDestroy = 0;
    sprite->callback = AnimMoon_Step;
}

static void AnimMoon_Step(struct Sprite *sprite)
{
    if (sprite->sDestroy)
        DestroyAnimSprite(sprite);
}

#define sTimer     data[1]
#define sFallCount data[2]

static void AnimMoonlightSparkle(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + cmd->x;
    sprite->y = cmd->y;
    sprite->sDestroy = 0;
    sprite->sTimer = 0;
    sprite->sFallCount = 0;
    sprite->data[3] = 0;
    sprite->data[4] = 1;
    sprite->callback = AnimMoonlightSparkle_Step;
}

static void AnimMoonlightSparkle_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer > 1)
    {
        sprite->sTimer = 0;
        if (sprite->sFallCount < 120)
        {
            sprite->y++;
            sprite->sFallCount++;
        }
    }

    if (sprite->sDestroy)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sFallCount

#define tState          data[0]
#define tTimer          data[1]
#define tStep           data[2]
#define tPalettes       data[3]
#define tRed            data[4]
#define tGreen          data[5]
#define tBlue           data[6]
#define tRedStep        data[7]
#define tGreenStep      data[8]
#define tBlueStep       data[9]
#define tFadePalettesLo data[14]
#define tFadePalettesHi data[15]

void AnimTask_MoonlightEndFade(u8 taskId)
{
    int a = GetBattlePalettesMask(TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE) & 0xFFFF;
    int b;
    int c;
    int d;

    gTasks[taskId].tState = 0;
    gTasks[taskId].tTimer = 0;
    gTasks[taskId].tStep = 0;
    gTasks[taskId].tPalettes = a;
    gTasks[taskId].tRed = 0;
    gTasks[taskId].tGreen = 0;
    gTasks[taskId].tBlue = 0;
    gTasks[taskId].tRedStep = 13;
    gTasks[taskId].tGreenStep = 14;
    gTasks[taskId].tBlueStep = 15;
    b = GetBattleMonSpritePalettesMask(1, 1, 1, 1);
    c = a | b;
    StoreWordInVars(&gTasks[taskId].tFadePalettesLo, &gTasks[taskId].tFadePalettesHi, c);
    b = b | (0x10000 << IndexOfSpritePaletteTag(ANIM_TAG_MOON));
    d = IndexOfSpritePaletteTag(ANIM_TAG_GREEN_SPARKLE);
    BeginNormalPaletteFade((0x10000 << d) | b, 0, 0, 16, RGB(27, 29, 31));
    gTasks[taskId].func = AnimTask_MoonlightEndFade_Step;
    gTasks[taskId].func(taskId);
}

static void AnimTask_MoonlightEndFade_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        if (++task->tTimer > 0)
        {
            u16 color;
            u16 bitmask;
            u16 paletteStart;
            u16 i;
            u16 j;
            task->tTimer = 0;
            if (++task->tStep <= 15)
            {
                u16 red;
                u16 green;
                u16 blue;
                task->tRed += task->tRedStep;
                task->tGreen += task->tGreenStep;
                task->tBlue += task->tBlueStep;
                red = task->tRed >> 3;
                green = task->tGreen >> 3;
                blue = task->tBlue >> 3;
                color = RGB(red, green, blue);
            }
            else
            {
                color = RGB(27, 29, 31);
                task->tState++;
            }

            bitmask = 1;
            paletteStart = 0;
            for (i = 0; i < 16; i++)
            {
                if (task->tPalettes & bitmask)
                {
                    for (j = 1; j < 16; j++)
                    {
                        gPlttBufferFaded[paletteStart + j] = color;
                    }
                }

                bitmask <<= 1;
                paletteStart += 16;
            }
        }
        break;
    case 1:
        if (!gPaletteFade.active)
        {
            u8 spriteId;
            for (spriteId = 0; spriteId < MAX_SPRITES; spriteId++)
            {
                if (gSprites[spriteId].template == &gMoonSpriteTemplate || gSprites[spriteId].template == &gMoonlightSparkleSpriteTemplate)
                    gSprites[spriteId].sDestroy = 1;
            }

            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 2:
        if (++task->tTimer > 30)
        {
            BeginNormalPaletteFade(LoadWordFromVars(task->tFadePalettesLo, task->tFadePalettesHi), 0, 16, 0, RGB(27, 29, 31));
            task->tState++;
        }
        break;
    case 3:
        if (!gPaletteFade.active)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tTimer
#undef tStep
#undef tPalettes
#undef tRed
#undef tGreen
#undef tBlue
#undef tRedStep
#undef tGreenStep
#undef tBlueStep
#undef tFadePalettesLo
#undef tFadePalettesHi

#undef sDestroy

#define sDuration data[1]
#define sX        data[2] // 7 bits of fraction
#define sSpeedX   data[3]
#define sY        data[4] // 7 bits of fraction
#define sSpeedY   data[5]
#define sDestX    data[6]
#define sDestY    data[7]

static void AnimHornHit(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration);

    if (cmd->duration < 2)
        cmd->duration = 2;

    if (cmd->duration > 0x7F)
        cmd->duration = 0x7F;

    sprite->data[0] = 0;
    sprite->sDuration = cmd->duration;
    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->x;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    sprite->sDestX = sprite->x;
    sprite->sDestY = sprite->y;
    if (IsContest())
    {
        sprite->oam.matrixNum = ST_OAM_HFLIP;
        sprite->x += 40;
        sprite->y += 20;
        sprite->sX = sprite->x << 7;
        sprite->sSpeedX = -0x1400 / sprite->sDuration;
        sprite->sY = sprite->y << 7;
        sprite->sSpeedY = -0xA00 / sprite->sDuration;
    }
    else if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        sprite->x -= 40;
        sprite->y += 20;
        sprite->sX = sprite->x << 7;
        sprite->sSpeedX = 0x1400 / sprite->sDuration;
        sprite->sY = sprite->y << 7;
        sprite->sSpeedY = -0xA00 / sprite->sDuration;
    }
    else
    {
        sprite->x += 40;
        sprite->y -= 20;
        sprite->sX = sprite->x << 7;
        sprite->sSpeedX = -0x1400 / sprite->sDuration;
        sprite->sY = sprite->y << 7;
        sprite->sSpeedY = 0xA00 / sprite->sDuration;
        sprite->oam.matrixNum = (ST_OAM_HFLIP | ST_OAM_VFLIP);
    }

    sprite->callback = AnimHornHit_Step;
}

static void AnimHornHit_Step(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x = sprite->sX >> 7;
    sprite->y = sprite->sY >> 7;
    if (--sprite->sDuration == 1)
    {
        sprite->x = sprite->sDestX;
        sprite->y = sprite->sDestY;
    }

    if (sprite->sDuration == 0)
        DestroyAnimSprite(sprite);
}

#undef sDuration
#undef sX
#undef sSpeedX
#undef sY
#undef sSpeedY
#undef sDestX
#undef sDestY

#define sTimer      data[0]
#define sAngle      data[1]
#define sTaskId     data[2]
#define sStepTimer  data[3]
#define sAmplitude  data[4]
#define sAngleSpeed data[5]

#define tSpriteId      data[0]
#define tPalNum        data[1]
#define tActiveSprites data[3]

void AnimTask_DoubleTeam(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u16 clonePaletteStart, battlerPaletteStart;
    s16 cloneSpriteId;
    u16 i;
    task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->tPalNum = AllocSpritePalette(ANIM_TAG_BENT_SPOON);
    clonePaletteStart = OBJ_PLTT_ID(task->tPalNum);
    battlerPaletteStart = OBJ_PLTT_ID2(gSprites[task->tSpriteId].oam.paletteNum);
    for (i = 1; i < 16; i++)
        gPlttBufferUnfaded[clonePaletteStart + i] = gPlttBufferUnfaded[battlerPaletteStart + i];
    BlendPalette(clonePaletteStart, 16, 11, RGB_BLACK);
    task->tActiveSprites = 0;
    for (i = 0; i < 2; i++)
    {
        cloneSpriteId = CloneBattlerSpriteWithBlend(0);
        if (cloneSpriteId < 0)
            break;
        gSprites[cloneSpriteId].oam.paletteNum = task->tPalNum;
        gSprites[cloneSpriteId].sTimer = 0;
        gSprites[cloneSpriteId].sAngle = i * 128;
        gSprites[cloneSpriteId].sTaskId = taskId;
        gSprites[cloneSpriteId].callback = AnimDoubleTeam;
        task->tActiveSprites++;
    }
    task->func = AnimTask_DoubleTeam_Step;
    if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
        ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG1_ON);
    else
        ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);
}

static void AnimTask_DoubleTeam_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    if (!task->tActiveSprites)
    {
        if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
            SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG1_ON);
        else
            SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_BG2_ON);

        FreeSpritePaletteByTag(ANIM_TAG_BENT_SPOON);
        DestroyAnimVisualTask(taskId);
    }
}

static void AnimDoubleTeam(struct Sprite *sprite)
{
    if (++sprite->sStepTimer > 1)
    {
        sprite->sStepTimer = 0;
        sprite->sTimer++;
    }

    if (sprite->sTimer > 64)
    {
        gTasks[sprite->sTaskId].tActiveSprites--;
        DestroySpriteWithActiveSheet(sprite);
    }
    else
    {
        sprite->sAmplitude = gSineTable[sprite->sTimer] / 6;
        sprite->sAngleSpeed = gSineTable[sprite->sTimer] / 13;
        sprite->sAngle = (sprite->sAngle + sprite->sAngleSpeed) & 0xFF;
        sprite->x2 = Sin(sprite->sAngle, sprite->sAmplitude);
    }
}

#undef tSpriteId
#undef tPalNum
#undef tActiveSprites

#undef sTimer
#undef sAngle
#undef sTaskId
#undef sStepTimer
#undef sAmplitude
#undef sAngleSpeed

static void AnimSuperFang(struct Sprite *sprite)
{
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback = RunStoredCallbackWhenAnimEnds;
}

void AnimTask_MusicNotesRainbowBlend(u8 taskId)
{
    u16 i;
    u16 j;
    u16 index;

    index = IndexOfSpritePaletteTag(gParticlesColorBlendTable[0][0]);
    if (index != 0xFF)
    {
        index = OBJ_PLTT_ID(index);
        for (i = 1; i < ARRAY_COUNT(gParticlesColorBlendTable[0]); i++)
            gPlttBufferFaded[index + i] = gParticlesColorBlendTable[0][i];
    }

    for (j = 1; j < ARRAY_COUNT(gParticlesColorBlendTable); j++)
    {
        index = AllocSpritePalette(gParticlesColorBlendTable[j][0]);
        if (index != 0xFF)
        {
            index = OBJ_PLTT_ID(index);
            for (i = 1; i < ARRAY_COUNT(gParticlesColorBlendTable[0]); i++)
                gPlttBufferFaded[index + i] = gParticlesColorBlendTable[j][i];
        }
    }
    DestroyAnimVisualTask(taskId);
}

// clears the rainbow effect for musical notes.
void AnimTask_MusicNotesClearRainbowBlend(u8 taskId)
{
    u16 i;
    for (i = 1; i < ARRAY_COUNT(gParticlesColorBlendTable); i++)
        FreeSpritePaletteByTag(gParticlesColorBlendTable[i][0]);

    DestroyAnimVisualTask(taskId);
}

#define sMoveTimer      data[0]
#define sBlendTableIdx  data[1]
#define sBlendTimer     data[2]
#define sBlendCycleTime data[3]
#define sX              data[4]
#define sY              data[5]
#define sVelocX         data[6]
#define sVelocY         data[7]

static void AnimWavyMusicNotes(struct Sprite *sprite)
{
    CMD_ARGS(animation, blendTableIdx, blendCycleTime);

    u8 index;
    u8 x, y;
    SetSpriteCoordsToAnimAttackerCoords(sprite);
    StartSpriteAnim(sprite, cmd->animation);
    if ((index = IndexOfSpritePaletteTag(gParticlesColorBlendTable[cmd->blendTableIdx][0])) != 0xFF)
        sprite->oam.paletteNum = index;

    sprite->sBlendTableIdx = cmd->blendTableIdx;
    sprite->sBlendTimer = 0;
    sprite->sBlendCycleTime = cmd->blendCycleTime;
    if (IsContest())
    {
        x = 48;
        y = 40;
    }
    else
    {
        x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    }

    sprite->sX = sprite->x << 4;
    sprite->sY = sprite->y << 4;
    AnimWavyMusicNotes_CalcVelocity(x - sprite->x, y - sprite->y, &sprite->sVelocX, &sprite->sVelocY, 40);
    sprite->callback = AnimWavyMusicNotes_Step;
}

static void AnimWavyMusicNotes_CalcVelocity(s16 x, s16 y, s16 *velocX, s16 *velocY, s8 xSpeedFactor)
{
    int x2;
    int time;
    if (x < 0)
        xSpeedFactor = -xSpeedFactor;

    x2 = x * 256;
    time = x2 / xSpeedFactor;
    if (time == 0)
        time = 1;

    *velocX = x2 / time;
    *velocY = (y * 256) / time;
}

static void AnimWavyMusicNotes_Step(struct Sprite *sprite)
{
    s16 y;
    u16 trigIdx;

    sprite->sMoveTimer++;
    trigIdx = (sprite->sMoveTimer * 5) % 256;
    sprite->sX += sprite->sVelocX;
    sprite->sY += sprite->sVelocY;
    sprite->x = sprite->sX >> 4;
    sprite->y = sprite->sY >> 4;
    sprite->y2 = Sin(trigIdx, 15);
    y = sprite->y2 + sprite->y;
    if (sprite->x < -16 || sprite->x > DISPLAY_WIDTH + 16
     || sprite->y < -16 || sprite->y > DISPLAY_HEIGHT - 32)
    {
        DestroySpriteAndMatrix(sprite);
        return;
    }
    if (sprite->sBlendCycleTime)
    {
        if (++sprite->sBlendTimer > sprite->sBlendCycleTime)
        {
            u8 index;

            sprite->sBlendTimer = 0;
            if (++sprite->sBlendTableIdx >= (int)ARRAY_COUNT(gParticlesColorBlendTable))
                sprite->sBlendTableIdx = 0;
            index = IndexOfSpritePaletteTag(gParticlesColorBlendTable[sprite->sBlendTableIdx][0]);
            if (index != 0xFF)
                sprite->oam.paletteNum = index;
        }
    }
}

#undef sMoveTimer
#undef sBlendTableIdx
#undef sBlendTimer
#undef sBlendCycleTime
#undef sX
#undef sY
#undef sVelocX
#undef sVelocY

#define sTimer      data[0]
#define sAngle      data[2]
#define sCircleDone data[3]
#define sX          data[4] // 4 bits of fraction
#define sY          data[5] // 4 bits of fraction
#define sSpeedX     data[6]
#define sSpeedY     data[7]

static void AnimFlyingMusicNotes(struct Sprite *sprite)
{
    CMD_ARGS(animation, x, y);

    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT)
        cmd->x *= -1;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + cmd->x;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    StartSpriteAnim(sprite, cmd->animation);
    sprite->sAngle = 0;
    sprite->sCircleDone = 0;
    sprite->sX = sprite->x << 4;
    sprite->sY = sprite->y << 4;
    sprite->sSpeedX = (cmd->x << 4) / 5;
    sprite->sSpeedY = (cmd->y << 7) / 5;
    sprite->callback = AnimFlyingMusicNotes_Step;
}

static void AnimFlyingMusicNotes_Step(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x = sprite->sX >> 4;
    sprite->y = sprite->sY >> 4;
    if (sprite->sTimer > 5)
    {
        if (sprite->sCircleDone == 0)
        {
            sprite->sAngle = (sprite->sAngle + 16) & 0xFF;
            sprite->x2 = Cos(sprite->sAngle, 18);
            sprite->y2 = Sin(sprite->sAngle, 18);
            if (sprite->sAngle == 0)
                sprite->sCircleDone = 1;
        }
    }
    if (++sprite->sTimer == 48)
        DestroySpriteAndMatrix(sprite);
}

#undef sTimer
#undef sAngle
#undef sCircleDone
#undef sX
#undef sY
#undef sSpeedX
#undef sSpeedY

static void AnimBellyDrumHand(struct Sprite *sprite)
{
    CMD_ARGS(rightHand);

    s16 a;
    if (cmd->rightHand == 1)
    {
        sprite->oam.matrixNum = ST_OAM_HFLIP;
        a = 16;
    }
    else
    {
        a = -16;
    }

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + a;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + 8;
    sprite->sWait_Duration = 8;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sAngle data[5]

void AnimSlowFlyingMusicNotes(struct Sprite *sprite)
{
    CMD_ARGS(right, animation, blendTableIdx, angle);

    s16 xDiff;
    u8 index;
    SetSpriteCoordsToAnimAttackerCoords(sprite);
    sprite->y += 8;
    StartSpriteAnim(sprite, cmd->animation);
    index = IndexOfSpritePaletteTag(gParticlesColorBlendTable[cmd->blendTableIdx][0]);
    if (index != 0xFF)
        sprite->oam.paletteNum = index;
    if (cmd->right == 0)
        xDiff = -32;
    else
        xDiff = 32;
    sprite->sTransl_Duration = 40;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = sprite->x + xDiff;
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = sprite->y - 40;
    InitAnimLinearTranslation(sprite);
    sprite->sAngle = cmd->angle;
    sprite->callback = AnimSlowFlyingMusicNotes_Step;
}

static void AnimSlowFlyingMusicNotes_Step(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite) == 0)
    {
        s16 xDiff;
        xDiff = Sin(sprite->sAngle, 8);
        if (sprite->x2 < 0)
            xDiff = -xDiff;

        sprite->x2 += xDiff;
        sprite->y2 += Sin(sprite->sAngle, 4);
        sprite->sAngle = (sprite->sAngle + 8) & 0xFF;
    }
    else
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sAngle

void SetSpriteNextToMonHead(u8 battler, struct Sprite *sprite)
{
    if (GetBattlerSide(battler) == B_SIDE_PLAYER)
        sprite->x = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_RIGHT) + 8;
    else
        sprite->x = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_LEFT) - 8;

    sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET) - (s16)GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_HEIGHT) / 4;
}

#define sDuration   data[0]
#define sEndAnimNum data[1]

static void AnimThoughtBubble(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, duration);

    u8 animNum;
    u8 battler;
    if (cmd->onTarget == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    SetSpriteNextToMonHead(battler, sprite);
    animNum = (GetBattlerSide(battler) == B_SIDE_PLAYER) ? 0 : 1;
    sprite->sDuration = cmd->duration;
    sprite->sEndAnimNum = animNum + 2;
    StartSpriteAnim(sprite, animNum);
    StoreSpriteCallbackInData6(sprite, AnimThoughtBubble_Step);
    sprite->callback = RunStoredCallbackWhenAnimEnds;
}

static void AnimThoughtBubble_Step(struct Sprite *sprite)
{
    if (--sprite->sDuration == 0)
    {
        StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
        StartSpriteAnim(sprite, sprite->sEndAnimNum);
        sprite->callback = RunStoredCallbackWhenAnimEnds;
    }
}

#undef sDuration
#undef sEndAnimNum

#define sTimer data[0]

static void AnimMetronomeFinger(struct Sprite *sprite)
{
    CMD_ARGS(onTarget);

    u8 battler;
    if (cmd->onTarget == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    SetSpriteNextToMonHead(battler, sprite);
    sprite->sTimer = 0;
    StoreSpriteCallbackInData6(sprite, AnimMetronomeFinger_Step);
    sprite->callback = RunStoredCallbackWhenAffineAnimEnds;
}

static void AnimMetronomeFinger_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer > 16)
    {
        StartSpriteAffineAnim(sprite, 1);
        StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
        sprite->callback = RunStoredCallbackWhenAffineAnimEnds;
    }
}

#undef sTimer

#define sSwings           data[0]
#define sAngle            data[1]
#define sFrontSubpriority data[2]
#define sBackSubpriority  data[3]
#define sTimer            data[4]

static void AnimFollowMeFinger(struct Sprite *sprite)
{
    CMD_ARGS(onTarget);

    u8 battler;
    if (cmd->onTarget == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X);
    sprite->y = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_TOP);
    if (sprite->y <= 9)
        sprite->y = 10;

    sprite->sSwings = 1;
    sprite->sAngle = 0;
    sprite->sFrontSubpriority = sprite->subpriority;
    sprite->sBackSubpriority = sprite->subpriority + 4;
    sprite->sTimer = 0;
    StoreSpriteCallbackInData6(sprite, AnimFollowMeFinger_Step1);
    sprite->callback = RunStoredCallbackWhenAffineAnimEnds;
}

static void AnimFollowMeFinger_Step1(struct Sprite *sprite)
{
    if (++sprite->sTimer > 12)
        sprite->callback = AnimFollowMeFinger_Step2;
}

static void AnimFollowMeFinger_Step2(struct Sprite *sprite)
{
    sprite->sAngle += 4;
    if (sprite->sAngle >= 255)
    {
        if (--sprite->sSwings == 0)
        {
            sprite->x2 = 0;
            sprite->callback = AnimMetronomeFinger_Step;
            return;
        }
        sprite->sAngle &= 0xFF;
    }
    if (sprite->sAngle >= 80)
        sprite->subpriority = sprite->sBackSubpriority;
    if (sprite->sAngle >= 160)
        sprite->subpriority = sprite->sFrontSubpriority;
    sprite->x2 = gSineTable[sprite->sAngle] >> 3;
    sprite->x2 += sprite->x2 >> 1;
}

#undef sSwings
#undef sAngle
#undef sFrontSubpriority
#undef sBackSubpriority
#undef sTimer

#define sEndAnimNum data[0]
#define sTimer      data[1]

static void AnimTauntFinger(struct Sprite *sprite)
{
    CMD_ARGS(onTarget);

    u8 battler;
    if (cmd->onTarget == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    SetSpriteNextToMonHead(battler, sprite);
    if (GetBattlerSide(battler) == B_SIDE_PLAYER)
    {
        StartSpriteAnim(sprite, 0);
        sprite->sEndAnimNum = 2;
    }
    else
    {
        StartSpriteAnim(sprite, 1);
        sprite->sEndAnimNum = 3;
    }

    sprite->callback = AnimTauntFinger_Step1;
}

static void AnimTauntFinger_Step1(struct Sprite *sprite)
{
    if (++sprite->sTimer > 10)
    {
        sprite->sTimer = 0;
        StartSpriteAnim(sprite, sprite->sEndAnimNum);
        StoreSpriteCallbackInData6(sprite, AnimTauntFinger_Step2);
        sprite->callback = RunStoredCallbackWhenAnimEnds;
    }
}

static void AnimTauntFinger_Step2(struct Sprite *sprite)
{
    if (++sprite->sTimer > 5)
        DestroyAnimSprite(sprite);
}

#undef sEndAnimNum
#undef sTimer

static void AnimCirclingFinger(struct Sprite *sprite)
{
    CMD_ARGS(x, y, amplitudeX, amplitudeY, circleSpeed, moveSteps);

    SetSpriteCoordsToAnimAttackerCoords(sprite);
    SetAnimSpriteInitialXOffset(sprite, cmd->x);
    sprite->y += cmd->y;
    sprite->sAmplitudeX = cmd->amplitudeX;
    sprite->sCircleSpeed = cmd->circleSpeed;
    sprite->sMoveSteps = cmd->moveSteps;
    sprite->sAmplitudeY = cmd->amplitudeY;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
    sprite->callback = TranslateSpriteInEllipse;
    sprite->callback(sprite);
}

#undef sAmplitudeX
#undef sCircleSpeed
#undef sMoveSteps
#undef sAmplitudeY

#define sState data[0]
#define sTimer data[1]

static void AnimBouncingMusicNote(struct Sprite *sprite)
{
    CMD_ARGS(onTarget);

    u8 battler;
    if (cmd->onTarget == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    SetSpriteNextToMonHead(battler, sprite);
    sprite->sState = 0;
    sprite->sTimer = 0;
    sprite->callback = AnimBouncingMusicNote_Step;
}

static void AnimBouncingMusicNote_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->y2 -= 3;
        if (++sprite->sTimer == 6)
            sprite->sState++;
        break;
    case 1:
        sprite->y2 += 3;
        if (--sprite->sTimer == 0)
            sprite->sState++;
        break;
    case 2:
        if (++sprite->sTimer == 64)
            DestroyAnimSprite(sprite);
        break;
    }
}

#undef sState
#undef sTimer

#define sDuration    data[0]
#define sShakeX      data[1]
#define sMonSpriteId data[2]

static void AnimVibrateBattlerBack_Step(struct Sprite *sprite)
{
    s16 temp;
    gSprites[sprite->sMonSpriteId].x2 += sprite->sShakeX;
    temp = sprite->sShakeX;
    sprite->sShakeX = -temp;
    if (sprite->sDuration == 0)
    {
        gSprites[sprite->sMonSpriteId].x2 = 0;
        DestroySpriteAndMatrix(sprite);
    }

    sprite->sDuration--;
}

static void AnimVibrateBattlerBack(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, shakeX);

    u8 spriteId;
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    spriteId = gBattlerSpriteIds[gBattleAnimTarget];
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x -= cmd->x;
    else
        sprite->x += cmd->x;

    sprite->y += cmd->y;
    sprite->sDuration = cmd->duration;
    sprite->sShakeX = cmd->shakeX;
    sprite->sMonSpriteId = spriteId;
    sprite->callback = AnimVibrateBattlerBack_Step;
    sprite->invisible = TRUE;
}

#undef sDuration
#undef sShakeX
#undef sMonSpriteId

#define sMoveDuration data[1]
#define sEndDelay     data[5]

static void AnimMovingClamp(struct Sprite *sprite)
{
    CMD_ARGS(x, y, delay, moveDuration, endDelay);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sWait_Duration = cmd->delay;
    sprite->sMoveDuration = cmd->moveDuration;
    sprite->sEndDelay = cmd->endDelay;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, AnimMovingClamp_Step);
}

static void AnimMovingClamp_Step(struct Sprite *sprite)
{
    sprite->sTransl_Duration = sprite->sMoveDuration;
    sprite->sTransl_DestX = sprite->x;
    sprite->sTransl_DestY = sprite->y + 15;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, AnimMovingClamp_End);
}

static void AnimMovingClamp_End(struct Sprite *sprite)
{
    if (sprite->sEndDelay == 0)
        DestroyAnimSprite(sprite);
    else
        sprite->sEndDelay--;
}

#undef sMoveDuration
#undef sEndDelay

#define tRotation data[0]
#define tState    data[1]
#define tTimer    data[3]

// Rotates the attacking mon sprite downwards and then back upwards to its original position.
// No args.
void AnimTask_Withdraw(u8 taskId)
{
    PrepareBattlerSpriteForRotScale(gBattlerSpriteIds[gBattleAnimAttacker], ST_OAM_OBJ_NORMAL);
    gTasks[taskId].func = AnimTask_Withdraw_Step;
}

static void AnimTask_Withdraw_Step(u8 taskId)
{
    u8 spriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    s16 rotation;
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        rotation = -gTasks[taskId].tRotation;
    else
        rotation = gTasks[taskId].tRotation;

    SetSpriteRotScale(spriteId, 0x100, 0x100, rotation);
    if (gTasks[taskId].tState == 0)
    {
        gTasks[taskId].tRotation += 0xB0;
        // this y position update gets overwritten by SetBattlerSpriteYOffsetFromRotation()
        gSprites[spriteId].y2++;
    }
    else if (gTasks[taskId].tState == 1)
    {
        if (++gTasks[taskId].tTimer == 30)
            gTasks[taskId].tState = 2;

        return;
    }
    else
    {
        gTasks[taskId].tRotation -= 0xB0;
        // this y position update gets overwritten by SetBattlerSpriteYOffsetFromRotation()
        gSprites[spriteId].y2--;
    }

    SetBattlerSpriteYOffsetFromRotation(spriteId);
    if (gTasks[taskId].tRotation == 0xF20 || gTasks[taskId].tRotation == 0)
    {
        if (gTasks[taskId].tState == 2)
        {
            ResetSpriteRotScale(spriteId);
            DestroyAnimVisualTask(taskId);
        }
        else
        {
            gTasks[taskId].tState++;
        }
    }
}

#undef tRotation
#undef tState
#undef tTimer

// Animates a "zap of energy" used in KINESIS.
// arg 0: x pixel offset
// arg 1: y pixel offset
// arg 2: vertical flip
static void AnimKinesisZapEnergy(struct Sprite *sprite)
{
    CMD_ARGS(x, y, vFlip);

    SetSpriteCoordsToAnimAttackerCoords(sprite);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x -= cmd->x;
    else
        sprite->x += cmd->x;

    sprite->y += cmd->y;
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        sprite->hFlip = 1;
        if (cmd->vFlip)
            sprite->vFlip = 1;
    }
    else
    {
        if (cmd->vFlip)
            sprite->vFlip = 1;
    }

    sprite->callback = RunStoredCallbackWhenAnimEnds;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

// Animates a sword that rises into the air after a brief pause.
// arg 0: x pixel offset
// arg 1: y pixel offset
static void AnimSwordsDanceBlade(struct Sprite *sprite)
{
    InitSpritePosToAnimAttacker(sprite, FALSE);
    sprite->callback = RunStoredCallbackWhenAffineAnimEnds;
    StoreSpriteCallbackInData6(sprite, AnimSwordsDanceBlade_Step);
}

static void AnimSwordsDanceBlade_Step(struct Sprite *sprite)
{
    sprite->sTransl_Duration = 6;
    sprite->sTransl_DestX = sprite->x;
    sprite->sTransl_DestY = sprite->y - 32;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

// Moves a projectile towards the target mon. The sprite is rotated to be pointing
// in the same direction it's moving.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: target x pixel offset
// arg 3: target y pixel offset
// arg 4: duration
static void AnimSonicBoomProjectile(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration);

    s16 targetXPos;
    s16 targetYPos;
    u16 rotation;

    if (IsContest())
    {
        cmd->targetX = -cmd->targetX;
    }
    else if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        cmd->targetX = -cmd->targetX;
        cmd->y = -cmd->y;
        cmd->targetY = -cmd->targetY;
    }

    InitSpritePosToAnimAttacker(sprite, TRUE);
    targetXPos = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->targetX;
    targetYPos = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    rotation = ArcTan2Neg(targetXPos - sprite->x, targetYPos - sprite->y);
    rotation -= 0x1000;
    if (IsContest())
        rotation -= 0x6000;

    TrySetSpriteRotScale(sprite, FALSE, 0x100, 0x100, rotation);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = targetXPos;
    sprite->sTransl_DestY = targetYPos;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sTimer  data[0]
#define sX      data[1] // 8 bits of fraction
#define sY      data[2] // 8 bits of fraction
#define sAccelX data[3]
#define sAccelY data[4]
#define sSpeedX data[5]
#define sSpeedY data[6]
#define sTaskId data[7]

#define tTimer          data[0]
#define tNumProjectiles data[1]
#define tSubpriority    data[2]
#define tDelay          data[3]
#define tFlipMode       data[4]
#define tDuration       data[5]
#define tHalfDuration   data[6]
#define tSpeedX         data[7]
#define tSpeedY         data[8]
#define tAttackerX      data[9]
#define tAttackerY      data[10]
#define tTargetX        data[11]
#define tTargetY        data[12]

static void AnimAirWaveProjectile_Step2(struct Sprite *sprite)
{
    if (sprite->sTimer-- <= 0)
    {
        gTasks[sprite->sTaskId].tNumProjectiles--;
        DestroySprite(sprite);
    }
}

static void AnimAirWaveProjectile_Step1(struct Sprite *sprite)
{
    struct Task *task = &gTasks[sprite->sTaskId];
    if (sprite->sTimer > task->tDuration)
    {
        sprite->sSpeedX += sprite->sAccelX;
        sprite->sSpeedY += sprite->sAccelY;
    }
    else
    {
        sprite->sSpeedX -= sprite->sAccelX;
        sprite->sSpeedY -= sprite->sAccelY;
    }

    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    if (1 & task->tSpeedX)
        sprite->x2 = ((u16)sprite->sX >> 8) * -1;
    else
        sprite->x2 = (u16)sprite->sX >> 8;

    if (1 & task->tSpeedY)
        sprite->y2 = ((u16)sprite->sY >> 8) * -1;
    else
        sprite->y2 = (u16)sprite->sY >> 8;

    if (sprite->sTimer-- <= 0)
    {
        sprite->sTimer = 30;
        sprite->callback = AnimAirWaveProjectile_Step2;
    }
}

static void AnimAirWaveProjectile(struct Sprite *sprite)
{
    s16 a;
    s16 b;
    s16 c;

    struct Task *task = &gTasks[sprite->sTaskId];
    sprite->sX += (-2 & task->tSpeedX);
    sprite->sY += (-2 & task->tSpeedY);
    if (task->tSpeedX & 1)
        sprite->x2 = ((u16)sprite->sX >> 8) * -1;
    else
        sprite->x2 = (u16)sprite->sX >> 8;

    if (task->tSpeedY & 1)
        sprite->y2 = ((u16)sprite->sY >> 8) * -1;
    else
        sprite->y2 = ((u16)sprite->sY >> 8);

    if (sprite->sTimer-- <= 0)
    {
        sprite->sTimer = 8;
        task->tDuration = 4;
        a = MathUtil_Inv16(Q_8_8(16));
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->y2 = 0;
        sprite->x2 = 0;
        if (task->tTargetX >= sprite->x)
            b = (task->tTargetX - sprite->x) << 8;
        else
            b = (sprite->x - task->tTargetX) << 8;

        if (task->tTargetY >= sprite->y)
            c = (task->tTargetY - sprite->y) << 8;
        else
            c = (sprite->y - task->tTargetY) << 8;

        sprite->sY = 0;
        sprite->sX = 0;
        sprite->sSpeedY = 0;
        sprite->sSpeedX = 0;
        sprite->sAccelX = MathUtil_Mul16(MathUtil_Mul16(b, a), MathUtil_Inv16(Q_8_8(1.75)));
        sprite->sAccelY = MathUtil_Mul16(MathUtil_Mul16(c, a), MathUtil_Inv16(Q_8_8(1.75)));
        sprite->callback = AnimAirWaveProjectile_Step1;
    }
}

static void AirCutterProjectileStep2(u8 taskId)
{
    if (gTasks[taskId].tNumProjectiles == 0)
        DestroyAnimVisualTask(taskId);
}

static void AirCutterProjectileStep1(u8 taskId)
{
    if (gTasks[taskId].tTimer-- <= 0)
    {
        u8 spriteId;
        struct Sprite *sprite;
        spriteId = CreateSprite(&gAirWaveProjectileSpriteTemplate, gTasks[taskId].tAttackerX, gTasks[taskId].tAttackerY, gTasks[taskId].tSubpriority - gTasks[taskId].tNumProjectiles);
        sprite = &gSprites[spriteId];
        switch (gTasks[taskId].tFlipMode)
        {
        case 1:
            sprite->oam.matrixNum |= (ST_OAM_HFLIP | ST_OAM_VFLIP);
            break;
        case 2:
            sprite->oam.matrixNum = ST_OAM_HFLIP;
            break;
        }

        sprite->sTimer = gTasks[taskId].tDuration - gTasks[taskId].tHalfDuration;
        sprite->sTaskId = taskId;
        gTasks[taskId].data[gTasks[taskId].tNumProjectiles + 13] = spriteId;
        gTasks[taskId].tTimer = gTasks[taskId].tDelay;
        gTasks[taskId].tNumProjectiles++;
        PlaySE12WithPanning(SE_M_BLIZZARD2, BattleAnimAdjustPanning(SOUND_PAN_ATTACKER + 1));
        if (gTasks[taskId].tNumProjectiles > 2)
            gTasks[taskId].func = AirCutterProjectileStep2;
    }
}

#undef sTimer
#undef sX
#undef sY
#undef sAccelX
#undef sAccelY
#undef sSpeedX
#undef sSpeedY
#undef sTaskId

void AnimTask_AirCutterProjectile(u8 taskId)
{
    CMD_ARGS(x, y, speed, delay, subpriority);

    s16 attackerY = 0;
    s16 attackerX = 0;
    s16 targetX = 0;
    s16 targetY = 0;
    s16 xDiff;

    if (IsContest())
    {
        gTasks[taskId].tFlipMode = 2;
        cmd->x = -cmd->x;
        if (cmd->speed & 1)
            cmd->speed &= ~1;
        else
            cmd->speed |= 1;
    }
    else
    {
        if (GET_BATTLER_SIDE2(gBattleAnimTarget) == B_SIDE_PLAYER)
        {
            gTasks[taskId].tFlipMode = 1;
            cmd->x = -cmd->x;
            cmd->y = -cmd->y;
            if (cmd->speed & 1)
                cmd->speed &= ~1;
            else
                cmd->speed |= 1;
        }
    }

    attackerX = gTasks[taskId].tAttackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
    attackerY = gTasks[taskId].tAttackerY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
    if ((gBattleTypeFlags & BATTLE_TYPE_DOUBLE)
        && IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimTarget)))
    {
        SetAverageBattlerPositions(gBattleAnimTarget, FALSE, &targetX, &targetY);
    }
    else
    {
        targetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        targetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
    }

    targetX = gTasks[taskId].tTargetX = targetX + cmd->x;
    targetY = gTasks[taskId].tTargetY = targetY + cmd->y;
    if (targetX >= attackerX)
        xDiff = targetX - attackerX;
    else
        xDiff = attackerX - targetX;

    gTasks[taskId].tDuration = MathUtil_Mul16(xDiff, MathUtil_Inv16(cmd->speed & ~1));
    gTasks[taskId].tHalfDuration = MathUtil_Mul16(gTasks[taskId].tDuration, Q_8_8(0.5));
    gTasks[taskId].tSpeedX = cmd->speed;
    if (targetY >= attackerY)
    {
        gTasks[taskId].tSpeedY = MathUtil_Mul16(targetY - attackerY, MathUtil_Inv16(gTasks[taskId].tDuration)) & ~1;
    }
    else
    {
        gTasks[taskId].tSpeedY = MathUtil_Mul16(attackerY - targetY, MathUtil_Inv16(gTasks[taskId].tDuration)) | 1;
    }

    gTasks[taskId].tDelay = cmd->delay;
    if (cmd->subpriority & 0x80)
    {
        cmd->subpriority ^= 0x80;
        if (cmd->subpriority >= 64)
        {
            u16 subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) + (cmd->subpriority - 64);
            gTasks[taskId].tSubpriority = subpriority;
        }
        else
        {
            u16 subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) - cmd->subpriority;
            gTasks[taskId].tSubpriority = subpriority;
        }
    }
    else
    {
        if (cmd->subpriority >= 64)
        {
            u16 subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) + (cmd->subpriority - 64);
            gTasks[taskId].tSubpriority = subpriority;
        }
        else
        {
            u16 subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) - cmd->subpriority;
            gTasks[taskId].tSubpriority = subpriority;
        }
    }

    if (gTasks[taskId].tSubpriority < 3)
        gTasks[taskId].tSubpriority = 3;

    gTasks[taskId].func = AirCutterProjectileStep1;
}

#undef tTimer
#undef tNumProjectiles
#undef tSubpriority
#undef tDelay
#undef tFlipMode
#undef tDuration
#undef tHalfDuration
#undef tSpeedX
#undef tSpeedY
#undef tAttackerX
#undef tAttackerY
#undef tTargetX
#undef tTargetY

#define sPaletteOffset data[0]
#define sShiftTimer    data[1]
#define sShiftCount    data[2]

static void AnimVoidLines(struct Sprite *sprite)
{
    InitSpritePosToAnimAttacker(sprite, FALSE);
    sprite->sPaletteOffset = OBJ_PLTT_ID(IndexOfSpritePaletteTag(sVoidLinesSpriteTemplate.paletteTag));
    sprite->callback = AnimVoidLines_Step;
}

static void AnimVoidLines_Step(struct Sprite *sprite)
{
    u16 id, val;
    int i;

    if (++sprite->sShiftTimer == 2)
    {
        sprite->sShiftTimer = 0;
        id = sprite->sPaletteOffset;
        val = gPlttBufferFaded[8 + id];
        for (i = 8; i < 16; i++)
            gPlttBufferFaded[i + id] = gPlttBufferFaded[i + id + 1];

        gPlttBufferFaded[id + 15] = val;

        if (++sprite->sShiftCount == 24)
            DestroyAnimSprite(sprite);
    }
}

#undef sPaletteOffset
#undef sShiftTimer
#undef sShiftCount

static void AnimCoinThrow(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, speed);

    s16 targetX;
    s16 targetY;
    u16 rotation;

    InitSpritePosToAnimAttacker(sprite, TRUE);
    targetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    targetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;

    targetX += cmd->targetX;
    rotation = ArcTan2Neg(targetX - sprite->x, targetY - sprite->y);
    rotation -= 0x4000;
    TrySetSpriteRotScale(sprite, FALSE, 0x100, 0x100, rotation);
    sprite->sTransl_Speed = cmd->speed;
    sprite->sTransl_DestX = targetX;
    sprite->sTransl_DestY = targetY;
    sprite->callback = InitAnimLinearTranslationWithSpeedAndPos;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sX           data[0] // 8 bits of fraction
#define sAngle       data[1]
#define sAmplitude   data[2]
#define sBounceCount data[3]

static void AnimFallingCoin(struct Sprite *sprite)
{
    sprite->sAmplitude = -16;
    sprite->y += 8;
    sprite->callback = AnimFallingCoin_Step;
}

static void AnimFallingCoin_Step(struct Sprite *sprite)
{
    sprite->sX += 0x80;
    sprite->x2 = sprite->sX >> 8;
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        sprite->x2 = -sprite->x2;

    sprite->y2 = Sin(sprite->sAngle, sprite->sAmplitude);
    sprite->sAngle += 5;
    if (sprite->sAngle > 126)
    {
        sprite->sAngle = 0;
        sprite->sAmplitude /= 2;
        if (++sprite->sBounceCount == 2)
            DestroyAnimSprite(sprite);
    }
}

#undef sX
#undef sAngle
#undef sAmplitude
#undef sBounceCount

static void AnimBulletSeed(struct Sprite *sprite)
{
    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sTransl_Duration = 20;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->callback = StartAnimLinearTranslation;
    sprite->affineAnimPaused = 1;
    StoreSpriteCallbackInData6(sprite, AnimBulletSeed_Step1);
}

#define sX           data[0] // 8 bits of fraction
#define sAngle       data[1]
#define sBounceCount data[3]
#define sAmplitude   data[6]
#define sSpeedX      data[7] // 8 bits of fraction, bit 0 set if moving left

static void AnimBulletSeed_Step1(struct Sprite *sprite)
{
    int i;
    u16 rand;
    s16 *ptr;
    PlaySE12WithPanning(SE_M_HORN_ATTACK, BattleAnimAdjustPanning(SOUND_PAN_TARGET));
    sprite->x += sprite->x2;
    sprite->y += sprite->y2;
    sprite->y2 = 0;
    sprite->x2 = 0;
    ptr = &sprite->data[7];
    for (i = 0; i < 8; i++)
        ptr[i - 7] = 0;

    rand = Random2();
    sprite->sAmplitude = 0xFFF4 - (rand & 7);
    rand = Random2();
    sprite->sSpeedX = (rand % 0xA0) + 0xA0;
    sprite->callback = AnimBulletSeed_Step2;
    sprite->affineAnimPaused = 0;
}

static void AnimBulletSeed_Step2(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->x2 = sprite->sX >> 8;
    if (sprite->sSpeedX & 1)
        sprite->x2 = -sprite->x2;

    sprite->y2 = Sin(sprite->sAngle, sprite->sAmplitude);
    sprite->sAngle += 8;
    if (sprite->sAngle > 126)
    {
        sprite->sAngle = 0;
        sprite->data[2] /= 2;
        if (++sprite->sBounceCount == 1)
            DestroyAnimSprite(sprite);
    }
}

#undef sX
#undef sAngle
#undef sBounceCount
#undef sAmplitude
#undef sSpeedX

// Moves a tornado in a circlular motion.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: wave amplitude
// arg 3: unused
// arg 4: initial wave offset
// arg 5: wave period (higher means faster wave)
// arg 6: duration
static void AnimRazorWindTornado(struct Sprite *sprite)
{
    CMD_ARGS(x, y, amplitude, unused3, angle, speed, duration);

    InitSpritePosToAnimAttacker(sprite, FALSE);
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        sprite->y += 16;

    sprite->sCircle_Pos = cmd->angle;
    sprite->sCircle_Amplitude = cmd->amplitude;
    sprite->sCircle_Speed = cmd->speed;
    sprite->sCircle_Duration = cmd->duration;
    sprite->data[4] = cmd->unused3;
    sprite->callback = TranslateSpriteInCircle;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback(sprite);
}

// Animates a single pincer line that extends towards the center of the target mon.
// arg 0: invert
static void AnimViceGripPincer(struct Sprite *sprite)
{
    CMD_ARGS(invert);

    s16 startXOffset = 32;
    s16 startYOffset = -32;
    s16 endXOffset = 16;
    s16 endYOffset = -16;
    if (cmd->invert)
    {
        startXOffset = -32;
        startYOffset = 32;
        endXOffset = -16;
        endYOffset = 16;
        StartSpriteAnim(sprite, 1);
    }

    sprite->x += startXOffset;
    sprite->y += startYOffset;
    sprite->sTransl_Duration = 6;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + endXOffset;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + endYOffset;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, AnimViceGripPincer_Step);
}

static void AnimViceGripPincer_Step(struct Sprite *sprite)
{
    if (sprite->animEnded)
        DestroyAnimSprite(sprite);
}

#define sShakeFlip     data[3]
#define sShakeTimer    data[4]
#define sAnimNum       data[5]
#define sSavedDuration data[6]

// Animates a single pincer line that extends towards the center of the target mon, and then back out.
// arg 0: animation id
static void AnimGuillotinePincer(struct Sprite *sprite)
{
    CMD_ARGS(animation);

    s16 startXOffset = 32;
    s16 startYOffset = -32;
    s16 endXOffset = 16;
    s16 endYOffset = -16;
    if (cmd->animation)
    {
        startXOffset = -32;
        startYOffset = 32;
        endXOffset = -16;
        endYOffset = 16;
        StartSpriteAnim(sprite, cmd->animation);
    }

    sprite->x += startXOffset;
    sprite->y += startYOffset;
    sprite->sTransl_Duration = 6;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + endXOffset;
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + endYOffset;
    InitAnimLinearTranslation(sprite);
    sprite->sAnimNum = cmd->animation;
    sprite->sSavedDuration = sprite->sTransl_Duration;
    sprite->callback = AnimGuillotinePincer_Step1;
}

static void AnimGuillotinePincer_Step1(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite) && sprite->animEnded)
    {
        SeekSpriteAnim(sprite, 0);
        sprite->animPaused = 1;
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->x2 = 2;
        sprite->y2 = -2;
        sprite->sTransl_Duration = sprite->sSavedDuration;
        sprite->sTransl_StepX ^= 1;
        sprite->sTransl_StepY ^= 1;
        sprite->sShakeTimer = 0;
        sprite->sShakeFlip = 0;
        sprite->callback = AnimGuillotinePincer_Step2;
    }
}

static void AnimGuillotinePincer_Step2(struct Sprite *sprite)
{
    if (sprite->sShakeFlip)
    {
        sprite->x2 = -sprite->x2;
        sprite->y2 = -sprite->y2;
    }

    sprite->sShakeFlip ^= 1;
    if (++sprite->sShakeTimer == 51)
    {
        sprite->y2 = 0;
        sprite->x2 = 0;
        sprite->sTransl_Y = 0;
        sprite->sTransl_X = 0;
        sprite->animPaused = 0;
        StartSpriteAnim(sprite, sprite->sAnimNum ^ 1);
        sprite->callback = AnimGuillotinePincer_Step3;
    }
}

#undef sShakeFlip
#undef sShakeTimer
#undef sAnimNum
#undef sSavedDuration

static void AnimGuillotinePincer_Step3(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
        DestroyAnimSprite(sprite);
}

#define tTimer data[0]

// Scales up the target mon sprite, and sets the palette to grayscale.
// Used in MOVE_DISABLE.
// No args.
void AnimTask_GrowAndGrayscale(u8 taskId)
{
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
    PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_BLEND);
    SetSpriteRotScale(spriteId, 0xD0, 0xD0, 0);
    SetGrayscaleOrOriginalPalette(gSprites[spriteId].oam.paletteNum + 16, FALSE);
    gTasks[taskId].tTimer = 80;
    gTasks[taskId].func = AnimTask_GrowAndGrayscale_Step;
}

static void AnimTask_GrowAndGrayscale_Step(u8 taskId)
{
    if (--gTasks[taskId].tTimer == -1)
    {
        u8 spriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
        ResetSpriteRotScale(spriteId);
        SetGrayscaleOrOriginalPalette(gSprites[spriteId].oam.paletteNum + 16, TRUE);
        DestroyAnimVisualTask(taskId);
    }
}

#undef tTimer

#define tSpriteId      data[0]
#define tState         data[1]
#define tTimer         data[2]
#define tNumClones     data[3]
#define tScale         data[4]
#define tCycle         data[5]
#define tActiveSprites data[6]
#define tSubpriority   data[7]

// Shrinks and grows the attacking mon several times. Also creates transparent versions of the
// mon's sprite while it is shrinking.
// No args.
void AnimTask_Minimize(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->tSpriteId = spriteId;
    PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_NORMAL);
    task->tState = 0;
    task->tTimer = 0;
    task->tNumClones = 0;
    task->tScale = 0x100;
    task->tCycle = 0;
    task->tActiveSprites = 0;
    task->tSubpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker);
    task->func = AnimTask_Minimize_Step;
}

static void AnimTask_Minimize_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        if (task->tTimer == 0 || task->tTimer == 3 || task->tTimer == 6)
            CreateMinimizeSprite(task, taskId);
        task->tTimer++;
        task->tScale += 0x28;
        SetSpriteRotScale(task->tSpriteId, task->tScale, task->tScale, 0);
        SetBattlerSpriteYOffsetFromYScale(task->tSpriteId);
        if (task->tTimer == 32)
        {
            task->tCycle++;
            task->tState++;
        }
        break;
    case 1:
        if (task->tActiveSprites == 0)
        {
            if (task->tCycle == 3)
            {
                task->tTimer = 0;
                task->tState = 3;
            }
            else
            {
                task->tTimer = 0;
                task->tNumClones = 0;
                task->tScale = 0x100;
                SetSpriteRotScale(task->tSpriteId, task->tScale, task->tScale, 0);
                SetBattlerSpriteYOffsetFromYScale(task->tSpriteId);
                task->tState = 2;
            }
        }
        break;
    case 2:
        task->tState = 0;
        break;
    case 3:
        if (++task->tTimer > 32)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 4:
        task->tTimer += 2;
        task->tScale -= 0x50;
        SetSpriteRotScale(task->tSpriteId, task->tScale, task->tScale, 0);
        SetBattlerSpriteYOffsetFromYScale(task->tSpriteId);
        if (task->tTimer == 32)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 5:
        ResetSpriteRotScale(task->tSpriteId);
        gSprites[task->data[15]].y2 = 0;
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#define sDuration  data[0]
#define sTaskId    data[1]
#define sCountSlot data[2] // Task data slot counting the active sprites

static void CreateMinimizeSprite(struct Task *task, u8 taskId)
{
    s16 matrixNum;
    s16 spriteId = CloneBattlerSpriteWithBlend(ANIM_ATTACKER);
    if (spriteId < 0)
        return;
    matrixNum = AllocOamMatrix();
    if (matrixNum == 0xFF)
    {
        DestroySpriteWithActiveSheet(&gSprites[spriteId]);
        return;
    }
    gSprites[spriteId].oam.objMode = ST_OAM_OBJ_BLEND;
    gSprites[spriteId].oam.affineMode = ST_OAM_AFFINE_DOUBLE;
    gSprites[spriteId].affineAnimPaused = TRUE;
    gSprites[spriteId].oam.matrixNum = matrixNum;
    gSprites[spriteId].subpriority = task->tSubpriority - task->tNumClones;
    task->tNumClones++;
    task->tActiveSprites++;
    gSprites[spriteId].sDuration = 16;
    gSprites[spriteId].sTaskId = taskId;
    gSprites[spriteId].sCountSlot = 6;
    gSprites[spriteId].callback = ClonedMinizeSprite_Step;
    SetSpriteRotScale(spriteId, task->tScale, task->tScale, 0);
    gSprites[spriteId].oam.affineMode = ST_OAM_AFFINE_NORMAL;
    CalcCenterToCornerVec(&gSprites[spriteId], gSprites[spriteId].oam.shape, gSprites[spriteId].oam.size, gSprites[spriteId].oam.affineMode);
}

#undef tSpriteId
#undef tState
#undef tTimer
#undef tNumClones
#undef tScale
#undef tCycle
#undef tActiveSprites
#undef tSubpriority

static void ClonedMinizeSprite_Step(struct Sprite *sprite)
{
    if (--sprite->sDuration == 0)
    {
        gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
        FreeOamMatrix(sprite->oam.matrixNum);
        DestroySpriteWithActiveSheet(sprite);
    }
}

#undef sDuration
#undef sTaskId
#undef sCountSlot

#define tSpriteId data[0]
#define tState    data[1]
#define tNumHops  data[2]
#define tTimer    data[3]
#define tSpeedY   data[4]

// Task to facilitate expanding and hopping effect seen in Splash.
// arg 0: anim battler
// arg 1: num hops
void AnimTask_Splash(u8 taskId)
{
    CMD_ARGS(battler, numHops);

    struct Task *task = &gTasks[taskId];
    if (cmd->numHops == 0)
    {
        DestroyAnimVisualTask(taskId);
    }
    else
    {
        u8 spriteId = GetAnimBattlerSpriteId(cmd->battler);
        task->tSpriteId = spriteId;
        task->tState = 0;
        task->tNumHops = cmd->numHops;
        task->tTimer = 0;
        task->tSpeedY = 0;
        PrepareAffineAnimInTaskData(task, spriteId, gSplashEffectAffineAnimCmds);
        task->func = AnimTask_Splash_Step;
    }
}

static void AnimTask_Splash_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        RunAffineAnimFromTaskData(task);
        task->tSpeedY += 3;
        gSprites[task->tSpriteId].y2 += task->tSpeedY;
        if (++task->tTimer > 7)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 1:
        RunAffineAnimFromTaskData(task);
        gSprites[task->tSpriteId].y2 += task->tSpeedY;
        if (++task->tTimer > 7)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 2:
        if (task->tSpeedY != 0)
        {
            gSprites[task->tSpriteId].y2 -= 2;
            task->tSpeedY -= 2;
        }
        else
        {
            task->tState++;
        }
        break;
    case 3:
        if (!RunAffineAnimFromTaskData(task))
        {
            if (--task->tNumHops == 0)
            {
                gSprites[task->tSpriteId].y2 = 0;
                DestroyAnimVisualTask(taskId);
            }
            else
            {
                PrepareAffineAnimInTaskData(task, task->tSpriteId, gSplashEffectAffineAnimCmds);
                task->tState = 0;
            }
        }
        break;
    }
}

#undef tSpriteId
#undef tState
#undef tNumHops
#undef tTimer
#undef tSpeedY

// Grows, pauses, then shrinks the attacking mon.
// Used by MOVE_SWAGGER and MOVE_BULK_UP
// No args.
void AnimTask_GrowAndShrink(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    PrepareAffineAnimInTaskData(task, spriteId, gGrowAndShrinkAffineAnimCmds);
    task->func = AnimTask_GrowAndShrink_Step;
}

static void AnimTask_GrowAndShrink_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    if (!RunAffineAnimFromTaskData(task))
        DestroyAnimVisualTask(taskId);
}

// Animates a little puff of the mon's breath.
// Used by MOVE_SWAGGER and MOVE_BULK_UP
// No args.
static void AnimBreathPuff(struct Sprite *sprite)
{
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        StartSpriteAnim(sprite, 0);
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + 32;
        sprite->sLinear_SpeedX = 64;
    }
    else
    {
        StartSpriteAnim(sprite, 1);
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) - 32;
        sprite->sLinear_SpeedX = -64;
    }

    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sLinear_Steps = 52;
    sprite->sLinear_SpeedY = 0;
    sprite->sLinear_X = 0;
    sprite->sLinear_Y = 0;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback = TranslateSpriteLinearFixedPoint;
}

// Animates an "angry" mark above a mon's head.
// arg 0: target mon (0 = attacker, 1 = target)
// arg 1: x pixel offset
// arg 2: y pixel offset
static void AnimAngerMark(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, x, y);

    u8 battler;
    if (!cmd->onTarget)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    if (GetBattlerSide(battler) == B_SIDE_OPPONENT)
        cmd->x *= -1;

    sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2) + cmd->x;
    sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    if (sprite->y < 8)
        sprite->y = 8;

    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
    sprite->callback = RunStoredCallbackWhenAffineAnimEnds;
}

#define tSpriteId data[0]
#define tUnused   data[1]

// left/right movements
void AnimTask_ThrashMoveMonHorizontal(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->tSpriteId = spriteId;
    task->tUnused = 0;
    PrepareAffineAnimInTaskData(task, spriteId, gThrashMoveMonAffineAnimCmds);
    task->func = AnimTask_ThrashMoveMonHorizontal_Step;
}

#undef tSpriteId
#undef tUnused

static void AnimTask_ThrashMoveMonHorizontal_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    if (!RunAffineAnimFromTaskData(task))
        DestroyAnimVisualTask(taskId);
}

#define tSpriteId data[0]
#define tState    data[1]
#define tSpeedX   data[2]
#define tTimer    data[3]
#define tNumLoops data[4]
#define tInitialX data[5]
#define tInitialY data[6]
#define tBobTimer data[7]
#define tBobCount data[8]
#define tBobSpeed data[9]

// up/down movements
void AnimTask_ThrashMoveMonVertical(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->tState = 0;
    task->tSpeedX = 4;
    task->tTimer = 7;
    task->tNumLoops = 3;
    task->tInitialX = gSprites[task->tSpriteId].x;
    task->tInitialY = gSprites[task->tSpriteId].y;
    task->tBobTimer = 0;
    task->tBobCount = 0;
    task->tBobSpeed = 2;
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT)
        task->tSpeedX *= -1;

    task->func = AnimTask_ThrashMoveMonVertical_Step;
}

static void AnimTask_ThrashMoveMonVertical_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    if (++task->tBobTimer > 2)
    {
        task->tBobTimer = 0;
        task->tBobCount++;
        if (task->tBobCount & 1)
            gSprites[task->tSpriteId].y += task->tBobSpeed;
        else
            gSprites[task->tSpriteId].y -= task->tBobSpeed;
    }
    switch (task->tState)
    {
    case 0:
        gSprites[task->tSpriteId].x += task->tSpeedX;
        if (--task->tTimer == 0)
        {
            task->tTimer = 14;
            task->tState = 1;
        }
        break;
    case 1:
        gSprites[task->tSpriteId].x -= task->tSpeedX;
        if (--task->tTimer == 0)
        {
            task->tTimer = 7;
            task->tState = 2;
        }
        break;
    case 2:
        gSprites[task->tSpriteId].x += task->tSpeedX;
        if (--task->tTimer == 0)
        {
            if (--task->tNumLoops != 0)
            {
                task->tTimer = 7;
                task->tState = 0;
            }
            else
            {
                if ((task->tBobCount & 1) != 0)
                    gSprites[task->tSpriteId].y -= task->tBobSpeed;

                DestroyAnimVisualTask(taskId);
            }
        }
        break;
    }
}

#undef tSpriteId
#undef tState
#undef tSpeedX
#undef tTimer
#undef tNumLoops
#undef tInitialX
#undef tInitialY
#undef tBobTimer
#undef tBobCount
#undef tBobSpeed

#define tBottom    data[0]
#define tTimer     data[1]
#define tPhase     data[2]
#define tLineCount data[3]
#define tState     data[4]
#define tScanline  data[5]
#define tBgX       data[6]
#define tHeight    data[15]

void AnimTask_SketchDrawMon(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    struct ScanlineEffectParams params;

    s16 i;
    task->tBottom = GetBattlerYCoordWithElevation(gBattleAnimTarget) + 32;
    task->tTimer = 4;
    task->tPhase = 0;
    task->tLineCount = 0;
    task->tState = 0;
    task->tScanline = 0;
    task->tHeight = GetBattlerSpriteCoordAttr(gBattleAnimTarget, BATTLER_COORD_ATTR_HEIGHT);

    if (GetBattlerSpriteBGPriorityRank(gBattleAnimTarget) == 1)
    {
        task->tBgX = gBattle_BG1_X;
        params.dmaDest = &REG_BG1HOFS;
    }
    else
    {
        task->tBgX = gBattle_BG2_X;
        params.dmaDest = &REG_BG2HOFS;
    }

    for (i = task->tBottom - 0x40; i <= task->tBottom; i++)
    {
        if (i >= 0)
        {
            gScanlineEffectRegBuffers[0][i] = task->tBgX + 0xF0;
            gScanlineEffectRegBuffers[1][i] = task->tBgX + 0xF0;
        }
    }

    params.dmaControl = SCANLINE_EFFECT_DMACNT_16BIT;
    params.initState = 1;
    params.unused9 = 0;
    ScanlineEffect_SetParams(params);
    task->func = AnimTask_SketchDrawMon_Step;
}

static void AnimTask_SketchDrawMon_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (++task->tScanline > 20)
            task->tState++;
        break;
    case 1:
        if (++task->tTimer > 3)
        {
            task->tTimer = 0;
            task->tPhase = task->tLineCount & 3;
            task->tScanline = task->tBottom - task->tLineCount;
            switch (task->tPhase)
            {
            case 0:
                break;
            case 1:
                task->tScanline -= 2;
                break;
            case 2:
                task->tScanline += 1;
                break;
            case 3:
                task->tScanline += 1;
                break;
            }

            if (task->tScanline >= 0)
            {
                gScanlineEffectRegBuffers[0][task->tScanline] = task->tBgX;
                gScanlineEffectRegBuffers[1][task->tScanline] = task->tBgX;
            }

            if (++task->tLineCount >= task->tHeight)
            {
                gScanlineEffect.state = 3;
                DestroyAnimVisualTask(taskId);
            }
        }
        break;
    }
}

#undef tBottom
#undef tTimer
#undef tPhase
#undef tLineCount
#undef tState
#undef tScanline
#undef tBgX
#undef tHeight

#define sState       data[0]
#define sTimer       data[1]
#define sCount       data[2] // Flicker timer, or pixels drawn
#define sWobbleSpeed data[3]
#define sWobbleX     data[4]
#define sHeight      data[5]
#define sPan         data[6]

static void AnimPencil(struct Sprite *sprite)
{
    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X) - 16;
    sprite->y = GetBattlerYCoordWithElevation(gBattleAnimTarget) + 16;
    sprite->sState = 0;
    sprite->sTimer = 0;
    sprite->sCount = 0;
    sprite->sWobbleSpeed = 16;
    sprite->sWobbleX = 0;
    sprite->sHeight = GetBattlerSpriteCoordAttr(gBattleAnimTarget, BATTLER_COORD_ATTR_HEIGHT) + 2;
    sprite->sPan = BattleAnimAdjustPanning(SOUND_PAN_TARGET);
    sprite->callback = AnimPencil_Step;
}

static void AnimPencil_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (++sprite->sCount > 1)
        {
            sprite->sCount = 0;
            sprite->invisible = !sprite->invisible;
        }
        if (++sprite->sTimer > 16)
        {
            sprite->invisible = FALSE;
            sprite->sState++;
        }
        break;
    case 1:
        if (++sprite->sTimer > 3 && sprite->sCount < sprite->sHeight)
        {
            sprite->sTimer = 0;
            sprite->y -= 1;
            sprite->sCount++;
            if (sprite->sCount % 10 == 0)
                PlaySE12WithPanning(SE_M_SKETCH, sprite->sPan);
        }
        sprite->sWobbleX += sprite->sWobbleSpeed;
        if (sprite->sWobbleX > 31)
        {
            sprite->sWobbleX = 0x40 - sprite->sWobbleX;
            sprite->sWobbleSpeed *= -1;
        }
        else if (sprite->sWobbleX <= -32)
        {
            sprite->sWobbleX = -0x40 - sprite->sWobbleX;
            sprite->sWobbleSpeed *= -1;
        }
        sprite->x2 = sprite->sWobbleX;
        if (sprite->sHeight == sprite->sCount)
        {
            sprite->sTimer = 0;
            sprite->sCount = 0;
            sprite->sState++;
        }
        break;
    case 2:
        if (++sprite->sCount > 1)
        {
            sprite->sCount = 0;
            sprite->invisible = !sprite->invisible;
        }
        if (++sprite->sTimer > 16)
        {
            sprite->invisible = FALSE;
            DestroyAnimSprite(sprite);
        }
        break;
    }
}

#undef sState
#undef sTimer
#undef sCount
#undef sWobbleSpeed
#undef sWobbleX
#undef sHeight
#undef sPan

static void AnimBlendThinRing(struct Sprite *sprite)
{
    CMD_ARGS(x, y, onTarget, ignoreMonPicOffsets);

    u8 battler = 0;
    s16 centerX = 0;
    s16 centerY = 0;
    u8 coordMode;
    u8 battlerX;

    if (cmd->onTarget == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    coordMode = cmd->ignoreMonPicOffsets ^ 1;
    if (IsDoubleBattle() && IsBattlerSpriteVisible(BATTLE_PARTNER(battler)))
    {
        SetAverageBattlerPositions(battler, coordMode, &centerX, &centerY);
        if (coordMode == 0)
            battlerX = GetBattlerSpriteCoord(battler, BATTLER_COORD_X);
        else
            battlerX = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2);

        if (GetBattlerSide(battler) != B_SIDE_PLAYER)
            cmd->x -= (centerX - battlerX) - cmd->x;
        else
            cmd->x = centerX - battlerX;
    }

    sprite->callback = AnimSpriteOnMonPos;
    sprite->callback(sprite);
}

static void AnimHyperVoiceRing_WaitEnd(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
    {
        FreeSpriteOamMatrix(sprite);
        DestroyAnimSprite(sprite);
    }
}

static void AnimHyperVoiceRing(struct Sprite *sprite)
{
    CMD_ARGS(x, y, unused2, targetX, targetY, fromTarget, usePicOffsets);

    s16 startX = 0;
    s16 startY = 0;
    s16 x = 0;
    s16 y = 0;
    u8 yCoordType;
    u8 battler1;
    u8 battler2;
    u8 xCoordType;

    if (cmd->fromTarget == 0)
    {
        battler1 = gBattleAnimAttacker;
        battler2 = gBattleAnimTarget;
    }
    else
    {
        battler1 = gBattleAnimTarget;
        battler2 = gBattleAnimAttacker;
    }

    if (!cmd->usePicOffsets)
    {
        xCoordType = BATTLER_COORD_X;
        yCoordType = BATTLER_COORD_Y;
    }
    else
    {
        xCoordType = BATTLER_COORD_X_2;
        yCoordType = BATTLER_COORD_Y_PIC_OFFSET;
    }

    if (GetBattlerSide(battler1) != B_SIDE_PLAYER)
    {
        startX = GetBattlerSpriteCoord(battler1, xCoordType) + cmd->x;
        if (IsBattlerSpriteVisible(BATTLE_PARTNER(battler2)))
            sprite->subpriority = gSprites[gBattlerSpriteIds[BATTLE_PARTNER(battler2)]].subpriority - 1;
        else
            sprite->subpriority = gSprites[gBattlerSpriteIds[battler2]].subpriority - 1;
    }
    else
    {
        startX = GetBattlerSpriteCoord(battler1, xCoordType) - cmd->x;
        if (!IsContest() && IsBattlerSpriteVisible(BATTLE_PARTNER(battler1)))
        {
            if (gSprites[gBattlerSpriteIds[battler1]].x < gSprites[gBattlerSpriteIds[BATTLE_PARTNER(battler1)]].x)
                sprite->subpriority = gSprites[gBattlerSpriteIds[BATTLE_PARTNER(battler1)]].subpriority + 1;
            else
                sprite->subpriority = gSprites[gBattlerSpriteIds[battler1]].subpriority - 1;
        }
        else
        {
            sprite->subpriority = gSprites[gBattlerSpriteIds[battler1]].subpriority - 1;
        }

    }

    startY = GetBattlerSpriteCoord(battler1, yCoordType) + cmd->y;
    if (!IsContest() && IsBattlerSpriteVisible(BATTLE_PARTNER(battler2)))
    {
        SetAverageBattlerPositions(battler2, cmd->usePicOffsets, &x, &y);
    }
    else
    {
        x = GetBattlerSpriteCoord(battler2, xCoordType);
        y = GetBattlerSpriteCoord(battler2, yCoordType);
    }

    if (GetBattlerSide(battler2))
        x += cmd->targetX;
    else
        x -= cmd->targetX;

    y += cmd->targetY;
    sprite->x = sprite->sTransl_InitX = startX;
    sprite->y = sprite->sTransl_InitY = startY;
    sprite->sTransl_DestX = x;
    sprite->sTransl_DestY = y;
    sprite->sTransl_Duration = cmd->x;
    InitAnimLinearTranslation(sprite);
    sprite->callback = AnimHyperVoiceRing_WaitEnd;
    sprite->callback(sprite);
}

static void AnimUproarRing(struct Sprite *sprite)
{
    CMD_ARGS(x, y, relativeTo, ignoreMonPicOffsets, color, blendCoeff);

    u8 index = IndexOfSpritePaletteTag(ANIM_TAG_THIN_RING);
    if (index != 0xFF)
    {
        BlendPalette((OBJ_PLTT_ID(index) + 1), 15, cmd->blendCoeff, cmd->color);
    }

    StartSpriteAffineAnim(sprite, 1);
    sprite->callback = AnimSpriteOnMonPos;
    sprite->callback(sprite);
}

#define sSpeedY     data[0] // 8 bits of fraction
#define sTimer      data[0]
#define sBlend      data[0]
#define sX          data[1] // 8 bits of fraction
#define sBlendTimer data[1]
#define sNoFade     data[7] // Skips the fade out if set

static void AnimSoftBoiledEgg(struct Sprite *sprite)
{
    CMD_ARGS(x, y, noFade);

    s16 xVelocity;
    InitSpritePosToAnimAttacker(sprite, FALSE);
    xVelocity = GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER ? -160 : 160;
    sprite->sSpeedY = 0x380;
    sprite->sX = xVelocity;
    sprite->sNoFade = cmd->noFade;
    sprite->callback = AnimSoftBoiledEgg_Step1;
}

static void AnimSoftBoiledEgg_Step1(struct Sprite *sprite)
{
    s16 add;
    sprite->y2 -= (sprite->sSpeedY >> 8);
    sprite->x2 = sprite->sX >> 8;
    sprite->sSpeedY -= 32;
    add = GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER ? -160 : 160;
    sprite->sX += add;
    if (sprite->y2 > 0)
    {
        sprite->y += sprite->y2;
        sprite->x += sprite->x2;
        sprite->y2 = 0;
        sprite->x2 = 0;
        sprite->sTimer = 0;
        StartSpriteAffineAnim(sprite, 1);
        sprite->callback = AnimSoftBoiledEgg_Step2;
    }
}

static void AnimSoftBoiledEgg_Step2(struct Sprite *sprite)
{
    if (sprite->sTimer++ > 19)
    {
        StartSpriteAffineAnim(sprite, 2);
        sprite->callback = AnimSoftBoiledEgg_Step3;
    }
}

static void AnimSoftBoiledEgg_Step3(struct Sprite *sprite)
{
    if (sprite->affineAnimEnded)
    {
        StartSpriteAffineAnim(sprite, 1);
        sprite->sTimer = 0;
        if (sprite->sNoFade == 0)
        {
            sprite->oam.tileNum += 16;
            sprite->callback = AnimSoftBoiledEgg_Step3_Callback1;
        }
        else
        {
            sprite->oam.tileNum += 32;
            sprite->callback = AnimSoftBoiledEgg_Step4;
        }
    }
}

static void AnimSoftBoiledEgg_Step3_Callback1(struct Sprite *sprite)
{
    sprite->y2 -= 2;
    if (++sprite->sTimer == 9)
    {
        sprite->sBlend = 16;
        sprite->sBlendTimer = 0;
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND((u16)sprite->sBlend, 0));
        sprite->callback = AnimSoftBoiledEgg_Step3_Callback2;
    }
}

static void AnimSoftBoiledEgg_Step3_Callback2(struct Sprite *sprite)
{
    if (sprite->sBlendTimer++ % 3 == 0)
    {
        sprite->sBlend--;
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlend, 16 - sprite->sBlend));
        if (sprite->sBlend == 0)
            sprite->callback = AnimSoftBoiledEgg_Step4;
    }
}

static void AnimSoftBoiledEgg_Step4(struct Sprite *sprite)
{
    if ((u16)gBattleAnimArgs[7] == 0xFFFF)
    {
        sprite->invisible = TRUE;
        if (sprite->sNoFade == 0)
            sprite->callback = AnimSoftBoiledEgg_Step4_Callback;
        else
            sprite->callback = DestroyAnimSprite;
    }
}

#undef sSpeedY
#undef sTimer
#undef sBlend
#undef sX
#undef sBlendTimer
#undef sNoFade

static void AnimSoftBoiledEgg_Step4_Callback(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    DestroyAnimSprite(sprite);
}

#define tSpriteId data[0]

// Used by Extremespeed
void AnimTask_AttackerStretchAndDisappear(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->tSpriteId = spriteId;
    PrepareAffineAnimInTaskData(task, spriteId, gStretchAttackerAffineAnimCmds);
    task->func = AnimTask_AttackerStretchAndDisappear_Step;
}

static void AnimTask_AttackerStretchAndDisappear_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    if (!RunAffineAnimFromTaskData(task))
    {
        gSprites[task->tSpriteId].y2 = 0;
        gSprites[task->tSpriteId].invisible = TRUE;
        DestroyAnimVisualTask(taskId);
    }
}

#undef tSpriteId

#define tState       data[0]
#define tTimer       data[1]
#define tShakeDir    data[2]
#define tNumShakes   data[3]
#define tNumImpacts  data[12]
#define tReturnSpeed data[13]
#define tImpactSpeed data[14]
#define tSpriteId    data[15]

void AnimTask_ExtremeSpeedImpact(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    task->tState = 0;
    task->tTimer = 0;
    task->tShakeDir = 0;
    task->tNumShakes = 0;
    task->tNumImpacts = 3;
    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
    {
        task->tReturnSpeed = 0xFFFF;
        task->tImpactSpeed = 8;
    }
    else
    {
        task->tReturnSpeed = 1;
        task->tImpactSpeed = -8;
    }

    task->tSpriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
    task->func = AnimTask_ExtremeSpeedImpact_Step;
}

static void AnimTask_ExtremeSpeedImpact_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        gSprites[task->tSpriteId].x2 += task->tImpactSpeed;
        task->tTimer = 0;
        task->tShakeDir = 0;
        task->tNumShakes = 0;
        task->tState++;
        break;
    case 1:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            task->tShakeDir++;
            if (task->tShakeDir & 1)
                gSprites[task->tSpriteId].x2 += 6;
            else
                gSprites[task->tSpriteId].x2 -= 6;

            if (++task->tNumShakes > 4)
            {
                if (task->tShakeDir & 1)
                    gSprites[task->tSpriteId].x2 -= 6;

                task->tState++;
            }
        }
        break;
    case 2:
        if (--task->tNumImpacts != 0)
            task->tState = 0;
        else
            task->tState++;
        break;
    case 3:
        gSprites[task->tSpriteId].x2 += task->tReturnSpeed;
        if (gSprites[task->tSpriteId].x2 == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tTimer
#undef tShakeDir
#undef tNumShakes
#undef tNumImpacts
#undef tReturnSpeed
#undef tImpactSpeed
#undef tSpriteId

#define tState         data[0]
#define tTimer         data[1]
#define tFlickerToggle data[2]
#define tNumFlickers   data[3]
#define tDelay         data[4]
#define tMaxFlickers   data[13]
#define tMaxDelay      data[14]
#define tSpriteId      data[15]

void AnimTask_ExtremeSpeedMonReappear(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    task->tState = 0;
    task->tTimer = 0;
    task->tFlickerToggle = 0;
    task->tNumFlickers = 0;
    task->tDelay = 1;
    task->tMaxFlickers = 14;
    task->tMaxDelay = 2;
    task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->func = AnimTask_ExtremeSpeedMonReappear_Step;
}

static void AnimTask_ExtremeSpeedMonReappear_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    if (task->tState == 0 && ++task->tTimer > task->tDelay)
    {
        task->tTimer = 0;
        if (++task->tFlickerToggle & 1)
            gSprites[task->tSpriteId].invisible = FALSE;
        else
            gSprites[task->tSpriteId].invisible = TRUE;

        if (++task->tNumFlickers >= task->tMaxFlickers)
        {
            if (++task->tDelay < task->tMaxDelay)
            {
                task->tTimer = 0;
                task->tFlickerToggle = 0;
                task->tNumFlickers = 0;
            }
            else
            {
                gSprites[task->tSpriteId].invisible = FALSE;
                DestroyAnimVisualTask(taskId);
            }
        }
    }
}

#undef tState
#undef tTimer
#undef tFlickerToggle
#undef tNumFlickers
#undef tDelay
#undef tMaxFlickers
#undef tMaxDelay
#undef tSpriteId

#define tState         data[0]
#define tSpawnTimer    data[1]
#define tPosIdx        data[2]
#define tNumCycles     data[3]
#define tBlinkTimer    data[4]
#define tInvisible     data[5]
#define tBlinkCount    data[6]
#define tBlinkedOnce   data[7]
#define tBlinkState    data[8]
#define tActiveSprites data[13]
#define tX             data[14]
#define tY             data[15]

void AnimTask_SpeedDust(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    task->tState = 0;
    task->tSpawnTimer = 4;
    task->tPosIdx = 0;
    task->tNumCycles = 0;
    task->tBlinkTimer = 0;
    task->tInvisible = 0;
    task->tBlinkCount = 0;
    task->tBlinkedOnce = 0;
    task->tBlinkState = 0;
    task->tActiveSprites = 0;
    task->tX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
    task->tY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
    task->func = AnimTask_SpeedDust_Step;
}

#define sTaskId    data[0]
#define sCountSlot data[1] // Task data slot counting the active sprites

static void AnimTask_SpeedDust_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tBlinkState)
    {
    case 0:
        if (++task->tBlinkTimer > 1)
        {
            task->tBlinkTimer = 0;
            task->tInvisible = (task->tInvisible + 1) & 1;
            if (++task->tBlinkCount > 20)
            {
                if (task->tBlinkedOnce == 0)
                {
                    task->tBlinkCount = 0;
                    task->tBlinkState = 1;
                }
                else
                {
                    task->tBlinkState = 2;
                }
            }
        }
        break;
    case 1:
        task->tInvisible = 0;
        if (++task->tBlinkTimer > 20)
        {
            task->tBlinkedOnce = 1;
            task->tBlinkState = 0;
        }
        break;
    case 2:
        task->tInvisible = 1;
        break;
    }

    switch (task->tState)
    {
    case 0:
        if (++task->tSpawnTimer > 4)
        {
            u8 spriteId;
            task->tSpawnTimer = 0;
            spriteId = CreateSprite(&gSpeedDustSpriteTemplate, task->tX, task->tY, 0);
            if (spriteId != MAX_SPRITES)
            {
                gSprites[spriteId].sTaskId = taskId;
                gSprites[spriteId].sCountSlot = 13;
                gSprites[spriteId].x2 = gSpeedDustPosTable[task->tPosIdx][0];
                gSprites[spriteId].y2 = gSpeedDustPosTable[task->tPosIdx][1];
                task->tActiveSprites++;
                if (++task->tPosIdx > 3)
                {
                    task->tPosIdx = 0;
                    if (++task->tNumCycles > 5)
                        task->tState++;
                }
            }
        }
        break;
    case 1:
        if (task->tActiveSprites == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

static void AnimSpeedDust(struct Sprite *sprite)
{
    sprite->invisible = gTasks[sprite->sTaskId].tInvisible;
    if (sprite->animEnded)
    {
        gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
        DestroySprite(sprite);
    }
}

#undef tState
#undef tSpawnTimer
#undef tPosIdx
#undef tNumCycles
#undef tBlinkTimer
#undef tInvisible
#undef tBlinkCount
#undef tBlinkedOnce
#undef tBlinkState
#undef tActiveSprites
#undef tX
#undef tY

#undef sTaskId
#undef sCountSlot

void AnimTask_LoadMusicNotesPals(u8 taskId)
{
    int i;
    u8 paletteNums[NUM_MUSIC_NOTE_PAL_TAGS];

    paletteNums[0] = IndexOfSpritePaletteTag(ANIM_TAG_MUSIC_NOTES_2);
    for (i = 1; i < NUM_MUSIC_NOTE_PAL_TAGS; i++)
        paletteNums[i] = AllocSpritePalette(ANIM_SPRITES_START - i);

    gMonSpritesGfxPtr->buffer = AllocZeroed(MON_PIC_SIZE * MAX_MON_PIC_FRAMES);
    LZDecompressWram(gBattleAnimSpritePal_MusicNotes2, gMonSpritesGfxPtr->buffer);
    for (i = 0; i < NUM_MUSIC_NOTE_PAL_TAGS; i++)
        LoadPalette(&gMonSpritesGfxPtr->buffer[i * 32], (u16)(OBJ_PLTT_ID(paletteNums[i])), PLTT_SIZE_4BPP);

    FREE_AND_SET_NULL(gMonSpritesGfxPtr->buffer);
    DestroyAnimVisualTask(taskId);
}

void AnimTask_FreeMusicNotesPals(u8 taskId)
{
    int i;
    for (i = 0; i < NUM_MUSIC_NOTE_PAL_TAGS; i++)
        FreeSpritePaletteByTag(sMusicNotePaletteTagsTable[i]);

    DestroyAnimVisualTask(taskId);
}

static void SetMusicNotePalette(struct Sprite *sprite, u8 a, u8 b)
{
    u8 tile = (b & 1) ? 32 : 0;
    sprite->oam.tileNum += tile + a * 4;
    sprite->oam.paletteNum = IndexOfSpritePaletteTag(sMusicNotePaletteTagsTable[b >> 1]);
}

static void AnimHealBellMusicNote(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration, palette1, palette2);

    InitSpritePosToAnimAttacker(sprite, FALSE);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X) + cmd->targetX;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + cmd->targetY;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    SetMusicNotePalette(sprite, cmd->palette1, cmd->palette2);
}

#define sTimer data[0]
#define sAngle data[1]
#define sY     data[2] // 8 bits of fraction

static void AnimMagentaHeart(struct Sprite *sprite)
{
    if (++sprite->sTimer == 1)
        InitSpritePosToAnimAttacker(sprite, FALSE);

    sprite->x2 = Sin(sprite->sAngle, 8);
    sprite->y2 = sprite->sY >> 8;
    sprite->sAngle = (sprite->sAngle + 7) & 0xFF;
    sprite->sY -= 0x80;
    if (sprite->sTimer == 60)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sAngle
#undef sY

#define tWinLeft  data[0]
#define tWinRight data[1]
#define tTimer    data[10]
#define tBlend    data[11]

void AnimTask_FakeOut(u8 taskId)
{
    u16 win0h = IsContest() ? 152 : DISPLAY_WIDTH;
    u16 win0v = 0;

    gBattle_WIN0H = win0h;
    gBattle_WIN0V = DISPLAY_HEIGHT;
    SetGpuReg(REG_OFFSET_WIN0H, gBattle_WIN0H);
    SetGpuReg(REG_OFFSET_WIN0V, gBattle_WIN0V);
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN1_ALL);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_ALL | WINOUT_WINOBJ_ALL);
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_DARKEN);
    SetGpuReg(REG_OFFSET_BLDY, 16);
    gTasks[taskId].tWinLeft = win0v;
    gTasks[taskId].tWinRight = win0h;
    gTasks[taskId].func = AnimTask_FakeOut_Step1;
}

static void AnimTask_FakeOut_Step1(u8 taskId)
{
    gTasks[taskId].tWinLeft += 13;
    gTasks[taskId].tWinRight -= 13;
    if (gTasks[taskId].tWinLeft >= gTasks[taskId].tWinRight)
    {
        gBattle_WIN0H = 0;
        gTasks[taskId].func = AnimTask_FakeOut_Step2;
    }
    else
    {
        gBattle_WIN0H = WIN_RANGE(gTasks[taskId].tWinLeft, gTasks[taskId].tWinRight);
    }
}

static void AnimTask_FakeOut_Step2(u8 taskId)
{
    if (++gTasks[taskId].tTimer == 5)
    {
        gTasks[taskId].tBlend = 0x88;
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_LIGHTEN);
        BlendPalettes(GetBattlePalettesMask(TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE), 16, RGB_WHITE);
    }
    else if (gTasks[taskId].tTimer > 4)
    {
        gBattle_WIN0H = 0;
        gBattle_WIN0V = 0;
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR | WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR);
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDY, 0);
        DestroyAnimVisualTask(taskId);
    }
}

#undef tWinLeft
#undef tWinRight
#undef tTimer
#undef tBlend

#define tTimer data[0]

void AnimTask_StretchTargetUp(u8 taskId)
{
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
    if (++gTasks[taskId].tTimer == 1)
    {
        PrepareAffineAnimInTaskData(&gTasks[taskId], GetAnimBattlerSpriteId(ANIM_TARGET), sAffineAnims_StretchBattlerUp);
        gSprites[spriteId].x2 = 4;
    }
    else
    {
        gSprites[spriteId].x2 = -gSprites[spriteId].x2;
        if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
        {
            gSprites[spriteId].x2 = 0;
            gSprites[spriteId].y2 = 0;
            DestroyAnimVisualTask(taskId);
        }
    }
}

void AnimTask_StretchAttackerUp(u8 taskId)
{
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    if (++gTasks[taskId].tTimer == 1)
    {
        PrepareAffineAnimInTaskData(&gTasks[taskId], GetAnimBattlerSpriteId(ANIM_ATTACKER), sAffineAnims_StretchBattlerUp);
        gSprites[spriteId].x2 = 4;
    }
    else
    {
        gSprites[spriteId].x2 = -gSprites[spriteId].x2;
        if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
        {
            gSprites[spriteId].x2 = 0;
            gSprites[spriteId].y2 = 0;
            DestroyAnimVisualTask(taskId);
        }
    }
}

#undef tTimer

static void AnimRedHeartProjectile(struct Sprite *sprite)
{
    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sTransl_Duration = 95;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    InitAnimLinearTranslation(sprite);
    sprite->callback = AnimRedHeartProjectile_Step;
}

#define sAngle data[5]

static void AnimRedHeartProjectile_Step(struct Sprite *sprite)
{
    if (!AnimTranslateLinear(sprite))
    {
        sprite->y2 += Sin(sprite->sAngle, 14);
        sprite->sAngle = (sprite->sAngle + 4) & 0xFF;
    }
    else
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sAngle

#define sInitialized data[0]
#define sSpeedX      data[1]
#define sAmplitude   data[2]
#define sAngle       data[3]
#define sX           data[4] // 8 bits of fraction

void AnimParticleBurst(struct Sprite *sprite)
{
    CMD_ARGS(speedX, amplitude);

    if (sprite->sInitialized == 0)
    {
        sprite->sSpeedX = cmd->speedX;
        sprite->sAmplitude = cmd->amplitude;
        sprite->sInitialized++;
    }
    else
    {
        sprite->sX += sprite->sSpeedX;
        sprite->x2 = sprite->sX >> 8;
        sprite->y2 = Sin(sprite->sAngle, sprite->sAmplitude);
        sprite->sAngle = (sprite->sAngle + 3) & 0xFF;
        if (sprite->sAngle > 100)
            sprite->invisible = sprite->sAngle % 2;

        if (sprite->sAngle > 120)
            DestroyAnimSprite(sprite);
    }
}

#undef sInitialized
#undef sSpeedX
#undef sAmplitude
#undef sAngle
#undef sX

#define sRiseSpeed data[1]
#define sRiseY     data[2] // 8 bits of fraction
#define sAngle     data[3]

static void AnimRedHeartRising(struct Sprite *sprite)
{
    CMD_ARGS(x, riseSpeed, delay);

    sprite->x = cmd->x;
    sprite->y = DISPLAY_HEIGHT;
    sprite->sWait_Duration = cmd->delay;
    sprite->sRiseSpeed = cmd->riseSpeed;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, AnimRedHeartRising_Step);
}

static void AnimRedHeartRising_Step(struct Sprite *sprite)
{
    s16 y;
    sprite->sRiseY += sprite->sRiseSpeed;
    sprite->y2 = -((u16)sprite->sRiseY >> 8);
    sprite->x2 = Sin(sprite->sAngle, 4);
    sprite->sAngle = (sprite->sAngle + 3) & 0xFF;
    y = sprite->y + sprite->y2;
    if (y <= 72)
    {
        sprite->invisible = sprite->sAngle % 2;
        if (y <= 64)
            DestroyAnimSprite(sprite);
    }
}

#undef sRiseSpeed
#undef sRiseY
#undef sAngle

#define tTimer data[10]
#define tBlend data[11]
#define tState data[12]

void AnimTask_HeartsBackground(u8 taskId)
{
    struct BattleAnimBgData animBg;

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_BLEND);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
    SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 3);
    SetAnimBgAttribute(1, BG_ANIM_SCREEN_SIZE, 0);
    if (!IsContest())
        SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 1);

    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    SetGpuReg(REG_OFFSET_BG1HOFS, gBattle_BG1_X);
    SetGpuReg(REG_OFFSET_BG1VOFS, gBattle_BG1_Y);
    GetBattleAnimBg1Data(&animBg);
    AnimLoadCompressedBgGfx(animBg.bgId, gBattleAnimBgImage_Attract, animBg.tilesOffset);
    AnimLoadCompressedBgTilemapHandleContest(&animBg, gBattleAnimBgTilemap_Attract, FALSE);
    LoadCompressedPalette(gBattleAnimBgPalette_Attract, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);
    gTasks[taskId].func = AnimTask_HeartsBackground_Step;
}

static void AnimTask_HeartsBackground_Step(u8 taskId)
{
    struct BattleAnimBgData animBg;

    switch (gTasks[taskId].tState)
    {
    case 0:
        if (++gTasks[taskId].tTimer == 4)
        {
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tBlend++;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));
            if (gTasks[taskId].tBlend == 16)
            {
                gTasks[taskId].tState++;
                gTasks[taskId].tBlend = 0;
            }
        }
        break;
    case 1:
        if (++gTasks[taskId].tBlend == 141)
        {
            gTasks[taskId].tBlend = 16;
            gTasks[taskId].tState++;
        }
        break;
    case 2:
        if (++gTasks[taskId].tTimer == 4)
        {
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tBlend--;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));
            if (gTasks[taskId].tBlend == 0)
            {
                gTasks[taskId].tState++;
                gTasks[taskId].tBlend = 0;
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

        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tTimer
#undef tBlend
#undef tState

#define tTimer data[10]
#define tBlend data[11]
#define tState data[12]

void AnimTask_ScaryFace(u8 taskId)
{
    struct BattleAnimBgData animBg;

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_BLEND);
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
    if (IsContest())
        AnimLoadCompressedBgTilemapHandleContest(&animBg, &gBattleAnimBgTilemap_ScaryFaceContest, FALSE);
    else if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_OPPONENT)
        AnimLoadCompressedBgTilemapHandleContest(&animBg, &gBattleAnimBgTilemap_ScaryFacePlayer, FALSE);
    else
        AnimLoadCompressedBgTilemapHandleContest(&animBg, &gBattleAnimBgTilemap_ScaryFaceOpponent, FALSE);

    AnimLoadCompressedBgGfx(animBg.bgId, gBattleAnimBgImage_ScaryFace, animBg.tilesOffset);
    LoadCompressedPalette(gBattleAnimBgPalette_ScaryFace, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);
    gTasks[taskId].func = AnimTask_ScaryFace_Step;
}

static void AnimTask_ScaryFace_Step(u8 taskId)
{
    struct BattleAnimBgData animBg;

    switch (gTasks[taskId].tState)
    {
    case 0:
        if (++gTasks[taskId].tTimer == 2)
        {
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tBlend++;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));
            if (gTasks[taskId].tBlend == 14)
            {
                gTasks[taskId].tState++;
                gTasks[taskId].tBlend = 0;
            }
        }
        break;
    case 1:
        if (++gTasks[taskId].tBlend == 21)
        {
            gTasks[taskId].tBlend = 14;
            gTasks[taskId].tState++;
        }
        break;
    case 2:
        if (++gTasks[taskId].tTimer == 2)
        {
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tBlend--;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));
            if (gTasks[taskId].tBlend == 0)
            {
                gTasks[taskId].tState++;
                gTasks[taskId].tBlend = 0;
            }
        }
        break;
    case 3:
        GetBattleAnimBg1Data(&animBg);
        ClearBattleAnimBg(1);
        ClearBattleAnimBg(2);
        gTasks[taskId].tState++;
        // fall through
    case 4:
        if (!IsContest())
            SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 0);

        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tTimer
#undef tBlend
#undef tState

#define sDuration    data[0]
#define sAngle       data[1]
#define sRadiusX     data[2] // 8 bits of fraction
#define sRadiusY     data[3] // 8 bits of fraction
#define sTimer       data[4]
#define sState       data[5]
#define sSubpriority data[7]

// Orbits a sphere in an ellipse around the mon.
// Used by MOVE_HIDDEN_POWER
// arg 0: duration
// arg 1: initial wave offset
static void AnimOrbitFast(struct Sprite *sprite)
{
    CMD_ARGS(duration, angle);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->affineAnimPaused = 1;
    sprite->sDuration = cmd->duration;
    sprite->sAngle = cmd->angle;
    sprite->sSubpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker);
    sprite->callback = AnimOrbitFast_Step;
    sprite->callback(sprite);
}

static void AnimOrbitFast_Step(struct Sprite *sprite)
{
    if (sprite->sAngle >= 64 && sprite->sAngle < 192)
        sprite->subpriority = sprite->sSubpriority + 1;
    else
        sprite->subpriority = sprite->sSubpriority - 1;
    sprite->x2 = Sin(sprite->sAngle, sprite->sRadiusX >> 8);
    sprite->y2 = Cos(sprite->sAngle, sprite->sRadiusY >> 8);
    sprite->sAngle = (sprite->sAngle + 9) & 0xFF;
    if (sprite->sState == 0)
    {
        sprite->sRadiusX += 0x400;
        sprite->sRadiusY += 0x100;
        if (++sprite->sTimer == sprite->sDuration)
        {
            sprite->sTimer = 0;
            sprite->sState = 1;
        }
    }
    else if (sprite->sState == 1)
    {
        sprite->sRadiusX -= 0x400;
        sprite->sRadiusY -= 0x100;
        if (++sprite->sTimer == sprite->sDuration)
        {
            sprite->sState = 2;
            return;
        }
    }
    if ((u16)gBattleAnimArgs[7] == 0xFFFF)
        DestroyAnimSprite(sprite);
}

#undef sDuration
#undef sAngle
#undef sRadiusX
#undef sRadiusY
#undef sTimer
#undef sState
#undef sSubpriority

#define sSpeedX data[0]
#define sSpeedY data[1]

// Moves orbs away from the mon, based on where they are in their orbit.
// Used in MOVE_HIDDEN_POWER.
// arg 0: initial wave offset
static void AnimOrbitScatter(struct Sprite *sprite)
{
    CMD_ARGS(angle);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sSpeedX = Sin(cmd->angle, 10);
    sprite->sSpeedY = Cos(cmd->angle, 7);
    sprite->callback = AnimOrbitScatter_Step;
}

static void AnimOrbitScatter_Step(struct Sprite *sprite)
{
    sprite->x2 += sprite->sSpeedX;
    sprite->y2 += sprite->sSpeedY;
    if (sprite->x + sprite->x2 > (DISPLAY_WIDTH + 16)
     || sprite->x + sprite->x2 < -16
     || sprite->y + sprite->y2 > DISPLAY_HEIGHT
     || sprite->y + sprite->y2 < -16)
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sSpeedX
#undef sSpeedY

#define sSpeedX   data[0]
#define sSpeedY   data[1]
#define sDuration data[2]
#define sTimer    data[3]

static void AnimSpitUpOrb_Step(struct Sprite *sprite)
{
    sprite->x2 += sprite->sSpeedX;
    sprite->y2 += sprite->sSpeedY;
    if (sprite->sTimer++ >= sprite->sDuration)
        DestroyAnimSprite(sprite);
}

static void AnimSpitUpOrb(struct Sprite *sprite)
{
    CMD_ARGS(angle, duration);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sSpeedX = Sin(cmd->angle, 10);
    sprite->sSpeedY = Cos(cmd->angle, 7);
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimSpitUpOrb_Step;
}

#undef sSpeedX
#undef sSpeedY
#undef sDuration
#undef sTimer

static void AnimEyeSparkle_Step(struct Sprite *sprite)
{
    if (sprite->animEnded)
        DestroyAnimSprite(sprite);
}

static void AnimEyeSparkle(struct Sprite *sprite)
{
    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->callback = AnimEyeSparkle_Step;
}

#define sTimer      data[0]
#define sDriftTimer data[2]

static void AnimAngel(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    s16 angle;
    if (!sprite->sTimer)
    {
        sprite->x += cmd->x;
        sprite->y += cmd->y;
    }

    sprite->sTimer++;
    angle = (sprite->sTimer * 10) & 0xFF;
    sprite->x2 = Sin(angle, 80) >> 8;
    if (sprite->sTimer < 80)
        sprite->y2 = (sprite->sTimer / 2) + (Cos(angle, 80) >> 8);

    if (sprite->sTimer > 90)
    {
        sprite->sDriftTimer++;
        sprite->x2 -= sprite->sDriftTimer / 2;
    }

    if (sprite->sTimer > 100)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sDriftTimer

#define sInitialized data[0]
#define sSpeedX      data[1]
#define sAmplitude   data[2]
#define sAngle       data[3]
#define sX           data[4] // 8 bits of fraction
#define sTimer       data[5]

static void AnimPinkHeart_Step(struct Sprite *sprite)
{
    sprite->sTimer++;
    sprite->x2 = Sin(sprite->sAngle, 5);
    sprite->y2 = sprite->sTimer / 2;
    sprite->sAngle = (sprite->sAngle + 3) & 0xFF;
    if (sprite->sTimer > 20)
        sprite->invisible = sprite->sTimer % 2;

    if (sprite->sTimer > 30)
        DestroyAnimSprite(sprite);
}

static void AnimPinkHeart(struct Sprite *sprite)
{
    CMD_ARGS(speedX, amplitude);

    if (sprite->sInitialized == 0)
    {
        sprite->sSpeedX = cmd->speedX;
        sprite->sAmplitude = cmd->amplitude;
        sprite->sInitialized++;
    }
    else
    {
        sprite->sX += sprite->sSpeedX;
        sprite->x2 = sprite->sX >> 8;
        sprite->y2 = Sin(sprite->sAngle, sprite->sAmplitude);
        sprite->sAngle = (sprite->sAngle + 3) & 0xFF;
        if (sprite->sAngle > 70)
        {
            sprite->callback = AnimPinkHeart_Step;
            sprite->x += sprite->x2;
            sprite->y += sprite->y2;
            sprite->x2 = 0;
            sprite->y2 = 0;
            sprite->sAngle = Random2() % 180;
        }
    }
}

#undef sInitialized
#undef sSpeedX
#undef sAmplitude
#undef sAngle
#undef sX
#undef sTimer

#define sPhase     data[0]
#define sAngle     data[1]
#define sDirection data[2]
#define sTimer     data[3]

static void AnimDevil(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    if (sprite->sTimer == 0)
    {
        sprite->x += cmd->x;
        sprite->y += cmd->y;
        StartSpriteAnim(sprite, 0);
        sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) - 1;
        sprite->sDirection = 1;
    }
    sprite->sPhase += sprite->sDirection;
    sprite->sAngle = (sprite->sPhase * 4) % 256;
    if (sprite->sAngle < 0)
        sprite->sAngle = 0;
    sprite->x2 = Cos(sprite->sAngle, 30 - sprite->sPhase / 4);
    sprite->y2 = Sin(sprite->sAngle, 10 - sprite->sPhase / 8);
    if (sprite->sAngle > 128 && sprite->sDirection > 0)
        sprite->sDirection = -1;
    if (sprite->sAngle == 0 && sprite->sDirection < 0)
        sprite->sDirection = 1;
    sprite->sTimer++;
    if (sprite->sTimer < 10 || sprite->sTimer > 80)
        sprite->invisible = sprite->sPhase % 2;
    else
        sprite->invisible = FALSE;
    if (sprite->sTimer > 90)
        DestroyAnimSprite(sprite);
}

#undef sPhase
#undef sAngle
#undef sDirection
#undef sTimer

#define sInitialized data[0]

static void AnimFurySwipes(struct Sprite *sprite)
{
    CMD_ARGS(x, y, animation);

    if (sprite->sInitialized == 0)
    {
        sprite->x += cmd->x;
        sprite->y += cmd->y;
        StartSpriteAnim(sprite, cmd->animation);
        sprite->sInitialized++;
    }
    else if (sprite->animEnded)
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sInitialized

#define sCount   data[0]
#define sAnimNum data[1]

static void AnimMovementWaves(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, leftSide, count);

    if (!cmd->count)
    {
        DestroyAnimSprite(sprite);
    }
    else
    {
        if (!cmd->onTarget)
        {
            sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
            sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        }
        else
        {
            sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
            sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
        }

        if (!cmd->leftSide)
            sprite->x += 32;
        else
            sprite->x -= 32;

        sprite->sCount = cmd->count;
        sprite->sAnimNum = cmd->leftSide;
        StartSpriteAnim(sprite, sprite->sAnimNum);
        sprite->callback = AnimMovementWaves_Step;
    }
}

static void AnimMovementWaves_Step(struct Sprite *sprite)
{
    if (sprite->animEnded)
    {
        if (--sprite->sCount)
            StartSpriteAnim(sprite, sprite->sAnimNum);
        else
            DestroyAnimSprite(sprite);
    }
}

#undef sCount
#undef sAnimNum

void AnimTask_UproarDistortion(u8 taskId)
{
    CMD_ARGS(battler);

    u8 spriteId = GetAnimBattlerSpriteId(cmd->battler);

    PrepareAffineAnimInTaskData(&gTasks[taskId], spriteId, sAffineAnims_UproarDistortion);
    gTasks[taskId].func = AnimTask_UproarDistortion_Step;
}

static void AnimTask_UproarDistortion_Step(u8 taskId)
{
    if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
        DestroyAnimVisualTask(taskId);
}

#define sTimer  data[0]
#define sX      data[1] // 3 bits of fraction
#define sY      data[2] // 3 bits of fraction
#define sSpeedX data[3]
#define sSpeedY data[4]

static void AnimJaggedMusicNote(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, x, y, tileOffset);

    u8 battler = !cmd->onTarget ? gBattleAnimAttacker : gBattleAnimTarget;

    if (GetBattlerSide(battler) == B_SIDE_OPPONENT)
        cmd->x *= -1;

    sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2)  + cmd->x;
    sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    sprite->sTimer = 0;
    sprite->sX = sprite->x << 3;
    sprite->sY = sprite->y << 3;
    sprite->sSpeedX = (cmd->x << 3) / 8;
    sprite->sSpeedY = (cmd->y << 3) / 8;

    sprite->oam.tileNum += cmd->tileOffset * 16;
    sprite->callback = AnimJaggedMusicNote_Step;
}

static void AnimJaggedMusicNote_Step(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x = sprite->sX >> 3;
    sprite->y = sprite->sY >> 3;
    if (++sprite->sTimer > 16)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sX
#undef sY
#undef sSpeedX
#undef sSpeedY

#define sTimer data[0]
#define sDelay data[1]

static void AnimPerishSongMusicNote2(struct Sprite *sprite)
{
    CMD_ARGS(delay);

    if (!sprite->sTimer)
    {
        sprite->sDelay = 120 - cmd->delay;
        sprite->invisible = TRUE;
    }

    if (++sprite->sTimer == sprite->sDelay)
        SetGrayscaleOrOriginalPalette(sprite->oam.paletteNum + 16, FALSE);

    if (sprite->sTimer == sprite->sDelay + 80)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sDelay

#define sTimer       data[0]
#define sY           data[1]
#define sFallSpeed   data[2]
#define sAngleOffset data[3]
#define sFallY       data[3]
#define sBounceCount data[4]
#define sDuration    data[5]
#define sBobAngle    data[6]

static void AnimPerishSongMusicNote(struct Sprite *sprite)
{
    CMD_ARGS(x, animation, angle);

    u16 index;

    if (!sprite->sTimer)
    {
        sprite->x = 120;
        sprite->y = cmd->x / 2 - 15;

        StartSpriteAnim(sprite, cmd->animation);

        sprite->sDuration = 120;
        sprite->sAngleOffset = cmd->angle;
    }

    sprite->sTimer++;

    sprite->sY = sprite->sTimer / 2;

    index = ((sprite->sTimer * 3) + sprite->sAngleOffset) & 0xFF;
    sprite->sBobAngle += 10;
    sprite->sBobAngle &= 0xFF;

    sprite->x2 = Cos(index, 100);

    sprite->y2 = sprite->sY + Sin(index, 10) + Cos(sprite->sBobAngle, 4);

    if (sprite->sTimer > sprite->sDuration)
    {
        sprite->callback = AnimPerishSongMusicNote_Step1;

        sprite->sTimer = 0;
        SetSpritePrimaryCoordsFromSecondaryCoords(sprite);
        sprite->sFallSpeed = 5;
        sprite->sBounceCount = 0;
        sprite->sFallY = 0;

        StartSpriteAffineAnim(sprite, 1);
    }
}

static void AnimPerishSongMusicNote_Step1(struct Sprite *sprite)
{
    if (++sprite->sTimer > 10)
    {
        sprite->sTimer = 0;
        sprite->callback = AnimPerishSongMusicNote_Step2;
    }
}

static void AnimPerishSongMusicNote_Step2(struct Sprite *sprite)
{
    sprite->sFallY += sprite->sFallSpeed;
    sprite->y2 = sprite->sFallY;

    sprite->sFallSpeed++;

    if (sprite->sFallY > 48 && sprite->sFallSpeed > 0)
    {
        sprite->sFallSpeed = sprite->sBounceCount - 5;
        sprite->sBounceCount++;
    }

    if (sprite->sBounceCount > 3)
    {
        sprite->invisible = sprite->sFallSpeed % 2;
        DestroyAnimSprite(sprite);
    }

    if (sprite->sBounceCount == 4)
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sTimer
#undef sY
#undef sFallSpeed
#undef sAngleOffset
#undef sFallY
#undef sBounceCount
#undef sDuration
#undef sBobAngle

static void AnimGuardRing(struct Sprite *sprite)
{
    if ((gBattleTypeFlags & BATTLE_TYPE_DOUBLE) && IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
    {
        SetAverageBattlerPositions(gBattleAnimAttacker, FALSE, &sprite->x, &sprite->y);
        sprite->y += 40;

        StartSpriteAffineAnim(sprite, 1);
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + 40;
    }

    sprite->sTransl_Duration = 13;
    sprite->sTransl_DestX = sprite->x;
    sprite->sTransl_DestY = sprite->y - 72;

    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

void AnimTask_IsFuryCutterHitRight(u8 taskId)
{
    gBattleAnimArgs[ARG_RET_ID] = gAnimDisableStructPtr->furyCutterCounter & 1;
    DestroyAnimVisualTask(taskId);
}

void AnimTask_GetFuryCutterHitCount(u8 taskId)
{
    gBattleAnimArgs[ARG_RET_ID] = gAnimDisableStructPtr->furyCutterCounter;
    DestroyAnimVisualTask(taskId);
}
