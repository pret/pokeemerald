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

struct {
    s16 startX;
    s16 startY;
    s16 targetX;
    s16 targetY;
} static EWRAM_DATA sFrenzyPlantRootData = {0}; // Debug? Written to but never read.

static void AnimMovePowderParticle(struct Sprite *);
static void AnimMovePowderParticle_Step(struct Sprite *);
static void AnimPowerAbsorptionOrb(struct Sprite *);
static void AnimSolarBeamBigOrb(struct Sprite *);
static void AnimSolarBeamSmallOrb(struct Sprite *);
static void AnimSolarBeamSmallOrb_Step(struct Sprite *);
static void AnimAbsorptionOrb(struct Sprite *);
static void AnimAbsorptionOrb_Step(struct Sprite *);
static void AnimHyperBeamOrb(struct Sprite *);
static void AnimHyperBeamOrb_Step(struct Sprite *);
static void AnimSporeParticle(struct Sprite *);
static void AnimSporeParticle_Step(struct Sprite *);
static void AnimPetalDanceBigFlower(struct Sprite *);
static void AnimPetalDanceBigFlower_Step(struct Sprite *);
static void AnimPetalDanceSmallFlower(struct Sprite *);
static void AnimPetalDanceSmallFlower_Step(struct Sprite *);
static void AnimRazorLeafParticle(struct Sprite *);
static void AnimRazorLeafParticle_Step1(struct Sprite *);
static void AnimRazorLeafParticle_Step2(struct Sprite *);
static void AnimLeechSeed(struct Sprite *);
static void AnimLeechSeed_Step(struct Sprite *);
static void AnimLeechSeedSprouts(struct Sprite *);
static void AnimTranslateLinearSingleSineWave(struct Sprite *);
static void AnimTranslateLinearSingleSineWave_Step(struct Sprite *);
static void AnimConstrictBinding(struct Sprite *);
static void AnimConstrictBinding_Step1(struct Sprite *);
static void AnimConstrictBinding_Step2(struct Sprite *);
static void AnimMimicOrb(struct Sprite *);
static void AnimIngrainRoot(struct Sprite *);
static void AnimFrenzyPlantRoot(struct Sprite *);
static void AnimRootFlickerOut(struct Sprite *);
static void AnimIngrainOrb(struct Sprite *);
static void AnimPresent(struct Sprite *);
static void AnimKnockOffItem(struct Sprite *);
static void AnimPresentHealParticle(struct Sprite *);
static void AnimItemSteal(struct Sprite *);
static void AnimItemSteal_Step1(struct Sprite *);
static void AnimItemSteal_Step2(struct Sprite *);
static void AnimItemSteal_Step3(struct Sprite *);
static void AnimTrickBag(struct Sprite *);
static void AnimTrickBag_Step1(struct Sprite *);
static void AnimTrickBag_Step2(struct Sprite *);
static void AnimTrickBag_Step3(struct Sprite *);
static void AnimFlyingParticle(struct Sprite *);
static void AnimFlyingParticle_Step(struct Sprite *);
static void AnimNeedleArmSpike(struct Sprite *);
static void AnimNeedleArmSpike_Step(struct Sprite *);
static void AnimMoveTwisterParticle_Step(struct Sprite *);
static void AnimTask_LeafBlade_Step(u8);
static void AnimTask_DuplicateAndShrinkToPos_Step1(u8);
static void AnimTask_DuplicateAndShrinkToPos_Step2(u8);
static s16 LeafBladeGetPosFactor(struct Sprite *);
static void AnimTask_LeafBlade_Step2(struct Task *, u8);
static void AnimTask_LeafBlade_Step2_Callback(struct Sprite *);

const union AnimCmd gPowderParticlesAnimCmds[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(2, 5),
    ANIMCMD_FRAME(4, 5),
    ANIMCMD_FRAME(6, 5),
    ANIMCMD_FRAME(8, 5),
    ANIMCMD_FRAME(10, 5),
    ANIMCMD_FRAME(12, 5),
    ANIMCMD_FRAME(14, 5),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gPowderParticlesAnimTable[] =
{
    gPowderParticlesAnimCmds,
};

const struct SpriteTemplate gSleepPowderParticleSpriteTemplate =
{
    .tileTag = ANIM_TAG_SLEEP_POWDER,
    .paletteTag = ANIM_TAG_SLEEP_POWDER,
    .oam = &gOamData_AffineOff_ObjNormal_8x16,
    .anims = gPowderParticlesAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMovePowderParticle,
};

const struct SpriteTemplate gStunSporeParticleSpriteTemplate =
{
    .tileTag = ANIM_TAG_STUN_SPORE,
    .paletteTag = ANIM_TAG_STUN_SPORE,
    .oam = &gOamData_AffineOff_ObjNormal_8x16,
    .anims = gPowderParticlesAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMovePowderParticle,
};

const struct SpriteTemplate gPoisonPowderParticleSpriteTemplate =
{
    .tileTag = ANIM_TAG_POISON_POWDER,
    .paletteTag = ANIM_TAG_POISON_POWDER,
    .oam = &gOamData_AffineOff_ObjNormal_8x16,
    .anims = gPowderParticlesAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMovePowderParticle,
};

const union AnimCmd gSolarBeamBigOrbAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

const union AnimCmd gSolarBeamBigOrbAnimCmds2[] =
{
    ANIMCMD_FRAME(1, 1),
    ANIMCMD_END,
};

const union AnimCmd gSolarBeamBigOrbAnimCmds3[] =
{
    ANIMCMD_FRAME(2, 1),
    ANIMCMD_END,
};

const union AnimCmd gSolarBeamBigOrbAnimCmds4[] =
{
    ANIMCMD_FRAME(3, 1),
    ANIMCMD_END,
};

const union AnimCmd gSolarBeamBigOrbAnimCmds5[] =
{
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END,
};

const union AnimCmd gSolarBeamBigOrbAnimCmds6[] =
{
    ANIMCMD_FRAME(5, 1),
    ANIMCMD_END,
};

const union AnimCmd gSolarBeamBigOrbAnimCmds7[] =
{
    ANIMCMD_FRAME(6, 1),
    ANIMCMD_END,
};

const union AnimCmd gSolarBeamSmallOrbAnimCms[] =
{
    ANIMCMD_FRAME(7, 1),
    ANIMCMD_END,
};

const union AnimCmd gPowerAbsorptionOrbAnimCmds[] =
{
    ANIMCMD_FRAME(8, 1),
    ANIMCMD_END,
};

const union AnimCmd *const gSolarBeamBigOrbAnimTable[] =
{
    gSolarBeamBigOrbAnimCmds1,
    gSolarBeamBigOrbAnimCmds2,
    gSolarBeamBigOrbAnimCmds3,
    gSolarBeamBigOrbAnimCmds4,
    gSolarBeamBigOrbAnimCmds5,
    gSolarBeamBigOrbAnimCmds6,
    gSolarBeamBigOrbAnimCmds7,
};

const union AnimCmd *const gSolarBeamSmallOrbAnimTable[] =
{
    gSolarBeamSmallOrbAnimCms,
};

const union AnimCmd *const gPowerAbsorptionOrbAnimTable[] =
{
    gPowerAbsorptionOrbAnimCmds,
};

const union AffineAnimCmd gPowerAbsorptionOrbAffineAnimCmds[] = {
    AFFINEANIMCMD_FRAME(-5, -5, 0, 1),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gPowerAbsorptionOrbAffineAnimTable[] = {
    gPowerAbsorptionOrbAffineAnimCmds,
};

const struct SpriteTemplate gPowerAbsorptionOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_ORBS,
    .paletteTag = ANIM_TAG_ORBS,
    .oam = &gOamData_AffineNormal_ObjBlend_16x16,
    .anims = gPowerAbsorptionOrbAnimTable,
    .images = NULL,
    .affineAnims = gPowerAbsorptionOrbAffineAnimTable,
    .callback = AnimPowerAbsorptionOrb,
};

const struct SpriteTemplate gSolarBeamBigOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_ORBS,
    .paletteTag = ANIM_TAG_ORBS,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gSolarBeamBigOrbAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSolarBeamBigOrb,
};

const struct SpriteTemplate gSolarBeamSmallOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_ORBS,
    .paletteTag = ANIM_TAG_ORBS,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gSolarBeamSmallOrbAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSolarBeamSmallOrb,
};

const union AffineAnimCmd gStockpileAbsorptionOrbAffineCmds[] = {
    AFFINEANIMCMD_FRAME(320, 320, 0, 0),
    AFFINEANIMCMD_FRAME(-14, -14, 0, 1),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd *const gStockpileAbsorptionOrbAffineAnimTable[] = {
    gStockpileAbsorptionOrbAffineCmds,
};

const struct SpriteTemplate gStockpileAbsorptionOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_GRAY_ORB,
    .paletteTag = ANIM_TAG_GRAY_ORB,
    .oam = &gOamData_AffineDouble_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gStockpileAbsorptionOrbAffineAnimTable,
    .callback = AnimPowerAbsorptionOrb,
};

const union AffineAnimCmd gAbsorptionOrbAffineAnimCmds[] = {
    AFFINEANIMCMD_FRAME(-5, -5, 0, 1),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gAbsorptionOrbAffineAnimTable[] = {
    gAbsorptionOrbAffineAnimCmds,
};

const struct SpriteTemplate gAbsorptionOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_ORBS,
    .paletteTag = ANIM_TAG_ORBS,
    .oam = &gOamData_AffineNormal_ObjBlend_16x16,
    .anims = gPowerAbsorptionOrbAnimTable,
    .images = NULL,
    .affineAnims = gAbsorptionOrbAffineAnimTable,
    .callback = AnimAbsorptionOrb,
};

const struct SpriteTemplate gHyperBeamOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_ORBS,
    .paletteTag = ANIM_TAG_ORBS,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gSolarBeamBigOrbAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimHyperBeamOrb,
};

const union AnimCmd gLeechSeedAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

