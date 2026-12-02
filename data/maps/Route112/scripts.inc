Route112_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route112_OnTransition
	map_script MAP_SCRIPT_ON_LOAD, Route112_OnLoad   @ Pokémon Ascension F035g
	.byte 0

@ Pokémon Ascension F035g (D076): once the relics have woken the Resonance Stone, the passage into
@ the Sleeping Vault stays open.
Route112_OnLoad:
	call_if_set FLAG_ASC_VAULT_OPEN, Route112_EventScript_SetVaultDoor
	end

Route112_EventScript_SetVaultDoor::
	setmetatile 27, 47, 0x256, TRUE
	setmetatile 27, 48, 0x25E, FALSE
	return

Route112_OnTransition:
	clearflag FLAG_FORCE_MIRAGE_TOWER_VISIBLE
	setvar VAR_JAGGED_PASS_ASH_WEATHER, 0
	end

Route112_EventScript_MagmaGrunts::
	lockall
	delay 40
	applymovement LOCALID_ROUTE112_GRUNT_1, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	delay 20
	msgbox Route112_Text_LeaderGoingToAwakenThing, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE112_GRUNT_1, Common_Movement_FaceOriginalDirection
	waitmovement 0
	delay 40
	applymovement LOCALID_ROUTE112_GRUNT_2, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	delay 20
	msgbox Route112_Text_YeahWeNeedMeteorite, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE112_GRUNT_2, Common_Movement_FaceOriginalDirection
	waitmovement 0
	delay 40
	applymovement LOCALID_ROUTE112_GRUNT_1, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	delay 20
	msgbox Route112_Text_OhThatsWhyCrewWentToFallarbor, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE112_GRUNT_1, Common_Movement_FaceOriginalDirection
	waitmovement 0
	delay 40
	applymovement LOCALID_ROUTE112_GRUNT_2, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	delay 20
	msgbox Route112_Text_CantLetAnyonePassUntilTheyreBack, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE112_GRUNT_2, Common_Movement_FaceOriginalDirection
	waitmovement 0
	releaseall
	end

Route112_EventScript_MtChimneyCableCarSign::
	msgbox Route112_Text_MtChimneyCableCarSign, MSGBOX_SIGN
	end

Route112_EventScript_MtChimneySign::
	msgbox Route112_Text_MtChimneySign, MSGBOX_SIGN
	end

Route112_EventScript_RouteSignLavaridge::
	msgbox Route112_Text_RouteSignLavaridge, MSGBOX_SIGN
	end

Route112_EventScript_Hiker::
	msgbox Route112_Text_NotEasyToGetBackToLavaridge, MSGBOX_NPC
	end

Route112_EventScript_Brice::
	trainerbattle_single TRAINER_BRICE, Route112_Text_BriceIntro, Route112_Text_BriceDefeat
	msgbox Route112_Text_BricePostBattle, MSGBOX_AUTOCLOSE
	end

Route112_EventScript_Trent::
	trainerbattle_single TRAINER_TRENT_1, Route112_Text_TrentIntro, Route112_Text_TrentDefeat, Route112_EventScript_RegisterTrent
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route112_EventScript_RematchTrent
	msgbox Route112_Text_TrentPostBattle, MSGBOX_DEFAULT
	release
	end

Route112_EventScript_RegisterTrent::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	msgbox Route112_Text_TrentRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_TRENT_1
	release
	end

Route112_EventScript_RematchTrent::
	trainerbattle_rematch TRAINER_TRENT_1, Route112_Text_TrentRematchIntro, Route112_Text_TrentRematchDefeat
	msgbox Route112_Text_TrentRematchPostBattle, MSGBOX_AUTOCLOSE
	end

Route112_EventScript_Larry::
	trainerbattle_single TRAINER_LARRY, Route112_Text_LarryIntro, Route112_Text_LarryDefeat
	msgbox Route112_Text_LarryPostBattle, MSGBOX_AUTOCLOSE
	end

Route112_EventScript_Carol::
	trainerbattle_single TRAINER_CAROL, Route112_Text_CarolIntro, Route112_Text_CarolDefeat
	msgbox Route112_Text_CarolPostBattle, MSGBOX_AUTOCLOSE
	end

Route112_EventScript_Bryant::
	trainerbattle_single TRAINER_BRYANT, Route112_Text_BryantIntro, Route112_Text_BryantDefeat
	msgbox Route112_Text_BryantPostBattle, MSGBOX_AUTOCLOSE
	end

Route112_EventScript_Shayla::
	trainerbattle_single TRAINER_SHAYLA, Route112_Text_ShaylaIntro, Route112_Text_ShaylaDefeat
	msgbox Route112_Text_ShaylaPostBattle, MSGBOX_AUTOCLOSE
	end

Route112_Text_LeaderGoingToAwakenThing:
	.string "Hey, man, is our leader really going\n"
	.string "to awaken that thing?$"

Route112_Text_YeahWeNeedMeteorite:
	.string "Sounds like it, yeah. But I heard\n"
	.string "we need a METEORITE to do it.$"

Route112_Text_OhThatsWhyCrewWentToFallarbor:
	.string "Oh, I get it now. That's why the rest\n"
	.string "of the crew went out to FALLARBOR.$"

