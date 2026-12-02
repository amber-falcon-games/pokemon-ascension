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
	giveitem VAR_RESULT
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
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