const union AnimCmd gLeechSeedAnimCmds2[] =
{
    ANIMCMD_FRAME(4, 7),
    ANIMCMD_FRAME(8, 7),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gLeechSeedAnimTable[] =
{
    gLeechSeedAnimCmds1,
    gLeechSeedAnimCmds2,
};

const struct SpriteTemplate gLeechSeedSpriteTemplate =
{
    .tileTag = ANIM_TAG_SEED,
    .paletteTag = ANIM_TAG_SEED,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gLeechSeedAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimLeechSeed,
};

const union AnimCmd gSporeParticleAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

const union AnimCmd gSporeParticleAnimCmds2[] =
{
    ANIMCMD_FRAME(4, 7),
    ANIMCMD_END,
};

const union AnimCmd *const gSporeParticleAnimTable[] =
{
    gSporeParticleAnimCmds1,
    gSporeParticleAnimCmds2,
};

const struct SpriteTemplate gSporeParticleSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPORE,
    .paletteTag = ANIM_TAG_SPORE,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gSporeParticleAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSporeParticle,
};

const union AnimCmd gPetalDanceBigFlowerAnimCmds[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

const union AnimCmd gPetalDanceSmallFlowerAnimCmds[] =
{
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END,
};

const union AnimCmd *const gPetalDanceBigFlowerAnimTable[] =
{
    gPetalDanceBigFlowerAnimCmds,
};

const union AnimCmd *const gPetalDanceSmallFlowerAnimTable[] =
{
    gPetalDanceSmallFlowerAnimCmds,
};

const struct SpriteTemplate gPetalDanceBigFlowerSpriteTemplate =
{
    .tileTag = ANIM_TAG_FLOWER,
    .paletteTag = ANIM_TAG_FLOWER,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gPetalDanceBigFlowerAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimPetalDanceBigFlower,
};

const struct SpriteTemplate gPetalDanceSmallFlowerSpriteTemplate =
{
    .tileTag = ANIM_TAG_FLOWER,
    .paletteTag = ANIM_TAG_FLOWER,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gPetalDanceSmallFlowerAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimPetalDanceSmallFlower,
};

const union AnimCmd gRazorLeafParticleAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(4, 5),
    ANIMCMD_FRAME(8, 5),
    ANIMCMD_FRAME(12, 5),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(20, 5),
    ANIMCMD_FRAME(16, 5),
    ANIMCMD_FRAME(12, 5),
    ANIMCMD_FRAME(8, 5),
    ANIMCMD_FRAME(4, 5),
    ANIMCMD_JUMP(0),
};

const union AnimCmd gRazorLeafParticleAnimCmds2[] =
{
    ANIMCMD_FRAME(24, 5),
    ANIMCMD_FRAME(28, 5),
    ANIMCMD_FRAME(32, 5),
    ANIMCMD_END,
};

const union AnimCmd *const gRazorLeafParticleAnimTable[] =
{
    gRazorLeafParticleAnimCmds1,
    gRazorLeafParticleAnimCmds2,
};

const struct SpriteTemplate gRazorLeafParticleSpriteTemplate =
{
    .tileTag = ANIM_TAG_LEAF,
    .paletteTag = ANIM_TAG_LEAF,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gRazorLeafParticleAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRazorLeafParticle,
};

const struct SpriteTemplate gTwisterLeafSpriteTemplate =
{
    .tileTag = ANIM_TAG_LEAF,
    .paletteTag = ANIM_TAG_LEAF,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gRazorLeafParticleAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMoveTwisterParticle,
};

