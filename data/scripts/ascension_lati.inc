@ Pokémon Ascension F039c (D075-3): the roaming Latios or Latias swoops in before its battle.
@ Set up by Ascension_StartRoamerEncounter: VAR_0x8004 the species, VAR_0x8005 the player's facing
@ direction; its sprite (local id 235) waits three tiles ahead.
	.set LOCALID_ASC_ROAMER, 235

Ascension_EventScript_RoamerAppears::
	lockall
	playmoncry VAR_0x8004, CRY_MODE_ENCOUNTER
	call_if_eq VAR_0x8005, DIR_SOUTH, Ascension_EventScript_RoamerFromSouth
	call_if_eq VAR_0x8005, DIR_NORTH, Ascension_EventScript_RoamerFromNorth
	call_if_eq VAR_0x8005, DIR_WEST, Ascension_EventScript_RoamerFromWest
	call_if_eq VAR_0x8005, DIR_EAST, Ascension_EventScript_RoamerFromEast
	waitmoncry
	delay 16
	callnative Ascension_BeginRoamerBattle
	waitstate
	end

Ascension_EventScript_RoamerFromSouth::
	applymovement LOCALID_ASC_ROAMER, Ascension_Movement_RoamerUp
	waitmovement 0
	return

Ascension_EventScript_RoamerFromNorth::
	applymovement LOCALID_ASC_ROAMER, Ascension_Movement_RoamerDown
	waitmovement 0
	return

Ascension_EventScript_RoamerFromWest::
	applymovement LOCALID_ASC_ROAMER, Ascension_Movement_RoamerRight
	waitmovement 0
	return

Ascension_EventScript_RoamerFromEast::
	applymovement LOCALID_ASC_ROAMER, Ascension_Movement_RoamerLeft
	waitmovement 0
	return

Ascension_Movement_RoamerUp:
	walk_fast_up
	walk_fast_up
	step_end

Ascension_Movement_RoamerDown:
	walk_fast_down
	walk_fast_down
	step_end

Ascension_Movement_RoamerRight:
	walk_fast_right
	walk_fast_right
	step_end

Ascension_Movement_RoamerLeft:
	walk_fast_left
	walk_fast_left
	step_end
