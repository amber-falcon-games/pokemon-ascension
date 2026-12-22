// Pokémon Ascension F038b (D055): Birch's starter questions. Each answer scores the 27 first-stage
// starters of Gens 1-9; the best Grass, Fire and Water go in the bag (always one of each element).
#include "global.h"
#include "ascension_starters.h"
#include "ascension_progression.h"
#include "event_data.h"
#include "pokemon.h"
#include "constants/species.h"
#include "constants/trainers.h"

struct AscStarter
{
    u16 first;   // the starter itself
    u16 final;   // its last stage: the style and stat profile it grows into
    u8 gen;
};

// [element][generation - 1]
static const struct AscStarter sStarters[3][9] =
{
    {   // Grass
        {SPECIES_BULBASAUR,  SPECIES_VENUSAUR,   1}, {SPECIES_CHIKORITA, SPECIES_MEGANIUM,   2},
        {SPECIES_TREECKO,    SPECIES_SCEPTILE,   3}, {SPECIES_TURTWIG,   SPECIES_TORTERRA,   4},
        {SPECIES_SNIVY,      SPECIES_SERPERIOR,  5}, {SPECIES_CHESPIN,   SPECIES_CHESNAUGHT, 6},
        {SPECIES_ROWLET,     SPECIES_DECIDUEYE,  7}, {SPECIES_GROOKEY,   SPECIES_RILLABOOM,  8},
        {SPECIES_SPRIGATITO, SPECIES_MEOWSCARADA, 9},
    },
    {   // Fire
        {SPECIES_CHARMANDER, SPECIES_CHARIZARD,  1}, {SPECIES_CYNDAQUIL, SPECIES_TYPHLOSION, 2},
        {SPECIES_TORCHIC,    SPECIES_BLAZIKEN,   3}, {SPECIES_CHIMCHAR,  SPECIES_INFERNAPE,  4},
        {SPECIES_TEPIG,      SPECIES_EMBOAR,     5}, {SPECIES_FENNEKIN,  SPECIES_DELPHOX,    6},
        {SPECIES_LITTEN,     SPECIES_INCINEROAR, 7}, {SPECIES_SCORBUNNY, SPECIES_CINDERACE,  8},
        {SPECIES_FUECOCO,    SPECIES_SKELEDIRGE, 9},
    },
    {   // Water
        {SPECIES_SQUIRTLE,   SPECIES_BLASTOISE,  1}, {SPECIES_TOTODILE,  SPECIES_FERALIGATR, 2},
        {SPECIES_MUDKIP,     SPECIES_SWAMPERT,   3}, {SPECIES_PIPLUP,    SPECIES_EMPOLEON,   4},
        {SPECIES_OSHAWOTT,   SPECIES_SAMUROTT,   5}, {SPECIES_FROAKIE,   SPECIES_GRENINJA,   6},
        {SPECIES_POPPLIO,    SPECIES_PRIMARINA,  7}, {SPECIES_SOBBLE,    SPECIES_INTELEON,   8},
        {SPECIES_QUAXLY,     SPECIES_QUAQUAVAL,  9},
    },
};

// The regions each "sound" points to, home region first (it wins ties).
static const u8 sRegionGens[ASC_REGION_COUNT][3] =
{
    [ASC_REGION_SHORE]    = {3, 7, 1},   // Hoenn, Alola, Kanto
    [ASC_REGION_TREES]    = {2, 6, 0},   // Johto, Kalos
    [ASC_REGION_CITY]     = {5, 8, 0},   // Unova, Galar
    [ASC_REGION_CAMPFIRE] = {4, 9, 0},   // Sinnoh, Paldea
};

u32 Ascension_PackStarterAnswers(u32 style, u32 stat, u32 region)
{
    return ASC_STARTER_ANSWERED | (style & 3) | ((stat & 3) << 2) | ((region & 3) << 4);
}

