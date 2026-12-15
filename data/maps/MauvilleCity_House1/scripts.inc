MauvilleCity_House1_MapScripts::
	.byte 0

MauvilleCity_House1_EventScript_RockSmashDude::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_HM_ROCK_SMASH, MauvilleCity_House1_EventScript_ReceivedRockSmash
	msgbox MauvilleCity_House1_Text_ImRockSmashDudeTakeThis, MSGBOX_DEFAULT
	giveitem ITEM_PICKAXE   @ Pokémon Ascension F052 (D100): was HM06 Rock Smash
	setflag FLAG_RECEIVED_HM_ROCK_SMASH
	setflag FLAG_HIDE_ROUTE_111_ROCK_SMASH_TIP_GUY
	msgbox MauvilleCity_House1_Text_ExplainRockSmash, MSGBOX_DEFAULT
	setvar VAR_0x8009, MOVE_ROCK_SMASH
	call Ascension_EventScript_FieldMoveTutor   @ F052 (D100-1)
	release
	end

MauvilleCity_House1_EventScript_ReceivedRockSmash::
	goto_if_unset FLAG_RECEIVED_HM_WATERFALL, MauvilleCity_House1_EventScript_AscUsual
	goto_if_unset FLAG_RECEIVED_ASC_LOPUNNITE, MauvilleCity_House1_EventScript_AscGiveLopunnite
MauvilleCity_House1_EventScript_AscUsual::
	msgbox MauvilleCity_House1_Text_MonCanFlyOutOfSmashedRock, MSGBOX_DEFAULT
	setvar VAR_0x8009, MOVE_ROCK_SMASH
	call Ascension_EventScript_FieldMoveTutor   @ F052 (D100-1)
	release
	end

MauvilleCity_House1_Text_ImRockSmashDudeTakeThis:
	.string "Woohoo!\p"
	.string "I hear people call me the ROCK SMASH\n"
	.string "GUY, but I find that sort of degrading.\p"
	.string "I think I deserve a bit more respect,\n"
	.string "like maybe the ROCK SMASH DUDE.\p"
	.string "Woohoo!\p"
	.string "Anyways, your POKéMON look pretty\n"
	.string "strong.\p"
	.string "I like that!\n"
	.string "Here, take this PICKAXE!$"

MauvilleCity_House1_Text_ExplainRockSmash:
	.string "That PICKAXE smashes cracked rocks.\p"
	.string "If you come across large boulders\n"
	.string "that block your path…\p"
	.string "Well, use that PICKAXE and smash\n"
	.string "them right out of your way!\p"
	.string "Yes, sir! Smash rocks aside, I say!\n"
	.string "Woohoo!$"

MauvilleCity_House1_Text_MonCanFlyOutOfSmashedRock:
	.string "Oh, yes, if you smash a rock, a POKéMON\n"
	.string "could come flying out of hiding.\p"
	.string "Woohoo!$"

@ Pokémon Ascension F039d (D075): Lopunnite in Mauville after the Sootopolis crisis (ORAS: a man in
@ Mauville Hills, after the Primal story).
MauvilleCity_House1_EventScript_AscGiveLopunnite::
	msgbox MauvilleCity_House1_Text_AscLopunnite, MSGBOX_DEFAULT
	giveitem ITEM_LOPUNNITE
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_ASC_LOPUNNITE
	release
	end

MauvilleCity_House1_Text_AscLopunnite:
	.string "I smashed a rock, and out rolled\n"
	.string "this shiny stone! Not my style.\p"
	.string "Someone said LOPUNNY would like it.\n"
	.string "You take it!$"
