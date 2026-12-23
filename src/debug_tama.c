#ifdef DEBUG

#include "global.h"
#include "debug_menu_internal.h"
#include "new_game.h"
#include "battle_tower.h"
#include "pokemon.h"
#include "string_util.h"
#include "constants/trainers.h"

extern void SetEReaderTrainerChecksum(struct BattleTowerEReaderTrainer *);

void DebugMakeEReaderTrainer(struct BattleTowerEReaderTrainer *trainer, const u8 *name, u32 trainerId)
{
    int i, j;

    trainer->facilityClass = trainerId % FACILITY_CLASSES_COUNT;
    SetTrainerId(trainerId, trainer->trainerId);
    StringCopy_PlayerName(trainer->name, name);

    j = 7;
    for (i = 0; i < 6; i++)
    {
        trainer->greeting[i] = gSaveBlock1Ptr->easyChatBattleStart[i];
        trainer->farewellPlayerLost[i] = j;
        trainer->farewellPlayerWon[i] = j + 6;
        j++;
    }

    for (i = 0; i < 3; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        struct BattleTowerPokemon *towerMon = &(trainer->party[i]);
        ConvertPokemonToBattleTowerPokemon(mon, towerMon);
    }
    SetEReaderTrainerChecksum(trainer);
}

#endif // DEBUG