const union AnimCmd gRazorLeafCutterAnimCmds[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(0, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 3, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 3, .vFlip = TRUE),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gRazorLeafCutterAnimTable[] =
{
    gRazorLeafCutterAnimCmds,
};

const struct SpriteTemplate gRazorLeafCutterSpriteTemplate =
{
    .tileTag = ANIM_TAG_RAZOR_LEAF,
    .paletteTag = ANIM_TAG_RAZOR_LEAF,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = gRazorLeafCutterAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimTranslateLinearSingleSineWave,
};

const union AffineAnimCmd gSwiftStarAffineAnimCmds[] = {
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gSwiftStarAffineAnimTable[] = {
    gSwiftStarAffineAnimCmds,
};

const struct SpriteTemplate gSwiftStarSpriteTemplate =
{
    .tileTag = ANIM_TAG_YELLOW_STAR,
    .paletteTag = ANIM_TAG_YELLOW_STAR,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSwiftStarAffineAnimTable,
    .callback = AnimTranslateLinearSingleSineWave,
};

static const union AnimCmd sAnim_ConstrictBinding[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(64, 4),
    ANIMCMD_FRAME(96, 4),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_ConstrictBinding_Flipped[] =
{
    ANIMCMD_FRAME(0,  4, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(64, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(96, 4, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_ConstrictBinding[] =
{
    sAnim_ConstrictBinding,
    sAnim_ConstrictBinding_Flipped,
};

static const union AffineAnimCmd sAffineAnim_ConstrictBinding[] = {
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(-11, 0, 0, 6),
    AFFINEANIMCMD_FRAME(11, 0, 0, 6),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_ConstrictBinding_Flipped[] = {
    AFFINEANIMCMD_FRAME(-0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(11, 0, 0, 6),
    AFFINEANIMCMD_FRAME(-11, 0, 0, 6),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_ConstrictBinding[] = {
    sAffineAnim_ConstrictBinding,
    sAffineAnim_ConstrictBinding_Flipped,
};

const struct SpriteTemplate gConstrictBindingSpriteTemplate =
{
    .tileTag = ANIM_TAG_TENDRILS,
    .paletteTag = ANIM_TAG_TENDRILS,
    .oam = &gOamData_AffineNormal_ObjNormal_64x32,
    .anims = sAnims_ConstrictBinding,
    .images = NULL,
    .affineAnims = sAffineAnims_ConstrictBinding,
    .callback = AnimConstrictBinding,
};

const union AffineAnimCmd gMimicOrbAffineAnimCmds1[] = {
    AFFINEANIMCMD_FRAME(0, 0, 0, 0),
    AFFINEANIMCMD_FRAME(48, 48, 0, 14),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gMimicOrbAffineAnimCmds2[] = {
    AFFINEANIMCMD_FRAME(-16, -16, 0, 1),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gMimicOrbAffineAnimTable[] = {
    gMimicOrbAffineAnimCmds1,
    gMimicOrbAffineAnimCmds2,
};

const struct SpriteTemplate gMimicOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_ORBS,
    .paletteTag = ANIM_TAG_ORBS,
    .oam = &gOamData_AffineDouble_ObjNormal_16x16,
    .anims = gPowerAbsorptionOrbAnimTable,
    .images = NULL,
    .affineAnims = gMimicOrbAffineAnimTable,
    .callback = AnimMimicOrb,
};

const union AnimCmd gIngrainRootAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 7),
    ANIMCMD_FRAME(16, 7),
    ANIMCMD_FRAME(32, 7),
    ANIMCMD_FRAME(48, 7),
    ANIMCMD_END,
};

const union AnimCmd gIngrainRootAnimCmds2[] =
{
    ANIMCMD_FRAME(0, 7, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 7, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 7, .hFlip = TRUE),
    ANIMCMD_FRAME(48, 7, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd gIngrainRootAnimCmds3[] =
{
    ANIMCMD_FRAME(0, 7),
    ANIMCMD_FRAME(16, 7),
    ANIMCMD_FRAME(32, 7),
    ANIMCMD_END,
};

const union AnimCmd gIngrainRootAnimCmds4[] =
{
    ANIMCMD_FRAME(0, 7, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 7, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 7, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd *const gIngrainRootAnimTable[] =
{
    gIngrainRootAnimCmds1,
    gIngrainRootAnimCmds2,
    gIngrainRootAnimCmds3,
    gIngrainRootAnimCmds4,
};

const struct SpriteTemplate gIngrainRootSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROOTS,
    .paletteTag = ANIM_TAG_ROOTS,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gIngrainRootAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimIngrainRoot,
};

const struct SpriteTemplate gFrenzyPlantRootSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROOTS,
    .paletteTag = ANIM_TAG_ROOTS,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gIngrainRootAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFrenzyPlantRoot,
};

const union AnimCmd gIngrainOrbAnimCmds[] =
{
    ANIMCMD_FRAME(3, 3),
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gIngrainOrbAnimTable[] =
{
    gIngrainOrbAnimCmds,
};

const struct SpriteTemplate gIngrainOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_ORBS,
    .paletteTag = ANIM_TAG_ORBS,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gIngrainOrbAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimIngrainOrb,
};

const union AnimCmd gFallingBagAnimCmds[] =
{
    ANIMCMD_FRAME(0, 30),
    ANIMCMD_END,
};

const union AnimCmd *const gFallingBagAnimTable[] =
{
    gFallingBagAnimCmds,
};

const union AffineAnimCmd gFallingBagAffineAnimCmds1[] = {
    AFFINEANIMCMD_FRAME(0, 0, -4, 10),
    AFFINEANIMCMD_FRAME(0, 0, 4, 20),
    AFFINEANIMCMD_FRAME(0, 0, -4, 10),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gFallingBagAffineAnimCmds2[] = {
    AFFINEANIMCMD_FRAME(0, 0, -1, 2),
    AFFINEANIMCMD_FRAME(0, 0, 1, 4),
    AFFINEANIMCMD_FRAME(0, 0, -1, 4),
    AFFINEANIMCMD_FRAME(0, 0, 1, 4),
    AFFINEANIMCMD_FRAME(0, 0, -1, 4),
    AFFINEANIMCMD_FRAME(0, 0, 1, 2),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gFallingBagAffineAnimTable[] = {
    gFallingBagAffineAnimCmds1,
    gFallingBagAffineAnimCmds2,
};

const struct SpriteTemplate gPresentSpriteTemplate =
{
    .tileTag = ANIM_TAG_ITEM_BAG,
    .paletteTag = ANIM_TAG_ITEM_BAG,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gFallingBagAnimTable,
    .images = NULL,
    .affineAnims = gFallingBagAffineAnimTable,
    .callback = AnimPresent,
};

const struct SpriteTemplate gKnockOffItemSpriteTemplate =
{
    .tileTag = ANIM_TAG_ITEM_BAG,
    .paletteTag = ANIM_TAG_ITEM_BAG,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gFallingBagAnimTable,
    .images = NULL,
    .affineAnims = gFallingBagAffineAnimTable,
    .callback = AnimKnockOffItem,
};

const union AnimCmd gPresentHealParticleAnimCmds[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(4, 4),
    ANIMCMD_FRAME(8, 4),
    ANIMCMD_FRAME(12, 4),
    ANIMCMD_END,
};

const union AnimCmd *const gPresentHealParticleAnimTable[] =
{
    gPresentHealParticleAnimCmds,
};

const struct SpriteTemplate gPresentHealParticleSpriteTemplate =
{
    .tileTag = ANIM_TAG_GREEN_SPARKLE,
    .paletteTag = ANIM_TAG_GREEN_SPARKLE,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gPresentHealParticleAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimPresentHealParticle,
};

const struct SpriteTemplate gItemStealSpriteTemplate =
{
    .tileTag = ANIM_TAG_ITEM_BAG,
    .paletteTag = ANIM_TAG_ITEM_BAG,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gFallingBagAnimTable,
    .images = NULL,
    .affineAnims = gFallingBagAffineAnimTable,
    .callback = AnimItemSteal,
};

const union AffineAnimCmd gTrickBagAffineAnimCmds1[] = {
    AFFINEANIMCMD_FRAME(0, 0, 0, 3),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gTrickBagAffineAnimCmds2[] = {
    AFFINEANIMCMD_FRAME(0, -10, 0, 3),
    AFFINEANIMCMD_FRAME(0, -6, 0, 3),
    AFFINEANIMCMD_FRAME(0, -2, 0, 3),
    AFFINEANIMCMD_FRAME(0, 0, 0, 3),
    AFFINEANIMCMD_FRAME(0, 2, 0, 3),
    AFFINEANIMCMD_FRAME(0, 6, 0, 3),
    AFFINEANIMCMD_FRAME(0, 10, 0, 3),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gTrickBagAffineAnimTable[] = {
    gTrickBagAffineAnimCmds1,
    gTrickBagAffineAnimCmds2,
    gFallingBagAffineAnimCmds1,
    gFallingBagAffineAnimCmds2,
};

const struct SpriteTemplate gTrickBagSpriteTemplate =
{
    .tileTag = ANIM_TAG_ITEM_BAG,
    .paletteTag = ANIM_TAG_ITEM_BAG,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gFallingBagAnimTable,
    .images = NULL,
    .affineAnims = gTrickBagAffineAnimTable,
    .callback = AnimTrickBag,
};

const s8 gTrickBagCoordinates[][3] =
{
    {5, 24,   1},
    {0,  4,   0},
    {8, 16,  -1},
    {0,  2,   0},
    {8, 16,   1},
    {0,  2,   0},
    {8, 16,   1},
    {0,  2,   0},
    {8, 16,   1},
    {0, 16,   0},
    {0,  0, 127},
};

const union AnimCmd gLeafBladeAnimCmds1[] =
{
    ANIMCMD_FRAME(28, 1),
    ANIMCMD_END,
};

const union AnimCmd gLeafBladeAnimCmds2[] =
{
    ANIMCMD_FRAME(32, 1),
    ANIMCMD_END,
};

const union AnimCmd gLeafBladeAnimCmds3[] =
{
    ANIMCMD_FRAME(20, 1),
    ANIMCMD_END,
};

const union AnimCmd gLeafBladeAnimCmds4[] =
{
    ANIMCMD_FRAME(28, 1, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd gLeafBladeAnimCmds5[] =
{
    ANIMCMD_FRAME(16, 1),
    ANIMCMD_END,
};

const union AnimCmd gLeafBladeAnimCmds6[] =
{
    ANIMCMD_FRAME(16, 1, .hFlip = TRUE),
    ANIMCMD_END,
};

const union AnimCmd gLeafBladeAnimCmds7[] =
{
    ANIMCMD_FRAME(28, 1),
    ANIMCMD_END,
};

const union AnimCmd *const gLeafBladeAnimTable[] =
{
    gLeafBladeAnimCmds1,
    gLeafBladeAnimCmds2,
    gLeafBladeAnimCmds3,
    gLeafBladeAnimCmds4,
    gLeafBladeAnimCmds5,
    gLeafBladeAnimCmds6,
    gLeafBladeAnimCmds7,
};

const struct SpriteTemplate gLeafBladeSpriteTemplate =
{
    .tileTag = ANIM_TAG_LEAF,
    .paletteTag = ANIM_TAG_LEAF,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gLeafBladeAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

const union AffineAnimCmd gAromatherapyBigFlowerAffineAnimCmds[] = {
    AFFINEANIMCMD_FRAME(256, 256, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 4, 1),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd *const gAromatherapyBigFlowerAffineAnimTable[] = {
    gAromatherapyBigFlowerAffineAnimCmds,
};

const struct SpriteTemplate gAromatherapySmallFlowerSpriteTemplate =
{
    .tileTag = ANIM_TAG_FLOWER,
    .paletteTag = ANIM_TAG_FLOWER,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gPetalDanceSmallFlowerAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFlyingParticle,
};

const struct SpriteTemplate gAromatherapyBigFlowerSpriteTemplate =
{
    .tileTag = ANIM_TAG_FLOWER,
    .paletteTag = ANIM_TAG_FLOWER,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gPetalDanceBigFlowerAnimTable,
    .images = NULL,
    .affineAnims = gAromatherapyBigFlowerAffineAnimTable,
    .callback = AnimFlyingParticle,
};

const union AffineAnimCmd gSilverWindBigSparkAffineAnimCmds[] = {
    AFFINEANIMCMD_FRAME(256, 256, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, -10, 1),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd gSilverWindMediumSparkAffineAnimCmds[] = {
    AFFINEANIMCMD_FRAME(192, 192, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, -12, 1),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd gSilverWindSmallSparkAffineAnimCmds[] = {
    AFFINEANIMCMD_FRAME(143, 143, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, -15, 1),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd *const gSilverWindBigSparkAffineAnimTable[] = {
    gSilverWindBigSparkAffineAnimCmds,
};

const union AffineAnimCmd *const gSilverWindMediumSparkAffineAnimTable[] = {
    gSilverWindMediumSparkAffineAnimCmds,
};

const union AffineAnimCmd *const gSilverWindSmallSparkAffineAnimTable[] = {
    gSilverWindSmallSparkAffineAnimCmds,
};

const struct SpriteTemplate gSilverWindBigSparkSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARKLE_6,
    .paletteTag = ANIM_TAG_SPARKLE_6,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSilverWindBigSparkAffineAnimTable,
    .callback = AnimFlyingParticle,
};

const struct SpriteTemplate gSilverWindMediumSparkSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARKLE_6,
    .paletteTag = ANIM_TAG_SPARKLE_6,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSilverWindMediumSparkAffineAnimTable,
    .callback = AnimFlyingParticle,
};

const struct SpriteTemplate gSilverWindSmallSparkSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPARKLE_6,
    .paletteTag = ANIM_TAG_SPARKLE_6,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSilverWindSmallSparkAffineAnimTable,
    .callback = AnimFlyingParticle,
};

const u16 gMagicalLeafBlendColors[] =
{
    RGB_RED,
    RGB(31, 19, 0),
    RGB_YELLOW,
    RGB_GREEN,
    RGB(5, 14, 31),
    RGB(22, 10, 31),
    RGB(22, 21, 31),
};

const struct SpriteTemplate gNeedleArmSpikeSpriteTemplate =
{
    .tileTag = ANIM_TAG_GREEN_SPIKE,
    .paletteTag = ANIM_TAG_GREEN_SPIKE,
    .oam = &gOamData_AffineNormal_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimNeedleArmSpike,
};

#define sDuration   data[0]
#define sFallSpeed  data[1]
#define sFallY      data[2] // 8 bits of fraction
#define sAmplitude  data[3]
#define sAngleSpeed data[4]
#define sAngle      data[5]

// Animates the falling particles that horizontally wave back and forth.
// Used by Sleep Powder, Stun Spore, and Poison Powder.
static void AnimMovePowderParticle(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, yVelocity, waveAmplitude, waveSpeed);

    sprite->x += cmd->x;
    sprite->y += cmd->y;
    sprite->sDuration = cmd->duration;
    sprite->sFallSpeed = cmd->yVelocity;

    if (GetBattlerSide(gBattleAnimAttacker))
        sprite->sAmplitude = -cmd->waveAmplitude;
    else
        sprite->sAmplitude = cmd->waveAmplitude;

    sprite->sAngleSpeed = cmd->waveSpeed;
    sprite->callback = AnimMovePowderParticle_Step;
}

static void AnimMovePowderParticle_Step(struct Sprite *sprite)
{
    if (sprite->sDuration > 0)
    {
        sprite->sDuration--;
        sprite->y2 = sprite->sFallY >> 8;
        sprite->sFallY += sprite->sFallSpeed;
        sprite->x2 = Sin(sprite->sAngle, sprite->sAmplitude);
        sprite->sAngle = (sprite->sAngle + sprite->sAngleSpeed) & 0xFF;
    }
    else
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sDuration
#undef sFallSpeed
#undef sFallY
#undef sAmplitude
#undef sAngleSpeed
#undef sAngle

// Moves an energy orb towards the center of the mon.
static void AnimPowerAbsorptionOrb(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
}

// Moves an orb in a straight line towards the target mon.
static void AnimSolarBeamBigOrb(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, animation);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    StartSpriteAnim(sprite, cmd->animation);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sAngle data[5]

// Moves a small orb in a wavy pattern towards the target mon.
// The small orb "circles" the big orbs in AnimSolarBeamBigOrb.
static void AnimSolarBeamSmallOrb(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, waveOffset);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    InitAnimLinearTranslation(sprite);
    sprite->sAngle = cmd->waveOffset;
    sprite->callback = AnimSolarBeamSmallOrb_Step;
    sprite->callback(sprite);
}

static void AnimSolarBeamSmallOrb_Step(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
    {
        DestroySprite(sprite);
    }
    else
    {
        if (sprite->sAngle > 0x7F)
            sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) + 1;
        else
            sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) + 6;

        sprite->x2 += Sin(sprite->sAngle, 5);
        sprite->y2 += Cos(sprite->sAngle, 14);
        sprite->sAngle = (sprite->sAngle + 15) & 0xFF;
    }
}

#undef sAngle

#define tTimer data[0]
#define tCount data[1]

// Creates 15 small secondary orbs used in the SolarBeam anim effect.
// There is a 7-frame delay between each of them.
// No args.
void AnimTask_CreateSmallSolarBeamOrbs(u8 taskId)
{
    if (--gTasks[taskId].tTimer == -1)
    {
        gTasks[taskId].tCount++;
        gTasks[taskId].tTimer = 6;
        // See AnimSolarBeamSmallOrb for how to interpret these.
        gBattleAnimArgs[0] = 15;
        gBattleAnimArgs[1] = 0;
        gBattleAnimArgs[2] = 80;
        gBattleAnimArgs[3] = 0;
        CreateSpriteAndAnimate(&gSolarBeamSmallOrbSpriteTemplate, 0, 0, GetBattlerSpriteSubpriority(gBattleAnimTarget) + 1);
    }

    if (gTasks[taskId].tCount == 15)
        DestroyAnimVisualTask(taskId);
}

#undef tTimer
#undef tCount

// Moves an orb from the target mon to the attacking mon in an arc-like fashion.
static void AnimAbsorptionOrb(struct Sprite *sprite)
{
    CMD_ARGS(x, y, waveAmplitude, wavePeriod);

    InitSpritePosToAnimTarget(sprite, TRUE);
    sprite->sTransl_Duration = cmd->wavePeriod;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sTransl_ArcAmpl = cmd->waveAmplitude;
    InitAnimArcTranslation(sprite);
    sprite->callback = AnimAbsorptionOrb_Step;
}

static void AnimAbsorptionOrb_Step(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
        DestroyAnimSprite(sprite);
}

#define sAngle       data[5]
#define sSubpriority data[6]

// Moves an orb in a wave-like fashion towards the target mon. The wave's
// properties and the sprite anim are randomly determined.
static void AnimHyperBeamOrb(struct Sprite *sprite)
{
    u16 speed;
    u16 animNum = Random2();

    StartSpriteAnim(sprite, animNum % 8);
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x -= 20;
    else
        sprite->x += 20;

    speed = Random2();
    sprite->sTransl_Speed = (speed & 31) + 64;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    InitAnimFastLinearTranslationWithSpeed(sprite);
    sprite->sAngle = Random2() & 0xFF;
    sprite->sSubpriority = sprite->subpriority;
    sprite->callback = AnimHyperBeamOrb_Step;
    sprite->callback(sprite);
}

static void AnimHyperBeamOrb_Step(struct Sprite *sprite)
{
    if (AnimFastTranslateLinear(sprite))
    {
        DestroyAnimSprite(sprite);
    }
    else
    {
        sprite->y2 += Cos(sprite->sAngle, 12);
        if (sprite->sAngle < 0x7F)
            sprite->subpriority = sprite->sSubpriority;
        else
            sprite->subpriority = sprite->sSubpriority + 1;

        sprite->sAngle += 24;
        sprite->sAngle &= 0xFF;
    }
}

#undef sAngle
#undef sSubpriority

// seed (sprouts a sapling from a seed.)
// Used by Leech Seed.
static void AnimLeechSeed(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, targetX, targetY, duration, waveAmplitude);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X) + cmd->targetX;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + cmd->targetY;
    sprite->sTransl_ArcAmpl = cmd->waveAmplitude;
    InitAnimArcTranslation(sprite);
    sprite->callback = AnimLeechSeed_Step;
}

static void AnimLeechSeed_Step(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
    {
        sprite->invisible = TRUE;
        sprite->sWait_Duration = 10;
        sprite->callback = WaitAnimForDuration;
        StoreSpriteCallbackInData6(sprite, AnimLeechSeedSprouts);
    }
}

static void AnimLeechSeedSprouts(struct Sprite *sprite)
{
    sprite->invisible = FALSE;
    StartSpriteAnim(sprite, 1);
    sprite->sWait_Duration = 60;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sDuration data[0]
#define sAngle    data[1]
#define sFallY    data[2] // 8 bits of fraction

// Moves a spore particle in a halo around the target mon.
// The sprite's priority is updated to give the effect of going
// behind the mon's sprite.
static void AnimSporeParticle(struct Sprite *sprite)
{
    CMD_ARGS(x, y, waveOffset, duration, blend);

    InitSpritePosToAnimTarget(sprite, TRUE);
    StartSpriteAnim(sprite, cmd->blend);
    if (cmd->blend == TRUE)
        sprite->oam.objMode = ST_OAM_OBJ_BLEND;

    sprite->sDuration = cmd->duration;
    sprite->sAngle = cmd->waveOffset;
    sprite->callback = AnimSporeParticle_Step;
    sprite->callback(sprite);
}

static void AnimSporeParticle_Step(struct Sprite *sprite)
{
    sprite->x2 = Sin(sprite->sAngle, 32);
    sprite->y2 = Cos(sprite->sAngle, -3) + ((sprite->sFallY += 24) >> 8);
    if ((u16)(sprite->sAngle - 0x40) < 0x80)
    {
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimTarget);
    }
    else
    {
        u8 priority = GetBattlerSpriteBGPriority(gBattleAnimTarget) + 1;
        if (priority > 3)
            priority = 3;

        sprite->oam.priority = priority;
    }

    sprite->sAngle += 2;
    sprite->sAngle &= 0xFF;
    if (--sprite->sDuration == -1)
        DestroyAnimSprite(sprite);
}

#undef sDuration
#undef sAngle
#undef sFallY

// In a double battle, Updates the mon sprite background priorities to allow
// the circling effect controlled by AnimSporeParticle.
// No args.
void AnimTask_SporeDoubleBattle(u8 taskId)
{
    if (IsContest() || !IsDoubleBattle())
    {
        DestroyAnimVisualTask(taskId);
    }
    else
    {
        if (GetBattlerSpriteBGPriorityRank(gBattleAnimTarget) == 1)
            SetAnimBgAttribute(2, BG_ANIM_PRIORITY, 3);
        else
            SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);

        DestroyAnimVisualTask(taskId);
    }
}

#define sAngle data[5]

// Rotates a big flower around the attacking mon, and slowly floats
// downward.
static void AnimPetalDanceBigFlower(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, targetY, duration);

    InitSpritePosToAnimAttacker(sprite, FALSE);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    InitAnimLinearTranslation(sprite);
    sprite->sAngle = 0x40;
    sprite->callback = AnimPetalDanceBigFlower_Step;
    sprite->callback(sprite);
}

static void AnimPetalDanceBigFlower_Step(struct Sprite *sprite)
{
    if (!AnimTranslateLinear(sprite))
    {
        sprite->x2 += Sin(sprite->sAngle, 32);
        sprite->y2 += Cos(sprite->sAngle, -5);
        if ((u16)(sprite->sAngle - 0x40) < 0x80)
            sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker) - 1;
        else
            sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker) + 1;

        sprite->sAngle = (sprite->sAngle + 5) & 0xFF;
    }
    else
    {
        DestroyAnimSprite(sprite);
    }
}

// Slowly floats a small flower downard, while swaying from right to left.
static void AnimPetalDanceSmallFlower(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, targetY, duration);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    InitAnimLinearTranslation(sprite);
    sprite->sAngle = 0x40;
    sprite->callback = AnimPetalDanceSmallFlower_Step;
    sprite->callback(sprite);
}

static void AnimPetalDanceSmallFlower_Step(struct Sprite *sprite)
{
    if (!AnimTranslateLinear(sprite))
    {
        sprite->x2 += Sin(sprite->sAngle, 8);
        if ((u16)(sprite->sAngle - 59) < 5 || (u16)(sprite->sAngle - 187) < 5)
            sprite->oam.matrixNum ^= ST_OAM_HFLIP;

        sprite->sAngle += 5;
        sprite->sAngle &= 0xFF;
    }
    else
    {
       DestroyAnimSprite(sprite);
    }
}

#undef sAngle

#define sSpeedX   data[0]
#define sAngle    data[0]
#define sSpeedY   data[1]
#define sTimer    data[1]
#define sDuration data[2]

// Shoots a leaf upward, then floats it downward while swaying back and forth.
static void AnimRazorLeafParticle(struct Sprite *sprite)
{
    CMD_ARGS(upwardDeltaX, upwardDeltaY, upwardDuration);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sSpeedX = cmd->upwardDeltaX;
    sprite->sSpeedY = cmd->upwardDeltaY;
    sprite->sDuration = cmd->upwardDuration;
    sprite->callback = AnimRazorLeafParticle_Step1;
}

static void AnimRazorLeafParticle_Step1(struct Sprite *sprite)
{
    if (!sprite->sDuration)
    {
        if (sprite->sSpeedY & 1)
        {
            sprite->sAngle = 0x80;
            sprite->sTimer = 0;
            sprite->sDuration = 0;
        }
        else
        {
            sprite->sAngle = 0;
            sprite->sTimer = 0;
            sprite->sDuration = 0;
        }
        sprite->callback = AnimRazorLeafParticle_Step2;
    }
    else
    {
        sprite->sDuration--;
        sprite->x += sprite->sSpeedX;
        sprite->y += sprite->sSpeedY;
    }
}

static void AnimRazorLeafParticle_Step2(struct Sprite *sprite)
{
    if (GetBattlerSide(gBattleAnimAttacker))
        sprite->x2 = -Sin(sprite->sAngle, 25);
    else
        sprite->x2 = Sin(sprite->sAngle, 25);

    sprite->sAngle += 2;
    sprite->sAngle &= 0xFF;
    sprite->sTimer++;
    if (!(sprite->sTimer & 1))
        sprite->y2++;

    if (sprite->sTimer > 80)
        DestroyAnimSprite(sprite);
}

#undef sSpeedX
#undef sAngle
#undef sSpeedY
#undef sTimer
#undef sDuration

#define sSameSide data[0] // Flickers out after the first wave if set

// Animates a sprite that moves linearly from one location to another, with a
// single-cycle sine wave added to the y position along the way.
// Used by Razor Leaf and Magical Leaf.
static void AnimTranslateLinearSingleSineWave(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, targetX, targetY, duration, waveAmplitude, targetBoth);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;

    sprite->sTransl_Duration = cmd->duration;
    if (!cmd->targetBoth)
    {
        sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->targetX;
        sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    }
    else
    {
        SetAverageBattlerPositions(gBattleAnimTarget, TRUE, &sprite->sTransl_DestX, &sprite->sTransl_DestY);
        sprite->sTransl_DestX += cmd->targetX;
        sprite->sTransl_DestY += cmd->targetY;
    }

    sprite->sTransl_ArcAmpl = cmd->waveAmplitude;
    InitAnimArcTranslation(sprite);
    if (GetBattlerSide(gBattleAnimAttacker) == GetBattlerSide(gBattleAnimTarget))
        sprite->sSameSide = 1;
    else
        sprite->sSameSide = 0;

    sprite->callback = AnimTranslateLinearSingleSineWave_Step;
}

static void AnimTranslateLinearSingleSineWave_Step(struct Sprite *sprite)
{
    bool8 destroy = FALSE;
    s16 remainingFrames = sprite->sSameSide;
    s16 previousArcPhase = sprite->sTransl_ArcPhase;
    s16 arcPhase;

    sprite->sTransl_Duration = 1;
    TranslateAnimHorizontalArc(sprite);
    arcPhase = sprite->sTransl_ArcPhase;
    sprite->sSameSide = remainingFrames;
    if (previousArcPhase > 200 && arcPhase < 56 && sprite->oam.affineParam == 0)
        sprite->oam.affineParam++;

    if (sprite->oam.affineParam && sprite->sSameSide)
    {
        sprite->invisible ^= 1;
        sprite->oam.affineParam++;
        if (sprite->oam.affineParam == 30)
            destroy = TRUE;
    }

    if (sprite->x + sprite->x2 > DISPLAY_WIDTH + 16
     || sprite->x + sprite->x2 < -16
     || sprite->y + sprite->y2 > DISPLAY_HEIGHT
     || sprite->y + sprite->y2 < -16)
        destroy = TRUE;

    if (destroy)
        DestroyAnimSprite(sprite);
}

#undef sSameSide

#define sDuration     data[0]
#define sRiseDistance data[1] // 0xFF to keep rising
#define sAngleSpeed   data[2]
#define sAmplitude    data[3]
#define sSpeedUpTime  data[4] // Doubles the speed once sDuration is below this
#define sAngle        data[5]

// Animates particles in the Twister move animation.
void AnimMoveTwisterParticle(struct Sprite *sprite)
{
    CMD_ARGS(duration, distanceY, wavePeriod, waveAmplitude, speedUpOnFrame);

    if (IsDoubleBattle() == TRUE)
        SetAverageBattlerPositions(gBattleAnimTarget, TRUE, &sprite->x, &sprite->y);

    sprite->y += 32;
    sprite->sDuration = cmd->duration;
    sprite->sRiseDistance = cmd->distanceY;
    sprite->sAngleSpeed = cmd->wavePeriod;
    sprite->sAmplitude = cmd->waveAmplitude;
    sprite->sSpeedUpTime = cmd->speedUpOnFrame;
    sprite->callback = AnimMoveTwisterParticle_Step;
}

static void AnimMoveTwisterParticle_Step(struct Sprite *sprite)
{
    if (sprite->sRiseDistance == 0xFF)
    {
        sprite->y -= 2;
    }
    else if (sprite->sRiseDistance > 0)
    {
        sprite->y -= 2;
        sprite->sRiseDistance -= 2;
    }

    sprite->sAngle += sprite->sAngleSpeed;
    if (sprite->sDuration < sprite->sSpeedUpTime)
        sprite->sAngle += sprite->sAngleSpeed;

    sprite->sAngle &= 0xFF;
    sprite->x2 = Cos(sprite->sAngle, sprite->sAmplitude);
    sprite->y2 = Sin(sprite->sAngle, 5);
    if (sprite->sAngle < 0x80)
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimTarget) - 1;
    else
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimTarget) + 1;

    if (--sprite->sDuration == 0)
        DestroyAnimSprite(sprite);
}

#undef sDuration
#undef sRiseDistance
#undef sAngleSpeed
#undef sAmplitude
#undef sSpeedUpTime
#undef sAngle

#define sScale         data[0] // Never read
#define sTimer         data[1]
#define sShrinking     data[2]
#define sAffineAnimNum data[6]
#define sSqueezeCount  data[7]

// Squeezes a constricting "rope" several times via affine animations.
static void AnimConstrictBinding(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, affineAnimation, squeezes);

    InitSpritePosToAnimTarget(sprite, FALSE);
    sprite->affineAnimPaused = 1;
    StartSpriteAffineAnim(sprite, cmd->affineAnimation);
    sprite->sAffineAnimNum = cmd->affineAnimation;
    sprite->sSqueezeCount = cmd->squeezes;
    sprite->callback = AnimConstrictBinding_Step1;
}

static void AnimConstrictBinding_Step1(struct Sprite *sprite)
{
    u8 UNUSED spriteId;

    if ((u16)gBattleAnimArgs[ARG_RET_ID] == (u16)ANIM_ARG_END)
    {
        sprite->affineAnimPaused = 0;
        spriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
        sprite->sScale = 0x100;
        sprite->callback = AnimConstrictBinding_Step2;
    }
}

static void AnimConstrictBinding_Step2(struct Sprite *sprite)
{
    u8 UNUSED spriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
    if (!sprite->sShrinking)
        sprite->sScale += 11;
    else
        sprite->sScale -= 11;

    if (++sprite->sTimer == 6)
    {
        sprite->sTimer = 0;
        sprite->sShrinking ^= 1;
    }

    if (sprite->affineAnimEnded)
    {
        if (--sprite->sSqueezeCount > 0)
            StartSpriteAffineAnim(sprite, sprite->sAffineAnimNum);
        else
            DestroyAnimSprite(sprite);
    }
}

#undef sScale
#undef sTimer
#undef sShrinking
#undef sAffineAnimNum
#undef sSqueezeCount

#define tSpeedX          data[0]
#define tState           data[0]
#define tDuration        data[1]
#define tX               data[10]
#define tScale           data[11]
#define tTargetPriority  data[14]
#define tPartnerPriority data[15]

void AnimTask_ShrinkTargetCopy(u8 taskId)
{
    CMD_ARGS(speedX, duration);

    u8 spriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
    if (gSprites[spriteId].invisible)
    {
        DestroyAnimVisualTask(taskId);
    }
    else
    {
        PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_BLEND);
        gTasks[taskId].tTargetPriority = gSprites[spriteId].oam.priority;
        gSprites[spriteId].oam.priority = GetBattlerSpriteBGPriority(gBattleAnimTarget);
        spriteId = GetAnimBattlerSpriteId(ANIM_DEF_PARTNER);
        gTasks[taskId].tPartnerPriority = gSprites[spriteId].oam.priority;
        gSprites[spriteId].oam.priority = GetBattlerSpriteBGPriority(BATTLE_PARTNER(gBattleAnimTarget));
        gTasks[taskId].tSpeedX = cmd->speedX;
        gTasks[taskId].tDuration = cmd->duration;
        gTasks[taskId].tScale = 0x100;
        gTasks[taskId].func = AnimTask_DuplicateAndShrinkToPos_Step1;
    }
}

static void AnimTask_DuplicateAndShrinkToPos_Step1(u8 taskId)
{
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
    gTasks[taskId].tX += gTasks[taskId].tSpeedX;
    gSprites[spriteId].x2 = gTasks[taskId].tX >> 8;
    if (GetBattlerSide(gBattleAnimTarget) != B_SIDE_PLAYER)
        gSprites[spriteId].x2 = -gSprites[spriteId].x2;

    gTasks[taskId].tScale += 16;
    SetSpriteRotScale(spriteId, gTasks[taskId].tScale, gTasks[taskId].tScale, 0);
    SetBattlerSpriteYOffsetFromYScale(spriteId);
    if (--gTasks[taskId].tDuration == 0)
    {
        gTasks[taskId].tSpeedX = 0;
        gTasks[taskId].func = AnimTask_DuplicateAndShrinkToPos_Step2;
    }
}

static void AnimTask_DuplicateAndShrinkToPos_Step2(u8 taskId)
{
    if ((u16)gBattleAnimArgs[ARG_RET_ID] == (u16)ANIM_ARG_END)
    {
        if (gTasks[taskId].tState == 0)
        {
            u8 spriteId = GetAnimBattlerSpriteId(ANIM_TARGET);
            ResetSpriteRotScale(spriteId);
            gSprites[spriteId].x2 = 0;
            gSprites[spriteId].y2 = 0;
            gSprites[spriteId].oam.priority = gTasks[taskId].tTargetPriority;
            spriteId = GetAnimBattlerSpriteId(ANIM_DEF_PARTNER);
            gSprites[spriteId].oam.priority = gTasks[taskId].tPartnerPriority;
            gTasks[taskId].tState++;
            return;
        }
    }
    if (gTasks[taskId].tState)
    {
        if (gTasks[taskId].tState++ == 2)
            DestroyAnimVisualTask(taskId);
    }
}

#undef tSpeedX
#undef tState
#undef tDuration
#undef tX
#undef tScale
#undef tTargetPriority
#undef tPartnerPriority

#define sState data[0]

// Moves an orb from the target mon to the attacking mon.
static void AnimMimicOrb(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY);

    switch (sprite->sState)
    {
    case 0:
        if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
            cmd->initialX *= -1;

        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X) + cmd->initialX;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + cmd->initialY;
        sprite->invisible = TRUE;
        sprite->sState++;
        break;
    case 1:
        sprite->invisible = FALSE;
        if (sprite->affineAnimEnded)
        {
            ChangeSpriteAffineAnim(sprite, 1);
            sprite->sTransl_Duration = 25;
            sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
            sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
            sprite->callback = InitAndRunAnimFastLinearTranslation;
            StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
            break;
        }
    }
}

#undef sState

#define sTimer    data[0]
#define sDuration data[2]

// Animates a root that flickers away after some time.
static void AnimIngrainRoot(struct Sprite *sprite)
{
    CMD_ARGS(offsetX, offsetY, subpriorityM30, animation, duration);

    if (!sprite->sTimer)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
        sprite->x2 = cmd->offsetX;
        sprite->y2 = cmd->offsetY;
        sprite->subpriority = cmd->subpriorityM30 + 30;
        StartSpriteAnim(sprite, cmd->animation);
        sprite->sDuration = cmd->duration;
        sprite->sTimer++;
        if (sprite->y + sprite->y2 > 120)
            sprite->y += sprite->y2 + sprite->y - 120;
    }
    sprite->callback = AnimRootFlickerOut;
}

// Places a root on the path to the target mon that flickers away after some time.
static void AnimFrenzyPlantRoot(struct Sprite *sprite)
{
    CMD_ARGS(interpolatePercent, offsetX, offsetY, subpriorityM30, animation, duration);

    s16 attackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    s16 attackerY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    s16 targetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    s16 targetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);

    targetX -= attackerX;
    targetY -= attackerY;
    sprite->x = attackerX + targetX * cmd->interpolatePercent / 100;
    sprite->y = attackerY + targetY * cmd->interpolatePercent / 100;
    sprite->x2 = cmd->offsetX;
    sprite->y2 = cmd->offsetY;
    sprite->subpriority = cmd->subpriorityM30 + 30;
    StartSpriteAnim(sprite, cmd->animation);
    sprite->sDuration = cmd->duration;
    sprite->callback = AnimRootFlickerOut;
    sFrenzyPlantRootData.startX = sprite->x;
    sFrenzyPlantRootData.startY = sprite->y;
    sFrenzyPlantRootData.targetX = targetX;
    sFrenzyPlantRootData.targetY = targetY;
}

