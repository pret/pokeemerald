#ifdef DEBUG
#include "constants/global.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/map_groups.h"
#include "constants/species.h"
#include "constants/vars.h"
#include "constants/decorations.h"
#include "constants/comparison_operators.h"
	.include "asm/macros.inc"
	.include "asm/macros/event.inc"
	.include "constants/constants.inc"

	.section .rodata
	.align 2

	.macro me_start name
	.global \name
\name:
	.byte 1
	.4byte \name
	.2byte 1
	.4byte 1
	.2byte 4
	.4byte 0x200
	.endm

	.macro me_check code, start, end
	.byte \code
	.4byte 0, \start, \end
	.endm


	me_start gDebugEventEonTicket
	me_check 16, check_start_mugen_ticket, check_end_mugen_ticket
check_start_mugen_ticket:
	.byte 11
	.byte 1, 5
	.2byte ITEM_EON_TICKET
	.byte 5
	.4byte DebugEvent_EonTicket
	.byte 2
DebugEvent_TicketReadyText:
	.string "Collect the ticket at a Pokémon Center.$"
DebugEvent_EonTicket:
	setvaddress DebugEvent_EonTicket
	checkitem ITEM_EON_TICKET, 1
	vgoto_if_eq VAR_RESULT, TRUE, DebugEvent_TicketAlready
	checkpcitem ITEM_EON_TICKET, 1
	vgoto_if_eq VAR_RESULT, TRUE, DebugEvent_TicketAlready
	vgoto_if_set FLAG_ENCOUNTERED_LATIAS_OR_LATIOS, DebugEvent_TicketAlready
	checkitemspace ITEM_EON_TICKET, 1
	vgoto_if_eq VAR_RESULT, FALSE, DebugEvent_TicketFull
	vgoto_if_eq VAR_DISTRIBUTE_EON_TICKET, 1, DebugEvent_TicketAlready
	setvar VAR_DISTRIBUTE_EON_TICKET, 1
	vbuffermessage DebugEvent_TicketReadyText
	setmysteryeventstatus 2
	end
DebugEvent_TicketAlready:
	vbuffermessage DebugEvent_TicketAlreadyText
	setmysteryeventstatus 3
	end
DebugEvent_TicketFull:
	vbuffermessage DebugEvent_TicketFullText
	setmysteryeventstatus 3
	end
DebugEvent_TicketAlreadyText:
	.string "The ticket is already available.$"
DebugEvent_TicketFullText:
	.string "There is no room for the ticket.$"
check_end_mugen_ticket:
gDebugEventEonTicketEnd::

	me_start gDebugEventBerry
	me_check 15, check_ramseed_start, check_ramseed_end
check_ramseed_start:
	.byte 7
	.4byte gDebugEventBerryData
	.byte 2
gDebugEventBerryData::
	.space 0x0530,0
check_ramseed_end:
gDebugEventBerryEnd::

	me_start gDebugEventGiftMonScript
	.byte 5
	.4byte DebugEvent_GiveMon
	.byte 3
	.byte 2
	.4byte DebugEvent_GiveMonText
	.byte 3
	.byte 3
	.4byte DebugEvent_FullPartyText
	.byte 2
DebugEvent_GiveMon:
	setvaddress DebugEvent_GiveMon
	getpartysize
	vgoto_if_eq VAR_RESULT, 6, DebugEvent_PartyFull
	givemon SPECIES_LUVDISC, 15, ITEM_BERRY_JUICE
	setmysteryeventstatus 2
	end
DebugEvent_PartyFull:
	setmysteryeventstatus 3
	end
test_poke_script_end:
DebugEvent_GiveMonText:
	.string "A Pokémon joined the party!$"
DebugEvent_FullPartyText:
	.string "Your party is full.$"
gDebugEventGiftMonScriptEnd::

	me_start gDebugEventRibbon
	me_check 16, check_ribbon_sample_start, gDebugEventRibbonEnd
check_ribbon_sample_start:
	.byte 8
	.byte 0, 1
	.byte 2
