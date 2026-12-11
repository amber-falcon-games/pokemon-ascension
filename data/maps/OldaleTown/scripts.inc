OldaleTown_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, OldaleTown_OnTransition
	.byte 0

OldaleTown_OnTransition:
	call Common_EventScript_SetupRivalGfxId
	setflag FLAG_VISITED_OLDALE_TOWN
	@ Pokémon Ascension F035a (E03, D058c): the footprints man never blocks the west road (the
	@ vanilla BlockWestEntrance and its coord trigger are off); talking to him gives the mystery hint.
	call_if_unset FLAG_RECEIVED_POTION_OLDALE, OldaleTown_EventScript_MoveMartEmployee
	call OldaleTown_EventScript_SetOldaleState
	call Ascension_Oldale_EventScript_FootprintsManState
	end

@ Pokémon Ascension (owner playtest 2026-12-09): until he has told the player what he saw, the
@ footprints man is on Route 101, in the woodland gap. Entering town from the south, the player is
@ chased down by him (VAR_TEMP_2 = 1 turns the row-16 triggers on), but only once the player has
@ met him there (FLAG_ASC_FOOTPRINTS_MET: talked to him, or he stopped them at the gap). FLAG_TEMP_2
@ hides him here.
Ascension_Oldale_EventScript_FootprintsManState::
	goto_if_set FLAG_ASC_FOOTPRINTS_TOLD, Ascension_Oldale_EventScript_FootprintsManHere
	goto_if_set FLAG_ASC_HOLLOW_RESOLVED, Ascension_Oldale_EventScript_FootprintsManHere
	setflag FLAG_TEMP_2
	call_if_set FLAG_ASC_FOOTPRINTS_MET, Ascension_Oldale_EventScript_ChasePending
Ascension_Oldale_EventScript_FootprintsManHere::
	return

Ascension_Oldale_EventScript_ChasePending::
	setvar VAR_TEMP_2, 1
	return

Ascension_Oldale_EventScript_FootprintsChase::
	lockall
	getplayerxy VAR_0x8008, VAR_0x8009
	playse SE_PIN
	msgbox Ascension_Oldale_Text_WaitUp, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	@ He comes running up the road from Route 101, to the tile behind the player.
	setobjectxyperm LOCALID_FOOTPRINTS_MAN, VAR_0x8008, 22
	clearflag FLAG_TEMP_2
	addobject LOCALID_FOOTPRINTS_MAN
	applymovement LOCALID_FOOTPRINTS_MAN, Ascension_Oldale_Movement_RunUpBehind
	waitmovement 0
	msgbox Ascension_Oldale_Text_ISawIt, MSGBOX_DEFAULT
	closemessage
	@ Then he goes to his usual place in town (8,9), facing right.
	call_if_eq VAR_0x8008, 4, Ascension_Oldale_EventScript_ManToSpotFrom4
	call_if_eq VAR_0x8008, 9, Ascension_Oldale_EventScript_ManToSpotFrom9
	call_if_eq VAR_0x8008, 10, Ascension_Oldale_EventScript_ManToSpotFrom10
	call_if_eq VAR_0x8008, 11, Ascension_Oldale_EventScript_ManToSpotFrom11
	call_if_eq VAR_0x8008, 12, Ascension_Oldale_EventScript_ManToSpotFrom12
	call_if_eq VAR_0x8008, 13, Ascension_Oldale_EventScript_ManToSpotFrom13
	setobjectxyperm LOCALID_FOOTPRINTS_MAN, 8, 9
	setflag FLAG_ASC_FOOTPRINTS_TOLD
	setvar VAR_TEMP_2, 0
	releaseall
	end

Ascension_Oldale_EventScript_ManToSpotFrom4::
	applymovement LOCALID_FOOTPRINTS_MAN, Ascension_Oldale_Movement_ManToSpotFrom4
	waitmovement 0
	return

Ascension_Oldale_EventScript_ManToSpotFrom9::
	applymovement LOCALID_FOOTPRINTS_MAN, Ascension_Oldale_Movement_ManToSpotFrom9
	waitmovement 0
	return