static void AnimRootFlickerOut(struct Sprite *sprite)
{
    if (++sprite->sTimer > (sprite->sDuration - 10))
        sprite->invisible = sprite->sTimer % 2;

    if (sprite->sTimer > sprite->sDuration)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sDuration

#define sTimer     data[0]
#define sSpeedX    data[1]
#define sAmplitude data[2]
#define sDuration  data[3]

// Moves an orb in a fast wavy path.
static void AnimIngrainOrb(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, velocityX, waveAmplitude, duration);

    if (!sprite->sTimer)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + cmd->initialX;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + cmd->initialY;
        sprite->sSpeedX = cmd->velocityX;
        sprite->sAmplitude = cmd->waveAmplitude;
        sprite->sDuration = cmd->duration;
    }

    sprite->sTimer++;
    sprite->x2 = sprite->sSpeedX * sprite->sTimer;
    sprite->y2 = Sin((sprite->sTimer * 20) & 0xFF, sprite->sAmplitude);
    if (sprite->sTimer > sprite->sDuration)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sSpeedX
#undef sAmplitude
#undef sDuration

#define sBounceAngle    data[0]
#define sTimer          data[0]
#define sBounceCount    data[1]
#define sBounces        data[3]
#define sBounceDuration data[4]
#define sStartPos       data[5] // X in the high byte, Y in the low byte
#define sDestPos        data[6] // X in the high byte, Y in the low byte
#define sDestX          data[6]
#define sTimes          data[7] // Duration in the high byte, timer in the low byte
#define sDestY          data[7]

