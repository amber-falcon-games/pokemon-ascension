@ Pokémon Ascension F035b–g (D076, D077): Echoes of the Forgotten. Shared scripts for the four
@ shrines, the Resonance Stone, the Sleeping Vault and Stillwater Hollow. The map-specific parts are
@ in each map's scripts.inc. Battle rules: src/ascension_relic_quest.c.

@ ---- The shared shrine encounter (F035c). The caller has staged the release of energy, the
@ glimpse and Iron Valiant's arrival; Iron Valiant is on screen. VAR_0x8004 = the shrine (0-3).
@ Afterwards the screen is black, the party is exactly as before the battle and fully healed;
@ the caller removes Iron Valiant, reveals the relic, then calls Ascension_RQ_EventScript_WakeUp.
Ascension_RQ_EventScript_ShrineBattle::
	playmoncry SPECIES_IRON_VALIANT, CRY_MODE_ENCOUNTER
	waitmoncry
	special Ascension_RQ_PrepareShrineBattle
	special Ascension_RQ_StartBattle
	waitstate
	special Ascension_RQ_EndShrineBattle
	@ Already black: the battle returns with the screen kept black (FieldCB_ContinueScriptStayBlack).
	@ No fadescreen FADE_TO_BLACK here: it would copy the black palettes over the real ones
	@ (FadeSelectedPals), and the wake-up fade could not restore them (PR #75 review).
	return

Ascension_RQ_EventScript_WakeUp::
	special Ascension_RQ_KeepObjectsBlack   @ owner playtest 2026-12-09: no item balls on the black screen
	delay 90
	fadescreen FADE_FROM_BLACK
	msgbox Ascension_RQ_Text_WakeUp, MSGBOX_DEFAULT
	closemessage
	return

@ The energy a solved shrine releases: a chime and a pulse of light. VAR_0x8005/0x8006: where the
@ sparkle shows (map coordinates).
Ascension_RQ_EventScript_Release::
	@ F064 (owner playtest): the orb light recolours all of BG0, so a message box still open (the
	@ Whispering Grove's last pillar) turned into a red block. Close it first.
	closemessage
	playse SE_M_HEAL_BELL
	dofieldeffectsparkle VAR_0x8005, VAR_0x8006, 0
	waitse
	setvar VAR_RESULT, 2
	playse SE_ORB
	special DoOrbEffect
	delay 30
	return

Ascension_RQ_EventScript_EndRelease::
	special FadeOutOrbEffect
	waitstate
	return

@ Hide helpers for map OnTransition scripts (temp flags: 11 Iron Valiant, 12 the glimpse,
@ 13 the relic, 14 the shrine's ordinary reward).
Ascension_RQ_EventScript_HideRelic::
	setflag FLAG_TEMP_13
	return

Ascension_RQ_EventScript_HideReward::
	setflag FLAG_TEMP_14
	return

Ascension_RQ_EventScript_HideBoth::
	setflag FLAG_TEMP_13
	setflag FLAG_TEMP_14
	return

Ascension_RQ_EventScript_ShowBoth::
	clearflag FLAG_TEMP_13
	clearflag FLAG_TEMP_14
	return

@ Picking up a relic or a reward: VAR_0x8000 = item. Sets VAR_RESULT TRUE once it is in the Bag
@ (with a full pocket it stays on the ground, to be picked up later).
Ascension_RQ_EventScript_PickUp::
	finditem VAR_0x8000
	copyvar VAR_RESULT, VAR_0x8007
	return

@ ---- Movements.
Ascension_RQ_Movement_WalkUp3:
	walk_up
	walk_up
	walk_up
	step_end

Ascension_RQ_Movement_WalkUp2:
	walk_up
	walk_up
	step_end

Ascension_RQ_Movement_WalkUp1:
	walk_up
	step_end

Ascension_RQ_Movement_WalkLeft1:
	walk_left
	step_end

Ascension_RQ_Movement_WalkLeft2:
	walk_left
	walk_left
	step_end

Ascension_RQ_Movement_WalkRight1:
	walk_right
	step_end

Ascension_RQ_Movement_WalkDown1:
	walk_down
	step_end

Ascension_RQ_Movement_WalkSlowUp1:
	walk_slow_up
	step_end

Ascension_RQ_Movement_WalkSlowLeft1:
	walk_slow_left
	step_end

Ascension_RQ_Movement_FaceDown:
	face_down
	step_end

Ascension_RQ_Movement_FaceUp:
	face_up
	step_end

Ascension_RQ_Movement_FaceLeft:
	face_left
	step_end

Ascension_RQ_Movement_FaceRight:
	face_right
	step_end

@ Watching, looking about, hesitating: Iron Valiant's ways of arriving.
Ascension_RQ_Movement_LookAbout:
	face_left
	delay_16
	delay_16
	face_right
	delay_16
	delay_16
	face_up
	delay_16
	step_end

Ascension_RQ_Movement_Hesitate:
	walk_slow_left
	delay_16
	delay_16
	delay_16
	walk_slow_left
	step_end

Ascension_RQ_Movement_Watch:
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	step_end

@ ---- Texts shared by the shrines.
Ascension_RQ_Text_WakeUp:
	.string "…\p…\pYou came to.\pYour Pokémon are resting beside you,\nunhurt.\pThe strange Pokémon is gone.$"

Ascension_RQ_Text_SomethingWasHere:
	.string "For a moment, something was here.$"
