#pragma once

#include "Core/Globals/_enum.h"

class BMD;
class CHARACTER;
class OBJECT;

// The lights a Summoner curse cast (Sleep, Blind, Thorns, Berserker, Weakness, Innovation) draws at the caster's left
// hand while it plays the cast action. They are colored by the skill the caster casts, for every player.
namespace Render::Effects::SummonerCastEffects
{
[[nodiscard]] constexpr bool IsCurseCastSkill(int skill)
{
    switch (skill)
    {
    case AT_SKILL_ALICE_SLEEP:
    case AT_SKILL_ALICE_SLEEP_STR:
    case AT_SKILL_ALICE_BLIND:
    case AT_SKILL_ALICE_THORNS:
    case AT_SKILL_ALICE_BERSERKER:
    case AT_SKILL_ALICE_BERSERKER_STR:
    case AT_SKILL_ALICE_WEAKNESS:
    case AT_SKILL_ALICE_ENERVATION:
        return true;
    default:
        return false;
    }
}

// Keeps the curse skill in `Skill` in `CastEffectSkill`. The skill packets store a cast's skill in `Skill`, but
// combat clears that field before the cast animation ends, so MoveCharacter calls this every frame for every
// character, also one culled off screen, and the lights still know the skill when the caster comes into view.
void LatchCastSkill(CHARACTER& character);

// The skill `character`'s cast draws: the last curse skill latched for it.
ActionSkillType CastSkillOf(CHARACTER& character);

// Creates this frame's cast lights at `character`'s left hand; `model` is its body model.
void Create(CHARACTER& character, BMD& model);
} // namespace Render::Effects::SummonerCastEffects