static void InitItemBagData(struct Sprite *sprite, s16 c)
{
    int a = (sprite->x << 8) | sprite->y;
    int b = (sprite->sDestX << 8) | sprite->sDestY;
    c <<= 8;
    sprite->sStartPos = a;
    sprite->sDestPos = b;
    sprite->sTimes = c;
}

bool8 moveAlongLinearPath(struct Sprite *sprite)
{
    u16 xStartPos = (u8)(sprite->sStartPos >> 8);
    u16 yStartPos = (u8)sprite->sStartPos;
    s32 xEndPos = (u8)(sprite->sDestPos >> 8);
    s32 yEndPos = (u8)sprite->sDestPos;
    s16 totalTime = sprite->sTimes >> 8;
    s16 currentTime = sprite->sTimes & 0xFF;
    s16 yDistance;
    s16 xDistance;
    s32 xOffset;
    s32 yOffset;

    if (xEndPos == 0)
        xEndPos = -32;
    else if (xEndPos == 255)
        xEndPos = DISPLAY_WIDTH + 32;

    yDistance = yEndPos - yStartPos;
    xDistance = xEndPos - xStartPos;
    xOffset = xDistance * currentTime / totalTime;
    yOffset = yDistance * currentTime / totalTime;
    sprite->x = xOffset + xStartPos;
    sprite->y = yOffset + yStartPos;
    if (++currentTime == totalTime)
        return TRUE;

    sprite->sTimes = (totalTime << 8) | currentTime;
    return FALSE;
}

