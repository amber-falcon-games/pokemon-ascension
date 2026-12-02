@ Pokémon Ascension F035g (D077): Stillwater Hollow, the inner sanctum. No wild Pokémon. Jirachi
@ sleeps on the pool's edge (9,25); Iron Valiant stands by the shore (12,26). Touching Jirachi:
@ the relics wake it, it opens a light at (14,25) and Iron Valiant goes home through it; then
@ Jirachi joins the party (no choice to refuse; with a full party the player picks who goes to
@ the PC). The player is carried away; the audience alone sees an observer enter, tear the light
@ open with a device and bring the roof down. Then the player is outside the Vault on Route 112.
@ Before anything irreversible: with party and PC both full, nothing starts (make room first).
AscensionStillwaterHollow_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, AscensionStillwaterHollow_OnTransition
	.byte 0

AscensionStillwaterHollow_OnTransition:
	setflag FLAG_TEMP_11
	setflag FLAG_ASC_SANCTUM_ENTERED
	end

AscensionStillwaterHollow_EventScript_End::
	end

AscensionStillwaterHollow_EventScript_IronValiant::
	msgbox AscensionStillwaterHollow_Text_Ellipsis, MSGBOX_NPC
	end

@ Jirachi rests on the water, so a facing trigger on its tile runs this too (object interaction
@ needs matching elevations).
AscensionStillwaterHollow_EventScript_Jirachi::
	goto_if_set FLAG_ASC_JIRACHI_RECEIVED, AscensionStillwaterHollow_EventScript_End
	lockall
	special Ascension_RQ_JirachiPreflight
	goto_if_eq VAR_RESULT, 2, AscensionStillwaterHollow_EventScript_NoRoom
	msgbox AscensionStillwaterHollow_Text_Sleeping, MSGBOX_DEFAULT
	msgbox AscensionStillwaterHollow_Text_BagMoving, MSGBOX_DEFAULT
	closemessage
	@ The four relics, one by one, each with its shrine's sound.
	playse SE_M_HEAL_BELL
	dofieldeffectsparkle 9, 25, 0
	waitse
	delay 16
	playse SE_PIN
	dofieldeffectsparkle 9, 25, 0
	waitse
	delay 16
	playse SE_M_STRENGTH
	dofieldeffectsparkle 9, 25, 0
	waitse
	delay 16
	playse SE_M_MORNING_SUN
	dofieldeffectsparkle 9, 25, 0
	waitse
	delay 16
	setvar VAR_RESULT, 2
	playse SE_ORB
	special DoOrbEffect
	delay 60
	@ Jirachi wakes, and notices Iron Valiant.
	playmoncry SPECIES_JIRACHI, CRY_MODE_NORMAL
	waitmoncry
	applymovement LOCALID_STILLWATER_JIRACHI, AscensionStillwaterHollow_Movement_JirachiWakes
	waitmovement 0
	applymovement LOCALID_STILLWATER_IRON_VALIANT, Ascension_RQ_Movement_FaceLeft
	waitmovement 0
	special FadeOutOrbEffect
	waitstate
	delay 30
	@ A light opens by the water.
	playse SE_M_MORNING_SUN
	dofieldeffectsparkle 14, 25, 0
	waitfieldeffect FLDEFF_SPARKLE
	dofieldeffectsparkle 14, 25, 0
	waitfieldeffect FLDEFF_SPARKLE
	setvar VAR_RESULT, 2
	special DoOrbEffect
	delay 40
	@ Iron Valiant goes to it, turns once towards you, and steps through.
	applymovement LOCALID_STILLWATER_IRON_VALIANT, AscensionStillwaterHollow_Movement_IronValiantToLight
	waitmovement 0
	applymovement LOCALID_STILLWATER_IRON_VALIANT, Ascension_RQ_Movement_FaceLeft
	waitmovement 0
	delay 40
	applymovement LOCALID_STILLWATER_IRON_VALIANT, Ascension_RQ_Movement_FaceRight
	waitmovement 0
	applymovement LOCALID_STILLWATER_IRON_VALIANT, Ascension_RQ_Movement_WalkRight1
	waitmovement 0
	playse SE_WARP_OUT
	dofieldeffectsparkle 14, 25, 0
	removeobject LOCALID_STILLWATER_IRON_VALIANT
	waitse
	special FadeOutOrbEffect
	waitstate
	delay 40
	@ Jirachi comes to you.
	applymovement LOCALID_STILLWATER_JIRACHI, Ascension_RQ_Movement_FaceDown
	waitmovement 0
	playmoncry SPECIES_JIRACHI, CRY_MODE_NORMAL
	waitmoncry
	msgbox AscensionStillwaterHollow_Text_JirachiComes, MSGBOX_DEFAULT
	closemessage
	special Ascension_RQ_JirachiPreflight
	call_if_eq VAR_RESULT, 1, AscensionStillwaterHollow_EventScript_MakeRoom
	givemon SPECIES_JIRACHI, 25
	removeobject LOCALID_STILLWATER_JIRACHI
	setflag FLAG_ASC_JIRACHI_RECEIVED
	playfanfare MUS_OBTAIN_ITEM
	msgbox AscensionStillwaterHollow_Text_JirachiJoined, MSGBOX_DEFAULT
	waitfanfare
	closemessage
	delay 30
	@ Jirachi carries you away. The camera stays.
	playse SE_WARP_OUT
	setvar VAR_RESULT, 2
	special DoOrbEffect
	delay 20
	special Ascension_Montage_HidePlayer
	special FadeOutOrbEffect
	waitstate
	delay 60
	goto AscensionStillwaterHollow_EventScript_Observer