Ascension_Oldale_EventScript_ManToSpotFrom10::
	applymovement LOCALID_FOOTPRINTS_MAN, Ascension_Oldale_Movement_ManToSpotFrom10
	waitmovement 0
	return

Ascension_Oldale_EventScript_ManToSpotFrom11::
	applymovement LOCALID_FOOTPRINTS_MAN, Ascension_Oldale_Movement_ManToSpotFrom11
	waitmovement 0
	return

Ascension_Oldale_EventScript_ManToSpotFrom12::
	applymovement LOCALID_FOOTPRINTS_MAN, Ascension_Oldale_Movement_ManToSpotFrom12
	waitmovement 0
	return

Ascension_Oldale_EventScript_ManToSpotFrom13::
	applymovement LOCALID_FOOTPRINTS_MAN, Ascension_Oldale_Movement_ManToSpotFrom13
	waitmovement 0
	return

@ From y 22 (below the town) to y 17, behind the player on row 16.
Ascension_Oldale_Movement_RunUpBehind:
	walk_faster_up
	walk_faster_up
	walk_faster_up
	walk_faster_up
	walk_faster_up
	emote_exclamation_mark
	step_end

@ From (x, 17) up an open column of the road (9 to 12) to row 10, then to (8,9).
Ascension_Oldale_Movement_ManToSpotFrom4:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_fast_up
	face_right
	step_end

Ascension_Oldale_Movement_ManToSpotFrom9:
	walk_fast_right
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_fast_left
	walk_fast_up
	face_right
	step_end

Ascension_Oldale_Movement_ManToSpotFrom10:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_fast_up
	face_right
	step_end

Ascension_Oldale_Movement_ManToSpotFrom11:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_fast_left
	walk_fast_up
	face_right
	step_end

Ascension_Oldale_Movement_ManToSpotFrom12:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_up
	face_right
	step_end

Ascension_Oldale_Movement_ManToSpotFrom13:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_up
	face_right
	step_end

@ This script seems pointless because nothing uses VAR_OLDALE_TOWN_STATE
OldaleTown_EventScript_SetOldaleState::
	setvar VAR_OLDALE_TOWN_STATE, 1
	return

OldaleTown_EventScript_BlockWestEntrance::
	setobjectxyperm LOCALID_FOOTPRINTS_MAN, 1, 11
	setobjectmovementtype LOCALID_FOOTPRINTS_MAN, MOVEMENT_TYPE_FACE_LEFT
	return

OldaleTown_EventScript_MoveMartEmployee::
	setobjectxyperm LOCALID_OLDALE_MART_EMPLOYEE, 13, 14
	setobjectmovementtype LOCALID_OLDALE_MART_EMPLOYEE, MOVEMENT_TYPE_FACE_DOWN
	return

OldaleTown_EventScript_TownSign::
	msgbox OldaleTown_Text_TownSign, MSGBOX_SIGN
	end

OldaleTown_EventScript_Girl::
	msgbox OldaleTown_Text_SavingMyProgress, MSGBOX_NPC
	end

OldaleTown_EventScript_MartEmployee::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_POTION_OLDALE, OldaleTown_EventScript_ExplainPotion
	goto_if_set FLAG_TEMP_1, OldaleTown_EventScript_ExplainPotion
	setflag FLAG_TEMP_1
	playbgm MUS_FOLLOW_ME, FALSE
	msgbox OldaleTown_Text_IWorkAtPokemonMart, MSGBOX_DEFAULT
	closemessage
	switch VAR_FACING
	case DIR_SOUTH, OldaleTown_EventScript_GoToMartSouth
	case DIR_NORTH, OldaleTown_EventScript_GoToMartNorth
	case DIR_EAST, OldaleTown_EventScript_GoToMartEast
	end

OldaleTown_EventScript_GoToMartSouth::
	applymovement LOCALID_OLDALE_MART_EMPLOYEE, OldaleTown_Movement_EmployeeSouth
	applymovement LOCALID_PLAYER, OldaleTown_Movement_PlayerSouth
	waitmovement 0
	goto OldaleTown_EventScript_ExplainPokemonMart
	end

