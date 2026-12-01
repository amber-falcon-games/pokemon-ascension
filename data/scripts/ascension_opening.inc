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
	.string "His lab is just down the road.$"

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

