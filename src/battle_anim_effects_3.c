#include "global.h"
#include "malloc.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "bg.h"
#include "contest.h"
#include "data.h"
#include "decompress.h"
#include "dma3.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "palette.h"
#include "pokemon_icon.h"
#include "random.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"
#include "util.h"
#include "constants/battle_anim.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/weather.h"

extern const struct SpriteTemplate gThoughtBubbleSpriteTemplate;

static void AnimBlackSmoke(struct Sprite *);
static void AnimBlackSmoke_Step(struct Sprite *);
static void AnimWhiteHalo(struct Sprite *);
static void AnimWhiteHalo_Step1(struct Sprite *);
static void AnimWhiteHalo_Step2(struct Sprite *);
static void AnimTealAlert(struct Sprite *);
static void AnimMeanLookEye(struct Sprite *);
static void AnimMeanLookEye_Step1(struct Sprite *);
static void AnimMeanLookEye_Step2(struct Sprite *);
static void AnimMeanLookEye_Step3(struct Sprite *);
static void AnimMeanLookEye_Step4(struct Sprite *);
static void AnimSpikes(struct Sprite *);
static void AnimSpikes_Step1(struct Sprite *);
static void AnimSpikes_Step2(struct Sprite *);
static void AnimLeer(struct Sprite *);
static void AnimLetterZ(struct Sprite *);
static void AnimFang(struct Sprite *);
static void AnimSpotlight(struct Sprite *);
static void AnimSpotlight_Step1(struct Sprite *);
static void AnimSpotlight_Step2(struct Sprite *);
static void AnimClappingHand(struct Sprite *);
static void AnimClappingHand_Step(struct Sprite *);
static void AnimClappingHand2(struct Sprite *);
static void AnimRapidSpin(struct Sprite *);
static void AnimRapidSpin_Step(struct Sprite *);
static void AnimTriAttackTriangle(struct Sprite *);
static void AnimBatonPassPokeball(struct Sprite *);
static void AnimWishStar(struct Sprite *);
static void AnimWishStar_Step(struct Sprite *);
static void AnimMiniTwinklingStar(struct Sprite *);
static void AnimMiniTwinklingStar_Step(struct Sprite *);
static void AnimSwallowBlueOrb(struct Sprite *);
static void AnimGreenStar(struct Sprite *);
static void AnimGreenStar_Step1(struct Sprite *);
static void AnimGreenStar_Step2(struct Sprite *);
static void AnimGreenStar_Callback(struct Sprite *);
static void AnimWeakFrustrationAngerMark(struct Sprite *);
static void AnimSweetScentPetal(struct Sprite *);
static void AnimSweetScentPetal_Step(struct Sprite *);
static void AnimPainSplitProjectile(struct Sprite *);
static void AnimFlatterConfetti(struct Sprite *);
static void AnimFlatterConfetti_Step(struct Sprite *);
static void AnimFlatterSpotlight(struct Sprite *);
static void AnimFlatterSpotlight_Step(struct Sprite *);
static void AnimReversalOrb(struct Sprite *);
static void AnimReversalOrb_Step(struct Sprite *);
static void AnimYawnCloud(struct Sprite *);
static void AnimYawnCloud_Step(struct Sprite *);
static void AnimSmokeBallEscapeCloud(struct Sprite *);
static void AnimFacadeSweatDrop(struct Sprite *);
static void AnimRoarNoiseLine(struct Sprite *);
static void AnimRoarNoiseLine_Step(struct Sprite *);
static void AnimGlareEyeDot(struct Sprite *);
static void AnimAssistPawprint(struct Sprite *);
static void AnimSmellingSaltsHand(struct Sprite *);
static void AnimSmellingSaltsHand_Step(struct Sprite *);
static void AnimSmellingSaltExclamation(struct Sprite *);
static void AnimSmellingSaltExclamation_Step(struct Sprite *);
static void AnimHelpingHandClap(struct Sprite *);
static void AnimHelpingHandClap_Step(struct Sprite *);
static void AnimForesightMagnifyingGlass(struct Sprite *);
static void AnimForesightMagnifyingGlass_Step(struct Sprite *);
static void AnimMeteorMashStar(struct Sprite *);
static void AnimMeteorMashStar_Step(struct Sprite *sprite);
static void AnimBlockX(struct Sprite *);
static void AnimBlockX_Step(struct Sprite *);
static void AnimUnusedItemBagSteal(struct Sprite *);
static void AnimKnockOffStrike(struct Sprite *);
static void AnimKnockOffStrike_Step(struct Sprite *sprite);
static void AnimRecycle(struct Sprite *);
static void AnimRecycle_Step(struct Sprite *);
static void SetPsychicBackground_Step(u8);
static void FadeScreenToWhite_Step(u8);
static void RapinSpinMonElevation_Step(u8);
static void TormentAttacker_Step(u8);
static void TormentAttacker_Callback(struct Sprite *);
static void AnimTask_RockMonBackAndForth_Step(u8);
static void AnimTask_FlailMovement_Step(u8);
static void AnimTask_RolePlaySilhouette_Step1(u8);
static void AnimTask_RolePlaySilhouette_Step2(u8);
static void AnimTask_AcidArmor_Step(u8);
static void AnimTask_DeepInhale_Step(u8);
static void AnimTask_SquishAndSweatDroplets_Step(u8);
static void CreateSweatDroplets(u8, bool8);
static void AnimTask_FacadeColorBlend_Step(u8);
static void AnimTask_GlareEyeDots_Step(u8);
static void GetGlareEyeDotCoords(s16, s16, s16, s16, u8, u8, s16 *, s16 *);
static void AnimTask_BarrageBall_Step(u8);
static void AnimTask_SmellingSaltsSquish_Step(u8);
static void AnimTask_HelpingHandAttackerMovement_Step(u8);
static void AnimTask_MonToSubstituteDoll(u8);
static void AnimTask_OdorSleuthMovementWaitFinish(u8);
static void MoveOdorSleuthClone(struct Sprite *);
static void AnimTask_TeeterDanceMovement_Step(u8);
static void AnimTask_SlackOffSquish_Step(u8);

const union AnimCmd gScratchAnimCmds[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(48, 4),
    ANIMCMD_FRAME(64, 4),
    ANIMCMD_END,
};

const union AnimCmd *const gScratchAnimTable[] =
{
    gScratchAnimCmds,
};

const struct SpriteTemplate gScratchSpriteTemplate =
{
    .tileTag = ANIM_TAG_SCRATCH,
    .paletteTag = ANIM_TAG_SCRATCH,
    .oam = &gOamData_AffineOff_ObjBlend_32x32,
    .anims = gScratchAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

const struct SpriteTemplate gBlackSmokeSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLACK_SMOKE,
    .paletteTag = ANIM_TAG_BLACK_SMOKE,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBlackSmoke,
};

const struct SpriteTemplate gBlackBallSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLACK_BALL,
    .paletteTag = ANIM_TAG_BLACK_BALL,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimThrowProjectile,
};

const union AnimCmd gOpeningEyeAnimCmds[] =
{
    ANIMCMD_FRAME(0, 40),
    ANIMCMD_FRAME(16, 8),
    ANIMCMD_FRAME(32, 40),
    ANIMCMD_END,
};

const union AnimCmd *const gOpeningEyeAnimTable[] =
{
    gOpeningEyeAnimCmds,
};

const struct SpriteTemplate gOpeningEyeSpriteTemplate =
{
    .tileTag = ANIM_TAG_OPENING_EYE,
    .paletteTag = ANIM_TAG_OPENING_EYE,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gOpeningEyeAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

const struct SpriteTemplate gWhiteHaloSpriteTemplate =
{
    .tileTag = ANIM_TAG_ROUND_WHITE_HALO,
    .paletteTag = ANIM_TAG_ROUND_WHITE_HALO,
    .oam = &gOamData_AffineOff_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimWhiteHalo,
};

const struct SpriteTemplate gTealAlertSpriteTemplate =
{
    .tileTag = ANIM_TAG_TEAL_ALERT,
    .paletteTag = ANIM_TAG_TEAL_ALERT,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimTealAlert,
};

const union AffineAnimCmd gMeanLookEyeAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x180, 0x180, 0, 0),
    AFFINEANIMCMD_FRAME(-0x20, 0x18, 0, 5),
    AFFINEANIMCMD_FRAME(0x18, -0x20, 0, 5),
    AFFINEANIMCMD_JUMP(1),
};

const union AffineAnimCmd gMeanLookEyeAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x30, 0x30, 0, 0),
    AFFINEANIMCMD_FRAME(0x20, 0x20, 0, 6),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gMeanLookEyeAffineAnimTable[] =
{
    gMeanLookEyeAffineAnimCmds1,
    gMeanLookEyeAffineAnimCmds2,
};

const struct SpriteTemplate gMeanLookEyeSpriteTemplate =
{
    .tileTag = ANIM_TAG_EYE,
    .paletteTag = ANIM_TAG_EYE,
    .oam = &gOamData_AffineDouble_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gMeanLookEyeAffineAnimTable,
    .callback = AnimMeanLookEye,
};

const struct SpriteTemplate gSpikesSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPIKES,
    .paletteTag = ANIM_TAG_SPIKES,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpikes,
};

const union AnimCmd gLeerAnimCmds[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_FRAME(32, 3),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_FRAME(64, 3),
    ANIMCMD_END,
};

const union AnimCmd *const gLeerAnimTable[] =
{
    gLeerAnimCmds,
};

const struct SpriteTemplate gLeerSpriteTemplate =
{
    .tileTag = ANIM_TAG_LEER,
    .paletteTag = ANIM_TAG_LEER,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gLeerAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimLeer,
};

const union AnimCmd gLetterZAnimCmds[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_END,
};

const union AnimCmd *const gLetterZAnimTable[] =
{
    gLetterZAnimCmds,
};

const union AffineAnimCmd gLetterZAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(-7, -7, -3, 16),
    AFFINEANIMCMD_FRAME(7, 7, 3, 16),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gLetterZAffineAnimTable[] =
{
    gLetterZAffineAnimCmds,
};

const struct SpriteTemplate gLetterZSpriteTemplate =
{
    .tileTag = ANIM_TAG_LETTER_Z,
    .paletteTag = ANIM_TAG_LETTER_Z,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gLetterZAnimTable,
    .images = NULL,
    .affineAnims = gLetterZAffineAnimTable,
    .callback = AnimLetterZ,
};

const union AnimCmd gFangAnimCmds[] =
{
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(16, 16),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(48, 4),
    ANIMCMD_END,
};

const union AnimCmd *const gFangAnimTable[] =
{
    gFangAnimCmds,
};

const union AffineAnimCmd gFangAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0x200, 0x200, 0, 0),
    AFFINEANIMCMD_FRAME(-0x20, -0x20, 0, 8),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gFangAffineAnimTable[] =
{
    gFangAffineAnimCmds,
};

const struct SpriteTemplate gFangSpriteTemplate =
{
    .tileTag = ANIM_TAG_FANG_ATTACK,
    .paletteTag = ANIM_TAG_FANG_ATTACK,
    .oam = &gOamData_AffineDouble_ObjNormal_32x32,
    .anims = gFangAnimTable,
    .images = NULL,
    .affineAnims = gFangAffineAnimTable,
    .callback = AnimFang,
};

const union AffineAnimCmd gSpotlightAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x0, 0x180, 0, 0),
    AFFINEANIMCMD_FRAME(0x10, 0x0, 0, 20),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gSpotlightAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x140, 0x180, 0, 0),
    AFFINEANIMCMD_FRAME(-0x10, 0x0, 0, 19),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gSpotlightAffineAnimTable[] =
{
    gSpotlightAffineAnimCmds1,
    gSpotlightAffineAnimCmds2,
};

const struct SpriteTemplate gSpotlightSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPOTLIGHT,
    .paletteTag = ANIM_TAG_SPOTLIGHT,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSpotlightAffineAnimTable,
    .callback = AnimSpotlight,
};

const struct SpriteTemplate gClappingHandSpriteTemplate =
{
    .tileTag = ANIM_TAG_TAG_HAND,
    .paletteTag = ANIM_TAG_TAG_HAND,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimClappingHand,
};

const struct SpriteTemplate gClappingHand2SpriteTemplate =
{
    .tileTag = ANIM_TAG_TAG_HAND,
    .paletteTag = ANIM_TAG_TAG_HAND,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimClappingHand2,
};

const union AnimCmd gRapidSpinAnimCmds[] =
{
    ANIMCMD_FRAME(0, 2),
    ANIMCMD_FRAME(8, 2),
    ANIMCMD_FRAME(16, 2),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gRapidSpinAnimTable[] =
{
    gRapidSpinAnimCmds,
};

const struct SpriteTemplate gRapidSpinSpriteTemplate =
{
    .tileTag = ANIM_TAG_RAPID_SPIN,
    .paletteTag = ANIM_TAG_RAPID_SPIN,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = gRapidSpinAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRapidSpin,
};

static const union AffineAnimCmd sAffineAnims_Torment[] =
{
    AFFINEANIMCMD_FRAME(-12, 8, 0, 4),
    AFFINEANIMCMD_FRAME(20, -20, 0, 4),
    AFFINEANIMCMD_FRAME(-8, 12, 0, 4),
    AFFINEANIMCMD_END,
};

const union AnimCmd gTriAttackTriangleAnimCmds[] =
{
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_END,
};

const union AnimCmd *const gTriAttackTriangleAnimTable[] =
{
    gTriAttackTriangleAnimCmds,
};

const union AffineAnimCmd gTriAttackTriangleAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0, 0, 5, 40),
    AFFINEANIMCMD_FRAME(0, 0, 10, 10),
    AFFINEANIMCMD_FRAME(0, 0, 15, 10),
    AFFINEANIMCMD_FRAME(0, 0, 20, 40),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gTriAttackTriangleAffineAnimTable[] =
{
    gTriAttackTriangleAffineAnimCmds,
};

const struct SpriteTemplate gTriAttackTriangleSpriteTemplate =
{
    .tileTag = ANIM_TAG_TRI_ATTACK_TRIANGLE,
    .paletteTag = ANIM_TAG_TRI_ATTACK_TRIANGLE,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gTriAttackTriangleAnimTable,
    .images = NULL,
    .affineAnims = gTriAttackTriangleAffineAnimTable,
    .callback = AnimTriAttackTriangle,
};

const union AnimCmd gEclipsingOrbAnimCmds[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_FRAME(32, 3),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_FRAME(32, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 3, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 3, .hFlip = TRUE),
    ANIMCMD_LOOP(1),
    ANIMCMD_END,
};

const union AnimCmd *const gEclipsingOrbAnimTable[] =
{
    gEclipsingOrbAnimCmds,
};

const struct SpriteTemplate gEclipsingOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_ECLIPSING_ORB,
    .paletteTag = ANIM_TAG_ECLIPSING_ORB,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gEclipsingOrbAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSpriteOnMonPos,
};

const union AffineAnimCmd DefenseCurlDeformMonAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(-12, 20, 0, 8),
    AFFINEANIMCMD_FRAME(12, -20, 0, 8),
    AFFINEANIMCMD_LOOP(2),
    AFFINEANIMCMD_END,
};

const struct SpriteTemplate gBatonPassPokeballSpriteTemplate =
{
    .tileTag = ANIM_TAG_POKEBALL,
    .paletteTag = ANIM_TAG_POKEBALL,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBatonPassPokeball,
};

const struct SpriteTemplate gWishStarSpriteTemplate =
{
    .tileTag = ANIM_TAG_GOLD_STARS,
    .paletteTag = ANIM_TAG_GOLD_STARS,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimWishStar,
};

const struct SpriteTemplate gMiniTwinklingStarSpriteTemplate =
{
    .tileTag = ANIM_TAG_GOLD_STARS,
    .paletteTag = ANIM_TAG_GOLD_STARS,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMiniTwinklingStar,
};

const union AffineAnimCmd gStockpileDeformMonAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(8, -8, 0, 12),
    AFFINEANIMCMD_FRAME(-16, 16, 0, 12),
    AFFINEANIMCMD_FRAME(8, -8, 0, 12),
    AFFINEANIMCMD_LOOP(1),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gSpitUpDeformMonAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0, 6, 0, 20),
    AFFINEANIMCMD_FRAME(0, 0, 0, 20),
    AFFINEANIMCMD_FRAME(0, -18, 0, 6),
    AFFINEANIMCMD_FRAME(-18, -18, 0, 3),
    AFFINEANIMCMD_FRAME(0, 0, 0, 15),
    AFFINEANIMCMD_FRAME(4, 4, 0, 13),
    AFFINEANIMCMD_END,
};

const struct SpriteTemplate gSwallowBlueOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLUE_ORB,
    .paletteTag = ANIM_TAG_BLUE_ORB,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSwallowBlueOrb,
};

const union AffineAnimCmd gSwallowDeformMonAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0, 6, 0, 20),
    AFFINEANIMCMD_FRAME(0, 0, 0, 20),
    AFFINEANIMCMD_FRAME(7, -30, 0, 6),
    AFFINEANIMCMD_FRAME(0, 0, 0, 20),
    AFFINEANIMCMD_FRAME(-2, 3, 0, 20),
    AFFINEANIMCMD_END,
};

const s8 gMorningSunLightBeamCoordsTable[] =
{
    0xE8,
    0x18,
    0xFC,
    0x00,
};

const union AnimCmd gGreenStarAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_FRAME(4, 6),
    ANIMCMD_JUMP(0),
};

const union AnimCmd gGreenStarAnimCmds2[] =
{
    ANIMCMD_FRAME(8, 6),
    ANIMCMD_END,
};

const union AnimCmd gGreenStarAnimCmds3[] =
{
    ANIMCMD_FRAME(12, 6),
    ANIMCMD_END,
};

const union AnimCmd *const gGreenStarAnimTable[] =
{
    gGreenStarAnimCmds1,
    gGreenStarAnimCmds2,
    gGreenStarAnimCmds3,
};

const struct SpriteTemplate gGreenStarSpriteTemplate =
{
    .tileTag = ANIM_TAG_GREEN_STAR,
    .paletteTag = ANIM_TAG_GREEN_STAR,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gGreenStarAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimGreenStar,
};

const s8 gDoomDesireLightBeamCoordTable[] =
{
    0x78,
    0x50,
    0x28,
    0x00,
};

const u8 gDoomDesireLightBeamDelayTable[] =
{
    0,
    0,
    0,
    0,
    50,
};

const union AffineAnimCmd gStrongFrustrationAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0, -15, 0, 7),
    AFFINEANIMCMD_FRAME(0, 15, 0, 7),
    AFFINEANIMCMD_LOOP(2),
    AFFINEANIMCMD_END,
};

const struct SpriteTemplate gWeakFrustrationAngerMarkSpriteTemplate =
{
    .tileTag = ANIM_TAG_ANGER,
    .paletteTag = ANIM_TAG_ANGER,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimWeakFrustrationAngerMark,
};

const union AnimCmd gSweetScentPetalAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(1, 8),
    ANIMCMD_FRAME(2, 8),
    ANIMCMD_FRAME(3, 8),
    ANIMCMD_FRAME(3, 8, .vFlip = TRUE),
    ANIMCMD_FRAME(2, 8, .vFlip = TRUE),
    ANIMCMD_FRAME(0, 8, .vFlip = TRUE),
    ANIMCMD_FRAME(1, 8, .vFlip = TRUE),
    ANIMCMD_JUMP(0),
};