OldaleTown_EventScript_GoToMartNorth::
	applymovement LOCALID_OLDALE_MART_EMPLOYEE, OldaleTown_Movement_EmployeeNorth
	applymovement LOCALID_PLAYER, OldaleTown_Movement_PlayerNorth
	waitmovement 0
	goto OldaleTown_EventScript_ExplainPokemonMart
	end

OldaleTown_EventScript_GoToMartEast::
	applymovement LOCALID_PLAYER, OldaleTown_Movement_PlayerEast
	applymovement LOCALID_OLDALE_MART_EMPLOYEE, OldaleTown_Movement_EmployeeEast
	waitmovement 0
	goto OldaleTown_EventScript_ExplainPokemonMart
	end

OldaleTown_EventScript_ExplainPokemonMart::
	msgbox OldaleTown_Text_ThisIsAPokemonMart, MSGBOX_DEFAULT
	giveitem ITEM_POTION
	goto_if_eq VAR_RESULT, FALSE, OldaleTown_EventScript_BagIsFull
	msgbox OldaleTown_Text_PotionExplanation, MSGBOX_DEFAULT
	setflag FLAG_RECEIVED_POTION_OLDALE
	fadedefaultbgm
	release
	end

OldaleTown_EventScript_ExplainPotion::
	msgbox OldaleTown_Text_PotionExplanation, MSGBOX_DEFAULT
	release
	end

OldaleTown_EventScript_BagIsFull::
	msgbox gText_TooBadBagIsFull, MSGBOX_DEFAULT
	fadedefaultbgm
	release
	end

OldaleTown_Movement_EmployeeEast:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_in_place_faster_down
	step_end

OldaleTown_Movement_EmployeeSouth:
	walk_left
	walk_up
	walk_up
	walk_right
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_in_place_faster_down
	step_end

OldaleTown_Movement_EmployeeNorth:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_in_place_faster_down
	step_end

OldaleTown_Movement_Unknown1:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	delay_8
	walk_in_place_faster_down
	step_end

OldaleTown_Movement_PlayerEast:
	walk_right
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

OldaleTown_Movement_PlayerSouth:
	delay_16
	delay_16
	delay_16
	delay_16
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

OldaleTown_Movement_PlayerNorth:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

OldaleTown_Movement_Unknown2:
	walk_left
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

OldaleTown_EventScript_FootprintsMan::
	lock
	faceplayer
	call_if_unset FLAG_ASC_HOLLOW_RESOLVED, Ascension_Oldale_EventScript_Glimpse   @ Pokémon Ascension F035a (E03)
	call_if_set FLAG_ASC_HOLLOW_RESOLVED, Ascension_Oldale_EventScript_FoundIt
	closemessage
	applymovement LOCALID_FOOTPRINTS_MAN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	release
	end

Ascension_Oldale_EventScript_Glimpse::
	msgbox Ascension_Oldale_Text_StrangeFootprints, MSGBOX_DEFAULT
	return

Ascension_Oldale_EventScript_FoundIt::
	msgbox Ascension_Oldale_Text_FoundIt, MSGBOX_DEFAULT
	return

OldaleTown_EventScript_BlockedPath::
	lockall
	applymovement LOCALID_PLAYER, OldaleTown_Movement_PlayerStepBack
	applymovement LOCALID_FOOTPRINTS_MAN, OldaleTown_Movement_BackUp
	waitmovement 0
	msgbox OldaleTown_Text_WaitDontComeInHere, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_FOOTPRINTS_MAN, OldaleTown_Movement_ReturnToOriginalPosition
	waitmovement 0
	releaseall
	end

OldaleTown_EventScript_NotBlockingPath::
	msgbox OldaleTown_Text_FinishedSketchingFootprints, MSGBOX_DEFAULT
	release
	end

OldaleTown_EventScript_Rival::
	lockall
	applymovement LOCALID_OLDALE_RIVAL, Common_Movement_FacePlayer
	waitmovement 0
	setvar VAR_0x8009, 0
	goto OldaleTown_EventScript_ShowRivalMessage
	end

OldaleTown_EventScript_RivalTrigger1::
	lockall
	applymovement LOCALID_OLDALE_RIVAL, OldaleTown_Movement_RivalApproachPlayer1
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	setvar VAR_0x8009, 1
	goto OldaleTown_EventScript_ShowRivalMessage
	end

