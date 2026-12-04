#include "stdafx.h"
#include "doctest.h"

#include "Core/Platform/IPlatformAudio.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Models/ZzzBMD.h"
#include "World/MapInfra/w_MapProcess.h"

#include "EffectTestData.h"

#include <algorithm>
#include <map>
#include <memory>
#include <vector>

extern float FPS_ANIMATION_FACTOR;

// The Rage Fighter's Chain Drive (BITMAP_SWORDEFF) and Killing Blow (BITMAP_SBUMB) as their move handlers play them
// (Render/Effects/Behaviors/MoveHandlers.cpp), with a target in view and with FindCharacterIndex's "not found"
// index: only what they create at the target needs one; their sounds and LifeTime steps play either way.
namespace
{
constexpr int CasterIndex = 1;
constexpr int TargetIndex = 5;
constexpr int NotFound = MAX_CHARACTERS_CLIENT;
constexpr int CasterModel = MODEL_PLAYER;
constexpr int CasterBones = 6;
constexpr int GiantSwingKeys = 20;

// An audio backend that counts the sounds started.
class CountingAudio final : public mu::IPlatformAudio
{
public:
    std::map<int, int> plays;

    bool Initialize() override
    {
        return true;
    }
    void Shutdown() override {}
    void LoadSound(ESound, const wchar_t*, int, bool) override {}
    bool PlaySound(ESound buffer, const void*, bool) override
    {
        ++plays[static_cast<int>(buffer)];
        return true;
    }
    void StopSound(ESound, bool) override {}
    void AllStopSound() override {}
    void ReleaseSound(ESound) override {}
    void Set3DSoundPosition() override {}
    void SetVolume(ESound, long) override {}
    void SetMasterVolume(long) override {}
    void PlayMusic(const char*, bool) override {}
    void StopMusic(const char*, bool) override {}
    bool IsEndMusic() override
    {
        return true;
    }
    int GetMusicPosition() override
    {
        return 0;
    }
    void SetBGMVolume(float) override {}
    void SetSFXVolume(float) override {}
    float GetBGMVolume() const override
    {
        return 0.f;
    }
    float GetSFXVolume() const override
    {
        return 0.f;
    }

    int Plays(ESound sound) const
    {
        const auto found = plays.find(static_cast<int>(sound));
        return found == plays.end() ? 0 : found->second;
    }
};

// A caster aiming at `targetIndex`, mid-way through its Chain Drive swing, with the shipped effect rows.
struct RageScope
{
    std::unique_ptr<BMD[]> models{new BMD[MAX_MODELS]};
    std::unique_ptr<CHARACTER[]> characters{new CHARACTER[MAX_CHARACTERS_CLIENT]{}};
    std::unique_ptr<vec34_t[]> casterPose{new vec34_t[MAX_BONES]{}};
    std::vector<Action_t> casterActions = std::vector<Action_t>(PLAYER_SKILL_GIANTSWING + 1);
    CountingAudio audio;
    BMD* previousModels = Models;
    CHARACTER* previousCharacters = CharactersClient;
    CHARACTER* previousHero = Hero;
    MapProcessPtr previousMapProcess = g_MapProcess;
    mu::IPlatformAudio* previousAudio = g_platformAudio;
    float previousFrameFactor = FPS_ANIMATION_FACTOR;

    explicit RageScope(int targetIndex)
    {
        EffectTestData::BuildShippedRegistry();
        Models = models.get();
        CharactersClient = characters.get();
        Hero = nullptr;
        g_MapProcess = MapProcess::Make();
        g_platformAudio = &audio;
        FPS_ANIMATION_FACTOR = 1.f;
        ClearPools();

        casterActions[PLAYER_SKILL_GIANTSWING].NumAnimationKeys = GiantSwingKeys;
        Models[CasterModel].NumActions = static_cast<short>(casterActions.size());
        Models[CasterModel].Actions = casterActions.data();
        Models[CasterModel].NumBones = CasterBones;

        OBJECT& caster = Caster();
        caster.Live = true;
        caster.Visible = true;
        caster.Type = CasterModel;
        caster.Scale = 1.f;
        caster.BoneTransform = casterPose.get();
        caster.AnimationFrame = 12.f;
        caster.m_sTargetIndex = static_cast<short>(targetIndex);
        Vector(12800.f, 12800.f, 100.f, caster.Position);

        OBJECT& target = characters[TargetIndex].Object;
        target.Live = true;
        target.Visible = true;
        Vector(13000.f, 12800.f, 100.f, target.Position);
    }

    ~RageScope()
    {
        ClearPools();
        Caster().BoneTransform = nullptr;
        Models[CasterModel].Actions = nullptr;
        Models[CasterModel].NumActions = 0;
        Models[CasterModel].NumBones = 0;
        FPS_ANIMATION_FACTOR = previousFrameFactor;
        g_platformAudio = previousAudio;
        g_MapProcess = previousMapProcess;
        Hero = previousHero;
        CharactersClient = previousCharacters;
        Models = previousModels;
    }

