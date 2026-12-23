#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_anim_internal.h"
#include "bg.h"
#include "contest.h"
#include "data.h"
#include "decompress.h"
#include "dma3.h"
#include "gpu_regs.h"
#include "malloc.h"
#include "palette.h"
#include "pokemon_icon.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"
#include "util.h"
#include "constants/battle_anim.h"

#define IS_DOUBLE_BATTLE() ((gBattleTypeFlags & BATTLE_TYPE_DOUBLE))

extern const struct OamData gOamData_AffineNormal_ObjNormal_64x64;

static void AnimTranslateLinear_WithFollowup_SetCornerVecX(struct Sprite *sprite);
static void AnimFastTranslateLinearWaitEnd(struct Sprite *sprite);
static void AnimThrowProjectile_Step(struct Sprite *sprite);
static u16 GetBattlerYDeltaFromSpriteId(u8 spriteId);
static void AnimTask_BlendPalInAndOutSetup(struct Task *task);
static void AnimTask_AlphaFadeIn_Step(u8 taskId);
static void AnimTask_BlendMonInAndOut_Step(u8 taskId);
static bool8 ShouldRotScaleSpeciesBeFlipped(void);

EWRAM_DATA static union AffineAnimCmd *sAnimTaskAffineAnim = NULL;

static const struct UCoords8 sBattlerCoords[][MAX_BATTLERS_COUNT] =
{
    { // Single battle
        { 72, 80 },
        { 176, 40 },
        { 48, 40 },
        { 112, 80 },
    },
    { // Double battle
        { 32, 80 },
        { 200, 40 },
        { 90, 88 },
        { 152, 32 },
    },
};

// One entry for each of the four Castform forms.
const struct MonCoords gCastformFrontSpriteCoords[NUM_CASTFORM_FORMS] =
{
    [CASTFORM_NORMAL] = { .size = MON_COORDS_SIZE(32, 32), .y_offset = 17 },
    [CASTFORM_FIRE]   = { .size = MON_COORDS_SIZE(48, 48), .y_offset =  9 },
    [CASTFORM_WATER]  = { .size = MON_COORDS_SIZE(32, 48), .y_offset =  9 },
    [CASTFORM_ICE]    = { .size = MON_COORDS_SIZE(64, 48), .y_offset =  8 },
};

static const u8 sCastformElevations[NUM_CASTFORM_FORMS] =
{
    [CASTFORM_NORMAL] = 13,
    [CASTFORM_FIRE]   = 14,
    [CASTFORM_WATER]  = 13,
    [CASTFORM_ICE]    = 13,
};

// Y position of the backsprite for each of the four Castform forms.
static const u8 sCastformBackSpriteYCoords[NUM_CASTFORM_FORMS] =
{
    [CASTFORM_NORMAL] = 0,
    [CASTFORM_FIRE]   = 0,
    [CASTFORM_WATER]  = 0,
    [CASTFORM_ICE]    = 0,
};

// Placeholders for Pokémon sprites to be created for a move animation effect (e.g. Role Play / Snatch)
#define TAG_MOVE_EFFECT_MON_1 55125
#define TAG_MOVE_EFFECT_MON_2 55126

static const struct SpriteTemplate sSpriteTemplates_MoveEffectMons[] =
{
    {
        .tileTag = TAG_MOVE_EFFECT_MON_1,
        .paletteTag = TAG_MOVE_EFFECT_MON_1,
        .oam = &gOamData_AffineNormal_ObjNormal_64x64,
        .anims = gDummySpriteAnimTable,
        .images = NULL,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCallbackDummy,
    },
    {
        .tileTag = TAG_MOVE_EFFECT_MON_2,
        .paletteTag = TAG_MOVE_EFFECT_MON_2,
        .oam = &gOamData_AffineNormal_ObjNormal_64x64,
        .anims = gDummySpriteAnimTable,
        .images = NULL,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCallbackDummy,
    }
};

static const struct SpriteSheet sSpriteSheets_MoveEffectMons[] =
{
    { gMiscBlank_Gfx, MON_PIC_SIZE, TAG_MOVE_EFFECT_MON_1, },
    { gMiscBlank_Gfx, MON_PIC_SIZE, TAG_MOVE_EFFECT_MON_2, },
};

u8 GetBattlerSpriteCoord(u8 battler, u8 coordType)
{
    u8 retVal;
    u16 species;
    struct BattleSpriteInfo *spriteInfo;

    if (IsContest())
    {
        if (coordType == BATTLER_COORD_Y_PIC_OFFSET && battler == 3)
            coordType = BATTLER_COORD_Y;
    }

    switch (coordType)
    {
    case BATTLER_COORD_X:
    case BATTLER_COORD_X_2:
        retVal = sBattlerCoords[IS_DOUBLE_BATTLE()][GetBattlerPosition(battler)].x;
        break;
    case BATTLER_COORD_Y:
        retVal = sBattlerCoords[IS_DOUBLE_BATTLE()][GetBattlerPosition(battler)].y;
        break;
    case BATTLER_COORD_Y_PIC_OFFSET:
    case BATTLER_COORD_Y_PIC_OFFSET_DEFAULT:
    default:
        if (IsContest())
        {
            if (gContestResources->moveAnim->hasTargetAnim)
                species = gContestResources->moveAnim->targetSpecies;
            else
                species = gContestResources->moveAnim->species;
        }
        else
        {
            if (GetBattlerSide(battler) != B_SIDE_PLAYER)
            {
                spriteInfo = gBattleSpritesDataPtr->battlerData;
                if (!spriteInfo[battler].transformSpecies)
                    species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
                else
                    species = spriteInfo[battler].transformSpecies;
            }
            else
            {
                spriteInfo = gBattleSpritesDataPtr->battlerData;
                if (!spriteInfo[battler].transformSpecies)
                    species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
                else
                    species = spriteInfo[battler].transformSpecies;
            }
        }
        if (coordType == BATTLER_COORD_Y_PIC_OFFSET)
            retVal = GetBattlerSpriteFinal_Y(battler, species, TRUE);
        else
            retVal = GetBattlerSpriteFinal_Y(battler, species, FALSE);
        break;
    }

    return retVal;
}

u8 GetBattlerYDelta(u8 battler, u16 species)
{
    u16 letter;
    u32 personality;
    struct BattleSpriteInfo *spriteInfo;
    u8 ret;
    u16 coordSpecies;

    if (GetBattlerSide(battler) == B_SIDE_PLAYER || IsContest())
    {
        if (species == SPECIES_UNOWN)
        {
            if (IsContest())
            {
                if (gContestResources->moveAnim->hasTargetAnim)
                    personality = gContestResources->moveAnim->targetPersonality;
                else
                    personality = gContestResources->moveAnim->personality;
            }
            else
            {
                spriteInfo = gBattleSpritesDataPtr->battlerData;
                if (!spriteInfo[battler].transformSpecies)
                    personality = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battler]], MON_DATA_PERSONALITY);
                else
                    personality = gTransformedPersonalities[battler];
            }
            letter = GET_UNOWN_LETTER(personality);
            if (!letter)
                coordSpecies = species;
            else
                coordSpecies = letter + SPECIES_UNOWN_B - 1;
            ret = gMonBackPicCoords[coordSpecies].y_offset;
        }
        else if (species == SPECIES_CASTFORM)
        {
            ret = sCastformBackSpriteYCoords[gBattleMonForms[battler]];
        }
        else if (species > NUM_SPECIES)
        {
            ret = gMonBackPicCoords[0].y_offset;
        }
        else
        {
            ret = gMonBackPicCoords[species].y_offset;
        }
    }
    else
    {
        if (species == SPECIES_UNOWN)
        {
            spriteInfo = gBattleSpritesDataPtr->battlerData;
            if (!spriteInfo[battler].transformSpecies)
                personality = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_PERSONALITY);
            else
                personality = gTransformedPersonalities[battler];
            letter = GET_UNOWN_LETTER(personality);
            if (!letter)
                coordSpecies = species;
            else
                coordSpecies = letter + SPECIES_UNOWN_B - 1;
            ret = gMonFrontPicCoords[coordSpecies].y_offset;
        }
        else if (species == SPECIES_CASTFORM)
        {
            ret = gCastformFrontSpriteCoords[gBattleMonForms[battler]].y_offset;
        }
        else if (species > NUM_SPECIES)
        {
            ret = gMonFrontPicCoords[0].y_offset;
        }
        else
        {
            ret = gMonFrontPicCoords[species].y_offset;
        }
    }
    return ret;
}

u8 GetBattlerElevation(u8 battler, u16 species)
{
    u8 ret = 0;
    if (GetBattlerSide(battler) == B_SIDE_OPPONENT)
    {
        if (!IsContest())
        {
            if (species == SPECIES_CASTFORM)
                ret = sCastformElevations[gBattleMonForms[battler]];
            else if (species > NUM_SPECIES)
                ret = gEnemyMonElevation[0];
            else
                ret = gEnemyMonElevation[species];
        }
    }
    return ret;
}

u8 GetBattlerSpriteFinal_Y(u8 battler, u16 species, bool8 a3)
{
    u16 offset;
    u8 y;

    if (GetBattlerSide(battler) == B_SIDE_PLAYER || IsContest())
    {
        offset = GetBattlerYDelta(battler, species);
    }
    else
    {
        offset = GetBattlerYDelta(battler, species);
        offset -= GetBattlerElevation(battler, species);
    }
    y = offset + sBattlerCoords[IS_DOUBLE_BATTLE()][GetBattlerPosition(battler)].y;
    if (a3)
    {
        if (GetBattlerSide(battler) == B_SIDE_PLAYER)
            y += 8;
        if (y > DISPLAY_HEIGHT - MON_PIC_HEIGHT + 8)
            y = DISPLAY_HEIGHT - MON_PIC_HEIGHT + 8;
    }
    return y;
}

