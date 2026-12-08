@ Pokémon Ascension F035f (D077): Forgotten Shrine, south of Route 112. Three tablets, one of them
@ altered: "by the pond", "by the tree", "not by the pond". The altar says two records hold the
@ truth. Only the lone tree makes exactly two true (the pond would make one, the rock one), so
@ searching the lone tree solves it. Guessing is allowed; the other landmarks just describe
@ themselves.
AscensionForgottenShrine_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, AscensionForgottenShrine_OnTransition
	.byte 0

AscensionForgottenShrine_OnTransition:
	setflag FLAG_TEMP_11
	setflag FLAG_TEMP_12
	call_if_unset FLAG_ASC_FORGOTTEN_RESOLVED, Ascension_RQ_EventScript_HideBoth
	call_if_set FLAG_ASC_FORGOTTEN_RELIC, Ascension_RQ_EventScript_HideRelic
	call_if_set FLAG_ASC_FORGOTTEN_REWARD, Ascension_RQ_EventScript_HideReward
	end

AscensionForgottenShrine_EventScript_TabletPond::
	msgbox AscensionForgottenShrine_Text_TabletPond, MSGBOX_SIGN
	end

AscensionForgottenShrine_EventScript_TabletTree::
	msgbox AscensionForgottenShrine_Text_TabletTree, MSGBOX_SIGN
	end

AscensionForgottenShrine_EventScript_TabletNotPond::
	msgbox AscensionForgottenShrine_Text_TabletNotPond, MSGBOX_SIGN
	end

AscensionForgottenShrine_EventScript_Altar::
	lock
	msgbox AscensionForgottenShrine_Text_Altar, MSGBOX_DEFAULT
	goto_if_unset FLAG_ASC_FORGOTTEN_RESOLVED, AscensionForgottenShrine_EventScript_End
	msgbox AscensionForgottenShrine_Text_AltarAfter, MSGBOX_DEFAULT
	msgbox Ascension_RQ_Text_SomethingWasHere, MSGBOX_DEFAULT
AscensionForgottenShrine_EventScript_End::
	release
	end

AscensionForgottenShrine_EventScript_Pond::
	msgbox AscensionForgottenShrine_Text_Pond, MSGBOX_SIGN
	end

AscensionForgottenShrine_EventScript_Rock::
	msgbox AscensionForgottenShrine_Text_Rock, MSGBOX_SIGN
	end

AscensionForgottenShrine_EventScript_Tree::
	lock
	goto_if_set FLAG_ASC_FORGOTTEN_RESOLVED, AscensionForgottenShrine_EventScript_TreeAfter
	msgbox AscensionForgottenShrine_Text_TreeAsk, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, AscensionForgottenShrine_EventScript_End
	goto AscensionForgottenShrine_EventScript_Solved

AscensionForgottenShrine_EventScript_TreeAfter::
	msgbox AscensionForgottenShrine_Text_TreeAfter, MSGBOX_DEFAULT
	release
	end

AscensionForgottenShrine_EventScript_Solved::
	lockall
	msgbox AscensionForgottenShrine_Text_TreeSearch, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8005, 13
	setvar VAR_0x8006, 8
	call Ascension_RQ_EventScript_Release
	@ The glimpse: a small shape, motionless against the stone, held longer than before.
	addobject LOCALID_FORGOTTEN_ECHO
	delay 70
	removeobject LOCALID_FORGOTTEN_ECHO
	call Ascension_RQ_EventScript_EndRelease
	delay 30
	@ It hesitates before it comes.
	addobject LOCALID_FORGOTTEN_IRON_VALIANT
	applymovement LOCALID_FORGOTTEN_IRON_VALIANT, Ascension_RQ_Movement_Hesitate
	waitmovement 0
	applymovement LOCALID_PLAYER, Ascension_RQ_Movement_FaceRight
	waitmovement 0
	setvar VAR_0x8007, LOCALID_FORGOTTEN_IRON_VALIANT
	special Ascension_RQ_FaceEachOther   @ owner playtest a049: face each other
	setvar VAR_0x8004, 3
	call Ascension_RQ_EventScript_ShrineBattle
	removeobject LOCALID_FORGOTTEN_IRON_VALIANT
	setflag FLAG_ASC_FORGOTTEN_SOLVED
	setflag FLAG_ASC_FORGOTTEN_RESOLVED
	call Ascension_RQ_EventScript_ShowBoth
	addobject LOCALID_FORGOTTEN_RELIC
	addobject LOCALID_FORGOTTEN_REWARD
	call Ascension_RQ_EventScript_WakeUp
	releaseall
	end

AscensionForgottenShrine_EventScript_Relic::
	lock
	msgbox AscensionForgottenShrine_Text_BlankSealName, MSGBOX_DEFAULT   @ owner a049: the relic's name
	setvar VAR_0x8000, ITEM_BLANK_SEAL
	call Ascension_RQ_EventScript_PickUp
	call_if_eq VAR_RESULT, TRUE, AscensionForgottenShrine_EventScript_GotRelic
	release
	end

AscensionForgottenShrine_EventScript_GotRelic::
	setflag FLAG_ASC_FORGOTTEN_RELIC
	return

AscensionForgottenShrine_EventScript_Reward::
	lock
	setvar VAR_0x8000, ITEM_ANTIDOTE
	call Ascension_RQ_EventScript_PickUp
	call_if_eq VAR_RESULT, TRUE, AscensionForgottenShrine_EventScript_GotReward
	release
	end

AscensionForgottenShrine_EventScript_GotReward::
	setflag FLAG_ASC_FORGOTTEN_REWARD
	return

AscensionForgottenShrine_Text_TabletPond:
	.string "A worn tablet.\p"
	.string "“It lies by the pond.”$"

AscensionForgottenShrine_Text_TabletTree:
	.string "A worn tablet.\p"
	.string "“It lies by the tree.”$"

AscensionForgottenShrine_Text_TabletNotPond:
	.string "A worn tablet.\p"
	.string "“It lies not by the pond.”$"

AscensionForgottenShrine_Text_Altar:
	.string "A low altar of cut stone.\p"
	.string "“Two records hold the truth.\n"
	.string "One was changed.”\p"
	.string "Deeper in the stone:\p"
	.string "“They took the words from us.\n"
	.string "But not what we became.”$"

AscensionForgottenShrine_Text_AltarAfter:
	.string "Fresh dust has fallen from the altar.\n"
	.string "Beneath it, words:\p"
	.string "“Four stones, one voice.\n"
	.string "Seek the stone that sings.”\p"
	.string "“It waits by the road below the\n"
	.string "smoking mountain, against the rock.”$"

AscensionForgottenShrine_Text_Pond:
	.string "Still water. Only your reflection\n"
	.string "looks back.$"

AscensionForgottenShrine_Text_Rock:
	.string "A large rock, furred with moss.\n"
	.string "Nothing lies beside it.$"

AscensionForgottenShrine_Text_TreeAsk:
	.string "A lone tree. Its roots have lifted\n"
	.string "the ground around it.\p"
	.string "Search among the roots?$"

AscensionForgottenShrine_Text_TreeSearch:
	.string "Between the roots, your hand finds\n"
	.string "a smooth hollow in the stone…$"

AscensionForgottenShrine_Text_TreeAfter:
	.string "The hollow among the roots is empty.$"

@ Owner a049: how the player learns the relic's name (read just before picking it up).
AscensionForgottenShrine_Text_BlankSealName:
	.string "A smooth seal lies in the dust. Words\n"
	.string "are cut beside it:\p"
	.string "“The Blank Seal. They took the words.\n"
	.string "The seal kept their shape.”$"
