#include "global.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "gpu_regs.h"
#include "random.h"
#include "task.h"
#include "trig.h"
#include "constants/rgb.h"

static void AnimUnusedHumanoidFoot(struct Sprite *);
static void AnimSlideHandOrFootToTarget(struct Sprite *);
static void AnimJumpKick(struct Sprite *);
static void AnimBasicFistOrFoot(struct Sprite *);
static void AnimFistOrFootRandomPos(struct Sprite *);
static void AnimFistOrFootRandomPos_Step(struct Sprite *);
static void AnimCrossChopHand(struct Sprite *);
static void AnimCrossChopHand_Step(struct Sprite *);
static void AnimSlidingKick(struct Sprite *);
static void AnimSlidingKick_Step(struct Sprite *);
static void AnimSpinningKickOrPunch(struct Sprite *);
static void AnimStompFoot(struct Sprite *);
static void AnimStompFoot_Step(struct Sprite *);
static void AnimStompFoot_End(struct Sprite *);
static void AnimDizzyPunchDuck(struct Sprite *);
static void AnimBrickBreakWall(struct Sprite *);
static void AnimBrickBreakWall_Step(struct Sprite *);
static void AnimBrickBreakWallShard(struct Sprite *);
static void AnimBrickBreakWallShard_Step(struct Sprite *);
static void AnimSuperpowerOrb(struct Sprite *);
static void AnimSuperpowerOrb_Step(struct Sprite *);
static void AnimSuperpowerRock(struct Sprite *);
static void AnimSuperpowerRock_Step1(struct Sprite *);
static void AnimSuperpowerRock_Step2(struct Sprite *);
static void AnimSuperpowerFireball(struct Sprite *);
static void AnimArmThrustHit(struct Sprite *);
static void AnimArmThrustHit_Step(struct Sprite *sprite);
static void AnimRevengeScratch(struct Sprite *);
static void AnimFocusPunchFist(struct Sprite *);
static void AnimSpinningKickOrPunchFinish(struct Sprite *);

extern const struct SpriteTemplate gBasicHitSplatSpriteTemplate;

// Unused
static const struct SpriteTemplate sUnusedHumanoidFootSpriteTemplate =
{
    .tileTag = ANIM_TAG_HUMANOID_FOOT,
    .paletteTag = ANIM_TAG_HUMANOID_FOOT,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimUnusedHumanoidFoot,
};

static const union AnimCmd sAnim_Fist[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_FootWide[] =
{
    ANIMCMD_FRAME(16, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_FootTall[] =
{
    ANIMCMD_FRAME(32, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_HandLeft[] =
{
    ANIMCMD_FRAME(48, 1),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_HandRight[] =
{
    ANIMCMD_FRAME(48, 1, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_HandsAndFeet[] =
{
    sAnim_Fist,
    sAnim_FootWide,
    sAnim_FootTall,
    sAnim_HandLeft,
    sAnim_HandRight,
};

const struct SpriteTemplate gKarateChopSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_HandsAndFeet,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSlideHandOrFootToTarget,
};

const struct SpriteTemplate gJumpKickSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_HandsAndFeet,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimJumpKick,
};

const struct SpriteTemplate gFistFootSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_HandsAndFeet,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBasicFistOrFoot,
};

const struct SpriteTemplate gFistFootRandomPosSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_HandsAndFeet,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimFistOrFootRandomPos,
};

const struct SpriteTemplate gCrossChopHandSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = &sAnims_HandsAndFeet[3],
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimCrossChopHand,
};

const struct SpriteTemplate gSlidingKickSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = &sAnims_HandsAndFeet[1],
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSlidingKick,
};

static const union AffineAnimCmd sAffineAnim_SpinningHandOrFoot[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0xFFF8, 0xFFF8, 20, 1),
    AFFINEANIMCMD_JUMP(1),
};

static const union AffineAnimCmd *const sAffineAnims_SpinningHandOrFoot[] =
{
    sAffineAnim_SpinningHandOrFoot,
};

// Blaze Kick / Meteor Mash
const struct SpriteTemplate gSpinningHandOrFootSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineDouble_ObjNormal_32x32,
    .anims = sAnims_HandsAndFeet,
    .images = NULL,
    .affineAnims = sAffineAnims_SpinningHandOrFoot,
    .callback = AnimSpinningKickOrPunch,
};