u8 GetBattlerSpriteCoord2(u8 battler, u8 coordType)
{
    u16 species;

    if (coordType == BATTLER_COORD_Y_PIC_OFFSET || coordType == BATTLER_COORD_Y_PIC_OFFSET_DEFAULT)
    {
        if (IsContest())
        {
            if (gContestResources->moveAnim->hasTargetAnim)
                species = gContestResources->moveAnim->targetSpecies;
            else
                species = gContestResources->moveAnim->species;
        }
        else if (!gBattleSpritesDataPtr->battlerData[battler].transformSpecies)
        {
            species = gAnimBattlerSpecies[battler];
        }
        else
        {
            species = gBattleSpritesDataPtr->battlerData[battler].transformSpecies;
        }
        if (coordType == BATTLER_COORD_Y_PIC_OFFSET)
            return GetBattlerSpriteFinal_Y(battler, species, TRUE);
        else
            return GetBattlerSpriteFinal_Y(battler, species, FALSE);
    }
    else
    {
        return GetBattlerSpriteCoord(battler, coordType);
    }
}

u8 GetBattlerSpriteDefault_Y(u8 battler)
{
    return GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET_DEFAULT);
}

u8 GetSubstituteSpriteDefault_Y(u8 battler)
{
    u16 y;
    if (GetBattlerSide(battler) != B_SIDE_PLAYER)
        y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y) + 16;
    else
        y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y) + 17;
    return y;
}

u8 GetBattlerYCoordWithElevation(u8 battler)
{
    u16 species;
    u8 y;
    struct BattleSpriteInfo *spriteInfo;

    y = GetBattlerSpriteCoord(battler, BATTLER_COORD_Y);
    if (!IsContest())
    {
        if (GetBattlerSide(battler) != B_SIDE_PLAYER)
        {
            spriteInfo = gBattleSpritesDataPtr->battlerData;
            if (!spriteInfo[battler].transformSpecies)
                species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
            else
                species = spriteInfo[battler].transformSpecies;
        }
        else
        {
            spriteInfo = gBattleSpritesDataPtr->battlerData;
            if (!spriteInfo[battler].transformSpecies)
                species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
            else
                species = spriteInfo[battler].transformSpecies;
        }
        if (GetBattlerSide(battler) != B_SIDE_PLAYER)
            y -= GetBattlerElevation(battler, species);
    }
    return y;
}

u8 GetAnimBattlerSpriteId(u8 animBattler)
{
    u8 spriteId;

    if (animBattler == ANIM_ATTACKER)
    {
        if (!IsBattlerSpritePresent(gBattleAnimAttacker))
            spriteId = SPRITE_NONE;
        else
            spriteId = gBattlerSpriteIds[gBattleAnimAttacker];
    }
    else if (animBattler == ANIM_TARGET)
    {
        if (!IsBattlerSpritePresent(gBattleAnimTarget))
            spriteId = SPRITE_NONE;
        else
            spriteId = gBattlerSpriteIds[gBattleAnimTarget];
    }
    else if (animBattler == ANIM_ATK_PARTNER)
    {
        if (!IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
            spriteId = SPRITE_NONE;
        else
            spriteId = gBattlerSpriteIds[BATTLE_PARTNER(gBattleAnimAttacker)];
    }
    else
    {
        if (!IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimTarget)))
            spriteId = SPRITE_NONE;
        else
            spriteId = gBattlerSpriteIds[BATTLE_PARTNER(gBattleAnimTarget)];
    }
    return spriteId;
}

void StoreSpriteCallbackInData6(struct Sprite *sprite, void (*callback)(struct Sprite *))
{
    sprite->data[6] = (u32)(callback) & 0xffff;
    sprite->data[7] = (u32)(callback) >> 16;
}

void SetCallbackToStoredInData6(struct Sprite *sprite)
{
    u32 callback = (u16)sprite->data[6] | ((u32)sprite->data[7] << 16);
    sprite->callback = (void (*)(struct Sprite *))callback;
}

