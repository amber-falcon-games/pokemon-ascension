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
	playmoncry SPECIES_GARCHOMP, CRY_MODE_ENCOUNTER
	waitmoncry
	applymovement LOCALID_MONTAGE_GARCHOMP, AscensionMontage_Movement_LungeRight
	waitmovement 0
	playse SE_M_DRAGON_RAGE
	applymovement LOCALID_MONTAGE_TYPHLOSION, AscensionMontage_Movement_HitFromLeft
	waitmovement 0
	applymovement LOCALID_MONTAGE_GARCHOMP, AscensionMontage_Movement_BackLeft
	waitmovement 0
	waitse
	applymovement LOCALID_MONTAGE_TYPHLOSION, AscensionMontage_Movement_LungeLeft
	waitmovement 0
	playse SE_M_FLAMETHROWER
	applymovement LOCALID_MONTAGE_GARCHOMP, AscensionMontage_Movement_HitFromRight
	waitmovement 0
	applymovement LOCALID_MONTAGE_TYPHLOSION, AscensionMontage_Movement_BackRight
	waitmovement 0
	waitse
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