static const union AffineAnimCmd sAffineAnim_MegaPunchKick[] =
{
    AFFINEANIMCMD_FRAME(0x100, 0x100, 0, 0),
    AFFINEANIMCMD_FRAME(0xFFFC, 0xFFFC, 20, 1),
    AFFINEANIMCMD_JUMP(1),
};

static const union AffineAnimCmd *const sAffineAnims_MegaPunchKick[] =
{
    sAffineAnim_MegaPunchKick,
};

const struct SpriteTemplate gMegaPunchKickSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineDouble_ObjNormal_32x32,
    .anims = sAnims_HandsAndFeet,
    .images = NULL,
    .affineAnims = sAffineAnims_MegaPunchKick,
    .callback = AnimSpinningKickOrPunch,
};

const struct SpriteTemplate gStompFootSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = &sAnims_HandsAndFeet[1],
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimStompFoot,
};

const struct SpriteTemplate gDizzyPunchDuckSpriteTemplate =
{
    .tileTag = ANIM_TAG_DUCK,
    .paletteTag = ANIM_TAG_DUCK,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimDizzyPunchDuck,
};

const struct SpriteTemplate gBrickBreakWallSpriteTemplate =
{
    .tileTag = ANIM_TAG_BLUE_LIGHT_WALL,
    .paletteTag = ANIM_TAG_BLUE_LIGHT_WALL,
    .oam = &gOamData_AffineOff_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBrickBreakWall,
};

const struct SpriteTemplate gBrickBreakWallShardSpriteTemplate =
{
    .tileTag = ANIM_TAG_TORN_METAL,
    .paletteTag = ANIM_TAG_TORN_METAL,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimBrickBreakWallShard,
};

static const union AffineAnimCmd sAffineAnim_SuperpowerOrb[] =
{
    AFFINEANIMCMD_FRAME(0x20, 0x20, 0, 0),
    AFFINEANIMCMD_FRAME(0x4, 0x4, 0, 64),
    AFFINEANIMCMD_FRAME(0xFFFA, 0xFFFA, 0, 8),
    AFFINEANIMCMD_FRAME(0x6, 0x6, 0, 8),
    AFFINEANIMCMD_JUMP(2),
};

static const union AffineAnimCmd *const sAffineAnims_SuperpowerOrb[] =
{
    sAffineAnim_SuperpowerOrb,
};

const struct SpriteTemplate gSuperpowerOrbSpriteTemplate =
{
    .tileTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .paletteTag = ANIM_TAG_CIRCLE_OF_LIGHT,
    .oam = &gOamData_AffineDouble_ObjBlend_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_SuperpowerOrb,
    .callback = AnimSuperpowerOrb,
};

const struct SpriteTemplate gSuperpowerRockSpriteTemplate =
{
    .tileTag = ANIM_TAG_FLAT_ROCK,
    .paletteTag = ANIM_TAG_FLAT_ROCK,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSuperpowerRock,
};

const struct SpriteTemplate gSuperpowerFireballSpriteTemplate =
{
    .tileTag = ANIM_TAG_METEOR,
    .paletteTag = ANIM_TAG_METEOR,
    .oam = &gOamData_AffineOff_ObjNormal_64x64,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimSuperpowerFireball,
};

const struct SpriteTemplate gArmThrustHandSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_HandsAndFeet,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimArmThrustHit,
};

