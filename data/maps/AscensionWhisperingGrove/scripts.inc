@ Pokémon Ascension F035d (D077): Whispering Grove, south of Dewford along the beach. Three
@ weathered pillars round a pond. The slab says the order: Wind, then Rain, then Stillness. A wrong
@ touch only starts the sequence again. VAR_TEMP_2: pillars touched in order so far.
AscensionWhisperingGrove_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, AscensionWhisperingGrove_OnTransition
	.byte 0

AscensionWhisperingGrove_OnTransition:
	setflag FLAG_TEMP_11
	setflag FLAG_TEMP_12
	setvar VAR_TEMP_2, 0
	call_if_unset FLAG_ASC_WHISPER_RESOLVED, Ascension_RQ_EventScript_HideBoth
	call_if_set FLAG_ASC_WHISPER_RELIC, Ascension_RQ_EventScript_HideRelic
	call_if_set FLAG_ASC_WHISPER_REWARD, Ascension_RQ_EventScript_HideReward
	end

AscensionWhisperingGrove_EventScript_PillarWind::
	lock
	msgbox AscensionWhisperingGrove_Text_PillarWind, MSGBOX_DEFAULT
	goto_if_set FLAG_ASC_WHISPER_RESOLVED, AscensionWhisperingGrove_EventScript_PillarEnd
	setvar VAR_TEMP_2, 1
	goto AscensionWhisperingGrove_EventScript_Chime

AscensionWhisperingGrove_EventScript_PillarRain::
	lock
	msgbox AscensionWhisperingGrove_Text_PillarRain, MSGBOX_DEFAULT
	goto_if_set FLAG_ASC_WHISPER_RESOLVED, AscensionWhisperingGrove_EventScript_PillarEnd
	goto_if_ne VAR_TEMP_2, 1, AscensionWhisperingGrove_EventScript_Silence
	setvar VAR_TEMP_2, 2
	goto AscensionWhisperingGrove_EventScript_Chime

AscensionWhisperingGrove_EventScript_PillarStillness::
	lock
	msgbox AscensionWhisperingGrove_Text_PillarStillness, MSGBOX_DEFAULT
	goto_if_set FLAG_ASC_WHISPER_RESOLVED, AscensionWhisperingGrove_EventScript_PillarEnd
	goto_if_ne VAR_TEMP_2, 2, AscensionWhisperingGrove_EventScript_Silence
	goto AscensionWhisperingGrove_EventScript_Solved

AscensionWhisperingGrove_EventScript_Chime::
	playse SE_PIN
	msgbox AscensionWhisperingGrove_Text_Chime, MSGBOX_DEFAULT
	release
	end

AscensionWhisperingGrove_EventScript_Silence::
	setvar VAR_TEMP_2, 0
	msgbox AscensionWhisperingGrove_Text_Silence, MSGBOX_DEFAULT
	release
	end

AscensionWhisperingGrove_EventScript_PillarEnd::
	release
	end

AscensionWhisperingGrove_EventScript_Solved::
	lockall
	playse SE_PIN
	delay 20
	setvar VAR_0x8005, 10
	setvar VAR_0x8006, 6
	call Ascension_RQ_EventScript_Release
	@ The glimpse: a star-like reflection on the pond, where no creature stands.
	addobject LOCALID_WHISPER_ECHO
	delay 24
	removeobject LOCALID_WHISPER_ECHO
	delay 6
	addobject LOCALID_WHISPER_ECHO
	delay 10
	removeobject LOCALID_WHISPER_ECHO
	call Ascension_RQ_EventScript_EndRelease
	delay 30
	@ It watches before it approaches.
	addobject LOCALID_WHISPER_IRON_VALIANT
	applymovement LOCALID_WHISPER_IRON_VALIANT, Ascension_RQ_Movement_Watch
	waitmovement 0
	applymovement LOCALID_PLAYER, Ascension_RQ_Movement_FaceDown
	applymovement LOCALID_WHISPER_IRON_VALIANT, Ascension_RQ_Movement_WalkUp2
	waitmovement 0
	setvar VAR_0x8007, LOCALID_WHISPER_IRON_VALIANT
	special Ascension_RQ_FaceEachOther   @ owner playtest a049: face each other
	setvar VAR_0x8004, 1
	call Ascension_RQ_EventScript_ShrineBattle
	removeobject LOCALID_WHISPER_IRON_VALIANT
	setflag FLAG_ASC_WHISPER_SOLVED
	setflag FLAG_ASC_WHISPER_RESOLVED
	call Ascension_RQ_EventScript_ShowBoth
	addobject LOCALID_WHISPER_RELIC
	addobject LOCALID_WHISPER_REWARD
	call Ascension_RQ_EventScript_WakeUp
	releaseall
	end