void TranslateSpriteInCircle(struct Sprite *sprite)
{
    if (sprite->sCircle_Duration)
    {
        sprite->x2 = Sin(sprite->sCircle_Pos, sprite->sCircle_Amplitude);
        sprite->y2 = Cos(sprite->sCircle_Pos, sprite->sCircle_Amplitude);
        sprite->sCircle_Pos += sprite->sCircle_Speed;
        if (sprite->sCircle_Pos >= 0x100)
            sprite->sCircle_Pos -= 0x100;
        else if (sprite->sCircle_Pos < 0)
            sprite->sCircle_Pos += 0x100;
        sprite->sCircle_Duration--;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

void TranslateSpriteInGrowingCircle(struct Sprite *sprite)
{
    if (sprite->sCircle_Duration)
    {
        sprite->x2 = Sin(sprite->sCircle_Pos, (sprite->sCircle_AmplitudeChange >> 8) + sprite->sCircle_Amplitude);
        sprite->y2 = Cos(sprite->sCircle_Pos, (sprite->sCircle_AmplitudeChange >> 8) + sprite->sCircle_Amplitude);
        sprite->sCircle_Pos += sprite->sCircle_Speed;
        sprite->sCircle_AmplitudeChange += sprite->sCircle_AmplitudeSpeed;
        if (sprite->sCircle_Pos >= 0x100)
            sprite->sCircle_Pos -= 0x100;
        else if (sprite->sCircle_Pos < 0)
            sprite->sCircle_Pos += 0x100;
        sprite->sCircle_Duration--;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

// Exact shape depends on arguments. Can move in a figure-8-like pattern, or circular, etc.
static void UNUSED TranslateSpriteInLissajousCurve(struct Sprite *sprite)
{
    if (sprite->sCircle_Duration)
    {
        sprite->x2 = Sin(sprite->sCircle_Pos, sprite->sCircle_Amplitude);
        sprite->y2 = Cos(sprite->sCircle_PosY, sprite->sCircle_Amplitude);
        sprite->sCircle_Pos += sprite->sCircle_Speed;
        sprite->sCircle_PosY += sprite->sCircle_SpeedY;

        if (sprite->sCircle_Pos >= 0x100)
            sprite->sCircle_Pos -= 0x100;
        else if (sprite->sCircle_Pos < 0)
            sprite->sCircle_Pos += 0x100;

        if (sprite->sCircle_PosY >= 0x100)
            sprite->sCircle_PosY -= 0x100;
        else if (sprite->sCircle_PosY < 0)
            sprite->sCircle_PosY += 0x100;

        sprite->sCircle_Duration--;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

void TranslateSpriteInEllipse(struct Sprite *sprite)
{
    if (sprite->sCircle_Duration)
    {
        sprite->x2 = Sin(sprite->sCircle_Pos, sprite->sCircle_Amplitude);
        sprite->y2 = Cos(sprite->sCircle_Pos, sprite->sCircle_AmplitudeY);
        sprite->sCircle_Pos += sprite->sCircle_Speed;
        if (sprite->sCircle_Pos >= 0x100)
            sprite->sCircle_Pos -= 0x100;
        else if (sprite->sCircle_Pos < 0)
            sprite->sCircle_Pos += 0x100;
        sprite->sCircle_Duration--;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

// Simply waits until the sprite's data[0] hits zero.
// This is used to let sprite anims or affine anims to run for a designated
// duration.
void WaitAnimForDuration(struct Sprite *sprite)
{
    if (sprite->sWait_Duration > 0)
        sprite->sWait_Duration--;
    else
        SetCallbackToStoredInData6(sprite);
}

// Functionally unused
static void AnimPosToTranslateLinear(struct Sprite *sprite)
{
    ConvertPosDataToTranslateLinearData(sprite);
    sprite->callback = TranslateSpriteLinear;
    sprite->callback(sprite);
}

void ConvertPosDataToTranslateLinearData(struct Sprite *sprite)
{
    s16 xSpeed;

    if (sprite->sTransl_InitX > sprite->sTransl_DestX)
        sprite->sLinear_StepX = -sprite->sLinear_StepX;
    xSpeed = sprite->sLinear_StepX;
    sprite->sLinear_Steps = abs((sprite->sTransl_DestX - sprite->sTransl_InitX) / xSpeed);
    sprite->sLinear_SpeedY = (sprite->sTransl_DestY - sprite->sTransl_InitY) / sprite->sLinear_Steps;
    sprite->sLinear_SpeedX = xSpeed;
}

void TranslateSpriteLinear(struct Sprite *sprite)
{
    if (sprite->sLinear_Steps > 0)
    {
        sprite->sLinear_Steps--;
        sprite->x2 += sprite->sLinear_SpeedX;
        sprite->y2 += sprite->sLinear_SpeedY;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

void TranslateSpriteLinearFixedPoint(struct Sprite *sprite)
{
    if (sprite->sLinear_Steps > 0)
    {
        sprite->sLinear_Steps--;
        sprite->sLinear_X += sprite->sLinear_SpeedX;
        sprite->sLinear_Y += sprite->sLinear_SpeedY;
        sprite->x2 = sprite->sLinear_X >> 8;
        sprite->y2 = sprite->sLinear_Y >> 8;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

static void TranslateSpriteLinearFixedPointIconFrame(struct Sprite *sprite)
{
    if (sprite->sLinear_Steps > 0)
    {
        sprite->sLinear_Steps--;
        sprite->sLinear_X += sprite->sLinear_SpeedX;
        sprite->sLinear_Y += sprite->sLinear_SpeedY;
        sprite->x2 = sprite->sLinear_X >> 8;
        sprite->y2 = sprite->sLinear_Y >> 8;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }

    UpdateMonIconFrame(sprite);
}

static void UNUSED TranslateSpriteToBattleTargetPos(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x + sprite->x2;
    sprite->sTransl_InitY = sprite->y + sprite->y2;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->callback = AnimPosToTranslateLinear;
}

// Same as TranslateSpriteLinear but takes an id to specify which sprite to move
void TranslateSpriteLinearById(struct Sprite *sprite)
{
    if (sprite->sLinear_Steps > 0)
    {
        sprite->sLinear_Steps--;
        gSprites[sprite->sLinear_SpriteId].x2 += sprite->sLinear_SpeedX;
        gSprites[sprite->sLinear_SpriteId].y2 += sprite->sLinear_SpeedY;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

void TranslateSpriteLinearByIdFixedPoint(struct Sprite *sprite)
{
    if (sprite->sLinear_Steps > 0)
    {
        sprite->sLinear_Steps--;
        sprite->sLinear_X += sprite->sLinear_SpeedX;
        sprite->sLinear_Y += sprite->sLinear_SpeedY;
        gSprites[sprite->sLinear_FixedPointSpriteId].x2 = sprite->sLinear_X >> 8;
        gSprites[sprite->sLinear_FixedPointSpriteId].y2 = sprite->sLinear_Y >> 8;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

void TranslateSpriteLinearAndFlicker(struct Sprite *sprite)
{
    if (sprite->sFlicker_Steps > 0)
    {
        sprite->sFlicker_Steps--;
        sprite->x2 = sprite->sFlicker_X >> 8;
        sprite->sFlicker_X += sprite->sFlicker_SpeedX;
        sprite->y2 = sprite->sFlicker_Y >> 8;
        sprite->sFlicker_Y += sprite->sFlicker_SpeedY;
        if (sprite->sFlicker_Steps % sprite->sFlicker_Interval == 0 && sprite->sFlicker_Interval)
            sprite->invisible ^= 1;
    }
    else
    {
        SetCallbackToStoredInData6(sprite);
    }
}

void DestroySpriteAndMatrix(struct Sprite *sprite)
{
    FreeSpriteOamMatrix(sprite);
    DestroyAnimSprite(sprite);
}

static void UNUSED TranslateSpriteToBattleAttackerPos(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x + sprite->x2;
    sprite->sTransl_InitY = sprite->y + sprite->y2;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    sprite->callback = AnimPosToTranslateLinear;
}

static void UNUSED EndUnkPaletteAnim(struct Sprite *sprite)
{
    PaletteStruct_ResetById(sprite->data[5]);
    DestroySpriteAndMatrix(sprite);
}

void RunStoredCallbackWhenAffineAnimEnds(struct Sprite *sprite)
{
    if (sprite->affineAnimEnded)
        SetCallbackToStoredInData6(sprite);
}

void RunStoredCallbackWhenAnimEnds(struct Sprite *sprite)
{
    if (sprite->animEnded)
        SetCallbackToStoredInData6(sprite);
}

void DestroyAnimSpriteAndDisableBlend(struct Sprite *sprite)
{
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    DestroyAnimSprite(sprite);
}

void DestroyAnimVisualTaskAndDisableBlend(u8 taskId)
{
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    DestroyAnimVisualTask(taskId);
}

void SetSpriteCoordsToAnimAttackerCoords(struct Sprite *sprite)
{
    sprite->x = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X_2);
    sprite->y = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
}

// Sets the initial x offset of the anim sprite depending on the horizontal orientation
// of the two involved mons.
void SetAnimSpriteInitialXOffset(struct Sprite *sprite, s16 xOffset)
{
    u16 attackerX = GetBattlerSpriteCoord(gBattleAnimAttacker, BATTLER_COORD_X);
    u16 targetX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X);

    if (attackerX > targetX)
    {
        sprite->x -= xOffset;
    }
    else if (attackerX < targetX)
    {
        sprite->x += xOffset;
    }
    else
    {
        if (GetBattlerSide(gBattleAnimAttacker) != B_SIDE_PLAYER)
            sprite->x -= xOffset;
        else
            sprite->x += xOffset;
    }
}

void InitAnimArcTranslation(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    InitAnimLinearTranslation(sprite);
    sprite->sTransl_ArcSpeed = 0x8000 / sprite->sTransl_Duration;
    sprite->sTransl_ArcPhase = 0;
}

bool8 TranslateAnimHorizontalArc(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
        return TRUE;
    sprite->sTransl_ArcPhase += sprite->sTransl_ArcSpeed;
    sprite->y2 += Sin((u8)(sprite->sTransl_ArcPhase >> 8), sprite->sTransl_ArcAmpl);
    return FALSE;
}

bool8 TranslateAnimVerticalArc(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
        return TRUE;
    sprite->sTransl_ArcPhase += sprite->sTransl_ArcSpeed;
    sprite->x2 += Sin((u8)(sprite->sTransl_ArcPhase >> 8), sprite->sTransl_ArcAmpl);
    return FALSE;
}

void SetSpritePrimaryCoordsFromSecondaryCoords(struct Sprite *sprite)
{
    sprite->x += sprite->x2;
    sprite->y += sprite->y2;
    sprite->x2 = 0;
    sprite->y2 = 0;
}

void InitSpritePosToAnimTarget(struct Sprite *sprite, bool8 respectMonPicOffsets)
{
    CMD_ARGS(x, y);

    // Battle anim sprites are automatically created at the anim target's center, which
    // is why there is no else clause for the "respectMonPicOffsets" check.
    if (!respectMonPicOffsets)
    {
        sprite->x = GetBattlerSpriteCoord2(gBattleAnimTarget, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord2(gBattleAnimTarget, BATTLER_COORD_Y);
    }
    SetAnimSpriteInitialXOffset(sprite, cmd->x);
    sprite->y += cmd->y;
}

void InitSpritePosToAnimAttacker(struct Sprite *sprite, bool8 respectMonPicOffsets)
{
    CMD_ARGS(x, y);

    if (!respectMonPicOffsets)
    {
        sprite->x = GetBattlerSpriteCoord2(gBattleAnimAttacker, BATTLER_COORD_X);
        sprite->y = GetBattlerSpriteCoord2(gBattleAnimAttacker, BATTLER_COORD_Y);
    }
    else
    {
        sprite->x = GetBattlerSpriteCoord2(gBattleAnimAttacker, BATTLER_COORD_X_2);
        sprite->y = GetBattlerSpriteCoord2(gBattleAnimAttacker, BATTLER_COORD_Y_PIC_OFFSET);
    }
    SetAnimSpriteInitialXOffset(sprite, cmd->x);
    sprite->y += cmd->y;
}

u8 GetBattlerSide(u8 battler)
{
    return GET_BATTLER_SIDE2(battler);
}

u8 GetBattlerPosition(u8 battler)
{
    return gBattlerPositions[battler];
}

u8 GetBattlerAtPosition(u8 position)
{
    u8 i;

    for (i = 0; i < gBattlersCount; i++)
    {
        if (gBattlerPositions[i] == position)
            break;
    }
    return i;
}

bool8 IsBattlerSpritePresent(u8 battler)
{
    if (IsContest())
    {
        if (gBattleAnimAttacker == battler)
            return TRUE;
        else if (gBattleAnimTarget == battler)
            return TRUE;
        else
            return FALSE;
    }
    else
    {
        if (gBattlerPositions[battler] == 0xff)
        {
            return FALSE;
        }
        else if (GetBattlerSide(battler) != B_SIDE_PLAYER)
        {
            if (GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_HP) != 0)
                return TRUE;
        }
        else
        {
            if (GetMonData(&gPlayerParty[gBattlerPartyIndexes[battler]], MON_DATA_HP) != 0)
                return TRUE;
        }
    }
    return FALSE;
}

bool8 IsDoubleBattle(void)
{
    return IS_DOUBLE_BATTLE();
}

#define BG_ANIM_PAL_1        8
#define BG_ANIM_PAL_2        9
#define BG_ANIM_PAL_CONTEST 14

void GetBattleAnimBg1Data(struct BattleAnimBgData *out)
{
    if (IsContest())
    {
        out->bgTiles = gBattleAnimBgTileBuffer;
        out->bgTilemap = (u16 *)gBattleAnimBgTilemapBuffer;
        out->paletteId = BG_ANIM_PAL_CONTEST;
        out->bgId = 1;
        out->tilesOffset = 0;
        out->unused = 0;
    }
    else
    {
        out->bgTiles = gBattleAnimBgTileBuffer;
        out->bgTilemap = (u16 *)gBattleAnimBgTilemapBuffer;
        out->paletteId = BG_ANIM_PAL_1;
        out->bgId = 1;
        out->tilesOffset = 0x200;
        out->unused = 0;
    }
}

void GetBattleAnimBgData(struct BattleAnimBgData *out, u32 bgId)
{
    if (IsContest())
    {
        out->bgTiles = gBattleAnimBgTileBuffer;
        out->bgTilemap = (u16 *)gBattleAnimBgTilemapBuffer;
        out->paletteId = BG_ANIM_PAL_CONTEST;
        out->bgId = 1;
        out->tilesOffset = 0;
        out->unused = 0;
    }
    else if (bgId == 1)
    {
        GetBattleAnimBg1Data(out);
    }
    else
    {
        out->bgTiles = gBattleAnimBgTileBuffer;
        out->bgTilemap = (u16 *)gBattleAnimBgTilemapBuffer;
        out->paletteId = BG_ANIM_PAL_2;
        out->bgId = 2;
        out->tilesOffset = 0x300;
        out->unused = 0;
    }
}

void GetBgDataForTransform(struct BattleAnimBgData *out, u8 battler)
{
    out->bgTiles = gBattleAnimBgTileBuffer;
    out->bgTilemap = (u16 *)gBattleAnimBgTilemapBuffer;
    if (IsContest())
    {
        out->paletteId = BG_ANIM_PAL_CONTEST;
        out->bgId = 1;
        out->tilesOffset = 0;
        out->unused = 0;
    }
    else if (GetBattlerSpriteBGPriorityRank(gBattleAnimAttacker) == 1)
    {
        out->paletteId = BG_ANIM_PAL_1;
        out->bgId = 1;
        out->tilesOffset = 0x200;
        out->unused = 0;
    }
    else
    {
        out->paletteId = BG_ANIM_PAL_2;
        out->bgId = 2;
        out->tilesOffset = 0x300;
        out->unused = 0;
    }
}

void ClearBattleAnimBg(u32 bgId)
{
    struct BattleAnimBgData bgAnimData;

    GetBattleAnimBgData(&bgAnimData, bgId);
    CpuFill32(0, bgAnimData.bgTiles, 0x2000);
    LoadBgTiles(bgAnimData.bgId, bgAnimData.bgTiles, 0x2000, bgAnimData.tilesOffset);
    FillBgTilemapBufferRect(bgAnimData.bgId, 0, 0, 0, 32, 64, 17);
    CopyBgTilemapBufferToVram(bgAnimData.bgId);
}

void AnimLoadCompressedBgGfx(u32 bgId, const u32 *src, u32 tilesOffset)
{
    CpuFill32(0, gBattleAnimBgTileBuffer, 0x2000);
    LZDecompressWram(src, gBattleAnimBgTileBuffer);
    LoadBgTiles(bgId, gBattleAnimBgTileBuffer, 0x2000, tilesOffset);
}

static void InitAnimBgTilemapBuffer(u32 bgId, const void *src)
{
    FillBgTilemapBufferRect(bgId, 0, 0, 0, 32, 64, 17);
    CopyToBgTilemapBuffer(bgId, src, 0, 0);
}

void AnimLoadCompressedBgTilemap(u32 bgId, const void *src)
{
    InitAnimBgTilemapBuffer(bgId, src);
    CopyBgTilemapBufferToVram(bgId);
}

void AnimLoadCompressedBgTilemapHandleContest(struct BattleAnimBgData *data, const void *src, bool32 largeScreen)
{
    InitAnimBgTilemapBuffer(data->bgId, src);
    if (IsContest() == TRUE)
        RelocateBattleBgPal(data->paletteId, data->bgTilemap, 0, largeScreen);
    CopyBgTilemapBufferToVram(data->bgId);
}

u8 GetBattleBgPaletteNum(void)
{
    if (IsContest())
        return 1;
    else
        return 2;
}

void UpdateAnimBg3ScreenSize(bool8 largeScreenSize)
{
    if (!largeScreenSize)
    {
        SetAnimBgAttribute(3, BG_ANIM_SCREEN_SIZE, 0);
        SetAnimBgAttribute(3, BG_ANIM_AREA_OVERFLOW_MODE, 1);
    }
    else if (IsContest())
    {
        SetAnimBgAttribute(3, BG_ANIM_SCREEN_SIZE, 0);
        SetAnimBgAttribute(3, BG_ANIM_AREA_OVERFLOW_MODE, 1);
    }
    else
    {
        SetAnimBgAttribute(3, BG_ANIM_SCREEN_SIZE, 1);
        SetAnimBgAttribute(3, BG_ANIM_AREA_OVERFLOW_MODE, 0);
    }
}

void Trade_MoveSelectedMonToTarget(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    InitSpriteDataForLinearTranslation(sprite);
    sprite->callback = TranslateSpriteLinearFixedPointIconFrame;
    sprite->callback(sprite);
}

void InitSpriteDataForLinearTranslation(struct Sprite *sprite)
{
    s16 x = (sprite->sTransl_DestX - sprite->sTransl_InitX) << 8;
    s16 y = (sprite->sTransl_DestY - sprite->sTransl_InitY) << 8;
    sprite->sTransl_InitX = x / sprite->sTransl_Duration;
    sprite->sTransl_DestX = y / sprite->sTransl_Duration;
    sprite->sTransl_InitY = sprite->sTransl_DestY = 0;
}

void InitAnimLinearTranslation(struct Sprite *sprite)
{
    s32 x = sprite->sTransl_DestX - sprite->sTransl_InitX;
    s32 y = sprite->sTransl_DestY - sprite->sTransl_InitY;
    bool8 movingLeft = x < 0;
    bool8 movingUp = y < 0;
    u16 xDelta = abs(x) << 8;
    u16 yDelta = abs(y) << 8;

    xDelta = xDelta / sprite->sTransl_Duration;
    yDelta = yDelta / sprite->sTransl_Duration;

    if (movingLeft)
        xDelta |= 1;
    else
        xDelta &= ~1;

    if (movingUp)
        yDelta |= 1;
    else
        yDelta &= ~1;

    sprite->sTransl_StepX = xDelta;
    sprite->sTransl_StepY = yDelta;
    sprite->sTransl_X = sprite->sTransl_Y = 0;
}

void StartAnimLinearTranslation(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    InitAnimLinearTranslation(sprite);
    sprite->callback = AnimTranslateLinear_WithFollowup;
    sprite->callback(sprite);
}

static void UNUSED StartAnimLinearTranslation_SetCornerVecX(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    InitAnimLinearTranslation(sprite);
    sprite->callback = AnimTranslateLinear_WithFollowup_SetCornerVecX;
    sprite->callback(sprite);
}

bool8 AnimTranslateLinear(struct Sprite *sprite)
{
    u16 v1, v2, x, y;

    if (!sprite->sTransl_Duration)
        return TRUE;

    v1 = sprite->sTransl_StepX;
    v2 = sprite->sTransl_StepY;
    x = sprite->sTransl_X;
    y = sprite->sTransl_Y;
    x += v1;
    y += v2;

    if (v1 & 1)
        sprite->x2 = -(x >> 8);
    else
        sprite->x2 = x >> 8;

    if (v2 & 1)
        sprite->y2 = -(y >> 8);
    else
        sprite->y2 = y >> 8;

    sprite->sTransl_X = x;
    sprite->sTransl_Y = y;
    sprite->sTransl_Duration--;
    return FALSE;
}

void AnimTranslateLinear_WithFollowup(struct Sprite *sprite)
{
    if (AnimTranslateLinear(sprite))
        SetCallbackToStoredInData6(sprite);
}

// Functionally unused
static void AnimTranslateLinear_WithFollowup_SetCornerVecX(struct Sprite *sprite)
{
    AnimSetCenterToCornerVecX(sprite);
    if (AnimTranslateLinear(sprite))
        SetCallbackToStoredInData6(sprite);
}

void InitAnimLinearTranslationWithSpeed(struct Sprite *sprite)
{
    s32 xDistance = abs(sprite->sTransl_DestX - sprite->sTransl_InitX) << 8;
    sprite->sTransl_Duration = xDistance / sprite->sTransl_Speed;
    InitAnimLinearTranslation(sprite);
}

void InitAnimLinearTranslationWithSpeedAndPos(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    InitAnimLinearTranslationWithSpeed(sprite);
    sprite->callback = AnimTranslateLinear_WithFollowup;
    sprite->callback(sprite);
}

static void InitAnimFastLinearTranslation(struct Sprite *sprite)
{
    s32 xDiff = sprite->sTransl_DestX - sprite->sTransl_InitX;
    s32 yDiff = sprite->sTransl_DestY - sprite->sTransl_InitY;
    bool8 x_sign = xDiff < 0;
    bool8 y_sign = yDiff < 0;
    u16 x2 = abs(xDiff) << 4;
    u16 y2 = abs(yDiff) << 4;

    x2 /= sprite->sTransl_Duration;
    y2 /= sprite->sTransl_Duration;

    if (x_sign)
        x2 |= 1;
    else
        x2 &= ~1;

    if (y_sign)
        y2 |= 1;
    else
        y2 &= ~1;

    sprite->sTransl_StepX = x2;
    sprite->sTransl_StepY = y2;
    sprite->sTransl_X = sprite->sTransl_Y = 0;
}

void InitAndRunAnimFastLinearTranslation(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    InitAnimFastLinearTranslation(sprite);
    sprite->callback = AnimFastTranslateLinearWaitEnd;
    sprite->callback(sprite);
}

bool8 AnimFastTranslateLinear(struct Sprite *sprite)
{
    u16 v1, v2, x, y;

    if (!sprite->sTransl_Duration)
        return TRUE;

    v1 = sprite->sTransl_StepX;
    v2 = sprite->sTransl_StepY;
    x = sprite->sTransl_X;
    y = sprite->sTransl_Y;
    x += v1;
    y += v2;

    if (v1 & 1)
        sprite->x2 = -(x >> 4);
    else
        sprite->x2 = x >> 4;

    if (v2 & 1)
        sprite->y2 = -(y >> 4);
    else
        sprite->y2 = y >> 4;

    sprite->sTransl_X = x;
    sprite->sTransl_Y = y;
    sprite->sTransl_Duration--;
    return FALSE;
}

static void AnimFastTranslateLinearWaitEnd(struct Sprite *sprite)
{
    if (AnimFastTranslateLinear(sprite))
        SetCallbackToStoredInData6(sprite);
}

void InitAnimFastLinearTranslationWithSpeed(struct Sprite *sprite)
{
    s32 xDiff = abs(sprite->sTransl_DestX - sprite->sTransl_InitX) << 4;
    sprite->sTransl_Duration = xDiff / sprite->sTransl_Speed;
    InitAnimFastLinearTranslation(sprite);
}

void InitAnimFastLinearTranslationWithSpeedAndPos(struct Sprite *sprite)
{
    sprite->sTransl_InitX = sprite->x;
    sprite->sTransl_InitY = sprite->y;
    InitAnimFastLinearTranslationWithSpeed(sprite);
    sprite->callback = AnimFastTranslateLinearWaitEnd;
    sprite->callback(sprite);
}

void SetSpriteRotScale(u8 spriteId, s16 xScale, s16 yScale, u16 rotation)
{
    u8 i;
    struct ObjAffineSrcData src;
    struct OamMatrix matrix;

    src.xScale = xScale;
    src.yScale = yScale;
    src.rotation = rotation;
    if (ShouldRotScaleSpeciesBeFlipped())
        src.xScale = -src.xScale;
    i = gSprites[spriteId].oam.matrixNum;
    ObjAffineSet(&src, &matrix, 1, 2);
    gOamMatrices[i].a = matrix.a;
    gOamMatrices[i].b = matrix.b;
    gOamMatrices[i].c = matrix.c;
    gOamMatrices[i].d = matrix.d;
}

// Pokémon in Contests (except Unown) should be flipped.
static bool8 ShouldRotScaleSpeciesBeFlipped(void)
{
    if (IsContest() && gSprites[GetAnimBattlerSpriteId(ANIM_ATTACKER)].data[2] != SPECIES_UNOWN)
        return TRUE;
    else
        return FALSE;
}

void PrepareBattlerSpriteForRotScale(u8 spriteId, u8 objMode)
{
    u8 battler = gSprites[spriteId].data[0];

    if (IsContest() || IsBattlerSpriteVisible(battler))
        gSprites[spriteId].invisible = FALSE;
    gSprites[spriteId].oam.objMode = objMode;
    gSprites[spriteId].affineAnimPaused = TRUE;
    if (!IsContest() && !gSprites[spriteId].oam.affineMode)
        gSprites[spriteId].oam.matrixNum = gBattleSpritesDataPtr->healthBoxesData[battler].matrixNum;
    gSprites[spriteId].oam.affineMode = ST_OAM_AFFINE_DOUBLE;
    CalcCenterToCornerVec(&gSprites[spriteId], gSprites[spriteId].oam.shape, gSprites[spriteId].oam.size, gSprites[spriteId].oam.affineMode);
}

void ResetSpriteRotScale(u8 spriteId)
{
    SetSpriteRotScale(spriteId, 0x100, 0x100, 0);
    gSprites[spriteId].oam.affineMode = ST_OAM_AFFINE_NORMAL;
    gSprites[spriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
    gSprites[spriteId].affineAnimPaused = FALSE;
    CalcCenterToCornerVec(&gSprites[spriteId], gSprites[spriteId].oam.shape, gSprites[spriteId].oam.size, gSprites[spriteId].oam.affineMode);
}

// Sets the sprite's y offset equal to the y displacement caused by the
// matrix's rotation.
void SetBattlerSpriteYOffsetFromRotation(u8 spriteId)
{
    u8 matrixNum = gSprites[spriteId].oam.matrixNum;
    // The "c" component of the battler sprite matrix contains the sine of the rotation angle divided by some scale amount.
    s16 c = gOamMatrices[matrixNum].c;
    if (c < 0)
        c = -c;

    gSprites[spriteId].y2 = c >> 3;
}

void TrySetSpriteRotScale(struct Sprite *sprite, bool8 recalcCenterVector, s16 xScale, s16 yScale, u16 rotation)
{
    struct ObjAffineSrcData src;
    struct OamMatrix matrix;
    u8 matrixNum;

    if (!(sprite->oam.affineMode & 1))
        return;
    // Must be paused, otherwise the affine animation would override this rotation/scale
    sprite->affineAnimPaused = TRUE;
    if (recalcCenterVector)
        CalcCenterToCornerVec(sprite, sprite->oam.shape, sprite->oam.size, sprite->oam.affineMode);
    src.xScale = xScale;
    src.yScale = yScale;
    src.rotation = rotation;
    if (ShouldRotScaleSpeciesBeFlipped())
        src.xScale = -src.xScale;
    matrixNum = sprite->oam.matrixNum;
    ObjAffineSet(&src, &matrix, 1, 2);
    gOamMatrices[matrixNum].a = matrix.a;
    gOamMatrices[matrixNum].b = matrix.b;
    gOamMatrices[matrixNum].c = matrix.c;
    gOamMatrices[matrixNum].d = matrix.d;
}

void ResetSpriteRotScale_PreserveAffine(struct Sprite *sprite)
{
    TrySetSpriteRotScale(sprite, TRUE, 0x100, 0x100, 0);
    sprite->affineAnimPaused = FALSE;
    CalcCenterToCornerVec(sprite, sprite->oam.shape, sprite->oam.size, sprite->oam.affineMode);
}

static u16 ArcTan2_(s16 x, s16 y)
{
    return ArcTan2(x, y);
}

u16 ArcTan2Neg(s16 x, s16 y)
{
    u16 angle = ArcTan2_(x, y);
    return -angle;
}

void SetGrayscaleOrOriginalPalette(u16 paletteNum, bool8 restoreOriginalColor)
{
    int i;
    struct PlttData *originalColor;
    struct PlttData *destColor;
    u16 average;
    u16 paletteOffset = PLTT_ID(paletteNum);

    if (!restoreOriginalColor)
    {
        for (i = 0; i < 16; i++)
        {
            originalColor = (struct PlttData *)&gPlttBufferUnfaded[paletteOffset + i];
            average = originalColor->r + originalColor->g + originalColor->b;
            average /= 3;

            destColor = (struct PlttData *)&gPlttBufferFaded[paletteOffset + i];
            destColor->r = average;
            destColor->g = average;
            destColor->b = average;
        }
    }
    else
    {
        CpuCopy32(&gPlttBufferUnfaded[paletteOffset], &gPlttBufferFaded[paletteOffset], PLTT_SIZE_4BPP);
    }
}

u32 GetBattlePalettesMask(bool8 battleBackground, bool8 attacker, bool8 target, bool8 attackerPartner, bool8 targetPartner, bool8 anim1, bool8 anim2)
{
    u32 selectedPalettes = 0;
    u32 battler;

    if (battleBackground)
    {
        if (!IsContest())
            selectedPalettes = 0xe; // Palettes 1, 2, and 3
        else
            selectedPalettes |= 1 << GetBattleBgPaletteNum();
    }
    if (attacker)
    {
        battler = gBattleAnimAttacker;
        selectedPalettes |= 1 << (battler + 16);
    }
    if (target)
    {
        battler = gBattleAnimTarget;
        selectedPalettes |= 1 << (battler + 16);
    }
    if (attackerPartner && IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
    {
        battler = BATTLE_PARTNER(gBattleAnimAttacker);
        selectedPalettes |= 1 << (battler + 16);
    }
    if (targetPartner && IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimTarget)))
    {
        battler = BATTLE_PARTNER(gBattleAnimTarget);
        selectedPalettes |= 1 << (battler + 16);
    }
    if (anim1)
    {
        if (!IsContest())
            selectedPalettes |= 1 << BG_ANIM_PAL_1;
        else
            selectedPalettes |= 1 << BG_ANIM_PAL_CONTEST;
    }
    if (anim2 && !IsContest())
        selectedPalettes |= 1 << BG_ANIM_PAL_2;
    return selectedPalettes;
}

u32 GetBattleMonSpritePalettesMask(u8 playerLeft, u8 playerRight, u8 opponentLeft, u8 opponentRight)
{
    u32 selectedPalettes = 0;
    u32 battler;

    if (IsContest())
    {
        if (playerLeft)
        {
            battler = 2;
            selectedPalettes |= 1 << (battler + 16);
        }
        return selectedPalettes;
    }
    if (playerLeft && IsBattlerSpriteVisible(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT)))
    {
        battler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        selectedPalettes |= 1 << (battler + 16);
    }
    if (playerRight && IsBattlerSpriteVisible(GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT)))
    {
        battler = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
        selectedPalettes |= 1 << (battler + 16);
    }
    if (opponentLeft && IsBattlerSpriteVisible(GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT)))
    {
        battler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        selectedPalettes |= 1 << (battler + 16);
    }
    if (opponentRight && IsBattlerSpriteVisible(GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT)))
    {
        battler = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
        selectedPalettes |= 1 << (battler + 16);
    }
    return selectedPalettes;
}

u8 GetSpritePalIdxByBattler(u8 battler)
{
    return battler;
}

static u8 UNUSED GetSpritePalIdxByPosition(u8 position)
{
    return GetBattlerAtPosition(position);
}

#define sInitialized data[0]

void AnimSpriteOnMonPos(struct Sprite *sprite)
{
    CMD_ARGS(x, y, relativeTo, ignoreMonPicOffsets);

    bool8 respectMonPicOffsets;

    if (!sprite->sInitialized)
    {
        if (!cmd->ignoreMonPicOffsets)
            respectMonPicOffsets = TRUE;
        else
            respectMonPicOffsets = FALSE;
        if (!cmd->relativeTo)
            InitSpritePosToAnimAttacker(sprite, respectMonPicOffsets);
        else
            InitSpritePosToAnimTarget(sprite, respectMonPicOffsets);
        sprite->sInitialized++;

    }
    else if (sprite->animEnded || sprite->affineAnimEnded)
    {
        DestroySpriteAndMatrix(sprite);
    }
}

#undef sInitialized

// Linearly translates a sprite to a target position on the
// other mon's sprite.
// arg 0: initial x offset
// arg 1: initial y offset
// arg 2: target x offset
// arg 3: target y offset
// arg 4: duration
// arg 5: lower 8 bits = location on attacking mon, upper 8 bits = location on target mon pick to target
void TranslateAnimSpriteToTargetMonLocation(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration, locationFlags);

    bool8 respectMonPicOffsets;
    u8 coordType;

    if (!(cmd->locationFlags & 0xff00))
        respectMonPicOffsets = TRUE;
    else
        respectMonPicOffsets = FALSE;

    if (!(cmd->locationFlags & 0xff))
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

void AnimThrowProjectile(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration, arcAmplitude);

    InitSpritePosToAnimAttacker(sprite, TRUE);
    if (GetBattlerSide(gBattleAnimAttacker))
        cmd->targetX = -cmd->targetX;
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_X_2) + cmd->targetX;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(gBattleAnimTarget, BATTLER_COORD_Y_PIC_OFFSET) + cmd->targetY;
    sprite->sTransl_ArcAmpl = cmd->arcAmplitude;
    InitAnimArcTranslation(sprite);
    sprite->callback = AnimThrowProjectile_Step;
}

static void AnimThrowProjectile_Step(struct Sprite *sprite)
{
    if (TranslateAnimHorizontalArc(sprite))
        DestroyAnimSprite(sprite);
}

void AnimTravelDiagonally(struct Sprite *sprite)
{
    CMD_ARGS(x, y, targetX, targetY, duration, relativeTo, ignoreMonPicOffsets);

    bool8 respectMonPicOffsets;
    u8 battler, coordType;

    if (!cmd->ignoreMonPicOffsets)
    {
        respectMonPicOffsets = TRUE;
        coordType = BATTLER_COORD_Y_PIC_OFFSET;
    }
    else
    {
        respectMonPicOffsets = FALSE;
        coordType = BATTLER_COORD_Y;
    }
    if (cmd->relativeTo == ANIM_ATTACKER)
    {
        InitSpritePosToAnimAttacker(sprite, respectMonPicOffsets);
        battler = gBattleAnimAttacker;
    }
    else
    {
        InitSpritePosToAnimTarget(sprite, respectMonPicOffsets);
        battler = gBattleAnimTarget;
    }
    if (GetBattlerSide(gBattleAnimAttacker))
        cmd->targetX = -cmd->targetX;
    InitSpritePosToAnimTarget(sprite, respectMonPicOffsets);
    sprite->sTransl_Duration = cmd->duration;
    sprite->sTransl_DestX = GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2) + cmd->targetX;
    sprite->sTransl_DestY = GetBattlerSpriteCoord(battler, coordType) + cmd->targetY;
    sprite->callback = StartAnimLinearTranslation;
    StoreSpriteCallbackInData6(sprite, DestroyAnimSprite);
}

s16 CloneBattlerSpriteWithBlend(u8 animBattler)
{
    u16 i;
    u8 spriteId = GetAnimBattlerSpriteId(animBattler);

    if (spriteId != SPRITE_NONE)
    {
        for (i = 0; i < MAX_SPRITES; i++)
        {
            if (!gSprites[i].inUse)
            {
                gSprites[i] = gSprites[spriteId];
                gSprites[i].oam.objMode = ST_OAM_OBJ_BLEND;
                gSprites[i].invisible = FALSE;
                return i;
            }
        }
    }
    return -1;
}

void DestroySpriteWithActiveSheet(struct Sprite *sprite)
{
    sprite->usingSheet = TRUE;
    DestroySprite(sprite);
}

#define tTimer        data[0]
#define tDelay        data[1]
#define tCounter      data[2]
#define tBlendA       data[3]
#define tBlendB       data[4]
#define tBlendAStep   data[5]
#define tBlendBStep   data[6]
#define tTargetBlendA data[7]
#define tTargetBlendB data[8]

// Only used to fade Moonlight moon sprite in
void AnimTask_AlphaFadeIn(u8 taskId)
{
    CMD_ARGS(initialBlendA, initialBlendB, targetBlendA, targetBlendB, delay);

    s16 v1 = 0;
    s16 v2 = 0;

    if (cmd->targetBlendA > cmd->initialBlendA)
        v2 = 1;
    if (cmd->targetBlendA < cmd->initialBlendA)
        v2 = -1;
    if (cmd->targetBlendB > cmd->initialBlendB)
        v1 = 1;
    if (cmd->targetBlendB < cmd->initialBlendB)
        v1 = -1;

    gTasks[taskId].tTimer = 0;
    gTasks[taskId].tDelay = cmd->delay;
    gTasks[taskId].tCounter = 0;
    gTasks[taskId].tBlendA = cmd->initialBlendA;
    gTasks[taskId].tBlendB = cmd->initialBlendB;
    gTasks[taskId].tBlendAStep = v2;
    gTasks[taskId].tBlendBStep = v1;
    gTasks[taskId].tTargetBlendA = cmd->targetBlendA;
    gTasks[taskId].tTargetBlendB = cmd->targetBlendB;
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(cmd->initialBlendA, cmd->initialBlendB));
    gTasks[taskId].func = AnimTask_AlphaFadeIn_Step;
}

static void AnimTask_AlphaFadeIn_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (++task->tTimer > task->tDelay)
    {
        task->tTimer = 0;
        if (++task->tCounter & 1)
        {
            if (task->tBlendA != task->tTargetBlendA)
                task->tBlendA += task->tBlendAStep;
        }
        else
        {
            if (task->tBlendB != task->tTargetBlendB)
                task->tBlendB += task->tBlendBStep;
        }
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(task->tBlendA, task->tBlendB));
        if (task->tBlendA == task->tTargetBlendA && task->tBlendB == task->tTargetBlendB)
        {
            DestroyAnimVisualTask(taskId);
            return;
        }
    }
}

#undef tTimer
#undef tDelay
#undef tCounter
#undef tBlendA
#undef tBlendB
#undef tBlendAStep
#undef tBlendBStep
#undef tTargetBlendA
#undef tTargetBlendB

#define tPalOffset   data[0]
#define tColor       data[1]
#define tBlend       data[2]
#define tTargetBlend data[3]
#define tTimer       data[4]
#define tDelay       data[5]
#define tFadingOut   data[6]
#define tNumBlends   data[7]

// Linearly blends a mon's sprite colors with a target color with increasing
// strength, and then blends out to the original color.
// arg 0: anim bank
// arg 1: blend color
// arg 2: target blend coefficient
// arg 3: initial delay
// arg 4: number of times to blend in and out
void AnimTask_BlendMonInAndOut(u8 task)
{
    CMD_ARGS(battler, color, targetBlendY, delay, numBlends);

    u8 spriteId = GetAnimBattlerSpriteId(cmd->battler);
    if (spriteId == SPRITE_NONE)
    {
        DestroyAnimVisualTask(task);
        return;
    }
    gTasks[task].tPalOffset = OBJ_PLTT_ID(gSprites[spriteId].oam.paletteNum) + 1;
    AnimTask_BlendPalInAndOutSetup(&gTasks[task]);
}

static void AnimTask_BlendPalInAndOutSetup(struct Task *task)
{
    CMD_ARGS(unused0, color, targetBlendY, delay, numBlends);

    task->tColor = cmd->color;
    task->tBlend = 0;
    task->tTargetBlend = cmd->targetBlendY;
    task->tTimer = 0;
    task->tDelay = cmd->delay;
    task->tFadingOut = 0;
    task->tNumBlends = cmd->numBlends;
    task->func = AnimTask_BlendMonInAndOut_Step;
}

static void AnimTask_BlendMonInAndOut_Step(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (++task->tTimer >= task->tDelay)
    {
        task->tTimer = 0;
        if (!task->tFadingOut)
        {
            task->tBlend++;
            BlendPalette(task->tPalOffset, 15, task->tBlend, task->tColor);
            if (task->tBlend == task->tTargetBlend)
                task->tFadingOut = 1;
        }
        else
        {
            task->tBlend--;
            BlendPalette(task->tPalOffset, 15, task->tBlend, task->tColor);
            if (!task->tBlend)
            {
                if (--task->tNumBlends)
                {
                    task->tTimer = 0;
                    task->tFadingOut = 0;
                }
                else
                {
                    DestroyAnimVisualTask(taskId);
                    return;
                }
            }
        }
    }
}

// See AnimTask_BlendMonInAndOut. Same, but ANIM_TAG_* instead of mon
void AnimTask_BlendPalInAndOutByTag(u8 task)
{
    CMD_ARGS(tag, color, targetBlendY, delay, numBlends);

    u8 palette = IndexOfSpritePaletteTag(cmd->tag);

    if (palette == 0xff)
    {
        DestroyAnimVisualTask(task);
        return;
    }
    gTasks[task].tPalOffset = (palette * 0x10) + 0x101;
    AnimTask_BlendPalInAndOutSetup(&gTasks[task]);
}

#undef tPalOffset
#undef tColor
#undef tBlend
#undef tTargetBlend
#undef tTimer
#undef tDelay
#undef tFadingOut
#undef tNumBlends

#define tAffineCmdIndex    data[7]
#define tAffineFrame       data[8]
#define tAffineLoopsLeft   data[9]
#define tAffineXScale      data[10]
#define tAffineYScale      data[11]
#define tAffineRotation    data[12]
#define tAffineCmdsLo      data[13]
#define tAffineCmdsHi      data[14]
#define tAffineSpriteId    data[15]

void PrepareAffineAnimInTaskData(struct Task *task, u8 spriteId, const union AffineAnimCmd *affineAnimCmds)
{
    task->tAffineCmdIndex = 0;
    task->tAffineFrame = 0;
    task->tAffineLoopsLeft = 0;
    task->tAffineSpriteId = spriteId;
    task->tAffineXScale = 0x100;
    task->tAffineYScale = 0x100;
    task->tAffineRotation = 0;
    StoreWordInVars(&task->tAffineCmdsLo, &task->tAffineCmdsHi, (s32)affineAnimCmds);
    PrepareBattlerSpriteForRotScale(spriteId, ST_OAM_OBJ_NORMAL);
}

bool8 RunAffineAnimFromTaskData(struct Task *task)
{
    sAnimTaskAffineAnim = &((union AffineAnimCmd *)LoadWordFromVars(task->tAffineCmdsLo, task->tAffineCmdsHi))[task->tAffineCmdIndex];
    switch (sAnimTaskAffineAnim->type)
    {
    default:
        if (!sAnimTaskAffineAnim->frame.duration)
        {
            task->tAffineXScale = sAnimTaskAffineAnim->frame.xScale;
            task->tAffineYScale = sAnimTaskAffineAnim->frame.yScale;
            task->tAffineRotation = sAnimTaskAffineAnim->frame.rotation;
            task->tAffineCmdIndex++;
            sAnimTaskAffineAnim++;
        }
        task->tAffineXScale += sAnimTaskAffineAnim->frame.xScale;
        task->tAffineYScale += sAnimTaskAffineAnim->frame.yScale;
        task->tAffineRotation += sAnimTaskAffineAnim->frame.rotation;
        SetSpriteRotScale(task->tAffineSpriteId, task->tAffineXScale, task->tAffineYScale, task->tAffineRotation);
        SetBattlerSpriteYOffsetFromYScale(task->tAffineSpriteId);
        if (++task->tAffineFrame >= sAnimTaskAffineAnim->frame.duration)
        {
            task->tAffineFrame = 0;
            task->tAffineCmdIndex++;
        }
        break;
    case AFFINEANIMCMDTYPE_JUMP:
        task->tAffineCmdIndex = sAnimTaskAffineAnim->jump.target;
        break;
    case AFFINEANIMCMDTYPE_LOOP:
        if (sAnimTaskAffineAnim->loop.count)
        {
            if (task->tAffineLoopsLeft == 0)
            {
                task->tAffineLoopsLeft = sAnimTaskAffineAnim->loop.count;
            }
            else if (!--task->tAffineLoopsLeft)
            {
                task->tAffineCmdIndex++;
                break;
            }

            while (task->tAffineCmdIndex)
            {
                task->tAffineCmdIndex--;
                sAnimTaskAffineAnim--;
                if (sAnimTaskAffineAnim->type == AFFINEANIMCMDTYPE_LOOP)
                {
                    task->tAffineCmdIndex++;
                    break;
                }
            }
        }
        else
        {
            task->tAffineCmdIndex++;
        }
        break;
    case AFFINEANIMCMDTYPE_END:
        gSprites[task->tAffineSpriteId].y2 = 0;
        ResetSpriteRotScale(task->tAffineSpriteId);
        return FALSE;
    }

    return TRUE;
}

#undef tAffineCmdIndex
#undef tAffineFrame
#undef tAffineLoopsLeft
#undef tAffineXScale
#undef tAffineYScale
#undef tAffineRotation
#undef tAffineCmdsLo
#undef tAffineCmdsHi
#undef tAffineSpriteId

// Sets the sprite's y offset equal to the y displacement caused by the
// matrix's scale in the y dimension.
void SetBattlerSpriteYOffsetFromYScale(u8 spriteId)
{
    s32 picHeight = MON_PIC_HEIGHT - GetBattlerYDeltaFromSpriteId(spriteId) * 2;
    u8 matrixNum = gSprites[spriteId].oam.matrixNum;
    s32 scaledHeight = SAFE_DIV(picHeight << 8, gOamMatrices[matrixNum].d);

    if (scaledHeight > MON_PIC_HEIGHT * 2)
        scaledHeight = MON_PIC_HEIGHT * 2;
    gSprites[spriteId].y2 = (picHeight - scaledHeight) / 2;
}

// Sets the sprite's y offset equal to the y displacement caused by another sprite
// matrix's scale in the y dimension.
void SetBattlerSpriteYOffsetFromOtherYScale(u8 spriteId, u8 otherSpriteId)
{
    s32 picHeight = MON_PIC_HEIGHT - GetBattlerYDeltaFromSpriteId(otherSpriteId) * 2;
    u8 matrixNum = gSprites[spriteId].oam.matrixNum;
    s32 scaledHeight = SAFE_DIV(picHeight << 8, gOamMatrices[matrixNum].d);

    if (scaledHeight > MON_PIC_HEIGHT * 2)
        scaledHeight = MON_PIC_HEIGHT * 2;
    gSprites[spriteId].y2 = (picHeight - scaledHeight) / 2;
}

static u16 GetBattlerYDeltaFromSpriteId(u8 spriteId)
{
    struct BattleSpriteInfo *spriteInfo;
    u8 battler = gSprites[spriteId].data[0];
    u16 species;
    u16 i;

    for (i = 0; i < MAX_BATTLERS_COUNT; i++)
    {
        if (gBattlerSpriteIds[i] == spriteId)
        {
            if (IsContest())
            {
                species = gContestResources->moveAnim->species;
                return gMonBackPicCoords[species].y_offset;
            }
            else
            {
                if (GetBattlerSide(i) == B_SIDE_PLAYER)
                {
                    spriteInfo = gBattleSpritesDataPtr->battlerData;
                    if (!spriteInfo[battler].transformSpecies)
                        species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[i]], MON_DATA_SPECIES);
                    else
                        species = spriteInfo[battler].transformSpecies;

                    if (species == SPECIES_CASTFORM)
                        return sCastformBackSpriteYCoords[gBattleMonForms[battler]];
                    else
                        return gMonBackPicCoords[species].y_offset;
                }
                else
                {
                    spriteInfo = gBattleSpritesDataPtr->battlerData;
                    if (!spriteInfo[battler].transformSpecies)
                        species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[i]], MON_DATA_SPECIES);
                    else
                        species = spriteInfo[battler].transformSpecies;

                    if (species == SPECIES_CASTFORM)
                        return sCastformElevations[gBattleMonForms[battler]];
                    else
                        return gMonFrontPicCoords[species].y_offset;
                }
            }
        }
    }
    return MON_PIC_HEIGHT;
}

