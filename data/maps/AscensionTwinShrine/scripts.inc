@ Pokémon Ascension F035e (D077): Twin Shrine, south of Route 117. Two courtyards, three stone
@ platforms each. West: top and bottom hold stones. East starts with only the middle stone. Make the
@ east match the west. The FLAG_ASC_TWIN_EAST_* flags record each east platform changed from its
@ starting state, so the solution is all three set. Stones can be put back freely until solved.
AscensionTwinShrine_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, AscensionTwinShrine_OnTransition
	.byte 0

AscensionTwinShrine_OnTransition:
	setflag FLAG_TEMP_11
	setflag FLAG_TEMP_12
	call_if_unset FLAG_ASC_TWIN_EAST_TOP, AscensionTwinShrine_EventScript_HideTop
	call_if_set FLAG_ASC_TWIN_EAST_MIDDLE, AscensionTwinShrine_EventScript_HideMiddle
	call_if_unset FLAG_ASC_TWIN_EAST_BOTTOM, AscensionTwinShrine_EventScript_HideBottom
	call_if_unset FLAG_ASC_TWIN_RESOLVED, Ascension_RQ_EventScript_HideBoth
	call_if_set FLAG_ASC_TWIN_RELIC, Ascension_RQ_EventScript_HideRelic
	call_if_set FLAG_ASC_TWIN_REWARD, Ascension_RQ_EventScript_HideReward
	end

AscensionTwinShrine_EventScript_HideTop::
	setflag FLAG_TEMP_15
	return

AscensionTwinShrine_EventScript_HideMiddle::
	setflag FLAG_TEMP_16
	return

AscensionTwinShrine_EventScript_HideBottom::
	setflag FLAG_TEMP_17
	return

AscensionTwinShrine_EventScript_WestStone::
	msgbox AscensionTwinShrine_Text_WestStone, MSGBOX_SIGN
	end

AscensionTwinShrine_EventScript_WestEmpty::
	msgbox AscensionTwinShrine_Text_WestEmpty, MSGBOX_SIGN
	end

AscensionTwinShrine_EventScript_EastTop::
	lock
	goto_if_set FLAG_ASC_TWIN_RESOLVED, AscensionTwinShrine_EventScript_Fixed
	goto_if_set FLAG_ASC_TWIN_EAST_TOP, AscensionTwinShrine_EventScript_TopLift
	call AscensionTwinShrine_EventScript_AskPlace
	goto_if_eq VAR_RESULT, NO, AscensionTwinShrine_EventScript_End
	setflag FLAG_ASC_TWIN_EAST_TOP
	clearflag FLAG_TEMP_15
	addobject LOCALID_TWIN_EAST_TOP
	goto AscensionTwinShrine_EventScript_Placed

AscensionTwinShrine_EventScript_TopLift::
	call AscensionTwinShrine_EventScript_AskLift
	goto_if_eq VAR_RESULT, NO, AscensionTwinShrine_EventScript_End
	clearflag FLAG_ASC_TWIN_EAST_TOP
	removeobject LOCALID_TWIN_EAST_TOP
	goto AscensionTwinShrine_EventScript_Lifted

AscensionTwinShrine_EventScript_EastMiddle::
	lock
	goto_if_set FLAG_ASC_TWIN_RESOLVED, AscensionTwinShrine_EventScript_Fixed
	goto_if_unset FLAG_ASC_TWIN_EAST_MIDDLE, AscensionTwinShrine_EventScript_MiddleLift
	call AscensionTwinShrine_EventScript_AskPlace
	goto_if_eq VAR_RESULT, NO, AscensionTwinShrine_EventScript_End
	clearflag FLAG_ASC_TWIN_EAST_MIDDLE
	clearflag FLAG_TEMP_16
	addobject LOCALID_TWIN_EAST_MIDDLE
	goto AscensionTwinShrine_EventScript_Placed

