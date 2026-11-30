// Tests of which base skill a master skill resolves to.

#include "stdafx.h"

#include "doctest.h"

#include "GameLogic/Skills/SkillManager.h"

TEST_CASE("Berserker Proficiency resolves to the Berserker base skill [gamelogic][skills]")
{
    CHECK(gSkillManager.MasterSkillToBaseSkillIndex(AT_SKILL_BerserkerProficiency) == AT_SKILL_ALICE_BERSERKER);
}
