@ Pokémon Ascension F052 (D100-1): whoever gives an HM key item also teaches the HM's move, for free
@ and as often as asked (the HM discs are no longer given). The move is learned through the talent
@ tree like any tutor move (F050). Caller: setvar VAR_0x8009, MOVE_X, then call this.
Ascension_EventScript_FieldMoveTutor::
	buffermovename STR_VAR_2, VAR_0x8009
	msgbox Ascension_Text_FieldTutorOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Ascension_EventScript_FieldTutorDeclined
	msgbox Ascension_Text_FieldTutorWhichMon, MSGBOX_DEFAULT
	copyvar VAR_0x8005, VAR_0x8009
	chooseboxmon SELECT_PC_MON_MOVE_TUTOR
	waitstate
	lockall
	goto_if_eq VAR_RESULT, FALSE, Ascension_EventScript_FieldTutorDeclined
	buffermovename STR_VAR_2, VAR_0x8009
	msgbox Ascension_Text_FieldTutorTaught, MSGBOX_DEFAULT
	return

Ascension_EventScript_FieldTutorDeclined::
	buffermovename STR_VAR_2, VAR_0x8009
	msgbox Ascension_Text_FieldTutorDeclined, MSGBOX_DEFAULT
	return

Ascension_Text_FieldTutorOffer:
	.string "I can also teach a POKéMON how to\n"
	.string "use {STR_VAR_2} in battle.\p"
	.string "Want me to teach it?$"

Ascension_Text_FieldTutorWhichMon:
	.string "Which POKéMON should learn\n"
	.string "{STR_VAR_2}?$"

Ascension_Text_FieldTutorTaught:
	.string "There you go! Come back any time\n"
	.string "you want {STR_VAR_2} taught again.$"

Ascension_Text_FieldTutorDeclined:
	.string "No problem. Come back any time\n"
	.string "you want {STR_VAR_2} taught.$"