AscensionTwinShrine_EventScript_MiddleLift::
	call AscensionTwinShrine_EventScript_AskLift
	goto_if_eq VAR_RESULT, NO, AscensionTwinShrine_EventScript_End
	setflag FLAG_ASC_TWIN_EAST_MIDDLE
	removeobject LOCALID_TWIN_EAST_MIDDLE
	goto AscensionTwinShrine_EventScript_Lifted

AscensionTwinShrine_EventScript_EastBottom::
	lock
	goto_if_set FLAG_ASC_TWIN_RESOLVED, AscensionTwinShrine_EventScript_Fixed
	goto_if_set FLAG_ASC_TWIN_EAST_BOTTOM, AscensionTwinShrine_EventScript_BottomLift
	call AscensionTwinShrine_EventScript_AskPlace
	goto_if_eq VAR_RESULT, NO, AscensionTwinShrine_EventScript_End
	setflag FLAG_ASC_TWIN_EAST_BOTTOM
	clearflag FLAG_TEMP_17
	addobject LOCALID_TWIN_EAST_BOTTOM
	goto AscensionTwinShrine_EventScript_Placed

AscensionTwinShrine_EventScript_BottomLift::
	call AscensionTwinShrine_EventScript_AskLift
	goto_if_eq VAR_RESULT, NO, AscensionTwinShrine_EventScript_End
	clearflag FLAG_ASC_TWIN_EAST_BOTTOM
	removeobject LOCALID_TWIN_EAST_BOTTOM
	goto AscensionTwinShrine_EventScript_Lifted

AscensionTwinShrine_EventScript_AskPlace::
	msgbox AscensionTwinShrine_Text_AskPlace, MSGBOX_YESNO
	return

AscensionTwinShrine_EventScript_AskLift::
	msgbox AscensionTwinShrine_Text_AskLift, MSGBOX_YESNO
	return

AscensionTwinShrine_EventScript_Placed::
	playse SE_M_STRENGTH
	waitse
	goto AscensionTwinShrine_EventScript_Check

AscensionTwinShrine_EventScript_Lifted::
	playse SE_M_STRENGTH
	waitse
	goto AscensionTwinShrine_EventScript_Check

AscensionTwinShrine_EventScript_Check::
	goto_if_unset FLAG_ASC_TWIN_EAST_TOP, AscensionTwinShrine_EventScript_End
	goto_if_unset FLAG_ASC_TWIN_EAST_MIDDLE, AscensionTwinShrine_EventScript_End
	goto_if_unset FLAG_ASC_TWIN_EAST_BOTTOM, AscensionTwinShrine_EventScript_End
	goto AscensionTwinShrine_EventScript_Solved

AscensionTwinShrine_EventScript_Fixed::
	msgbox AscensionTwinShrine_Text_Fixed, MSGBOX_DEFAULT
AscensionTwinShrine_EventScript_End::
	release
	end

AscensionTwinShrine_EventScript_Solved::
	lockall
	delay 20
	setvar VAR_0x8005, 10
	setvar VAR_0x8006, 8
	call Ascension_RQ_EventScript_Release
	@ The glimpse: an outline in the east courtyard only, head streamers faintly showing.
	addobject LOCALID_TWIN_ECHO
	delay 40
	removeobject LOCALID_TWIN_ECHO
	delay 8
	addobject LOCALID_TWIN_ECHO
	delay 16
	removeobject LOCALID_TWIN_ECHO
	call Ascension_RQ_EventScript_EndRelease
	delay 30
	@ It looks the shrine over, then turns to you.
	addobject LOCALID_TWIN_IRON_VALIANT
	applymovement LOCALID_TWIN_IRON_VALIANT, Ascension_RQ_Movement_WalkSlowLeft1
	waitmovement 0
	applymovement LOCALID_TWIN_IRON_VALIANT, Ascension_RQ_Movement_LookAbout
	waitmovement 0
	applymovement LOCALID_TWIN_IRON_VALIANT, Ascension_RQ_Movement_FaceLeft
	applymovement LOCALID_PLAYER, Ascension_RQ_Movement_FaceRight
	waitmovement 0
	setvar VAR_0x8007, LOCALID_TWIN_IRON_VALIANT
	special Ascension_RQ_FaceEachOther   @ owner playtest a049: face each other
	setvar VAR_0x8004, 2
	call Ascension_RQ_EventScript_ShrineBattle
	removeobject LOCALID_TWIN_IRON_VALIANT
	setflag FLAG_ASC_TWIN_SOLVED
	setflag FLAG_ASC_TWIN_RESOLVED
	call Ascension_RQ_EventScript_ShowBoth
	addobject LOCALID_TWIN_RELIC
	addobject LOCALID_TWIN_REWARD
	call Ascension_RQ_EventScript_WakeUp
	releaseall
	end