const union AnimCmd gSweetScentPetalAnimCmds2[] =
{
    ANIMCMD_FRAME(0, 8, .hFlip = TRUE),
    ANIMCMD_FRAME(1, 8, .hFlip = TRUE),
    ANIMCMD_FRAME(2, 8, .hFlip = TRUE),
    ANIMCMD_FRAME(3, 8, .hFlip = TRUE),
    ANIMCMD_FRAME(3, 8, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(2, 8, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(0, 8, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(1, 8, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_JUMP(0),
};

const union AnimCmd gSweetScentPetalAnimCmds3[] =
{
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_END,
};

const union AnimCmd *const gSweetScentPetalAnimCmdTable[] =
{
    gSweetScentPetalAnimCmds1,
    gSweetScentPetalAnimCmds2,
    gSweetScentPetalAnimCmds3,
};

const struct SpriteTemplate gSweetScentPetalSpriteTemplate =
{
    .tileTag = ANIM_TAG_PINK_PETAL,
    .paletteTag = ANIM_TAG_PINK_PETAL,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gSweetScentPetalAnimCmdTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSweetScentPetal,
};

static const u16 sUnusedPalette[] = INCGFX_U16("graphics/battle_anims/unused/unknown.pal", ".gbapal");

const union AnimCmd gPainSplitAnimCmds[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_FRAME(4, 9),
    ANIMCMD_FRAME(8, 5),
    ANIMCMD_END,
};

const union AnimCmd *const gPainSplitAnimCmdTable[] =
{
    gPainSplitAnimCmds,
};

const struct SpriteTemplate gPainSplitProjectileSpriteTemplate =
{
    .tileTag = ANIM_TAG_PAIN_SPLIT,
    .paletteTag = ANIM_TAG_PAIN_SPLIT,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gPainSplitAnimCmdTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimPainSplitProjectile,
};

const struct SpriteTemplate gFlatterConfettiSpriteTemplate =
{
    .tileTag = ANIM_TAG_CONFETTI,
    .paletteTag = ANIM_TAG_CONFETTI,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFlatterConfetti,
};

const struct SpriteTemplate gFlatterSpotlightSpriteTemplate =
{
    .tileTag = ANIM_TAG_SPOTLIGHT,
    .paletteTag = ANIM_TAG_SPOTLIGHT,
    .oam = &gOamData_AffineDouble_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSpotlightAffineAnimTable,
    .callback = AnimFlatterSpotlight,
};

const struct SpriteTemplate gReversalOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLUE_ORB,
    .paletteTag = ANIM_TAG_BLUE_ORB,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimReversalOrb,
};

const union AffineAnimCmd gDeepInhaleAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(16, 0, 0, 4),
    AFFINEANIMCMD_FRAME(0, -3, 0, 16),
    AFFINEANIMCMD_FRAME(4, 0, 0, 4),
    AFFINEANIMCMD_FRAME(0, 0, 0, 24),
    AFFINEANIMCMD_FRAME(-5, 3, 0, 16),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gYawnCloudAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x80, 0x80, 0, 0),
    AFFINEANIMCMD_FRAME(-8, -8, 0, 8),
    AFFINEANIMCMD_FRAME(8, 8, 0, 8),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd gYawnCloudAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, 0, 0),
    AFFINEANIMCMD_FRAME(8, 8, 0, 8),
    AFFINEANIMCMD_FRAME(-8, -8, 0, 8),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd gYawnCloudAffineAnimCmds3[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(8, 8, 0, 8),
    AFFINEANIMCMD_FRAME(-8, -8, 0, 8),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gYawnCloudAffineAnimTable[] =
{
    gYawnCloudAffineAnimCmds1,
    gYawnCloudAffineAnimCmds2,
    gYawnCloudAffineAnimCmds3,
};

const struct SpriteTemplate gYawnCloudSpriteTemplate =
{
    .tileTag = ANIM_TAG_PINK_CLOUD,
    .paletteTag = ANIM_TAG_PINK_CLOUD,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gYawnCloudAffineAnimTable,
    .callback = AnimYawnCloud,
};

const union AffineAnimCmd gSmokeBallEscapeCloudAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x80, 0x80, 0, 0),
    AFFINEANIMCMD_FRAME(-4, -6, 0, 16),
    AFFINEANIMCMD_FRAME(4, 6, 0, 16),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd gSmokeBallEscapeCloudAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0xC0, 0xC0, 0, 0),
    AFFINEANIMCMD_FRAME(4, 6, 0, 16),
    AFFINEANIMCMD_FRAME(-4, -6, 0, 16),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd gSmokeBallEscapeCloudAffineAnimCmds3[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(4, 6, 0, 16),
    AFFINEANIMCMD_FRAME(-4, -6, 0, 16),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd gSmokeBallEscapeCloudAffineAnimCmds4[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(8, 10, 0, 30),
    AFFINEANIMCMD_FRAME(-8, -10, 0, 16),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gSmokeBallEscapeCloudAffineAnimTable[] =
{
    gSmokeBallEscapeCloudAffineAnimCmds1,
    gSmokeBallEscapeCloudAffineAnimCmds2,
    gSmokeBallEscapeCloudAffineAnimCmds3,
    gSmokeBallEscapeCloudAffineAnimCmds4,
};

const struct SpriteTemplate gSmokeBallEscapeCloudSpriteTemplate =
{
    .tileTag = ANIM_TAG_PINK_CLOUD,
    .paletteTag = ANIM_TAG_PINK_CLOUD,
    .oam = &gOamData_AffineDouble_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gSmokeBallEscapeCloudAffineAnimTable,
    .callback = AnimSmokeBallEscapeCloud,
};

const union AffineAnimCmd gFacadeSquishAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(-16, 16, 0, 6),
    AFFINEANIMCMD_FRAME(16, -16, 0, 12),
    AFFINEANIMCMD_FRAME(-16, 16, 0, 6),
    AFFINEANIMCMD_END,
};

const struct SpriteTemplate gFacadeSweatDropSpriteTemplate =
{
    .tileTag = ANIM_TAG_SWEAT_DROP,
    .paletteTag = ANIM_TAG_SWEAT_DROP,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFacadeSweatDrop,
};

const u16 gFacadeBlendColors[] = {
    RGB(28, 25,  1),
    RGB(28, 21,  5),
    RGB(27, 18,  8),
    RGB(27, 14, 11),
    RGB(26, 10, 15),
    RGB(26,  7, 18),
    RGB(25,  3, 21),
    RGB(25,  0, 25),
    RGB(25,  0, 23),
    RGB(25,  0, 20),
    RGB(25,  0, 16),
    RGB(25,  0, 13),
    RGB(26,  0, 10),
    RGB(26,  0,  6),
    RGB(26,  0,  3),
    RGB(27,  0,  0),
    RGB(27,  1,  0),
    RGB(27,  5,  0),
    RGB(27,  9,  0),
    RGB(27, 12,  0),
    RGB(28, 16,  0),
    RGB(28, 19,  0),
    RGB(28, 23,  0),
    RGB(29, 27,  0),
};

const union AnimCmd gRoarNoiseLineAnimCmds1[] =
{
    ANIMCMD_FRAME(0, 3),
    ANIMCMD_FRAME(16, 3),
    ANIMCMD_JUMP(0),
};

const union AnimCmd gRoarNoiseLineAnimCmds2[] =
{
    ANIMCMD_FRAME(32, 3),
    ANIMCMD_FRAME(48, 3),
    ANIMCMD_JUMP(0),
};

const union AnimCmd *const gRoarNoiseLineAnimTable[] =
{
    gRoarNoiseLineAnimCmds1,
    gRoarNoiseLineAnimCmds2,
};

const struct SpriteTemplate gRoarNoiseLineSpriteTemplate =
{
    .tileTag = ANIM_TAG_NOISE_LINE,
    .paletteTag = ANIM_TAG_NOISE_LINE,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gRoarNoiseLineAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRoarNoiseLine,
};

const struct SpriteTemplate gGlareEyeDotSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMALL_RED_EYE,
    .paletteTag = ANIM_TAG_SMALL_RED_EYE,
    .oam = &gOamData_AffineOff_ObjNormal_8x8,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimGlareEyeDot,
};

const struct SpriteTemplate gAssistPawprintSpriteTemplate =
{
    .tileTag = ANIM_TAG_PAW_PRINT,
    .paletteTag = ANIM_TAG_PAW_PRINT,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimAssistPawprint,
};

const union AffineAnimCmd gBarrageBallAffineAnimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0, 0, -4, 24),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gBarrageBallAffineAnimCmds2[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, -64, 0),
    AFFINEANIMCMD_FRAME(0, 0, 4, 24),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gBarrageBallAffineAnimTable[] =
{
    gBarrageBallAffineAnimCmds1,
    gBarrageBallAffineAnimCmds2,
};

const struct SpriteTemplate gBarrageBallSpriteTemplate =
{
    .tileTag = ANIM_TAG_RED_BALL,
    .paletteTag = ANIM_TAG_RED_BALL,
    .oam = &gOamData_AffineNormal_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gBarrageBallAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

const struct SpriteTemplate gSmellingSaltsHandSpriteTemplate =
{
    .tileTag = ANIM_TAG_TAG_HAND,
    .paletteTag = ANIM_TAG_TAG_HAND,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSmellingSaltsHand,
};

const union AffineAnimCmd gSmellingSaltsSquishAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0, -16, 0, 6),
    AFFINEANIMCMD_FRAME(0, 16, 0, 6),
    AFFINEANIMCMD_END,
};

const struct SpriteTemplate gSmellingSaltExclamationSpriteTemplate =
{
    .tileTag = ANIM_TAG_SMELLINGSALT_EFFECT,
    .paletteTag = ANIM_TAG_SMELLINGSALT_EFFECT,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSmellingSaltExclamation,
};

const struct SpriteTemplate gHelpingHandClapSpriteTemplate =
{
    .tileTag = ANIM_TAG_TAG_HAND,
    .paletteTag = ANIM_TAG_TAG_HAND,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimHelpingHandClap,
};

const struct SpriteTemplate gForesightMagnifyingGlassSpriteTemplate =
{
    .tileTag = ANIM_TAG_MAGNIFYING_GLASS,
    .paletteTag = ANIM_TAG_MAGNIFYING_GLASS,
    .oam = &gOamData_AffineOff_ObjBlend_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimForesightMagnifyingGlass,
};

const struct SpriteTemplate gMeteorMashStarSpriteTemplate =
{
    .tileTag = ANIM_TAG_GOLD_STARS,
    .paletteTag = ANIM_TAG_GOLD_STARS,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimMeteorMashStar,
};

static const struct SpriteTemplate sUnusedStarBurstSpriteTemplate =
{
    .tileTag = ANIM_TAG_GOLD_STARS,
    .paletteTag = ANIM_TAG_GOLD_STARS,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimParticleBurst,
};

const struct SpriteTemplate gBlockXSpriteTemplate =
{
    .tileTag = ANIM_TAG_X_SIGN,
    .paletteTag = ANIM_TAG_X_SIGN,
    .oam = &gOamData_AffineOff_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBlockX,
};

static const struct SpriteTemplate sUnusedItemBagStealSpriteTemplate =
{
    .tileTag = ANIM_TAG_ITEM_BAG,
    .paletteTag = ANIM_TAG_ITEM_BAG,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimUnusedItemBagSteal,
};

const union AnimCmd gKnockOffStrikeAnimCmds[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(64, 4),
    ANIMCMD_END,
};

const union AnimCmd *const gKnockOffStrikeAnimTable[] =
{
    gKnockOffStrikeAnimCmds,
};

const union AffineAnimCmd gKnockOffStrikeAffineanimCmds1[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, -4, 8),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd gKnockOffStrikeAffineanimCmds2[] =
{
    AFFINEANIMCMD_FRAME(-0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 4, 8),
    AFFINEANIMCMD_END,
};

const union AffineAnimCmd *const gKnockOffStrikeAffineAnimTable[] =
{
    gKnockOffStrikeAffineanimCmds1,
    gKnockOffStrikeAffineanimCmds2,
};

const struct SpriteTemplate gKnockOffStrikeSpriteTemplate =
{
    .tileTag = ANIM_TAG_SLAM_HIT_2,
    .paletteTag = ANIM_TAG_SLAM_HIT_2,
    .oam = &gOamData_AffineNormal_ObjNormal_64x64,
    .anims = gKnockOffStrikeAnimTable,
    .images = NULL,
    .affineAnims = gKnockOffStrikeAffineAnimTable,
    .callback = AnimKnockOffStrike,
};

const union AffineAnimCmd gRecycleSpriteAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0, 0, -4, 64),
    AFFINEANIMCMD_JUMP(0),
};

const union AffineAnimCmd *const gRecycleSpriteAffineAnimTable[] =
{
    gRecycleSpriteAffineAnimCmds,
};

const struct SpriteTemplate gRecycleSpriteTemplate =
{
    .tileTag = ANIM_TAG_RECYCLE,
    .paletteTag = ANIM_TAG_RECYCLE,
    .oam = &gOamData_AffineNormal_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gRecycleSpriteAffineAnimTable,
    .callback = AnimRecycle,
};

const union AffineAnimCmd gSlackOffSquishAffineAnimCmds[] =
{
    AFFINEANIMCMD_FRAME(0, 16, 0, 4),
    AFFINEANIMCMD_FRAME(-2, 0, 0, 8),
    AFFINEANIMCMD_FRAME(0, 4, 0, 4),
    AFFINEANIMCMD_FRAME(0, 0, 0, 24),
    AFFINEANIMCMD_FRAME(1, -5, 0, 16),
    AFFINEANIMCMD_END,
};

#define sSpeedX   data[0]
#define sDuration data[1]
#define sX        data[2] // 8 bits of fraction

static void AnimBlackSmoke(struct Sprite *sprite)
{
    CMD_ARGS(x, y, speed, flipped, duration);

    sprite->x += cmd->x;
    sprite->y += cmd->y;

    if (!cmd->flipped)
        sprite->sSpeedX = cmd->speed;
    else
        sprite->sSpeedX = -cmd->speed;

    sprite->sDuration = cmd->duration;
    sprite->callback = AnimBlackSmoke_Step;
}

static void AnimBlackSmoke_Step(struct Sprite *sprite)
{
    if (sprite->sDuration > 0)
    {
        sprite->x2 = sprite->sX >> 8;
        sprite->sX += sprite->sSpeedX;
        sprite->invisible ^= 1;
        sprite->sDuration--;
    }
    else
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sSpeedX
#undef sDuration
#undef sX

void AnimTask_SmokescreenImpact(u8 taskId)
{
    SmokescreenImpact(
        GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + 8,
        GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + 8,
        FALSE);
    DestroyAnimVisualTask(taskId);
}

#define sBlend data[1]

static void AnimWhiteHalo(struct Sprite *sprite)
{
    sprite->sWait_Duration = 90;
    sprite->callback = WaitAnimForDuration;
    sprite->sBlend = 7;
    StoreSpriteCallbackInData6(sprite, AnimWhiteHalo_Step1);
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlend, 16 - sprite->sBlend));
}

static void AnimWhiteHalo_Step1(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlend, 16 - sprite->sBlend));
    if (--sprite->sBlend < 0)
    {
        sprite->invisible = TRUE;
        sprite->callback = AnimWhiteHalo_Step2;
    }
}

#undef sBlend

static void AnimWhiteHalo_Step2(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    DestroyAnimSprite(sprite);
}

static void AnimTealAlert(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration);

    u16 rotation;
    u8 x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    u8 y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);

    InitSpritePosToAnimTarget(sprite, TRUE);

    rotation = ArcTan2Neg(sprite->x - x, sprite->y - y);
    rotation += 0x6000;
    if (IsContest())
        rotation += 0x4000;

    TrySetSpriteRotScale(sprite, FALSE, 0x100, 0x100, rotation);

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = x;
    sprite->sTransl_DestY = y;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sBlend      data[0]
#define sFadingOut  data[1]
#define sBlendTimer data[1]
#define sTimer      data[2]
#define sShakeFrame data[3]
#define sShakeTimer data[4]

static void AnimMeanLookEye(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
    sprite->sBlend = 4;
    sprite->callback = AnimMeanLookEye_Step1;
}

static void AnimMeanLookEye_Step1(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlend, 16 - sprite->sBlend));

    if (sprite->sFadingOut)
        sprite->sBlend--;
    else
        sprite->sBlend++;

    if (sprite->sBlend == 15 || sprite->sBlend == 4)
        sprite->sFadingOut ^= 1;

    if (sprite->sTimer++ > 70)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        StartSpriteAffineAnim(sprite, 1);
        sprite->sTimer = 0;
        sprite->invisible = TRUE;
        sprite->affineAnimPaused = 1;
        sprite->callback = AnimMeanLookEye_Step2;
    }
}

static void AnimMeanLookEye_Step2(struct Sprite *sprite)
{
    if (sprite->sTimer++ > 9)
    {
        sprite->invisible = FALSE;
        sprite->affineAnimPaused = 0;
        if (sprite->affineAnimEnded)
            sprite->callback = AnimMeanLookEye_Step3;
    }
}

static void AnimMeanLookEye_Step3(struct Sprite *sprite)
{
    switch (sprite->sShakeFrame)
    {
    case 0:
    case 1:
        sprite->x2 = 1;
        sprite->y2 = 0;
        break;
    case 2:
    case 3:
        sprite->x2 = -1;
        sprite->y2 = 0;
        break;
    case 4:
    case 5:
        sprite->x2 = 0;
        sprite->y2 = 1;
        break;
    case 6:
    default:
        sprite->x2 = 0;
        sprite->y2 = -1;
        break;
    }

    if (++sprite->sShakeFrame > 7)
        sprite->sShakeFrame = 0;

    if (sprite->sShakeTimer++ > 15)
    {
        sprite->sBlend = 16;
        sprite->sBlendTimer = 0;
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlend, 0));
        sprite->callback = AnimMeanLookEye_Step4;
    }
}

static void AnimMeanLookEye_Step4(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlend, 16 - sprite->sBlend));

    if (sprite->sBlendTimer++ > 1)
    {
        sprite->sBlend--;
        sprite->sBlendTimer = 0;
    }

    if (sprite->sBlend == 0)
        sprite->invisible = TRUE;

    if (sprite->sBlend < 0)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        DestroyAnimSprite(sprite);
    }
}

#undef sBlend
#undef sFadingOut
#undef sBlendTimer
#undef sTimer
#undef sShakeFrame
#undef sShakeTimer

#define tTimer data[5]

void AnimTask_SetPsychicBackground(u8 taskId)
{
    gTasks[taskId].func = SetPsychicBackground_Step;
    gAnimVisualTaskCount--;
}

static void SetPsychicBackground_Step(u8 taskId)
{
    int i;
    u16 lastColor;
    u8 paletteIndex = GetBattleBgPaletteNum();

    if (++gTasks[taskId].tTimer == 4)
    {
        lastColor = gPlttBufferFaded[BG_PLTT_ID(paletteIndex) + 11];
        for (i = 10; i > 0; i--)
            gPlttBufferFaded[BG_PLTT_ID(paletteIndex) + i + 1] = gPlttBufferFaded[BG_PLTT_ID(paletteIndex) + i];

        gPlttBufferFaded[BG_PLTT_ID(paletteIndex) + 1] = lastColor;
        gTasks[taskId].tTimer = 0;
    }

    if ((u16)gBattleAnimArgs[7] == 0xFFFF)
        DestroyTask(taskId);
}

void AnimTask_FadeScreenToWhite(u8 taskId)
{
    gTasks[taskId].func = FadeScreenToWhite_Step;
    gAnimVisualTaskCount--;
}

static void FadeScreenToWhite_Step(u8 taskId)
{
    int i;
    u16 lastColor;
    u8 paletteIndex = GetBattleBgPaletteNum();

    if (++gTasks[taskId].tTimer == 4)
    {
        lastColor = gPlttBufferFaded[BG_PLTT_ID(paletteIndex) + 11];
        for (i = 10; i > 0; i--)
            gPlttBufferFaded[BG_PLTT_ID(paletteIndex) + i + 1] = gPlttBufferFaded[BG_PLTT_ID(paletteIndex) + i];
        gPlttBufferFaded[BG_PLTT_ID(paletteIndex) + 1] = lastColor;

        lastColor = gPlttBufferUnfaded[BG_PLTT_ID(paletteIndex) + 11];
        for (i = 10; i > 0; i--)
            gPlttBufferUnfaded[BG_PLTT_ID(paletteIndex) + i + 1] = gPlttBufferUnfaded[BG_PLTT_ID(paletteIndex) + i];
        gPlttBufferUnfaded[BG_PLTT_ID(paletteIndex) + 1] = lastColor;

        gTasks[taskId].tTimer = 0;
    }

    if ((u16)gBattleAnimArgs[7] == 0xFFFF)
        DestroyTask(taskId);
}

#undef tTimer

static void AnimSpikes(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration);

    s16 x, y;

    InitSpritePosToAnimAttacker(sprite, TRUE);
    SetAverageBattlerPositions(gBattleAnimTarget, FALSE, &x, &y);

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;

    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = x + cmd->targetX;
    sprite->sTransl_DestY = y + cmd->targetY;
    sprite->sTransl_ArcAmpl = -50;

    InitAnimArcTranslation(sprite);
    sprite->callback = AnimSpikes_Step1;
}

#define sTimer data[1]

static void AnimSpikes_Step1(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
    {
        sprite->sWait_Duration = 30;
        sprite->sTimer = 0;
        sprite->callback = WaitAnimForDuration;
        StoreSpriteCallbackInData6(sprite, AnimSpikes_Step2);
    }
}

static void AnimSpikes_Step2(struct Sprite *sprite)
{
    if (sprite->sTimer & 1)
        sprite->invisible ^= 1;

    if (++sprite->sTimer == 16)
        DestroyAnimSprite(sprite);
}

#undef sTimer

static void AnimLeer(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    SetSpriteCoordsToAnimAttackerCoords(sprite);
    SetAnimSpriteInitialXOffset(sprite, cmd->x);
    sprite->y += cmd->y;
    sprite->callback = RunStoredCallbackWhenAnimEnds;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sTimer  data[0]
#define sSpeedX data[1]
#define sSpeedY data[2]
#define sX      data[3] // Halves of a pixel
#define sY      data[4] // Halves of a pixel

static void AnimLetterZ(struct Sprite *sprite)
{
    CMD_ARGS(x, y, speedX, speedY);

    int sinePhase;
    if (sprite->sTimer == 0)
    {
        SetSpriteCoordsToAnimAttackerCoords(sprite);
        SetAnimSpriteInitialXOffset(sprite, cmd->x);
        if (!IsContest())
        {
            if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
            {
                sprite->sSpeedX = cmd->speedX;
                sprite->sSpeedY = cmd->speedY;
            }
            else
            {
                sprite->sSpeedX = -1 * cmd->speedX;
                sprite->sSpeedY = -1 * cmd->speedY;
            }
        }
        else
        {
            sprite->sSpeedX = -1 * cmd->speedX;
            sprite->sSpeedY = cmd->speedY;
        }
    }

    sprite->sTimer++;
    sinePhase = (sprite->sTimer * 20) & 0xFF;
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x2 = sprite->sX / 2;
    sprite->y2 = Sin(sinePhase & 0xFF, 5) + (sprite->sY / 2);

    if ((u16)(sprite->x + sprite->x2) > DISPLAY_WIDTH)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sSpeedX
#undef sSpeedY
#undef sX
#undef sY

static void AnimFang(struct Sprite *sprite)
{
    if (sprite->animEnded)
        DestroyAnimSprite(sprite);
}

void AnimTask_IsTargetPlayerSide(u8 taskId)
{
    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_OPPONENT)
        gBattleAnimArgs[ARG_RET_ID] = FALSE;
    else
        gBattleAnimArgs[ARG_RET_ID] = TRUE;

    DestroyAnimVisualTask(taskId);
}

void AnimTask_IsHealingMove(u8 taskId)
{
    if (gAnimMoveDmg > 0)
        gBattleAnimArgs[ARG_RET_ID] = FALSE;
    else
        gBattleAnimArgs[ARG_RET_ID] = TRUE;

    DestroyAnimVisualTask(taskId);
}

static void AnimSpotlight(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR | WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ);
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJWIN_ON);
    gBattle_WIN0H = 0;
    gBattle_WIN0V = 0;
    SetGpuReg(REG_OFFSET_WIN0H, gBattle_WIN0H);
    SetGpuReg(REG_OFFSET_WIN0V, gBattle_WIN0V);

    InitSpritePosToAnimTarget(sprite, FALSE);

    sprite->oam.objMode = ST_OAM_OBJ_WINDOW;
    sprite->invisible = TRUE;
    sprite->callback = AnimSpotlight_Step1;
}

#define sState data[0]
#define sX     data[1] // 8 bits of fraction
#define sTimer data[2]

static void AnimSpotlight_Step1(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->invisible = FALSE;
        if (sprite->affineAnimEnded)
            sprite->sState++;
        break;
    case 1:
    case 3:
        sprite->sX += 117;
        sprite->x2 = sprite->sX >> 8;
        if (++sprite->sTimer == 21)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 2:
        sprite->sX -= 117;
        sprite->x2 = sprite->sX >> 8;
        if (++sprite->sTimer == 41)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 4:
        ChangeSpriteAffineAnim(sprite, 1);
        sprite->sState++;
        break;
    case 5:
        if (sprite->affineAnimEnded)
        {
            sprite->invisible = TRUE;
            sprite->callback = AnimSpotlight_Step2;
        }
        break;
    }
}