OldaleTown_EventScript_RivalTrigger2::
	lockall
	applymovement LOCALID_OLDALE_RIVAL, OldaleTown_Movement_RivalApproachPlayer2
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	setvar VAR_0x8009, 1
	goto OldaleTown_EventScript_ShowRivalMessage
	end

OldaleTown_EventScript_RivalTrigger3::
	lockall
	applymovement LOCALID_OLDALE_RIVAL, OldaleTown_Movement_RivalApproachPlayer3
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	setvar VAR_0x8009, 1
	goto OldaleTown_EventScript_ShowRivalMessage
	end

OldaleTown_EventScript_ShowRivalMessage::
	goto_if_unset FLAG_DEFEATED_RIVAL_ROUTE103, Ascension_Opening_OldaleRivalBattle   @ Pokémon Ascension F038c
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, OldaleTown_EventScript_ShowMayMessage
	goto_if_eq VAR_RESULT, FEMALE, OldaleTown_EventScript_ShowBrendanMessage
	end

OldaleTown_EventScript_ShowMayMessage::
	msgbox OldaleTown_Text_MayLetsGoBack, MSGBOX_DEFAULT
	goto OldaleTown_EventScript_RivalFinish
	end

OldaleTown_EventScript_ShowBrendanMessage::
	msgbox OldaleTown_Text_BrendanLetsGoBack, MSGBOX_DEFAULT
	goto OldaleTown_EventScript_RivalFinish
	end

@ Pokémon Ascension (owner playtest 0.10.0): the rival heads on ahead, west to Petalburg: up to
@ row 11 and along it off the west edge (she stands above the player on row 15).
OldaleTown_EventScript_RivalFinish::
	closemessage
	getplayerxy VAR_0x8008, VAR_0x8009
	call_if_eq VAR_0x8008, 4, Ascension_Oldale_EventScript_RivalExitFrom4
	call_if_eq VAR_0x8008, 9, Ascension_Oldale_EventScript_RivalExitFrom9
	call_if_eq VAR_0x8008, 10, Ascension_Oldale_EventScript_RivalExitFrom10
	call_if_eq VAR_0x8008, 11, Ascension_Oldale_EventScript_RivalExitFrom11
	call_if_eq VAR_0x8008, 12, Ascension_Oldale_EventScript_RivalExitFrom12
	call_if_eq VAR_0x8008, 13, Ascension_Oldale_EventScript_RivalExitFrom13
	removeobject LOCALID_OLDALE_RIVAL
	setvar VAR_OLDALE_RIVAL_STATE, 2
	setflag FLAG_HIDE_OLDALE_TOWN_RIVAL
	@ The footprints man's chase shares this row: it follows straight on when it is due.
	goto_if_eq VAR_TEMP_2, 1, Ascension_Oldale_EventScript_FootprintsChase
	releaseall
	end

@ Pokémon Ascension (owner playtest 0.10.0): the rival waits in the square at (10,13), where the
@ player sees her coming up from Route 101 (she used to appear on the border row as the player
@ crossed it). On row 16 she spots the player and comes down to the tile above them.
Ascension_Oldale_EventScript_RivalSpots::
	lockall
	getplayerxy VAR_0x8008, VAR_0x8009
	playse SE_PIN
	applymovement LOCALID_OLDALE_RIVAL, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_OLDALE_RIVAL, Common_Movement_Delay48
	waitmovement 0
	call_if_eq VAR_0x8008, 4, Ascension_Oldale_EventScript_RivalTo4
	call_if_eq VAR_0x8008, 9, Ascension_Oldale_EventScript_RivalTo9
	call_if_eq VAR_0x8008, 10, Ascension_Oldale_EventScript_RivalTo10
	call_if_eq VAR_0x8008, 11, Ascension_Oldale_EventScript_RivalTo11
	call_if_eq VAR_0x8008, 12, Ascension_Oldale_EventScript_RivalTo12
	call_if_eq VAR_0x8008, 13, Ascension_Oldale_EventScript_RivalTo13
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	goto OldaleTown_EventScript_ShowRivalMessage
	end