static const union AnimCmd sAnim_RevengeSmallScratch_0[] =
{
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_RevengeSmallScratch_1[] =
{
    ANIMCMD_FRAME(0, 4, .vFlip = TRUE),
    ANIMCMD_FRAME(16, 4, .vFlip = TRUE),
    ANIMCMD_FRAME(32, 4, .vFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_RevengeSmallScratch_2[] =
{
    ANIMCMD_FRAME(0, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(16, 4, .hFlip = TRUE),
    ANIMCMD_FRAME(32, 4, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_RevengeSmallScratch[] =
{
    sAnim_RevengeSmallScratch_0,
    sAnim_RevengeSmallScratch_1,
    sAnim_RevengeSmallScratch_2,
};

const struct SpriteTemplate gRevengeSmallScratchSpriteTemplate =
{
    .tileTag = ANIM_TAG_PURPLE_SCRATCH,
    .paletteTag = ANIM_TAG_PURPLE_SCRATCH,
    .oam = &gOamData_AffineOff_ObjNormal_32x32,
    .anims = sAnims_RevengeSmallScratch,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRevengeScratch,
};

static const union AnimCmd sAnim_RevengeBigScratch_0[] =
{
    ANIMCMD_FRAME(0, 6),
    ANIMCMD_FRAME(64, 6),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_RevengeBigScratch_1[] =
{
    ANIMCMD_FRAME(0, 6, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_FRAME(64, 6, .vFlip = TRUE, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_RevengeBigScratch_2[] =
{
    ANIMCMD_FRAME(0, 6, .hFlip = TRUE),
    ANIMCMD_FRAME(64, 6, .hFlip = TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_RevengeBigScratch[] =
{
    sAnim_RevengeBigScratch_0,
    sAnim_RevengeBigScratch_1,
    sAnim_RevengeBigScratch_2,
};

const struct SpriteTemplate gRevengeBigScratchSpriteTemplate =
{
    .tileTag = ANIM_TAG_PURPLE_SWIPE,
    .paletteTag = ANIM_TAG_PURPLE_SWIPE,
    .oam = &gOamData_AffineOff_ObjNormal_64x64,
    .anims = sAnims_RevengeBigScratch,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = AnimRevengeScratch,
};

static const union AffineAnimCmd sAffineAnim_FocusPunchFist[] =
{
    AFFINEANIMCMD_FRAME(0x200, 0x200, 0, 0),
    AFFINEANIMCMD_FRAME(0xFFE0, 0xFFE0, 0, 8),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd *const sAffineAnims_FocusPunchFist[] =
{
    sAffineAnim_FocusPunchFist,
};

const struct SpriteTemplate gFocusPunchFistSpriteTemplate =
{
    .tileTag = ANIM_TAG_HANDS_AND_FEET,
    .paletteTag = ANIM_TAG_HANDS_AND_FEET,
    .oam = &gOamData_AffineDouble_ObjNormal_32x32,
    .anims = sAnims_HandsAndFeet,
    .images = NULL,
    .affineAnims = sAffineAnims_FocusPunchFist,
    .callback = AnimFocusPunchFist,
};

static void AnimUnusedHumanoidFoot(struct Sprite *sprite)
{
    CMD_ARGS(x, y);

    SetAnimSpriteInitialXOffset(sprite, cmd->x);
    sprite->y += cmd->y;
    sprite->sWait_Duration = 15;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

static void AnimSlideHandOrFootToTarget(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration, relativeTo, animation, flipIfOpponent);

    if (cmd->flipIfOpponent == 1 && GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        cmd->y = -cmd->y;
        cmd->targetY = -cmd->targetY;
    }

    StartSpriteAnim(sprite, cmd->animation);
    cmd->animation = 0;
    AnimTravelDiagonally(sprite);
}

static void AnimJumpKick(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY);

    if (IsContest())
    {
        cmd->y = -cmd->y;
        cmd->targetY = -cmd->targetY;
    }

    AnimSlideHandOrFootToTarget(sprite);
}

// Displays a basic fist or foot sprite for a given duration.
// Used by many fighting moves (and elemental "punch" moves).
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: duration
// arg 3: ? (todo: related to initial pixel offsets)
// arg 4: anim num
static void AnimBasicFistOrFoot(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, relativeTo, animation);

    StartSpriteAnim(sprite, cmd->animation);

    if (cmd->relativeTo == 0)
        InitSpritePosToAnimAttacker(sprite, TRUE);
    else
        InitSpritePosToAnimTarget(sprite, TRUE);

    sprite->sWait_Duration = cmd->duration;
    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sDuration         data[0]
#define sHitSplatSpriteId data[7]

static void AnimFistOrFootRandomPos(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, duration, animation);

    u8 battler;
    s16 xMod, yMod;
    s16 x, y;

    if (cmd->relativeTo == 0)
        battler = gBattleAnimAttacker;
    else
        battler = gBattleAnimTarget;

    if (cmd->animation < 0)
        cmd->animation = Random2() % 5;

    StartSpriteAnim(sprite, cmd->animation);
    sprite->x = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET);

    xMod = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_WIDTH) / 2;
    yMod = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_HEIGHT) / 4;

    x = Random2() % xMod;
    y = Random2() % yMod;

    if (Random2() & 1)
        x *= -1;
    if (Random2() & 1)
        y *= -1;

    if (GET_BATTLER_SIDE2(battler) == B_SIDE_PLAYER)
        y -= 16;

    sprite->x += x;
    sprite->y += y;

    sprite->sDuration = cmd->duration;
    sprite->sHitSplatSpriteId = CreateSprite(&gBasicHitSplatSpriteTemplate, sprite->x, sprite->y, sprite->subpriority + 1);
    if (sprite->sHitSplatSpriteId != MAX_SPRITES)
    {
        StartSpriteAffineAnim(&gSprites[sprite->sHitSplatSpriteId], 0);
        gSprites[sprite->sHitSplatSpriteId].callback = SpriteCallbackDummy;
    }

    sprite->callback = AnimFistOrFootRandomPos_Step;
}

static void AnimFistOrFootRandomPos_Step(struct Sprite *sprite)
{
    if (sprite->sDuration == 0)
    {
        if (sprite->sHitSplatSpriteId != MAX_SPRITES)
        {
            FreeOamMatrix(gSprites[sprite->sHitSplatSpriteId].oam.matrixNum);
            DestroySprite(&gSprites[sprite->sHitSplatSpriteId]);
        }

        DestroyAnimSprite(sprite);
    }
    else
    {
        sprite->sDuration--;
    }
}

#undef sDuration
#undef sHitSplatSpriteId

static void AnimCrossChopHand(struct Sprite *sprite)
{
    CMD_ARGS(x, y, flipped);

    InitSpritePosToAnimTarget(sprite, TRUE);
    sprite->sTransl_Duration = 30;

    if (cmd->flipped == 0)
    {
        sprite->sTransl_DestX = sprite->x - 20;
    }
    else
    {
        sprite->sTransl_DestX = sprite->x + 20;
        sprite->hFlip = 1;
    }

    sprite->sTransl_DestY = sprite->y - 20;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, AnimCrossChopHand_Step);
}

#define sTimer data[5]

static void AnimCrossChopHand_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer == 11)
    {
        sprite->sTransl_DestX = sprite->x - sprite->x2;
        sprite->sTransl_DestY = sprite->y - sprite->y2;
        sprite->sTransl_Duration = 8;
        sprite->x += sprite->x2;
        sprite->y += sprite->y2;
        sprite->y2 = 0;
        sprite->x2 = 0;

        sprite->callback = StartAnimLinearTranslation;
        StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    }
}

#undef sTimer

#define sAmplitude  data[5]
#define sAngleSpeed data[6]
#define sAngle      data[7] // 8 bits of fraction

// Rolling Kick / Low Kick
static void AnimSlidingKick(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, duration, angleSpeed, amplitude);

    // Flip the offset when attacking an ally on the left
    if (BATTLE_PARTNER(gBattleAnimAttacker) == gBattleAnimTarget)
    {
        u8 position = GetBattlerPosition(gBattleAnimTarget);
        if (position == B_POSITION_PLAYER_LEFT || position == B_POSITION_OPPONENT_LEFT)
            cmd->x *= -1;
    }
    InitSpritePosToAnimTarget(sprite, TRUE);
    if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
        cmd->targetX = -cmd->targetX;
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = sprite->x + cmd->targetX;
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = sprite->y;
    InitAnimLinearTranslation(sprite);
    sprite->sAmplitude = cmd->amplitude;
    sprite->sAngleSpeed = cmd->angleSpeed;
    sprite->sAngle = 0;
    sprite->callback = AnimSlidingKick_Step;
}

static void AnimSlidingKick_Step(struct Sprite *sprite)
{
    if (!AnimTranslateLinear(sprite))
    {
        sprite->y2 += Sin(sprite->sAngle >> 8, sprite->sAmplitude);
        sprite->sAngle += sprite->sAngleSpeed;
    }
    else
    {
        DestroyAnimSprite(sprite);
    }
}

#undef sAmplitude
#undef sAngleSpeed
#undef sAngle

// Animates the spinning, shrinking kick or punch, which then
// reappears at full size. Used by moves such as MOVE_MEGA_PUNCH and MOVE_MEGA_KICK.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: anim num
// arg 3: spin duration
static void AnimSpinningKickOrPunch(struct Sprite *sprite)
{
    CMD_ARGS(x, y, animation, spinDuration);

    InitSpritePosToAnimTarget(sprite, TRUE);
    StartSpriteAnim(sprite, cmd->animation);
    sprite->sWait_Duration = cmd->spinDuration;

    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, AnimSpinningKickOrPunchFinish);
}

static void AnimSpinningKickOrPunchFinish(struct Sprite *sprite)
{
    StartSpriteAffineAnim(sprite, 0);
    sprite->affineAnimPaused = 1;
    sprite->sWait_Duration = 20;

    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sDelay data[0]

// Animates MOVE_STOMP's foot that slides downward.
// arg 0: initial x pixel offset
// arg 1: initial y pixel offset
// arg 2: initial wait duration
static void AnimStompFoot(struct Sprite *sprite)
{
    CMD_ARGS(x, y, delay);

    InitSpritePosToAnimTarget(sprite, TRUE);
    sprite->sDelay = cmd->delay;

    sprite->callback = AnimStompFoot_Step;
}

static void AnimStompFoot_Step(struct Sprite *sprite)
{
    if (--sprite->sDelay == -1)
    {
        sprite->sTransl_Duration = 6;
        sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);

        sprite->callback = StartAnimLinearTranslation;
        StoreSpriteCallbackInData6(sprite, AnimStompFoot_End);
    }
}

#undef sDelay

static void AnimStompFoot_End(struct Sprite *sprite)
{
    sprite->sWait_Duration = 15;

    sprite->callback = WaitAnimForDuration;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sInitialized data[0]
#define sSpeedX      data[1]
#define sAmplitude   data[2]
#define sAngle       data[3]
#define sX           data[4] // 8 bits of fraction

static void AnimDizzyPunchDuck(struct Sprite *sprite)
{
    CMD_ARGS(x, y, speedX, amplitude);

    if (sprite->sInitialized == 0)
    {
        InitSpritePosToAnimTarget(sprite, TRUE);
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

#define sState         data[0]
#define sTimer         data[1]
#define sShakeDuration data[2]
#define sShakeCount    data[3]

// The wall that appears when Brick Break is going to shatter the target's defensive wall
static void AnimBrickBreakWall(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, x, y, delay, shakeDuration);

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

    sprite->x += cmd->x;
    sprite->y += cmd->y;

    sprite->sState = 0;
    sprite->sTimer = cmd->delay;
    sprite->sShakeDuration = cmd->shakeDuration;
    sprite->sShakeCount = 0;
    sprite->callback = AnimBrickBreakWall_Step;
}

static void AnimBrickBreakWall_Step(struct Sprite *sprite)
{
    switch (sprite->sState)
    {
    case 0:
        if (--sprite->sTimer == 0)
        {
            if (sprite->sShakeDuration == 0)
                DestroyAnimSprite(sprite);
            else
                sprite->sState++;
        }
        break;
    case 1:
        if (++sprite->sTimer > 1)
        {
            sprite->sTimer = 0;
            sprite->sShakeCount++;
            if (sprite->sShakeCount & 1)
                sprite->x2 = 2;
            else
                sprite->x2 = -2;
        }

        if (--sprite->sShakeDuration == 0)
            DestroyAnimSprite(sprite);
        break;
    }
}

#undef sState
#undef sTimer
#undef sShakeDuration
#undef sShakeCount

#define sTimer  data[0]
#define sSpeedX data[6]
#define sSpeedY data[7]

// Piece of shattered defensive wall flies off. Used by Brick Break when the target has a defensive wall
static void AnimBrickBreakWallShard(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo, corner, x, y);

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y) + cmd->y;
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X) + cmd->x;
        sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y) + cmd->y;
    }

    sprite->oam.tileNum += cmd->corner * 16;
    sprite->sTimer = 0;

    switch (cmd->corner)
    {
    case 0:
        sprite->sSpeedX = -3;
        sprite->sSpeedY = -3;
        break;
    case 1:
        sprite->sSpeedX = 3;
        sprite->sSpeedY = -3;
        break;
    case 2:
        sprite->sSpeedX = -3;
        sprite->sSpeedY = 3;
        break;
    case 3:
        sprite->sSpeedX = 3;
        sprite->sSpeedY = 3;
        break;
    default:
        DestroyAnimSprite(sprite);
        return;
    }

    sprite->callback = AnimBrickBreakWallShard_Step;
}