void StoreWordInVars(s16 *lo, s16 *hi, s32 value)
{
    *lo = value & 0xffff;
    *hi = (value >> 16) & 0xffff;
}

s32 LoadWordFromVars(s16 lo, s16 hi)
{
    return (u16)lo | ((u32)(u16)hi << 16);
}

#define tEruptFramesLeft    data[8]
#define tEruptXScale        data[9]
#define tEruptYScale        data[10]
#define tEruptXScaleStep    data[11]
#define tEruptYScaleStep    data[12]
#define tEruptTargetXScale  data[13]
#define tEruptTargetYScale  data[14]
#define tEruptSpriteId      data[15]

void PrepareEruptAnimTaskData(struct Task *task, u8 spriteId, s16 xScaleStart, s16 yScaleStart, s16 xScaleEnd, s16 yScaleEnd, u16 duration)
{
    task->tEruptFramesLeft = duration;
    task->tEruptSpriteId = spriteId;
    task->tEruptXScale = xScaleStart;
    task->tEruptYScale = yScaleStart;
    task->tEruptTargetXScale = xScaleEnd;
    task->tEruptTargetYScale = yScaleEnd;
    task->tEruptXScaleStep = (xScaleEnd - xScaleStart) / duration;
    task->tEruptYScaleStep = (yScaleEnd - yScaleStart) / duration;
}

