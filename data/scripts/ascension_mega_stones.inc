@ Pokémon Ascension F039d (D074, D075): Mega Stones ORAS shows only after the Primal
@ Groudon/Kyogre story stay hidden until Emerald's equivalent, the Sootopolis crisis (Wallace's HM).
Ascension_EventScript_HideLateMegaStones::
	setflag FLAG_ITEM_ASC_SALAMENCITE
	setflag FLAG_ITEM_ASC_VENUSAURITE
	setflag FLAG_ITEM_ASC_CHARIZARDITE_X
	setflag FLAG_ITEM_ASC_CHARIZARDITE_Y
	setflag FLAG_ITEM_ASC_KANGASKHANITE
	setflag FLAG_ITEM_ASC_AERODACTYLITE
	setflag FLAG_ITEM_ASC_MEWTWONITE_X
	setflag FLAG_ITEM_ASC_MEWTWONITE_Y
	setflag FLAG_ITEM_ASC_AMPHAROSITE
	setflag FLAG_ITEM_ASC_SCIZORITE
	setflag FLAG_ITEM_ASC_HOUNDOOMINITE
	setflag FLAG_ITEM_ASC_TYRANITARITE
	setflag FLAG_ITEM_ASC_ABOMASITE
	return

Ascension_EventScript_ShowLateMegaStones::
	clearflag FLAG_ITEM_ASC_VENUSAURITE
	clearflag FLAG_ITEM_ASC_CHARIZARDITE_X
	clearflag FLAG_ITEM_ASC_CHARIZARDITE_Y
	clearflag FLAG_ITEM_ASC_KANGASKHANITE
	clearflag FLAG_ITEM_ASC_AERODACTYLITE
	clearflag FLAG_ITEM_ASC_MEWTWONITE_X
	clearflag FLAG_ITEM_ASC_MEWTWONITE_Y
	clearflag FLAG_ITEM_ASC_AMPHAROSITE
	clearflag FLAG_ITEM_ASC_SCIZORITE
	clearflag FLAG_ITEM_ASC_HOUNDOOMINITE
	clearflag FLAG_ITEM_ASC_TYRANITARITE
	clearflag FLAG_ITEM_ASC_ABOMASITE
	return

@ F039d (D075-1): ORAS's post-Delta Salamencite (Zinnia's grandmother, deep in Meteor Falls) shows in
@ Steven's cave after the first Hall of Fame.
Ascension_EventScript_ShowPostLeagueMegaStones::
	clearflag FLAG_ITEM_ASC_SALAMENCITE
	return

@ F039d (D075-4): the Route 114 Stone Salesman. After the Sootopolis crisis (ORAS: after the Primal
@ story) he hands over the Mega Stones of the two starters the player did not choose.
Route114_EventScript_AscStoneSalesman::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_ASC_STONE_SALESMAN, Route114_EventScript_AscStoneSalesmanDone
	goto_if_unset FLAG_RECEIVED_HM_WATERFALL, Route114_EventScript_AscStoneSalesmanLater
	setvar VAR_0x800B, 0
	callnative Ascension_GetOtherStarterMegaStone
	goto_if_eq VAR_RESULT, ITEM_NONE, Route114_EventScript_AscStoneSalesmanDone
	msgbox Route114_Text_AscStoneSalesmanGive, MSGBOX_DEFAULT
Route114_EventScript_AscStoneSalesmanNext::
	copyvar VAR_0x800A, VAR_RESULT
	call Ascension_EventScript_GiveStone
	addvar VAR_0x800B, 1
	callnative Ascension_GetOtherStarterMegaStone
	goto_if_ne VAR_RESULT, ITEM_NONE, Route114_EventScript_AscStoneSalesmanNext
	setflag FLAG_RECEIVED_ASC_STONE_SALESMAN
Route114_EventScript_AscStoneSalesmanDone::
	msgbox Route114_Text_AscStoneSalesmanDone, MSGBOX_DEFAULT
	release
	end

Route114_EventScript_AscStoneSalesmanLater::
	msgbox Route114_Text_AscStoneSalesmanLater, MSGBOX_DEFAULT
	release
	end

Route114_Text_AscStoneSalesmanLater:
	.string "I deal in stones, rare ones.\p"
	.string "But the sky's been wrong lately.\n"
	.string "Something stirring under HOENN.\p"
	.string "Come back when things are calmer.$"

Route114_Text_AscStoneSalesmanGive:
	.string "Ah, the sky's settled at last!\p"
	.string "Here, these came to me from far\n"
	.string "away. They answer to the partners\l"
	.string "PROF. BIRCH didn't give you.$"

Route114_Text_AscStoneSalesmanDone:
	.string "Stones find the people they're\n"
	.string "meant for. Remember that!$"

@ F039d (PR #74 review): a one-time gift can't be lost to a full BAG. In: VAR_0x800A the item. Gives
@ it as giveitem does, or sends it to the PC's item storage when the BAG has no room.
Ascension_EventScript_GiveStone::
	checkitemspace VAR_0x800A
	goto_if_eq VAR_RESULT, FALSE, Ascension_EventScript_GiveStoneToPC
	giveitem VAR_0x800A
	return

Ascension_EventScript_GiveStoneToPC::
	callnative Ascension_AddItemToPC
	bufferitemname STR_VAR_1, VAR_0x800A
	playfanfare MUS_OBTAIN_ITEM
	message Ascension_Text_StoneSentToPC
	waitmessage
	waitfanfare
	msgbox Ascension_Text_StoneInPC, MSGBOX_DEFAULT
	return

@ F039b (PR #74 review): a save already past Steven's Route 120 scene gets his gifts at the
@ Lilycove harbor instead.
Ascension_EventScript_CatchUpStevenGifts::
	goto_if_unset FLAG_RECEIVED_DEVON_SCOPE, Common_EventScript_NopReturn
	goto_if_set FLAG_ENABLE_SHIP_SOUTHERN_ISLAND, Common_EventScript_NopReturn
	msgbox Ascension_Text_StevenLeftThese, MSGBOX_DEFAULT
	setvar VAR_0x800B, 0
	callnative Ascension_GetStarterMegaStone
Ascension_EventScript_CatchUpNextStone::
	goto_if_eq VAR_RESULT, ITEM_NONE, Ascension_EventScript_CatchUpTicket
	copyvar VAR_0x800A, VAR_RESULT
	call Ascension_EventScript_GiveStone
	addvar VAR_0x800B, 1
	callnative Ascension_GetStarterMegaStone
	goto Ascension_EventScript_CatchUpNextStone

Ascension_EventScript_CatchUpTicket::
	giveitem ITEM_EON_TICKET
	setflag FLAG_ENABLE_SHIP_SOUTHERN_ISLAND
	callnative Ascension_SetIslandLati
	msgbox Ascension_Text_EonTicketExplained, MSGBOX_DEFAULT
	return

Ascension_Text_StoneSentToPC:
	.string "Obtained the {STR_VAR_1}!\n"
	.string "The BAG is full: sent to the PC.$"

Ascension_Text_StoneInPC:
	.string "It's waiting in your PC's\n"
	.string "ITEM STORAGE.$"

Ascension_Text_EonTicketExplained:
	.string "That's an EON TICKET. Show it to me\n"
	.string "when you'd like to sail to SOUTHERN\l"
	.string "ISLAND.$"

Ascension_Text_StevenLeftThese:
	.string "Oh, you're {PLAYER}! A man named\n"
	.string "STEVEN left these for you.$"
