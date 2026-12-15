EventScript_PC::
	lockall
	setvar VAR_0x8004, PC_LOCATION_OTHER
	special DoPCTurnOnEffect
	playse SE_PC_ON
	msgbox Text_BootUpPC, MSGBOX_DEFAULT
	goto EventScript_PCMainMenu
	end

EventScript_PCMainMenu::
	message gText_WhichPCShouldBeAccessed
	waitmessage
	special ScriptMenu_CreatePCMultichoice
	goto EventScript_AccessPC
	end

EventScript_AccessPC::
	switch VAR_RESULT
	case 0, EventScript_AccessPokemonStorage
	case 1, EventScript_AccessPlayersPC
	case 2, EventScript_AccessHallOfFame
	case 3, EventScript_TurnOffPC
	case MULTI_B_PRESSED, EventScript_TurnOffPC
	end

EventScript_AccessPlayersPC::
	playse SE_PC_LOGIN
	msgbox gText_AccessedPlayersPC, MSGBOX_DEFAULT
	special PlayerPC
	goto EventScript_PCMainMenu
	end

EventScript_AccessPokemonStorage::
	playse SE_PC_LOGIN
	call_if_unset FLAG_SYS_PC_LANETTE, EventScript_AccessSomeonesPC
	call_if_set FLAG_SYS_PC_LANETTE, EventScript_AccessLanettesPC
	msgbox gText_StorageSystemOpened, MSGBOX_DEFAULT
	special ShowPokemonStorageSystemPC
	goto EventScript_PCMainMenu
	end

EventScript_AccessSomeonesPC::
	msgbox gText_AccessedSomeonesPC, MSGBOX_DEFAULT
	return

EventScript_AccessLanettesPC::
#if IS_FRLG
	msgbox gText_AccessedBillsPC, MSGBOX_DEFAULT
#else
	msgbox gText_AccessedLanettesPC, MSGBOX_DEFAULT
#endif
	return

EventScript_TurnOffPC::
	setvar VAR_0x8004, PC_LOCATION_OTHER
	playse SE_PC_OFF
	special DoPCTurnOffEffect
	goto_if_unset FLAG_ASCENSION_BOX_LINK_GIVEN, EventScript_BoxLinkGiver
	releaseall
	end

@ Pokémon Ascension F053: after the first PC visit a Storage System aide walks in
@ and gives the Box Link, which adds STORAGE to the Start menu. The aide is
@ spawned at the map's entrance and finds its own way (src/ascension_pc_link.c).
EventScript_BoxLinkGiver::
	closemessage
	special Ascension_BoxLinkGiverApproach
	goto_if_eq VAR_RESULT, FALSE, EventScript_BoxLinkGiverEnd
	playse SE_PIN
	waitmovement LOCALID_ASC_BOX_LINK_GIVER
	special Ascension_BoxLinkPlayerFaceGiver
	waitmovement LOCALID_PLAYER
	msgbox Text_BoxLinkGiverHello, MSGBOX_DEFAULT
	giveitem ITEM_POKEMON_BOX_LINK
	goto_if_eq VAR_RESULT, FALSE, EventScript_BoxLinkGiverLeave
	setflag FLAG_ASCENSION_BOX_LINK_GIVEN
	msgbox Text_BoxLinkGiverExplain, MSGBOX_DEFAULT
EventScript_BoxLinkGiverLeave:
	closemessage
	special Ascension_BoxLinkGiverLeave
	waitmovement LOCALID_ASC_BOX_LINK_GIVER
	special Ascension_BoxLinkGiverRemove
EventScript_BoxLinkGiverEnd:
	releaseall
	end

@ Start menu STORAGE (start_menu.c), shown once the Box Link is in the Bag.
EventScript_StartMenuStorage::
	lockall
	playse SE_PC_LOGIN
	special ShowPokemonStorageSystemPC
	releaseall
	end

Text_BoxLinkGiverHello:
	.string "Excuse me! You just used the Pokémon\n"
	.string "Storage System, didn't you?\p"
	.string "I help look after the System. We're\n"
	.string "giving every new Trainer one of these.$"

Text_BoxLinkGiverExplain:
	.string "This {PKMN} Box Link lets you reach\n"
	.string "your stored Pokémon from anywhere.\p"
	.string "Just open your menu and choose\n"
	.string "STORAGE. Good luck out there!$"

EventScript_AccessHallOfFame::
	goto_if_unset FLAG_SYS_GAME_CLEAR, EventScript_TurnOffPC
	playse SE_PC_LOGIN
	special AccessHallOfFamePC
	goto EventScript_AccessPC
	end

EventScript_AccessPokemonBoxLink::
	playse SE_PC_LOGIN
	msgbox gText_StorageSystemOpened, MSGBOX_DEFAULT
	special ShowPokemonStorageSystemPC
	goto EventScript_TurnOffPC
	end