u8 UpdateEruptAnimTask(struct Task *task)
{
    if (!task->tEruptFramesLeft)
        return 0;

    if (--task->tEruptFramesLeft != 0)
    {
        task->tEruptXScale += task->tEruptXScaleStep;
        task->tEruptYScale += task->tEruptYScaleStep;
    }
    else
    {
        task->tEruptXScale = task->tEruptTargetXScale;
        task->tEruptYScale = task->tEruptTargetYScale;
    }
    SetSpriteRotScale(task->tEruptSpriteId, task->tEruptXScale, task->tEruptYScale, 0);
    if (task->tEruptFramesLeft)
        SetBattlerSpriteYOffsetFromYScale(task->tEruptSpriteId);
    else
        gSprites[task->tEruptSpriteId].y2 = 0;
    return task->tEruptFramesLeft;
}

#undef tEruptFramesLeft
#undef tEruptXScale
#undef tEruptYScale
#undef tEruptXScaleStep
#undef tEruptYScaleStep
#undef tEruptTargetXScale
#undef tEruptTargetYScale
#undef tEruptSpriteId

void AnimTask_GetFrustrationPowerLevel(u8 taskId)
{
    u16 powerLevel;

    if (gAnimFriendship <= 30)
        powerLevel = 0;
    else if (gAnimFriendship <= 100)
        powerLevel = 1;
    else if (gAnimFriendship <= 200)
        powerLevel = 2;
    else
        powerLevel = 3;
    gBattleAnimArgs[ARG_RET_ID] = powerLevel;
    DestroyAnimVisualTask(taskId);
}

