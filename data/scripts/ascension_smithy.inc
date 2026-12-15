@ Pokémon Ascension F054c (D101-2): the smithy, the second clerk in each Poké Mart. Reworks a Gear Strap
@ into themed gear (two item slots) for ¥2,000. AscGear_SmithyForgeSpecial: VAR_0x8004 = choice 0-7,
@ VAR_RESULT 0 done, 1 no Gear Strap, 2 not enough money, 3 Bag full.

Ascension_EventScript_Smithy::
	lock
	faceplayer
	msgbox Ascension_Smithy_Text_Intro, MSGBOX_DEFAULT
	message Ascension_Smithy_Text_Which
	waitmessage
	dynmultipush Ascension_Smithy_Text_Saddle, 0
	dynmultipush Ascension_Smithy_Text_Harness, 1
	dynmultipush Ascension_Smithy_Text_FinBand, 2
	dynmultipush Ascension_Smithy_Text_ShellClasp, 3
	dynmultipush Ascension_Smithy_Text_Belt, 4
	dynmultipush Ascension_Smithy_Text_ScaleCollar, 5
	dynmultipush Ascension_Smithy_Text_Garland, 6
	dynmultipush Ascension_Smithy_Text_CharmCord, 7
	dynmultipush Ascension_Smithy_Text_NoThanks, 8
	dynmultistack 0, 0, FALSE, 5, 0, 0, DYN_MULTICHOICE_CB_NONE
	closemessage
	goto_if_eq VAR_RESULT, 8, Ascension_EventScript_SmithyBye
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, Ascension_EventScript_SmithyBye
	copyvar VAR_0x8004, VAR_RESULT
	special AscGear_SmithyForgeSpecial
	switch VAR_RESULT
	case 1, Ascension_EventScript_SmithyNoStrap
	case 2, Ascension_EventScript_SmithyNoMoney
	case 3, Ascension_EventScript_SmithyBagFull
	playse SE_SHOP
	msgbox Ascension_Smithy_Text_Done, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_SmithyNoStrap::
	msgbox Ascension_Smithy_Text_NoStrap, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_SmithyNoMoney::
	msgbox Ascension_Smithy_Text_NoMoney, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_SmithyBagFull::
	msgbox Ascension_Smithy_Text_BagFull, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_SmithyBye::
	msgbox Ascension_Smithy_Text_Bye, MSGBOX_DEFAULT
	release
	end

Ascension_Smithy_Text_Intro:
	.string "I'm the smithy. Bring me a Gear Strap\n"
	.string "and ¥2,000, and I'll rework it into\l"
	.string "gear that holds two items.$"

Ascension_Smithy_Text_Which:
	.string "Which gear shall I make?$"

Ascension_Smithy_Text_Saddle:
	.string "Saddle$"
Ascension_Smithy_Text_Harness:
	.string "Harness$"
Ascension_Smithy_Text_FinBand:
	.string "Fin Band$"
Ascension_Smithy_Text_ShellClasp:
	.string "Shell Clasp$"
Ascension_Smithy_Text_Belt:
	.string "Belt$"
Ascension_Smithy_Text_ScaleCollar:
	.string "Scale Collar$"
Ascension_Smithy_Text_Garland:
	.string "Garland$"
Ascension_Smithy_Text_CharmCord:
	.string "Charm Cord$"
Ascension_Smithy_Text_NoThanks:
	.string "No thanks$"

Ascension_Smithy_Text_Done:
	.string "There you go: one {STR_VAR_1}!\n"
	.string "Look after it.$"

Ascension_Smithy_Text_NoStrap:
	.string "I need a Gear Strap to work with.\n"
	.string "The clerk next to me sells them.$"

Ascension_Smithy_Text_NoMoney:
	.string "Sorry, the work costs ¥2,000.$"

Ascension_Smithy_Text_BagFull:
	.string "Your Bag has no room for it.$"

Ascension_Smithy_Text_Bye:
	.string "Come back any time.$"