static void AnimBrickBreakWallShard_Step(struct Sprite *sprite)
{
    sprite->x += sprite->sSpeedX;
    sprite->y += sprite->sSpeedY;

    if (++sprite->sTimer > 40)
        DestroyAnimSprite(sprite);
}

#undef sTimer
#undef sSpeedX
#undef sSpeedY

#define sTimer         data[0]
#define sTargetBattler data[7]

static void AnimSuperpowerOrb(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo);

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        sprite->x = GetBattlerSpriteCoord(gBattlerAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattlerAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimAttacker);
        sprite->sTargetBattler = gBattleAnimTarget;
    }
    else
    {
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimTarget);
        sprite->sTargetBattler = gBattleAnimAttacker;
    }

    sprite->sTimer = 0;
    sprite->data[1] = 12;
    sprite->data[2] = 8;
    sprite->callback = AnimSuperpowerOrb_Step;
}

static void AnimSuperpowerOrb_Step(struct Sprite *sprite)
{
    if (++sprite->sTimer == 180)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);

        sprite->sTransl_Duration = 16;
        sprite->sTransl_InitX = sprite->x;
        sprite->sTransl_DestX = GetBattlerSpriteCoord(sprite->sTargetBattler, BATTLER_COORD_X_2);
        sprite->sTransl_InitY = sprite->y;
        sprite->sTransl_DestY = GetBattlerSpriteCoord(sprite->sTargetBattler, BATTLER_COORD_Y_PIC_OFFSET);

        InitAnimLinearTranslation(sprite);
        StoreSpriteCallbackInData6(sprite, DestroySpriteAndMatrix);
        sprite->callback = AnimTranslateLinear_WithFollowup;
    }
}