static void AnimItemSteal_Step2(struct Sprite *sprite)
{
    if (sprite->sTimer == 10)
        StartSpriteAffineAnim(sprite, 1);

    sprite->sTimer++;
    if (sprite->sTimer > 50)
        DestroyAnimSprite(sprite);
}

static void AnimItemSteal_Step1(struct Sprite *sprite)
{
    sprite->sBounceAngle += sprite->sBounces * 128 / sprite->sBounceDuration;
    if (sprite->sBounceAngle >= 128)
    {
        sprite->sBounceCount++;
        sprite->sBounceAngle = 0;
    }

    sprite->y2 = Sin(sprite->sBounceAngle + 128, 30 - sprite->sBounceCount * 8);
    if (moveAlongLinearPath(sprite))
    {
        sprite->y2 = 0;
        sprite->sTimer = 0;
        sprite->callback = AnimItemSteal_Step2;
    }
}

static void AnimPresent(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, unused2, unused3, unused4);

    s16 targetX;
    s16 targetY;
    InitSpritePosToAnimAttacker(sprite, FALSE);
    targetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
    targetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
    if (BATTLE_PARTNER(gBattleAnimAttacker) == gBattleAnimTarget)
    {
        sprite->sDestX = targetX;
        sprite->sDestY = targetY + 10;
        InitItemBagData(sprite, 60);
        sprite->sBounces = 1;
    }
    else
    {
        sprite->sDestX = targetX;
        sprite->sDestY = targetY + 10;
        InitItemBagData(sprite, 60);
        sprite->sBounces = 3;
    }

    sprite->sBounceDuration = 60;
    sprite->callback = AnimItemSteal_Step1;
}

static void AnimKnockOffOpponentsItem(struct Sprite *sprite)
{
    sprite->sBounceAngle += ((sprite->sBounces * 128) / sprite->sBounceDuration);
    if (sprite->sBounceAngle > 0x7F)
    {
        sprite->sBounceCount++;
        sprite->sBounceAngle = 0;
    }

    sprite->y2 = Sin(sprite->sBounceAngle + 0x80, 30 - sprite->sBounceCount * 8);
    if (moveAlongLinearPath(sprite))
    {
        sprite->y2 = 0;
        sprite->sBounceAngle = 0;
        DestroyAnimSprite(sprite);
    }
}

static void AnimKnockOffItem(struct Sprite *sprite)
{
    s16 targetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
    {
        sprite->sDestX = 0;
        sprite->sDestY = targetY + 10;
        InitItemBagData(sprite, 40);
        sprite->sBounces = 3;
        sprite->sBounceDuration = 60;
        sprite->callback = AnimItemSteal_Step1;
    }
    else
    {
        sprite->sDestX = 255;
        sprite->sDestY = targetY + 10;
        if (IsContest())
            sprite->sDestX = 0;

        InitItemBagData(sprite, 40);
        sprite->sBounces = 3;
        sprite->sBounceDuration = 60;
        sprite->callback = AnimKnockOffOpponentsItem;
    }
}

#define sFrame  data[0]
#define sSpeedY data[1]

// Animates a heal particle upward.
static void AnimPresentHealParticle(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY, velocityY, unused3);

    if (!sprite->sFrame)
    {
        InitSpritePosToAnimTarget(sprite, FALSE);
        sprite->sSpeedY = cmd->velocityY;
    }

    sprite->sFrame++;
    sprite->y2 = sprite->sSpeedY * sprite->sFrame;
    if (sprite->animEnded)
        DestroyAnimSprite(sprite);
}

#undef sFrame
#undef sSpeedY

static void AnimItemSteal(struct Sprite *sprite)
{
    CMD_ARGS(initialX, initialY);

    s16 attackerX;
    s16 attackerY;
    InitSpritePosToAnimTarget(sprite, FALSE);
    attackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
    attackerY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
    if (BATTLE_PARTNER(gBattleAnimTarget) == gBattleAnimAttacker)
    {
        sprite->sDestX = attackerX;
        sprite->sDestY = attackerY + 10;
        InitItemBagData(sprite, 60);
        sprite->sBounces = 1;
    }
    else
    {
        sprite->sDestX = attackerX;
        sprite->sDestY = attackerY + 10;
        InitItemBagData(sprite, 60);
        sprite->sBounces = 3;
    }

    sprite->sBounceDuration = 60;
    sprite->callback = AnimItemSteal_Step3;
}

static void AnimItemSteal_Step3(struct Sprite *sprite)
{
    sprite->sBounceAngle += ((sprite->sBounces * 128) / sprite->sBounceDuration);
    if (sprite->sBounceAngle > 127)
    {
        sprite->sBounceCount++;
        sprite->sBounceAngle = 0;
    }

    sprite->y2 = Sin(sprite->sBounceAngle + 0x80, 30 - sprite->sBounceCount * 8);
    if (sprite->y2 == 0)
        PlaySE12WithPanning(SE_M_BUBBLE2, BattleAnimAdjustPanning(SOUND_PAN_TARGET));

    if (moveAlongLinearPath(sprite))
    {
        sprite->y2 = 0;
        sprite->sTimer = 0;
        sprite->callback = AnimItemSteal_Step2;
        PlaySE12WithPanning(SE_M_BUBBLE2, BattleAnimAdjustPanning(SOUND_PAN_ATTACKER));
    }
}

#undef sBounceAngle
#undef sTimer
#undef sBounceCount
#undef sBounces
#undef sBounceDuration
#undef sStartPos
#undef sDestPos
#undef sDestX
#undef sTimes
#undef sDestY

#define sCoordIndex   data[0] // Index into gTrickBagCoordinates
#define sTimer        data[0]
#define sAngle        data[1]
#define sY            data[2]
#define sSegmentTimer data[2]
#define sState        data[3]
#define sFallSpeed    data[4] // Tenths of a pixel