Ascension_Oldale_EventScript_RivalTo4::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalTo4
	waitmovement 0
	return

Ascension_Oldale_EventScript_RivalExitFrom4::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalExitFrom4
	waitmovement 0
	return

Ascension_Oldale_Movement_RivalTo4:
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	walk_down
	face_down
	step_end

Ascension_Oldale_Movement_RivalExitFrom4:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Ascension_Oldale_EventScript_RivalTo9::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalTo9
	waitmovement 0
	return

Ascension_Oldale_EventScript_RivalExitFrom9::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalExitFrom9
	waitmovement 0
	return

Ascension_Oldale_Movement_RivalTo9:
	walk_down
	walk_down
	walk_left
	face_down
	step_end

Ascension_Oldale_Movement_RivalExitFrom9:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Ascension_Oldale_EventScript_RivalTo10::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalTo10
	waitmovement 0
	return

Ascension_Oldale_EventScript_RivalExitFrom10::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalExitFrom10
	waitmovement 0
	return

Ascension_Oldale_Movement_RivalTo10:
	walk_down
	walk_down
	face_down
	step_end

Ascension_Oldale_Movement_RivalExitFrom10:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Ascension_Oldale_EventScript_RivalTo11::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalTo11
	waitmovement 0
	return

Ascension_Oldale_EventScript_RivalExitFrom11::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalExitFrom11
	waitmovement 0
	return

Ascension_Oldale_Movement_RivalTo11:
	walk_down
	walk_down
	walk_right
	face_down
	step_end

Ascension_Oldale_Movement_RivalExitFrom11:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Ascension_Oldale_EventScript_RivalTo12::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalTo12
	waitmovement 0
	return

Ascension_Oldale_EventScript_RivalExitFrom12::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalExitFrom12
	waitmovement 0
	return

Ascension_Oldale_Movement_RivalTo12:
	walk_down
	walk_down
	walk_right
	walk_right
	face_down
	step_end

Ascension_Oldale_Movement_RivalExitFrom12:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Ascension_Oldale_EventScript_RivalTo13::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalTo13
	waitmovement 0
	return

Ascension_Oldale_EventScript_RivalExitFrom13::
	applymovement LOCALID_OLDALE_RIVAL, Ascension_Oldale_Movement_RivalExitFrom13
	waitmovement 0
	return

Ascension_Oldale_Movement_RivalTo13:
	walk_down
	walk_down
	walk_right
	walk_right
	walk_right
	face_down
	step_end

Ascension_Oldale_Movement_RivalExitFrom13:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

OldaleTown_EventScript_DoExitMovement1::
	goto_if_ne VAR_FACING, DIR_SOUTH, OldaleTown_EventScript_DoExitMovement2
	applymovement LOCALID_OLDALE_RIVAL, OldaleTown_Movement_RivalExit
	waitmovement 0
	return

OldaleTown_EventScript_DoExitMovement2::
	applymovement LOCALID_PLAYER, OldaleTown_Movement_WatchRivalExit
	applymovement LOCALID_OLDALE_RIVAL, OldaleTown_Movement_RivalExit
	waitmovement 0
	return

OldaleTown_Movement_RivalApproachPlayer1:
	walk_left
	walk_left
	step_end

OldaleTown_Movement_RivalApproachPlayer2:
	walk_left
	step_end

OldaleTown_Movement_RivalApproachPlayer3:
	face_left
	step_end

OldaleTown_Movement_RivalExit:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

OldaleTown_Movement_WatchRivalExit:
	delay_8
	delay_4
	walk_in_place_faster_down
	step_end

OldaleTown_Movement_PlayerStepBack:
	delay_8
	walk_right
	step_end

OldaleTown_Movement_BackUp:
	walk_fast_up
	walk_in_place_faster_left
	lock_facing_direction
	walk_right
	unlock_facing_direction
	step_end

OldaleTown_Movement_ReturnToOriginalPosition:
	walk_down
	walk_left
	step_end

OldaleTown_Text_SavingMyProgress:
	.string "I want to take a rest, so I'm saving my\n"
	.string "progress.$"

