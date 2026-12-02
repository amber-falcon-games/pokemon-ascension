SouthernIsland_Interior_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, SouthernIsland_Interior_OnResume
	map_script MAP_SCRIPT_ON_TRANSITION, SouthernIsland_Interior_OnTransition
	.byte 0

SouthernIsland_Interior_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, SouthernIsland_Interior_EventScript_TryRemoveLati
	end

SouthernIsland_Interior_EventScript_TryRemoveLati::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	removeobject LOCALID_SOUTHERN_ISLAND_LATI
	return

SouthernIsland_Interior_OnTransition:
	call_if_unset FLAG_CAUGHT_LATIAS_OR_LATIOS, SouthernIsland_Interior_EventScript_AscPickLati
	call_if_eq VAR_ROAMER_POKEMON, 0, SouthernIsland_Interior_EventScript_SetUpLatios
	call_if_ne VAR_ROAMER_POKEMON, 0, SouthernIsland_Interior_EventScript_SetUpLatias
	call SouthernIsland_Interior_EventScript_SetUpPlayerGfx
	end

SouthernIsland_Interior_EventScript_SetUpLatios::
	setvar VAR_OBJ_GFX_ID_1, OBJ_EVENT_GFX_LATIOS
	setvar VAR_TEMP_4, SPECIES_LATIOS
	return

SouthernIsland_Interior_EventScript_SetUpLatias::
	setvar VAR_OBJ_GFX_ID_1, OBJ_EVENT_GFX_LATIAS
	setvar VAR_TEMP_4, SPECIES_LATIAS
	return

SouthernIsland_Interior_EventScript_SetUpPlayerGfx::
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, SouthernIsland_Interior_EventScript_SetBrendanGfx
	goto_if_eq VAR_RESULT, FEMALE, SouthernIsland_Interior_EventScript_SetMayGfx
	end

SouthernIsland_Interior_EventScript_SetBrendanGfx::
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL
	return

SouthernIsland_Interior_EventScript_SetMayGfx::
	setvar VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_RIVAL_MAY_NORMAL
	return

SouthernIsland_Interior_EventScript_TryLatiEncounter::
	lockall
	setvar VAR_0x8008, 12  @ Player's Y coordinate. Not read
	goto SouthernIsland_Interior_EventScript_Lati
	end

SouthernIsland_Interior_EventScript_Lati::
	goto_if_set FLAG_TEMP_2, SouthernIsland_Interior_EventScript_Sign
	goto_if_set FLAG_DEFEATED_LATIAS_OR_LATIOS, SouthernIsland_Interior_EventScript_Sign
	goto_if_set FLAG_CAUGHT_LATIAS_OR_LATIOS, SouthernIsland_Interior_EventScript_Sign
	goto_if_unset FLAG_ENABLE_SHIP_SOUTHERN_ISLAND, SouthernIsland_Interior_EventScript_Sign
	setflag FLAG_ENCOUNTERED_LATIAS_OR_LATIOS
	setflag FLAG_TEMP_2
	special SpawnCameraObject
	applymovement LOCALID_CAMERA, SouthernIsland_Interior_Movement_CameraPanUp
	waitmovement 0
	delay 50
	waitse
	playmoncry VAR_TEMP_4, CRY_MODE_NORMAL
	delay 30
	waitmoncry
	addobject LOCALID_SOUTHERN_ISLAND_LATI
	delay 30
	applymovement LOCALID_CAMERA, SouthernIsland_Interior_Movement_CameraPanDown
	applymovement LOCALID_SOUTHERN_ISLAND_LATI, SouthernIsland_Interior_Movement_LatiApproach
	waitmovement 0
	delay 50
	special RemoveCameraObject
	goto SouthernIsland_Interior_EventScript_AscLatiJoins
	end

@ Pokémon Ascension F039b (D073, D075): as in ORAS, the Lati joins you holding its Mega Stone, and
@ Steven gives the Mega Bracelet. Which one comes from Birch's questions; the other starts roaming.
SouthernIsland_Interior_EventScript_AscPickLati::
	callnative Ascension_SetIslandLati
	return