AscensionWhisperingGrove_EventScript_Relic::
	lock
	msgbox AscensionWhisperingGrove_Text_EchoStoneName, MSGBOX_DEFAULT   @ owner a049: the relic's name
	setvar VAR_0x8000, ITEM_ECHO_STONE
	call Ascension_RQ_EventScript_PickUp
	call_if_eq VAR_RESULT, TRUE, AscensionWhisperingGrove_EventScript_GotRelic
	release
	end

AscensionWhisperingGrove_EventScript_GotRelic::
	setflag FLAG_ASC_WHISPER_RELIC
	return

AscensionWhisperingGrove_EventScript_Reward::
	lock
	setvar VAR_0x8000, ITEM_POTION
	call Ascension_RQ_EventScript_PickUp
	call_if_eq VAR_RESULT, TRUE, AscensionWhisperingGrove_EventScript_GotReward
	release
	end

AscensionWhisperingGrove_EventScript_GotReward::
	setflag FLAG_ASC_WHISPER_REWARD
	return

AscensionWhisperingGrove_EventScript_Slab::
	lock
	msgbox AscensionWhisperingGrove_Text_Slab, MSGBOX_DEFAULT
	goto_if_unset FLAG_ASC_WHISPER_RESOLVED, AscensionWhisperingGrove_EventScript_PillarEnd
	msgbox AscensionWhisperingGrove_Text_SlabAfter, MSGBOX_DEFAULT
	msgbox Ascension_RQ_Text_SomethingWasHere, MSGBOX_DEFAULT
	release
	end

AscensionWhisperingGrove_Text_PillarWind:
	.string "A weathered pillar. Its carving shows\n"
	.string "trees bowed over.\p"
	.string "“The trees bent.”$"

AscensionWhisperingGrove_Text_PillarRain:
	.string "A weathered pillar. Its carving shows\n"
	.string "falling lines.\p"
	.string "“The waters rose.”$"

AscensionWhisperingGrove_Text_PillarStillness:
	.string "A weathered pillar. Its carving is\n"
	.string "a single flat line.\p"
	.string "“All became quiet.”$"

AscensionWhisperingGrove_Text_Chime:
	.string "As you touch it, a faint note hangs\n"
	.string "in the air.$"

AscensionWhisperingGrove_Text_Silence:
	.string "You touch the pillar. Nothing.$"

AscensionWhisperingGrove_Text_Slab:
	.string "A slab half sunk in the grass.\p"
	.string "“The wind came before the rain.\n"
	.string "When the rain passed, all was still.”\p"
	.string "Below, deeper cuts:\p"
	.string "“The world may forget.\n"
	.string "The stones remember.”$"

AscensionWhisperingGrove_Text_SlabAfter:
	.string "The pond has stilled. New words show\n"
	.string "on the wet stone:\p"
	.string "“Between two still waters, on the\n"
	.string "road of flowers, the stones are\l"
	.string "twinned.”$"

@ Owner a049: how the player learns the relic's name (read just before picking it up).
AscensionWhisperingGrove_Text_EchoStoneName:
	.string "A pale stone lies in the grass. Words\n"
	.string "are cut beside it:\p"
	.string "“The Echo Stone. It keeps every\n"
	.string "voice the wind has carried.”$"