#undef sState
#undef sX
#undef sTimer

static void AnimSpotlight_Step2(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR | WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR);
    SetGpuReg(REG_OFFSET_DISPCNT, GetGpuReg(REG_OFFSET_DISPCNT) ^ DISPCNT_OBJWIN_ON);
    DestroyAnimSprite(sprite);
}

#define sClapCount data[0]
#define sSpeedX    data[1]
#define sMovingOut data[2]
#define sSilent    data[3] // Non-zero for the right hand and for AnimClappingHand2

static void AnimClappingHand(struct Sprite *sprite)
{
    CMD_ARGS(x, y, rightHand, relativeTo, clapCount);

    if (cmd->relativeTo == 0)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
    }

    sprite->x += cmd->x;
    sprite->y += cmd->y;
    sprite->oam.tileNum += 16;

    if (cmd->rightHand == 0)
    {
        sprite->oam.matrixNum = ST_OAM_HFLIP;
        sprite->x2 = -12;
        sprite->sSpeedX = 2;
    }
    else
    {
        sprite->x2 = 12;
        sprite->sSpeedX = -2;
    }

    sprite->sClapCount = cmd->clapCount;

    if (sprite->sSilent != 255)
        sprite->sSilent = cmd->rightHand;

    sprite->callback = AnimClappingHand_Step;
}

static void AnimClappingHand_Step(struct Sprite *sprite)
{
    if (sprite->sMovingOut == 0)
    {
        sprite->x2 += sprite->sSpeedX;
        if (sprite->x2 == 0)
        {
            sprite->sMovingOut++;
            if (sprite->sSilent == 0)
            {
                PlaySE1WithPanning(SE_M_ENCORE, BattleAnimAdjustPanning(SOUND_PAN_ATTACKER));
            }
        }
    }
    else
    {
        sprite->x2 -= sprite->sSpeedX;
        if (abs(sprite->x2) == 12)
        {
            sprite->sClapCount--;
            sprite->sMovingOut--;
        }

    }

    if (sprite->sClapCount == 0)
        DestroyAnimSprite(sprite);
}

static void AnimClappingHand2(struct Sprite *sprite)
{
    sprite->oam.objMode = ST_OAM_OBJ_WINDOW;
    sprite->sSilent = 255;
    AnimClappingHand(sprite);
}

#undef sClapCount
#undef sSpeedX
#undef sMovingOut
#undef sSilent

void AnimTask_CreateSpotlight(u8 taskId)
{
    if (IsContest())
    {
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ);
        gBattle_WIN1H = WIN_RANGE(152, DISPLAY_WIDTH);
        gBattle_WIN1V = WIN_RANGE(0, DISPLAY_HEIGHT);
        SetGpuReg(REG_OFFSET_WIN1H, gBattle_WIN0H);
        SetGpuReg(REG_OFFSET_WIN1V, gBattle_WIN0V);
    }
    else
    {
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ);
        gBattle_WIN1H = WIN_RANGE(0, DISPLAY_WIDTH);
        gBattle_WIN1V = WIN_RANGE(120, DISPLAY_HEIGHT);
        SetGpuReg(REG_OFFSET_WIN1H, gBattle_WIN1H);
        SetGpuReg(REG_OFFSET_WIN1V, gBattle_WIN1V);
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN1_ON);
    }

    DestroyAnimVisualTask(taskId);
}

void AnimTask_RemoveSpotlight(u8 taskId)
{
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR);
    gBattle_WIN1H = 0;
    gBattle_WIN1V = 0;
    if (!IsContest())
        ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN1_ON);

    DestroyAnimVisualTask(taskId);
}

#define sRising     data[0]
#define sAngle      data[1]
#define sAngleSpeed data[2]
#define sSpeedY     data[3]
#define sDestY      data[4]

static void AnimRapidSpin(struct Sprite *sprite)
{
    CMD_ARGS(onTarget, x, y, targetY, angleSpeed, speedY);

    if (cmd->onTarget == 0)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y);
    }

    sprite->y2 = cmd->y;

    sprite->sRising = (sprite->y2 > cmd->targetY);
    sprite->sAngle = 0;
    sprite->sAngleSpeed = cmd->angleSpeed;
    sprite->sSpeedY = cmd->speedY;
    sprite->sDestY = cmd->targetY;
    sprite->callback = AnimRapidSpin_Step;
}

static void AnimRapidSpin_Step(struct Sprite *sprite)
{
    sprite->sAngle = (sprite->sAngle + sprite->sAngleSpeed) & 0xFF;
    sprite->x2 = gSineTable[sprite->sAngle] >> 4;
    sprite->y2 += sprite->sSpeedY;

    if (sprite->sRising)
    {
        if (sprite->y2 < sprite->sDestY)
            DestroyAnimSprite(sprite);
    }
    else
    {
        if (sprite->y2 > sprite->sDestY)
            DestroyAnimSprite(sprite);
    }
}

#undef sRising
#undef sAngle
#undef sAngleSpeed
#undef sSpeedY
#undef sDestY

#define tTop        data[0]
#define tMiddle     data[1]
#define tMinTop     data[2]
#define tBottom     data[3]
#define tDelay      data[4]
#define tSpeed      data[5]
#define tTimer      data[6]
#define tToggle     data[7]
#define tBgX        data[8]
#define tBgXWrapped data[9]
#define tReverse    data[10]
#define tLowerBgX   data[11]
#define tUpperBgX   data[12]
#define tDone       data[15]

void AnimTask_RapinSpinMonElevation(u8 taskId)
{
    CMD_ARGS(relativeTo, speed, reverse);

    struct Task *task = &gTasks[taskId];
    struct ScanlineEffectParams scanlineParams;
    s16 i, battlerY, initialBgX;
    u8 bgPriorityRank;

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        battlerY = GetBattlerYCoordWithElevation(gBattleAnimAttacker);
        bgPriorityRank = GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker);
    }
    else
    {
        battlerY = GetBattlerYCoordWithElevation(gBattleAnimTarget);
        bgPriorityRank = GetBattlerSpriteBGPriorityRank(gBattleAnimTarget);
    }
    task->tTop = battlerY + 36;
    task->tMiddle = task->tTop;
    task->tMinTop = battlerY - 33;
    if (task->tMinTop < 0)
        task->tMinTop = 0;
    task->tBottom = task->tTop;
    task->tDelay = 8;
    task->tSpeed = cmd->speed;
    task->tTimer = 0;
    task->tToggle = 0;
    task->tBgX = (bgPriorityRank == 1) ? gBattle_BG1_X : gBattle_BG2_X;
    task->tBgXWrapped = task->tBgX + DISPLAY_WIDTH;
    task->tReverse = cmd->reverse;
    if (cmd->reverse == 0)
    {
        task->tLowerBgX = task->tBgXWrapped;
        initialBgX = task->tBgX;
    }
    else
    {
        task->tLowerBgX = task->tBgX;
        initialBgX = task->tBgXWrapped;
    }
    task->tDone = 0;
    for (i = task->tMinTop; i <= task->tBottom; i++)
    {
        gScanlineEffectRegBuffers[0][i] = initialBgX;
        gScanlineEffectRegBuffers[1][i] = initialBgX;
    }
    scanlineParams.dmaDest = (bgPriorityRank == 1) ? &REG_BG1HOFS : &REG_BG2HOFS;
    scanlineParams.dmaControl = SCANLINE_EFFECT_DMACNT_16BIT;
    scanlineParams.initState = 1;
    scanlineParams.unused9 = 0;
    ScanlineEffect_SetParams(scanlineParams);
    task->func = RapinSpinMonElevation_Step;
}

static void RapinSpinMonElevation_Step(u8 taskId)
{
    s16 i;
    struct Task *task = &gTasks[taskId];

    task->tTop -= task->tSpeed;
    if (task->tTop < task->tMinTop)
        task->tTop = task->tMinTop;

    if (task->tDelay == 0)
    {
        task->tMiddle -= task->tSpeed;
        if (task->tMiddle < task->tMinTop)
        {
            task->tMiddle = task->tMinTop;
            task->tDone = 1;
        }
    }
    else
    {
        task->tDelay--;
    }

    if (++task->tTimer > 1)
    {
        task->tTimer = 0;
        task->tToggle = task->tToggle == 0 ? 1 : 0;

        if (task->tToggle)
            task->tUpperBgX = task->tBgX;
        else
            task->tUpperBgX = task->tBgXWrapped;
    }

    for (i = task->tTop; i < task->tMiddle; i++)
    {
        gScanlineEffectRegBuffers[0][i] = task->tUpperBgX;
        gScanlineEffectRegBuffers[1][i] = task->tUpperBgX;
    }

    for (i = task->tMiddle; i <= task->tBottom; i++)
    {
        gScanlineEffectRegBuffers[0][i] = task->tLowerBgX;
        gScanlineEffectRegBuffers[1][i] = task->tLowerBgX;
    }

    if (task->tDone)
    {
        if (task->tReverse)
            gScanlineEffect.state = 3;

        DestroyAnimVisualTask(taskId);
    }
}

#undef tTop
#undef tMiddle
#undef tMinTop
#undef tBottom
#undef tDelay
#undef tSpeed
#undef tTimer
#undef tToggle
#undef tBgX
#undef tBgXWrapped
#undef tReverse
#undef tLowerBgX
#undef tUpperBgX
#undef tDone

#define tState         data[0]
#define tNumBubbles    data[1]
#define tX             data[2]
#define tY             data[3]
#define tBubbleXOffset data[4]
#define tBubbleYOffset data[5]
#define tTimer         data[6]
#define tSpriteId      data[15]

void AnimTask_TormentAttacker(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    task->tState = 0;
    task->tNumBubbles = 0;
    task->tX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    task->tY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    task->tBubbleXOffset = 32;
    task->tBubbleYOffset = -20;
    task->tTimer = 0;
    task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->func = TormentAttacker_Step;
}

#define sTaskId    data[0]
#define sCountSlot data[1] // Task data slot counting the active sprites

static void TormentAttacker_Step(u8 taskId)
{
    int attackerX, bubbleXOffset;
    s16 x, y;
    u16 i, j;
    u8 spriteId;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        attackerX = task->tX;
        if (task->tNumBubbles & 1)
        {
            bubbleXOffset = task->tBubbleXOffset;
            x = attackerX - bubbleXOffset;
        }
        else
        {
            bubbleXOffset = task->tBubbleXOffset;
            x = attackerX + bubbleXOffset;
        }

        y = task->tY + task->tBubbleYOffset;
        spriteId = CreateSprite(&gThoughtBubbleSpriteTemplate, x, y, 6 - task->tNumBubbles);
        PlaySE12WithPanning(SE_M_METRONOME, BattleAnimAdjustPanning(SOUND_PAN_ATTACKER));

        if (spriteId != MAX_SPRITES)
        {
            gSprites[spriteId].hFlip = task->tNumBubbles & 1;
            gSprites[spriteId].callback = SpriteCallbackDummy;
        }

        if (task->tNumBubbles & 1)
        {
            task->tBubbleXOffset -= 6;
            task->tBubbleYOffset -= 6;
        }

        PrepareAffineAnimInTaskData(task, task->tSpriteId, sAffineAnims_Torment);
        task->tNumBubbles++;
        task->tState = 1;
        break;
    case 1:
        if (!RunAffineAnimFromTaskData(task))
        {
            if (task->tNumBubbles == 6)
            {
                task->tTimer = 8;
                task->tState = 3;
            }
            else
            {
                if (task->tNumBubbles <= 2)
                    task->tTimer = 10;
                else
                    task->tTimer = 0;

                task->tState = 2;
            }
        }
        break;
    case 2:
        if (task->tTimer != 0)
            task->tTimer--;
        else
            task->tState = 0;
        break;
    case 3:
        if (task->tTimer != 0)
            task->tTimer--;
        else
            task->tState = 4;
        break;
    case 4:
        for (i = 0, j = 0; i < MAX_SPRITES; i++)
        {
            if (gSprites[i].template == &gThoughtBubbleSpriteTemplate)
            {
                gSprites[i].sTaskId = taskId;
                gSprites[i].sCountSlot = 6;
                StartSpriteAnim(&gSprites[i], 2);
                gSprites[i].callback = TormentAttacker_Callback;

                if (++j == 6)
                    break;
            }
        }

        task->tTimer = j;
        task->tState = 5;
        break;
    case 5:
        if (task->tTimer == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tNumBubbles
#undef tX
#undef tY
#undef tBubbleXOffset
#undef tBubbleYOffset
#undef tTimer
#undef tSpriteId

static void TormentAttacker_Callback(struct Sprite *sprite)
{
    if (sprite->animEnded)
    {
        gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
        DestroySprite(sprite);
    }
}

#undef sTaskId
#undef sCountSlot

#define sTimer data[0]

static void AnimTriAttackTriangle(struct Sprite *sprite)
{
    if (sprite->sTimer == 0)
        InitSpritePosToAnimAttacker(sprite, FALSE);

    if (++sprite->sTimer < 40)
    {
        u16 frame = sprite->sTimer;
        if ((frame & 1) == 0)
            sprite->invisible = TRUE;
        else
            sprite->invisible = FALSE;
    }

    if (sprite->sTimer > 30)
        sprite->invisible = FALSE;

    if (sprite->sTimer == 61)
    {
        StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->x2 = 0;
        sprite->y2 = 0;
        sprite->sTransl_Duration = 20;
        sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
        sprite->callback = StartAnimLinearTranslation;
    }
}

#undef sTimer

#define tState data[0]

void AnimTask_DefenseCurlDeformMon(u8 taskId)
{
    switch (gTasks[taskId].tState)
    {
    case 0:
        PrepareAffineAnimInTaskData(&gTasks[taskId], GetAnimBattlerSpriteId(ANIM_ATTACKER), DefenseCurlDeformMonAffineAnimCmds);
        gTasks[taskId].tState++;
        break;
    case 1:
        if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
            DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState

#define sState  data[0]
#define sScaleX data[1]
#define sScaleY data[2]
#define sTimer  data[3]

static void AnimBatonPassPokeball(struct Sprite *sprite)
{
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);

    switch (sprite->sState)
    {
    case 0:
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_NORMAL);
        sprite->sScaleX = 256;
        sprite->sScaleY = 256;
        sprite->sState++;
        break;
    case 1:
        sprite->sScaleX += 96;
        sprite->sScaleY -= 26;
        SetSpriteRotScale(spriteId, sprite->sScaleX, sprite->sScaleY, 0);

        if (++sprite->sTimer == 5)
            sprite->sState++;
        // fall through
    case 2:
        sprite->sScaleX += 96;
        sprite->sScaleY += 48;
        SetSpriteRotScale(spriteId, sprite->sScaleX, sprite->sScaleY, 0);

        if (++sprite->sTimer == 9)
        {
            sprite->sTimer = 0;
            gSprites[spriteId].invisible = TRUE;
            ResetSpriteRotScale(spriteId);
            sprite->sState++;
        }
        break;
    case 3:
        sprite->y2 -= 6;
        if (sprite->y + sprite->y2 < -32)
            DestroyAnimSprite(sprite);
        break;
    }
}

#undef sState
#undef sScaleX
#undef sScaleY
#undef sTimer

static void AnimWishStar(struct Sprite *sprite)
{
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x = -16;
    else
        sprite->x = DISPLAY_WIDTH + 16;

    sprite->y = 0;
    sprite->callback = AnimWishStar_Step;
}

#define sX         data[0] // 4 bits of fraction
#define sFallSpeed data[1] // 8 bits of fraction
#define sTimer     data[2]

static void AnimWishStar_Step(struct Sprite *sprite)
{
    u32 newX;

    sprite->sX += 72;
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        sprite->x2 = sprite->sX >> 4;
    else
        sprite->x2 = -(sprite->sX >> 4);

    sprite->sFallSpeed += 16;
    sprite->y2 += sprite->sFallSpeed >> 8;

    if (++sprite->sTimer % 3 == 0)
    {
        CreateSpriteAndAnimate(
            &gMiniTwinklingStarSpriteTemplate,
            sprite->x + sprite->x2,
            sprite->y + sprite->y2,
            sprite->subpriority + 1);
    }

    newX = sprite->x + sprite->x2 + 32;
    if (newX > DISPLAY_WIDTH + 64)
        DestroyAnimSprite(sprite);
}

#undef sX
#undef sFallSpeed
#undef sTimer

static void AnimMiniTwinklingStar(struct Sprite *sprite)
{
    u8 rand;
    s8 y;

    rand = Random2() & 3;
    if (rand == 0)
        sprite->oam.tileNum += 4;
    else
        sprite->oam.tileNum += 5;

    y = Random2() & 7;
    if (y > 3)
        y = -y;

    sprite->y2 = y;
    sprite->callback = AnimMiniTwinklingStar_Step;
}

#define sTimer        data[0]
#define sFlickerTimer data[1]

static void AnimMiniTwinklingStar_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer < 30)
    {
        if (++sprite->sFlickerTimer == 2)
        {
            sprite->invisible ^= 1;
            sprite->sFlickerTimer = 0;
        }
    }
    else
    {
        if (sprite->sFlickerTimer == 2)
            sprite->invisible = FALSE;

        if (sprite->sFlickerTimer == 3)
        {
            sprite->invisible = TRUE;
            sprite->sFlickerTimer = -1;
        }

        sprite->sFlickerTimer++;
    }

    if (sprite->sTimer > 60)
        DestroySprite(sprite);
}

#undef sTimer
#undef sFlickerTimer

#define tState data[0]

void AnimTask_StockpileDeformMon(u8 taskId)
{
    if (!gTasks[taskId].tState)
    {
        PrepareAffineAnimInTaskData(&gTasks[taskId], GetAnimBattlerSpriteId(ANIM_ATTACKER), gStockpileDeformMonAffineAnimCmds);
        gTasks[taskId].tState++;
    }
    else
    {
        if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
            DestroyAnimVisualTask(taskId);
    }
}

void AnimTask_SpitUpDeformMon(u8 taskId)
{
    if (!gTasks[taskId].tState)
    {
        PrepareAffineAnimInTaskData(&gTasks[taskId], GetAnimBattlerSpriteId(ANIM_ATTACKER), gSpitUpDeformMonAffineAnimCmds);
        gTasks[taskId].tState++;
    }
    else
    {
        if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
            DestroyAnimVisualTask(taskId);
    }
}

#undef tState

#define sState  data[0]
#define sSpeedY data[1] // 8 bits of fraction
#define sDestY  data[2]

static void AnimSwallowBlueOrb(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        InitSpritePosToAnimAttacker(sprite, FALSE);
        sprite->sSpeedY = 0x900;
        sprite->sDestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        sprite->sState++;
        break;
    case 1:
        sprite->y2 -= sprite->sSpeedY >> 8;
        sprite->sSpeedY -= 96;
        if (sprite->y + sprite->y2 > sprite->sDestY)
            DestroyAnimSprite(sprite);
        break;
    }
}

#undef sState
#undef sSpeedY
#undef sDestY

#define tState data[0]

void AnimTask_SwallowDeformMon(u8 taskId)
{
    if (!gTasks[taskId].tState)
    {
        PrepareAffineAnimInTaskData(&gTasks[taskId], GetAnimBattlerSpriteId(ANIM_ATTACKER), gSwallowDeformMonAffineAnimCmds);
        gTasks[taskId].tState++;
    }
    else
    {
        if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
            DestroyAnimVisualTask(taskId);
    }
}

#undef tState

#define tState      data[0]
#define tStretch    data[1]
#define tTimer      data[2]
#define tIsCastform data[10]