// Moves a bag in a circular motion.
static void AnimTrickBag(struct Sprite *sprite)
{
    CMD_ARGS(initialY, waveOffset);

    if (!sprite->sCoordIndex)
    {
        if (!IsContest())
        {
            sprite->sAngle = cmd->waveOffset;
            sprite->x = 120;
        }
        else
        {
            sprite->sAngle = (cmd->waveOffset - 32) % 256;
            sprite->x = 70;
        }

        sprite->y = cmd->initialY;
        sprite->sY = cmd->initialY;
        sprite->sFallSpeed = 20;
        sprite->x2 = Cos(sprite->sAngle, 60);
        sprite->y2 = Sin(sprite->sAngle, 20);
        sprite->callback = AnimTrickBag_Step1;
        if (sprite->sAngle > 0 && sprite->sAngle < 192)
            sprite->subpriority = 31;
        else
            sprite->subpriority = 29;
    }
}

static void AnimTrickBag_Step1(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (sprite->sY > 78)
        {
            sprite->sState = 1;
            StartSpriteAffineAnim(sprite, 1);
        }
        else
        {
            sprite->sY += sprite->sFallSpeed / 10;
            sprite->sFallSpeed += 3;
            sprite->y = sprite->sY;
        }
        break;
    case 1:
        if (sprite->sState && sprite->affineAnimEnded)
        {
            sprite->sCoordIndex = 0;
            sprite->sSegmentTimer = 0;
            sprite->callback = AnimTrickBag_Step2;
        }
        break;
    }
}

static void AnimTrickBag_Step2(struct Sprite *sprite)
{
    if (sprite->sSegmentTimer == gTrickBagCoordinates[sprite->sCoordIndex][1])
    {
        if (gTrickBagCoordinates[sprite->sCoordIndex][2] == 127)
        {
            sprite->sTimer = 0;
            sprite->callback = AnimTrickBag_Step3;
        }

        sprite->sSegmentTimer = 0;
        sprite->sCoordIndex++;
    }
    else
    {
        sprite->sSegmentTimer++;
        sprite->sAngle = (gTrickBagCoordinates[sprite->sCoordIndex][0] * gTrickBagCoordinates[sprite->sCoordIndex][2] + sprite->sAngle) & 0xFF;
        if (!IsContest())
        {
            if ((u16)(sprite->sAngle - 1) < 191)
                sprite->subpriority = 31;
            else
                sprite->subpriority = 29;
        }

        sprite->x2 = Cos(sprite->sAngle, 60);
        sprite->y2 = Sin(sprite->sAngle, 20);
    }
}

static void AnimTrickBag_Step3(struct Sprite *sprite)
{
    if (sprite->sTimer > 20)
        DestroyAnimSprite(sprite);

    sprite->invisible = sprite->sTimer % 2;
    sprite->sTimer++;
}

#undef sCoordIndex
#undef sTimer
#undef sAngle
#undef sY
#undef sSegmentTimer
#undef sState
#undef sFallSpeed

#define LEAF_BLADE_TRAIL_COUNT_SLOT 12
#define tState                  data[0]
#define tPauseTimer             data[1]
#define tBladeSpriteId          data[2]
#define tBladeAnim              data[3]
#define tSubpriority            data[4]
#define tDirection              data[5]
#define tTargetX                data[6]
#define tTargetY                data[7]
#define tStartX                 data[8]
#define tStartY                 data[9]
#define tTargetWidth            data[10]
#define tTargetHeight           data[11]
#define tTrailCount             data[LEAF_BLADE_TRAIL_COUNT_SLOT]
#define tTrailsSpawned          data[13]
#define tTrailTimer             data[14]
#define tNextState              data[15]

void AnimTask_LeafBlade(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    task->tSubpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) - 1;
    task->tTargetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    task->tTargetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    task->tTargetWidth = GetBattlerSpriteCoordAttr(gBattleAnimTarget, BATTLER_COORD_ATTR_WIDTH);
    task->tTargetHeight = GetBattlerSpriteCoordAttr(gBattleAnimTarget, BATTLER_COORD_ATTR_HEIGHT);
    task->tDirection = (GetBattlerSide(gBattleAnimTarget) == B_SIDE_OPPONENT) ? 1 : -1;
    task->tStartY = 56 - (task->tDirection * 64);
    task->tStartX = task->tTargetY - task->tStartY + task->tTargetX;
    task->tBladeSpriteId = CreateSprite(&gLeafBladeSpriteTemplate, task->tStartX, task->tStartY, task->tSubpriority);
    if (task->tBladeSpriteId == MAX_SPRITES)
        DestroyAnimVisualTask(taskId);

    gSprites[task->tBladeSpriteId].sTransl_Duration = 10;
    gSprites[task->tBladeSpriteId].sTransl_InitX = task->tStartX;
    gSprites[task->tBladeSpriteId].sTransl_DestX = task->tTargetX - (task->tTargetWidth / 2 + 10) * task->tDirection;
    gSprites[task->tBladeSpriteId].sTransl_InitY = task->tStartY;
    gSprites[task->tBladeSpriteId].sTransl_DestY = task->tTargetY + (task->tTargetHeight / 2 + 10) * task->tDirection;
    gSprites[task->tBladeSpriteId].sTransl_ArcAmpl = LeafBladeGetPosFactor(&gSprites[task->tBladeSpriteId]);
    InitAnimArcTranslation(&gSprites[task->tBladeSpriteId]);
    task->func = AnimTask_LeafBlade_Step;
}

static void AnimTask_LeafBlade_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    struct Sprite *sprite = &gSprites[task->tBladeSpriteId];
    int state = task->tState;

    switch (state)
    {
    case 4:
        AnimTask_LeafBlade_Step2(task, taskId);
        if (TranslateAnimHorizontalArc(sprite))
        {
            task->tNextState = 5;
            task->tState = 0xFF;
        }
        break;
    case 8:
        AnimTask_LeafBlade_Step2(task, taskId);
        if (TranslateAnimHorizontalArc(sprite))
        {
            task->tNextState = 9;
            task->tState = 0xFF;
        }
        break;
    case 0:
        AnimTask_LeafBlade_Step2(task, taskId);
        if (TranslateAnimHorizontalArc(sprite))
        {
            task->tNextState = 1;
            task->tState = 0xFF;
        }
        break;
    case 1:
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->x2 = 0;
        sprite->y2 = 0;
        sprite->sTransl_Duration = 10;
        sprite->sTransl_InitX = sprite->x;
        sprite->sTransl_DestX = task->tTargetX;
        sprite->sTransl_InitY = sprite->y;
        sprite->sTransl_DestY = task->tTargetY;
        sprite->sTransl_ArcAmpl = LeafBladeGetPosFactor(sprite);
        task->tSubpriority += 2;
        task->tBladeAnim = state;
        sprite->subpriority = task->tSubpriority;
        StartSpriteAnim(sprite, task->tBladeAnim);
        InitAnimArcTranslation(sprite);
        task->tState++;
        break;
    case 2:
        AnimTask_LeafBlade_Step2(task, taskId);
        if (TranslateAnimHorizontalArc(sprite))
        {
            task->tNextState = 3;
            task->tState = 0xFF;
        }
        break;
    case 3:
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->x2 = 0;
        sprite->y2 = 0;
        sprite->sTransl_Duration = 10;
        sprite->sTransl_InitX = sprite->x;
        sprite->sTransl_DestX = task->tTargetX - ((task->tTargetWidth / 2) + 10) * task->tDirection;
        sprite->sTransl_InitY = sprite->y;
        sprite->sTransl_DestY = task->tTargetY - ((task->tTargetHeight / 2) + 10) * task->tDirection;
        sprite->sTransl_ArcAmpl = LeafBladeGetPosFactor(sprite);
        task->tBladeAnim = 2;
        sprite->subpriority = task->tSubpriority;
        StartSpriteAnim(sprite, task->tBladeAnim);
        InitAnimArcTranslation(sprite);
        task->tState++;
        break;
    case 5:
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->x2 = 0;
        sprite->y2 = 0;
        sprite->sTransl_Duration = 10;
        sprite->sTransl_InitX = sprite->x;
        sprite->sTransl_DestX = task->tTargetX + ((task->tTargetWidth / 2) + 10) * task->tDirection;
        sprite->sTransl_InitY = sprite->y;
        sprite->sTransl_DestY = task->tTargetY + ((task->tTargetHeight / 2) + 10) * task->tDirection;
        sprite->sTransl_ArcAmpl = LeafBladeGetPosFactor(sprite);
        task->tSubpriority -= 2;
        task->tBladeAnim = 3;
        sprite->subpriority = task->tSubpriority;
        StartSpriteAnim(sprite, task->tBladeAnim);
        InitAnimArcTranslation(sprite);
        task->tState++;
        break;
    case 6:
        AnimTask_LeafBlade_Step2(task, taskId);
        if (TranslateAnimHorizontalArc(sprite))
        {
            task->tNextState = 7;
            task->tState = 0xFF;
        }
        break;
    case 7:
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->x2 = 0;
        sprite->y2 = 0;
        sprite->sTransl_Duration = 10;
        sprite->sTransl_InitX = sprite->x;
        sprite->sTransl_DestX = task->tTargetX;
        sprite->sTransl_InitY = sprite->y;
        sprite->sTransl_DestY = task->tTargetY;
        sprite->sTransl_ArcAmpl = LeafBladeGetPosFactor(sprite);
        task->tSubpriority += 2;
        task->tBladeAnim = 4;
        sprite->subpriority = task->tSubpriority;
        StartSpriteAnim(sprite, task->tBladeAnim);
        InitAnimArcTranslation(sprite);
        task->tState++;
        break;
    case 9:
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->x2 = 0;
        sprite->y2 = 0;
        sprite->sTransl_Duration = 10;
        sprite->sTransl_InitX = sprite->x;
        sprite->sTransl_DestX = task->tTargetX - ((task->tTargetWidth / 2) + 10) * task->tDirection;
        sprite->sTransl_InitY = sprite->y;
        sprite->sTransl_DestY = task->tTargetY + ((task->tTargetHeight / 2) + 10) * task->tDirection;
        sprite->sTransl_ArcAmpl = LeafBladeGetPosFactor(sprite);
        task->tBladeAnim = 5;
        sprite->subpriority = task->tSubpriority;
        StartSpriteAnim(sprite, task->tBladeAnim);
        InitAnimArcTranslation(sprite);
        task->tState++;
        break;
    case 10:
        AnimTask_LeafBlade_Step2(task, taskId);
        if (TranslateAnimHorizontalArc(sprite))
        {
            task->tNextState = 11;
            task->tState = 0xFF;
        }
        break;
    case 11:
    {
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->x2 = 0;
        sprite->y2 = 0;
        sprite->sTransl_Duration = 10;
        sprite->sTransl_InitX = sprite->x;
        sprite->sTransl_DestX = task->tStartX;
        sprite->sTransl_InitY = sprite->y;
        sprite->sTransl_DestY = task->tStartY;
        sprite->sTransl_ArcAmpl = LeafBladeGetPosFactor(sprite);
        task->tSubpriority -= 2;
        task->tBladeAnim = 6;
        sprite->subpriority = task->tSubpriority;
        StartSpriteAnim(sprite, task->tBladeAnim);
        InitAnimArcTranslation(sprite);
        task->tState++;
        break;
    }
    case 12:
        AnimTask_LeafBlade_Step2(task, taskId);
        if (TranslateAnimHorizontalArc(sprite))
        {
            DestroySprite(sprite);
            task->tState++;
        }
        break;
    case 13:
        if (task->tTrailCount == 0)
            DestroyAnimVisualTask(taskId);
        break;
    case 0xFF:
        if (++task->tPauseTimer > 5)
        {
            task->tPauseTimer = 0;
            task->tState = task->tNextState;
        }
        break;
    }
}