static void UNUSED SetPriorityForVisibleBattlers(u8 priority)
{
    if (IsBattlerSpriteVisible(gBattleAnimTarget))
        gSprites[gBattlerSpriteIds[gBattleAnimTarget]].oam.priority = priority;
    if (IsBattlerSpriteVisible(gBattleAnimAttacker))
        gSprites[gBattlerSpriteIds[gBattleAnimAttacker]].oam.priority = priority;
    if (IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimTarget)))
        gSprites[gBattlerSpriteIds[BATTLE_PARTNER(gBattleAnimTarget)]].oam.priority = priority;
    if (IsBattlerSpriteVisible(BATTLE_PARTNER(gBattleAnimAttacker)))
        gSprites[gBattlerSpriteIds[BATTLE_PARTNER(gBattleAnimAttacker)]].oam.priority = priority;
}

void InitPrioritiesForVisibleBattlers(void)
{
    int i;

    for (i = 0; i < gBattlersCount; i++)
    {
        if (IsBattlerSpriteVisible(i))
        {
            gSprites[gBattlerSpriteIds[i]].subpriority = GetBattlerSpriteSubpriority(i);
            gSprites[gBattlerSpriteIds[i]].oam.priority = 2;
        }
    }
}

u8 GetBattlerSpriteSubpriority(u8 battler)
{
    u8 position;
    u8 subpriority;

    if (IsContest())
    {
        if (battler == 2)
            return 30;
        else
            return 40;
    }
    else
    {
        position = GetBattlerPosition(battler);
        if (position == B_POSITION_PLAYER_LEFT)
            subpriority = 30;
        else if (position == B_POSITION_PLAYER_RIGHT)
            subpriority = 20;
        else if (position == B_POSITION_OPPONENT_LEFT)
            subpriority = 40;
        else
            subpriority = 50;
    }

    return subpriority;
}

