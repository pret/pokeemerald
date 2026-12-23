#include "constants/global.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/map_scripts.h"
#include "constants/mystery_gift.h"
#include "constants/moves.h"
#include "constants/region_map_sections.h"
#include "constants/songs.h"
#include "constants/species.h"
#include "constants/vars.h"
#include "constants/wild_encounter.h"
	.include "asm/macros.inc"
	.include "asm/macros/event.inc"
	.include "constants/constants.inc"

	.section .rodata

	.macro pad_debug_gift_script start
#ifdef DEBUG
	.space 0x400 - (. - \start)
#endif
	.endm

	.align 2
	.include "data/scripts/gift_stamp_card.inc"
	pad_debug_gift_script MysteryGiftScript_StampCard
	.include "data/scripts/gift_pichu.inc"
	pad_debug_gift_script MysteryGiftScript_SurfPichu
	.include "data/scripts/gift_trainer.inc"
	pad_debug_gift_script MysteryGiftScript_VisitingTrainer
	.include "data/scripts/gift_battle_card.inc"
	pad_debug_gift_script MysteryGiftScript_BattleCard
	.include "data/scripts/gift_aurora_ticket.inc"
	pad_debug_gift_script MysteryGiftScript_AuroraTicket
	.include "data/scripts/gift_mystic_ticket.inc"
	pad_debug_gift_script MysteryGiftScript_MysticTicket
	.include "data/scripts/gift_altering_cave.inc"
	pad_debug_gift_script MysteryGiftScript_AlteringCave
	.include "data/scripts/gift_old_sea_map.inc"
	pad_debug_gift_script MysteryGiftScript_OldSeaMap
