@ Pokémon Ascension F035g (D077): the Sleeping Vault, behind the Resonance Stone on Route 112.
@ Strong wild Pokémon, side branches, items and short carvings; Iron Valiant waits in the raised
@ room at the back. Beating it (the only way on) opens the passage in that room's north wall
@ (27,8)-(27,9) to Stillwater Hollow. After the Convergence scene the passage is rubble for good.
AscensionSleepingVault_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, AscensionSleepingVault_OnLoad
	.byte 0

AscensionSleepingVault_OnLoad:
	call_if_set FLAG_ASC_SANCTUM_SEALED, AscensionSleepingVault_EventScript_SetRubble
	goto_if_set FLAG_ASC_SANCTUM_SEALED, AscensionSleepingVault_EventScript_OnLoadEnd
	call_if_set FLAG_ASC_IV_BOSS_WON, AscensionSleepingVault_EventScript_SetPassage
AscensionSleepingVault_EventScript_OnLoadEnd::
	end

AscensionSleepingVault_EventScript_SetPassage::
	setmetatile 27, 8, 0x2FE, TRUE
	setmetatile 27, 9, 0x306, FALSE
	return

AscensionSleepingVault_EventScript_SetRubble::
	setmetatile 27, 8, 0x219, TRUE
	setmetatile 27, 9, 0x266, TRUE
	setmetatile 26, 9, 0x250, TRUE
	return

AscensionSleepingVault_EventScript_IronValiant::
	lock
	msgbox AscensionSleepingVault_Text_IronValiant, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, AscensionSleepingVault_EventScript_StepBack
	closemessage
	playmoncry SPECIES_IRON_VALIANT, CRY_MODE_ENCOUNTER
	waitmoncry
	special Ascension_RQ_PrepareBossBattle
	special Ascension_RQ_StartBattle
	waitstate
	special Ascension_RQ_EndBossBattle
	goto_if_eq VAR_RESULT, FALSE, AscensionSleepingVault_EventScript_Lost
	goto AscensionSleepingVault_EventScript_Won

AscensionSleepingVault_EventScript_StepBack::
	msgbox AscensionSleepingVault_Text_StepBack, MSGBOX_DEFAULT
	release
	end

@ A loss (or anything but a win): recovered on the spot, healed, nothing lost. It is still there.
AscensionSleepingVault_EventScript_Lost::
	fadescreen FADE_TO_BLACK
	delay 60
	fadescreen FADE_FROM_BLACK
	msgbox AscensionSleepingVault_Text_Lost, MSGBOX_DEFAULT
	release
	end

@ Victory: it sees the strength you've gained and the relics stirring, then cuts its own way on.
AscensionSleepingVault_EventScript_Won::
	lockall
	getplayerxy VAR_0x8005, VAR_0x8006
	call_if_eq VAR_0x8006, 9, AscensionSleepingVault_EventScript_PlayerStepAside
	delay 30
	applymovement LOCALID_VAULT_IRON_VALIANT, AscensionSleepingVault_Movement_Regard
	waitmovement 0
	getplayerxy VAR_0x8005, VAR_0x8006
	playse SE_M_HEAL_BELL
	dofieldeffectsparkle VAR_0x8005, VAR_0x8006, 0
	waitse
	playse SE_PIN
	dofieldeffectsparkle VAR_0x8005, VAR_0x8006, 0
	waitse
	applymovement LOCALID_VAULT_IRON_VALIANT, Common_Movement_ExclamationMark
	waitmovement 0
	delay 20
	applymovement LOCALID_VAULT_IRON_VALIANT, Ascension_RQ_Movement_FaceUp
	waitmovement 0
	delay 20
	playse SE_M_SWORDS_DANCE
	waitse
	playse SE_M_CUT
	setvar VAR_0x8004, 1  @ vertical pan
	setvar VAR_0x8005, 1  @ horizontal pan
	setvar VAR_0x8006, 6  @ num shakes
	setvar VAR_0x8007, 4  @ shake delay
	special ShakeCamera
	waitstate
	playse SE_M_ROCK_THROW
	call AscensionSleepingVault_EventScript_SetPassage
	special DrawWholeMapView
	waitse
	delay 30
	applymovement LOCALID_VAULT_IRON_VALIANT, AscensionSleepingVault_Movement_IntoPassage
	waitmovement 0
	removeobject LOCALID_VAULT_IRON_VALIANT
	setflag FLAG_ASC_IV_BOSS_WON
	releaseall
	end

AscensionSleepingVault_EventScript_PlayerStepAside::
	applymovement LOCALID_PLAYER, AscensionSleepingVault_Movement_PlayerStepAside
	waitmovement 0
	applymovement LOCALID_PLAYER, Ascension_RQ_Movement_FaceRight
	waitmovement 0
	return

AscensionSleepingVault_Movement_Regard:
	face_down
	delay_16
	delay_16
	walk_in_place_slow_down
	delay_16
	step_end

AscensionSleepingVault_Movement_IntoPassage:
	walk_up
	walk_up
	step_end

AscensionSleepingVault_Movement_PlayerStepAside:
	walk_left
	step_end

AscensionSleepingVault_EventScript_MarksBlades::
	msgbox AscensionSleepingVault_Text_MarksBlades, MSGBOX_SIGN
	end

AscensionSleepingVault_EventScript_MarksSleeper::
	msgbox AscensionSleepingVault_Text_MarksSleeper, MSGBOX_SIGN
	end

AscensionSleepingVault_EventScript_MarksGouges::
	msgbox AscensionSleepingVault_Text_MarksGouges, MSGBOX_SIGN
	end

AscensionSleepingVault_Text_IronValiant:
	.string "The strange Pokémon from the shrines\n"
	.string "stands here, motionless.\p"
	.string "Its blades are lowered, but its eyes\n"
	.string "follow you.\p"
	.string "Will you face it?$"

AscensionSleepingVault_Text_StepBack:
	.string "You step back. It doesn't follow.$"

AscensionSleepingVault_Text_Lost:
	.string "…\pYou came to. Your Pokémon have\n"
	.string "recovered.\p"
	.string "It is still there, waiting.$"

AscensionSleepingVault_Text_MarksBlades:
	.string "Long, straight cuts score the rock,\n"
	.string "too clean for claws.$"

AscensionSleepingVault_Text_MarksSleeper:
	.string "A faded carving: a small figure,\n"
	.string "curled up beneath a star.$"

AscensionSleepingVault_Text_MarksGouges:
	.string "Deep gouges run along the wall here,\n"
	.string "again and again, as if something\l"
	.string "searched for a way through.$"
