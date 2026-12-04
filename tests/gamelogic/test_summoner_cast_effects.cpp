// Tests of which skill a Summoner curse cast draws its hand lights for (#1099).

#include "stdafx.h"

#include "doctest.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Render/Effects/SummonerCastEffects.h"

using Render::Effects::SummonerCastEffects::CastLayer;
using Render::Effects::SummonerCastEffects::CastSkillOf;
using Render::Effects::SummonerCastEffects::IsCurseCastSkill;
using Render::Effects::SummonerCastEffects::LatchCastSkill;
using Render::Effects::SummonerCastEffects::SetCastColor;

TEST_CASE("Summoner cast lights: the curse skills are the ones the cast action plays")
{
    CHECK(IsCurseCastSkill(AT_SKILL_ALICE_SLEEP));
    CHECK(IsCurseCastSkill(AT_SKILL_ALICE_SLEEP_STR));
    CHECK(IsCurseCastSkill(AT_SKILL_ALICE_BLIND));
    CHECK(IsCurseCastSkill(AT_SKILL_ALICE_THORNS));
    CHECK(IsCurseCastSkill(AT_SKILL_ALICE_BERSERKER));
    CHECK(IsCurseCastSkill(AT_SKILL_ALICE_BERSERKER_STR));
    CHECK(IsCurseCastSkill(AT_SKILL_BerserkerProficiency));
    CHECK(IsCurseCastSkill(AT_SKILL_ALICE_WEAKNESS));
    CHECK(IsCurseCastSkill(AT_SKILL_ALICE_ENERVATION));

    CHECK_FALSE(IsCurseCastSkill(0));
    CHECK_FALSE(IsCurseCastSkill(AT_SKILL_ALICE_DRAINLIFE));
    CHECK_FALSE(IsCurseCastSkill(AT_SKILL_ALICE_CHAINLIGHTNING));
}

TEST_CASE("Summoner cast lights: a caster's own skill picks them, not the hero's selected skill")
{
    CHARACTER caster{};
    caster.Skill = AT_SKILL_ALICE_BERSERKER;

    CHECK(CastSkillOf(caster) == AT_SKILL_ALICE_BERSERKER);
}

TEST_CASE("Summoner cast lights: the skill stays after combat clears Skill mid-animation")
{
    CHARACTER caster{};
    caster.Skill = AT_SKILL_ALICE_SLEEP;
    CHECK(CastSkillOf(caster) == AT_SKILL_ALICE_SLEEP);

    caster.Skill = 0;
    CHECK(CastSkillOf(caster) == AT_SKILL_ALICE_SLEEP);
}

TEST_CASE("Summoner cast lights: the next curse cast replaces the kept skill")
{
    CHARACTER caster{};
    caster.Skill = AT_SKILL_ALICE_SLEEP;
    CHECK(CastSkillOf(caster) == AT_SKILL_ALICE_SLEEP);

    caster.Skill = AT_SKILL_ALICE_ENERVATION;
    CHECK(CastSkillOf(caster) == AT_SKILL_ALICE_ENERVATION);

    caster.Skill = AT_SKILL_ALICE_DRAINLIFE;
    CHECK(CastSkillOf(caster) == AT_SKILL_ALICE_ENERVATION);
}

TEST_CASE("Summoner cast lights: a cast started off screen keeps its skill when the caster comes into view")
{
    CHARACTER caster{};
    caster.Skill = AT_SKILL_ALICE_BERSERKER;
    CHECK(CastSkillOf(caster) == AT_SKILL_ALICE_BERSERKER);

    // Off screen nothing is drawn, but every frame's move latches the new cast before combat clears Skill.
    caster.Skill = AT_SKILL_ALICE_SLEEP;
    LatchCastSkill(caster);
    caster.Skill = 0;

    CHECK(CastSkillOf(caster) == AT_SKILL_ALICE_SLEEP);
}

TEST_CASE("Summoner cast lights: Berserker Proficiency keeps its skill and draws the Berserker color")
{
    CHARACTER caster{};
    caster.Skill = AT_SKILL_BerserkerProficiency;
    LatchCastSkill(caster);
    caster.Skill = 0;
    CHECK(CastSkillOf(caster) == AT_SKILL_BerserkerProficiency);

    for (const CastLayer layer : {CastLayer::Shiny, CastLayer::PinLight, CastLayer::Cloud})
    {
        vec3_t berserker;
        vec3_t proficiency;
        SetCastColor(AT_SKILL_ALICE_BERSERKER, layer, berserker);
        SetCastColor(AT_SKILL_BerserkerProficiency, layer, proficiency);
        CHECK(proficiency[0] == berserker[0]);
        CHECK(proficiency[1] == berserker[1]);
        CHECK(proficiency[2] == berserker[2]);
    }
}
