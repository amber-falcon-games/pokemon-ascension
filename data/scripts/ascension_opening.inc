@ Pokémon Ascension F038a (D054-2a): a faster opening. Mom meets you at the truck with one line, the
@ clock is set for you, and you're free in Littleroot straight away: the twin points you to
@ Prof. Birch on Route 101. The house, clock and rival scenes are skipped; their flags and vars are set
@ as if they had played (the same set the dev checkpoints use), so later scripts don't notice.

@ Called from LittlerootTown_EventScript_StepOffTruck{Male,Female} with VAR_0x8004/5 = the house door.
Ascension_Opening_StepOffTruck::
	delay 15
	playse SE_LEDGE
	applymovement LOCALID_PLAYER, LittlerootTown_Movement_PlayerStepOffTruck
	waitmovement 0
	opendoor VAR_0x8004, VAR_0x8005
	waitdooranim
	addobject LOCALID_LITTLEROOT_MOM
	applymovement LOCALID_LITTLEROOT_MOM, LittlerootTown_Movement_MomExitHouse
	waitmovement 0
	closedoor VAR_0x8004, VAR_0x8005
	waitdooranim
	delay 10
	applymovement LOCALID_LITTLEROOT_MOM, LittlerootTown_Movement_MomApproachPlayerAtTruck
	waitmovement 0
	msgbox Ascension_Opening_Text_MomWelcome, MSGBOX_DEFAULT
	@ 0.11.0 playtest (D112): Mom hands over the Running Shoes here, not Birch after the rescue.
	playfanfare MUS_OBTAIN_ITEM
	message LittlerootTown_Text_SwitchShoesWithRunningShoes
	waitfanfare
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setflag FLAG_SYS_B_DASH
	msgbox LittlerootTown_Text_ExplainRunningShoes, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_LITTLEROOT_MOM, LittlerootTown_Movement_MomApproachDoor
	waitmovement 0
	opendoor VAR_0x8004, VAR_0x8005
	waitdooranim
	applymovement LOCALID_LITTLEROOT_MOM, LittlerootTown_Movement_MomEnterHouse
	waitmovement 0
	removeobject LOCALID_LITTLEROOT_MOM
	closedoor VAR_0x8004, VAR_0x8005
	waitdooranim
	call Ascension_Opening_SetIntroDone
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_FAT_MAN
	clearflag FLAG_HIDE_MAP_NAME_POPUP
	releaseall
	end

Ascension_Opening_Text_MomWelcome:
	.string "MOM: {PLAYER}, we're here!\n"
	.string "Welcome to LITTLEROOT TOWN!\p"
	.string "The movers are unpacking, and I've\n"
	.string "set the clock in your room.\p"
	.string "Go and say hello to PROF. BIRCH!\n"
	.string "His lab is just down the road.\p"
	.string "Oh, and wear these. They'll get you\n"
	.string "there in no time!$"

@ ---------------------------------------------------------------- intro state (shared with the dev checkpoints)
Ascension_Opening_SetIntroDone::
	checkplayergender
	call_if_eq VAR_RESULT, MALE, Ascension_Opening_SetIntroMale
	call_if_eq VAR_RESULT, FEMALE, Ascension_Opening_SetIntroFemale
	@ LittlerootTown: Mom shows you into the house
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MOM_OUTSIDE
	setflag FLAG_VISITED_LITTLEROOT_TOWN
	@ players_house.inc: clock set, movers' Vigoroth gone, Petalburg Gym broadcast watched
	setflag FLAG_SET_WALL_CLOCK
	setflag FLAG_HIDE_LITTLEROOT_TOWN_PLAYERS_HOUSE_VIGOROTH_1
	setflag FLAG_HIDE_LITTLEROOT_TOWN_PLAYERS_HOUSE_VIGOROTH_2
	setflag FLAG_SYS_TV_HOME
	setvar VAR_LITTLEROOT_INTRO_STATE, 7
	@ Rival's house: met rival's mom, met rival upstairs
	setflag FLAG_MET_RIVAL_MOM
	setvar VAR_LITTLEROOT_RIVAL_STATE, 3
	setvar VAR_LITTLEROOT_TOWN_STATE, 1
	return

