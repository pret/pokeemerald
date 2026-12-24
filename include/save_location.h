#ifndef GUARD_SAVE_LOCATION_H
#define GUARD_SAVE_LOCATION_H

// Flags for gSaveBlock2Ptr->saveFlags.
// Only the first affects where the player continues from. The map flags describe the
// current map. They were added for Pokémon Box, and nothing in this game reads them.
#define SAVE_FLAG_CONTINUE_GAME_WARP  (1 << 0) // Continue from continueGameWarp instead of the saved location
#define SAVE_FLAG_POKECENTER          (1 << 1) // In a Pokémon Center or link room
#define SAVE_FLAG_BATTLE_TOWER        (1 << 2) // In the Battle Tower lobby
#define SAVE_FLAG_POKEMON_BOX         (1 << 3) // Meant for other maps where Pokémon Box can be used. Never set
// Bits 4-6 are unused
#define SAVE_FLAG_CAN_LINK_NATIONALLY (1 << 7) // Can trade with games other than Emerald

// Flags for gSaveBlock2Ptr->gcnLinkFlags.
#define GCN_LINK_FLAG_POKEDEX          (1 << 0) // Has received the Pokédex
#define GCN_LINK_FLAG_VERSION(version) (1 << (version)) // Can link with this version

void SetMapSaveFlags(void);
void SetCanLinkNationally(void);

#endif // GUARD_SAVE_LOCATION_H
