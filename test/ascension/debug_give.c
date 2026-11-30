#include "global.h"
#include "test/test.h"
#include "ascension_debug_give.h"

// F037 (D051-5): Find item matches part of a name, ignoring case.
TEST("Debug give (F037): item search matches part of a name, ignoring case")
{
    EXPECT(Ascension_DebugTextContains(COMPOUND_STRING("Rare Candy"), COMPOUND_STRING("candy")));
    EXPECT(Ascension_DebugTextContains(COMPOUND_STRING("Rare Candy"), COMPOUND_STRING("RARE")));
    EXPECT(Ascension_DebugTextContains(COMPOUND_STRING("Charizardite X"), COMPOUND_STRING("zard")));
    EXPECT(Ascension_DebugTextContains(COMPOUND_STRING("Potion"), COMPOUND_STRING("")));
    EXPECT(!Ascension_DebugTextContains(COMPOUND_STRING("Potion"), COMPOUND_STRING("candy")));
    EXPECT(!Ascension_DebugTextContains(COMPOUND_STRING("Ice"), COMPOUND_STRING("Ice Heal")));
}
