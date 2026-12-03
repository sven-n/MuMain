#include "stdafx.h"

#include "SummonerCastEffects.h"

#include "Core/Utilities/Random.h"
#include "Render/Effects/StatDownDebuffLights.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Textures/ZzzOpenglUtil.h"

namespace Render::Effects::SummonerCastEffects
{
namespace
{
constexpr int LeftHandBone = 37; // "Bip01 L Hand"
constexpr float ShinyDegreesPerMillisecond = 0.0006f * 360.0f;
constexpr int FullTurnDegrees = 360;

// Blind draws its sprites and particles with their own subtypes; the other curses share the plain ones.
enum class CastStyle
{
    None,
    Plain,
    Blind,
};

// The three light layers of a cast. Only Sleep colors them differently.
enum class Layer
{
    Shiny,
    PinLight,
    Cloud,
};

CastStyle StyleOf(ActionSkillType skill)
{
    if (skill == AT_SKILL_ALICE_BLIND)
    {
        return CastStyle::Blind;
    }

    return IsCurseCastSkill(skill) ? CastStyle::Plain : CastStyle::None;
}

void SetSleepColor(Layer layer, vec3_t light)
{
    switch (layer)
    {
    case Layer::Shiny:
        Vector(0.5f, 0.2f, 0.8f, light);
        break;
    case Layer::PinLight:
        Vector(0.7f, 0.0f, 0.8f, light);
        break;
    case Layer::Cloud:
        Vector(0.6f, 0.1f, 0.8f, light);
        break;
    }
}

void SetCastColor(ActionSkillType skill, Layer layer, vec3_t light)
{
    switch (skill)
    {
    case AT_SKILL_ALICE_SLEEP:
    case AT_SKILL_ALICE_SLEEP_STR:
        SetSleepColor(layer, light);
        break;
    case AT_SKILL_ALICE_THORNS:
        Vector(0.8f, 0.5f, 0.2f, light);
        break;
    case AT_SKILL_ALICE_BERSERKER:
    case AT_SKILL_ALICE_BERSERKER_STR:
        Vector(1.0f, 0.1f, 0.2f, light);
        break;
    case AT_SKILL_ALICE_WEAKNESS:
        Vector(0.8f, 0.1f, 0.1f, light);
        break;
    case AT_SKILL_ALICE_ENERVATION:
        VectorCopy(StatDownDebuffLights::DefenseDownColor, light);
        break;
    default:
        Vector(1.0f, 1.0f, 1.0f, light);
        break;
    }
}

int SpriteSubTypeOf(CastStyle style)
{
    return style == CastStyle::Blind ? 1 : 0;
}

void CreateShiny(ActionSkillType skill, CastStyle style, vec3_t position, OBJECT* o)
{
    vec3_t light;
    SetCastColor(skill, Layer::Shiny, light);
    const float rotation = WorldTime * ShinyDegreesPerMillisecond;
    const int subType = SpriteSubTypeOf(style);
    CreateSprite(BITMAP_SHINY + 5, position, 1.0f, light, o, rotation, subType);
    CreateSprite(BITMAP_SHINY + 5, position, 0.7f, light, o, -rotation, subType);
}

void CreatePinLight(ActionSkillType skill, CastStyle style, vec3_t position, OBJECT* o)
{
    vec3_t light;
    SetCastColor(skill, Layer::PinLight, light);
    const int subType = SpriteSubTypeOf(style);
    CreateSprite(BITMAP_PIN_LIGHT, position, 1.7f, light, o, (float)(Random::Rand() % FullTurnDegrees), subType);
    CreateSprite(BITMAP_PIN_LIGHT, position, 1.5f, light, o, (float)(Random::Rand() % FullTurnDegrees), subType);
}

void CreateCloud(ActionSkillType skill, CastStyle style, vec3_t position, OBJECT* o)
{
    if (!rand_fps_check(1))
    {
        return;
    }

    vec3_t light;
    SetCastColor(skill, Layer::Cloud, light);
    const bool blind = style == CastStyle::Blind;
    CreateParticle(BITMAP_LIGHT + 2, position, o->Angle, light, blind ? 4 : 0, 1.0f);
    CreateParticle(BITMAP_CLUD64, position, o->Angle, light, blind ? 5 : 3, 0.5f);
}
} // namespace

void LatchCastSkill(CHARACTER& character)
{
    if (IsCurseCastSkill(character.Skill))
    {
        character.CastEffectSkill = character.Skill;
    }
}

ActionSkillType CastSkillOf(CHARACTER& character)
{
    LatchCastSkill(character);
    return static_cast<ActionSkillType>(character.CastEffectSkill);
}

void Create(CHARACTER& character, BMD& model)
{
    const ActionSkillType skill = CastSkillOf(character);
    const CastStyle style = StyleOf(skill);
    if (style == CastStyle::None)
    {
        return;
    }

    OBJECT* o = &character.Object;
    vec3_t relative = {0.f, 0.f, 0.f};
    vec3_t hand = {0.f, 0.f, 0.f};
    model.TransformPosition(o->BoneTransform[LeftHandBone], relative, hand, true);

    CreateShiny(skill, style, hand, o);
    CreatePinLight(skill, style, hand, o);
    CreateCloud(skill, style, hand, o);
}
} // namespace Render::Effects::SummonerCastEffects