Route112_Text_CantLetAnyonePassUntilTheyreBack:
	.string "You got it. And until they come back,\n"
	.string "we're not to let anyone pass, right.$"

Route112_Text_NotEasyToGetBackToLavaridge:
	.string "Eh, I'd like to get to MAUVILLE, but if\n"
	.string "I went down these ledges, it'd be no\l"
	.string "easy matter to get back to LAVARIDGE.$"

Route112_Text_MtChimneyCableCarSign:
	.string "MT. CHIMNEY CABLE CAR\n"
	.string "“A short walk {UP_ARROW} way!”$"

Route112_Text_MtChimneySign:
	.string "MT. CHIMNEY\p"
	.string "“For LAVARIDGE TOWN or the summit,\n"
	.string "please take the CABLE CAR.”$"

Route112_Text_RouteSignLavaridge:
	.string "ROUTE 112\n"
	.string "{LEFT_ARROW} LAVARIDGE TOWN$"


@ Pokémon Ascension F035g (D076): the Resonance Stone. It answers the four relics (the Rift Shard,
@ Echo Stone, Twin Relic and Blank Seal) in the Bag; none are used up, in any order.
Route112_EventScript_ResonanceStone::
	lock
	goto_if_set FLAG_ASC_VAULT_OPEN, Route112_EventScript_ResonanceStoneOpen
	msgbox Route112_Text_ResonanceStone, MSGBOX_DEFAULT
	special Ascension_RQ_CountRelics
	goto_if_eq VAR_RESULT, 0, Route112_EventScript_ResonanceSilent
	goto_if_eq VAR_RESULT, 4, Route112_EventScript_ResonanceAwake
	msgbox Route112_Text_ResonanceHum, MSGBOX_DEFAULT
	call_if_eq VAR_RESULT, 1, Route112_EventScript_ResonanceThreeDark
	call_if_eq VAR_RESULT, 2, Route112_EventScript_ResonanceTwoDark
	call_if_eq VAR_RESULT, 3, Route112_EventScript_ResonanceOneDark
	release
	end

Route112_EventScript_ResonanceThreeDark::
	msgbox Route112_Text_ResonanceThreeDark, MSGBOX_DEFAULT
	return

Route112_EventScript_ResonanceTwoDark::
	msgbox Route112_Text_ResonanceTwoDark, MSGBOX_DEFAULT
	return

Route112_EventScript_ResonanceOneDark::
	msgbox Route112_Text_ResonanceOneDark, MSGBOX_DEFAULT
	return

Route112_EventScript_ResonanceSilent::
	msgbox Route112_Text_ResonanceSilent, MSGBOX_DEFAULT
	release
	end

Route112_EventScript_ResonanceStoneOpen::
	msgbox Route112_Text_ResonanceStoneOpen, MSGBOX_DEFAULT
	release
	end

Route112_EventScript_ResonanceAwake::
	msgbox Route112_Text_ResonanceAwake, MSGBOX_DEFAULT
	closemessage
	@ One relic at a time, each with its own shrine's sound.
	playse SE_M_HEAL_BELL
	dofieldeffectsparkle 25, 49, 0
	waitse
	delay 20
	playse SE_PIN
	dofieldeffectsparkle 25, 49, 0
	waitse
	delay 20
	playse SE_M_STRENGTH
	dofieldeffectsparkle 25, 49, 0
	waitse
	delay 20
	playse SE_M_MORNING_SUN
	dofieldeffectsparkle 25, 49, 0
	waitse
	delay 20
	setvar VAR_RESULT, 2
	playse SE_ORB
	special DoOrbEffect
	delay 60
	setvar VAR_0x8004, 1  @ vertical pan
	setvar VAR_0x8005, 1  @ horizontal pan
	setvar VAR_0x8006, 8  @ num shakes
	setvar VAR_0x8007, 5  @ shake delay
	special ShakeCamera
	playse SE_M_EARTHQUAKE
	waitstate
	call Route112_EventScript_SetVaultDoor
	special DrawWholeMapView
	playse SE_M_ROCK_THROW
	special FadeOutOrbEffect
	waitstate
	setflag FLAG_ASC_VAULT_OPEN
	msgbox Route112_Text_ResonancePassage, MSGBOX_DEFAULT
	release
	end

Route112_Text_ResonanceStone:
	.string "A great weathered stone leans against\n"
	.string "the rock. Four hollows are cut into\l"
	.string "its face.$"

Route112_Text_ResonanceSilent:
	.string "The stone is silent.$"

Route112_Text_ResonanceHum:
	.string "A faint hum comes from your Bag.$"

Route112_Text_ResonanceThreeDark:
	.string "One hollow glows faintly.\n"
	.string "Three stay dark.$"

Route112_Text_ResonanceTwoDark:
	.string "Two hollows glow faintly.\n"
	.string "Two stay dark.$"

Route112_Text_ResonanceOneDark:
	.string "Three hollows glow faintly.\n"
	.string "One stays dark.$"

Route112_Text_ResonanceAwake:
	.string "A deep hum rises from your Bag…\p"
	.string "The relics are trembling!$"

Route112_Text_ResonancePassage:
	.string "The rock beside the stone has split\n"
	.string "open. A passage leads inside.$"

Route112_Text_ResonanceStoneOpen:
	.string "The stone hums softly.\n"
	.string "The passage beside it stays open.$"