@ A full party: the player picks who goes to the PC. There is no way to skip this.
AscensionStillwaterHollow_EventScript_MakeRoom::
	msgbox AscensionStillwaterHollow_Text_ChooseForPC, MSGBOX_DEFAULT
	closemessage
	special ChoosePartyMon
	waitstate
	goto_if_eq VAR_0x8004, PARTY_NOTHING_CHOSEN, AscensionStillwaterHollow_EventScript_MakeRoom
	bufferpartymonnick STR_VAR_1, VAR_0x8004
	special Ascension_RQ_BoxChosenPartyMon
	goto_if_eq VAR_RESULT, FALSE, AscensionStillwaterHollow_EventScript_MakeRoom
	msgbox AscensionStillwaterHollow_Text_SentToPC, MSGBOX_DEFAULT
	return

AscensionStillwaterHollow_EventScript_NoRoom::
	msgbox AscensionStillwaterHollow_Text_Sleeping, MSGBOX_DEFAULT
	msgbox AscensionStillwaterHollow_Text_NoRoom, MSGBOX_DEFAULT
	releaseall
	end

@ ---- The audience alone sees this. The player is gone; nothing here is shown to them later.
AscensionStillwaterHollow_EventScript_Observer::
	addobject LOCALID_STILLWATER_OBSERVER
	applymovement LOCALID_STILLWATER_OBSERVER, AscensionStillwaterHollow_Movement_ObserverEnters
	waitmovement 0
	delay 30
	msgbox AscensionStillwaterHollow_Text_HowItWorks, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_STILLWATER_OBSERVER, AscensionStillwaterHollow_Movement_ObserverToRift
	waitmovement 0
	dofieldeffectsparkle 14, 25, 0
	playse SE_M_MORNING_SUN
	delay 30
	msgbox AscensionStillwaterHollow_Text_StillOpen, MSGBOX_DEFAULT
	closemessage
	@ The device.
	playse SE_M_LOCK_ON
	waitse
	playse SE_M_CHARGE
	dofieldeffectsparkle 14, 25, 0
	setvar VAR_RESULT, 0
	special DoOrbEffect
	delay 40
	setvar VAR_0x8004, 1  @ vertical pan
	setvar VAR_0x8005, 1  @ horizontal pan
	setvar VAR_0x8006, 4  @ num shakes
	setvar VAR_0x8007, 6  @ shake delay
	special ShakeCamera
	waitstate
	msgbox AscensionStillwaterHollow_Text_Incredible, MSGBOX_DEFAULT
	closemessage
	playse SE_M_THUNDERBOLT
	dofieldeffectsparkle 14, 25, 0
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 2
	setvar VAR_0x8006, 8
	setvar VAR_0x8007, 4
	special ShakeCamera
	waitstate
	msgbox AscensionStillwaterHollow_Text_Unstable, MSGBOX_DEFAULT
	closemessage
	@ The cave-in.
	playse SE_M_EARTHQUAKE
	setvar VAR_0x8004, 3
	setvar VAR_0x8005, 3
	setvar VAR_0x8006, 12
	setvar VAR_0x8007, 3
	special ShakeCamera
	setmetatile 13, 26, 0x266, TRUE
	setmetatile 12, 27, 0x250, TRUE
	setmetatile 17, 27, 0x266, TRUE
	special DrawWholeMapView
	waitstate
	playse SE_M_ROCK_THROW
	msgbox AscensionStillwaterHollow_Text_NotYet, MSGBOX_DEFAULT
	closemessage
	special FadeOutOrbEffect
	waitstate
	playse SE_M_EARTHQUAKE
	fadescreenspeed FADE_TO_BLACK, 4
	setflag FLAG_ASC_SANCTUM_SEALED
	delay 60
	@ Only now: the player, outside the Vault, with Jirachi.
	warpsilent MAP_ROUTE112, 27, 49
	waitstate
	releaseall
	end