gDebugEventRibbonEnd::

	me_start gDebugEventNationalDex
	me_check 16, check_zukan_sample_start, check_zukan_sample_end
check_zukan_sample_start:
	.byte 9
	.byte 2
check_zukan_sample_end:
gDebugEventNationalDexEnd::

	me_start gDebugEventRareWord
	me_check 16, check_kaiwaword_start, check_kaiwaword_end
check_kaiwaword_start:
	.byte 10
	.byte 1
	.byte 2
check_kaiwaword_end:
gDebugEventRareWordEnd::

	me_start gDebugEventGiftMon
	me_check 16, check_pokemon_start, check_pokemon_end
check_pokemon_start:
	.byte 12
	.4byte gDebugEventMonData
	.byte 2
gDebugEventMonData::
	.space 100,0
gDebugEventMailData::
	.space 0x24,0
check_pokemon_end:
gDebugEventGiftMonEnd::

	me_start gDebugEventTrainer
	.byte 13
	.4byte gDebugEventTrainerData
	.byte 2
gDebugEventTrainerData::
	.space 0x0100,0
gDebugEventTrainerEnd::

	me_start gDebugEventResetRtc
	.byte 14
	.byte 2
gDebugEventResetRtcEnd::

	me_start gDebugEventGymBerry
	me_check 15, check_start_seed_sample, check_end_seed_sample
check_start_seed_sample:
	.byte 6
	.byte (MAP_PETALBURG_CITY_GYM >> 8), (MAP_PETALBURG_CITY_GYM & 0xff), 1
	.4byte DebugEvent_GymBerry, DebugEvent_GymBerryEnd
	.byte 3
	.byte 0xff
	.4byte DebugEvent_VisitGymText
	.byte 4
	.byte 2
	.byte 2
DebugEvent_VisitGymText:
	.string "Visit Norman for the test Berry.$"
DebugEvent_GymBerry:
	setvaddress DebugEvent_GymBerry
	checkitem ITEM_GANLON_BERRY, 1
	vgoto_if_eq VAR_RESULT, TRUE, DebugEvent_NormanNormal
	checkpcitem ITEM_GANLON_BERRY, 1
	vgoto_if_eq VAR_RESULT, TRUE, DebugEvent_NormanNormal
	lock
	faceplayer
	vmessage DebugEvent_BerryText
	waitmessage
	waitbuttonpress
	giveitem ITEM_GANLON_BERRY, 1
	release
	endram
DebugEvent_NormanNormal:
	returnram
DebugEvent_BerryText:
	.string "Here is the test Berry.$"
DebugEvent_GymBerryEnd:
check_end_seed_sample:
gDebugEventGymBerryEnd::

	me_start gDebugEventDecoration
	me_check 16, check_start_goods_sample, check_end_goods_sample
check_start_goods_sample:
	.byte 5
	.4byte DebugEvent_RegisteelDoll
	.byte 2
DebugEvent_RegisteelDoll:
	setvaddress DebugEvent_RegisteelDoll
	bufferdecorationname STR_VAR_1, DECOR_REGISTEEL_DOLL
	adddecoration DECOR_REGISTEEL_DOLL
	vgoto_if_eq VAR_RESULT, FALSE, DebugEvent_DecorFull
	vbuffermessage DebugEvent_DecorSuccessText
	setmysteryeventstatus 2
	end
DebugEvent_DecorFull:
	vbuffermessage DebugEvent_DecorFullText
	setmysteryeventstatus 3
	end
DebugEvent_DecorSuccessText:
	.string "The Registeel Doll was delivered.$"
DebugEvent_DecorFullText:
	.string "There is no room for the doll.$"
check_end_goods_sample:
gDebugEventDecorationEnd::

	me_start gDebugEventItem
	me_check 16, gDebugEventItemCommand, check_end_dist_item
gDebugEventItemCommand::
	.byte 11
	.byte 1, 3
	.2byte ITEM_POTION
	.byte 2
check_end_dist_item:
gDebugEventItemEnd::
#endif
