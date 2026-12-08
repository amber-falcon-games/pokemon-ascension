@ M02 (Adventure Design): Kanto, a lab. Mewtwo; a researcher watches a reading spike; the lights go out.
AscensionMontage_Lab_MapScripts::
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, AscensionMontage_OnWarpTable
	map_script MAP_SCRIPT_ON_FRAME_TABLE, AscensionMontage_Lab_OnFrame
	.byte 0

AscensionMontage_Lab_OnFrame:
	map_script_2 VAR_TEMP_0, 0, AscensionMontage_Lab_Scene
	.2byte 0

AscensionMontage_Lab_Scene::
	lockall
	setvar VAR_TEMP_0, 1
	special Ascension_Montage_SceneStart
	setvar VAR_0x8007, LOCALID_MONTAGE_MEWTWO
	special Ascension_Montage_InTank   @ owner playtest a049: in the tank, behind the glass
	delay 20
	message AscensionMontage_Lab_Text_Caption
	waitmessage
	delay 60
	closemessage
	playse SE_PC_ON
	delay 30
	playse SE_PC_ON
	delay 20
	playse SE_PC_ON
	delay 10
	message AscensionMontage_Lab_Text_Readings
	waitmessage
	delay 75
	closemessage
	applymovement LOCALID_MONTAGE_MEWTWO, AscensionMontage_Movement_FaceLeft
	waitmovement 0
	playmoncry SPECIES_MEWTWO, CRY_MODE_ENCOUNTER
	applymovement LOCALID_MONTAGE_SCIENTIST, AscensionMontage_Movement_Exclaim
	waitmovement 0
	waitmoncry
	playse SE_M_PSYBEAM
	fadescreenspeed FADE_TO_BLACK, 0
	waitse
	special Ascension_Montage_ClearBlend
	setvar VAR_0x8004, 2
	special Ascension_Montage_Next
	waitstate
	end

AscensionMontage_Lab_Text_Caption:
	.string "Kanto.$"

AscensionMontage_Lab_Text_Readings:
	.string "SCIENTIST: Its readings keep climbing…\n"
	.string "That's impossible. It's asleep!$"