u8 GetBattlerSpriteBGPriority(u8 battler)
{
    u8 position = GetBattlerPosition(battler);

    if (IsContest())
        return 2;
    else if (position == B_POSITION_PLAYER_LEFT || position == B_POSITION_OPPONENT_RIGHT)
        return GetAnimBgAttribute(2, BG_ANIM_PRIORITY);
    else
        return GetAnimBgAttribute(1, BG_ANIM_PRIORITY);
}

u8 GetBattlerSpriteBGPriorityRank(u8 battler)
{
    if (!IsContest())
    {
        u8 position = GetBattlerPosition(battler);
        if (position == B_POSITION_PLAYER_LEFT || position == B_POSITION_OPPONENT_RIGHT)
            return 2;
        else
            return 1;
    }
    return 1;
}

// Create Pokémon sprite to be used for a move animation effect (e.g. Role Play / Snatch)
u8 CreateAdditionalMonSpriteForMoveAnim(u16 species, bool8 isBackpic, u8 id, s16 x, s16 y, u8 subpriority, u32 personality, u32 trainerId, u32 battler, bool32 ignoreDeoxysForm)
{
    u8 spriteId;
    u16 sheet = LoadSpriteSheet(&sSpriteSheets_MoveEffectMons[id]);
    u16 palette = AllocSpritePalette(sSpriteTemplates_MoveEffectMons[id].paletteTag);

    if (gMonSpritesGfxPtr != NULL && gMonSpritesGfxPtr->buffer == NULL)
        gMonSpritesGfxPtr->buffer = AllocZeroed(MON_PIC_SIZE * MAX_MON_PIC_FRAMES);
    if (!isBackpic)
    {
        LoadCompressedPalette(GetMonSpritePalFromSpeciesAndPersonality(species, trainerId, personality), OBJ_PLTT_ID(palette), PLTT_SIZE_4BPP);
        if (ignoreDeoxysForm == TRUE || ShouldIgnoreDeoxysForm(5, battler) == TRUE || gBattleSpritesDataPtr->battlerData[battler].transformSpecies != 0)
            LoadSpecialPokePic_DontHandleDeoxys(&gMonFrontPicTable[species],
                                                gMonSpritesGfxPtr->buffer,
                                                species,
                                                personality,
                                                TRUE);
        else
            LoadSpecialPokePic_2(&gMonFrontPicTable[species],
                                 gMonSpritesGfxPtr->buffer,
                                 species,
                                 personality,
                                 TRUE);
    }
    else
    {
        LoadCompressedPalette(GetMonSpritePalFromSpeciesAndPersonality(species, trainerId, personality), OBJ_PLTT_ID(palette), PLTT_SIZE_4BPP);
        if (ignoreDeoxysForm == TRUE || ShouldIgnoreDeoxysForm(5, battler) == TRUE || gBattleSpritesDataPtr->battlerData[battler].transformSpecies != 0)
            LoadSpecialPokePic_DontHandleDeoxys(&gMonBackPicTable[species],
                                                gMonSpritesGfxPtr->buffer,
                                                species,
                                                personality,
                                                FALSE);
        else
            LoadSpecialPokePic_2(&gMonBackPicTable[species],
                                 gMonSpritesGfxPtr->buffer,
                                 species,
                                 personality,
                                 FALSE);
    }

    RequestDma3Copy(gMonSpritesGfxPtr->buffer, (void *)(OBJ_VRAM0 + (sheet * 0x20)), MON_PIC_SIZE, 1);
    FREE_AND_SET_NULL(gMonSpritesGfxPtr->buffer);

    if (!isBackpic)
        spriteId = CreateSprite(&sSpriteTemplates_MoveEffectMons[id], x, y + gMonFrontPicCoords[species].y_offset, subpriority);
    else
        spriteId = CreateSprite(&sSpriteTemplates_MoveEffectMons[id], x, y + gMonBackPicCoords[species].y_offset, subpriority);

    if (IsContest())
    {
        gSprites[spriteId].affineAnims = gAffineAnims_BattleSpriteContest;
        StartSpriteAffineAnim(&gSprites[spriteId], BATTLER_AFFINE_NORMAL);
    }
    return spriteId;
}