    static void ClearPools()
    {
        for (int i = 0; i < MAX_EFFECTS; ++i)
            Effects[i].Live = false;
        for (int i = 0; i < MAX_PARTICLES; ++i)
            Particles[i].Live = false;
    }

    OBJECT& Caster()
    {
        return characters[CasterIndex].Object;
    }

    // As MonkSystem's RageCreateEffect casts them.
    void CastChainDrive()
    {
        OBJECT& caster = Caster();
        CreateEffect(BITMAP_SWORDEFF, caster.Position, caster.Angle, caster.Light, 0, &caster);
    }
    void CastKillingBlow()
    {
        OBJECT& caster = Caster();
        vec3_t at{13000.f, 12800.f, 100.f};
        CreateEffect(BITMAP_SBUMB, at, caster.Angle, caster.Light, 0, &caster, -1, 0, 0, 0, 2.1f);
    }
};

// The effects of `type` created since the pools were cleared and still alive.
int LiveEffects(int type)
{
    int count = 0;
    for (int i = 0; i < MAX_EFFECTS; ++i)
        if (Effects[i].Live && Effects[i].Type == type)
            ++count;
    return count;
}

int LiveParticles(int type)
{
    int count = 0;
    for (int i = 0; i < MAX_PARTICLES; ++i)
        if (Particles[i].Live && Particles[i].Type == type)
            ++count;
    return count;
}

bool Alive(int type)
{
    return LiveEffects(type) > 0;
}
} // namespace

TEST_CASE("Chain Drive plays its two blows once each, with its target in view or not [effects]")
{
    for (const int targetIndex : {TargetIndex, NotFound})
    {
        CAPTURE(targetIndex);
        RageScope scope(targetIndex);
        scope.CastChainDrive();
        REQUIRE(Alive(BITMAP_SWORDEFF));

        // The first move runs both blows: the caster is past frame 11.
        MoveEffects();
        CHECK(scope.audio.Plays(SOUND_RAGESKILL_GIANTSWING_ATTACK) == 2);
        CHECK(LiveEffects(MODEL_SHOCKWAVE01) == 1);
        CHECK(LiveEffects(MODEL_SHOCKWAVE02) == 1);
        CHECK(LiveEffects(BITMAP_DAMAGE1) == (targetIndex == TargetIndex ? 1 : 0));
        CHECK(LiveEffects(BITMAP_SHINY + 4) == (targetIndex == TargetIndex ? 1 : 0));

        // Nothing repeats while the swing goes on.
        for (int move = 0; move < 10; ++move)
            MoveEffects();
        CHECK(scope.audio.Plays(SOUND_RAGESKILL_GIANTSWING_ATTACK) == 2);
        CHECK(LiveEffects(MODEL_SHOCKWAVE01) <= 1);
        CHECK(LiveEffects(MODEL_SHOCKWAVE02) <= 1);
    }
}

TEST_CASE("Chain Drive's effect ends with the swing [effects]")
{
    RageScope scope(TargetIndex);
    scope.CastChainDrive();
    scope.Caster().AnimationFrame = GiantSwingKeys + 1.f;
    MoveEffects();
    CHECK_FALSE(Alive(BITMAP_SWORDEFF));
}

TEST_CASE("Killing Blow plays its three thrust sounds with its target in view or not, and sparks only at a target "
          "[effects]")
{
    for (const int targetIndex : {TargetIndex, NotFound})
    {
        CAPTURE(targetIndex);
        RageScope scope(targetIndex);
        scope.CastKillingBlow();
        REQUIRE(Alive(BITMAP_SBUMB));

        int sparks = 0;
        for (int move = 0; move < 60 && Alive(BITMAP_SBUMB); ++move)
        {
            MoveEffects();
            sparks = std::max(sparks, LiveParticles(BITMAP_SBUMB));
        }
        CHECK_FALSE(Alive(BITMAP_SBUMB));
        CHECK(scope.audio.Plays(SOUND_RAGESKILL_THRUST_ATTACK) == 3);
        if (targetIndex == TargetIndex)
            CHECK(sparks > 0);
        else
            CHECK(sparks == 0);
    }
}

TEST_CASE("A skill's target slot whose character is gone counts as no target [effects]")
{
    RageScope scope(TargetIndex);
    scope.characters[TargetIndex].Object.Live = false;
    scope.CastChainDrive();
    MoveEffects();
    CHECK(scope.audio.Plays(SOUND_RAGESKILL_GIANTSWING_ATTACK) == 2);
    CHECK(LiveEffects(BITMAP_DAMAGE1) == 0);
    CHECK(LiveEffects(BITMAP_SHINY + 4) == 0);
}
