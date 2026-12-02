LilycoveCity_House4_MapScripts::
	.byte 0

LilycoveCity_House4_EventScript_Man1::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_ASC_ALTARIANITE, LilycoveCity_House4_EventScript_AscMan1Usual
	checkspecies SPECIES_ALTARIA
	goto_if_eq VAR_RESULT, TRUE, LilycoveCity_House4_EventScript_AscGiveAltarianite
	msgbox LilycoveCity_House4_Text_AscShowMeAltaria, MSGBOX_DEFAULT
	release
	end

LilycoveCity_House4_EventScript_AscMan1Usual::
	msgbox LilycoveCity_House4_Text_MysteriesAtBottomOfSea, MSGBOX_DEFAULT
	release
	end

@ Pokémon Ascension F039d (D074): the collector's Altarianite, for showing him an Altaria (ORAS).
LilycoveCity_House4_EventScript_AscGiveAltarianite::
	msgbox LilycoveCity_House4_Text_AscAltaria, MSGBOX_DEFAULT
	giveitem ITEM_ALTARIANITE
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_ASC_ALTARIANITE
	release
	end

LilycoveCity_House4_EventScript_Man2::
	msgbox LilycoveCity_House4_Text_UnderwaterTrenchMossdeepSootopolis, MSGBOX_NPC
	end

LilycoveCity_House4_Text_MysteriesAtBottomOfSea:
	.string "This planet's biggest mysteries are\n"
	.string "at the bottom of the sea.\p"
	.string "Somebody said that, but I don't know…$"

LilycoveCity_House4_Text_UnderwaterTrenchMossdeepSootopolis:
	.string "There's a deep underwater trench\n"
	.string "between MOSSDEEP and SOOTOPOLIS.\p"
	.string "That's what someone told me, anyway.$"

LilycoveCity_House4_Text_AscShowMeAltaria:
	.string "I collect stones of every kind.\p"
	.string "There's one I can't make sense of.\n"
	.string "They say it sings to ALTARIA.\p"
	.string "If you ever have one with you,\n"
	.string "come and show me!$"

LilycoveCity_House4_Text_AscAltaria:
	.string "Oh! That's an ALTARIA!\n"
	.string "Listen… the stone is humming!\p"
	.string "It belongs with a TRAINER like you.\n"
	.string "Please, take it.$"
