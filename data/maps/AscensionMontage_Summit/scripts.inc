@ M01 (Adventure Design): long ago, at a ruined summit. A coated figure (Volo stand-in, MAN_5 until
@ the owner's sprite arrives) battles a challenger; Giratina answers him; blackout.
AscensionMontage_Summit_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, AscensionMontage_Summit_OnTransition
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, AscensionMontage_OnWarpTable
	map_script MAP_SCRIPT_ON_FRAME_TABLE, AscensionMontage_Summit_OnFrame
	.byte 0

AscensionMontage_Summit_OnTransition:
	setflag FLAG_TEMP_1
	end

AscensionMontage_Summit_OnFrame:
	map_script_2 VAR_TEMP_0, 0, AscensionMontage_Summit_Scene
	.2byte 0

AscensionMontage_Summit_Scene::
	lockall
	setvar VAR_TEMP_0, 1
	special Ascension_Montage_SceneStart
	delay 30
	message AscensionMontage_Summit_Text_Caption
	waitmessage
	delay 60
	closemessage
	@ Owner playtest (a049): a faster, livelier exchange. Each hit flashes the struck Pokémon white
	@ with a puff at its feet (special Ascension_Montage_Hit) and jolts the camera.
	playmoncry SPECIES_GARCHOMP, CRY_MODE_ENCOUNTER
	waitmoncry
	@ 1. Garchomp dashes in: Dragon Claw.
	applymovement LOCALID_MONTAGE_GARCHOMP, AscensionMontage_Movement_DashRight
	waitmovement 0
	playse SE_M_DRAGON_RAGE
	setvar VAR_0x8007, LOCALID_MONTAGE_TYPHLOSION
	setvar VAR_0x8006, 2
	special Ascension_Montage_Hit
	applymovement LOCALID_MONTAGE_TYPHLOSION, AscensionMontage_Movement_HitFromLeft
	call AscensionMontage_Summit_EventScript_Jolt
	applymovement LOCALID_MONTAGE_GARCHOMP, AscensionMontage_Movement_DashBackLeft
	waitmovement 0
	@ 2. Typhlosion answers: two bursts of flame.
	playmoncry SPECIES_TYPHLOSION_HISUI, CRY_MODE_ENCOUNTER
	applymovement LOCALID_MONTAGE_TYPHLOSION, AscensionMontage_Movement_WindUpLeft
	waitmovement 0
	waitmoncry
	playse SE_M_FLAMETHROWER
	setvar VAR_0x8007, LOCALID_MONTAGE_GARCHOMP
	setvar VAR_0x8006, 1
	special Ascension_Montage_Hit
	applymovement LOCALID_MONTAGE_GARCHOMP, AscensionMontage_Movement_HitFromRight
	call AscensionMontage_Summit_EventScript_Jolt
	waitmovement 0
	delay 6
	special Ascension_Montage_Hit
	call AscensionMontage_Summit_EventScript_Jolt
	waitse
	@ 3. Both charge: a clash in the middle, and both are thrown back.
	applymovement LOCALID_MONTAGE_GARCHOMP, AscensionMontage_Movement_DashRight
	applymovement LOCALID_MONTAGE_TYPHLOSION, AscensionMontage_Movement_DashLeft
	waitmovement 0
	playse SE_M_MEGA_KICK
	setvar VAR_0x8006, 2
	setvar VAR_0x8007, LOCALID_MONTAGE_GARCHOMP
	special Ascension_Montage_Hit
	setvar VAR_0x8007, LOCALID_MONTAGE_TYPHLOSION
	special Ascension_Montage_Hit
	setvar VAR_0x8004, 2  @ vertical pan
	setvar VAR_0x8005, 2  @ horizontal pan
	setvar VAR_0x8006, 4  @ num shakes
	setvar VAR_0x8007, 3  @ shake delay
	special ShakeCamera
	waitstate
	applymovement LOCALID_MONTAGE_GARCHOMP, AscensionMontage_Movement_DashBackLeft
	applymovement LOCALID_MONTAGE_TYPHLOSION, AscensionMontage_Movement_DashBackRight
	waitmovement 0
	delay 20
	message AscensionMontage_Summit_Text_NotEnough
	waitmessage
	delay 45
	closemessage
	setvar VAR_0x8004, 1  @ vertical pan
	setvar VAR_0x8005, 1  @ horizontal pan
	setvar VAR_0x8006, 8  @ num shakes
	setvar VAR_0x8007, 4  @ shake delay
	special ShakeCamera
	playse SE_M_EARTHQUAKE
	waitstate
	fadescreenspeed FADE_TO_WHITE, 2
	addobject LOCALID_MONTAGE_GIRATINA
	fadescreenspeed FADE_FROM_WHITE, 2
	playmoncry SPECIES_GIRATINA, CRY_MODE_ENCOUNTER
	applymovement LOCALID_MONTAGE_CHALLENGER, AscensionMontage_Movement_Exclaim
	applymovement LOCALID_MONTAGE_TYPHLOSION, AscensionMontage_Movement_Exclaim
	waitmovement LOCALID_MONTAGE_TYPHLOSION
	waitmoncry
	message AscensionMontage_Summit_Text_LendMe
	waitmessage
	delay 60
	closemessage
	playse SE_M_HYPER_BEAM
	fadescreenspeed FADE_TO_WHITE, 1
	waitse
	fadescreenspeed FADE_TO_BLACK, 0
	setvar VAR_0x8004, 1
	special Ascension_Montage_Next
	waitstate
	end

AscensionMontage_Summit_Text_Caption:
	.string "Long ago, at a ruined summit\n"
	.string "far to the north…$"

AscensionMontage_Summit_Text_NotEnough:
	.string "???: Not enough. Nowhere near enough.\n"
	.string "I know you're listening…$"

AscensionMontage_Summit_Text_LendMe:
	.string "???: Lend me your power, and together\n"
	.string "we'll take what the god keeps hidden!$"

@ A short camera jolt for a hit.
AscensionMontage_Summit_EventScript_Jolt::
	setvar VAR_0x8004, 1  @ vertical pan
	setvar VAR_0x8005, 1  @ horizontal pan
	setvar VAR_0x8006, 2  @ num shakes
	setvar VAR_0x8007, 3  @ shake delay
	special ShakeCamera
	waitstate
	return
