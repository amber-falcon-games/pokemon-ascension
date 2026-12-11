@ M04 (Adventure Design, D082): Hoenn, now. At an inland dig, Team Magma uncovers an ancient altar:
@ an Omega symbol, mountain carvings, two empty round recesses. It glows: the next piece of their trail.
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
	message AscensionMontage_Excavation_Text_Sockets
	waitmessage
	delay 60
	closemessage
	playse SE_ORB
	applymovement LOCALID_MONTAGE_MAGMA_ALTAR, AscensionMontage_Movement_AltarGlow
	fadescreenspeed FADE_TO_WHITE, 3
	fadescreenspeed FADE_FROM_WHITE, 3
	applymovement LOCALID_MONTAGE_MAGMA_2, AscensionMontage_Movement_Exclaim
	waitmovement 0
	message AscensionMontage_Excavation_Text_NextPiece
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

AscensionMontage_Excavation_Text_Sockets:
	.string "GRUNT: Mountain carvings… same as\n"
	.string "the records. Two sockets, empty.$"

AscensionMontage_Excavation_Text_NextPiece:
	.string "GRUNT: It's searing hot! The Leader\n"
	.string "has to see this. Move it, move it!$"
