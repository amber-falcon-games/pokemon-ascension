@ Pokémon Ascension F035b (E04-E05, D076, D077): Hollow Grove, the overlooked woodland west of
@ Route 101. Seven stones ring a slab; the eighth place, south of the slab (12,11), stands empty.
@ Stepping into it is the solution (no clue needs reading first). Then the shared Iron Valiant
@ encounter (F035c), and the Rift Shard and a Poké Ball appear.
AscensionWoodland_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, AscensionWoodland_OnTransition
	.byte 0

AscensionWoodland_OnTransition:
	setflag FLAG_TEMP_11
	setflag FLAG_TEMP_12
	call_if_unset FLAG_ASC_HOLLOW_RESOLVED, Ascension_RQ_EventScript_HideBoth
	call_if_set FLAG_ASC_HOLLOW_RELIC, Ascension_RQ_EventScript_HideRelic
	call_if_set FLAG_ASC_HOLLOW_REWARD, Ascension_RQ_EventScript_HideReward
	end

AscensionWoodland_EventScript_MissingStone::
	goto_if_set FLAG_ASC_HOLLOW_RESOLVED, AscensionWoodland_EventScript_End
	lockall
	delay 16
	setvar VAR_0x8005, 12
	setvar VAR_0x8006, 10
	call Ascension_RQ_EventScript_Release
	@ The glimpse: a dark shape beyond the slab, there and gone.
	addobject LOCALID_HOLLOW_ECHO
	delay 4
	removeobject LOCALID_HOLLOW_ECHO
	delay 8
	addobject LOCALID_HOLLOW_ECHO
	delay 3
	removeobject LOCALID_HOLLOW_ECHO
	call Ascension_RQ_EventScript_EndRelease
	delay 30
	@ A sudden arrival from the south.
	addobject LOCALID_HOLLOW_IRON_VALIANT
	playse SE_M_SWORDS_DANCE
	applymovement LOCALID_PLAYER, Ascension_RQ_Movement_FaceDown
	applymovement LOCALID_HOLLOW_IRON_VALIANT, AscensionWoodland_Movement_IronValiantArrives
	waitmovement 0
	setvar VAR_0x8007, LOCALID_HOLLOW_IRON_VALIANT
	special Ascension_RQ_FaceEachOther   @ owner playtest a049: face each other
	setvar VAR_0x8004, 0
	call Ascension_RQ_EventScript_ShrineBattle
	removeobject LOCALID_HOLLOW_IRON_VALIANT
	setflag FLAG_ASC_HOLLOW_SOLVED
	setflag FLAG_ASC_HOLLOW_RESOLVED
	call Ascension_RQ_EventScript_ShowBoth
	call_if_set FLAG_ASC_HOLLOW_RELIC, Ascension_RQ_EventScript_HideRelic
	call_if_set FLAG_ASC_HOLLOW_REWARD, Ascension_RQ_EventScript_HideReward
	call_if_unset FLAG_ASC_HOLLOW_RELIC, AscensionWoodland_EventScript_ShowRelic
	call_if_unset FLAG_ASC_HOLLOW_REWARD, AscensionWoodland_EventScript_ShowReward
	call Ascension_RQ_EventScript_WakeUp
	releaseall
	end

AscensionWoodland_EventScript_ShowRelic::
	addobject LOCALID_HOLLOW_RELIC
	return

AscensionWoodland_EventScript_ShowReward::
	addobject LOCALID_HOLLOW_REWARD
	return

AscensionWoodland_EventScript_End::
	end

AscensionWoodland_Movement_IronValiantArrives:
	walk_fast_up
	walk_fast_up
	walk_up
	step_end

AscensionWoodland_EventScript_Relic::
	lock
	msgbox AscensionWoodland_Text_RiftShardName, MSGBOX_DEFAULT   @ owner a049: the relic's name
	setvar VAR_0x8000, ITEM_RIFT_SHARD
	call Ascension_RQ_EventScript_PickUp
	call_if_eq VAR_RESULT, TRUE, AscensionWoodland_EventScript_GotRelic
	release
	end

AscensionWoodland_EventScript_GotRelic::
	setflag FLAG_ASC_HOLLOW_RELIC
	return

AscensionWoodland_EventScript_Reward::
	lock
	setvar VAR_0x8000, ITEM_POKE_BALL
	call Ascension_RQ_EventScript_PickUp
	call_if_eq VAR_RESULT, TRUE, AscensionWoodland_EventScript_GotReward
	release
	end

AscensionWoodland_EventScript_GotReward::
	setflag FLAG_ASC_HOLLOW_REWARD
	return

AscensionWoodland_EventScript_Slab::
	lock
	msgbox AscensionWoodland_Text_Slab, MSGBOX_DEFAULT
	goto_if_unset FLAG_ASC_HOLLOW_RESOLVED, AscensionWoodland_EventScript_SlabEnd
	msgbox AscensionWoodland_Text_SlabUnderside, MSGBOX_DEFAULT
	msgbox Ascension_RQ_Text_SomethingWasHere, MSGBOX_DEFAULT
AscensionWoodland_EventScript_SlabEnd::
	release
	end

AscensionWoodland_EventScript_Stone::
	msgbox AscensionWoodland_Text_Stone, MSGBOX_SIGN
	end

AscensionWoodland_EventScript_StoneEight::
	msgbox AscensionWoodland_Text_StoneEight, MSGBOX_SIGN
	end

AscensionWoodland_EventScript_StoneBeyond::
	msgbox AscensionWoodland_Text_StoneBeyond, MSGBOX_SIGN
	end

AscensionWoodland_EventScript_StoneNeverFilled::
	msgbox AscensionWoodland_Text_StoneNeverFilled, MSGBOX_SIGN
	end

AscensionWoodland_Text_Slab:
	.string "A weathered slab stands in the middle\n"
	.string "of the stones. Words are cut into it:\p"
	.string "“What leaves this world\n"
	.string "need not leave a trace.”$"

AscensionWoodland_Text_SlabUnderside:
	.string "The ground at the slab's foot has\n"
	.string "shifted. More words, long buried:\p"
	.string "“Others fell where the\n"
	.string "earth grew warm.”$"

AscensionWoodland_Text_Stone:
	.string "A small stone, worn smooth.$"

AscensionWoodland_Text_StoneEight:
	.string "Words are scratched into the stone:\p"
	.string "“Eight stood around the heart.”$"

AscensionWoodland_Text_StoneBeyond:
	.string "Words are scratched into the stone:\p"
	.string "“One passed beyond our sight.”$"

AscensionWoodland_Text_StoneNeverFilled:
	.string "Words are scratched into the stone:\p"
	.string "“Its place was never filled.”$"

@ Owner a049: how the player learns the relic's name (read just before picking it up).
AscensionWoodland_Text_RiftShardName:
	.string "A sliver of something like glass lies\n"
	.string "in the grass. Words are cut beside it:\p"
	.string "“The Rift Shard. Broken from the\n"
	.string "wall between days.”$"