void DestroySpriteAndFreeResources_(struct Sprite *sprite)
{
    DestroySpriteAndFreeResources(sprite);
}

s16 GetBattlerSpriteCoordAttr(u8 battler, u8 attr)
{
    u16 species;
    u32 personality;
    u16 letter;
    u16 unownSpecies;
    const struct MonCoords *coords;
    struct BattleSpriteInfo *spriteInfo;

    if (IsContest())
    {
        if (gContestResources->moveAnim->hasTargetAnim)
        {
            species = gContestResources->moveAnim->targetSpecies;
            personality = gContestResources->moveAnim->targetPersonality;
        }
        else
        {
            species = gContestResources->moveAnim->species;
            personality = gContestResources->moveAnim->personality;
        }
        if (species == SPECIES_UNOWN)
        {
            letter = GET_UNOWN_LETTER(personality);
            if (!letter)
                unownSpecies = SPECIES_UNOWN;
            else
                unownSpecies = letter + SPECIES_UNOWN_B - 1;
            coords = &gMonBackPicCoords[unownSpecies];
        }
        else if (species == SPECIES_CASTFORM)
        {
            coords = &gCastformFrontSpriteCoords[gBattleMonForms[battler]];
        }
        else if (species <= SPECIES_EGG)
        {
            coords = &gMonBackPicCoords[species];
        }
        else
        {
            coords = &gMonBackPicCoords[0];
        }
    }
    else
    {
        if (GetBattlerSide(battler) == B_SIDE_PLAYER)
        {
            spriteInfo = gBattleSpritesDataPtr->battlerData;
            if (!spriteInfo[battler].transformSpecies)
            {
                species = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
                personality = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battler]], MON_DATA_PERSONALITY);
            }
            else
            {
                species = spriteInfo[battler].transformSpecies;
                personality = gTransformedPersonalities[battler];
            }

            if (species == SPECIES_UNOWN)
            {
                letter = GET_UNOWN_LETTER(personality);
                if (!letter)
                    unownSpecies = SPECIES_UNOWN;
                else
                    unownSpecies = letter + SPECIES_UNOWN_B - 1;
                coords = &gMonBackPicCoords[unownSpecies];
            }
            else if (species > NUM_SPECIES)
            {
                coords = &gMonBackPicCoords[0];
            }
            else
            {
                coords = &gMonBackPicCoords[species];
            }
        }
        else
        {
            spriteInfo = gBattleSpritesDataPtr->battlerData;
            if (!spriteInfo[battler].transformSpecies)
            {
                species = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_SPECIES);
                personality = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_PERSONALITY);
            }
            else
            {
                species = spriteInfo[battler].transformSpecies;
                personality = gTransformedPersonalities[battler];
            }

            if (species == SPECIES_UNOWN)
            {
                letter = GET_UNOWN_LETTER(personality);
                if (!letter)
                    unownSpecies = SPECIES_UNOWN;
                else
                    unownSpecies = letter + SPECIES_UNOWN_B - 1;
                coords = &gMonFrontPicCoords[unownSpecies];
            }
            else if (species == SPECIES_CASTFORM)
            {
                coords = &gCastformFrontSpriteCoords[gBattleMonForms[battler]];
            }
            else if (species > NUM_SPECIES)
            {
                coords = &gMonFrontPicCoords[0];
            }
            else
            {
                coords = &gMonFrontPicCoords[species];
            }
        }
    }

    switch (attr)
    {
    case BATTLER_COORD_ATTR_HEIGHT:
        return GET_MON_COORDS_HEIGHT(coords->size);
    case BATTLER_COORD_ATTR_WIDTH:
        return GET_MON_COORDS_WIDTH(coords->size);
    case BATTLER_COORD_ATTR_LEFT:
        return GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2) - (GET_MON_COORDS_WIDTH(coords->size) / 2);
    case BATTLER_COORD_ATTR_RIGHT:
        return GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2) + (GET_MON_COORDS_WIDTH(coords->size) / 2);
    case BATTLER_COORD_ATTR_TOP:
        return GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET) - (GET_MON_COORDS_HEIGHT(coords->size) / 2);
    case BATTLER_COORD_ATTR_BOTTOM:
        return GetBattlerSpriteCoord(battler, BATTLER_COORD_Y_PIC_OFFSET) + (GET_MON_COORDS_HEIGHT(coords->size) / 2);
    case BATTLER_COORD_ATTR_RAW_BOTTOM:
        return GetBattlerSpriteCoord(battler, BATTLER_COORD_Y) + 31 - coords->y_offset;
    default:
        return 0;
    }
}

void SetAverageBattlerPositions(u8 battler, bool8 respectMonPicOffsets, s16 *x, s16 *y)
{
    u8 xCoordType, yCoordType;
    s16 battlerX, battlerY;
    s16 partnerX, partnerY;

    if (!respectMonPicOffsets)
    {
        xCoordType = BATTLER_COORD_X;
        yCoordType = BATTLER_COORD_Y;
    }
    else
    {
        xCoordType = BATTLER_COORD_X_2;
        yCoordType = BATTLER_COORD_Y_PIC_OFFSET;
    }

    battlerX = GetBattlerSpriteCoord(battler, xCoordType);
    battlerY = GetBattlerSpriteCoord(battler, yCoordType);
    if (IsDoubleBattle() && !IsContest())
    {
        partnerX = GetBattlerSpriteCoord(BATTLE_PARTNER(battler), xCoordType);
        partnerY = GetBattlerSpriteCoord(BATTLE_PARTNER(battler), yCoordType);
    }
    else
    {
        partnerX = battlerX;
        partnerY = battlerY;
    }

    *x = (battlerX + partnerX) / 2;
    *y = (battlerY + partnerY) / 2;
}

u8 CreateInvisibleSpriteCopy(int battler, u8 spriteId, int species)
{
    u8 newSpriteId = CreateInvisibleSpriteWithCallback(SpriteCallbackDummy);
    gSprites[newSpriteId] = gSprites[spriteId];
    gSprites[newSpriteId].usingSheet = TRUE;
    gSprites[newSpriteId].oam.priority = 0;
    gSprites[newSpriteId].oam.objMode = ST_OAM_OBJ_WINDOW;
    gSprites[newSpriteId].oam.tileNum = gSprites[spriteId].oam.tileNum;
    gSprites[newSpriteId].callback = SpriteCallbackDummy;
    return newSpriteId;
}
