#pragma once

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzObject.h"
#include "Render/Models/ZzzBMD.h"
#include "Scenes/SceneCore.h"

#include <memory>

namespace mu
{
class IPlatformAudio;
}

// The world the effect tests pin, so a recording gives the same values in every run and on every platform: a hero and
// a monster owner with bones of fixed values, an object and bones a slot can point at, the seed, the scene, the map
// and the clock.
namespace PinnedWorld
{
constexpr unsigned RecordSeed = 20261003;
constexpr double PinnedWorldTime = 1234567.25;
constexpr int PinnedMap = 0; // Lorencia
constexpr unsigned char HeroTileX = 102;
constexpr unsigned char HeroTileY = 98;
constexpr float OwnerAngle = 45.f;
constexpr int MonsterModel = MODEL_PLAYER + 3; // any model number other than the player

using Bones = std::unique_ptr<vec34_t[]>;

struct World
{
    std::unique_ptr<CHARACTER[]> characters{new CHARACTER[MAX_CHARACTERS_CLIENT + 1]{}};
    // Empty model slots, for code that looks up an owner's model.
    std::unique_ptr<BMD[]> models{new BMD[MAX_MODELS]};
    OBJECT patternObject; // what a slot's Owner/Target points at in pattern B
    Bones patternBones{new vec34_t[MAX_BONES]{}};
    Bones heroBones{new vec34_t[MAX_BONES]{}};
    Bones monsterBones{new vec34_t[MAX_BONES]{}};
    OBJECT heroBefore;
    OBJECT monsterBefore;

    CHARACTER* Hero()
    {
        return &characters[0];
    }
    CHARACTER* Monster()
    {
        return &characters[1];
    }
    // The hero and the monster as they were set up.
    void ResetOwners()
    {
        Hero()->Object = heroBefore;
        Monster()->Object = monsterBefore;
    }
    // Every model slot empty again, the owners' with their bone counts: code that transforms by a model keeps
    // its origin and scale in it.
    void ResetModels();
};

// Set up once, with the game's own CreateCharacterPointer.
World& GetWorld();

// Pins the globals the effect code reads (the frame factor, the clock, the scene, the map, the hero, the characters,
// the audio backend, the model slots) and restores them afterwards.
class PinnedGlobals
{
public:
    PinnedGlobals(float frameFactor, mu::IPlatformAudio* audio);
    ~PinnedGlobals();
    PinnedGlobals(const PinnedGlobals&) = delete;
    PinnedGlobals& operator=(const PinnedGlobals&) = delete;

private:
    float m_frameFactor;
    double m_worldTime;
    EGameScene m_scene;
    int m_world;
    CHARACTER* m_hero;
    CHARACTER* m_characters;
    mu::IPlatformAudio* m_audio;
    BMD* m_models;
};
} // namespace PinnedWorld