void AnimTask_TransformMon(u8 taskId)
{
    CMD_ARGS(castform);

    int i, j;
    u8 position;
    struct BattleAnimBgData animBg;
    u16 *bgTilemap;
    u16 stretch;

    switch (gTasks[taskId].tState)
    {
    case 0:
        SetGpuReg(REG_OFFSET_MOSAIC, 0);
        if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
            SetAnimBgAttribute(1, BG_ANIM_MOSAIC, 1);
        else
            SetAnimBgAttribute(2, BG_ANIM_MOSAIC, 1);

        gTasks[taskId].tIsCastform = cmd->castform;
        gTasks[taskId].tState++;
        break;
    case 1:
        if (gTasks[taskId].tTimer++ > 1)
        {
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tStretch++;
            stretch = gTasks[taskId].tStretch;
            SetGpuReg(REG_OFFSET_MOSAIC, (stretch << 4) | stretch);
            if (stretch == 15)
                gTasks[taskId].tState++;
        }
        break;
    case 2:
        HandleSpeciesGfxDataChange(gBattleAnimAttacker, gBattleAnimTarget, gTasks[taskId].tIsCastform);
        GetBgDataForTransform(&animBg, gBattleAnimAttacker);

        if (IsContest())
            position = B_POSITION_PLAYER_LEFT;
        else
            position = GetBattlerPosition(gBattleAnimAttacker);

        CpuCopy32(gMonSpritesGfxPtr->sprites.ptr[position] + MON_PIC_SIZE * gBattleMonForms[gBattleAnimAttacker], animBg.bgTiles, MON_PIC_SIZE);
        LoadBgTiles(1, animBg.bgTiles, 0x800, animBg.tilesOffset);
        if (IsContest())
        {
            if (IsSpeciesNotUnown(gContestResources->moveAnim->species) != IsSpeciesNotUnown(gContestResources->moveAnim->targetSpecies))
            {
                bgTilemap = (u16 *)animBg.bgTilemap;
                for (i = 0; i < 8; i++)
                {
                    for (j = 0; j < 4; j++)
                    {
                        u16 temp = bgTilemap[j + i * 0x20];
                        bgTilemap[j + i * 0x20] = bgTilemap[(7 - j) + i * 0x20];
                        bgTilemap[(7 - j) + i * 0x20] = temp;
                    }
                }

                for (i = 0; i < 8; i++)
                {
                    for (j = 0; j < 8; j++)
                    {
                       bgTilemap[j + i * 0x20] ^= 0x400;
                    }
                }
            }

            if (IsSpeciesNotUnown(gContestResources->moveAnim->targetSpecies))
                gSprites[gBattlerSpriteIds[gBattleAnimAttacker]].affineAnims = gAffineAnims_BattleSpriteContest;
            else
                gSprites[gBattlerSpriteIds[gBattleAnimAttacker]].affineAnims = gAffineAnims_BattleSpriteOpponentSide;

            StartSpriteAffineAnim(&gSprites[gBattlerSpriteIds[gBattleAnimAttacker]], BATTLER_AFFINE_NORMAL);
        }

        gTasks[taskId].tState++;
        break;
    case 3:
        if (gTasks[taskId].tTimer++ > 1)
        {
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tStretch--;
            stretch = gTasks[taskId].tStretch;
            SetGpuReg(REG_OFFSET_MOSAIC, (stretch << 4) | stretch);

            if (stretch == 0)
                gTasks[taskId].tState++;
        }
        break;
    case 4:
        SetGpuReg(REG_OFFSET_MOSAIC, 0);
        if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
            SetAnimBgAttribute(1, BG_ANIM_MOSAIC, 0);
        else
            SetAnimBgAttribute(2, BG_ANIM_MOSAIC, 0);

        if (!IsContest() && GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT && gTasks[taskId].tIsCastform == 0)
            SetBattlerShadowSpriteCallback(gBattleAnimAttacker, gBattleSpritesDataPtr->battlerData[gBattleAnimAttacker].transformSpecies);

        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tStretch
#undef tTimer
#undef tIsCastform

void AnimTask_IsMonInvisible(u8 taskId)
{
    gBattleAnimArgs[ARG_RET_ID] = gSprites[gBattlerSpriteIds[gBattleAnimAttacker]].invisible;
    DestroyAnimVisualTask(taskId);
}

void AnimTask_CastformGfxDataChange(u8 taskId)
{
    HandleSpeciesGfxDataChange(gBattleAnimAttacker, gBattleAnimTarget, TRUE);
    DestroyAnimVisualTask(taskId);
}

#define tState      data[0]
#define tBlend      data[1]
#define tIndex      data[2]
#define tTimer      data[3]
#define tBlendTimer data[4]
#define tBgX        data[10]
#define tBgY        data[11]

void AnimTask_MorningSunLightBeam(u8 taskId)
{
    struct BattleAnimBgData animBg;

    switch (gTasks[taskId].tState)
    {
    case 0:
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG1);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
        SetAnimBgAttribute(1, BG_ANIM_SCREEN_SIZE, 0);
        SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
        if (!IsContest())
            SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 1);

        GetBattleAnimBg1Data(&animBg);
        AnimLoadCompressedBgTilemapHandleContest(&animBg, &gBattleAnimMaskTilemap_LightBeam, FALSE);
        if (IsContest())
        {
            gBattle_BG1_X = -56;
            gBattle_BG1_Y = 0;
        }
        else
        {
            if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
                gBattle_BG1_X = -135;
            else
                gBattle_BG1_X = -10;

            gBattle_BG1_Y = 0;
        }

        AnimLoadCompressedBgGfx(animBg.bgId, gBattleAnimMaskImage_LightBeam, animBg.tilesOffset);
        LoadCompressedPalette(gBattleAnimMaskPalette_LightBeam, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);

        gTasks[taskId].tBgX = gBattle_BG1_X;
        gTasks[taskId].tBgY = gBattle_BG1_Y;

        gTasks[taskId].tState++;
        PlaySE12WithPanning(SE_M_MORNING_SUN, BattleAnimAdjustPanning(SOUND_PAN_ATTACKER));
        break;
    case 1:
        if (gTasks[taskId].tBlendTimer++ > 0)
        {
            gTasks[taskId].tBlendTimer = 0;
            if (++gTasks[taskId].tBlend > 12)
                gTasks[taskId].tBlend = 12;

            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));

            if (gTasks[taskId].tBlend == 12)
                gTasks[taskId].tState++;
        }
        break;
    case 2:
        if (--gTasks[taskId].tBlend < 0)
            gTasks[taskId].tBlend = 0;

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));

        if (!gTasks[taskId].tBlend)
        {
            gBattle_BG1_X = gMorningSunLightBeamCoordsTable[gTasks[taskId].tIndex] + gTasks[taskId].tBgX;
            if (++gTasks[taskId].tIndex == 4)
                gTasks[taskId].tState = 4;
            else
                gTasks[taskId].tState = 3;
        }
        break;
    case 3:
        if (++gTasks[taskId].tTimer == 4)
        {
            gTasks[taskId].tTimer = 0;
            gTasks[taskId].tState = 1;
            PlaySE12WithPanning(SE_M_MORNING_SUN, BattleAnimAdjustPanning(SOUND_PAN_ATTACKER));
        }
        break;
    case 4:
        GetBattleAnimBg1Data(&animBg);
        ClearBattleAnimBg(animBg.bgId);
        if (!IsContest())
            SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 0);

        SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
        gBattle_BG1_X = 0;
        gBattle_BG1_Y = 0;
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tBlend
#undef tIndex
#undef tTimer
#undef tBlendTimer
#undef tBgX
#undef tBgY

#define sDuration      data[1]
#define sRiseSpeed     data[2]
#define sRiseY         data[3] // 8 bits of fraction
#define sStarsShown    data[4]
#define sStarSpriteId1 data[6]
#define sStarSpriteId2 data[7]

static void AnimGreenStar(struct Sprite *sprite)
{
    CMD_ARGS(duration, riseSpeed);

    s16 xOffset;
    u8 spriteId1;
    u8 spriteId2;

    xOffset = Random2();
    xOffset &= 0x3F;
    if (xOffset > 31)
        xOffset = 32 - xOffset;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X) + xOffset;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + 32;
    sprite->sDuration = cmd->duration;
    sprite->sRiseSpeed = cmd->riseSpeed;

    spriteId1 = CreateSprite(&gGreenStarSpriteTemplate, sprite->x, sprite->y, sprite->subpriority + 1);
    spriteId2 = CreateSprite(&gGreenStarSpriteTemplate, sprite->x, sprite->y, sprite->subpriority + 1);
    StartSpriteAnim(&gSprites[spriteId1], 1);
    StartSpriteAnim(&gSprites[spriteId2], 2);

    gSprites[spriteId1].sDuration = cmd->duration;
    gSprites[spriteId1].sRiseSpeed = cmd->riseSpeed;
    gSprites[spriteId2].sDuration = cmd->duration;
    gSprites[spriteId2].sRiseSpeed = cmd->riseSpeed;
    gSprites[spriteId1].data[7] = -1;
    gSprites[spriteId2].data[7] = -1;
    gSprites[spriteId1].invisible = TRUE;
    gSprites[spriteId2].invisible = TRUE;
    gSprites[spriteId1].callback = AnimGreenStar_Callback;
    gSprites[spriteId2].callback = AnimGreenStar_Callback;

    sprite->sStarSpriteId1 = spriteId1;
    sprite->sStarSpriteId2 = spriteId2;
    sprite->callback = AnimGreenStar_Step1;
}

static void AnimGreenStar_Step1(struct Sprite *sprite)
{
    s16 delta = sprite->sRiseY + sprite->sRiseSpeed;
    sprite->y2 -= delta >> 8;
    sprite->sRiseY += sprite->sRiseSpeed;
    sprite->sRiseY &= 0xFF;
    if (sprite->sStarsShown == 0 && sprite->y2 < -8)
    {
        gSprites[sprite->sStarSpriteId1].invisible = FALSE;
        sprite->sStarsShown++;
    }

    if (sprite->sStarsShown == 1 && sprite->y2 < -16)
    {
        gSprites[sprite->sStarSpriteId2].invisible = FALSE;
        sprite->sStarsShown++;
    }

    if (--sprite->sDuration == -1)
    {
        sprite->invisible = TRUE;
        sprite->callback = AnimGreenStar_Step2;
    }
}

static void AnimGreenStar_Step2(struct Sprite *sprite)
{
    if (gSprites[sprite->sStarSpriteId1].callback == SpriteCallbackDummy
     && gSprites[sprite->sStarSpriteId2].callback == SpriteCallbackDummy)
    {
        DestroySprite(&gSprites[sprite->sStarSpriteId1]);
        DestroySprite(&gSprites[sprite->sStarSpriteId2]);
        DestroyAnimSprite(sprite);
    }
}

static void AnimGreenStar_Callback(struct Sprite *sprite)
{
    if (sprite->invisible)
        return;
    sprite->sRiseY += sprite->sRiseSpeed;
    sprite->y2 -= sprite->sRiseY >> 8;
    sprite->sRiseY &= 0xFF;
    if (sprite->sDuration-- == 0)
    {
        sprite->invisible = TRUE;
        sprite->callback = SpriteCallbackDummy;
    }
}

#undef sDuration
#undef sRiseSpeed
#undef sRiseY
#undef sStarsShown
#undef sStarSpriteId1
#undef sStarSpriteId2

#define tState data[0]
#define tBlend data[1]
#define tIndex data[2]
#define tTimer data[3]
#define tBgX   data[10]
#define tBgY   data[11]

void AnimTask_DoomDesireLightBeam(u8 taskId)
{
    struct BattleAnimBgData animBg;

    switch (gTasks[taskId].tState)
    {
    case 0:
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG1);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(3, 13));
        SetAnimBgAttribute(1, BG_ANIM_SCREEN_SIZE, 0);
        SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
        if (!IsContest())
            SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 1);

        GetBattleAnimBg1Data(&animBg);
        AnimLoadCompressedBgTilemapHandleContest(&animBg, &gBattleAnimMaskTilemap_LightBeam, FALSE);
        if (IsContest())
        {
            gBattle_BG1_X = -56;
            gBattle_BG1_Y = 0;
        }
        else
        {
            u8 position = GetBattlerPosition(gBattleAnimTarget);
            if (IsDoubleBattle() == TRUE)
            {
                if (position == B_POSITION_OPPONENT_LEFT)
                    gBattle_BG1_X = -155;
                if (position == B_POSITION_OPPONENT_RIGHT)
                    gBattle_BG1_X = -115;
                if (position == B_POSITION_PLAYER_LEFT)
                    gBattle_BG1_X = 14;
                if (position == B_POSITION_PLAYER_RIGHT)
                    gBattle_BG1_X = -20;
            }
            else
            {
                if (position == B_POSITION_OPPONENT_LEFT)
                    gBattle_BG1_X = -135;
                if (position == B_POSITION_PLAYER_LEFT)
                    gBattle_BG1_X = -10;
            }

            gBattle_BG1_Y = 0;
        }

        AnimLoadCompressedBgGfx(animBg.bgId, gBattleAnimMaskImage_LightBeam, animBg.tilesOffset);
        LoadCompressedPalette(gBattleAnimMaskPalette_LightBeam, BG_PLTT_ID(animBg.paletteId), PLTT_SIZE_4BPP);
        gTasks[taskId].tBgX = gBattle_BG1_X;
        gTasks[taskId].tBgY = gBattle_BG1_Y;
        gTasks[taskId].tState++;
        break;
    case 1:
        gTasks[taskId].tTimer = 0;
        if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_OPPONENT)
            gBattle_BG1_X = gTasks[taskId].tBgX + gDoomDesireLightBeamCoordTable[gTasks[taskId].tIndex];
        else
            gBattle_BG1_X = gTasks[taskId].tBgX - gDoomDesireLightBeamCoordTable[gTasks[taskId].tIndex];

        if (++gTasks[taskId].tIndex == 5)
            gTasks[taskId].tState = 5;
        else
            gTasks[taskId].tState++;
        break;
    case 2:
        if (--gTasks[taskId].tBlend <= 4)
            gTasks[taskId].tBlend = 5;

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(3, gTasks[taskId].tBlend));
        if (gTasks[taskId].tBlend == 5)
            gTasks[taskId].tState++;
        break;
    case 3:
        if (++gTasks[taskId].tTimer > gDoomDesireLightBeamDelayTable[gTasks[taskId].tIndex])
            gTasks[taskId].tState++;
        break;
    case 4:
        if (++gTasks[taskId].tBlend > 13)
            gTasks[taskId].tBlend = 13;

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(3, gTasks[taskId].tBlend));
        if (gTasks[taskId].tBlend == 13)
            gTasks[taskId].tState = 1;
        break;
    case 5:
        GetBattleAnimBg1Data(&animBg);
        ClearBattleAnimBg(animBg.bgId);
        if (!IsContest())
            SetAnimBgAttribute(1, BG_ANIM_CHAR_BASE_BLOCK, 0);

        SetAnimBgAttribute(1, BG_ANIM_PRIORITY, 1);
        gBattle_BG1_X = 0;
        gBattle_BG1_Y = 0;
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tBlend
#undef tIndex
#undef tTimer
#undef tBgX
#undef tBgY

#define tState data[0]

// Briefly vertically grows and shrinks the attacking mon's sprite.
// No args.
void AnimTask_StrongFrustrationGrowAndShrink(u8 taskId)
{
    if (gTasks[taskId].tState == 0)
    {
        PrepareAffineAnimInTaskData(&gTasks[taskId], GetAnimBattlerSpriteId(ANIM_ATTACKER), gStrongFrustrationAffineAnimCmds);
        gTasks[taskId].tState++;
    }
    else
    {
        if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
            DestroyAnimVisualTask(taskId);
    }
}

#undef tState

#define sTimer     data[0]
#define sX         data[1] // 8 bits of fraction
#define sFallSpeed data[2] // 8 bits of fraction

// Animates an anger mark near the mon's head.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
static void AnimWeakFrustrationAngerMark(struct Sprite *sprite)
{
    if (sprite->sTimer == 0)
    {
        InitSpritePosToAnimAttacker(sprite, FALSE);
        sprite->sTimer++;
    }
    else if (sprite->sTimer++ > 20)
    {
        sprite->sX += 160;
        sprite->sFallSpeed += 128;

        if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
            sprite->x2 = -(sprite->sX >> 8);
        else
            sprite->x2 = sprite->sX >> 8;

        sprite->y2 += sprite->sFallSpeed >> 8;
        if (sprite->y2 > 64)
            DestroyAnimSprite(sprite);
    }
}

#undef sTimer
#undef sX
#undef sFallSpeed

#define tState         data[0]
#define tTimer         data[1]
#define tRotation      data[2]
#define tDuration      data[3]
#define tRotationSpeed data[4]
#define tSpeedX        data[5]
#define tNumRocks      data[6]
#define tSpriteId      data[15]

// Rocks the mon back and forth. This is done on a pivot so it is done via rotation.
// arg 0: which battler
// arg 1: number of rocks
// arg 2: rotation speed increase
void AnimTask_RockMonBackAndForth(u8 taskId)
{
    CMD_ARGS(battler, numRocks, rotationSpeed);

    u8 side;
    struct Task *task = &gTasks[taskId];

    if (!cmd->numRocks)
    {
        DestroyAnimVisualTask(taskId);
        return;
    }

    if (cmd->rotationSpeed < 0)
        cmd->rotationSpeed = 0;
    if (cmd->rotationSpeed > 2)
        cmd->rotationSpeed = 2;

    task->tState = 0;
    task->tTimer = 0;
    task->tRotation = 0;
    task->tDuration = 8 - (2 * cmd->rotationSpeed);
    task->tRotationSpeed = 0x100 + (cmd->rotationSpeed * 128);
    task->tSpeedX = cmd->rotationSpeed + 2;
    task->tNumRocks = cmd->numRocks - 1;
    task->tSpriteId = GetAnimBattlerSpriteId(cmd->battler);

    if (cmd->battler == ANIM_ATTACKER)
        side = GetBattlerSide(gBattleAnimAttacker);
    else
        side = GetBattlerSide(gBattleAnimTarget);

    if (side == B_SIDE_OPPONENT)
    {
        task->tRotationSpeed *= -1;
        task->tSpeedX *= -1;
    }

    PrepareBattlerSpriteForRotScale(task->tSpriteId, ST_OAM_OBJ_NORMAL);
    task->func = AnimTask_RockMonBackAndForth_Step;
}

static void AnimTask_RockMonBackAndForth_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        gSprites[task->tSpriteId].x2 += task->tSpeedX;
        task->tRotation -= task->tRotationSpeed;
        SetSpriteRotScale(task->tSpriteId, 0x100, 0x100, task->tRotation);
        SetBattlerSpriteYOffsetFromRotation(task->tSpriteId);
        if (++task->tTimer >= task->tDuration)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 1:
        gSprites[task->tSpriteId].x2 -= task->tSpeedX;
        task->tRotation += task->tRotationSpeed;
        SetSpriteRotScale(task->tSpriteId, 0x100, 0x100, task->tRotation);
        SetBattlerSpriteYOffsetFromRotation(task->tSpriteId);
        if (++task->tTimer >= task->tDuration * 2)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 2:
        gSprites[task->tSpriteId].x2 += task->tSpeedX;
        task->tRotation -= task->tRotationSpeed;
        SetSpriteRotScale(task->tSpriteId, 0x100, 0x100, task->tRotation);
        SetBattlerSpriteYOffsetFromRotation(task->tSpriteId);
        if (++task->tTimer >= task->tDuration)
        {
            if (task->tNumRocks)
            {
                task->tNumRocks--;
                task->tTimer = 0;
                task->tState = 0;
            }
            else
            {
                task->tState++;
            }
        }
        break;
    case 3:
        ResetSpriteRotScale(task->tSpriteId);
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tTimer
#undef tRotation
#undef tDuration
#undef tRotationSpeed
#undef tSpeedX
#undef tNumRocks
#undef tSpriteId

// Floats a petal across the screen towards the target mon's side.
// arg 0: initial y pixel offset
// arg 1: sprite anim num
// arg 2: unused
static void AnimSweetScentPetal(struct Sprite *sprite)
{
    CMD_ARGS(y, animation, unused);

    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        sprite->x = 0;
        sprite->y = cmd->y;
    }
    else
    {
        sprite->x = DISPLAY_WIDTH;
        sprite->y = cmd->y - 30;
    }

    sprite->data[2] = cmd->unused;
    StartSpriteAnim(sprite, cmd->animation);
    sprite->callback = AnimSweetScentPetal_Step;
}

#define sAngle data[0]

static void AnimSweetScentPetal_Step(struct Sprite *sprite)
{
    sprite->sAngle += 3;
    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
    {
        sprite->x += 5;
        sprite->y -= 1;

        if (sprite->x > DISPLAY_WIDTH)
            DestroyAnimSprite(sprite);

        sprite->y2 = Sin(sprite->sAngle & 0xFF, 16);
    }
    else
    {
        sprite->x -= 5;
        sprite->y += 1;

        if (sprite->x < 0)
            DestroyAnimSprite(sprite);

        sprite->y2 = Cos(sprite->sAngle & 0xFF, 16);
    }
}

#undef sAngle

#define tState       data[0]
#define tTimer       data[1]
#define tRotation    data[2]
#define tUnused      data[3]
#define tNumDecays   data[12]
#define tDecayAmount data[13]
#define tMaxRotation data[14]
#define tSpriteId    data[15]

// Moves the mon sprite in a flailing back-and-forth motion.
// arg 0: which battler
void AnimTask_FlailMovement(u8 taskId)
{
    CMD_ARGS(battler);

    struct Task *task = &gTasks[taskId];

    task->tState = 0;
    task->tTimer = 0;
    task->tRotation = 0;
    task->tUnused = 0;
    task->tNumDecays = 0x20;
    task->tDecayAmount = 0x40;
    task->tMaxRotation = 0x800;
    task->tSpriteId = GetAnimBattlerSpriteId(cmd->battler);

    PrepareBattlerSpriteForRotScale(task->tSpriteId, ST_OAM_OBJ_NORMAL);
    task->func = AnimTask_FlailMovement_Step;
}

static void AnimTask_FlailMovement_Step(u8 taskId)
{
    int temp;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tRotation += 0x200;
        if (task->tRotation >= task->tMaxRotation)
        {
            s16 diff = task->tMaxRotation - task->tRotation;
            s16 div = diff / (task->tMaxRotation * 2);
            s16 mod = diff % (task->tMaxRotation * 2);

            if ((div & 1) == 0)
            {
                task->tRotation = task->tMaxRotation - mod;
                task->tState = 1;
            }
            else
            {
                task->tRotation = mod - task->tMaxRotation;
            }
        }
        break;
    case 1:
        task->tRotation -= 0x200;
        if (task->tRotation <= -task->tMaxRotation)
        {
            s16 diff = task->tMaxRotation - task->tRotation;
            s16 div = diff / (task->tMaxRotation * 2);
            s16 mod = diff % (task->tMaxRotation * 2);

            if ((1 & div) == 0)
            {
                task->tRotation = mod - task->tMaxRotation;
                task->tState = 0;
            }
            else
            {
                task->tRotation = task->tMaxRotation - mod;
            }
        }
        break;
    case 2:
        ResetSpriteRotScale(task->tSpriteId);
        DestroyAnimVisualTask(taskId);
        return;
    }

    SetSpriteRotScale(task->tSpriteId, 0x100, 0x100, task->tRotation);
    SetBattlerSpriteYOffsetFromRotation(task->tSpriteId);
    gSprites[task->tSpriteId].x2 = -(((temp = task->tRotation) >= 0 ? task->tRotation : temp + 63) >> 6);

    if (++task->tTimer > 8)
    {
        if (task->tNumDecays)
        {
            task->tNumDecays--;
            task->tMaxRotation -= task->tDecayAmount;
            if (task->tMaxRotation < 16)
                task->tMaxRotation = 16;
        }
        else
        {
            task->tState = 2;
        }
    }
}

#undef tState
#undef tTimer
#undef tRotation
#undef tUnused
#undef tNumDecays
#undef tDecayAmount
#undef tMaxRotation
#undef tSpriteId

#define sInitialized data[0]
#define sX           data[1] // 8 bits of fraction
#define sSpeedY      data[2] // 8 bits of fraction
#define sBounceY     data[3]
#define sBounced     data[4]

// Makes a spark-like projectile fall on top of the mon.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: which battler
static void AnimPainSplitProjectile(struct Sprite *sprite)
{
    CMD_ARGS(x, y, relativeTo);

    if (!sprite->sInitialized)
    {
        if (cmd->relativeTo == ANIM_ATTACKER)
        {
            sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
            sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        }

        sprite->x += cmd->x;
        sprite->y += cmd->y;
        sprite->sX = 0x80;
        sprite->sSpeedY = 0x300;
        sprite->sBounceY = cmd->y;
        sprite->sInitialized++;
    }
    else
    {
        sprite->x2 = sprite->sX >> 8;
        sprite->y2 += sprite->sSpeedY >> 8;
        if (sprite->sBounced == 0 && sprite->y2 > -sprite->sBounceY)
        {
            sprite->sBounced = 1;
            sprite->sSpeedY = (-sprite->sSpeedY / 3) * 2;
        }

        sprite->sX += 192;
        sprite->sSpeedY += 128;
        if (sprite->animEnded)
            DestroyAnimSprite(sprite);
    }
}