@ InsideOfTruck_EventScript_SetIntroFlagsMale + LittlerootTown truck + MaysHouse rival visit
Ascension_Opening_SetIntroMale::
	setrespawn HEAL_LOCATION_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_TRUCK
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_SIBLING
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F_POKE_BALL
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_TRUCK
	setvar VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 2
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MAY
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_2F_POKE_BALL
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_BEDROOM
	return

@ InsideOfTruck_EventScript_SetIntroFlagsFemale + LittlerootTown truck + BrendansHouse rival visit
Ascension_Opening_SetIntroFemale::
	setrespawn HEAL_LOCATION_LITTLEROOT_TOWN_MAYS_HOUSE_2F
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_MOM
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_TRUCK
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_SIBLING
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_2F_POKE_BALL
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_TRUCK
	setvar VAR_LITTLEROOT_HOUSES_STATE_MAY, 2
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_BRENDAN
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F_POKE_BALL
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_BEDROOM
	return


@ ---------------------------------------------------------------- F038c (D054-4a): no backtracking
@ Birch hands over everything in the lab after the rescue (Pokédex and Poké Balls; Mom gives the
@ Running Shoes at the truck, D112), and the rival waits in Oldale on your way north instead of up the
@ Route 103 dead end. The skipped scenes' vars and flags are set as they would have been.
Ascension_Opening_LabSendOff::
	msgbox Ascension_Opening_Text_BirchSendOff, MSGBOX_DEFAULT
	call LittlerootTown_ProfessorBirchsLab_EventScript_ReceivePokedex
	msgbox LittlerootTown_ProfessorBirchsLab_Text_ExplainPokedex, MSGBOX_DEFAULT
	giveitem ITEM_POKE_BALL, 5
	msgbox Ascension_Opening_Text_BirchRivalAhead, MSGBOX_DEFAULT
	closemessage
	@ Route 103 rival battle and the return to the lab: skipped (the rival waits in Oldale)
	setflag FLAG_HIDE_ROUTE_103_RIVAL
	clearflag FLAG_HIDE_ROUTE_101_BOY
	setvar VAR_OLDALE_RIVAL_STATE, 1
	clearflag FLAG_HIDE_OLDALE_TOWN_RIVAL
	@ Pokédex event and Mom's running shoes
	setvar VAR_BIRCH_LAB_STATE, 5
	setflag FLAG_ADVENTURE_STARTED
	setvar VAR_OLDALE_TOWN_STATE, 1
	setvar VAR_LITTLEROOT_RIVAL_STATE, 4
	setvar VAR_LITTLEROOT_TOWN_STATE, 4
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MOM_OUTSIDE
	releaseall
	end

@ Called from OldaleTown_EventScript_ShowRivalMessage while the first rival battle hasn't happened.
Ascension_Opening_OldaleRivalBattle::
	checkplayergender
	goto_if_eq VAR_RESULT, FEMALE, Ascension_Opening_OldaleBrendan
	msgbox Ascension_Opening_Text_MayChallenge, MSGBOX_DEFAULT
	switch VAR_STARTER_MON
	case 0, Ascension_Opening_OldaleMayTreecko
	case 1, Ascension_Opening_OldaleMayTorchic
	case 2, Ascension_Opening_OldaleMayMudkip
	end
Ascension_Opening_OldaleMayTreecko::
	trainerbattle_no_intro TRAINER_MAY_ROUTE_103_TREECKO, Route103_Text_MayDefeated
	goto Ascension_Opening_OldaleMayAfter
Ascension_Opening_OldaleMayTorchic::
	trainerbattle_no_intro TRAINER_MAY_ROUTE_103_TORCHIC, Route103_Text_MayDefeated
	goto Ascension_Opening_OldaleMayAfter
Ascension_Opening_OldaleMayMudkip::
	trainerbattle_no_intro TRAINER_MAY_ROUTE_103_MUDKIP, Route103_Text_MayDefeated
	goto Ascension_Opening_OldaleMayAfter
Ascension_Opening_OldaleMayAfter::
	msgbox Ascension_Opening_Text_MayAfter, MSGBOX_DEFAULT
	goto Ascension_Opening_OldaleRivalDone

Ascension_Opening_OldaleBrendan::
	msgbox Ascension_Opening_Text_BrendanChallenge, MSGBOX_DEFAULT
	switch VAR_STARTER_MON
	case 0, Ascension_Opening_OldaleBrendanTreecko
	case 1, Ascension_Opening_OldaleBrendanTorchic
	case 2, Ascension_Opening_OldaleBrendanMudkip
	end