// The storm answer's style for a species, by base stats (the weights the old role split used):
// offence leans on its best attacking stat and Speed, bulk on HP and defences, tempo on Speed.
static u32 StarterStyle(u32 species)
{
    u32 hp = GetSpeciesBaseStat(species, STAT_HP), spe = GetSpeciesBaseStat(species, STAT_SPEED);
    u32 offence = max(GetSpeciesBaseStat(species, STAT_ATK), GetSpeciesBaseStat(species, STAT_SPATK)) + spe / 2;
    u32 bulk = hp / 2 + (GetSpeciesBaseStat(species, STAT_DEF) + GetSpeciesBaseStat(species, STAT_SPDEF)) / 2;
    u32 tempo = spe / 2 + 40, sum = offence + bulk + tempo;
    // Shares of 300, rounded down as the old level-50 affinity split was, so the picks are unchanged.
    offence = 300 * offence / sum, bulk = 300 * bulk / sum, tempo = 300 * tempo / sum;
    if (offence >= bulk && offence >= tempo)   // ties go to the earlier style
        return ASC_STARTER_STYLE_OFFENCE;
    return bulk >= tempo ? ASC_STARTER_STYLE_BULK : ASC_STARTER_STYLE_TEMPO;
}

static u32 StarterBestStat(u32 species)
{
    const struct SpeciesInfo *info = &gSpeciesInfo[species];
    u32 bulk = (info->baseHP + info->baseDefense + info->baseSpDefense) / 3;
    if (info->baseSpeed >= info->baseSpAttack && info->baseSpeed >= bulk)
        return ASC_STARTER_SPEED;
    if (info->baseSpAttack >= bulk)
        return ASC_STARTER_SPATK;
    return ASC_STARTER_BULK;
}

static u32 RegionRank(u32 region, u32 gen)   // 0 = home region, 1-2 = also matches, 3 = no match
{
    u32 i;
    for (i = 0; i < 3; i++)
        if (sRegionGens[region][i] == gen)
            return i;
    return 3;
}

u32 Ascension_StarterForSlot(u32 slot, u32 answers)
{
    u32 style, stat, region, i, best = 0;
    s32 bestScore = -1;
    if (slot >= 3)
        slot = 0;
    if (!(answers & ASC_STARTER_ANSWERED))
        return sStarters[slot][2].first;   // the Hoenn trio
    style = answers & 3;
    stat = (answers >> 2) & 3;
    region = (answers >> 4) & 3;
    for (i = 0; i < 9; i++)
    {
        const struct AscStarter *s = &sStarters[slot][i];
        u32 rank = RegionRank(region, s->gen);
        // A region match always wins (100), then the final form's style (+20), then its
        // best stat (+10). Within a region set the home region wins ties (-rank), then the
        // earlier generation.
        s32 score = (rank < 3 ? 100 - rank : 0)
                  + (StarterStyle(s->final) == style ? 20 : 0)
                  + (StarterBestStat(s->final) == stat ? 10 : 0);
        if (score > bestScore)
        {
            bestScore = score;
            best = i;
        }
    }
    return sStarters[slot][best].first;
}

// F038c: the rival takes the starter from the offered trio that beats yours, in place of the Hoenn
// one their party lists, at the same evolution stage (Grovyle becomes, say, Quilava's Grass
// counterpart's middle stage). Returns SPECIES_NONE to keep the listed species.
static const u16 sHoennLines[3][3] =
{
    {SPECIES_TREECKO, SPECIES_GROVYLE, SPECIES_SCEPTILE},
    {SPECIES_TORCHIC, SPECIES_COMBUSKEN, SPECIES_BLAZIKEN},
    {SPECIES_MUDKIP, SPECIES_MARSHTOMP, SPECIES_SWAMPERT},
};

static u32 EvolveStages(u32 species, u32 stages)
{
    while (stages-- > 0)
    {
        const struct Evolution *evo = GetSpeciesEvolutions(species);
        if (evo == NULL || evo[0].method == EVOLUTIONS_END || evo[0].targetSpecies == SPECIES_NONE)
            break;
        species = evo[0].targetSpecies;
    }
    return species;
}

u32 Ascension_RivalStarterSpecies(u32 trainerClass, u32 species, u32 answers)
{
    u32 slot, stage, offered;
    if (trainerClass != TRAINER_CLASS_RIVAL || !(answers & ASC_STARTER_ANSWERED))
        return SPECIES_NONE;
    for (slot = 0; slot < 3; slot++)
        for (stage = 0; stage < 3; stage++)
            if (sHoennLines[slot][stage] == species)
            {
                offered = EvolveStages(Ascension_StarterForSlot(slot, answers), stage);
                return offered != species ? offered : SPECIES_NONE;
            }
    return SPECIES_NONE;
}
