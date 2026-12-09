#include "global.h"
#include "event_object_lock.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "faraway_island.h"
#include "field_camera.h"
#include "field_effect.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "fldeff.h"
#include "malloc.h"
#include "metatile_behavior.h"
#include "overworld.h"
#include "party_menu.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "trig.h"
#include "constants/abilities.h"
#include "constants/event_objects.h"
#include "constants/field_effects.h"
#include "constants/songs.h"
#include "constants/metatile_labels.h"

extern struct MapPosition gPlayerFacingPosition;

extern const u8 FarawayIsland_Interior_EventScript_HideMewWhenGrassCut[];

extern const u8 gFieldEffectPic_CutGrass[];
extern const u16 gFieldEffectPal_CutGrass[];

// Cut clears a square of grass in front of the player, larger with Hyper Cutter.
#define CUT_NORMAL_SIDE 3
#define CUT_NORMAL_AREA (CUT_NORMAL_SIDE * CUT_NORMAL_SIDE)

#define CUT_HYPER_SIDE 5
#define CUT_HYPER_AREA (CUT_HYPER_SIDE * CUT_HYPER_SIDE)

// The player's tile, the middle of the Hyper Cutter square.
#define CUT_HYPER_CENTER (CUT_HYPER_AREA / 2)

#define CUT_SPRITE_ARRAY_COUNT 8

// Sides of the Hyper Cutter square that HandleLongGrassOnHyper fixes
enum
{
    HYPER_CUT_LEFT,
    HYPER_CUT_RIGHT,
};

// A tile Hyper Cutter can reach beyond the normal 3x3 square, and which tiles
// of that square (1-9, 0 for none) must be passable to reach it.
struct HyperCutTile
{
    s8 x;
    s8 y;
    u8 tiles[2];
};

static void FieldCallback_CutTree(void);
static void FieldCallback_CutGrass(void);
static void StartCutTreeFieldEffect(void);
static void StartCutGrassFieldEffect(void);
static void SetCutGrassMetatile(s16, s16);
static void SetCutGrassMetatiles(s16, s16);
static void CutGrassSpriteCallback1(struct Sprite *);
static void CutGrassSpriteCallback2(struct Sprite *);
static void CutGrassSpriteCallbackEnd(struct Sprite *);
static void HandleLongGrassOnHyper(u8, s16, s16);

static u8 sCutSquareSide;
static u8 sTileCountFromPlayer_X;
static u8 sTileCountFromPlayer_Y;
static bool8 sHyperCutTiles[CUT_HYPER_AREA];

static EWRAM_DATA u8 *sCutGrassSpriteArrayPtr = NULL;

static const struct HyperCutTile sHyperCutStruct[] =
{
    {-2, -2, {1}},
    {-1, -2, {1}},
    {0, -2, {2}},
    {1, -2, {3}},
    {2, -2, {3}},
    {-2, -1, {1}},
    {2, -1, {3}},
    {-2, 0, {4}},
    {2, 0, {6}},
    {-2, 1, {7}},
    {2, 1, {9}},
    {-2, 2, {7}},
    {-1, 2, {7}},
    {0, 2, {8}},
    {1, 2, {9}},
    {2, 2, {9}},
};

static const struct OamData sOamData_CutGrass =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x8),
    .tileNum = 1,
    .priority = 1,
    .paletteNum = 1,
    .affineParam = 0,
};