#undef sInitialized
#undef sX
#undef sSpeedY
#undef sBounceY
#undef sBounced

#define tState      data[0]
#define tTimer      data[1]
#define tShakeTimer data[2]
#define tSpriteId   data[10]
#define tBattler    data[11]

// Performs one of several affine transformations on the mon sprite.
// arg 0: which battler
// arg 1: which transformation
void AnimTask_PainSplitMovement(u8 taskId)
{
    CMD_ARGS(battler, mode);

    u8 spriteId;

    if (gTasks[taskId].tState == 0)
    {
        if (cmd->battler == ANIM_ATTACKER)
            gTasks[taskId].tBattler = gBattleAnimAttacker;
        else
            gTasks[taskId].tBattler = gBattleAnimTarget;

        spriteId = GetAnimBattlerSpriteId(cmd->battler);
        gTasks[taskId].tSpriteId = spriteId;
        PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_NORMAL);

        switch (cmd->mode)
        {
        case 0:
            SetSpriteRotScale(spriteId, 0xE0, 0x140, 0);
            SetBattlerSpriteYOffsetFromYScale(spriteId);
            break;
        case 1:
            SetSpriteRotScale(spriteId, 0xD0, 0x130, 0xF00);
            SetBattlerSpriteYOffsetFromYScale(spriteId);
            if (IsContest() || GetBattlerSide(gTasks[taskId].tBattler) == B_SIDE_PLAYER)
                gSprites[spriteId].y2 += 16;
            break;
        case 2:
            SetSpriteRotScale(spriteId, 0xD0, 0x130, 0xF100);
            SetBattlerSpriteYOffsetFromYScale(spriteId);
            if (IsContest() || GetBattlerSide(gTasks[taskId].tBattler) == B_SIDE_PLAYER)
                gSprites[spriteId].y2 += 16;
            break;
        }

        gSprites[spriteId].x2 = 2;
        gTasks[taskId].tState++;
    }
    else
    {
        spriteId = gTasks[taskId].tSpriteId;
        if (++gTasks[taskId].tShakeTimer == 3)
        {
            gTasks[taskId].tShakeTimer = 0;
            gSprites[spriteId].x2 = -gSprites[spriteId].x2;
        }

        if (++gTasks[taskId].tTimer == 13)
        {
            ResetSpriteRotScale(spriteId);
            gSprites[spriteId].x2 = 0;
            gSprites[spriteId].y2 = 0;
            DestroyAnimVisualTask(taskId);
        }
    }
}

#undef tState
#undef tTimer
#undef tShakeTimer
#undef tSpriteId
#undef tBattler

#define sSpeedX    data[0] // 8 bits of fraction
#define sSpeedY    data[1] // 8 bits of fraction
#define sStartSide data[2] // ANIM_ATTACKER to start on the left
#define sTimer     data[3]

// Move a piece of confetti in a slightly-random speed across the screen.
// arg 0: which battler the confetti starts from
static void AnimFlatterConfetti(struct Sprite *sprite)
{
    CMD_ARGS(startSide);

    u8 tileOffset;
    int rand1;
    int rand2;

    tileOffset = Random2() % 12;
    sprite->oam.tileNum += tileOffset;
    rand1 = Random2() & 0x1FF;
    rand2 = Random2() & 0xFF;

    if (rand1 & 1)
        sprite->sSpeedX = 0x5E0 + rand1;
    else
        sprite->sSpeedX = 0x5E0 - rand1;

    if (rand2 & 1)
        sprite->sSpeedY = 0x480 + rand2;
    else
        sprite->sSpeedY = 0x480 - rand2;

    sprite->sStartSide = cmd->startSide;
    if (sprite->sStartSide == ANIM_ATTACKER)
        sprite->x = -8;
    else
        sprite->x = DISPLAY_WIDTH + 8;

    sprite->y = 104;
    sprite->callback = AnimFlatterConfetti_Step;
}

static void AnimFlatterConfetti_Step(struct Sprite *sprite)
{
    if (sprite->sStartSide == 0)
    {
        sprite->x2 += sprite->sSpeedX >> 8;
        sprite->y2 -= sprite->sSpeedY >> 8;
    }
    else
    {
        sprite->x2 -= sprite->sSpeedX >> 8;
        sprite->y2 -= sprite->sSpeedY >> 8;
    }

    sprite->sSpeedX -= 22;
    sprite->sSpeedY -= 48;
    if (sprite->sSpeedX < 0)
        sprite->sSpeedX = 0;

    if (++sprite->sTimer == 31)
        DestroyAnimSprite(sprite);
}

#undef sSpeedX
#undef sSpeedY
#undef sStartSide
#undef sTimer

#define sDuration data[0]
#define sState    data[1]

// Uses a spotlight sprite as a light mask to illuminate the target mon. The spotlight grows and shrinks.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: duration of fully-opened spotlight
static void AnimFlatterSpotlight(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration);

    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR | WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ);
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJWIN_ON);
    gBattle_WIN0H = 0;
    gBattle_WIN0V = 0;
    SetGpuReg(REG_OFFSET_WIN0H, gBattle_WIN0H);
    SetGpuReg(REG_OFFSET_WIN0V, gBattle_WIN0V);

    sprite->sDuration = cmd->duration;
    InitSpritePosToAnimTarget(sprite, FALSE);
    sprite->oam.objMode = ST_OAM_OBJ_WINDOW;
    sprite->invisible = TRUE;
    sprite->callback = AnimFlatterSpotlight_Step;
}

static void AnimFlatterSpotlight_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->invisible = FALSE;
        if (sprite->affineAnimEnded)
            sprite->sState++;
        break;
    case 1:
        if (--sprite->sDuration == 0)
        {
            ChangeSpriteAffineAnim(sprite, 1);
            sprite->sState++;
        }
        break;
    case 2:
        if (sprite->affineAnimEnded)
        {
            sprite->invisible = TRUE;
            sprite->sState++;
        }
        break;
    case 3:
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR | WINOUT_WINOBJ_BG_ALL | WINOUT_WINOBJ_OBJ | WINOUT_WINOBJ_CLR);
        SetGpuReg(REG_OFFSET_DISPCNT, GetGpuReg(REG_OFFSET_DISPCNT) ^ DISPCNT_OBJWIN_ON);
        DestroyAnimSprite(sprite);
        break;
    }
}

#undef sDuration
#undef sState

#define sDuration  data[0]
#define sAngle     data[1]
#define sRadiusX   data[2] // 8 bits of fraction
#define sRadiusY   data[3] // 8 bits of fraction
#define sTimer     data[4]
#define sShrinking data[5]

// Spins an orb around the attacking mon, while its path radius grows and shrinks.
// arg 0: duration
// arg 1: initial wave offset
static void AnimReversalOrb(struct Sprite *sprite)
{
    CMD_ARGS(duration, angle);

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sDuration = cmd->duration;
    sprite->sAngle = cmd->angle;
    sprite->callback = AnimReversalOrb_Step;
    sprite->callback(sprite);
}

static void AnimReversalOrb_Step(struct Sprite *sprite)
{
    sprite->x2 = Sin(sprite->sAngle, sprite->sRadiusX >> 8);
    sprite->y2 = Cos(sprite->sAngle, sprite->sRadiusY >> 8);
    sprite->sAngle = (sprite->sAngle + 9) & 0xFF;

    if ((u16)sprite->sAngle < 64 || sprite->sAngle > 195)
        sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker) - 1;
    else
        sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker) + 1;

    if (!sprite->sShrinking)
    {
        sprite->sRadiusX += 0x400;
        sprite->sRadiusY += 0x100;
        sprite->sTimer++;
        if (sprite->sTimer == sprite->sDuration)
        {
            sprite->sTimer = 0;
            sprite->sShrinking = 1;
        }
    }
    else if (sprite->sShrinking == 1)
    {
        sprite->sRadiusX -= 0x400;
        sprite->sRadiusY -= 0x100;
        sprite->sTimer++;
        if (sprite->sTimer == sprite->sDuration)
            DestroyAnimSprite(sprite);
    }
}

#undef sDuration
#undef sAngle
#undef sRadiusX
#undef sRadiusY
#undef sTimer
#undef sShrinking

#define tSpriteId   data[0]
#define tBlend      data[1]
#define tTimer      data[10]
#define tScaleX     data[10]
#define tScaleY     data[11]
#define tScaleTimer data[12]

// Copies the target mon's sprite, and makes a white silhouette that shrinks away.
void AnimTask_RolePlaySilhouette(u8 taskId)
{
    bool8 isBackPic;
    u32 personality;
    u32 otId;
    u16 species;
    s16 xOffset;
    u32 priority;
    u8 spriteId;
    s16 coord1, coord2;

    GetAnimBattlerSpriteId(ANIM_ATTACKER);
    if (IsContest())
    {
        isBackPic = TRUE;
        personality = gContestResources->moveAnim->targetPersonality;
        otId = gContestResources->moveAnim->otId;
        species = gContestResources->moveAnim->targetSpecies;
        xOffset = 20;
        priority = GetBattlerSpriteBGPriority(gBattleAnimAttacker);
    }
    else
    {
        if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        {
            isBackPic = FALSE;
            personality = GetMonData(&gPlayerParty[gBattlerPartyIndexes[gBattleAnimTarget]], MON_DATA_PERSONALITY);
            otId = GetMonData(&gPlayerParty[gBattlerPartyIndexes[gBattleAnimTarget]], MON_DATA_OT_ID);
            if (gBattleSpritesDataPtr->battlerData[gBattleAnimTarget].transformSpecies == SPECIES_NONE)
            {
                if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
                    species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[gBattleAnimTarget]], MON_DATA_SPECIES);
                else
                    species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[gBattleAnimTarget]], MON_DATA_SPECIES);
            }
            else
            {
                species = gBattleSpritesDataPtr->battlerData[gBattleAnimTarget].transformSpecies;
            }

            xOffset = 20;
            priority = GetBattlerSpriteBGPriority(gBattleAnimAttacker);
        }
        else
        {
            isBackPic = TRUE;
            personality = GetMonData(&gEnemyParty[gBattlerPartyIndexes[gBattleAnimTarget]], MON_DATA_PERSONALITY);
            otId = GetMonData(&gEnemyParty[gBattlerPartyIndexes[gBattleAnimTarget]], MON_DATA_OT_ID);
            if (gBattleSpritesDataPtr->battlerData[gBattleAnimTarget].transformSpecies == SPECIES_NONE)
            {
                if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
                    species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[gBattleAnimTarget]], MON_DATA_SPECIES);
                else
                    species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[gBattleAnimTarget]], MON_DATA_SPECIES);
            }
            else
            {
                species = gBattleSpritesDataPtr->battlerData[gBattleAnimTarget].transformSpecies;
            }

            xOffset = -20;
            priority = GetBattlerSpriteBGPriority(gBattleAnimAttacker);
        }
    }

    coord1 = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
    coord2 = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y);
    spriteId = CreateAdditionalMonSpriteForMoveAnim(species, isBackPic, 0, coord1 + xOffset, coord2, 5, personality, otId, gBattleAnimTarget, TRUE);

    gSprites[spriteId].oam.priority = priority;
    gSprites[spriteId].oam.objMode = ST_OAM_OBJ_BLEND;
    FillPalette(RGB_WHITE, OBJ_PLTT_ID(gSprites[spriteId].oam.paletteNum), PLTT_SIZE_4BPP);
    gSprites[spriteId].oam.priority = priority;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_ALL);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));

    gTasks[taskId].tSpriteId = spriteId;
    gTasks[taskId].func = AnimTask_RolePlaySilhouette_Step1;
}

static void AnimTask_RolePlaySilhouette_Step1(u8 taskId)
{
    if (gTasks[taskId].tTimer++ > 1)
    {
        gTasks[taskId].tTimer = 0;
        gTasks[taskId].tBlend++;
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].tBlend, 16 - gTasks[taskId].tBlend));
        if (gTasks[taskId].tBlend == 10)
        {
            gTasks[taskId].tScaleX = 256;
            gTasks[taskId].tScaleY = 256;
            gTasks[taskId].func = AnimTask_RolePlaySilhouette_Step2;
        }
    }
}

static void AnimTask_RolePlaySilhouette_Step2(u8 taskId)
{
    u8 spriteId = gTasks[taskId].tSpriteId;
    gTasks[taskId].tScaleX -= 16;
    gTasks[taskId].tScaleY += 128;
    gSprites[spriteId].oam.affineMode |= ST_OAM_AFFINE_DOUBLE_MASK;
    TrySetSpriteRotScale(&gSprites[spriteId], TRUE, gTasks[taskId].tScaleX, gTasks[taskId].tScaleY, 0);
    if (++gTasks[taskId].tScaleTimer == 9)
    {
        ResetSpriteRotScale_PreserveAffine(&gSprites[spriteId]);
        DestroySpriteAndFreeResources_(&gSprites[spriteId]);
        gTasks[taskId].func = DestroyAnimVisualTaskAndDisableBlend;
    }
}

#undef tSpriteId
#undef tBlend
#undef tTimer
#undef tScaleX
#undef tScaleY
#undef tScaleTimer

#define tState          data[0]
#define tSinIndex       data[1]
#define tTimer          data[2]
#define tBlendA         data[3]
#define tBlendB         data[4]
#define tBattler        data[5]
#define tYScale         data[6]
#define tSkew           data[7]
#define tSkewSpeed      data[8]
#define tSkewDivisor    data[9]
#define tSkewStep       data[10]
#define tSkewAccum      data[11]
#define tHorizontalSkew data[12]
#define tTop            data[13]
#define tBottom         data[14]
#define tSpriteId       data[15]

// Performs a wavy transformation on the mon's sprite, and fades out.
// arg 0: which battler
void AnimTask_AcidArmor(u8 taskId)
{
    CMD_ARGS(battler);

    u8 battler;
    u16 bgX, bgY;
    s16 y, i;
    struct ScanlineEffectParams scanlineParams;
    struct Task *task = &gTasks[taskId];

    if (cmd->battler == ANIM_ATTACKER)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    task->tState = 0;
    task->tSinIndex = 0;
    task->tTimer = 0;
    task->tBlendA = 16;
    task->tBlendB = 0;
    task->tBattler = battler;
    task->tYScale = 32;
    task->tSkew = 0;
    task->tSkewSpeed = 24;

    if (GetBattlerSide(battler) == B_SIDE_OPPONENT)
        task->tSkewSpeed *= -1;

    task->tTop = GetBattlerYCoordWithElevation(battler) - 34;
    if (task->tTop < 0)
        task->tTop = 0;

    task->tBottom = task->tTop + 66;
    task->tSpriteId = GetAnimBattlerSpriteId(cmd->battler);
    if (GetBattlerSpriteBGPriorityRank(battler) == 1)
    {
        scanlineParams.dmaDest = &REG_BG1HOFS;
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG1);
        bgX = gBattle_BG1_X;
        bgY = gBattle_BG1_Y;
    }
    else
    {
        scanlineParams.dmaDest = &REG_BG2HOFS;
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_BG2);
        bgX = gBattle_BG2_X;
        bgY = gBattle_BG2_Y;
    }

    for (y = 0, i = 0; y < 160; y++, i += 2)
    {
        gScanlineEffectRegBuffers[0][i] = bgX;
        gScanlineEffectRegBuffers[1][i] = bgX;
        gScanlineEffectRegBuffers[0][i + 1] = bgY;
        gScanlineEffectRegBuffers[1][i + 1] = bgY;
    }

    scanlineParams.dmaControl = SCANLINE_EFFECT_DMACNT_32BIT;
    scanlineParams.initState = 1;
    scanlineParams.unused9 = 0;
    ScanlineEffect_SetParams(scanlineParams);
    task->func = AnimTask_AcidArmor_Step;
}

