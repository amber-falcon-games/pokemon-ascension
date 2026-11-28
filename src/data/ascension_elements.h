// Pokémon Ascension F025 (D033): elemental conditions as data. Each row says how a condition is
// applied, what it changes, how long it lasts and what clears it; battle_lab.c reads the table.
// Only Wet ships now. A new element is a new row (owner sign-off per rule).

enum AscElement
{
    ASC_ELEMENT_WET,
    ASC_ELEMENT_COUNT
};

struct AscElementRule
{
    const u8 *name;
    // Applied by: a damaging move of this type that hits; these moves on their target or on the
    // user; and, for as long as it lasts, this weather.
    u8 applyHitType;
    const u16 *applyTargetMoves;
    const u16 *applyUserMoves;
    u32 applyWeather;
    // Effect on moves of attackType: a defending type whose immunity is lifted (it counts x1),
    // and a multiplier for every other Pokémon with the condition.
    u8 attackType;
    u8 liftsImmunityOf;
    uq4_12_t otherMultiplier;
    // Lasts this many beats from the last application; cleared early by a damaging move of
    // clearHitType, by clearWeather starting, or by switching out.
    u8 beats;
    u8 clearHitType;
    u32 clearWeather;
    const u8 *onText;    // "Onix is soaked!" (after the Pokémon's name)
    const u8 *offText;   // "Onix dried off."
};

static const u16 sAscWetTargetMoves[] = {MOVE_SOAK, MOVE_NONE};
static const u16 sAscWetUserMoves[] = {MOVE_AQUA_RING, MOVE_WATER_SPORT, MOVE_NONE};

static const struct AscElementRule sAscElementRules[ASC_ELEMENT_COUNT] =
{
    [ASC_ELEMENT_WET] =
    {
        .name = COMPOUND_STRING("Wet"),
        .applyHitType = TYPE_WATER,
        .applyTargetMoves = sAscWetTargetMoves,
        .applyUserMoves = sAscWetUserMoves,
        .applyWeather = B_WEATHER_RAIN,
        .attackType = TYPE_ELECTRIC,
        .liftsImmunityOf = TYPE_GROUND,
        .otherMultiplier = UQ_4_12(1.5),
        .beats = 2,
        .clearHitType = TYPE_FIRE,
        .clearWeather = B_WEATHER_SUN,
        .onText = COMPOUND_STRING(" is soaked!"),
        .offText = COMPOUND_STRING(" dried off."),
    },
};
