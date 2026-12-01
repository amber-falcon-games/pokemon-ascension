@ M04 (Adventure Design): the other expedition. Team Aqua sees something react in a sea cave.
AscensionMontage_SeaCave_MapScripts::
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, AscensionMontage_OnWarpTable
	map_script MAP_SCRIPT_ON_FRAME_TABLE, AscensionMontage_SeaCave_OnFrame
	.byte 0

AscensionMontage_SeaCave_OnFrame:
	map_script_2 VAR_TEMP_0, 0, AscensionMontage_SeaCave_Scene
	.2byte 0

AscensionMontage_SeaCave_Scene::
	lockall
	setvar VAR_TEMP_0, 1
	special Ascension_Montage_SceneStart
	delay 20
	playse SE_M_WATERFALL
	delay 30
	playse SE_ORB
	fadescreenspeed FADE_TO_WHITE, 3
	fadescreenspeed FADE_FROM_WHITE, 3
	applymovement LOCALID_MONTAGE_AQUA, AscensionMontage_Movement_Exclaim
	waitmovement 0
	message AscensionMontage_SeaCave_Text_Reacting
	waitmessage
	delay 60
	closemessage
	fadescreenspeed FADE_TO_BLACK, 2
	delay 20
	setvar VAR_0x8004, 5   @ past the last scene: the truck
	special Ascension_Montage_Next
	waitstate
	end

AscensionMontage_SeaCave_Text_Reacting:
	.string "GRUNT: It's reacting to something…\n"
	.string "Tell the boss!$"
