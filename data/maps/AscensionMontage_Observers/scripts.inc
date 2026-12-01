@ M03 (Adventure Design): now, somewhere unknown. Two observers. (The emblem, asset A05, comes later.)
AscensionMontage_Observers_MapScripts::
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, AscensionMontage_OnWarpTable
	map_script MAP_SCRIPT_ON_FRAME_TABLE, AscensionMontage_Observers_OnFrame
	.byte 0

AscensionMontage_Observers_OnFrame:
	map_script_2 VAR_TEMP_0, 0, AscensionMontage_Observers_Scene
	.2byte 0

AscensionMontage_Observers_Scene::
	lockall
	setvar VAR_TEMP_0, 1
	special Ascension_Montage_SceneStart
	delay 30
	message AscensionMontage_Observers_Text_AnyWord
	waitmessage
	delay 60
	closemessage
	delay 20
	message AscensionMontage_Observers_Text_Progressing
	waitmessage
	delay 75
	closemessage
	fadescreenspeed FADE_TO_BLACK, 2
	setvar VAR_0x8004, 3
	special Ascension_Montage_Next
	waitstate
	end

AscensionMontage_Observers_Text_AnyWord:
	.string "???: Any word from Hoenn?$"

AscensionMontage_Observers_Text_Progressing:
	.string "???: Both expeditions are progressing.$"