Ascension_Opening_OldaleBrendanTreecko::
	trainerbattle_no_intro TRAINER_BRENDAN_ROUTE_103_TREECKO, Route103_Text_BrendanDefeated
	goto Ascension_Opening_OldaleBrendanAfter
Ascension_Opening_OldaleBrendanTorchic::
	trainerbattle_no_intro TRAINER_BRENDAN_ROUTE_103_TORCHIC, Route103_Text_BrendanDefeated
	goto Ascension_Opening_OldaleBrendanAfter
Ascension_Opening_OldaleBrendanMudkip::
	trainerbattle_no_intro TRAINER_BRENDAN_ROUTE_103_MUDKIP, Route103_Text_BrendanDefeated
	goto Ascension_Opening_OldaleBrendanAfter
Ascension_Opening_OldaleBrendanAfter::
	msgbox Ascension_Opening_Text_BrendanAfter, MSGBOX_DEFAULT
	goto Ascension_Opening_OldaleRivalDone

Ascension_Opening_OldaleRivalDone::
	setflag FLAG_DEFEATED_RIVAL_ROUTE103
	goto OldaleTown_EventScript_RivalFinish

Ascension_Opening_Text_BirchSendOff:
	.string "PROF. BIRCH: You were brilliant out\n"
	.string "there, {PLAYER}{KUN}! No time to waste.\p"
	.string "Take this. It's a POKéDEX, a\n"
	.string "high-tech tool that records POKéMON.$"

Ascension_Opening_Text_BirchRivalAhead:
	.string "My kid has gone ahead to OLDALE\n"
	.string "TOWN. Go on, catch up!\p"
	.string "Something tells me the two of you\n"
	.string "will push each other a long way.$"

Ascension_Opening_Text_MayChallenge:
	.string "MAY: There you are, {PLAYER}{KUN}!\n"
	.string "Dad says you saved him. Then let's\l"
	.string "see what you and your POKéMON can do!$"

Ascension_Opening_Text_MayAfter:
	.string "MAY: Wow, you're good! I'm heading\n"
	.string "on ahead. See you down the road!$"

Ascension_Opening_Text_BrendanChallenge:
	.string "BRENDAN: There you are, {PLAYER}!\n"
	.string "Dad says you saved him. Then let's\l"
	.string "see what you and your POKéMON can do!$"

Ascension_Opening_Text_BrendanAfter:
	.string "BRENDAN: Huh, you're good! I'm heading\n"
	.string "on ahead. See you down the road!$"

@ F038c: Wally's catching tutorial is cut short. Dad lends him a ZIGZAGOON and a POKé BALL, Wally
@ sets off alone, and Dad sends you on to Rustboro. The flags and vars the tutorial would have set
@ are set here.
Ascension_Opening_ShortWally::
	msgbox Ascension_Opening_Text_DadLendsZigzagoon, MSGBOX_DEFAULT
	msgbox Ascension_Opening_Text_WallyOffHeGoes, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_GYM_WALLY, PetalburgCity_Gym_Movement_WallyExitGym
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_PETALBURG_GYM_WALLY
	delay 30
	msgbox PetalburgCity_Gym_Text_DadGoCollectBadges, MSGBOX_DEFAULT
	setflag FLAG_HIDE_PETALBURG_CITY_WALLYS_MOM
	setflag FLAG_HIDE_PETALBURG_CITY_WALLY
	setflag FLAG_HIDE_PETALBURG_GYM_WALLY
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BIRCHS_LAB_RIVAL
	special InitBirchState
	setvar VAR_PETALBURG_CITY_STATE, 3
	setvar VAR_PETALBURG_GYM_STATE, 2
	releaseall
	end

Ascension_Opening_Text_DadLendsZigzagoon:
	.string "DAD: Then take my ZIGZAGOON, and\n"
	.string "this POKé BALL.\p"
	.string "The grass on ROUTE 102 is gentle.\n"
	.string "Weaken a POKéMON first, then throw.$"

Ascension_Opening_Text_WallyOffHeGoes:
	.string "WALLY: Th-thank you! I'll do my best!\n"
	.string "I'll show you what I catch!$"