#undef sTimer
#undef sTargetBattler

#define sDuration  data[0]
#define sSpeedX    data[0]
#define sSpeedY    data[1]
#define sX         data[2] // 4 bits of fraction
#define sY         data[3] // 4 bits of fraction
#define sRiseYLo   data[4]
#define sRiseYHi   data[5] // Together with sRiseYLo, 8 bits of fraction
#define sRiseSpeed data[6]

// Floating rock that flies off to hit the target. Used by Superpower
static void AnimSuperpowerRock(struct Sprite *sprite)
{
    CMD_ARGS(x, riseSpeed, tileOffset, duration);

    sprite->x = cmd->x;
    sprite->y = 120;

    sprite->sDuration = cmd->duration;
    StoreWordInVars(&sprite->sRiseYLo, &sprite->sRiseYHi, sprite->y << 8);

    sprite->sRiseSpeed = cmd->riseSpeed;
    sprite->oam.tileNum += cmd->tileOffset * 4;

    sprite->callback = AnimSuperpowerRock_Step1;
}

static void AnimSuperpowerRock_Step1(struct Sprite *sprite)
{
    if (sprite->sDuration != 0)
    {
        s32 y;

        y = LoadWordFromVars(sprite->sRiseYLo, sprite->sRiseYHi);
        y -= sprite->sRiseSpeed;
        StoreWordInVars(&sprite->sRiseYLo, &sprite->sRiseYHi, y);
        sprite->y = y >> 8;
        if (sprite->y < -8)
        {
            DestroyAnimSprite(sprite);
            return;
        }
        sprite->sDuration--;
    }
    else
    {
        s16 attackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
        s16 attackerY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        s16 targetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
        s16 targetY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);

        sprite->sSpeedX = targetX - attackerX;
        sprite->sSpeedY = targetY - attackerY;
        sprite->sX = sprite->x << 4;
        sprite->sY = sprite->y << 4;
        sprite->callback = AnimSuperpowerRock_Step2;
    }
}