AscensionTwinShrine_EventScript_Relic::
	lock
	msgbox AscensionTwinShrine_Text_TwinRelicName, MSGBOX_DEFAULT   @ owner a049: the relic's name
	setvar VAR_0x8000, ITEM_TWIN_RELIC
	call Ascension_RQ_EventScript_PickUp
	call_if_eq VAR_RESULT, TRUE, AscensionTwinShrine_EventScript_GotRelic
	release
	end

AscensionTwinShrine_EventScript_GotRelic::
	setflag FLAG_ASC_TWIN_RELIC
	return

AscensionTwinShrine_EventScript_Reward::
	lock
	setvar VAR_0x8000, ITEM_REPEL
	call Ascension_RQ_EventScript_PickUp
	call_if_eq VAR_RESULT, TRUE, AscensionTwinShrine_EventScript_GotReward
	release
	end

AscensionTwinShrine_EventScript_GotReward::
	setflag FLAG_ASC_TWIN_REWARD
	return

AscensionTwinShrine_EventScript_Slab::
	lock
	msgbox AscensionTwinShrine_Text_Slab, MSGBOX_DEFAULT
	goto_if_unset FLAG_ASC_TWIN_RESOLVED, AscensionTwinShrine_EventScript_End
	msgbox AscensionTwinShrine_Text_SlabAfter, MSGBOX_DEFAULT
	msgbox Ascension_RQ_Text_SomethingWasHere, MSGBOX_DEFAULT
	release
	end

AscensionTwinShrine_Text_WestStone:
	.string "A stone rests on a worn platform.\n"
	.string "It won't budge.$"

AscensionTwinShrine_Text_WestEmpty:
	.string "An empty stone platform.$"

AscensionTwinShrine_Text_AskPlace:
	.string "An empty platform. Loose stones lie\n"
	.string "nearby. Set one on the platform?$"

AscensionTwinShrine_Text_AskLift:
	.string "A stone rests on the platform.\n"
	.string "Lift it off?$"

AscensionTwinShrine_Text_Fixed:
	.string "The stones have settled.\n"
	.string "They won't move now.$"

AscensionTwinShrine_Text_Slab:
	.string "A slab stands between the two\n"
	.string "courtyards.\p"
	.string "“Though divided, they must be\n"
	.string "as one.”\p"
	.string "Below:\p"
	.string "“Two worlds, one reflection.\n"
	.string "Neither knows the other.”$"

AscensionTwinShrine_Text_SlabAfter:
	.string "Words you hadn't noticed show at the\n"
	.string "slab's edge:\p"
	.string "“Not all things have a twin.”\p"
	.string "“Seek the stones with no names,\n"
	.string "beyond the road north.”$"

@ Owner a049: how the player learns the relic's name (read just before picking it up).
AscensionTwinShrine_Text_TwinRelicName:
	.string "Something lies where the stones\n"
	.string "settled. Words are cut beside it:\p"
	.string "“The Twin Relic. One half of a pair\n"
	.string "that never met.”$"
