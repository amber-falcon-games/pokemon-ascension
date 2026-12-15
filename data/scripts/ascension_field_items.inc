@ Pokémon Ascension F052 (D100-1): whoever gives an HM key item also teaches the HM's move, for free
@ and as often as asked (the HM discs are no longer given). The move is learned through the talent
@ tree like any tutor move (F050). Caller: setvar VAR_0x8009, MOVE_X, then call this.
Ascension_EventScript_FieldMoveTutor::
	buffermovename STR_VAR_2, VAR_0x8009
	msgbox Ascension_Text_FieldTutorOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Ascension_EventScript_FieldTutorDeclined
Ascension_EventScript_FieldMoveTutorTeach::
	buffermovename STR_VAR_2, VAR_0x8009
	msgbox Ascension_Text_FieldTutorWhichMon, MSGBOX_DEFAULT
	copyvar VAR_0x8005, VAR_0x8009
	chooseboxmon SELECT_PC_MON_MOVE_TUTOR
	waitstate
	lockall
	goto_if_eq VAR_RESULT, FALSE, Ascension_EventScript_FieldTutorDeclined
	buffermovename STR_VAR_2, VAR_0x8009
	msgbox Ascension_Text_FieldTutorTaught, MSGBOX_DEFAULT
	return

Ascension_EventScript_FieldTutorDeclined::
	buffermovename STR_VAR_2, VAR_0x8009
	msgbox Ascension_Text_FieldTutorDeclined, MSGBOX_DEFAULT
	return

Ascension_Text_FieldTutorOffer:
	.string "I can also teach a POKéMON how to\n"
	.string "use {STR_VAR_2} in battle.\p"
	.string "Want me to teach it?$"

Ascension_Text_FieldTutorWhichMon:
	.string "Which POKéMON should learn\n"
	.string "{STR_VAR_2}?$"

Ascension_Text_FieldTutorTaught:
	.string "There you go! Come back any time\n"
	.string "you want {STR_VAR_2} taught again.$"

Ascension_Text_FieldTutorDeclined:
	.string "No problem. Come back any time\n"
	.string "you want {STR_VAR_2} taught.$"

@ Pokémon Ascension F052b (D101): after a giver has left, someone in the nearest town
@ teaches the move (Fly: Fortree, Dive: Mossdeep, Waterfall: Sootopolis; Strength: Wanda's
@ boyfriend in Verdanturf). They need the player to hold the key item. Late game, the Move
@ Master in Ever Grande teaches every former HM move whose key item the player holds.
Ascension_EventScript_FlyTutor::
	lock
	faceplayer
	setvar VAR_0x8009, MOVE_FLY
	checkitem ITEM_TELEPORTER
	goto_if_eq VAR_RESULT, FALSE, Ascension_EventScript_FlyTutorNoItem
	msgbox Ascension_Text_FlyTutorIntro, MSGBOX_DEFAULT
	call Ascension_EventScript_FieldMoveTutor
	release
	end

Ascension_EventScript_FlyTutorNoItem::
	msgbox Ascension_Text_FlyTutorNoItem, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_DiveTutor::
	lock
	faceplayer
	setvar VAR_0x8009, MOVE_DIVE
	checkitem ITEM_SCUBA_GEAR
	goto_if_eq VAR_RESULT, FALSE, Ascension_EventScript_DiveTutorNoItem
	msgbox Ascension_Text_DiveTutorIntro, MSGBOX_DEFAULT
	call Ascension_EventScript_FieldMoveTutor
	release
	end

Ascension_EventScript_DiveTutorNoItem::
	msgbox Ascension_Text_DiveTutorNoItem, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_WaterfallTutor::
	lock
	faceplayer
	setvar VAR_0x8009, MOVE_WATERFALL
	checkitem ITEM_JETPACK
	goto_if_eq VAR_RESULT, FALSE, Ascension_EventScript_WaterfallTutorNoItem
	msgbox Ascension_Text_WaterfallTutorIntro, MSGBOX_DEFAULT
	call Ascension_EventScript_FieldMoveTutor
	release
	end

Ascension_EventScript_WaterfallTutorNoItem::
	msgbox Ascension_Text_WaterfallTutorNoItem, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_MoveMaster::
	lock
	faceplayer
	msgbox Ascension_Text_MoveMasterIntro, MSGBOX_DEFAULT
	setvar VAR_0x800A, 0   @ how many moves are on offer
	checkitem ITEM_SHEARS
	call_if_eq VAR_RESULT, TRUE, Ascension_EventScript_MoveMasterPushCut
	checkitem ITEM_LANTERN
	call_if_eq VAR_RESULT, TRUE, Ascension_EventScript_MoveMasterPushFlash
	checkitem ITEM_PICKAXE
	call_if_eq VAR_RESULT, TRUE, Ascension_EventScript_MoveMasterPushRockSmash
	checkitem ITEM_HAND_TRUCK
	call_if_eq VAR_RESULT, TRUE, Ascension_EventScript_MoveMasterPushStrength
	checkitem ITEM_SURFBOARD
	call_if_eq VAR_RESULT, TRUE, Ascension_EventScript_MoveMasterPushSurf
	checkitem ITEM_TELEPORTER
	call_if_eq VAR_RESULT, TRUE, Ascension_EventScript_MoveMasterPushFly
	checkitem ITEM_SCUBA_GEAR
	call_if_eq VAR_RESULT, TRUE, Ascension_EventScript_MoveMasterPushDive
	checkitem ITEM_JETPACK
	call_if_eq VAR_RESULT, TRUE, Ascension_EventScript_MoveMasterPushWaterfall
	goto_if_eq VAR_0x800A, 0, Ascension_EventScript_MoveMasterNoItems
	dynmultipush Ascension_Text_MoveMasterCancel, 9   @ not 0: the list starts on id 0, i.e. on the first move
	message Ascension_Text_MoveMasterWhich
	waitmessage
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	switch VAR_RESULT
	case 1, Ascension_EventScript_MoveMasterCut
	case 2, Ascension_EventScript_MoveMasterFlash
	case 3, Ascension_EventScript_MoveMasterRockSmash
	case 4, Ascension_EventScript_MoveMasterStrength
	case 5, Ascension_EventScript_MoveMasterSurf
	case 6, Ascension_EventScript_MoveMasterFly
	case 7, Ascension_EventScript_MoveMasterDive
	case 8, Ascension_EventScript_MoveMasterWaterfall
	msgbox Ascension_Text_MoveMasterBye, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_MoveMasterNoItems::
	msgbox Ascension_Text_MoveMasterNoItems, MSGBOX_DEFAULT
	release
	end