static void AnimTask_AcidArmor_Step(u8 taskId)
{
    struct Task *task;
    s16 sourceYFixed;
    s16 sourceY;
    s16 bgX, bgY;
    s16 offset;
    s16 scanline;
    s16 i;
    s16 sineIndex;
    s16 horizontalSkew;

    task = &gTasks[taskId];
    if (GetBattlerSpriteBGPriorityRank(task->tBattler) == 1)
    {
        bgX = gBattle_BG1_X;
        bgY = gBattle_BG1_Y;
    }
    else
    {
        bgX = gBattle_BG2_X;
        bgY = gBattle_BG2_Y;
    }

    switch (task->tState)
    {
    case 0:
        offset = task->tBottom * 2;
        sourceYFixed = 0;
        sourceY = 0;
        i = 0;
        task->tSinIndex = (task->tSinIndex + 2) & 0xFF;
        sineIndex = task->tSinIndex;
        task->tSkewDivisor = 0x7E0 / task->tYScale;
        task->tSkewStep = -((task->tSkew * 2) / task->tSkewDivisor);
        task->tSkewAccum = task->tSkew;
        horizontalSkew = task->tSkewAccum >> 5;
        task->tHorizontalSkew = horizontalSkew;
        for (scanline = task->tBottom; scanline > task->tTop; scanline--)
        {
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][offset + 1] = (i - sourceY) + bgY;
            gScanlineEffectRegBuffers[gScanlineEffect.srcBuffer][offset] = bgX + horizontalSkew + (gSineTable[sineIndex] >> 5);
            sineIndex = (sineIndex + 10) & 0xFF;
            task->tSkewAccum += task->tSkewStep;
            horizontalSkew = task->tSkewAccum >> 5;
            task->tHorizontalSkew = horizontalSkew;

            i++;
            offset -= 2;
            sourceYFixed += task->tYScale;
            sourceY = sourceYFixed >> 5;
        }

        // The 32-bit DMA uses two halfwords per scanline.
        for (scanline *= 2; scanline >= 0; scanline -= 2)
        {
            gScanlineEffectRegBuffers[0][scanline] = bgX + DISPLAY_WIDTH;
            gScanlineEffectRegBuffers[1][scanline] = bgX + DISPLAY_WIDTH;
        }

        if (++task->tYScale > 63)
        {
            task->tYScale = 64;
            task->tTimer++;
            if (task->tTimer & 1)
                task->tBlendA--;
            else
                task->tBlendB++;

            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
            if (task->tBlendA == 0 && task->tBlendB == 16)
            {
                task->tTimer = 0;
                task->tBlendA = 0;
                task->tState++;
            }
        }
        else
        {
            task->tSkew += task->tSkewSpeed;
        }
        break;
    case 1:
        if (++task->tTimer > 12)
        {
            gScanlineEffect.state = 3;
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 2:
        task->tTimer++;
        if (task->tTimer & 1)
            task->tBlendA++;
        else
            task->tBlendB--;

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
        if (task->tBlendA == 16 && task->tBlendB == 0)
        {
            task->tTimer = 0;
            task->tBlendA = 0;
            task->tState++;
        }
        break;
    case 3:
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tSinIndex
#undef tTimer
#undef tBlendA
#undef tBlendB
#undef tBattler
#undef tYScale
#undef tSkew
#undef tSkewSpeed
#undef tSkewDivisor
#undef tSkewStep
#undef tSkewAccum
#undef tHorizontalSkew
#undef tTop
#undef tBottom
#undef tSpriteId

#define tTimer      data[0]
#define tShakeTimer data[1]
#define tShakeCount data[2]
#define tSpriteId   data[15]

// Runs an affine animation that makes it look like the mon is inhaling deeply.
// arg 0: which battler
void AnimTask_DeepInhale(u8 taskId)
{
    CMD_ARGS(battler);

    struct Task *task = &gTasks[taskId];
    task->tTimer = 0;
    task->tSpriteId = GetAnimBattlerSpriteId(cmd->battler);
    PrepareAffineAnimInTaskData(&gTasks[taskId], task->tSpriteId, gDeepInhaleAffineAnimCmds);
    task->func = AnimTask_DeepInhale_Step;
}

static void AnimTask_DeepInhale_Step(u8 taskId)
{
    u16 framesSinceShakeStart;

    struct Task *task = &gTasks[taskId];
    framesSinceShakeStart = task->tTimer;
    task->tTimer++;
    framesSinceShakeStart -= 20;
    if (framesSinceShakeStart < 23)
    {
        if (++task->tShakeTimer > 1)
        {
            task->tShakeTimer = 0;
            task->tShakeCount++;
            if (task->tShakeCount & 1)
                gSprites[task->tSpriteId].x2 = 1;
            else
                gSprites[task->tSpriteId].x2 = -1;
        }
    }
    else
    {
        gSprites[task->tSpriteId].x2 = 0;
    }

    if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
        DestroyAnimVisualTask(taskId);
}

#undef tTimer
#undef tShakeTimer
#undef tShakeCount
#undef tSpriteId

#define sTimer        data[0]
#define sFlickerTimer data[1]
#define sFlickerCount data[2]
#define sX            data[4] // 4 bits of fraction
#define sY            data[5] // 4 bits of fraction
#define sSpeedX       data[6]
#define sSpeedY       data[7]

static void InitYawnCloudPosition(struct Sprite *sprite, s16 startX, s16 startY, s16 destX, s16 destY, u16 duration)
{
    sprite->x = startX;
    sprite->y = startY;
    sprite->sX = startX << 4;
    sprite->sY = startY << 4;
    sprite->sSpeedX = ((destX - startX) << 4) / duration;
    sprite->sSpeedY = ((destY - startY) << 4) / duration;
}

static void UpdateYawnCloudPosition(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x = sprite->sX >> 4;
    sprite->y = sprite->sY >> 4;
}

// Drifts a cloud in a wavy path towards the target mon.
// arg 0: which affine anim
static void AnimYawnCloud(struct Sprite *sprite)
{
    CMD_ARGS(affineAnimation);

    s16 destX = sprite->x;
    s16 destY = sprite->y;

    SetSpriteCoordsToAnimAttackerCoords(sprite);
    StartSpriteAffineAnim(sprite, cmd->affineAnimation);
    InitYawnCloudPosition(sprite, sprite->x, sprite->y, destX, destY, 64);
    sprite->sTimer = 0;
    sprite->callback = AnimYawnCloud_Step;
}

static void AnimYawnCloud_Step(struct Sprite *sprite)
{
    int index;

    sprite->sTimer++;
    index = (sprite->sTimer * 8) & 0xFF;
    UpdateYawnCloudPosition(sprite);
    sprite->y2 = Sin(index, 8);
    if (sprite->sTimer > 58)
    {
        if (++sprite->sFlickerTimer > 1)
        {
            sprite->sFlickerTimer = 0;
            sprite->sFlickerCount++;
            sprite->invisible = sprite->sFlickerCount & 1;
            if (sprite->sFlickerCount > 3)
                DestroySpriteAndMatrix(sprite);
        }
    }
}

#undef sTimer
#undef sFlickerTimer
#undef sFlickerCount
#undef sX
#undef sY
#undef sSpeedX
#undef sSpeedY

// Animates a cloud coming from the smoke ball.
// arg 0: ?
// arg 1: initial x pixel offset
// arg 2: initial y pixel offset
// arg 3: time until destroyed
static void AnimSmokeBallEscapeCloud(struct Sprite *sprite)
{
    CMD_ARGS(affineAnimation, x, y, duration);

    sprite->sWait_Duration = cmd->duration;
    StartSpriteAffineAnim(sprite, cmd->affineAnimation);
    if (GetBattlerSide(gBattleAnimTarget) != B_SIDE_PLAYER)
        cmd->x = -cmd->x;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + cmd->x;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) + cmd->y;
    sprite->callback = DestroyAnimSpriteAfterTimer;
}

#define tTimer        data[0]
#define tShakeTimer   data[1]
#define tSpeedX       data[2]
#define tSpeedY       data[3]
#define tShakeX       data[4]
#define tShakeY       data[5]
#define tShakeFlags   data[6]
#define tX            data[7]
#define tY            data[8]
#define tShakeOffsetX data[9]
#define tShakeOffsetY data[10]
#define tShakeDelay   data[13]
#define tDuration     data[14]
#define tSpriteId     data[15]

static void AnimTask_SlideMonForFocusBand_Step2(u8 taskId)
{
    u16 xDistance = 0;
    u16 yDistance = 0;

    gTasks[taskId].tTimer--;
    if ((gTasks[taskId].tShakeFlags & 0x8000) && (--gTasks[taskId].tShakeTimer == -1))
    {
        if (gTasks[taskId].tShakeOffsetX == 0)
        {
            gTasks[taskId].tShakeOffsetX = gTasks[taskId].tShakeX;
            gTasks[taskId].tShakeX = -gTasks[taskId].tShakeX;
        }
        else
        {
            gTasks[taskId].tShakeOffsetX = 0;
        }

        if (gTasks[taskId].tShakeOffsetY == 0)
        {
            gTasks[taskId].tShakeOffsetY = gTasks[taskId].tShakeY;
            gTasks[taskId].tShakeY = -gTasks[taskId].tShakeY;
        }
        else
        {
            gTasks[taskId].tShakeOffsetY = 0;
        }

        gTasks[taskId].tShakeTimer = gTasks[taskId].tShakeDelay;
    }

    xDistance = gTasks[taskId].tX;
    yDistance = gTasks[taskId].tY;
    if (gTasks[taskId].tSpeedX & 0x8000)
        gSprites[gTasks[taskId].tSpriteId].x2 = gTasks[taskId].tShakeOffsetX - (xDistance >> 8);
    else
        gSprites[gTasks[taskId].tSpriteId].x2 = gTasks[taskId].tShakeOffsetX + (xDistance >> 8);

    if (gTasks[taskId].tSpeedY & 0x8000)
        gSprites[gTasks[taskId].tSpriteId].y2 = gTasks[taskId].tShakeOffsetY - (yDistance >> 8);
    else
        gSprites[gTasks[taskId].tSpriteId].y2 = gTasks[taskId].tShakeOffsetY + (yDistance >> 8);

    if (gTasks[taskId].tTimer < 1)
    {
        DestroyTask(taskId);
        gAnimVisualTaskCount--;
    }
}

static void AnimTask_SlideMonForFocusBand_Step1(u8 taskId)
{
    u16 xDistance = 0;
    u16 yDistance = 0;

    gTasks[taskId].tTimer--;
    if ((gTasks[taskId].tShakeFlags & 0x8000) && (--gTasks[taskId].tShakeTimer == -1))
    {
        if (gTasks[taskId].tShakeOffsetX == 0)
        {
            gTasks[taskId].tShakeOffsetX = gTasks[taskId].tShakeX;
            gTasks[taskId].tShakeX = -gTasks[taskId].tShakeX;
        }
        else
        {
            gTasks[taskId].tShakeOffsetX = xDistance;
        }

        if (gTasks[taskId].tShakeOffsetY == 0)
        {
            gTasks[taskId].tShakeOffsetY = gTasks[taskId].tShakeY;
            gTasks[taskId].tShakeY = -gTasks[taskId].tShakeY;
        }
        else
        {
            gTasks[taskId].tShakeOffsetY = 0;
        }

        gTasks[taskId].tShakeTimer = gTasks[taskId].tShakeDelay;
    }

    xDistance = (gTasks[taskId].tSpeedX & 0x7FFF) + gTasks[taskId].tX;
    yDistance = (gTasks[taskId].tSpeedY & 0x7FFF) + gTasks[taskId].tY;
    if (gTasks[taskId].tSpeedX & 0x8000)
        gSprites[gTasks[taskId].tSpriteId].x2 = gTasks[taskId].tShakeOffsetX - (xDistance >> 8);
    else
        gSprites[gTasks[taskId].tSpriteId].x2 = gTasks[taskId].tShakeOffsetX + (xDistance >> 8);

    if (gTasks[taskId].tSpeedY & 0x8000)
        gSprites[gTasks[taskId].tSpriteId].y2 = gTasks[taskId].tShakeOffsetY - (yDistance >> 8);
    else
        gSprites[gTasks[taskId].tSpriteId].y2 = gTasks[taskId].tShakeOffsetY + (yDistance >> 8);

    gTasks[taskId].tX = xDistance;
    gTasks[taskId].tY = yDistance;
    if (gTasks[taskId].tTimer < 1)
    {
        gTasks[taskId].tTimer = 30;
        gTasks[taskId].tShakeDelay = 0;
        gTasks[taskId].func = AnimTask_SlideMonForFocusBand_Step2;
    }
}

void AnimTask_SlideMonForFocusBand(u8 taskId)
{
    CMD_ARGS(duration, speedX, speedY, shake, shakeX, shakeY, shakeDelay);

    gTasks[taskId].tSpriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    gTasks[taskId].tDuration = cmd->duration;
    gTasks[taskId].tTimer = cmd->duration;
    gTasks[taskId].tShakeDelay = cmd->shakeDelay;
    if (cmd->shake)
        gTasks[taskId].tShakeFlags = gTasks[taskId].tShakeFlags | -0x8000;

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        gTasks[taskId].tSpeedX = cmd->speedX;
        gTasks[taskId].tSpeedY = cmd->speedY;
    }
    else
    {
        if (cmd->speedX & 0x8000)
            gTasks[taskId].tSpeedX = cmd->speedX & 0x7FFF;
        else
            gTasks[taskId].tSpeedX = cmd->speedX | -0x8000;

        if (cmd->speedY & 0x8000)
            gTasks[taskId].tSpeedY = cmd->speedY & 0x7FFF;
        else
            gTasks[taskId].tSpeedY = cmd->speedY | -0x8000;
    }

    gTasks[taskId].tY = 0;
    gTasks[taskId].tX = 0;
    gTasks[taskId].tShakeX = cmd->shakeX;
    gTasks[taskId].tShakeY = cmd->shakeY;
    gTasks[taskId].func = AnimTask_SlideMonForFocusBand_Step1;
}

#undef tTimer
#undef tShakeTimer
#undef tSpeedX
#undef tSpeedY
#undef tShakeX
#undef tShakeY
#undef tShakeFlags
#undef tX
#undef tY
#undef tShakeOffsetX
#undef tShakeOffsetY
#undef tShakeDelay
#undef tDuration
#undef tSpriteId

#define IDX_ACTIVE_SPRITES 2  // Used by the sprite callback to modify the number of active sprites

// Task data for AnimTask_SquishAndSweatDroplets
#define tState           data[0]
#define tTimer           data[1]
#define tActiveSprites   data[IDX_ACTIVE_SPRITES]
#define tNumSquishes     data[3]
#define tBaseX           data[4]
#define tBaseY           data[5]
#define tSubpriority     data[6]
// data[7]-data[15] used by PrepareAffineAnimInTaskData
#define tBattlerSpriteId data[15]

// Sprite data for AnimFacadeSweatDrop
#define sTimer            data[0]
#define sVelocX           data[1]
#define sVelocY           data[2]
#define sTaskId           data[3]
#define sActiveSpritesIdx data[4]

// Squishes the mon vertically and emits sweat droplets a few times.
// arg 0: battler
// arg 1: num squishes
void AnimTask_SquishAndSweatDroplets(u8 taskId)
{
    CMD_ARGS(battler, numSquishes);

    u8 battler;
    struct Task *task = &gTasks[taskId];

    if (!cmd->numSquishes)
        DestroyAnimVisualTask(taskId);

    task->tState = 0;
    task->tTimer = 0;
    task->tActiveSprites = 0;
    task->tNumSquishes = cmd->numSquishes;
    if (cmd->battler == ANIM_ATTACKER)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    task->tBaseX = GetBattlerSpriteCoord(battler, BATTLER_COORD_X);
    task->tBaseY = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y);
    task->tSubpriority = GetBattlerSpriteSubpriority(battler);
    task->tBattlerSpriteId = GetAnimBattlerSpriteId(cmd->battler);
    PrepareAffineAnimInTaskData(task, task->tBattlerSpriteId, gFacadeSquishAffineAnimCmds);
    task->func = AnimTask_SquishAndSweatDroplets_Step;
}

static void AnimTask_SquishAndSweatDroplets_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tTimer++;
        if (task->tTimer == 6)
            CreateSweatDroplets(taskId, TRUE);

        if (task->tTimer == 18)
            CreateSweatDroplets(taskId, FALSE);

        if (!RunAffineAnimFromTaskData(task))
        {
            if (--task->tNumSquishes == 0)
            {
                // Animation is finished
                task->tState++;
            }
            else
            {
                // Animation continues, more droplet sprites to create
                task->tTimer = 0;
                PrepareAffineAnimInTaskData(task, task->tBattlerSpriteId, gFacadeSquishAffineAnimCmds);
            }
        }
        break;
    case 1:
        // Wait for sprites to be destroyed before ending task
        if (task->tActiveSprites == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

static void CreateSweatDroplets(u8 taskId, bool8 lowerDroplets)
{
    u8 i;
    s8 xOffset, yOffset;
    struct Task *task;
    s16 xCoords[4];
    s16 yCoords[2];

    task = &gTasks[taskId];
    if (!lowerDroplets)
    {
        xOffset = 18;
        yOffset = -20;
    }
    else
    {
        xOffset = 30;
        yOffset = 20;
    }

    xCoords[0] = task->tBaseX - xOffset;
    xCoords[1] = task->tBaseX - xOffset - 4;
    xCoords[2] = task->tBaseX + xOffset;
    xCoords[3] = task->tBaseX + xOffset + 4;
    yCoords[0] = task->tBaseY + yOffset;
    yCoords[1] = task->tBaseY + yOffset + 6;

    for (i = 0; i < 4; i++)
    {
        u8 spriteId = CreateSprite(&gFacadeSweatDropSpriteTemplate, xCoords[i], yCoords[i & 1], task->tSubpriority - 5);
        if (spriteId != MAX_SPRITES)
        {
            gSprites[spriteId].sTimer = 0;
            gSprites[spriteId].sVelocX = i < 2 ? -2 : 2; // First two travel left, remaining travel right
            gSprites[spriteId].sVelocY = -1;
            gSprites[spriteId].sTaskId = taskId;
            gSprites[spriteId].sActiveSpritesIdx = IDX_ACTIVE_SPRITES;
            task->tActiveSprites++;
        }
    }
}

static void AnimFacadeSweatDrop(struct Sprite *sprite)
{
    sprite->x += sprite->sVelocX;
    sprite->y += sprite->sVelocY;
    if (++sprite->sTimer > 6)
    {
        gTasks[sprite->sTaskId].data[sprite->sActiveSpritesIdx]--;
        DestroySprite(sprite);
    }
}

#undef IDX_ACTIVE_SPRITES
#undef tState
#undef tTimer
#undef tActiveSprites
#undef tNumSquishes
#undef tBaseX
#undef tBaseY
#undef tSubpriority
#undef tBattlerSpriteId
#undef sTimer
#undef sVelocX
#undef sVelocY
#undef sTaskId
#undef sActiveSpritesIdx

#define tColorIdx  data[0]
#define tDuration  data[1]
#define tPalOffset data[2]

// Blends the mon sprite's color with a rotating set of colors.
// arg 0: battler
// arg 1: duration
void AnimTask_FacadeColorBlend(u8 taskId)
{
    CMD_ARGS(battler, duration);

    u8 spriteId;

    gTasks[taskId].tColorIdx = 0;
    gTasks[taskId].tDuration = cmd->duration;
    spriteId = GetAnimBattlerSpriteId(cmd->battler);
    gTasks[taskId].tPalOffset = OBJ_PLTT_ID(gSprites[spriteId].oam.paletteNum);
    gTasks[taskId].func = AnimTask_FacadeColorBlend_Step;
}

static void AnimTask_FacadeColorBlend_Step(u8 taskId)
{
    if (gTasks[taskId].tDuration)
    {
        BlendPalette(gTasks[taskId].tPalOffset, 16, 8, gFacadeBlendColors[gTasks[taskId].tColorIdx]);
        if (++gTasks[taskId].tColorIdx > 23)
            gTasks[taskId].tColorIdx = 0;

        gTasks[taskId].tDuration--;
    }
    else
    {
        BlendPalette(gTasks[taskId].tPalOffset, 16, 0, RGB_BLACK);
        DestroyAnimVisualTask(taskId);
    }
}

#undef tColorIdx
#undef tDuration
#undef tPalOffset

// The sliding circle effect used by Refresh and Aromatherapy
void AnimTask_StatusClearedEffect(u8 taskId)
{
    CMD_ARGS(includePartner);

    StartMonScrollingBgMask(
        taskId,
        0,
        0x1A0,
        gBattleAnimAttacker,
        cmd->includePartner,
        10,
        2,
        30,
        gCureBubblesGfx,
        gCureBubblesTilemap,
        gCureBubblesPal);
}

#define sSpeedX data[0]
#define sSpeedY data[1]
#define sTimer  data[5]
#define sX      data[6] // 8 bits of fraction
#define sY      data[7] // 8 bits of fraction

// Moves a noise line from the mon.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: which direction (0 = upward, 1 = downward, 2 = horizontal)
static void AnimRoarNoiseLine(struct Sprite *sprite)
{
    CMD_ARGS(x, y, direction);

    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT)
        cmd->x = -cmd->x;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X) + cmd->x;
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + cmd->y;
    if (cmd->direction == 0)
    {
        sprite->sSpeedX = 0x280;
        sprite->sSpeedY = -0x280;
    }
    else if (cmd->direction == 1)
    {
        sprite->vFlip = 1;
        sprite->sSpeedX = 0x280;
        sprite->sSpeedY = 0x280;
    }
    else
    {
        StartSpriteAnim(sprite, 1);
        sprite->sSpeedX = 0x280;
    }

    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        sprite->sSpeedX = -sprite->sSpeedX;
        sprite->hFlip = 1;
    }

    sprite->callback = AnimRoarNoiseLine_Step;
}

static void AnimRoarNoiseLine_Step(struct Sprite *sprite)
{
    sprite->sX += sprite->sSpeedX;
    sprite->sY += sprite->sSpeedY;
    sprite->x2 = sprite->sX >> 8;
    sprite->y2 = sprite->sY >> 8;
    if (++sprite->sTimer == 14)
        DestroyAnimSprite(sprite);
}

#undef sSpeedX
#undef sSpeedY
#undef sTimer
#undef sX
#undef sY

#define IDX_ACTIVE_SPRITES 10  // Used by the sprite callback to modify the number of active sprites

// Task data for AnimTask_GlareEyeDots
#define tState         data[0]
#define tTimer         data[1]
#define tPairNum       data[2]
#define tPairMax       data[5]
#define tDotOffset     data[6]
#define tIsContest     data[7]
#define tActiveSprites data[IDX_ACTIVE_SPRITES]
#define tStartX        data[11]
#define tStartY        data[12]
#define tEndX          data[13]
#define tEndY          data[14]

// Sprite data for AnimGlareEyeDot
#define sTimer            data[0]
#define sTaskId           data[1]
#define sActiveSpritesIdx data[2]

// Makes a series of dots in a trail from the attacker to the target.
// arg 0: unused
void AnimTask_GlareEyeDots(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (IsContest())
    {
        task->tPairMax = 8;
        task->tDotOffset = 3;
        task->tIsContest = TRUE;
    }
    else
    {
        task->tPairMax = 12;
        task->tDotOffset = 3;
        task->tIsContest = FALSE;
    }

    if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        task->tStartX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) + GetBattlerSpriteCoordAttr(gBattleAnimAttacker, BATTLER_COORD_ATTR_HEIGHT) / 4;
    else
        task->tStartX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2) - GetBattlerSpriteCoordAttr(gBattleAnimAttacker, BATTLER_COORD_ATTR_HEIGHT) / 4;

    task->tStartY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET) - GetBattlerSpriteCoordAttr(gBattleAnimAttacker, BATTLER_COORD_ATTR_HEIGHT) / 4;
    task->tEndX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    task->tEndY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    task->func = AnimTask_GlareEyeDots_Step;
}

static void AnimTask_GlareEyeDots_Step(u8 taskId)
{
    u8 i;
    s16 x, y;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        // Wait to create next pair of dots
        if (++task->tTimer > 3)
        {
            task->tTimer = 0;
            GetGlareEyeDotCoords(
                task->tStartX,
                task->tStartY,
                task->tEndX,
                task->tEndY,
                task->tPairMax,
                task->tPairNum,
                &x,
                &y);

            // Create dot pair
            for (i = 0; i < 2; i++)
            {
                u8 spriteId = CreateSprite(&gGlareEyeDotSpriteTemplate, x, y, 35);
                if (spriteId != MAX_SPRITES)
                {
                    if (!task->tIsContest)
                    {
                        if (i == 0)
                            gSprites[spriteId].x2 = gSprites[spriteId].y2 = -task->tDotOffset;
                        else
                            gSprites[spriteId].x2 = gSprites[spriteId].y2 = task->tDotOffset;
                    }
                    else
                    {
                        if (i == 0)
                        {
                            gSprites[spriteId].x2 = -task->tDotOffset;
                            gSprites[spriteId].y2 = task->tDotOffset;
                        }
                        else
                        {
                            gSprites[spriteId].x2 = task->tDotOffset;
                            gSprites[spriteId].y2 = -task->tDotOffset;
                        }
                    }

                    gSprites[spriteId].sTimer = 0;
                    gSprites[spriteId].sTaskId = taskId;
                    gSprites[spriteId].sActiveSpritesIdx = IDX_ACTIVE_SPRITES;
                    task->tActiveSprites++;
                }
            }

            if (task->tPairNum == task->tPairMax)
                task->tState++;

            task->tPairNum++;
        }
        break;
    case 1:
        // Wait for sprites to be destroyed before ending task
        if (task->tActiveSprites == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

static void GetGlareEyeDotCoords(s16 startX, s16 startY, s16 endX, s16 endY, u8 pairMax, u8 pairNum, s16 *x, s16 *y)
{
    if (pairNum == 0)
    {
        *x = startX;
        *y = startY;
    }
    else if (pairNum >= pairMax)
    {
        *x = endX;
        *y = endY;
    }
    else
    {
        s32 x2, y2;

        pairMax--;
        x2 = (startX << 8) + pairNum * (((endX - startX) << 8) / pairMax);
        y2 = (startY << 8) + pairNum * (((endY - startY) << 8) / pairMax);
        *x = x2 >> 8;
        *y = y2 >> 8;
    }
}

static void AnimGlareEyeDot(struct Sprite *sprite)
{
    if (++sprite->sTimer > 36)
    {
        gTasks[sprite->sTaskId].data[sprite->sActiveSpritesIdx]--;
        DestroySprite(sprite);
    }
}

#undef IDX_ACTIVE_SPRITES
#undef tState
#undef tTimer
#undef tPairNum
#undef tPairMax
#undef tDotOffset
#undef tIsContest
#undef tActiveSprites
#undef tStartX
#undef tStartY
#undef tEndX
#undef tEndY
#undef sTimer
#undef sTaskId
#undef sActiveSpritesIdx

// Moves a pawprint in a straight line.
// arg 0: initial x position
// arg 1: initial y position
// arg 2: destination x position
// arg 3: destination y position
// arg 4: duration
static void AnimAssistPawprint(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration);

    sprite->x = cmd->x;
    sprite->y = cmd->y;
    sprite->sTransl_DestX = cmd->targetX;
    sprite->sTransl_DestY = cmd->targetY;
    sprite->sTransl_Duration = cmd->duration;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback = InitAndRunAnimFastLinearTranslation;
}

#define tState     data[0]
#define tTimer     data[1]
#define tCounter   data[2]
#define tAttackerX data[11]
#define tAttackerY data[12]
#define tTargetX   data[13]
#define tTargetY   data[14]
#define tSpriteId  data[15]

// Moves a ball in an arc twoards the target, and rotates the ball while arcing.
// No args.
void AnimTask_BarrageBall(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    task->tAttackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    task->tAttackerY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    task->tTargetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    task->tTargetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + GetBattlerSpriteCoordAttr(gBattleAnimTarget, BATTLER_COORD_ATTR_HEIGHT) / 4;
    task->tSpriteId = CreateSprite(&gBarrageBallSpriteTemplate, task->tAttackerX, task->tAttackerY, GetBattlerSpriteSubpriority(gBattleAnimTarget) - 5);
    if (task->tSpriteId != MAX_SPRITES)
    {
        gSprites[task->tSpriteId].sTransl_Duration = 16;
        gSprites[task->tSpriteId].sTransl_DestX = task->tTargetX;
        gSprites[task->tSpriteId].sTransl_DestY = task->tTargetY;
        gSprites[task->tSpriteId].sTransl_ArcAmpl = -32;
        InitAnimArcTranslation(&gSprites[task->tSpriteId]);
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT)
            StartSpriteAffineAnim(&gSprites[task->tSpriteId], 1);

        task->func = AnimTask_BarrageBall_Step;
    }
    else
    {
        DestroyAnimVisualTask(taskId);
    }
}