static s16 LeafBladeGetPosFactor(struct Sprite *sprite)
{
    s16 arcHeight = 8;
    if (sprite->sTransl_DestY < sprite->y)
        arcHeight = -arcHeight;

    return arcHeight;
}

#define sFlickerTimer data[0]
#define sFlickerCount data[1]
#define sTaskId       data[6]
#define sCountSlot    data[7] // Task data slot counting the active sprites

static void AnimTask_LeafBlade_Step2(struct Task *task, u8 taskId)
{
    task->tTrailTimer++;
    if (task->tTrailTimer > 0)
    {
        u8 spriteId;
        s16 spriteX;
        s16 spriteY;
        task->tTrailTimer = 0;
        spriteX = gSprites[task->tBladeSpriteId].x + gSprites[task->tBladeSpriteId].x2;
        spriteY = gSprites[task->tBladeSpriteId].y + gSprites[task->tBladeSpriteId].y2;
        spriteId = CreateSprite(&gLeafBladeSpriteTemplate, spriteX, spriteY, task->tSubpriority);
        if (spriteId != MAX_SPRITES)
        {
            gSprites[spriteId].sTaskId = taskId;
            gSprites[spriteId].sCountSlot = LEAF_BLADE_TRAIL_COUNT_SLOT;
            gTasks[taskId].tTrailCount++;
            gSprites[spriteId].sFlickerTimer = task->tTrailsSpawned & 1;
            gTasks[taskId].tTrailsSpawned++;
            StartSpriteAnim(&gSprites[spriteId], task->tBladeAnim);
            gSprites[spriteId].subpriority = task->tSubpriority;
            gSprites[spriteId].callback = AnimTask_LeafBlade_Step2_Callback;
        }
    }
}

static void AnimTask_LeafBlade_Step2_Callback(struct Sprite *sprite)
{
    sprite->sFlickerTimer++;
    if (sprite->sFlickerTimer > 1)
    {
        sprite->sFlickerTimer = 0;
        sprite->invisible ^= 1;
        sprite->sFlickerCount++;
        if (sprite->sFlickerCount > 8)
        {
            gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
            DestroySprite(sprite);
        }
    }
}

#undef sFlickerTimer
#undef sFlickerCount
#undef sTaskId
#undef sCountSlot

#undef tState
#undef tPauseTimer
#undef tBladeSpriteId
#undef tBladeAnim
#undef tSubpriority
#undef tDirection
#undef tTargetX
#undef tTargetY
#undef tStartX
#undef tStartY
#undef tTargetWidth
#undef tTargetHeight
#undef tTrailCount
#undef tTrailsSpawned
#undef tTrailTimer
#undef tNextState

#undef LEAF_BLADE_TRAIL_COUNT_SLOT

#define sAngle      data[0]
#define sAmplitude  data[1]
#define sSpeedX     data[2]
#define sAngleSpeed data[3]
#define sMovingLeft data[4]
#define sTimer      data[7]

static void AnimFlyingParticle(struct Sprite *sprite)
{
    CMD_ARGS(y, amplitude, angle, speedX, angleSpeed, mode, onTarget);

    u8 battler;
    if (!cmd->onTarget)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    if (GetBattlerSide(battler) != B_SIDE_PLAYER)
    {
        sprite->sMovingLeft = 0;
        sprite->sSpeedX = cmd->speedX;
        sprite->x = -16;
    }
    else
    {
        sprite->sMovingLeft = 1;
        sprite->sSpeedX = -cmd->speedX;
        sprite->x = DISPLAY_WIDTH + 16;
    }

    sprite->sAmplitude = cmd->amplitude;
    sprite->sAngle = cmd->angle;
    sprite->sAngleSpeed = cmd->angleSpeed;
    switch (cmd->mode)
    {
    case 0:
        sprite->y = cmd->y;
        sprite->oam.priority = GetBattlerSpriteBGPriority(battler);
        break;
    case 1:
        sprite->y = cmd->y;
        sprite->oam.priority = GetBattlerSpriteBGPriority(battler) + 1;
        break;
    case 2:
        sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
        sprite->oam.priority = GetBattlerSpriteBGPriority(battler);
        break;
    case 3:
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
        GetAnimBattlerSpriteId(ANIM_TARGET);
        sprite->oam.priority = GetBattlerSpriteBGPriority(battler) + 1;
        break;
    }

    sprite->callback = AnimFlyingParticle_Step;
}

static void AnimFlyingParticle_Step(struct Sprite *sprite)
{
    int a = sprite->sTimer;
    sprite->sTimer++;
    sprite->y2 = (sprite->sAmplitude * gSineTable[sprite->sAngle]) >> 8;
    sprite->x2 = sprite->sSpeedX * a;
    sprite->sAngle = (sprite->sAngleSpeed * a) & 0xFF;
    if (!sprite->sMovingLeft)
    {
        if (sprite->x2 + sprite->x < DISPLAY_WIDTH + 8)
            return;
    }
    else
    {
        if (sprite->x2 + sprite->x > -16)
            return;
    }

    DestroySpriteAndMatrix(sprite);
}

#undef sAngle
#undef sAmplitude
#undef sSpeedX
#undef sAngleSpeed
#undef sMovingLeft
#undef sTimer

#define tState              data[0]
#define tLeafPalOffset      data[8]
#define tTimer              data[9]
#define tBlend              data[10]
#define tColorIdx           data[11]
#define tRazorLeafPalOffset data[12]

void AnimTask_CycleMagicalLeafPal(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        task->tLeafPalOffset = OBJ_PLTT_ID(IndexOfSpritePaletteTag(ANIM_TAG_LEAF));
        task->tRazorLeafPalOffset = OBJ_PLTT_ID(IndexOfSpritePaletteTag(ANIM_TAG_RAZOR_LEAF));
        task->tState++;
        break;
    case 1:
        if (++task->tTimer < 0)
            break;
        task->tTimer = 0;
        BlendPalette(task->tLeafPalOffset, 16, task->tBlend, gMagicalLeafBlendColors[task->tColorIdx]);
        BlendPalette(task->tRazorLeafPalOffset, 16, task->tBlend, gMagicalLeafBlendColors[task->tColorIdx]);
        task->tBlend++;
        if (task->tBlend == 17)
        {
            task->tBlend = 0;
            task->tColorIdx++;
            if (task->tColorIdx == 7)
                task->tColorIdx = 0;
        }
        break;
    }
    if (gBattleAnimArgs[ARG_RET_ID] == ANIM_ARG_END)
        DestroyAnimVisualTask(taskId);
}

#undef tState
#undef tLeafPalOffset
#undef tTimer
#undef tBlend
#undef tColorIdx
#undef tRazorLeafPalOffset

#define sDuration data[0]
#define sX        data[1] // 4 bits of fraction
#define sY        data[2] // 4 bits of fraction
#define sSpeedX   data[3]
#define sSpeedY   data[4]
#define sDestX    data[5]
#define sDestY    data[6]

static void AnimNeedleArmSpike(struct Sprite *sprite)
{
    CMD_ARGS(battler, scatter, x, y, duration);

    s16 battlerX, battlerY;
    u16 angle;

    if (cmd->duration == 0)
    {
        DestroyAnimSprite(sprite);
        return;
    }
    if (cmd->battler == ANIM_ATTACKER)
    {
        battlerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        battlerY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    }
    else
    {
        battlerX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        battlerY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    }
    sprite->sDuration = cmd->duration;
    if (!cmd->scatter)
    {
        sprite->x = battlerX + cmd->x;
        sprite->y = battlerY + cmd->y;
        sprite->sDestX = battlerX;
        sprite->sDestY = battlerY;
    }
    else
    {
        sprite->x = battlerX;
        sprite->y = battlerY;
        sprite->sDestX = battlerX + cmd->x;
        sprite->sDestY = battlerY + cmd->y;
    }
    sprite->sX = sprite->x << 4;
    sprite->sY = sprite->y << 4;
    sprite->sSpeedX = ((sprite->sDestX - sprite->x) << 4) / cmd->duration;
    sprite->sSpeedY = ((sprite->sDestY - sprite->y) << 4) / cmd->duration;
    angle = ArcTan2Neg(sprite->sDestX - sprite->x, sprite->sDestY - sprite->y);
    if (IsContest())
        angle -= 0x8000;
    TrySetSpriteRotScale(sprite, FALSE, 0x100, 0x100, angle);
    sprite->callback = AnimNeedleArmSpike_Step;
}

static void AnimNeedleArmSpike_Step(struct Sprite *sprite)
{
    if (sprite->sDuration)
    {
        sprite->sX += sprite->sSpeedX;
        sprite->sY += sprite->sSpeedY;
        sprite->x = sprite->sX >> 4 ;
        sprite->y = sprite->sY >> 4 ;
        sprite->sDuration--;
    }
    else
    {
        DestroySpriteAndMatrix(sprite);
    }
}

#undef sDuration
#undef sX
#undef sY
#undef sSpeedX
#undef sSpeedY
#undef sDestX
#undef sDestY
