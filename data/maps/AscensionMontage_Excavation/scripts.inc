@ M04 (Adventure Design): Hoenn, now. Team Magma uncovers markings and a reading; a glow.
AscensionMontage_Excavation_MapScripts::
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, AscensionMontage_OnWarpTable
	map_script MAP_SCRIPT_ON_FRAME_TABLE, AscensionMontage_Excavation_OnFrame
	.byte 0

AscensionMontage_Excavation_OnFrame:
	map_script_2 VAR_TEMP_0, 0, AscensionMontage_Excavation_Scene
	.2byte 0

AscensionMontage_Excavation_Scene::
	lockall
	setvar VAR_TEMP_0, 1
	special Ascension_Montage_SceneStart
	delay 20
	message AscensionMontage_Excavation_Text_Caption
	waitmessage
	delay 45
	closemessage
	playse SE_M_DIG
	delay 30
	playse SE_M_ROCK_THROW
	waitse
	message AscensionMontage_Excavation_Text_Markings
	waitmessage
	delay 60
	closemessage
	playse SE_ORB
	fadescreenspeed FADE_TO_WHITE, 3
	fadescreenspeed FADE_FROM_WHITE, 3
	applymovement LOCALID_MONTAGE_MAGMA_2, AscensionMontage_Movement_Exclaim
	waitmovement 0
	message AscensionMontage_Excavation_Text_GetTheBoss
	waitmessage
	delay 60
	closemessage
	fadescreenspeed FADE_TO_BLACK, 1
	setvar VAR_0x8004, 4
	special Ascension_Montage_Next
	waitstate
	end

AscensionMontage_Excavation_Text_Caption:
	.string "Hoenn.$"

AscensionMontage_Excavation_Text_Markings:
	.string "GRUNT: These markings… and the reading\n"
	.string "is off the scale!$"

AscensionMontage_Excavation_Text_GetTheBoss:
	.string "GRUNT: Get the boss. Now!$"
