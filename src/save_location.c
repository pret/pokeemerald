#include "global.h"
#include "save_location.h"

// Records in the save what kind of map the player is in, and which games they are able
// to link with. The map checks were written for Pokémon Box, to tell whether it can be
// used with a save made in the current map.

#define LIST_END 0xFFFF

static bool32 IsCurMapInLocationList(const u16 *list)
{
    s32 i;
    u16 map = (gSaveBlock1Ptr->location.mapGroup << 8) + gSaveBlock1Ptr->location.mapNum;

    for (i = 0; list[i] != LIST_END; i++)
    {
        if (list[i] == map)
            return TRUE;
    }

    return FALSE;
}

// Also includes the link rooms, which are entered from Pokémon Centers.
static const u16 sSaveLocationPokeCenterList[] =
{
    MAP_OLDALE_TOWN_POKEMON_CENTER_1F,
    MAP_OLDALE_TOWN_POKEMON_CENTER_2F,
    MAP_DEWFORD_TOWN_POKEMON_CENTER_1F,
    MAP_DEWFORD_TOWN_POKEMON_CENTER_2F,
    MAP_LAVARIDGE_TOWN_POKEMON_CENTER_1F,
    MAP_LAVARIDGE_TOWN_POKEMON_CENTER_2F,
    MAP_FALLARBOR_TOWN_POKEMON_CENTER_1F,
    MAP_FALLARBOR_TOWN_POKEMON_CENTER_2F,
    MAP_VERDANTURF_TOWN_POKEMON_CENTER_1F,
    MAP_VERDANTURF_TOWN_POKEMON_CENTER_2F,
    MAP_PACIFIDLOG_TOWN_POKEMON_CENTER_1F,
    MAP_PACIFIDLOG_TOWN_POKEMON_CENTER_2F,
    MAP_PETALBURG_CITY_POKEMON_CENTER_1F,
    MAP_PETALBURG_CITY_POKEMON_CENTER_2F,
    MAP_SLATEPORT_CITY_POKEMON_CENTER_1F,
    MAP_SLATEPORT_CITY_POKEMON_CENTER_2F,
    MAP_MAUVILLE_CITY_POKEMON_CENTER_1F,
    MAP_MAUVILLE_CITY_POKEMON_CENTER_2F,
    MAP_RUSTBORO_CITY_POKEMON_CENTER_1F,
    MAP_RUSTBORO_CITY_POKEMON_CENTER_2F,
    MAP_FORTREE_CITY_POKEMON_CENTER_1F,
    MAP_FORTREE_CITY_POKEMON_CENTER_2F,
    MAP_LILYCOVE_CITY_POKEMON_CENTER_1F,
    MAP_LILYCOVE_CITY_POKEMON_CENTER_2F,
    MAP_MOSSDEEP_CITY_POKEMON_CENTER_1F,
    MAP_MOSSDEEP_CITY_POKEMON_CENTER_2F,
    MAP_SOOTOPOLIS_CITY_POKEMON_CENTER_1F,
    MAP_SOOTOPOLIS_CITY_POKEMON_CENTER_2F,
    MAP_EVER_GRANDE_CITY_POKEMON_CENTER_1F,
    MAP_EVER_GRANDE_CITY_POKEMON_CENTER_2F,
    MAP_EVER_GRANDE_CITY_POKEMON_LEAGUE_1F,
    MAP_EVER_GRANDE_CITY_POKEMON_LEAGUE_2F,
    MAP_BATTLE_FRONTIER_POKEMON_CENTER_1F,
    MAP_BATTLE_FRONTIER_POKEMON_CENTER_2F,
    MAP_BATTLE_COLOSSEUM_2P,
    MAP_TRADE_CENTER,
    MAP_RECORD_CORNER,
    MAP_BATTLE_COLOSSEUM_4P,
    LIST_END,
};

static bool32 IsCurMapPokeCenter(void)
{
    return IsCurMapInLocationList(sSaveLocationPokeCenterList);
}

static const u16 sSaveLocationBattleTowerList[] =
{
    MAP_BATTLE_FRONTIER_BATTLE_TOWER_LOBBY,
    LIST_END,
};

static bool32 IsCurMapBattleTower(void)
{
    return IsCurMapInLocationList(sSaveLocationBattleTowerList);
}

// Meant for any other maps where Pokémon Box can be used, but none were ever added.
static const u16 sSaveLocationPokemonBoxList[] =
{
    LIST_END,
};

static bool32 IsCurMapPokemonBoxLocation(void)
{
    return IsCurMapInLocationList(sSaveLocationPokemonBoxList);
}

static void TrySetPokeCenterWarpStatus(void)
{
    if (!IsCurMapPokeCenter())
        gSaveBlock2Ptr->specialSaveWarpFlags &= ~POKECENTER_SAVEWARP;
    else
        gSaveBlock2Ptr->specialSaveWarpFlags |= POKECENTER_SAVEWARP;
}

static void TrySetBattleTowerWarpStatus(void)
{
    if (!IsCurMapBattleTower())
        gSaveBlock2Ptr->specialSaveWarpFlags &= ~LOBBY_SAVEWARP;
    else
        gSaveBlock2Ptr->specialSaveWarpFlags |= LOBBY_SAVEWARP;
}

// Never sets the flag, because the map list is empty.
static void TrySetPokemonBoxWarpStatus(void)
{
    if (!IsCurMapPokemonBoxLocation())
        gSaveBlock2Ptr->specialSaveWarpFlags &= ~POKEMON_BOX_SAVEWARP;
    else
        gSaveBlock2Ptr->specialSaveWarpFlags |= POKEMON_BOX_SAVEWARP;
}

// Called whenever a map is loaded.
void TrySetMapSaveWarpStatus(void)
{
    TrySetPokeCenterWarpStatus();
    TrySetBattleTowerWarpStatus();
    TrySetPokemonBoxWarpStatus();
}

// Called when the player receives the Pokédex. Emerald is treated like Ruby and Sapphire,
// so linking with every game is allowed at once. In FRLG only the Pokédex, FireRed and
// LeafGreen flags are set at this point, and SetPostgameFlags sets the rest.
// These flags are read by Pokémon Colosseum/XD. XD additionally requires FLAG_SYS_GAME_CLEAR.
void SetUnlockedPokedexFlags(void)
{
    gSaveBlock2Ptr->gcnLinkFlags |= GCN_LINK_FLAG_VERSION(VERSION_GAMECUBE);
    gSaveBlock2Ptr->gcnLinkFlags |= GCN_LINK_FLAG_POKEDEX;
    gSaveBlock2Ptr->gcnLinkFlags |= GCN_LINK_FLAG_VERSION(VERSION_SAPPHIRE);
    gSaveBlock2Ptr->gcnLinkFlags |= GCN_LINK_FLAG_VERSION(VERSION_RUBY);
    gSaveBlock2Ptr->gcnLinkFlags |= GCN_LINK_FLAG_VERSION(VERSION_FIRE_RED);
    gSaveBlock2Ptr->gcnLinkFlags |= GCN_LINK_FLAG_VERSION(VERSION_LEAF_GREEN);
    gSaveBlock2Ptr->gcnLinkFlags |= GCN_LINK_FLAG_VERSION(VERSION_EMERALD);
}

// Called when the player enters the Hall of Fame. Until then, the Union Room doesn't
// allow trades with games other than Emerald.
void SetChampionSaveWarp(void)
{
    gSaveBlock2Ptr->specialSaveWarpFlags |= CHAMPION_SAVEWARP;
}
