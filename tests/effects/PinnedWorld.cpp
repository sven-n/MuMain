#include "stdafx.h"

#include "PinnedWorld.h"

#include "Core/Platform/IPlatformAudio.h"
#include "World/MapInfra/MapManager.h"

#include <cstring>
#include <memory>

namespace PinnedWorld
{
namespace
{
void FillBones(Bones& bones, float base)
{
    float value = base;
    for (int i = 0; i < MAX_BONES; ++i)
    {
        for (auto& row : bones[i])
        {
            for (float& element : row)
            {
                element = value;
                value += 0.125f;
            }
        }
    }
}

// CreateCharacterPointer leaves BoneTransform uninitialised (new vec34_t[]), so it points at bones with fixed values.
void SetUpCharacter(CHARACTER* character, int model, unsigned char tileX, Bones& bones, float boneBase)
{
    CreateCharacterPointer(character, model, tileX, HeroTileY, OwnerAngle);
    delete[] character->Object.BoneTransform;
    FillBones(bones, boneBase);
    character->Object.BoneTransform = bones.get();
}
} // namespace

World& GetWorld()
{
    static World world = []
    {
        World created;
        CHARACTER* previousCharacters = CharactersClient;
        CHARACTER* previousHero = Hero;
        CharactersClient = created.characters.get();
        Hero = created.Hero();
        SetUpCharacter(created.Hero(), MODEL_PLAYER, HeroTileX, created.heroBones, 1.f);
        SetUpCharacter(created.Monster(), MonsterModel, HeroTileX + 2, created.monsterBones, -1.f);
        created.ResetModels();
        FillBones(created.patternBones, 500.f);
        created.heroBefore = created.Hero()->Object;
        created.monsterBefore = created.Monster()->Object;
        CharactersClient = previousCharacters;
        Hero = previousHero;
        return created;
    }();
    return world;
}

void World::ResetModels()
{
    for (int i = 0; i < MAX_MODELS; ++i)
    {
        BMD& model = models[i];
        std::destroy_at(&model);
        // BMD's constructor leaves most of its members as they were: zero them first.
        std::memset(static_cast<void*>(&model), 0, sizeof(BMD));
        std::construct_at(&model);
        // What effect code transforms by and animates with (TransformPosition, TransformByObjectBone, Animation,
        // PlayAnimation): an unscaled body at the origin, unturned, at the start of its first action.
        model.BodyScale = 1.f;
        Vector(0.f, 0.f, 0.f, model.BodyOrigin);
        Vector(0.f, 0.f, 0.f, model.BodyAngle);
        model.BodyHeight = 0.f;
        Vector(0.f, 0.f, 0.f, model.BodyLight);
        model.BoneHead = 0;
        model.Velocity = 0.f;
        model.CurrentAction = 0;
        model.PriorAction = 0;
        model.CurrentAnimation = 0.f;
        model.CurrentAnimationFrame = 0;
    }
    // The owners' models have as many bones as the owners' bone arrays, for code that picks a bone.
    models[MODEL_PLAYER].NumBones = MAX_BONES;
    models[MonsterModel].NumBones = MAX_BONES;
}

PinnedGlobals::PinnedGlobals(float frameFactor, mu::IPlatformAudio* audio)
    : m_frameFactor(FPS_ANIMATION_FACTOR), m_worldTime(WorldTime), m_scene(SceneFlag), m_world(gMapManager.WorldActive),
      m_hero(Hero), m_characters(CharactersClient), m_audio(g_platformAudio), m_models(Models)
{
    World& world = GetWorld();
    g_platformAudio = audio;
    FPS_ANIMATION_FACTOR = frameFactor;
    WorldTime = PinnedWorldTime;
    SceneFlag = MAIN_SCENE;
    gMapManager.WorldActive = PinnedMap;
    CharactersClient = world.characters.get();
    Hero = world.Hero();
    Models = world.models.get();
}

PinnedGlobals::~PinnedGlobals()
{
    FPS_ANIMATION_FACTOR = m_frameFactor;
    WorldTime = m_worldTime;
    SceneFlag = m_scene;
    gMapManager.WorldActive = m_world;
    Hero = m_hero;
    CharactersClient = m_characters;
    g_platformAudio = m_audio;
    Models = m_models;
}
} // namespace PinnedWorld