AscensionStillwaterHollow_Movement_JirachiWakes:
	face_up
	delay_16
	face_down
	delay_16
	face_right
	delay_16
	step_end

AscensionStillwaterHollow_Movement_IronValiantToLight:
	walk_slow_right
	walk_slow_up
	step_end

AscensionStillwaterHollow_Movement_ObserverEnters:
	walk_slow_left
	walk_slow_left
	walk_slow_left
	walk_slow_left
	step_end

AscensionStillwaterHollow_Movement_ObserverToRift:
	walk_slow_left
	walk_slow_up
	face_up
	step_end

AscensionStillwaterHollow_Text_Ellipsis:
	.string "…$"

AscensionStillwaterHollow_Text_Sleeping:
	.string "It is sleeping soundly.$"

AscensionStillwaterHollow_Text_BagMoving:
	.string "Something in your Bag is moving…$"

AscensionStillwaterHollow_Text_NoRoom:
	.string "Somehow you feel that you shouldn't\n"
	.string "wake it yet.\p"
	.string "(Your party and every PC Box are full.\n"
	.string "Make room for one more Pokémon first.)$"

AscensionStillwaterHollow_Text_JirachiComes:
	.string "Jirachi floats over the water to you.\n"
	.string "It looks at you, and smiles.$"

AscensionStillwaterHollow_Text_ChooseForPC:
	.string "Your party is full. Choose a Pokémon\n"
	.string "to send to the PC.$"

AscensionStillwaterHollow_Text_SentToPC:
	.string "{STR_VAR_1} was sent to the PC.$"

AscensionStillwaterHollow_Text_JirachiJoined:
	.string "Jirachi joined your team!$"

AscensionStillwaterHollow_Text_HowItWorks:
	.string "???: So that is how it works.$"

AscensionStillwaterHollow_Text_StillOpen:
	.string "???: The rift is still open.$"

AscensionStillwaterHollow_Text_Incredible:
	.string "???: Incredible… Such power.$"

AscensionStillwaterHollow_Text_Unstable:
	.string "???: It's becoming unstable!$"

AscensionStillwaterHollow_Text_NotYet:
	.string "???: No… not yet!$"