static void AnimSuperpowerRock_Step2(struct Sprite *sprite)
{
    u16 edgeX;

    sprite->sX += sprite->sDuration;
    sprite->sY += sprite->sSpeedY;
    sprite->x = sprite->sX >> 4;
    sprite->y = sprite->sY >> 4;

    edgeX = sprite->x + 8;
    if (edgeX > 256 || sprite->y < -8 || sprite->y > 120)
        DestroyAnimSprite(sprite);
}

#undef sDuration
#undef sSpeedX
#undef sSpeedY
#undef sX
#undef sY
#undef sRiseYLo
#undef sRiseYHi
#undef sRiseSpeed

static void AnimSuperpowerFireball(struct Sprite *sprite)
{
    CMD_ARGS(relativeTo);

    u8 battler;

    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        sprite->x = GetBattlerSpriteCoord(gBattlerAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord(gBattlerAttacker, BATTLER_COORD_Y_PIC_OFFSET);
        battler = gBattleAnimTarget;
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimAttacker);
    }
    else
    {
        battler = gBattleAnimAttacker;
        sprite->oam.priority = GetBattlerSpriteBGPriority(gBattleAnimTarget);
    }

    if (IsContest())
        sprite->oam.matrixNum |= ST_OAM_HFLIP;
    else if (GetBattlerSide(battler) == B_SIDE_PLAYER)
        sprite->oam.matrixNum |= (ST_OAM_HFLIP | ST_OAM_VFLIP);

    sprite->sTransl_Duration = 16;
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2);
    sprite->sTransl_InitY = sprite->y;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET);

    InitAnimLinearTranslation(sprite);
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
    sprite->callback = AnimTranslateLinear_WithFollowup;
}