static void AnimTask_BarrageBall_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            TranslateAnimHorizontalArc(&gSprites[task->tSpriteId]);
            if (++task->tCounter > 7)
                task->tState++;
        }
        break;
    case 1:
        if (TranslateAnimHorizontalArc(&gSprites[task->tSpriteId]))
        {
            task->tTimer = 0;
            task->tCounter = 0;
            task->tState++;
        }
        break;
    case 2:
        if (++task->tTimer > 1)
        {
            task->tTimer = 0;
            task->tCounter++;
            gSprites[task->tSpriteId].invisible = task->tCounter & 1;
            if (task->tCounter == 16)
            {
                FreeOamMatrix(gSprites[task->tSpriteId].oam.matrixNum);
                DestroySprite(&gSprites[task->tSpriteId]);
                task->tState++;
            }
        }
        break;
    case 3:
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tTimer
#undef tCounter
#undef tAttackerX
#undef tAttackerY
#undef tTargetX
#undef tTargetY
#undef tSpriteId

#define sState     data[0]
#define sTimer     data[1]
#define sMoveCount data[2]
#define sSquishes  data[6]
#define sDirection data[7]

// Moves a hand back and forth in a squishing motion.
// arg 0: which battler
// arg 1: horizontal flip
// arg 2: num squishes
static void AnimSmellingSaltsHand(struct Sprite *sprite)
{
    CMD_ARGS(battler, rightSide, numSquishes);

    u8 battler;

    if (cmd->battler == ANIM_ATTACKER)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    sprite->oam.tileNum += 16;
    sprite->sSquishes = cmd->numSquishes;
    sprite->sDirection = cmd->rightSide == 0 ? -1 : 1;
    sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET);
    if (cmd->rightSide == 0)
    {
        sprite->oam.matrixNum |= ST_OAM_HFLIP;
        sprite->x = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_LEFT) - 8;
    }
    else
    {
        sprite->x = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_RIGHT) + 8;
    }

    sprite->callback = AnimSmellingSaltsHand_Step;
}

static void AnimSmellingSaltsHand_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (++sprite->sTimer > 1)
        {
            sprite->sTimer = 0;
            sprite->x2 += sprite->sDirection;
            if (++sprite->sMoveCount == 12)
                sprite->sState++;
        }
        break;
    case 1:
        if (++sprite->sTimer == 8)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 2:
        sprite->x2 -= sprite->sDirection * 4;
        if (++sprite->sTimer == 6)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 3:
        sprite->x2 += sprite->sDirection * 3;
        if (++sprite->sTimer == 8)
        {
            if (--sprite->sSquishes)
            {
                sprite->sTimer = 0;
                sprite->sState--;
            }
            else
            {
                DestroyAnimSprite(sprite);
            }
        }
        break;
    }
}

#undef sState
#undef sTimer
#undef sMoveCount
#undef sSquishes
#undef sDirection

#define tNumSquishes data[0]
#define tTimer       data[1]
#define tShakeCount  data[2]
#define tSpriteId    data[15]

// Squishes the mon horizontally a few times.
// arg 0: which mon
// arg 1: number of squishes
void AnimTask_SmellingSaltsSquish(u8 taskId)
{
    CMD_ARGS(battler, numSquishes);

    if (cmd->battler == ANIM_ATTACKER)
    {
        DestroyAnimVisualTask(taskId);
    }
    else
    {
        gTasks[taskId].tNumSquishes = cmd->numSquishes;
        gTasks[taskId].tSpriteId = GetAnimBattlerSpriteId(cmd->battler);
        PrepareAffineAnimInTaskData(&gTasks[taskId], gTasks[taskId].tSpriteId, gSmellingSaltsSquishAffineAnimCmds);
        gTasks[taskId].func = AnimTask_SmellingSaltsSquish_Step;
    }
}

static void AnimTask_SmellingSaltsSquish_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (++task->tTimer > 1)
    {
        task->tTimer = 0;
        if (!(task->tShakeCount & 1))
            gSprites[task->tSpriteId].x2 = 2;
        else
            gSprites[task->tSpriteId].x2 = -2;
    }

    if (!RunAffineAnimFromTaskData(task))
    {
        gSprites[task->tSpriteId].x2 = 0;
        if (--task->tNumSquishes)
        {
            PrepareAffineAnimInTaskData(&gTasks[taskId], gTasks[taskId].tSpriteId, gSmellingSaltsSquishAffineAnimCmds);
            task->tTimer = 0;
            task->tShakeCount = 0;
        }
        else
        {
            DestroyAnimVisualTask(taskId);
        }
    }
}

#undef tNumSquishes
#undef tTimer
#undef tShakeCount
#undef tSpriteId

#define sTimer    data[0]
#define sInterval data[1]
#define sHidden   data[2]
#define sBlinks   data[3]

// Blinks an exclamation image over the mon a few times.
// arg 0: which mon
// arg 1: blink delay
// arg 2: number of blinks
static void AnimSmellingSaltExclamation(struct Sprite *sprite)
{
    CMD_ARGS(battler, blinkDelay, numBlinks);

    if (cmd->battler == ANIM_ATTACKER)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoordAttr(gBattleAnimAttacker, BATTLER_COORD_ATTR_TOP);
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoordAttr(gBattleAnimTarget, BATTLER_COORD_ATTR_TOP);
    }

    if (sprite->y < 8)
        sprite->y = 8;

    sprite->sTimer = 0;
    sprite->sInterval = cmd->blinkDelay;
    sprite->sHidden = 0;
    sprite->sBlinks = cmd->numBlinks;
    sprite->callback = AnimSmellingSaltExclamation_Step;
}

static void AnimSmellingSaltExclamation_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer >= sprite->sInterval)
    {
        sprite->sTimer = 0;
        sprite->sHidden = (sprite->sHidden + 1) & 1;
        sprite->invisible = sprite->sHidden;
        if (sprite->sHidden && --sprite->sBlinks == 0)
            DestroyAnimSprite(sprite);
    }
}

#undef sTimer
#undef sInterval
#undef sHidden
#undef sBlinks

#define sState     data[0]
#define sTimer     data[1]
#define sDirection data[7]

// Claps a hand several times.
// arg 0: which hand
// arg 1:
static void AnimHelpingHandClap(struct Sprite *sprite)
{
    CMD_ARGS(rightHand);

    if (cmd->rightHand == 0)
    {
        sprite->oam.matrixNum |= ST_OAM_HFLIP;
        sprite->x = 100;
        sprite->sDirection = 1;
    }
    else
    {
        sprite->x = 140;
        sprite->sDirection = -1;
    }

    sprite->y = 56;
    sprite->callback = AnimHelpingHandClap_Step;
}

static void AnimHelpingHandClap_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->y -= sprite->sDirection * 2;
        if (sprite->sTimer & 1)
            sprite->x -= sprite->sDirection * 2;

        if (++sprite->sTimer == 9)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 1:
        if (++sprite->sTimer == 4)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 2:
        sprite->sTimer++;
        sprite->y += sprite->sDirection * 3;
        sprite->x2 = sprite->sDirection * (gSineTable[sprite->sTimer * 10] >> 3);
        if (sprite->sTimer == 12)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 3:
        if (++sprite->sTimer == 2)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 4:
        sprite->sTimer++;
        sprite->y -= sprite->sDirection * 3;
        sprite->x2 = sprite->sDirection * (gSineTable[sprite->sTimer * 10] >> 3);
        if (sprite->sTimer == 12)
            sprite->sState++;
        break;
    case 5:
        sprite->sTimer++;
        sprite->y += sprite->sDirection * 3;
        sprite->x2 = sprite->sDirection * (gSineTable[sprite->sTimer * 10] >> 3);
        if (sprite->sTimer == 15)
            sprite->oam.tileNum += 16;

        if (sprite->sTimer == 18)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 6:
        sprite->x += sprite->sDirection * 6;
        if (++sprite->sTimer == 9)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 7:
        sprite->x += sprite->sDirection * 2;
        if (++sprite->sTimer == 1)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 8:
        sprite->x -= sprite->sDirection * 3;
        if (++sprite->sTimer == 5)
            DestroyAnimSprite(sprite);
        break;
    }
}

#undef sState
#undef sTimer
#undef sDirection

#define tState     data[0]
#define tTimer     data[1]
#define tRepeated  data[2]
#define tDirection data[14]
#define tSpriteId  data[15]

// Repeatedly moves the attacking mon in a horizontal lunging motion.
// No args.
void AnimTask_HelpingHandAttackerMovement(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    if (IsContest())
    {
        task->tDirection = 1;
    }
    else if (IsDoubleBattle() == TRUE)
    {
        s16 attackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
        s16 partnerX = GetBattlerSpriteCoord(BATTLE_PARTNER(gBattleAnimAttacker), BATTLER_COORD_X);

        if (attackerX > partnerX)
            task->tDirection = 1;
        else
            task->tDirection = -1;
    }
    else
    {
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
            task->tDirection = -1;
        else
            task->tDirection = 1;
    }
    task->func = AnimTask_HelpingHandAttackerMovement_Step;
}

static void AnimTask_HelpingHandAttackerMovement_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (++task->tTimer == 13)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 1:
        gSprites[task->tSpriteId].x2 -= task->tDirection * 3;
        if (++task->tTimer == 6)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 2:
        gSprites[task->tSpriteId].x2 += task->tDirection * 3;
        if (++task->tTimer == 6)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 3:
        if (++task->tTimer == 2)
        {
            task->tTimer = 0;
            if (task->tRepeated == 0)
            {
                task->tRepeated++;
                task->tState = 1;
            }
            else
            {
                task->tState++;
            }
        }
        break;
    case 4:
        gSprites[task->tSpriteId].x2 += task->tDirection;
        if (++task->tTimer == 3)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 5:
        if (++task->tTimer == 6)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 6:
        gSprites[task->tSpriteId].x2 -= task->tDirection * 4;
        if (++task->tTimer == 5)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 7:
        gSprites[task->tSpriteId].x2 += task->tDirection * 4;
        if (++task->tTimer == 5)
        {
            task->tTimer = 0;
            task->tState++;
        }
        break;
    case 8:
        gSprites[task->tSpriteId].x2 = 0;
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tTimer
#undef tRepeated
#undef tDirection
#undef tSpriteId

#define sTimer   data[0]
#define sBlendA  data[1]
#define sBlendB  data[2]
#define sState   data[5]
#define sCorner  data[6]
#define sBattler data[7]

// Moves a magnifying glass around in straight lines.
// arg 0: magnifying glass target mon
static void AnimForesightMagnifyingGlass(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo);

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        InitSpritePosToAnimAttacker(sprite, TRUE);
        sprite->sBattler = gBattleAnimAttacker;
    }
    else
    {
        sprite->sBattler = gBattleAnimTarget;
    }

    if (GetBattlerSide(sprite->sBattler) == B_SIDE_OPPONENT)
        sprite->oam.matrixNum = ST_OAM_HFLIP;

    sprite->oam.priority = GetBattlerSpriteBGPriority(sprite->sBattler);
    sprite->oam.objMode = ST_OAM_OBJ_BLEND;
    sprite->callback = AnimForesightMagnifyingGlass_Step;
}

static void AnimForesightMagnifyingGlass_Step(struct Sprite *sprite)
{
    u16 x, y;

    switch (sprite->sState)
    {
    case 0:
        switch (sprite->sCorner)
        {
        default:
            sprite->sCorner = 0;
        case 0:
        case 4:
            x = GetBattlerSpriteCoordAttr(sprite->sBattler, BATTLER_COORD_ATTR_RIGHT) - 4;
            y = GetBattlerSpriteCoordAttr(sprite->sBattler, BATTLER_COORD_ATTR_BOTTOM) - 4;
            break;
        case 1:
            x = GetBattlerSpriteCoordAttr(sprite->sBattler, BATTLER_COORD_ATTR_RIGHT) - 4;
            y = GetBattlerSpriteCoordAttr(sprite->sBattler, BATTLER_COORD_ATTR_TOP) + 4;
            break;
        case 2:
            x = GetBattlerSpriteCoordAttr(sprite->sBattler, BATTLER_COORD_ATTR_LEFT) + 4;
            y = GetBattlerSpriteCoordAttr(sprite->sBattler, BATTLER_COORD_ATTR_BOTTOM) - 4;
            break;
        case 3:
            x = GetBattlerSpriteCoordAttr(sprite->sBattler, BATTLER_COORD_ATTR_LEFT) + 4;
            y = GetBattlerSpriteCoordAttr(sprite->sBattler, BATTLER_COORD_ATTR_TOP) - 4;
            break;
        case 5:
            x = GetBattlerSpriteCoord(sprite->sBattler, BATTLER_COORD_X_2);
            y = GetBattlerSpriteCoord(sprite->sBattler, BATTLER_COORD_Y_PIC_OFFSET);
            break;
        }

        if (sprite->sCorner == 4)
            sprite->sTransl_Duration = 24;
        else if (sprite->sCorner == 5)
            sprite->sTransl_Duration = 6;
        else
            sprite->sTransl_Duration = 12;

        sprite->sTransl_InitX = sprite->x;
        sprite->sTransl_DestX = x;
        sprite->sTransl_InitY = sprite->y;
        sprite->sTransl_DestY = y;
        InitAnimLinearTranslation(sprite);
        sprite->sState++;
        break;
    case 1:
        if (AnimTranslateLinear(sprite))
        {
            switch (sprite->sCorner)
            {
            default:
                sprite->x += sprite->x2;
                sprite->y += sprite->y2;
                sprite->y2 = 0;
                sprite->x2 = 0;
                sprite->sTimer = 0;
                sprite->sState++;
                sprite->sCorner++;
                break;
            case 4:
                sprite->x += sprite->x2;
                sprite->y += sprite->y2;
                sprite->y2 = 0;
                sprite->x2 = 0;
                sprite->sState = 0;
                sprite->sCorner++;
                break;
            case 5:
                sprite->sTimer = 0;
                sprite->sBlendA = 16;
                sprite->sBlendB = 0;
                sprite->sState = 3;
                break;
            }
        }
        break;
    case 2:
        if (++sprite->sTimer == 4)
            sprite->sState = 0;
        break;
    case 3:
        if (!(sprite->sTimer & 1))
            sprite->sBlendA--;
        else
            sprite->sBlendB++;

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlendA, sprite->sBlendB));
        if (++sprite->sTimer == 32)
        {
            sprite->invisible = TRUE;
            sprite->sState++;
        }
        break;
    case 4:
        DestroyAnimSprite(sprite);
        break;
    }
}

#undef sTimer
#undef sBlendA
#undef sBlendB
#undef sState
#undef sCorner
#undef sBattler

#define sStartX   data[0]
#define sStartY   data[1]
#define sDestX    data[2]
#define sDestY    data[3]
#define sDuration data[4]
#define sTimer    data[5]

static void AnimMeteorMashStar_Step(struct Sprite *sprite)
{
    sprite->x2 = ((sprite->sDestX - sprite->sStartX) * sprite->sTimer) / sprite->sDuration;
    sprite->y2 = ((sprite->sDestY - sprite->sStartY) * sprite->sTimer) / sprite->sDuration;
    if (!(sprite->sTimer & 1))
    {
        CreateSprite(
            &gMiniTwinklingStarSpriteTemplate,
            sprite->x + sprite->x2,
            sprite->y + sprite->y2, 5);
    }

    if (sprite->sTimer == sprite->sDuration)
        DestroyAnimSprite(sprite);

    sprite->sTimer++;
}

// Moves a shooting star across the screen that leaves little twinkling stars behind its path.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: destination x pixel offset
// arg 3: destination y pixel offset
// arg 4: duration
static void AnimMeteorMashStar(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration);

    s16 UNUSED y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    s16 UNUSED x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);

    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER || IsContest())
    {
        sprite->sStartX = sprite->x - cmd->x;
        sprite->sDestX = sprite->x - cmd->targetX;
    }
    else
    {
        sprite->sStartX = sprite->x + cmd->x;
        sprite->sDestX = sprite->x + cmd->targetX;
    }

    sprite->sStartY = sprite->y + cmd->y;
    sprite->sDestY = sprite->y + cmd->targetY;
    sprite->sDuration = cmd->duration;
    sprite->x = sprite->sStartX;
    sprite->y = sprite->sStartY;
    sprite->callback = AnimMeteorMashStar_Step;
}

#undef sStartX
#undef sStartY
#undef sDestX
#undef sDestY
#undef sDuration
#undef sTimer

#define tState  data[0]
#define tScaleX data[1]
#define tScaleY data[2]
#define tTimer  data[3]
#define tSpeedY data[10]

void AnimTask_MonToSubstitute(u8 taskId)
{
    int i;
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);

    if (gTasks[taskId].tState == 0)
    {
        PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_NORMAL);
        gTasks[taskId].tScaleX = 0x100;
        gTasks[taskId].tScaleY = 0x100;
        gTasks[taskId].tState++;
    }
    else if (gTasks[taskId].tState == 1)
    {
        gTasks[taskId].tScaleX += 0x60;
        gTasks[taskId].tScaleY -= 0xD;
        SetSpriteRotScale(spriteId, gTasks[taskId].tScaleX, gTasks[taskId].tScaleY, 0);
        if (++gTasks[taskId].tTimer == 9)
        {
            gTasks[taskId].tTimer = 0;
            ResetSpriteRotScale(spriteId);
            gSprites[spriteId].invisible = TRUE;
            gTasks[taskId].tState++;
        }
    }
    else
    {
        LoadBattleMonGfxAndAnimate(gBattleAnimAttacker, FALSE, spriteId);
        if (IsContest())
        {
            gSprites[gBattlerSpriteIds[gBattleAnimAttacker]].affineAnims = gAffineAnims_BattleSpriteContest;
            StartSpriteAffineAnim(&gSprites[gBattlerSpriteIds[gBattleAnimAttacker]], BATTLER_AFFINE_NORMAL);
        }

        for (i = 0; i < NUM_TASK_DATA; i++)
            gTasks[taskId].data[i] = 0;

        gTasks[taskId].func = AnimTask_MonToSubstituteDoll;
    }
}

static void AnimTask_MonToSubstituteDoll(u8 taskId)
{
    u8 spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);

    switch (gTasks[taskId].tState)
    {
    case 0:
        gSprites[spriteId].y2 = -200;
        gSprites[spriteId].x2 = 200;
        gSprites[spriteId].invisible = FALSE;
        gTasks[taskId].tSpeedY = 0;
        gTasks[taskId].tState++;
        break;
    case 1:
        gTasks[taskId].tSpeedY += 112;
        gSprites[spriteId].y2 += gTasks[taskId].tSpeedY >> 8;
        if (gSprites[spriteId].y + gSprites[spriteId].y2 >= -32)
            gSprites[spriteId].x2 = 0;

        if (gSprites[spriteId].y2 > 0)
            gSprites[spriteId].y2 = 0;

        if (gSprites[spriteId].y2 == 0)
        {
            PlaySE12WithPanning(SE_M_BUBBLE2, BattleAnimAdjustPanning(SOUND_PAN_ATTACKER));
            gTasks[taskId].tSpeedY -= 0x800;
            gTasks[taskId].tState++;
        }
        break;
    case 2:
        gTasks[taskId].tSpeedY -= 112;
        if (gTasks[taskId].tSpeedY < 0)
            gTasks[taskId].tSpeedY = 0;

        gSprites[spriteId].y2 -= gTasks[taskId].tSpeedY >> 8;
        if (gTasks[taskId].tSpeedY == 0)
            gTasks[taskId].tState++;
        break;
    case 3:
        gTasks[taskId].tSpeedY += 112;
        gSprites[spriteId].y2 += gTasks[taskId].tSpeedY >> 8;
        if (gSprites[spriteId].y2 > 0)
            gSprites[spriteId].y2 = 0;

        if (gSprites[spriteId].y2 == 0)
        {
            PlaySE12WithPanning(SE_M_BUBBLE2, BattleAnimAdjustPanning(SOUND_PAN_ATTACKER));
            DestroyAnimVisualTask(taskId);
        }
        break;
    }
}

#undef tState
#undef tScaleX
#undef tScaleY
#undef tTimer
#undef tSpeedY

// Moves down an X that flickers and disappears.
// No args.
static void AnimBlockX(struct Sprite *sprite)
{
    s16 y;

    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
    {
        sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) - 2;
        y = -144;
    }
    else
    {
        sprite->subpriority = GetBattlerSpriteSubpriority(gBattleAnimTarget) + 2;
        y = -96;
    }

    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->y2 = y;
    sprite->callback = AnimBlockX_Step;
}

#define sState        data[0]
#define sTimer        data[1]
#define sFlickerCount data[2]

static void AnimBlockX_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        sprite->y2 += 10;
        if (sprite->y2 >= 0)
        {
            PlaySE12WithPanning(SE_M_SKETCH, BattleAnimAdjustPanning(SOUND_PAN_TARGET));
            sprite->y2 = 0;
            sprite->sState++;
        }
        break;
    case 1:
        sprite->sTimer += 4;
        sprite->y2 = -(gSineTable[sprite->sTimer] >> 3);
        if (sprite->sTimer > 0x7F)
        {
            PlaySE12WithPanning(SE_M_SKETCH, BattleAnimAdjustPanning(SOUND_PAN_TARGET));
            sprite->sTimer = 0;
            sprite->y2 = 0;
            sprite->sState++;
        }
        break;
    case 2:
        sprite->sTimer += 6;
        sprite->y2 = -(gSineTable[sprite->sTimer] >> 4);
        if (sprite->sTimer > 0x7F)
        {
            sprite->sTimer = 0;
            sprite->y2 = 0;
            sprite->sState++;
        }
        break;
    case 3:
        if (++sprite->sTimer > 8)
        {
            PlaySE12WithPanning(SE_M_LEER, BattleAnimAdjustPanning(SOUND_PAN_TARGET));
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 4:
        if (++sprite->sTimer > 8)
        {
            sprite->sTimer = 0;
            sprite->sFlickerCount++;
            sprite->invisible = sprite->sFlickerCount & 1;
            if (sprite->sFlickerCount == 7)
                DestroyAnimSprite(sprite);
        }
        break;
    }
}

