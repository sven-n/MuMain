#include "stdafx.h"

#include "SummonerCastAction.h"

#include "Engine/AI/ZzzAI.h"

namespace GameLogic::Combat
{
namespace
{
int CastActionFor(int mountType)
{
    switch (mountType)
    {
    case MODEL_HORN_OF_UNIRIA:
        return PLAYER_SKILL_SLEEP_UNI;
    case MODEL_HORN_OF_DINORANT:
        return PLAYER_SKILL_SLEEP_DINO;
    case MODEL_HORN_OF_FENRIR:
        return PLAYER_SKILL_SLEEP_FENRIR;
    default:
        return PLAYER_SKILL_SLEEP;
    }
}
} // namespace

void PlaySummonerCastAction(CHARACTER* character, int skill)
{
    character->Skill = static_cast<WORD>(skill);
    SetAction(&character->Object, CastActionFor(character->Helper.Type));
}
} // namespace GameLogic::Combat
