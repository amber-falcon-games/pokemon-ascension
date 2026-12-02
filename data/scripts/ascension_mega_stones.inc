@ Pokémon Ascension F039d (D074, D075): Mega Stones ORAS shows only after the Primal
@ Groudon/Kyogre story stay hidden until Emerald's equivalent, the Sootopolis crisis (Wallace's HM).
Ascension_EventScript_HideLateMegaStones::
	setflag FLAG_ITEM_ASC_VENUSAURITE
	setflag FLAG_ITEM_ASC_CHARIZARDITE_X
	setflag FLAG_ITEM_ASC_CHARIZARDITE_Y
	setflag FLAG_ITEM_ASC_KANGASKHANITE
	setflag FLAG_ITEM_ASC_AERODACTYLITE
	setflag FLAG_ITEM_ASC_MEWTWONITE_X
	setflag FLAG_ITEM_ASC_MEWTWONITE_Y
	setflag FLAG_ITEM_ASC_AMPHAROSITE
	setflag FLAG_ITEM_ASC_SCIZORITE
	setflag FLAG_ITEM_ASC_HOUNDOOMINITE
	setflag FLAG_ITEM_ASC_TYRANITARITE
	setflag FLAG_ITEM_ASC_ABOMASITE
	return

Ascension_EventScript_ShowLateMegaStones::
	clearflag FLAG_ITEM_ASC_VENUSAURITE
	clearflag FLAG_ITEM_ASC_CHARIZARDITE_X
	clearflag FLAG_ITEM_ASC_CHARIZARDITE_Y
	clearflag FLAG_ITEM_ASC_KANGASKHANITE
	clearflag FLAG_ITEM_ASC_AERODACTYLITE
	clearflag FLAG_ITEM_ASC_MEWTWONITE_X
	clearflag FLAG_ITEM_ASC_MEWTWONITE_Y
	clearflag FLAG_ITEM_ASC_AMPHAROSITE
	clearflag FLAG_ITEM_ASC_SCIZORITE
	clearflag FLAG_ITEM_ASC_HOUNDOOMINITE
	clearflag FLAG_ITEM_ASC_TYRANITARITE
	clearflag FLAG_ITEM_ASC_ABOMASITE
	return