#undef sState
#undef sTimer
#undef sFlickerCount

#define sState        data[0]
#define sFlickerTimer data[1]
#define sTimer        data[2]
#define sAngleSpeed   data[3]
#define sAngle        data[4]
#define sAmplitude    data[5]
#define sTaskId       data[6]
#define sCountSlot    data[7] // Task data slot counting the active sprites

#define tActiveSprites data[0]

// Quickly moves two clones of the target mon back and forth.
// No args.
void AnimTask_OdorSleuthMovement(u8 taskId)
{
    s16 spriteId1, spriteId2;

    if (IsContest())
    {
        DestroyAnimVisualTask(taskId);
        return;
    }

    spriteId1 = CloneBattlerSpriteWithBlend(ANIM_TARGET);
    if (spriteId1 < 0)
    {
        DestroyAnimVisualTask(taskId);
        return;
    }

    spriteId2 = CloneBattlerSpriteWithBlend(ANIM_TARGET);
    if (spriteId2 < 0)
    {
        DestroySpriteWithActiveSheet(&gSprites[spriteId1]);
        DestroyAnimVisualTask(taskId);
        return;
    }

    gSprites[spriteId2].x2 += 24;
    gSprites[spriteId1].x2 -= 24;
    gSprites[spriteId2].sState = 0;
    gSprites[spriteId1].sState = 0;
    gSprites[spriteId2].sFlickerTimer = 0;
    gSprites[spriteId1].sFlickerTimer = 0;
    gSprites[spriteId2].sTimer = 0;
    gSprites[spriteId1].sTimer = 0;
    gSprites[spriteId2].sAngleSpeed = 16;
    gSprites[spriteId1].sAngleSpeed = -16;
    gSprites[spriteId2].sAngle = 0;
    gSprites[spriteId1].sAngle = 128;
    gSprites[spriteId2].sAmplitude = 24;
    gSprites[spriteId1].sAmplitude = 24;
    gSprites[spriteId2].sTaskId = taskId;
    gSprites[spriteId1].sTaskId = taskId;
    gSprites[spriteId2].sCountSlot = 0;
    gSprites[spriteId1].sCountSlot = 0;
    gTasks[taskId].tActiveSprites = 2;

    if (!gBattleSpritesDataPtr->battlerData[gBattleAnimTarget].invisible)
    {
        gSprites[spriteId2].invisible = FALSE;
        gSprites[spriteId1].invisible = TRUE;
    }
    else
    {
        gSprites[spriteId2].invisible = TRUE;
        gSprites[spriteId1].invisible = TRUE;
    }

    gSprites[spriteId2].oam.objMode = ST_OAM_OBJ_NORMAL;
    gSprites[spriteId1].oam.objMode = ST_OAM_OBJ_NORMAL;
    gSprites[spriteId2].callback = MoveOdorSleuthClone;
    gSprites[spriteId1].callback = MoveOdorSleuthClone;
    gTasks[taskId].func = AnimTask_OdorSleuthMovementWaitFinish;
}

static void AnimTask_OdorSleuthMovementWaitFinish(u8 taskId)
{
    if (gTasks[taskId].tActiveSprites == 0)
        DestroyAnimVisualTask(taskId);
}

#undef tActiveSprites

static void MoveOdorSleuthClone(struct Sprite *sprite)
{
    if (++sprite->sFlickerTimer > 1)
    {
        sprite->sFlickerTimer = 0;
        if (!gBattleSpritesDataPtr->battlerData[gBattleAnimTarget].invisible)
            sprite->invisible ^= 1;
    }

    sprite->sAngle = sprite->sAngle + sprite->sAngleSpeed;
    sprite->sAngle &= 0xFF;
    sprite->x2 = Cos(sprite->sAngle, sprite->sAmplitude);
    switch (sprite->sState)
    {
    case 0:
        if (++sprite->sTimer == 60)
        {
            sprite->sTimer = 0;
            sprite->sState++;
        }
        break;
    case 1:
        if (++sprite->sTimer > 0)
        {
            sprite->sTimer = 0;
            sprite->sAmplitude -= 2;
            if (sprite->sAmplitude < 0)
            {
                gTasks[sprite->sTaskId].data[sprite->sCountSlot]--;
                DestroySpriteWithActiveSheet(sprite);
            }
        }
        break;
    }
}

#undef sState
#undef sFlickerTimer
#undef sTimer
#undef sAngleSpeed
#undef sAngle
#undef sAmplitude
#undef sTaskId
#undef sCountSlot

void AnimTask_GetReturnPowerLevel(u8 taskId)
{
    gBattleAnimArgs[ARG_RET_ID] = 0;
    if (gAnimFriendship < 60)
        gBattleAnimArgs[ARG_RET_ID] = 0;
    if (gAnimFriendship > 60 && gAnimFriendship < 92)
        gBattleAnimArgs[ARG_RET_ID] = 1;
    if (gAnimFriendship > 91 && gAnimFriendship < 201)
        gBattleAnimArgs[ARG_RET_ID] = 2;
    if (gAnimFriendship > 200)
        gBattleAnimArgs[ARG_RET_ID] = 3;

    DestroyAnimVisualTask(taskId);
}

#define tState        data[0]
#define tX            data[1]
#define tPassedTarget data[14]
#define tSpriteId     data[15]

// Makes the mon run out of screen, run past the opposing mon, and return to its original position.
// No args.
void AnimTask_SnatchOpposingMonMove(u8 taskId)
{
    u8 spriteId, spriteId2;
    int personality;
    int otId;
    u16 species;
    u8 subpriority;
    bool8 isBackPic;
    s16 x;

    switch (gTasks[taskId].tState)
    {
    case 0:
        spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        gTasks[taskId].tX += 0x800;
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
            gSprites[spriteId].x2 += (gTasks[taskId].tX >> 8);
        else
            gSprites[spriteId].x2 -= (gTasks[taskId].tX >> 8);

        gTasks[taskId].tX &= 0xFF;
        x = gSprites[spriteId].x + gSprites[spriteId].x2;
        if (x < -32 || x > DISPLAY_WIDTH + 32)
        {
            gTasks[taskId].tX = 0;
            gTasks[taskId].tState++;
        }
        break;
    case 1:
        if (IsContest())
        {
            personality = gContestResources->moveAnim->personality;
            otId = gContestResources->moveAnim->otId;
            species = gContestResources->moveAnim->species;
            subpriority = GetBattlerSpriteSubpriority(gBattleAnimAttacker);
            isBackPic = FALSE;
            x = -32;
        }
        else
        {
            if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
            {
                personality = GetMonData(&gPlayerParty[gBattlerPartyIndexes[gBattleAnimAttacker]], MON_DATA_PERSONALITY);
                otId = GetMonData(&gPlayerParty[gBattlerPartyIndexes[gBattleAnimAttacker]], MON_DATA_OT_ID);
                if (gBattleSpritesDataPtr->battlerData[gBattleAnimAttacker].transformSpecies == SPECIES_NONE)
                    species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[gBattleAnimAttacker]], MON_DATA_SPECIES);
                else
                    species = gBattleSpritesDataPtr->battlerData[gBattleAnimAttacker].transformSpecies;

                subpriority = gSprites[GetAnimBattlerSpriteId(ANIM_TARGET)].subpriority + 1;
                isBackPic = FALSE;
                x = DISPLAY_WIDTH + 32;
            }
            else
            {
                personality = GetMonData(&gEnemyParty[gBattlerPartyIndexes[gBattleAnimAttacker]], MON_DATA_PERSONALITY);
                otId = GetMonData(&gEnemyParty[gBattlerPartyIndexes[gBattleAnimAttacker]], MON_DATA_OT_ID);
                if (gBattleSpritesDataPtr->battlerData[gBattleAnimAttacker].transformSpecies == SPECIES_NONE)
                    species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[gBattleAnimAttacker]], MON_DATA_SPECIES);
                else
                    species = gBattleSpritesDataPtr->battlerData[gBattleAnimAttacker].transformSpecies;

                subpriority = gSprites[GetAnimBattlerSpriteId(ANIM_TARGET)].subpriority - 1;
                isBackPic = TRUE;
                x = -32;
            }
        }

        spriteId2 = CreateAdditionalMonSpriteForMoveAnim(species, isBackPic, 0, x, GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y), subpriority, personality, otId, gBattleAnimAttacker, FALSE);
        if (gBattleSpritesDataPtr->battlerData[gBattleAnimAttacker].transformSpecies != SPECIES_NONE)
            BlendPalette(OBJ_PLTT_ID(gSprites[spriteId2].oam.paletteNum), 16, 6, RGB_WHITE);

        gTasks[taskId].tSpriteId = spriteId2;
        gTasks[taskId].tState++;
        break;
    case 2:
        spriteId2 = gTasks[taskId].tSpriteId;
        gTasks[taskId].tX += 0x800;
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
            gSprites[spriteId2].x2 -= (gTasks[taskId].tX >> 8);
        else
            gSprites[spriteId2].x2 += (gTasks[taskId].tX >> 8);

        gTasks[taskId].tX &= 0xFF;
        x = gSprites[spriteId2].x + gSprites[spriteId2].x2;
        if (gTasks[taskId].tPassedTarget == 0)
        {
            if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
            {
                if (x < GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X))
                {
                    gTasks[taskId].tPassedTarget++;
                    gBattleAnimArgs[7] = 0xFFFF;
                }
            }
            else
            {
                if (x > GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X))
                {
                    gTasks[taskId].tPassedTarget++;
                    gBattleAnimArgs[7] = 0xFFFF;
                }
            }
        }

        if (x < -32 || x > DISPLAY_WIDTH + 32)
        {
            gTasks[taskId].tX = 0;
            gTasks[taskId].tState++;
        }
        break;
    case 3:
        spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        spriteId2 = gTasks[taskId].tSpriteId;
        DestroySpriteAndFreeResources_(&gSprites[spriteId2]);
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
            gSprites[spriteId].x2 = -gSprites[spriteId].x - 32;
        else
            gSprites[spriteId].x2 = DISPLAY_WIDTH + 32 - gSprites[spriteId].x;

        gTasks[taskId].tState++;
        break;
    case 4:
        spriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
        gTasks[taskId].tX += 0x800;
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
        {
            gSprites[spriteId].x2 += (gTasks[taskId].tX >> 8);
            if (gSprites[spriteId].x2 + gSprites[spriteId].x >= GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X))
                gSprites[spriteId].x2 = 0;
        }
        else
        {
            gSprites[spriteId].x2 -= (gTasks[taskId].tX >> 8);
            if (gSprites[spriteId].x2 + gSprites[spriteId].x <= GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X))
                gSprites[spriteId].x2 = 0;
        }

        gTasks[taskId].tX &= 0xFF;
        if (gSprites[spriteId].x2 == 0)
            DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tX
#undef tPassedTarget
#undef tSpriteId

#define sAmplitude   data[0]
#define sAngle       data[1]
#define sX           data[2] // 8 bits of fraction
#define sBounceCount data[3]
#define sState       data[7]

static void AnimUnusedItemBagSteal(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (gBattleAnimArgs[7] == -1)
        {
            PlaySE12WithPanning(SE_M_VITAL_THROW, BattleAnimAdjustPanning(SOUND_PAN_TARGET));
            sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + 16;
            sprite->sAmplitude = -32;
            sprite->sState++;
            sprite->invisible = FALSE;
            if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_OPPONENT && !IsContest())
                sprite->subpriority = gSprites[GetAnimBattlerSpriteId(ANIM_TARGET)].subpriority - 1;
        }
        else
        {
            sprite->invisible = TRUE;
        }
        break;
    case 1:
        sprite->y2 = Sin(sprite->sAngle, sprite->sAmplitude);
        sprite->sAngle += 5;
        if (sprite->sAngle > 0x7F)
        {
            sprite->sAmplitude = sprite->sAmplitude / 2;
            sprite->sBounceCount++;
            sprite->sAngle -= 0x7F;
        }

        sprite->sX += 0x100;
        if (GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER)
            sprite->x2 -= (sprite->sX >> 8);
        else
            sprite->x2 += (sprite->sX >> 8);

        sprite->sX &= 0xFF;
        if (sprite->sBounceCount == 2)
            DestroyAnimSprite(sprite);
        break;
    }
}

#undef sAmplitude
#undef sAngle
#undef sX
#undef sBounceCount
#undef sState

#define tSpeed     data[0]
#define tAttackerX data[1]
#define tTargetX   data[2]
#define tState     data[15]

// Quickly moves the mon towards its partner and back.
// No args.
void AnimTask_SnatchPartnerMove(u8 taskId)
{
    s16 attackerX, targetX;
    u8 spriteId;

    switch (gTasks[taskId].tState)
    {
    case 0:
        attackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
        targetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);
        gTasks[taskId].tSpeed = 6;
        if (attackerX > targetX)
            gTasks[taskId].tSpeed *= -1;

        gTasks[taskId].tAttackerX = attackerX;
        gTasks[taskId].tTargetX = targetX;
        gTasks[taskId].tState++;
        break;
    case 1:
        spriteId = gBattlerSpriteIds[gBattleAnimAttacker];
        gSprites[spriteId].x2 += gTasks[taskId].tSpeed;
        if (gTasks[taskId].tSpeed > 0)
        {
            if (gSprites[spriteId].x + gSprites[spriteId].x2 >= gTasks[taskId].tTargetX)
                gTasks[taskId].tState++;
        }
        else
        {
            if (gSprites[spriteId].x + gSprites[spriteId].x2 <= gTasks[taskId].tTargetX)
                gTasks[taskId].tState++;
        }
        break;
    case 2:
        gTasks[taskId].tSpeed *= -1;
        gTasks[taskId].tState++;
        break;
    case 3:
        spriteId = gBattlerSpriteIds[gBattleAnimAttacker];
        gSprites[spriteId].x2 += gTasks[taskId].tSpeed;
        if (gTasks[taskId].tSpeed < 0)
        {
            if (gSprites[spriteId].x + gSprites[spriteId].x2 <= gTasks[taskId].tAttackerX)
                gTasks[taskId].tState++;
        }
        else
        {
            if (gSprites[spriteId].x + gSprites[spriteId].x2 >= gTasks[taskId].tAttackerX)
                gTasks[taskId].tState++;
        }
        break;
    case 4:
    default:
        spriteId = gBattlerSpriteIds[gBattleAnimAttacker];
        gSprites[spriteId].x2 = 0;
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tSpeed
#undef tAttackerX
#undef tTargetX
#undef tState

#define tState       data[0]
#define tSpriteId    data[3]
#define tDirection   data[4]
#define tInitialX    data[5]
#define tInitialY    data[6]
#define tSwayAngle   data[9]
#define tUnused1     data[10]
#define tWobbleAngle data[11]
#define tUnused2     data[12]

// Moves the mon's sprite back and forth in an unpredictable swaying motion.
// No args.
void AnimTask_TeeterDanceMovement(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    task->tSpriteId = GetAnimBattlerSpriteId(ANIM_ATTACKER);
    task->tDirection = GetBattlerSide(gBattleAnimAttacker) == B_SIDE_PLAYER ? 1 : -1;
    task->tInitialY = gSprites[task->tSpriteId].y;
    task->tInitialX = gSprites[task->tSpriteId].x;
    task->tSwayAngle = 0;
    task->tWobbleAngle = 0;
    task->tUnused1 = 1;
    task->tUnused2 = 0;
    task->func = AnimTask_TeeterDanceMovement_Step;
}

static void AnimTask_TeeterDanceMovement_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    switch (task->tState)
    {
    case 0:
        task->tWobbleAngle += 8;
        task->tWobbleAngle &= 0xFF;
        gSprites[task->tSpriteId].x2 = gSineTable[task->tWobbleAngle] >> 5;
        task->tSwayAngle += 2;
        task->tSwayAngle &= 0xFF;
        gSprites[task->tSpriteId].x = (gSineTable[task->tSwayAngle] >> 3) * task->tDirection + task->tInitialX;
        if (task->tSwayAngle == 0)
        {
            gSprites[task->tSpriteId].x = task->tInitialX;
            task->tState++;
        }
        break;
    case 1:
        task->tWobbleAngle += 8;
        task->tWobbleAngle &= 0xFF;
        gSprites[task->tSpriteId].x2 = gSineTable[task->tWobbleAngle] >> 5;
        if (task->tWobbleAngle == 0)
        {
            gSprites[task->tSpriteId].x2 = 0;
            task->tState++;
        }
        break;
    case 2:
        DestroyAnimVisualTask(taskId);
        break;
    }
}

#undef tState
#undef tSpriteId
#undef tDirection
#undef tInitialX
#undef tInitialY
#undef tSwayAngle
#undef tUnused1
#undef tWobbleAngle
#undef tUnused2

#define sAngleSpeed data[0]
#define sAngle      data[1]
#define sTimer      data[2] // Never read

static void AnimKnockOffStrike_Step(struct Sprite *sprite)
{
    // These two cases are identical.
    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
    {
        sprite->sAngle += sprite->sAngleSpeed;
        sprite->sAngle &= 0xFF;
    }
    else
    {
        sprite->sAngle += sprite->sAngleSpeed;
        sprite->sAngle &= 0xFF;
    }

    sprite->x2 = Cos(sprite->sAngle, 20);
    sprite->y2 = Sin(sprite->sAngle, 20);
    if (sprite->animEnded)
        DestroyAnimSprite(sprite);

    sprite->sTimer++;
}

// Animates a strike that swipes downard at the target mon.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
static void AnimKnockOffStrike(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
    {
        sprite->x -= cmd->x;
        sprite->y += cmd->y;
        sprite->sAngleSpeed = -11;
        sprite->sAngle = 192;
        StartSpriteAffineAnim(sprite, 1);
    }
    else
    {
        sprite->sAngleSpeed = 11;
        sprite->sAngle = 192;
        sprite->x += cmd->x;
        sprite->y += cmd->y;
    }

    sprite->callback = AnimKnockOffStrike_Step;
}

#undef sAngleSpeed
#undef sAngle
#undef sTimer

#define sTimer     data[0]
#define sBlendStep data[1]
#define sState     data[2]
#define sBlendA    data[6]
#define sBlendB    data[7]

// Gradually fades a rotating recyle arrow sprite in and back out.
// No args.
static void AnimRecycle(struct Sprite *sprite)
{
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoordAttr(gBattleAnimAttacker, BATTLER_COORD_ATTR_TOP);
    if (sprite->y < 16)
        sprite->y = 16;

    sprite->sBlendA = 0;
    sprite->sBlendB = 16;
    sprite->callback = AnimRecycle_Step;
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlendA, sprite->sBlendB));
}

static void AnimRecycle_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (++sprite->sTimer > 1)
        {
            sprite->sTimer = 0;
            if (!(sprite->sBlendStep & 1))
            {
                if (sprite->sBlendA < 16)
                    sprite->sBlendA++;
            }
            else
            {
                if (sprite->sBlendB != 0)
                    sprite->sBlendB--;
            }

            sprite->sBlendStep++;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlendA, sprite->sBlendB));
            if (sprite->sBlendB == 0)
                sprite->sState++;
        }
        break;
    case 1:
        if (++sprite->sTimer == 10)
        {
            sprite->sTimer = 0;
            sprite->sBlendStep = 0;
            sprite->sState++;
        }
        break;
    case 2:
        if (++sprite->sTimer > 1)
        {
            sprite->sTimer = 0;
            if (!(sprite->sBlendStep & 1))
            {
                if (sprite->sBlendA != 0)
                    sprite->sBlendA--;
            }
            else
            {
                if (sprite->sBlendB < 16)
                    sprite->sBlendB++;
            }

            sprite->sBlendStep++;
            SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(sprite->sBlendA, sprite->sBlendB));
            if (sprite->sBlendB == 16)
                sprite->sState++;
        }
        break;
    case 3:
        DestroySpriteAndMatrix(sprite);
        break;
    }
}

#undef sTimer
#undef sBlendStep
#undef sState
#undef sBlendA
#undef sBlendB

void AnimTask_GetWeather(u8 taskId)
{
    gBattleAnimArgs[ARG_RET_ID] = ANIM_WEATHER_NONE;
    if (gWeatherMoveAnim & B_WEATHER_SUN)
        gBattleAnimArgs[ARG_RET_ID] = ANIM_WEATHER_SUN;
    else if (gWeatherMoveAnim & B_WEATHER_RAIN)
        gBattleAnimArgs[ARG_RET_ID] = ANIM_WEATHER_RAIN;
    else if (gWeatherMoveAnim & B_WEATHER_SANDSTORM)
        gBattleAnimArgs[ARG_RET_ID] = ANIM_WEATHER_SANDSTORM;
    else if (gWeatherMoveAnim & B_WEATHER_HAIL)
        gBattleAnimArgs[ARG_RET_ID] = ANIM_WEATHER_HAIL;

    DestroyAnimVisualTask(taskId);
}

#define tTimer      data[0]
#define tShakeTimer data[1]
#define tShakeCount data[2]
#define tSpriteId   data[15]

// Squishes the mon sprite vertically, and shakes it back and forth.
// arg 0: which battler
void AnimTask_SlackOffSquish(u8 taskId)
{
    CMD_ARGS(battler);

    struct Task *task = &gTasks[taskId];
    task->tTimer = 0;
    task->tSpriteId = GetAnimBattlerSpriteId(cmd->battler);
    PrepareAffineAnimInTaskData(task, task->tSpriteId, gSlackOffSquishAffineAnimCmds);
    task->func = AnimTask_SlackOffSquish_Step;
}

static void AnimTask_SlackOffSquish_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    gTasks[taskId].tTimer++;
    if (gTasks[taskId].tTimer > 16 && gTasks[taskId].tTimer < 40)
    {
        if (++task->tShakeTimer > 2)
        {
            task->tShakeTimer = 0;
            task->tShakeCount++;
            if (!(task->tShakeCount & 1))
                gSprites[task->tSpriteId].x2 = -1;
            else
                gSprites[task->tSpriteId].x2 = 1;
        }
    }
    else
    {
        gSprites[task->tSpriteId].x2 = 0;
    }

    if (!RunAffineAnimFromTaskData(&gTasks[taskId]))
        DestroyAnimVisualTask(taskId);
}

#undef tTimer
#undef tShakeTimer
#undef tShakeCount
#undef tSpriteId