SouthernIsland_Interior_EventScript_AscLatiJoins::
	bufferspeciesname STR_VAR_1, VAR_TEMP_4
	msgbox SouthernIsland_Interior_Text_AscLatiGazes, MSGBOX_DEFAULT
	call_if_eq VAR_ROAMER_POKEMON, 0, SouthernIsland_Interior_EventScript_AscGiveLatios
	call_if_ne VAR_ROAMER_POKEMON, 0, SouthernIsland_Interior_EventScript_AscGiveLatias
	goto_if_eq VAR_RESULT, MON_CANT_GIVE, SouthernIsland_Interior_EventScript_AscNoRoom
	copyvar VAR_0x8008, VAR_RESULT
	removeobject LOCALID_SOUTHERN_ISLAND_LATI
	setflag FLAG_CAUGHT_LATIAS_OR_LATIOS
	playfanfare MUS_OBTAIN_ITEM
	message SouthernIsland_Interior_Text_AscLatiJoined
	waitmessage
	waitfanfare
	call_if_eq VAR_0x8008, MON_GIVEN_TO_PC, SouthernIsland_Interior_EventScript_AscSentToPC
	closemessage
	addobject LOCALID_SOUTHERN_ISLAND_STEVEN
	applymovement LOCALID_SOUTHERN_ISLAND_STEVEN, SouthernIsland_Interior_Movement_AscStevenApproach
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	msgbox SouthernIsland_Interior_Text_AscStevenBracelet, MSGBOX_DEFAULT
	giveitem ITEM_MEGA_RING
	callnative Ascension_StartOtherLatiRoaming
	msgbox SouthernIsland_Interior_Text_AscStevenOtherLati, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SOUTHERN_ISLAND_STEVEN, SouthernIsland_Interior_Movement_AscStevenLeave
	waitmovement 0
	removeobject LOCALID_SOUTHERN_ISLAND_STEVEN
	setflag FLAG_HIDE_SOUTHERN_ISLAND_STEVEN
	releaseall
	end

SouthernIsland_Interior_EventScript_AscGiveLatios::
	givemon SPECIES_LATIOS, 35, ITEM_LATIOSITE
	return

SouthernIsland_Interior_EventScript_AscGiveLatias::
	givemon SPECIES_LATIAS, 35, ITEM_LATIASITE
	return

SouthernIsland_Interior_EventScript_AscSentToPC::
	msgbox SouthernIsland_Interior_Text_AscSentToPC, MSGBOX_DEFAULT
	return

@ Party and boxes full: it flies off, and returns next visit.
SouthernIsland_Interior_EventScript_AscNoRoom::
	msgbox SouthernIsland_Interior_Text_AscNoRoom, MSGBOX_DEFAULT
	copyvar VAR_0x8004, VAR_TEMP_4
	goto Common_EventScript_LegendaryFlewAway
	end

SouthernIsland_Interior_EventScript_LatiDefeated::
	setflag FLAG_DEFEATED_LATIAS_OR_LATIOS
	copyvar VAR_0x8004, VAR_TEMP_4
	goto Common_EventScript_LegendaryFlewAway
	end

SouthernIsland_Interior_EventScript_RanFromLati::
	copyvar VAR_0x8004, VAR_TEMP_4
	goto Common_EventScript_LegendaryFlewAway
	end

SouthernIsland_Interior_EventScript_Sign::
	msgbox SouthernIsland_Interior_Text_Sign, MSGBOX_DEFAULT
	releaseall
	end

SouthernIsland_Interior_EventScript_SetLatiosBattleVars::
	seteventmon SPECIES_LATIOS, 50, ITEM_SOUL_DEW
	return

SouthernIsland_Interior_EventScript_SetLatiasBattleVars::
	seteventmon SPECIES_LATIAS, 50, ITEM_SOUL_DEW
	return

SouthernIsland_Interior_Movement_AscStevenApproach:
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

SouthernIsland_Interior_Movement_AscStevenLeave:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

SouthernIsland_Interior_Movement_CameraPanUp:
	walk_up
	walk_up
	walk_up
	step_end

SouthernIsland_Interior_Movement_CameraPanDown:
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	walk_down
	walk_down
	walk_down
	walk_in_place_faster_up
	step_end

SouthernIsland_Interior_Movement_LatiApproach:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	delay_16
	delay_16
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

SouthernIsland_Interior_Text_AscLatiGazes:
	.string "{STR_VAR_1} gazes at you…\p"
	.string "It seems to have sensed something\n"
	.string "in your heart.$"

SouthernIsland_Interior_Text_AscLatiJoined:
	.string "{STR_VAR_1} chose to come with\n"
	.string "{PLAYER}!$"

SouthernIsland_Interior_Text_AscSentToPC:
	.string "There was no room in your party,\n"
	.string "so {STR_VAR_1} was sent to the PC.$"

SouthernIsland_Interior_Text_AscNoRoom:
	.string "{STR_VAR_1} wanted to come with you,\n"
	.string "but there's no room for it anywhere.$"

SouthernIsland_Interior_Text_AscStevenBracelet:
	.string "STEVEN: So it chose you. I thought\n"
	.string "it might.\p"
	.string "It was holding a MEGA STONE, wasn't\n"
	.string "it? Then you'll need this.\p"
	.string "A KEY STONE, set in a bracelet.\n"
	.string "With it, a POKéMON that trusts you\l"
	.string "can MEGA EVOLVE in battle.$"

SouthernIsland_Interior_Text_AscStevenOtherLati:
	.string "STEVEN: There were two of them, you\n"
	.string "know. The other flew off when we\l"
	.string "arrived.\p"
	.string "It's wandering HOENN now. If you see\n"
	.string "it, don't let it slip away.\p"
	.string "I'll be seeing you, {PLAYER}{KUN}.$"