#define sHitTimer               data[0]
#define sHitAnimNum             data[1]
#define sHitXOffset             data[2]
#define sHitYOffset             data[3]
#define sHitDuration            data[4]

static void AnimArmThrustHit_Step(struct Sprite *sprite)
{
    if (sprite->sHitTimer == sprite->sHitDuration)
        DestroyAnimSprite(sprite);

    sprite->sHitTimer++;
}

// Args 0 and 1 are the hit offsets, arg 2 is its duration, and arg 3 is its animation.
static void AnimArmThrustHit(struct Sprite *sprite)
{
    CMD_ARGS(x, y, duration, animation);

    u8 turn;

    sprite->x = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->sHitAnimNum = cmd->animation;
    sprite->sHitXOffset = cmd->x;
    sprite->sHitYOffset = cmd->y;
    sprite->sHitDuration = cmd->duration;

    turn = gAnimMoveTurn;
    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
        turn++;

    if (turn & 1)
    {
        sprite->sHitXOffset = -sprite->sHitXOffset;
        sprite->sHitAnimNum++;
    }

    StartSpriteAnim(sprite, sprite->sHitAnimNum);
    sprite->x2 = sprite->sHitXOffset;
    sprite->y2 = sprite->sHitYOffset;
    sprite->callback = AnimArmThrustHit_Step;
}

#undef sHitTimer
#undef sHitAnimNum
#undef sHitXOffset
#undef sHitYOffset
#undef sHitDuration

static void AnimRevengeScratch(struct Sprite *sprite)
{
    CMD_ARGS(x, y, relativeTo);

    if (cmd->relativeTo == ANIM_ATTACKER)
        InitSpritePosToAnimAttacker(sprite, FALSE);
    else
        InitSpritePosToAnimTarget(sprite, FALSE);

    if (IsContest())
    {
        StartSpriteAnim(sprite, 2);
    }
    else if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
    {
        StartSpriteAnim(sprite, 1);
    }

    sprite->callback = RunStoredCallbackWhenAnimEnds;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

#define sTimer data[0]
#define sAngle data[1]

// Fist shrinks toward target and shakes
static void AnimFocusPunchFist(struct Sprite *sprite)
{
    if (sprite->affineAnimEnded)
    {
        sprite->sAngle = (sprite->sAngle + 40) & 0xFF;
        sprite->x2 = Sin(sprite->sAngle, 2);
        if (++sprite->sTimer > 40)
            DestroyAnimSprite(sprite);
    }
}

#undef sTimer
#undef sAngle

#define tState   data[0]
#define tDelay   data[8]
#define tScrollX data[9]
#define tScrollY data[10]

void AnimTask_MoveSkyUppercutBg(u8 taskId)
{
    CMD_ARGS(delay);

    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        UpdateAnimBg3ScreenSize(FALSE);
        task->tDelay = cmd->delay;
        task->tState++;
        break;
    case 1:
        if (--task->tDelay == -1)
            task->tState++;
        break;
    case 2:
    default:
        task->tScrollX += 1280;
        break;
    }

    task->tScrollY += 2816;

    if (GetBattlerSide(gBattleAnimTarget) == B_SIDE_PLAYER)
        gBattle_BG3_X += task->tScrollX >> 8;
    else
        gBattle_BG3_X -= task->tScrollX >> 8;

    gBattle_BG3_Y += task->tScrollY >> 8;
    task->tScrollX &= 0xFF;
    task->tScrollY &= 0xFF;

    if (gBattleAnimArgs[7] == -1)
    {
        gBattle_BG3_X = 0;
        gBattle_BG3_Y = 0;
        UpdateAnimBg3ScreenSize(TRUE);
        DestroyAnimVisualTask(taskId);
    }
}

#undef tState
#undef tDelay
#undef tScrollX
#undef tScrollY
