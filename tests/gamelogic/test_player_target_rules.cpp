#include "stdafx.h"
#include "doctest.h"

// Rules that make another player a target without Ctrl (GameLogic/Combat/PlayerTargetRules.h).

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "GameLogic/Combat/PlayerTargetRules.h"
#include "World/MapInfra/MapManager.h"

#include <memory>

bool CheckAttack();
bool CheckAttack_Fenrir(CHARACTER* c);

namespace
{
constexpr int HeroSlot = 0;
constexpr int OtherSlot = 1;

int g_asked = 0;

bool AnyPlayer(const CHARACTER&)
{
    ++g_asked;
    return true;
}

bool NoPlayer(const CHARACTER&)
{
    ++g_asked;
    return false;
}

// Two players in Lorencia, the hero and another one under the cursor.
struct PlayersScope
{
    std::unique_ptr<CHARACTER[]> characters = std::make_unique<CHARACTER[]>(MAX_CHARACTERS_CLIENT + 1);
    CHARACTER* previousCharacters = CharactersClient;
    CHARACTER* previousHero = Hero;
    int previousSelected = SelectedCharacter;
    int previousWorld = gMapManager.WorldActive;

    PlayersScope()
    {
        gMapManager.WorldActive = WD_0LORENCIA;
        CharactersClient = characters.get();
        Hero = &characters[HeroSlot];
        for (const int slot : {HeroSlot, OtherSlot})
        {
            characters[slot].Object.Live = true;
            characters[slot].Object.Kind = KIND_PLAYER;
        }
        SelectedCharacter = OtherSlot;
        g_asked = 0;
    }

    ~PlayersScope()
    {
        gMapManager.WorldActive = previousWorld;
        SelectedCharacter = previousSelected;
        Hero = previousHero;
        CharactersClient = previousCharacters;
    }

    PlayersScope(const PlayersScope&) = delete;
    PlayersScope& operator=(const PlayersScope&) = delete;
};
} // namespace

TEST_CASE("Player target rules: asked in order until one says yes, and gone once removed [combat][player_target]")
{
    PlayersScope scope;
    const CHARACTER& other = scope.characters[OtherSlot];
    CHECK_FALSE(GameLogic::Combat::IsPlayerTargetByRule(other));

    const int no = GameLogic::Combat::AddPlayerTargetRule(&NoPlayer);
    const int yes = GameLogic::Combat::AddPlayerTargetRule(&AnyPlayer);
    CHECK(GameLogic::Combat::IsPlayerTargetByRule(other));
    CHECK(g_asked == 2);

    GameLogic::Combat::RemovePlayerTargetRule(yes);
    CHECK_FALSE(GameLogic::Combat::IsPlayerTargetByRule(other));
    GameLogic::Combat::RemovePlayerTargetRule(no);
    g_asked = 0;
    CHECK_FALSE(GameLogic::Combat::IsPlayerTargetByRule(other));
    CHECK(g_asked == 0);
}

TEST_CASE("Player target rules: a rule makes the player under the cursor a target, never the hero [combat][player_target]")
{
    PlayersScope scope;
    const int rule = GameLogic::Combat::AddPlayerTargetRule(&AnyPlayer);

    CHECK(CheckAttack());
    CHECK(CheckAttack_Fenrir(&scope.characters[OtherSlot]));
    CHECK(g_asked == 2);

    // A dead player is refused before any rule is asked.
    scope.characters[OtherSlot].Dead = 1;
    g_asked = 0;
    CHECK_FALSE(CheckAttack());
    CHECK(g_asked == 0);

    // The hero is never asked about.
    SelectedCharacter = HeroSlot;
    g_asked = 0;
    CheckAttack_Fenrir(Hero);
    CHECK(g_asked == 0);

    GameLogic::Combat::RemovePlayerTargetRule(rule);
}