OldaleTown_Text_IWorkAtPokemonMart:
	.string "Hi!\n"
	.string "I work at a POKéMON MART.\p"
	.string "Can I get you to come with me?$"

OldaleTown_Text_ThisIsAPokemonMart:
	.string "This is a POKéMON MART.\n"
	.string "Just look for our blue roof.\p"
	.string "We sell a variety of goods including\n"
	.string "POKé BALLS for catching POKéMON.\p"
	.string "Here, I'd like you to have this as\n"
	.string "a promotional item.$"

OldaleTown_Text_PotionExplanation:
	.string "A POTION can be used anytime, so it's\n"
	.string "even more useful than a POKéMON CENTER\l"
	.string "in certain situations.$"

OldaleTown_Text_WaitDontComeInHere:
	.string "Aaaaah! Wait!\n"
	.string "Please don't come in here.\p"
	.string "I just discovered the footprints of\n"
	.string "a rare POKéMON!\p"
	.string "Wait until I finish sketching\n"
	.string "them, okay?$"

@ Pokémon Ascension F035a (E02, Adventure Design): a travelling folklorist, optional. Identity and
@ allegiance are open (not the Convergence visitor); she may reappear in Dewford or Rustboro.
Ascension_Oldale_EventScript_Folklorist::
	msgbox Ascension_Oldale_Text_Folklorist, MSGBOX_NPC
	end

Ascension_Oldale_Text_Folklorist:
	.string "Everyone hurries north to the cities.\n"
	.string "Nobody walks the old trails any more.\p"
	.string "Some paths around here are older than\n"
	.string "the towns. Older than the maps, even.$"

@ Pokémon Ascension F035a (E03, Adventure Design): real tracks that match nothing local. Pays off in
@ F035b (the Route 101 woodland); it promises no place the player can't reach yet.
Ascension_Oldale_Text_StrangeFootprints:
	.string "I still can't stop shaking…\p"
	.string "Tall and pale, like a knight. Arms\n"
	.string "like long, thin blades.\p"
	.string "It went west, off ROUTE 101, into\n"
	.string "the trees. I'm not going back there!$"

@ Owner playtest 2026-12-09: he runs after the player into town, panicked.
Ascension_Oldale_Text_WaitUp:
	.string "Wait! Hey! Wait up!$"

Ascension_Oldale_Text_ISawIt:
	.string "Hah… hah… You! From the road!\n"
	.string "I saw it! I SAW it!\p"
	.string "The POKéMON that made those\n"
	.string "tracks! It was right there!\p"
	.string "Tall and pale, like a knight. Arms\n"
	.string "like long, thin blades.\p"
	.string "It looked straight at me…\n"
	.string "Then, one blink, and it was gone!\p"
	.string "It went west, into the trees off\n"
	.string "ROUTE 101. I'm not going back!\p"
	.string "If you're braver than me… the\n"
	.string "tracks are all yours.$"

@ Owner a049: once Hollow Grove is resolved, he knows the player found it too.
Ascension_Oldale_Text_FoundIt:
	.string "You went into those trees? And you\n"
	.string "saw it too?\p"
	.string "Then I wasn't seeing things!\n"
	.string "I'll finish my sketch from memory.$"

OldaleTown_Text_DiscoveredFootprints:
	.string "I just discovered the footprints of\n"
	.string "a rare POKéMON!\p"
	.string "Wait until I finish sketching\n"
	.string "them, okay?$"

OldaleTown_Text_FinishedSketchingFootprints:
	.string "I finished sketching the footprints of\n"
	.string "a rare POKéMON.\p"
	.string "But it turns out they were only my\n"
	.string "own footprints…$"

OldaleTown_Text_MayLetsGoBack:
	.string "MAY: {PLAYER}{KUN}!\n"
	.string "Over here!\l"
	.string "Let's hurry home!$"

OldaleTown_Text_BrendanLetsGoBack:
	.string "BRENDAN: I'm heading back to my dad's\n"
	.string "LAB now.\l"
	.string "{PLAYER}, you should hustle back, too.$"

OldaleTown_Text_TownSign:
	.string "OLDALE TOWN\n"
	.string "“Where things start off scarce.”$"