static const union AnimCmd sSpriteAnim_CutGrass[] =
{
    ANIMCMD_FRAME(0, 30),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sSpriteAnimTable_CutGrass[] =
{
    sSpriteAnim_CutGrass,
};

static const struct SpriteFrameImage sSpriteImageTable_CutGrass[] =
{
    {gFieldEffectPic_CutGrass, 0x20},
};

const struct SpritePalette gSpritePalette_CutGrass = {gFieldEffectPal_CutGrass, FLDEFF_PAL_TAG_CUT_GRASS};

static const struct SpriteTemplate sSpriteTemplate_CutGrass =
{
    .tileTag = TAG_NONE,
    .paletteTag = FLDEFF_PAL_TAG_CUT_GRASS,
    .oam = &sOamData_CutGrass,
    .anims = sSpriteAnimTable_CutGrass,
    .images = sSpriteImageTable_CutGrass,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = CutGrassSpriteCallback1,
};

bool8 SetUpFieldMove_Cut(void)
{
    u8 tileBehavior;
    u8 i, j;
    s16 x, y;
    u8 userAbility;
    bool8 ret;
    bool8 tileCuttable;
    u8 tileToCheck;
    bool8 cutTiles[CUT_NORMAL_AREA];
    u8 tileArrayId;

    if (CheckObjectGraphicsInFrontOfPlayer(OBJ_EVENT_GFX_CUTTABLE_TREE) == TRUE)
    {
        // Standing in front of cuttable tree.
        gFieldCallback2 = FieldCallback_PrepareFadeInFromMenu;
        gPostMenuFieldCallback = FieldCallback_CutTree;
        return TRUE;
    }

    PlayerGetDestCoords(&gPlayerFacingPosition.x, &gPlayerFacingPosition.y);
    userAbility = GetMonAbility(&gPlayerParty[GetCursorSelectionMonId()]);
    if (userAbility == ABILITY_HYPER_CUTTER)
    {
        sCutSquareSide = CUT_HYPER_SIDE;
        sTileCountFromPlayer_X = 2;
        sTileCountFromPlayer_Y = 2;
    }
    else
    {
        sCutSquareSide = CUT_NORMAL_SIDE;
        sTileCountFromPlayer_X = 1;
        sTileCountFromPlayer_Y = 1;
    }

    for (i = 0; i < CUT_NORMAL_AREA; i++)
        cutTiles[i] = FALSE;
    for (i = 0; i < CUT_HYPER_AREA; i++)
        sHyperCutTiles[i] = FALSE;
    ret = FALSE;

    for (i = 0; i < CUT_NORMAL_SIDE; i++)
    {
        y = gPlayerFacingPosition.y - 1 + i;
        for (j = 0; j < CUT_NORMAL_SIDE; j++)
        {
            x = gPlayerFacingPosition.x - 1 + j;
            if (MapGridGetElevationAt(x, y) == gPlayerFacingPosition.elevation)
            {
                tileBehavior = MapGridGetMetatileBehaviorAt(x, y);
                if (MetatileBehavior_IsPokeGrass(tileBehavior) == TRUE
                 || MetatileBehavior_IsAshGrass(tileBehavior) == TRUE)
                {
                    // Standing in front of grass.
                    sHyperCutTiles[CUT_HYPER_SIDE + i * CUT_HYPER_SIDE + (1 + j)] = TRUE;
                    ret = TRUE;
                }
            #ifdef BUGFIX
                // Collision has a range 0-3, any value != 0 is impassable
                if (MapGridGetCollisionAt(x, y))
            #else
                if (MapGridGetCollisionAt(x, y) == 1)
            #endif
                {
                    cutTiles[i * CUT_NORMAL_SIDE + j] = FALSE;
                }
                else
                {
                    cutTiles[i * CUT_NORMAL_SIDE + j] = TRUE;
                    if (MetatileBehavior_IsCuttableGrass(tileBehavior) == TRUE)
                        sHyperCutTiles[CUT_HYPER_SIDE + i * CUT_HYPER_SIDE + (1 + j)] = TRUE;
                }
            }
            else
            {
                cutTiles[i * CUT_NORMAL_SIDE + j] = FALSE;
            }
        }
    }

    if (userAbility != ABILITY_HYPER_CUTTER)
    {
        if (ret == TRUE)
        {
            gFieldCallback2 = FieldCallback_PrepareFadeInFromMenu;
            gPostMenuFieldCallback = FieldCallback_CutGrass;
        }
        return ret;
    }

    // Hyper Cutter reaches the outer ring of the 5x5 square, but only past tiles that can be walked on.
    for (i = 0; i < ARRAY_COUNT(sHyperCutStruct); i++)
    {
        x = gPlayerFacingPosition.x + sHyperCutStruct[i].x;
        y = gPlayerFacingPosition.y + sHyperCutStruct[i].y;
        tileCuttable = TRUE;
        for (j = 0; j < ARRAY_COUNT(sHyperCutStruct[0].tiles); j++)
        {
            if (sHyperCutStruct[i].tiles[j] == 0) break; // Must be one line to match, since -g line notes affect codegen
            tileToCheck = sHyperCutStruct[i].tiles[j] - 1;
            if (cutTiles[tileToCheck] == FALSE)
            {
                tileCuttable = FALSE;
                break;
            }
        }
        if (tileCuttable == TRUE)
        {
            if (MapGridGetElevationAt(x, y) == gPlayerFacingPosition.elevation)
            {
                tileArrayId = CUT_HYPER_CENTER + CUT_HYPER_SIDE * sHyperCutStruct[i].y + sHyperCutStruct[i].x;
                tileBehavior = MapGridGetMetatileBehaviorAt(x, y);
                if (MetatileBehavior_IsPokeGrass(tileBehavior) == TRUE
                 || MetatileBehavior_IsAshGrass(tileBehavior) == TRUE)
                {
                    gFieldCallback2 = FieldCallback_PrepareFadeInFromMenu;
                    gPostMenuFieldCallback = FieldCallback_CutGrass;
                    sHyperCutTiles[tileArrayId] = TRUE;
                    ret = TRUE;
                }
                else if (MetatileBehavior_IsCuttableGrass(tileBehavior) == TRUE)
                {
                    sHyperCutTiles[tileArrayId] = TRUE;
                }
            }
        }
    }

    if (ret == TRUE)
    {
        gFieldCallback2 = FieldCallback_PrepareFadeInFromMenu;
        gPostMenuFieldCallback = FieldCallback_CutGrass;
    }
    return ret;
}

static void FieldCallback_CutGrass(void)
{
    FieldEffectStart(FLDEFF_USE_CUT_ON_GRASS);
    gFieldEffectArguments[0] = GetCursorSelectionMonId();
}

bool8 FldEff_UseCutOnGrass(void)
{
    u8 taskId = CreateFieldMoveTask();

    gTasks[taskId].data[8] = (u32)StartCutGrassFieldEffect >> 16;
    gTasks[taskId].data[9] = (u32)StartCutGrassFieldEffect;
    IncrementGameStat(GAME_STAT_USED_CUT);
    return FALSE;
}

static void FieldCallback_CutTree(void)
{
    gFieldEffectArguments[0] = GetCursorSelectionMonId();
    ScriptContext_SetupScript(EventScript_UseCut);
}

bool8 FldEff_UseCutOnTree(void)
{
    u8 taskId = CreateFieldMoveTask();

    gTasks[taskId].data[8] = (u32)StartCutTreeFieldEffect >> 16;
    gTasks[taskId].data[9] = (u32)StartCutTreeFieldEffect;
    IncrementGameStat(GAME_STAT_USED_CUT);
    return FALSE;
}

static void StartCutGrassFieldEffect(void)
{
    FieldEffectActiveListRemove(FLDEFF_USE_CUT_ON_GRASS);
    FieldEffectStart(FLDEFF_CUT_GRASS);
}

bool8 FldEff_CutGrass(void)
{
    u8 i = 0;
    s16 x = 0, y = 0;
    s8 xAdd, yAdd;

    PlaySE(SE_M_CUT);
    PlayerGetDestCoords(&gPlayerFacingPosition.x, &gPlayerFacingPosition.y);
    for (i = 0; i < CUT_HYPER_AREA; i++)
    {
        if (sHyperCutTiles[i] == TRUE)
        {
            xAdd = (s8)(i % CUT_HYPER_SIDE) - 2;
            yAdd = (s8)(i / CUT_HYPER_SIDE) - 2;
            x = gPlayerFacingPosition.x + xAdd;
            y = gPlayerFacingPosition.y + yAdd;
            SetCutGrassMetatile(x, y);
            AllowObjectAtPosTriggerGroundEffects(x, y);
        }
    }

    SetCutGrassMetatiles(gPlayerFacingPosition.x - sTileCountFromPlayer_X, gPlayerFacingPosition.y - (1 + sTileCountFromPlayer_Y));
    DrawWholeMapView();
    sCutGrassSpriteArrayPtr = AllocZeroed(CUT_SPRITE_ARRAY_COUNT);

    // populate sprite ID array
    for (i = 0; i < CUT_SPRITE_ARRAY_COUNT; i++)
    {
        sCutGrassSpriteArrayPtr[i] = CreateSprite(&sSpriteTemplate_CutGrass,
        gSprites[gPlayerAvatar.spriteId].oam.x + 8, gSprites[gPlayerAvatar.spriteId].oam.y + 20, 0);
        gSprites[sCutGrassSpriteArrayPtr[i]].data[2] = 32 * i;
    }

    return FALSE;
}

// Replaces cuttable grass at (x, y) with the ground beneath it.
static void SetCutGrassMetatile(s16 x, s16 y)
{
    switch (MapGridGetMetatileIdAt(x, y))
    {
    case METATILE_Fortree_LongGrass_Root:
    case METATILE_General_LongGrass:
    case METATILE_General_TallGrass:
        MapGridSetMetatileIdAt(x, y, METATILE_General_Grass);
        break;
    case METATILE_General_TallGrass_TreeLeft:
        MapGridSetMetatileIdAt(x, y, METATILE_General_Grass_TreeLeft);
        break;
    case METATILE_General_TallGrass_TreeRight:
        MapGridSetMetatileIdAt(x, y, METATILE_General_Grass_TreeRight);
        break;
    case METATILE_Fortree_SecretBase_LongGrass_BottomLeft:
        MapGridSetMetatileIdAt(x, y, METATILE_Fortree_SecretBase_LongGrass_TopLeft);
        break;
    case METATILE_Fortree_SecretBase_LongGrass_BottomMid:
        MapGridSetMetatileIdAt(x, y, METATILE_Fortree_SecretBase_LongGrass_TopMid);
        break;
    case METATILE_Fortree_SecretBase_LongGrass_BottomRight:
        MapGridSetMetatileIdAt(x, y, METATILE_Fortree_SecretBase_LongGrass_TopRight);
        break;
    case METATILE_Lavaridge_NormalGrass:
    case METATILE_Lavaridge_AshGrass:
        MapGridSetMetatileIdAt(x, y, METATILE_Lavaridge_LavaField);
        break;
    case METATILE_Fallarbor_NormalGrass:
    case METATILE_Fallarbor_AshGrass:
        MapGridSetMetatileIdAt(x, y, METATILE_Fallarbor_AshField);
        break;
    case METATILE_General_TallGrass_TreeUp:
        MapGridSetMetatileIdAt(x, y, METATILE_General_Grass_TreeUp);
        break;
    }
}

enum
{
    LONG_GRASS_NONE,
    LONG_GRASS_FIELD,
    LONG_GRASS_BASE_LEFT,
    LONG_GRASS_BASE_CENTER,
    LONG_GRASS_BASE_RIGHT
};

static u8 GetLongGrassCaseAt(s16 x, s16 y)
{
    u16 metatileId;

    metatileId = MapGridGetMetatileIdAt(x, y);
    if (metatileId == METATILE_General_Grass)
        return LONG_GRASS_FIELD;
    if (metatileId == METATILE_Fortree_SecretBase_LongGrass_TopLeft)
        return LONG_GRASS_BASE_LEFT;
    if (metatileId == METATILE_Fortree_SecretBase_LongGrass_TopMid)
        return LONG_GRASS_BASE_CENTER;
    if (metatileId == METATILE_Fortree_SecretBase_LongGrass_TopRight)
        return LONG_GRASS_BASE_RIGHT;
    return LONG_GRASS_NONE;
}

static void SetCutGrassMetatiles(s16 x, s16 y)
{
    s16 currentX, lowerY, i;

    lowerY = y + sCutSquareSide;
    for (i = 0; i < sCutSquareSide; i++)
    {
        currentX = x + i;
        if (MapGridGetMetatileIdAt(currentX, y) == METATILE_General_LongGrass)
        {
            switch (GetLongGrassCaseAt(currentX, y + 1))
            {
            case LONG_GRASS_FIELD:
                MapGridSetMetatileIdAt(currentX, y + 1, METATILE_Fortree_LongGrass_Root);
                break;
            case LONG_GRASS_BASE_LEFT:
                MapGridSetMetatileIdAt(currentX, y + 1, METATILE_Fortree_SecretBase_LongGrass_BottomLeft);
                break;
            case LONG_GRASS_BASE_CENTER:
                MapGridSetMetatileIdAt(currentX, y + 1, METATILE_Fortree_SecretBase_LongGrass_BottomMid);
                break;
            case LONG_GRASS_BASE_RIGHT:
                MapGridSetMetatileIdAt(currentX, y + 1, METATILE_Fortree_SecretBase_LongGrass_BottomRight);
                break;
            }
        }
        if (MapGridGetMetatileIdAt(currentX, lowerY) == METATILE_General_Grass)
        {
            if (MapGridGetMetatileIdAt(currentX, lowerY + 1) == METATILE_Fortree_LongGrass_Root)
                MapGridSetMetatileIdAt(currentX, lowerY + 1, METATILE_General_Grass);
            if (MapGridGetMetatileIdAt(currentX, lowerY + 1) == METATILE_Fortree_SecretBase_LongGrass_BottomLeft)
                MapGridSetMetatileIdAt(currentX, lowerY + 1, METATILE_Fortree_SecretBase_LongGrass_TopLeft);
            if (MapGridGetMetatileIdAt(currentX, lowerY + 1) == METATILE_Fortree_SecretBase_LongGrass_BottomMid)
                MapGridSetMetatileIdAt(currentX, lowerY + 1, METATILE_Fortree_SecretBase_LongGrass_TopMid);
            if (MapGridGetMetatileIdAt(currentX, lowerY + 1) == METATILE_Fortree_SecretBase_LongGrass_BottomRight)
                MapGridSetMetatileIdAt(currentX, lowerY + 1, METATILE_Fortree_SecretBase_LongGrass_TopRight);
        }
    }

    if (sCutSquareSide == CUT_HYPER_SIDE)
    {
        HandleLongGrassOnHyper(HYPER_CUT_LEFT, x, y);
        HandleLongGrassOnHyper(HYPER_CUT_RIGHT, x, y);
    }
}

// Fixes long grass on a column of the Hyper Cutter square outside the normal 3x3 one.
static void HandleLongGrassOnHyper(u8 side, s16 x, s16 y)
{
    s16 newX;
    bool8 cut[3];

    if (side == HYPER_CUT_LEFT)
    {
        cut[0] = sHyperCutTiles[5];
        cut[1] = sHyperCutTiles[10];
        cut[2] = sHyperCutTiles[15];
        newX = x;
    }
    else if (side == HYPER_CUT_RIGHT)
    {
        cut[0] = sHyperCutTiles[9];
        cut[1] = sHyperCutTiles[14];
        cut[2] = sHyperCutTiles[19];
        newX = x + (CUT_HYPER_SIDE - 1);
    }
    else
    {
        return;
    }

    if (cut[0] == TRUE)
    {
        if (MapGridGetMetatileIdAt(newX, y + 3) == METATILE_Fortree_LongGrass_Root)
            MapGridSetMetatileIdAt(newX, y + 3, METATILE_General_Grass);
        if (MapGridGetMetatileIdAt(newX, y + 3) == METATILE_Fortree_SecretBase_LongGrass_BottomLeft)
            MapGridSetMetatileIdAt(newX, y + 3, METATILE_Fortree_SecretBase_LongGrass_TopLeft);
        if (MapGridGetMetatileIdAt(newX, y + 3) == METATILE_Fortree_SecretBase_LongGrass_BottomMid)
            MapGridSetMetatileIdAt(newX, y + 3, METATILE_Fortree_SecretBase_LongGrass_TopMid);
        if (MapGridGetMetatileIdAt(newX, y + 3) == METATILE_Fortree_SecretBase_LongGrass_BottomRight)
            MapGridSetMetatileIdAt(newX, y + 3, METATILE_Fortree_SecretBase_LongGrass_TopRight);
    }
    if (cut[1] == TRUE)
    {
        if (MapGridGetMetatileIdAt(newX, y + 2) == METATILE_General_LongGrass)
        {
            switch (GetLongGrassCaseAt(newX, y + 3))
            {
            case LONG_GRASS_FIELD:
                MapGridSetMetatileIdAt(newX, y + 3, METATILE_Fortree_LongGrass_Root);
                break;
            case LONG_GRASS_BASE_LEFT:
                MapGridSetMetatileIdAt(newX, y + 3, METATILE_Fortree_SecretBase_LongGrass_BottomLeft);
                break;
            case LONG_GRASS_BASE_CENTER:
                MapGridSetMetatileIdAt(newX, y + 3, METATILE_Fortree_SecretBase_LongGrass_BottomMid);
                break;
            case LONG_GRASS_BASE_RIGHT:
                MapGridSetMetatileIdAt(newX, y + 3, METATILE_Fortree_SecretBase_LongGrass_BottomRight);
                break;
            }
        }

        if (MapGridGetMetatileIdAt(newX, y + 4) == METATILE_Fortree_LongGrass_Root)
            MapGridSetMetatileIdAt(newX, y + 4, METATILE_General_Grass);
        if (MapGridGetMetatileIdAt(newX, y + 4) == METATILE_Fortree_SecretBase_LongGrass_BottomLeft)
            MapGridSetMetatileIdAt(newX, y + 4, METATILE_Fortree_SecretBase_LongGrass_TopLeft);
        if (MapGridGetMetatileIdAt(newX, y + 4) == METATILE_Fortree_SecretBase_LongGrass_BottomMid)
            MapGridSetMetatileIdAt(newX, y + 4, METATILE_Fortree_SecretBase_LongGrass_TopMid);
        if (MapGridGetMetatileIdAt(newX, y + 4) == METATILE_Fortree_SecretBase_LongGrass_BottomRight)
            MapGridSetMetatileIdAt(newX, y + 4, METATILE_Fortree_SecretBase_LongGrass_TopRight);
    }
    if (cut[2] == TRUE)
    {
        if (MapGridGetMetatileIdAt(newX, y + 3) == METATILE_General_LongGrass)
        {
            switch (GetLongGrassCaseAt(newX, y + 4))
            {
            case LONG_GRASS_FIELD:
                MapGridSetMetatileIdAt(newX, y + 4, METATILE_Fortree_LongGrass_Root);
                break;
            case LONG_GRASS_BASE_LEFT:
                MapGridSetMetatileIdAt(newX, y + 4, METATILE_Fortree_SecretBase_LongGrass_BottomLeft);
                break;
            case LONG_GRASS_BASE_CENTER:
                MapGridSetMetatileIdAt(newX, y + 4, METATILE_Fortree_SecretBase_LongGrass_BottomMid);
                break;
            case LONG_GRASS_BASE_RIGHT:
                MapGridSetMetatileIdAt(newX, y + 4, METATILE_Fortree_SecretBase_LongGrass_BottomRight);
                break;
            }
        }
    }
}

static void CutGrassSpriteCallback1(struct Sprite *sprite)
{
    sprite->data[0] = 8;
    sprite->data[1] = 0;
    sprite->data[3] = 0;
    sprite->callback = CutGrassSpriteCallback2;
}

static void CutGrassSpriteCallback2(struct Sprite *sprite)
{
    sprite->x2 = Sin(sprite->data[2], sprite->data[0]);
    sprite->y2 = Cos(sprite->data[2], sprite->data[0]);

    sprite->data[2] = (sprite->data[2] + 8) & 0xFF;
    sprite->data[0] += 1 + (sprite->data[3] >> 2); // right shift by 2 is dividing by 4
    sprite->data[3]++;

    if (sprite->data[1] != 28)
        sprite->data[1]++;
    else
        sprite->callback = CutGrassSpriteCallbackEnd; // done rotating the grass, execute clean up function
}

static void CutGrassSpriteCallbackEnd(struct Sprite *sprite)
{
    u8 i;

    for (i = 1; i < CUT_SPRITE_ARRAY_COUNT; i++)
        DestroySprite(&gSprites[sCutGrassSpriteArrayPtr[i]]);

    FieldEffectStop(&gSprites[sCutGrassSpriteArrayPtr[0]], FLDEFF_CUT_GRASS);
    FREE_AND_SET_NULL(sCutGrassSpriteArrayPtr);
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();

    if (IsMewPlayingHideAndSeek() == TRUE)
        ScriptContext_SetupScript(FarawayIsland_Interior_EventScript_HideMewWhenGrassCut);
}

void FixLongGrassMetatilesWindowTop(s16 x, s16 y)
{
    if (MetatileBehavior_IsLongGrass_Duplicate(MapGridGetMetatileBehaviorAt(x, y)) == FALSE)
        return;

    switch (GetLongGrassCaseAt(x, y + 1))
    {
    case LONG_GRASS_FIELD:
        MapGridSetMetatileIdAt(x, y + 1, METATILE_Fortree_LongGrass_Root);
        break;
    case LONG_GRASS_BASE_LEFT:
        MapGridSetMetatileIdAt(x, y + 1, METATILE_Fortree_SecretBase_LongGrass_BottomLeft);
        break;
    case LONG_GRASS_BASE_CENTER:
        MapGridSetMetatileIdAt(x, y + 1, METATILE_Fortree_SecretBase_LongGrass_BottomMid);
        break;
    case LONG_GRASS_BASE_RIGHT:
        MapGridSetMetatileIdAt(x, y + 1, METATILE_Fortree_SecretBase_LongGrass_BottomRight);
        break;
    }
}

void FixLongGrassMetatilesWindowBottom(s16 x, s16 y)
{
    if (MapGridGetMetatileIdAt(x, y) != METATILE_General_Grass)
        return;

    if (MetatileBehavior_IsLongGrassSouthEdge(MapGridGetMetatileBehaviorAt(x, y + 1)) == FALSE)
        return;

    switch (MapGridGetMetatileIdAt(x, y + 1))
    {
    case METATILE_Fortree_LongGrass_Root:
        MapGridSetMetatileIdAt(x, y + 1, METATILE_General_Grass);
        break;
    case METATILE_Fortree_SecretBase_LongGrass_BottomLeft:
        MapGridSetMetatileIdAt(x, y + 1, METATILE_Fortree_SecretBase_LongGrass_TopLeft);
        break;
    case METATILE_Fortree_SecretBase_LongGrass_BottomMid:
        MapGridSetMetatileIdAt(x, y + 1, METATILE_Fortree_SecretBase_LongGrass_TopMid);
        break;
    case METATILE_Fortree_SecretBase_LongGrass_BottomRight:
        MapGridSetMetatileIdAt(x, y + 1, METATILE_Fortree_SecretBase_LongGrass_TopRight);
        break;
    }
}

static void StartCutTreeFieldEffect(void)
{
    PlaySE(SE_M_CUT);
    FieldEffectActiveListRemove(FLDEFF_USE_CUT_ON_TREE);
    ScriptContext_Enable();
}