Ascension_EventScript_MoveMasterPushCut::
	dynmultipush Ascension_Text_MoveCut, 1
	addvar VAR_0x800A, 1
	return
Ascension_EventScript_MoveMasterPushFlash::
	dynmultipush Ascension_Text_MoveFlash, 2
	addvar VAR_0x800A, 1
	return
Ascension_EventScript_MoveMasterPushRockSmash::
	dynmultipush Ascension_Text_MoveRockSmash, 3
	addvar VAR_0x800A, 1
	return
Ascension_EventScript_MoveMasterPushStrength::
	dynmultipush Ascension_Text_MoveStrength, 4
	addvar VAR_0x800A, 1
	return
Ascension_EventScript_MoveMasterPushSurf::
	dynmultipush Ascension_Text_MoveSurf, 5
	addvar VAR_0x800A, 1
	return
Ascension_EventScript_MoveMasterPushFly::
	dynmultipush Ascension_Text_MoveFly, 6
	addvar VAR_0x800A, 1
	return
Ascension_EventScript_MoveMasterPushDive::
	dynmultipush Ascension_Text_MoveDive, 7
	addvar VAR_0x800A, 1
	return
Ascension_EventScript_MoveMasterPushWaterfall::
	dynmultipush Ascension_Text_MoveWaterfall, 8
	addvar VAR_0x800A, 1
	return

Ascension_EventScript_MoveMasterCut::
	setvar VAR_0x8009, MOVE_CUT
	goto Ascension_EventScript_MoveMasterTeach
Ascension_EventScript_MoveMasterFlash::
	setvar VAR_0x8009, MOVE_FLASH
	goto Ascension_EventScript_MoveMasterTeach
Ascension_EventScript_MoveMasterRockSmash::
	setvar VAR_0x8009, MOVE_ROCK_SMASH
	goto Ascension_EventScript_MoveMasterTeach
Ascension_EventScript_MoveMasterStrength::
	setvar VAR_0x8009, MOVE_STRENGTH
	goto Ascension_EventScript_MoveMasterTeach
Ascension_EventScript_MoveMasterSurf::
	setvar VAR_0x8009, MOVE_SURF
	goto Ascension_EventScript_MoveMasterTeach
Ascension_EventScript_MoveMasterFly::
	setvar VAR_0x8009, MOVE_FLY
	goto Ascension_EventScript_MoveMasterTeach
Ascension_EventScript_MoveMasterDive::
	setvar VAR_0x8009, MOVE_DIVE
	goto Ascension_EventScript_MoveMasterTeach
Ascension_EventScript_MoveMasterWaterfall::
	setvar VAR_0x8009, MOVE_WATERFALL
Ascension_EventScript_MoveMasterTeach::
	call Ascension_EventScript_FieldMoveTutorTeach
	release
	end

Ascension_Text_FlyTutorIntro:
	.string "I saw a Trainer on Route 119 teach\n"
	.string "FLY. I picked it up myself!$"

Ascension_Text_FlyTutorNoItem:
	.string "With a Teleporter you'd zip from town\n"
	.string "to town. I'd teach FLY to go with it.$"

Ascension_Text_DiveTutorIntro:
	.string "STEVEN taught me how to DIVE. I can\n"
	.string "pass it on.$"

Ascension_Text_DiveTutorNoItem:
	.string "The sea floor here is amazing, but\n"
	.string "you need Scuba Gear to see it.$"

Ascension_Text_WaterfallTutorIntro:
	.string "I watched WALLACE climb a waterfall\n"
	.string "and copied him. I can teach it!$"

Ascension_Text_WaterfallTutorNoItem:
	.string "Waterfalls are no trouble with a\n"
	.string "Jetpack. Come back if you get one.$"

Ascension_Text_MoveMasterIntro:
	.string "I am the MOVE MASTER.\p"
	.string "In my day, moves like CUT and SURF\n"
	.string "were taught by a special machine…\p"
	.string "A Hidden… something. I forget the\n"
	.string "name. These days, I teach them myself.$"

Ascension_Text_MoveMasterWhich:
	.string "Which move shall I teach?$"

Ascension_Text_MoveMasterNoItems:
	.string "Come back when you carry the tools\n"
	.string "for such moves.$"

Ascension_Text_MoveMasterBye:
	.string "Come back any time.$"

Ascension_Text_MoveMasterCancel:
	.string "Nothing$"
Ascension_Text_MoveCut:
	.string "Cut$"
Ascension_Text_MoveFlash:
	.string "Flash$"
Ascension_Text_MoveRockSmash:
	.string "Rock Smash$"
Ascension_Text_MoveStrength:
	.string "Strength$"
Ascension_Text_MoveSurf:
	.string "Surf$"
Ascension_Text_MoveFly:
	.string "Fly$"
Ascension_Text_MoveDive:
	.string "Dive$"
Ascension_Text_MoveWaterfall:
	.string "Waterfall$"
