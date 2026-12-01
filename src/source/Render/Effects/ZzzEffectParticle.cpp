///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Render/Effects/PreviewSlots.h"
#include "Camera/CameraState.h"
#include "Core/Utilities/Random.h"
#include "Render/Effects/EffectDraw.h"
#include "Core/Utilities/DrawSpawnCheck.h"
#include "Render/Models/BoneManager.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Textures/ZzzTexture.h"
#include "Engine/AI/ZzzAI.h"
#include "ZzzEffect.h"
#include "Audio/DSPlaySound.h"
#include "Network/Server/WSclient.h"
#include "World/MapInfra/MapManager.h"
#include "UI/Core/WindowSystem.h"
#include "Core/Utilities/FrameProfiler.h"
#include "Render/Renderer/MuRenderer.h"
#include "Render/Effects/ParticleDrawOrder.h"
#include "Data/GameConfig/GameConfig.h"
#include "Scenes/MainScene.h"

vec3_t g_vParticleWind = { 0.0f, 0.0f, 0.0f };
vec3_t g_vParticleWindVelo = { 0.0f, 0.0f, 0.0f };

void HandPosition(PARTICLE* o)
{
    OBJECT* Owner = o->Target;
    BMD* b = &Models[Owner->Type];
    vec3_t p;
    switch (o->Type)
    {
    case BITMAP_FLARE_RED:
    case BITMAP_SHINY + 2:
        Vector(0.f, -120.f, 0.f, p);
        break;
    default:
        Vector(0.f, 0.f, 0.f, p);
        break;
    }
    VectorCopy(Owner->Position, b->BodyOrigin);
    b->TransformPosition(Owner->BoneTransform[Hero->Weapon[o->SubType % 2].LinkBone], p, o->Position, true);
}

int CreateParticleFpsChecked(int Type, vec3_t Position, vec3_t Angle, vec3_t Light, int SubType, float Scale, OBJECT* Owner)
{
    if (rand_fps_check(1))
    {
        return CreateParticle(Type, Position, Angle, Light, SubType, Scale, Owner);
    }
    else
    {
        return false;
    }
}

int CreateParticle(int Type, vec3_t Position, vec3_t Angle, vec3_t Light, int SubType, float Scale, OBJECT* Owner)
{
    Diagnostics::DrawSpawnCheck::Note("particle");
    if (g_pOption && !g_pOption->GetRenderAllEffects())
    {
        return false;
    }

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        PARTICLE* o = &Particles[i];
        if (!o->Live)
        {
            o->Live = true;
            Render::Effects::PreviewSlots::Born(Render::Effects::PreviewSlots::List::Particle, i);
            o->Type = Type;
            o->TexType = Type;
            o->SubType = SubType;

            VectorCopy(Position, o->Position);
            VectorCopy(Position, o->StartPosition);
            VectorCopy(Light, o->Light);
            o->Scale = Scale;
            o->Gravity = 0.f;
            o->LifeTime = 2;
            o->Frame = 0;
            o->Target = Owner;
            o->Rotation = 0.f;
            o->bEnableMove = true;
            VectorCopy(Angle, o->Angle);
            Vector(0.f, 0.f, 0.f, o->Velocity);

            vec3_t p;
            float Matrix[3][4];
            switch (o->Type)
            {
            case BITMAP_EFFECT:
                if (o->SubType == 1)
                {
                    o->TexType = BITMAP_EXT_LOG_IN + 2;
                    o->Scale = (float)(Random::Rand() % 10 + 20) * 0.01f;
                    o->Gravity = (float)(Random::Rand() % 10 + 20) * 0.05f;
                }
                else if (o->SubType == 2)
                {
                    o->Gravity = 0.0f;
                    o->Scale = (float)(Random::Rand() % 5 + 12) * 0.1f;
                }
                else if (o->SubType == 3)
                {
                    o->TexType = BITMAP_CLUD64;
                    o->Scale = (float)(Random::Rand() % 5 + 10) * 0.01f;
                    o->Gravity = (float)(Random::Rand() % 10 + 20) * 0.05f;
                }
                else if (o->SubType == 0)
                {
                    o->Gravity = 0.0f;
                    o->Scale = (float)(Random::Rand() % 5 + 20) * 0.1f;
                }
                o->LifeTime = 20 + Random::Rand() % 3;
                if (o->SubType == 2)
                {
                    o->LifeTime = 40 + Random::Rand() % 3;
                }
                o->Position[0] += ((float)(Random::Rand() % 50 - 25));
                o->Position[1] += ((float)(Random::Rand() % 50 - 25));
                o->Position[2] += ((float)(Random::Rand() % 200 - 100) + 250.0f);

                if (o->SubType == 4)
                {
                    o->Gravity = 0.0f;
                    o->Scale = (float)(Random::Rand() % 5 + 20) * 0.1f * 1.3f;
                    o->Position[0] = Position[0] + (float)(Random::Rand() % 80 - 40) * 1.3f;
                    o->Scale = (float)(Random::Rand() % 5 + 20) * 0.1f;

                    o->Position[0] = Position[0] + (float)(Random::Rand() % 80 - 40);
                    o->Position[2] -= 100.f;
                }
                else if (o->SubType == 5)
                {
                    o->TexType = BITMAP_EXT_LOG_IN + 2;
                    o->Scale = (float)(Random::Rand() % 10 + 20) * 0.01f * 1.3f;
                    o->Gravity = (float)(Random::Rand() % 10 + 20) * 0.05f * 1.3f;
                    o->Position[2] -= 100.f;
                }
                else if (o->SubType == 6)
                {
                    o->Gravity = (float)(Random::Rand() % 20 + 80) * 0.1f;
                    o->Scale = (float)(Random::Rand() % 5 + 20) * 0.1f;
                    o->Position[2] -= 200.f;
                }
                else if (o->SubType == 7)
                {
                    o->TexType = BITMAP_EXT_LOG_IN + 2;
                    o->Scale = (float)(Random::Rand() % 10 + 20) * 0.01f;
                    o->Gravity = (float)(Random::Rand() % 20 + 80) * 0.1f;

                    o->Position[2] -= 100.f;
                }
                break;

            case BITMAP_FLOWER01:
            case BITMAP_FLOWER01 + 1:
            case BITMAP_FLOWER01 + 2:
                o->LifeTime = 15 + Random::Rand() % 10;
                o->Scale = (float)(Random::Rand() % 8 + 4) * 0.03f;
                Vector(1.f, 1.f, 1.f, o->Light);
                o->Velocity[0] = (float)(Random::Rand() % 32 - 16) * 0.1f;
                o->Velocity[1] = (float)(Random::Rand() % 32 - 16) * 0.1f;
                o->Velocity[2] = (float)(Random::Rand() % 32 - 32) * 0.1f;
                break;
            case BITMAP_FLARE_BLUE:
                if (o->SubType == 0)
                {
                    o->LifeTime = 30 + Random::Rand() % 10;
                    Vector(1.f, 1.f, 1.f, o->Light);
                    Vector(0.f, 0.f, (Random::Rand() % 100) / 50.f, o->Velocity);
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 26 + (Random::Rand() % 2);
                    o->Gravity = 0;
                    o->Velocity[0] = 0;
                    o->Scale = Scale + (float)(Random::Rand() % 6) * 0.1f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }
                break;
            case BITMAP_FLARE + 1:
                if (o->SubType == 0)
                {
                    o->LifeTime = 110 + Random::Rand() % 10;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 2.f + 1.f;
                    o->Velocity[0] = (float)(Random::Rand() % 100 - 50);
                    o->Scale = Scale + (float)(Random::Rand() % 2) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    Vector(0.f, 0.f, 0.f, o->Angle);

                    VectorCopy(o->Position, o->StartPosition);
                }
                break;
            case BITMAP_BUBBLE:
                switch (o->SubType)
                {
                case 0:
                case 1:
                    o->LifeTime = 30 + Random::Rand() % 10;
                    o->Scale = (float)(Random::Rand() % 6 + 4) * 0.03f;
                    Vector(1.f, 1.f, 1.f, o->Light);
                    break;
                case 2:
                    o->LifeTime = 30 + Random::Rand() % 10;
                    o->Scale = (float)(Random::Rand() % 6 + 4) * 0.03f;
                    Vector(1.f, 1.f, 1.f, o->Light);
                    PlayBuffer(SOUND_DEATH_BUBBLE);
                    break;
                case 3:
                    o->LifeTime = 30 + Random::Rand() % 10;
                    o->Scale = (float)(Random::Rand() % 6 + 4) * 0.03f + Scale;
                    o->Gravity = (float)(Random::Rand() % 6 + 4) * 0.03f;
                    Vector(1.f, 1.f, 1.f, o->Light);
                    break;
                case 4:
                    o->LifeTime = 30 + Random::Rand() % 10;
                    o->Scale = (float)(Random::Rand() % 6 + 4) * 0.03f;
                    Vector(1.f, 1.f, 1.f, o->Light);
                    break;
                case 5:
                    o->LifeTime = 30 + Random::Rand() % 10;
                    o->Scale = (float)(Random::Rand() % 6 + 4) * 0.04f;
                    Vector(1.f, 1.f, 1.f, o->Light);
                    break;
                }
                break;
            case BITMAP_LIGHTNING + 1:
                switch (o->SubType)
                {
                case 0:
                    o->Scale = 0.15f;
                    break;
                case 4:
                    o->Scale = 0.25f;
                    break;
                case 1:
                    o->LifeTime = 10;
                    o->Scale = 0.f;
                    break;
                case 2:
                    o->LifeTime = 20;
                    o->Scale = 1.f;
                    break;
                case 3:
                    o->LifeTime = 1;
                    o->Scale = Scale;
                    break;
                case 5:
                    o->Scale = Scale;
                    break;
                }

                if (o->SubType == 4)
                {
                    VectorCopy(Light, o->Light);
                }
                else if (o->SubType == 5)
                {
                    VectorCopy(Light, o->Light);
                }
                else
                {
                    Vector(Light[0] + 0.5f, Light[1] + 0.5f, Light[2] + 0.5f, o->Light);
                }
                break;
            case BITMAP_LIGHTNING:
                o->LifeTime = 10;
                o->Scale = 1.8f;
                o->Angle[0] = 30.f;
                Vector((float)(Random::Rand() % 4 + 6) * 0.1f, (float)(Random::Rand() % 4 + 6) * 0.1f,
                       (float)(Random::Rand() % 4 + 6) * 0.1f, o->Light);
                o->Position[2] += 260.f;
                break;
            case BITMAP_CHROME_ENERGY2:
                o->LifeTime = 8;
                Vector(0.f, 0.f, 0.f, o->Velocity);
                o->Scale = Scale * (float)(Random::Rand() % 64 + 128) * 0.01f;
                o->Rotation = (float)(Random::Rand() % 360);
                break;
            case BITMAP_FIRE_CURSEDLICH:
            case BITMAP_FIRE_HIK2_MONO:
                if (o->SubType == 0)
                {
                    o->LifeTime = (Random::Rand() % 12 + 8);
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 30 + 20) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (Random::Rand() % 15 + 15) * 0.01f;
                }
                else if (o->SubType == 1)
                {
                    o->Position[0] += (Random::Rand() % 10 - 5) * 0.2f;
                    o->Position[1] += (Random::Rand() % 10 - 5) * 0.2f;
                    o->Position[2] += (Random::Rand() % 10 - 5) * 0.2f;
                    o->LifeTime = (Random::Rand() % 28 + 4);
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 5 + 50) * 0.016f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (Random::Rand() % 5 + 10) * 0.01f;
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = (Random::Rand() % 12 + 8);
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 30 + 20) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (Random::Rand() % 15 + 15) * 0.01f;
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = (Random::Rand() % 12 + 16);
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 30 + 20) * 0.02f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (Random::Rand() % 15 + 15) * 0.02f;
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                else if (o->SubType == 4 || o->SubType == 9)
                {
                    o->LifeTime = Random::Rand() % 5 + 12;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 64) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = Random::Rand() % 5 + 24;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 74) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 6)
                {
                    o->LifeTime = Random::Rand() % 5 + 24;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 100) * 0.1f;
                    VectorCopy(o->Angle, o->Velocity);
                    float fRand = (float)(Random::Rand() % 50) * 0.03f;
                    Vector(2.5f + fRand, -5.0f - fRand, 0.f, o->Velocity);
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 7)
                {
                    o->LifeTime = Random::Rand() % 5 + 12;
                    o->Scale = (float)(Random::Rand() % 72 + 52) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 14 + 44) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 8)
                {
                    o->LifeTime = 8;
                    o->Scale = (float)(Random::Rand() % 42 + 12) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 14 + 44) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                break;
            case BITMAP_LEAF_TOTEMGOLEM:
                o->LifeTime = Random::Rand() % 10 + 40;
                Vector(0.f, 0.f, 0.f, o->Velocity);
                o->Scale = (float)(Random::Rand() % 20 + 10) * 0.04f;
                o->Rotation = (float)(Random::Rand() % 360);
                o->Gravity = (Random::Rand() % 40 + 30) * -0.05f;
                o->Velocity[0] = Random::Rand() % 10 - 5;
                o->Velocity[1] = Random::Rand() % 10 - 5;
                o->Velocity[2] = Random::Rand() % 5 + 10;
                o->Alpha = 1.0f;
                break;
            case BITMAP_FIRE:
            case BITMAP_FIRE + 2:
            case BITMAP_FIRE + 3:
            {
                switch (o->SubType)
                {
                case 0:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 64 + 128) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 1:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 4 + 10) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 17:
                case 5:
                {
                    if (o->SubType == 17)
                        o->LifeTime = 10;
                    else
                        o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    o->Scale = Scale * (float)(Random::Rand() % 64 + 128) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 7:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    Vector(0.f, -(float)(Random::Rand() % 32 - 16) * 0.1f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 64 + 128) * 0.008f + Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 9:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    int range = Random::Rand() % 60 - 30;
                    o->StartPosition[0] = (float)range;
                    o->StartPosition[1] = (float)range;
                    o->StartPosition[2] = 190.f - abs(range) * 1.5f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 10:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 11:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 32 - 16) * 0.1f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 64 + 128) * 0.008f + Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 12:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = Scale * (float)(Random::Rand() % 16 + 150) * 0.012f;
                }break;
                case 13:
                {
                    o->LifeTime = 20;
                    Vector(0.f, 0.f, (float)(Random::Rand() % 128 + 128) * 0.15f, o->Velocity);
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = (float)(Random::Rand() % 16 + 150) * 0.012f;
                }break;
                case 14:
                {
                    o->LifeTime = 24;
                    o->Scale = 1.5f;
                    o->TexType = BITMAP_CLUD64;
                    Vector(0.f, 0.0f, 0.f, o->Velocity);
                    //	o->Gravity = (float)(Random::Rand()%60 - 30)/10.0f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 15:
                {
                    o->LifeTime = 10;
                    o->Scale = (float)(Random::Rand() % 64 + 128) * 0.01f;
                    o->TexType = BITMAP_CLUD64;
                    Vector(0.f, 0.0f, 0.f, o->Velocity);
                    o->Rotation = (float)(Random::Rand() % 360);
                }break;
                case 16:
                {
                    o->LifeTime = 4;
                }break;
                case 18:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 32 - 16) * 0.1f, 0.f, o->Velocity);
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->TexType = BITMAP_GROUND_SMOKE;
                    Vector(1.0f, 1.0f, 1.0f, o->Light);
                }
                break;
                default:
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 32 - 16) * 0.1f, 0.f, o->Velocity);
                    o->Rotation = (float)(Random::Rand() % 360);
                }
                }
            }
            break;
            case BITMAP_FIRE + 1:
                if (o->SubType == 1)
                {
                    o->LifeTime = 3;
                    Vector(0.f, -(float)(Random::Rand() % 8 + 32) * 0.3f, 0.f, o->Velocity);
                    //o->Scale = 0.8f;
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 5;
                    Vector(0.f, -(float)(Random::Rand() % 8 + 32) * 0.1f, 0.f, o->Velocity);
                    //o->Scale = 0.8f;
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = 7;
                    Vector(0.f, -(float)(Random::Rand() % 8 + 32) * 0.1f, 0.f, o->Velocity);
                    //o->Scale = 0.8f;
                }
                else if (o->SubType == 4)
                {
                    o->LifeTime = 100;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 4.f + 1.f;
                    o->Velocity[0] = (float)(Random::Rand() % 300 - 150);
                    o->Scale = Scale + (float)(Random::Rand() % 6) * 0.15f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    Vector(0.f, 0.f, 0.f, o->Angle);
                    VectorCopy(o->Position, o->StartPosition);
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = 6;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 4.f + o->Angle[0] * 1.2f; // 45.f;
                    o->Scale = Scale + (float)(Random::Rand() % 6) * 0.20f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    VectorCopy(o->Position, o->StartPosition);
                }
                else if (o->SubType == 6)
                {
                    o->LifeTime = 6;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 4.f + 5.f;
                    o->Scale = Scale + (float)(Random::Rand() % 6) * 0.10f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    VectorCopy(o->Position, o->StartPosition);
                }
                else if (o->SubType == 7)
                {
                    o->LifeTime = 10;
                }
                else if (o->SubType == 8)
                {
                    o->Position[0] += (float)(Random::Rand() % 20 - 10);
                    o->Position[1] += (float)(Random::Rand() % 20 - 10);
                    o->Position[2] += (float)(Random::Rand() % 20 - 10);
                    o->LifeTime = 32;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 5 + 5) / 5.0f;
                }
                else if (o->SubType == 9)
                {
                    o->TexType = BITMAP_LIGHT + 2;
                    o->LifeTime = 32;
                    // o->Scale    = Scale+(float)(Random::Rand()%6)*0.10f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 5 + 5) / 10.0f;
                }
                else if (o->SubType == 0)
                {
                    o->LifeTime = 12;
                    Vector(0.f, -(float)(Random::Rand() % 8 + 32) * 0.3f, 0.f, o->Velocity);
                    o->Scale = 0.8f;
                }
                o->Rotation = (float)(Random::Rand() % 360);
                break;
            case BITMAP_FLAME:
                switch (o->SubType)
                {
                case 0:
                    o->LifeTime = 20;
                    Vector(0.f, 0.f, (float)(Random::Rand() % 128 + 128) * 0.15f, o->Velocity);
                    o->Scale = Scale * (float)(Random::Rand() % 64 + 64) * 0.01f;
                    break;
                case 6:
                    o->LifeTime = 10;
                    Vector(0.f, 0.f, (float)(Random::Rand() % 128 + 256) * 0.12f, o->Velocity);
                    o->Scale = Scale * (float)(Random::Rand() % 64 + 64) * 0.01f;
                    break;
                case 8:
                case 7:
                {
                    o->LifeTime = 33;
                    o->Scale = -(float)(Random::Rand() % 20) / 100.0f + o->Scale;
                    o->Rotation = (float)(Random::Rand() % 360) - 180.0f;
                    o->StartPosition[0] = o->Position[0];
                    o->Position[0] += ((float)(Random::Rand() % 2) / 2.0f - 0.0f) * o->Scale;
                    o->Gravity = ((float)(Random::Rand() % 100) / 100.0f + 1.8f) * o->Scale;
                    float fTemp = 0.0f;
                    if (Random::Rand() % 10 >= 3)
                        fTemp = ((float)(Random::Rand() % 20) / 10.0f - 1.0f) * o->Scale;
                    Vector(0.0f, fTemp, 0.0f, o->Velocity);
                    o->Position[1] += o->Position[0] - o->StartPosition[0];
                }
                break;
                case 1:
                    o->LifeTime = 15;
                    o->Scale += (float)(Random::Rand() % 32 + 32) * 0.01f;
                    Vector(0.f, (float)(Random::Rand() % 4 + 4) * 0.15f, 0.f, o->Velocity);
                    break;
                case 5:
                    o->LifeTime = 4;
                    Vector(0.f, (float)(Random::Rand() % 4 + 4) * 0.15f, 0.f, o->Velocity);
                    break;
                case 2:
                {
                    float Luminosity;

                    o->LifeTime = 10;
                    o->Scale += (float)(Random::Rand() % 32 + 32) * 0.01f;

                    float inter = Light[0] * (Random::Rand() % 80) / 100.0f;
                    Vector(0.f, inter, 0.f, o->Velocity);
                    MovePosition(o->Position, o->Angle, o->Velocity);

                    inter = (Light[0] - inter) / 15.0f;
                    Vector(0.f, inter, 0.f, o->Velocity);

                    //  색.
                    Luminosity = (float)sinf(WorldTime * 0.002f) * 0.3f + 0.7f;
                    Vector(Luminosity, Luminosity * 0.5f, Luminosity * 0.5f, o->Light);
                }
                break;

                case 3:
                {
                    float Luminosity;

                    o->LifeTime = 10;
                    o->Scale += (float)(Random::Rand() % 32 + 32) * 0.01f;
                    Vector(0.f, 0.f, 0.f, o->Velocity);

                    Luminosity = (float)sinf(WorldTime * 0.002f) * 0.3f + 0.7f;
                    Vector(Luminosity, Luminosity * 0.5f, Luminosity * 0.5f, o->Light);
                }
                break;
                case 4:
                {
                    float Luminosity;

                    o->LifeTime = 5;
                    o->Scale += (float)(Random::Rand() % 32 + 32) * 0.01f;
                    o->Gravity = 10.f;
                    VectorCopy(o->Target->Position, o->StartPosition);

                    Luminosity = (float)sinf(WorldTime * 0.002f) * 0.3f + 0.7f;
                    Vector(Luminosity, Luminosity * 0.5f, Luminosity * 0.5f, o->Light);
                }
                break;
                case 9:
                {
                    o->LifeTime = 40;
                    o->Scale = -(float)(Random::Rand() % 20) / 100.0f + o->Scale;
                    o->Rotation = (float)(Random::Rand() % 360) - 180.0f;
                    o->StartPosition[0] = o->Position[0];
                    o->Position[0] += ((float)(Random::Rand() % 2) / 2.0f - 0.0f) * o->Scale;
                    o->Gravity = ((float)(Random::Rand() % 100) / 100.0f + 1.8f) * o->Scale + 2.0f;
                    float fTemp = 0.0f;
                    if (Random::Rand() % 10 >= 3)
                    {
                        fTemp = ((float)(Random::Rand() % 20) / 10.0f - 1.0f) * o->Scale;
                    }
                    Vector(0.0f, fTemp * 2.0f, 0.0f, o->Velocity);
                    o->Position[1] += o->Position[0] - o->StartPosition[0];
                }
                break;
                case 10:
                    o->LifeTime = 20 + Random::Rand() % 5;
                    o->Rotation = 0.f;
                    o->Scale = Scale * 0.5f + (float)(Random::Rand() % 10) * 0.02f;
                    o->Velocity[0] = (float)(Random::Rand() % 10 + 5) * 0.4f;
                    o->Velocity[1] = (float)(Random::Rand() % 10 - 5) * 0.4f;
                    o->Velocity[2] = (float)(Random::Rand() % 10 + 5) * 0.2f;
                    break;
                case 11:
                    o->LifeTime = 20;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->TexType = BITMAP_FIRE_HIK2_MONO;
                    Vector(0.f, 0.f, (float)(Random::Rand() % 128 + 128) * 0.15f, o->Velocity);
                    o->Scale = Scale * (float)(Random::Rand() % 64 + 64) * 0.01f;
                    break;
                case 12:
                    o->LifeTime = 10;
                    Vector(0.f, 0.f, (float)(Random::Rand() % 128 + 128) * 0.15f, o->Velocity);
                    o->Scale = Scale * (float)(Random::Rand() % 64 + 64) * 0.01f;
                    break;
                }
                break;
            case BITMAP_FIRE_RED:
                o->LifeTime = 20;
                Vector(0.f, 0.f, (float)(Random::Rand() % 100 + 100) * 0.15f, o->Velocity);
                o->Scale = Scale * (float)(Random::Rand() % 64 + 64) * 0.01f;
                break;
            case BITMAP_RAIN_CIRCLE:
            case BITMAP_RAIN_CIRCLE + 1:
                o->LifeTime = 20;
                o->Scale = (Random::Rand() % 6 + 8) * 0.1f;
                if (o->Type == BITMAP_RAIN_CIRCLE + 1 || o->SubType == 1)
                {
                    o->Position[0] += (Random::Rand() % 10 - 5) * 1.f;
                    o->Position[1] += (Random::Rand() % 10 - 5) * 1.f;
                    o->Position[2] += (Random::Rand() % 10 - 5) * 1.f;
                }
                if (o->SubType == 1)
                {
                    o->Scale = Scale;
                    o->Gravity = Random::Rand() % 100 / 1000.f;
                    o->Velocity[1] = 1.f;
                }
                break;
            case BITMAP_ENERGY://thunder energy
                o->Scale = Scale * (float)(Random::Rand() % 8 + 6) * 0.1f;
                o->Rotation = (float)(Random::Rand() % 360);
                o->Gravity = 20.f;

                if (o->SubType == 1)
                {
                    o->LifeTime = 10;
                    Vector(0.5f, 0.5f, 0.5f, o->Light);
                }
                else if (o->SubType == 2)
                {
                    o->TexType = BITMAP_MAGIC + 1;
                    o->LifeTime = 10;
                    o->Scale = 0.3f + Scale * (float)(Random::Rand() % 8 + 6) * 0.1f;
                    VectorCopy(o->Light, Light);
                    o->Rotation = 0;
                    o->Gravity = 0;
                }
                // ChainLighting
                else if (o->SubType == 3 || o->SubType == 4 || o->SubType == 5)
                {
                    o->LifeTime = 25;
                }
                else if (o->SubType == 6)
                {
                    o->LifeTime = 20;
                }
                else if (o->SubType == 7)
                {
                    o->LifeTime = 5;
                }
                break;
            case BITMAP_MAGIC:
            {
                if (o->SubType == 0)
                {
                    o->LifeTime = 10;
                    o->Scale = Scale;
                }
            }
            break;
            case BITMAP_FLARE:  //
                o->LifeTime = 60;
                if (o->SubType == 0 || o->SubType == 3 || o->SubType == 6
                    || o->SubType == 10
                    )
                {
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 4.f + 1.f;
                }
                else if (o->SubType == 2)
                {
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 5.f + 5.f;
                }
                else if (o->SubType == 4)
                {
                    o->LifeTime = 40;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 5.f + 1.f;
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = 40;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 5.f + 1.f;
                }
                o->Velocity[0] = (float)(Random::Rand() % 300 - 150);
                o->Scale = Scale + (float)(Random::Rand() % 6) * 0.01f;
                o->Rotation = (float)(Random::Rand() % 360);

                Vector(0.f, 0.f, 0.f, o->Angle);

                VectorCopy(o->Position, o->StartPosition);
                if (o->SubType == 10)
                {
                    float count = (o->Velocity[0] + o->LifeTime) * 0.1f;
                    o->StartPosition[0] = o->StartPosition[0] + sinf(count) * 40.f;
                    o->StartPosition[1] = o->StartPosition[1] - cosf(count) * 40.f;
                }
                else if (o->SubType == 11)
                {
                    o->LifeTime = 26 + (Random::Rand() % 2);
                    o->Gravity = 0;
                    o->Velocity[0] = 0;
                    o->Scale = Scale + (float)(Random::Rand() % 6) * 0.1f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }
                else
                    if (o->SubType == 12)
                    {
                        o->LifeTime = 80;
                        o->Gravity = ((Random::Rand() % 100) / 100.f) * 4.f + 1.f;
                        Vector(0.2f, 0.6f, 1.f, o->Light);
                    }
                break;
            case BITMAP_LIGHT + 2:
                if (o->SubType == 0)
                {
                    o->LifeTime = 16;
                    o->Scale += (float)(Random::Rand() % 32 + 48) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                }
                else if (o->SubType == 1)
                {
                    o->TexType = BITMAP_SMOKE;
                    o->LifeTime = 20;
                    o->Scale += (float)(Random::Rand() % 10 + 10) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    o->Gravity = (float)(Random::Rand() % 10 + 40) * 0.04f;
                    o->Position[1] += 10.f;
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 10;
                    o->Scale -= (float)(Random::Rand() % 40 + 48) * 0.008f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    o->Gravity = 0.0f;
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = 20;
                    o->Scale += (float)(Random::Rand() % 32 + 48) * 0.008f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                else if (o->SubType == 4)
                {
                    o->LifeTime = 16;
                    o->Scale += (float)(Random::Rand() % 32 + 48) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                }
                else if (o->SubType == 5)
                {
                    o->TexType = BITMAP_ADV_SMOKE;

                    BMD* pModel = &Models[o->Target->Type];
                    int iNumBones = pModel->NumBones;

                    vec3_t vRelative, p1;
                    Vector(0.0f, 0.0f, 0.0f, vRelative);
                    pModel->TransformPosition(o->Target->BoneTransform[Random::Rand() % iNumBones], vRelative,
                                              o->Position, false);
                    VectorScale(o->Position, pModel->BodyScale, o->Position);
                    VectorAdd(o->Position, o->Target->Position, o->Position);

                    o->Velocity[0] = 0;
                    o->Velocity[1] = 0;
                    o->Velocity[2] = 0;

                    o->LifeTime = 21;
                    o->Scale = (float)(Random::Rand() % 4 + 8) * 0.01f;
                    o->Gravity = (float)(Random::Rand() % 1 + 4) * 0.1f;

                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(0.f, (float)(Random::Rand() % 2 + 60) * 0.1f, 0.f, p1);
                    VectorRotate(p1, Matrix, o->TurningForce);

                    o->TurningForce[2] += 4.0f;
                    o->Rotation = (float)((int)WorldTime % 360);
                    o->Alpha = 1.0f;
                }
                else if (o->SubType == 6)
                {
                    o->LifeTime = 21;
                    o->Scale = Scale + (float)(Random::Rand() % 4 + 8) * 0.01f;
                    o->Gravity = (float)(Random::Rand() % 1 + 1) * 0.1f;

                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    vec3_t p1;
                    Vector(0.f, (float)(Random::Rand() % 2 + 60) * 0.1f, 0.f, p1);
                    VectorRotate(p1, Matrix, o->TurningForce);

                    o->TurningForce[2] += 2.0f;
                    o->Rotation = (float)((int)WorldTime % 360);
                    o->Alpha = 1.0f;

                    o->Velocity[0] = 0;
                    o->Velocity[1] = 0;
                    o->Velocity[2] = 0;
                }
                else if (o->SubType == 7)
                {
                    o->LifeTime = 18;
                    o->Scale = Scale + (float)(Random::Rand() % 4 + 8) * 0.01f;
                    o->Gravity = (float)(Random::Rand() % 1 + 1) * 0.1f;

                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    vec3_t p1;
                    Vector(0.f, (float)(Random::Rand() % 2 + 60) * 0.1f, 0.f, p1);
                    VectorRotate(p1, Matrix, o->TurningForce);

                    o->TurningForce[2] += 2.0f;
                    o->Rotation = (float)((int)WorldTime % 360);
                    o->Alpha = 1.0f;

                    o->Velocity[0] = 0;
                    o->Velocity[1] = 0;
                    o->Velocity[2] = 0;
                }
                break;
            case BITMAP_MAGIC + 1:
                o->LifeTime = 10;
                o->Scale += (float)(Random::Rand() % 32 + 48) * 0.001f;
                o->Angle[0] = (float)(Random::Rand() % 360);
                o->Rotation = (float)((int)WorldTime % 360);
                break;
            case BITMAP_BLUE_BLUR:
                switch (SubType)
                {
                case 0:
                    o->LifeTime = 30;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 1:
                    o->LifeTime = 30;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    o->Position[2] -= 45.00f;
                    o->TexType = BITMAP_POUNDING_BALL;
                    break;
                }
                break;
            case BITMAP_CLUD64:
            {
                if (o->SubType == 0 || o->SubType == 2)
                {
                    if (Random::Rand() % 4 != 0)
                        o->TexType = BITMAP_SMOKE;

                    o->LifeTime = 40;
                    o->Scale = (float)(Random::Rand() % 20 + 250) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += (float)(Random::Rand() % 20 - 10);
                    o->Position[1] += (float)(Random::Rand() % 20 - 10);
                    o->Position[2] -= 20.f;
                    o->Gravity = (float)(Random::Rand() % 10 + 5) * 0.1f;
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 12;
                    o->Scale += (float)(Random::Rand() % 30) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[2] += 30.0f;
                }
                else if (o->SubType == 3)
                {
                    if (Random::Rand() % 2 != 0)
                        o->TexType = BITMAP_SMOKE;
                    o->LifeTime = 50;
                    o->Scale = Scale + (float)(Random::Rand() % 10 + 10) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += (float)(Random::Rand() % 20 - 10);
                    o->Position[1] += (float)(Random::Rand() % 20 - 10);
                    o->Position[2] -= 20.f;
                    o->Gravity = (float)(Random::Rand() % 10 + 5) * 0.1f;
                }
                else if (o->SubType == 4)
                {
                    if (Random::Rand() % 2 != 0)
                        o->TexType = BITMAP_SMOKE;
                    o->LifeTime = 4;
                    o->Scale = Scale + (float)(Random::Rand() % 10 + 10) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += (float)(Random::Rand() % 20 - 10);
                    o->Position[1] += (float)(Random::Rand() % 20 - 10);
                    o->Position[2] -= 20.f;
                    o->Gravity = (float)(Random::Rand() % 10 + 5) * 0.1f;
                }
                else if (o->SubType == 5)
                {
                    if (Random::Rand() % 2 != 0)
                        o->TexType = BITMAP_SMOKE;
                    o->LifeTime = 50;
                    o->Scale = Scale + (float)(Random::Rand() % 10 + 10) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += (float)(Random::Rand() % 20 - 10);
                    o->Position[1] += (float)(Random::Rand() % 20 - 10);
                    o->Position[2] -= 20.f;
                    o->Gravity = (float)(Random::Rand() % 10 + 5) * 0.1f;
                }
                else if (o->SubType == 6)	// ◎
                {
                    o->LifeTime = 25;
                    o->Scale = (float)(Random::Rand() % 8 + 50) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 10 + 35) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                else if (o->SubType == 7)
                {
                    o->LifeTime = 40;
                    o->Velocity[0] = (float)(Random::Rand() % 20 - 10) * 0.1f;
                    o->Velocity[1] = (float)(Random::Rand() % 20 - 10) * 0.1f;
                    // o->Velocity[2] = (float)(Random::Rand()%20-10)*0.2f;
                    o->Position[2] += 80.0f;
                    o->Gravity = 0;
                    o->Alpha = 0.5f;
                }
                else if (o->SubType == 8)
                {
                    o->LifeTime = 20;
                    o->Velocity[0] = (float)(Random::Rand() % 20 - 10) * 0.1f;
                    o->Velocity[1] = (float)(Random::Rand() % 20 - 10) * 0.1f;
                    // o->Velocity[2] = (float)(Random::Rand()%20-10)*0.2f;
                    o->Position[2] += 80.0f;
                    o->Gravity = 0;
                    o->Alpha = 0.5f;
                }
                else if (o->SubType == 9)
                {
                    if (Random::Rand() % 2 != 0)
                        o->TexType = BITMAP_SMOKE;
                    o->LifeTime = 40;
                    o->Alpha = 0.5f;
                    float fIntervalScale = Scale * 0.1f;
                    o->Scale += ((float((Random::Rand() % 20) - 10) / 2.0f) * ((fIntervalScale / 2.f)));
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Velocity[0] = (float)(Random::Rand() % 20 - 10) * 0.03f;
                    o->Velocity[1] = (float)(Random::Rand() % 20 - 10) * 0.03f;
                    o->Velocity[2] = -((1.2f) + ((float)(Random::Rand() % 20 - 10) * 0.025f));
                    o->Gravity = 2.f + ((float)(Random::Rand() % 20 - 10) * 0.05f);
                }
                else if (o->SubType == 10)	// BITMAP_FIRE_CURSEDLICH o->SubType == 1과 비슷.
                {
                    o->Position[0] += (Random::Rand() % 10 - 5) * 0.2f;
                    o->Position[1] += (Random::Rand() % 10 - 5) * 0.2f;
                    o->Position[2] += (Random::Rand() % 10 - 5) * 0.2f;
                    o->LifeTime = (Random::Rand() % 28 + 4);
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 5 + 70) * 0.016f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (Random::Rand() % 5 + 10) * 0.01f;
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                else if (o->SubType == 11)
                {
                    if (Random::Rand() % 4 != 0)
                        o->TexType = BITMAP_SMOKE;

                    o->LifeTime = 30;
                    o->Scale = Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += (float)(Random::Rand() % 20 - 10);
                    o->Position[1] += (float)(Random::Rand() % 20 - 10);
                    o->Position[2] += (float)(Random::Rand() % 20 - 10);
                    o->Gravity = -1.5f;
                }
            }
            break;
            case BITMAP_LIGHT + 3:
            {
                if (o->SubType == 0)
                {
                    o->LifeTime = Random::Rand() % 10 + 140;
                    o->Gravity = Random::Rand() % 10 + 5.0f;
                    o->Scale = (Random::Rand() % 20 + 20.f) / 100.f * Scale;
                    o->Position[0] += (float)(Random::Rand() % 100 - 50);
                    o->Position[1] += (float)(Random::Rand() % 100 - 50);
                }
                else if (o->SubType == 1)
                {
                    o->Scale = 0.1f;
                    o->StartPosition[0] = o->Scale;
                    o->LifeTime = Random::Rand() % 10 + 20;
                    o->Position[0] += (float)(Random::Rand() % 50 - 25);
                    o->Position[1] += (float)(Random::Rand() % 50 - 25);
                    o->Position[2] += (float)(Random::Rand() % 50 - 25);

                    o->Gravity = 1.0f;

                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Angle[1] = (float)(Random::Rand() % 360);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(0.5f, 0.5f, 0.5f, p);
                    VectorScale(p, 0.8f, p);
                    VectorRotate(p, Matrix, o->Velocity);

                    o->Rotation = Random::Rand() % 20 - 10;
                }
            }
            break;
            case BITMAP_TWINTAIL_WATER:
            {
                if (o->SubType == 0)
                {
                    o->LifeTime = 50 + Random::Rand() % 10;
                    o->Scale = (float)(Random::Rand() % 32 + 140) * 0.01f;
                    o->Position[0] += (float)(Random::Rand() % 120 - 60);
                    o->Position[1] += (float)(Random::Rand() % 100 - 50);
                    o->Position[2] += (float)(Random::Rand() % 100);
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 20 + Random::Rand() % 10;
                    o->Scale = (float)(Random::Rand() % 32 + 50) * 0.01f;
                    o->Position[0] += (float)(Random::Rand() % 80 - 40);
                    o->Position[1] += (float)(Random::Rand() % 80 - 40);
                    o->Position[2] += (float)(Random::Rand() % 80);
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 60 + Random::Rand() % 10;
                    o->Scale = (float)(Random::Rand() % 32 + 50) * 0.02f;
                    o->Position[0] += (float)(Random::Rand() % 40 - 20);
                    o->Position[1] += (float)(Random::Rand() % 40 - 20);
                    o->Position[2] += (float)(Random::Rand() % 40);
                }
                o->Angle[0] = (float)(Random::Rand() % 360);
                o->Angle[2] = (float)(Random::Rand() % 360);
                o->Gravity = (float)(Random::Rand() % 10 + 20) * 0.1f;
            }
            break;
            case BITMAP_SMOKE:
                switch (SubType)
                {
                case 0:
                case 61:
                case 4:
                case 9://
                case 23:
                    o->LifeTime = 16;
                    if (o->Type == MODEL_SLAUGHTERER)
                        o->Scale = (float)(Random::Rand() % 3 + 28) * 0.01f;
                    else
                        o->Scale = (float)(Random::Rand() % 32 + 48) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 42:
                    o->LifeTime = 16;
                    o->Scale = (float)(Random::Rand() % 32 + 48) * 0.006f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 17:
                    VectorCopy(o->Light, o->TurningForce);
                    o->LifeTime = 12;
                    o->Scale = Scale * (float)(Random::Rand() % 32 + 8) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 36:
                case 37:
                    if (o->SubType == 37)
                    {
                        VectorCopy(o->Light, o->TurningForce);
                        o->Position[2] -= 15.0f * o->TurningForce[2];
                        o->Position[1] -= 15.0f * o->TurningForce[1];
                        Vector(1.0f, 1.0f, 1.0f, o->Light);
                    }
                    else
                        Vector(1.0f, 0.3f, 0.0f, o->Light);
                    o->LifeTime = 25;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    Vector((float)(Random::Rand() % 50 - 25), (float)(Random::Rand() % 50 - 25),
                           -(float)(Random::Rand() % 50), o->StartPosition);
                    break;
                case 38:
                    o->TexType = BITMAP_WATERFALL_2;
                    o->LifeTime = 35;
                    o->Rotation = (float)(Random::Rand() % 360);
                    break;
                case 34:
                case 35:
                    Vector(1.0f, 0.2f, 0.2f, o->Light);
                    o->LifeTime = 30;
                    o->Rotation = (float)(Random::Rand() % 360);
                    if (SubType == 35)
                    {
                        Vector(0.0f, -5.0f, 0.0f, o->Velocity);
                    }
                    else
                    {
                        Vector(0.0f, 0.0f, 0.0f, o->Velocity);
                    }
                    break;
                case 33:
                {
                    o->LifeTime = Random::Rand() % 150;
                    o->Scale = Scale + 0.1f;
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    Vector(0.f, -(float)(Random::Rand() % 8), 0.f, o->Velocity);
                }
                break;
                case 32:
                {
                    o->LifeTime = 10;
                    o->Scale = (float)(Random::Rand() % 32 + 80) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    Vector(0.f, -(float)(Random::Rand() % 8 + 40), 0.f, o->Velocity);
                }
                break;
                case 10:
                    o->LifeTime = 16;
                    break;
                case 12:
                    o->LifeTime = 20;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 13:
                    o->LifeTime = 20;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 18:
                    o->LifeTime = 20;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 3:
                    o->LifeTime = 10;
                    o->Scale = (float)(Random::Rand() % 32 + 80) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    Vector(0.f, -(float)(Random::Rand() % 8 + 40), 0.f, o->Velocity);
                    break;
                case 11:
                case 14:
                    o->LifeTime = 50;
                    o->Position[0] += (float)(Random::Rand() % 64 - 32);
                    o->Position[1] += (float)(Random::Rand() % 64 - 32);
                    o->Position[2] += (float)(Random::Rand() % 64 + 32);
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)(Random::Rand() % 360);
                    VectorCopy(o->Light, o->TurningForce);
                    Vector(0.f, -(float)(Random::Rand() % 8 + 40), 0.f, o->Velocity);
                    break;
                case 15:
                    o->LifeTime = 80;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 53:
                case 56:
                case 1:
                    o->LifeTime = 50;
                    o->Scale = (float)(Random::Rand() % 32 + 80) * 0.01f;
                    o->Position[0] += (float)(Random::Rand() % 64 - 32);
                    o->Position[1] += (float)(Random::Rand() % 64 - 32);
                    o->Position[2] += (float)(Random::Rand() % 64 + 32);
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    Vector(0.f, -(float)(Random::Rand() % 8 + 40), 0.f, o->Velocity);
                    break;
                case 2:
                    o->LifeTime = 50;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 16:
                    o->LifeTime = 50;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 5:
                    o->LifeTime = 20;
                    o->Scale = (float)(Random::Rand() % 64 + 98) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 6:
                    o->LifeTime = 30;
                    o->Gravity = (float)(Random::Rand() % 1000);
                    o->Scale = (float)(Random::Rand() % 20 + 180) * 0.01f;
                    o->Position[0] += (float)(Random::Rand() % 200 - 100) * Scale;
                    o->Position[1] += (float)(Random::Rand() % 200 - 100) * Scale;
                    o->Position[2] += (float)(Random::Rand() % 20 + 20);
                    o->Rotation = o->Position[2];
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    break;

                case 7:
                    o->LifeTime = 30;
                    Vector(0.f, (float)(Random::Rand() % 4 + 6) * o->Scale, 0.f, o->Velocity);

                    o->Gravity = (float)(Random::Rand() % 200 / 200.0f);
                    o->Scale *= (float)(Random::Rand() % 20 + 120) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    break;
                case 8:
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 8 + 32) * 0.3f, 0.f, o->Velocity);
                    o->Scale *= 0.8f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    break;
                case 19:
                    VectorCopy(o->Light, o->TurningForce);
                    o->LifeTime = 40;
                    o->Scale = Scale * (float)(Random::Rand() % 32 + 8) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 20:
                    o->LifeTime = 40;
                    o->Scale = Scale * (float)(Random::Rand() % 32 + 8) * 0.01f;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 21:
                    o->LifeTime = 80;
                    o->Scale *= (float)(Random::Rand() % 64 + 64) * 0.005f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 22:
                    o->LifeTime = 60;
                    o->Scale *= (float)(Random::Rand() % 64 + 64) * 0.005f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 24:
                case 57:
                    o->LifeTime = 32;
                    o->Scale = Scale + (float)(Random::Rand() % 32 + 48) * 0.01f * Scale;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 25:
                    o->LifeTime = 25;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 26:
                    o->LifeTime = 25;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 27:
                    o->LifeTime = 30;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->TexType = BITMAP_CHROME3;
                    break;
                case 28:
                    o->LifeTime = 12;
                    o->Scale = 2.3f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = 33.0f;
                    o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 15;
                    o->TexType = BITMAP_POUNDING_BALL;
                    break;
                case 29:
                    o->LifeTime = 12;
                    o->Scale = 2.3f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = 33.0f;
                    o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 15;
                    break;
                case 30:
                    o->LifeTime = 4;
                    o->Scale = 1.8f;
                    o->Gravity = 15.0f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + 15;
                    o->Position[0] += (float)sinf(WorldTime) * 5.0f;
                    o->Position[1] += (float)sinf(WorldTime) * 5.0f;
                    break;
                case 31:
                    o->LifeTime = 15;
                    o->Scale = Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 40:
                {
                    o->LifeTime = 50;
                    o->Scale = (float)(Random::Rand() % 32 + 80) * 0.01f;
                    o->Position[0] += (float)(Random::Rand() % 64 - 32);
                    o->Position[1] += (float)(Random::Rand() % 64 - 32);
                    o->Position[2] += (float)(Random::Rand() % 64 + 32);
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    Vector(0.f, -(float)(Random::Rand() % 8 + 40), 0.f, o->Velocity);
                }
                break;
                case 41:
                {
                    o->LifeTime = 50;
                    o->Scale = (float)(Random::Rand() % 32 + 80) * 0.01f;
                    o->Position[0] += (float)(Random::Rand() % 64 - 32);
                    o->Position[1] += (float)(Random::Rand() % 64 - 32);
                    o->Position[2] += (float)(Random::Rand() % 64 + 32);
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    Vector(0.f, -(float)(Random::Rand() % 8 + 40), 0.f, o->Velocity);
                    o->Gravity = (float)(Random::Rand() % 100 - 50) * 0.1f;
                }
                break;
                case 43:
                {
                    o->TexType = BITMAP_CLUD64;
                    o->LifeTime = 40;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Angle[0] = 90.0f;
                    Vector(Random::Rand() % 20 / 10.0f - 1.0f, 2.0f, 15.0f, o->Velocity);
                }
                break;
                case 44:
                {
                    o->LifeTime = 60;
                    o->Scale += (float)(Random::Rand() % 10) / 2.0f;
                    o->Position[0] += (float)(Random::Rand() % 500) - 250.0f;
                    o->Position[1] += (float)(Random::Rand() % 700) - 350.0f;
                    o->Position[2] += (float)(Random::Rand() % 100) + 150.0f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 50) - 25.0f;
                    Vector(0.1f, 0.2f, 0.3f, o->Light);
                }
                break;
                case 45:
                {
                    o->TexType = BITMAP_LIGHT + 2;
                    o->LifeTime = 15;
                    o->Scale += (float)(Random::Rand() % 10) / 20.0f;
                    o->Position[0] += (float)(Random::Rand() % 40) - 20.0f;
                    o->Position[1] += (float)(Random::Rand() % 40) - 20.0f;
                    o->Position[2] += (float)(Random::Rand() % 40) - 20.0f;
                }
                break;
                case 46:
                {
                    //o->TexType = BITMAP_CLOUD;
                    o->LifeTime = 60 + (int)(o->Scale * 10.0f);
                    o->Scale += (float)(Random::Rand() % 50) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 30 + 50) * 0.05f;
                }
                break;
                case 47:
                {
                    o->TexType = BITMAP_MAGIC + 1;
                    o->LifeTime = 5;
                    o->Scale += (float)(Random::Rand() % 50) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }
                break;
                case 59:
                case 48:
                    o->LifeTime = 40;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    break;
                case 49:
                {
                    o->TexType = BITMAP_CLOUD;
                    o->LifeTime = Random::Rand() % 50 + 100;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = Scale * 0.4f;
                    if (Random::Rand() % 2 == 0)
                        o->Angle[0] = 1.0f;
                    else
                        o->Angle[0] = -1.0f;
                }
                break;
                case 50:
                    o->LifeTime = 20;
                    o->Scale = (float)(Random::Rand() % 32 + 32) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 16 + 16) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                    break;
                case 51:
                    o->LifeTime = 25;
                    o->Scale = (float)(Random::Rand() % 64 + 64) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                    VectorCopy(Light, o->TurningForce);
                    break;
                case 52:
                {
                    o->LifeTime = 40;
                    o->Scale = Scale + (float)(Random::Rand() % 10 + 10) * 0.05f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    vec3_t vAngle, vPos, vPos2;
                    Vector(0.f, 10.f, 0.f, vPos);
                    float fAngle = o->Angle[2] + (float)(Random::Rand() % 100 - 50) + 150;
                    Vector(0.f, 0.f, fAngle, vAngle);
                    AngleMatrix(vAngle, Matrix);
                    VectorRotate(vPos, Matrix, vPos2);
                    VectorCopy(vPos2, o->Velocity);
                }
                break;
                case 54:
                {
                    //o->TexType = BITMAP_CLOUD;
                    o->LifeTime = (int)(o->Scale * 8.0f);
                    o->Scale += (float)(Random::Rand() % 50) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 30 + 50) * 0.05f;
                }
                break;
                case 55:
                {
                    o->LifeTime = 30;
                    o->Scale = Scale + (float)(Random::Rand() % 32 + 48) * 0.01f * Scale;
                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)((int)WorldTime % 360);
                }
                break;
                case 58:
                    o->LifeTime = 50;
                    o->Scale = (float)(Random::Rand() % 32 + 80) * 0.01f;
                    o->Position[0] += (float)(Random::Rand() % 64 - 32);
                    o->Position[1] += (float)(Random::Rand() % 64 - 32);
                    o->Position[2] += (float)(Random::Rand() % 64 + 32);
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    Vector(0.f, -(float)(Random::Rand() % 8 + 40), 0.f, o->Velocity);
                    VectorCopy(o->Light, o->StartPosition);
                    break;
                case 60:
                {
                    Vector(0.4f, 0.4f, 0.4f, o->Light);
                    o->LifeTime = 60;
                    o->Scale *= (float)(Random::Rand() % 64 + 64) * 0.005f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                }
                break;
                case 62:
                {
                    o->LifeTime = 50;
                    //	Vector(0.9f,0.4f,0.1f,o->Light);
                    //	o->Scale = (float)(Random::Rand()%32+80)*0.01f;
                    o->Scale = o->Scale;
                    o->Position[0] += (float)(Random::Rand() % 64 - 32);
                    o->Position[1] += (float)(Random::Rand() % 64 - 32);
                    o->Angle[0] = (float)(Random::Rand() % 90 - 45);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    Vector(0.f, -(float)(Random::Rand() % 8), 0.f, o->Velocity);
                }
                break;
                case 63:
                {
                    o->TexType = BITMAP_CLUD64;
                    o->LifeTime = 10;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Angle[0] = 90.0f;
                    Vector(0.0f, 30.0f, 15.0f, o->Velocity);
                }
                break;
                case 64:
                {
                    o->LifeTime = 30;
                    o->Scale *= 0.3f;

                    o->Velocity[0] = 0.0f;
                    o->Velocity[1] = 10.0f;
                    o->Velocity[2] = 0.0f;

                    const float ANG_REVISION = 20.0f;
                    float fAng;
                    fAng = (float)((Random::Rand() % (int)ANG_REVISION) + 10);

                    o->Angle[0] = o->Angle[0] + fAng;
                }
                break;
                case 65:
                {
                    o->LifeTime = 45;
                    o->Scale *= (float)(Random::Rand() % 64 + 64) * 0.005f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 10 + 18) * 0.1f;
                }
                break;
                case 66:
                {
                    //o->TexType = BITMAP_CLOUD;
                    o->LifeTime = (int)(o->Scale * 30.0f);
                    o->Scale += (float)(Random::Rand() % 50) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 30 + 50) * 0.01f;
                    int iAngle = Random::Rand() % 360;
                    o->TurningForce[0] = sinf(iAngle / Q_PI * 180);
                    o->TurningForce[1] = cosf(iAngle / Q_PI * 180);
                }
                break;
                case 67:
                {
                    o->LifeTime = 45;
                    o->Alpha = 1.0f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 32 + 60) * 0.1f;
                }
                break;
                case 68:
                {
                    o->LifeTime = 45;
                    o->Scale *= (float)(Random::Rand() % 64 + 64) * 0.005f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 10 + 18) * 0.1f;
                    o->Alpha = 1.0f;

                    vec3_t	v3BasisDir, v3Dir;
                    float matAngle[3][4];
                    memset(matAngle, 0, sizeof(float) * 3 * 4);
                    Vector(0.0f, 0.0f, 1.0f, v3BasisDir);
                    AngleMatrix(o->Angle, matAngle);
                    VectorRotate(v3BasisDir, matAngle, v3Dir);

                    o->Velocity[0] = v3Dir[0] * 0.6f;
                    o->Velocity[1] = v3Dir[1] * 0.6f;
                    o->Velocity[2] = v3Dir[2] * 0.6f;
                }
                break;
#ifdef ASG_ADD_MAP_KARUTAN
                case 69:
                    o->LifeTime = 60;
                    o->Scale *= (float)(Random::Rand() % 64 + 64) * 0.005f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 16 + 30) * 0.1f;
                    VectorCopy(Light, o->Angle);
                    break;
#endif	// ASG_ADD_MAP_KARUTAN
                }
                break;
            case BITMAP_SMOKE + 1:
            case BITMAP_SMOKE + 4:
                o->LifeTime = 32;
                o->Position[0] += (float)(Random::Rand() % 16 - 8);
                o->Position[1] += (float)(Random::Rand() % 16 - 8);

                if (o->Type == BITMAP_SMOKE + 4)
                {
                    o->Scale = (float)(Random::Rand() % 32 + 32) * 0.01f;
                    o->Scale *= Scale;
                }
                else
                {
                    o->Scale = (float)(Random::Rand() % 32 + 32) * 0.01f * Scale;
                }

                if (SubType == 0)
                {
                    AngleMatrix(Angle, Matrix);
                    Vector(0.f, 3.f, 0.f, p);
                }
                else
                {
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(0.f, 15.f, 0.f, p);
                }
                VectorRotate(p, Matrix, o->Velocity);
                o->Angle[0] = (float)(Random::Rand() % 360);

                if (SubType == 1)
                {
                    o->LifeTime = 40;
                    Vector(0.f, 0.0f, 0.0f, o->Velocity);
                    o->Position[2] += (float)(Random::Rand() % 16 - 8);
                }
                else if (SubType == 6)
                {
                    o->LifeTime = 40;
                    Vector(0.f, 0.0f, 0.0f, o->Velocity);
                    o->Position[2] += (float)(Random::Rand() % 16 - 8);
                }
                break;
            case BITMAP_SMOKE + 2:
                o->LifeTime = 50;
                o->Scale = (float)(Random::Rand() % 32 + 64) * 0.01f;
                Vector(0.f, 0.f, (float)(Random::Rand() % 360), o->Angle);
                AngleMatrix(o->Angle, Matrix);
                Vector(0.f, (float)(Random::Rand() % 64), (float)(Random::Rand() % 16 + 16), p);
                VectorRotate(p, Matrix, o->StartPosition);
                Vector(0.f, 0.f, 0.f, o->Angle);
                // o->Rotation = (float)(Random::Rand()%360);
                // Vector(0.f,-(float)(Random::Rand()%8+40),0.f,o->Velocity);
                break;
            case BITMAP_SMOKE + 3:
                switch (SubType)
                {
                case 0:
                    VectorCopy(o->Light, o->TurningForce);
                    o->LifeTime = 55;
                    // o->Scale = (float)(Random::Rand()%32+48)*0.01f;
                    o->Angle[0] = -2 + (float)(Random::Rand() % 4);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 1:
                    VectorCopy(o->Light, o->TurningForce);
                    o->LifeTime = 30;
                    // o->Scale = (float)(Random::Rand()%32+48)*0.01f;
                    o->Angle[0] = -2 + (float)(Random::Rand() % 4);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 2:
                    VectorCopy(o->Light, o->TurningForce);
                    o->LifeTime = 55;
                    // o->Scale = (float)(Random::Rand()%32+48)*0.01f;
                    o->Angle[0] = -2 + (float)(Random::Rand() % 4);
                    o->Rotation = (float)((int)WorldTime % 360);
                    break;
                case 3:
                    o->TexType = BITMAP_CLUD64;
                    o->LifeTime = 60;
                    o->Scale *= (float)(Random::Rand() % 64 + 64) * 0.02f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += (float)(Random::Rand() % 250 - 125);
                    o->Position[1] += (float)(Random::Rand() % 250 - 125);
                    o->Position[2] -= (float)(Random::Rand() % 45);
                    o->Gravity = (float)(Random::Rand() % 100 - 50) * 0.1f;
                    Vector(1.0f, 1.0f, 1.0f, o->Light);
                    break;
                case 4:
                    o->TexType = BITMAP_WATERFALL_3;
                    o->LifeTime = 30;
                    o->Scale *= (float)(Random::Rand() % 64 + 64) * 0.02f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += (float)(Random::Rand() % 250 - 125);
                    o->Position[1] += (float)(Random::Rand() % 250 - 125);
                    o->Position[2] -= (float)(Random::Rand() % 45);
                    o->Gravity = (float)(Random::Rand() % 100 - 50) * 0.1f;
                    Vector(1.0f, 1.0f, 1.0f, o->Light);
                    break;
                }
                break;
            case BITMAP_SMOKELINE1:
            case BITMAP_SMOKELINE2:
            case BITMAP_SMOKELINE3:
                if (o->SubType == 0 || o->SubType == 5)
                {
                    if (gMapManager.WorldActive == WD_63PK_FIELD)
                    {
                        o->LifeTime = 25;
                    }
                    else
                    {
                        o->LifeTime = 35;
                    }
                    o->Scale = (float)(Random::Rand() % 96 + 96) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 16 + 12) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                    if (o->SubType == 5)
                    {
                        VectorCopy(o->Target->Position, o->StartPosition);
                    }
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 25;
                    o->Scale = (float)(Random::Rand() % 50 + 55) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 4 + 35) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                else if ((o->SubType == 2) || (o->SubType == 3))
                {
                    o->LifeTime = 45;
                    o->Scale = (float)(Random::Rand() % 96 + 96) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 16 + 12) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 4)
                {
                    o->Position[0] += (float)(Random::Rand() % 20 - 10) * 2.f;
                    o->Position[1] += (float)(Random::Rand() % 20 - 10) * 2.f;
                    o->Position[2] += (float)(Random::Rand() % 20 - 10) * 2.f;

                    o->Scale = o->Scale + ((float)(Random::Rand() % 20 - 10) * (o->Scale * 0.03f));
                    o->LifeTime = 45;
                    o->Alpha = 1.0f;

                    o->Gravity = 0.2f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }
                break;
            case BITMAP_LIGHTNING_MEGA1:
            case BITMAP_LIGHTNING_MEGA2:
            case BITMAP_LIGHTNING_MEGA3:
            {
                switch (o->SubType)
                {
                case 0:
                {
                    o->LifeTime = 5;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = 0;
                    o->Alpha = 1.0f;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                break;
                }
            }
            break;
            case BITMAP_FIRE_HIK1:
            case BITMAP_FIRE_HIK1_MONO:
                if (o->SubType == 0 || o->SubType == 6)
                {
                    o->LifeTime = Random::Rand() % 5 + 27;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 64) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = Random::Rand() % 5 + 54;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 74) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = Random::Rand() % 5 + 27;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 100) * 0.1f;
                    float fRand = (float)(Random::Rand() % 50) * 0.03f;
                    Vector(2.5f + fRand, -7.0f - fRand, 0.f, o->Velocity);
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = Random::Rand() % 5 + 27;
                    o->Scale = (float)(Random::Rand() % 72 + 52) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 14 + 44) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 4)
                {
                    o->LifeTime = 8; // Random::Rand()%5+5;
                    o->Scale = (float)(Random::Rand() % 42 + 12) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 14 + 44) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = Random::Rand() % 5 + 27;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 64) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                if (o->SubType == 10)
                {
                    o->LifeTime = Random::Rand() % 5 + 47;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 64) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                break;

            case BITMAP_FIRE_HIK3:
            case BITMAP_FIRE_HIK3_MONO:
                if (o->SubType == 0 || o->SubType == 6)
                {
                    o->LifeTime = Random::Rand() % 5 + 17;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 64) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = Random::Rand() % 5 + 34;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 74) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = Random::Rand() % 5 + 17;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 100) * 0.1f;
                    float fRand = (float)(Random::Rand() % 50) * 0.03f;
                    Vector(2.5f + fRand, -5.0f - fRand, 0.f, o->Velocity);
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = Random::Rand() % 5 + 17;
                    o->Scale = (float)(Random::Rand() % 72 + 52) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 14 + 44) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 4)
                {
                    o->LifeTime = Random::Rand() % 5 + 34;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 10 + 40) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = 8; // Random::Rand()%5+5;
                    o->Scale = (float)(Random::Rand() % 42 + 12) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 14 + 44) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                    VectorCopy(o->Target->Position, o->StartPosition);
                }
                break;
            case BITMAP_LIGHT + 1:
                o->LifeTime = 20 + Random::Rand() % 8;
                if (o->SubType == 1)
                {
                    o->LifeTime = 5;
                    o->Angle[0] = -2 + (float)(Random::Rand() % 4);
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 19;
                    o->Position[1] += -30.0f + (float)(Random::Rand() % 60);
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = 7;
                    o->TexType = BITMAP_SHINY + 1;
                }
                else if (o->SubType == 4)
                {
                    o->LifeTime = 4;
                    o->Rotation = -360.0f + (float)(Random::Rand() % 180);
                    o->TexType = BITMAP_SHINY + 1;
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = 3;
                }
                break;
            case BITMAP_SPARK:
                o->Scale = (float)(Random::Rand() % 4 + 4) * 0.1f;
                if (o->SubType == 0 || o->SubType == 2 || o->SubType == 3 || o->SubType == 4 || o->SubType == 6 ||
                    o->SubType == 11 || o->SubType == 13 || o->SubType == 14)
                {
                    o->LifeTime = Random::Rand() % 16 + 24;
                    const float turn = (float)(Random::Rand() % 360);
                    // Phoenix Shot's sparks (subtype 14) all fly the way the caller turned them.
                    o->Angle[2] = o->SubType == 14 ? Angle[2] : turn;
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = (float)(Random::Rand() % 16 + 6);
                    Vector(0.f, (float)(Random::Rand() % 20 + 20) * 0.1f, 0.f, p);

                    if (o->SubType == 2)
                    {
                        o->Scale *= 2.f;
                        VectorScale(p, 3.f, p);
                    }
                    else if (o->SubType == 4)
                    {
                        o->Scale *= 3.f;
                        VectorScale(p, 10.f, p);
                    }
                    else if (o->SubType == 6)
                    {
                        o->LifeTime = Random::Rand() % 4 + 4;
                        o->Scale = Scale;
                        o->Gravity = 0.0f;
                        o->TexType = BITMAP_SPARK + 1;
                        Vector(0.f, (float)(Random::Rand() % 20 + 20) * 0.2f, 0.f, p);
                    }
                    else if (o->SubType == 11)
                    {
                        Vector(1.0f, 0.3f, 0.3f, o->Light);
                    }
                    else if (o->SubType == 13)
                    {
                        o->Scale *= 1.6f;
                        VectorScale(p, 1.5f, p);
                        o->TexType = BITMAP_SPARK + 1;
                    }
                    else if (o->SubType == 14)
                    {
                        // Phoenix Shot's strike: bigger.
                        constexpr float PhoenixSparkScale = 2.6f;
                        o->Scale *= PhoenixSparkScale;
                    }

                    VectorRotate(p, Matrix, o->Velocity);
                }
                else if (o->SubType == 7)
                {
                    o->LifeTime = Random::Rand() % 12 + 12;
                }
                else if (o->SubType == 8 || o->SubType == 10)
                {
                    if (o->SubType == 10)
                    {
                        o->TexType = BITMAP_CLUD64;
                    }
                    else
                        o->TexType = BITMAP_SPARK + 1;

                    o->LifeTime = Random::Rand() % 16 + 24;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = (float)(Random::Rand() % 16 + 6);
                    Vector(0.f, (float)(Random::Rand() % 60 - 30) * 0.1f, 0.f, p);
                    o->Scale *= 1.5f;
                    VectorScale(p, 3.f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
                else if (o->SubType == 9)
                {
                    o->Scale = Scale * 1.2f + (float)(Random::Rand() % 4 + 4) * 0.1f;
                    o->LifeTime = Random::Rand() % 16 + 50;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = (float)(Random::Rand() % 2);
                    Vector(0.f, (float)(Random::Rand() % 10 + 10) * 0.05f, 0.f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
                else if (o->SubType == 12)
                {
                    o->Scale = Scale + (float)(Random::Rand() % 4 + 4) * 0.1f;
                    o->LifeTime = Random::Rand() % 16 + 24;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = (float)(Random::Rand() % 16 + 6);
                    Vector(0.f, (float)(Random::Rand() % 20 + 20) * 0.1f, 0.f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
                else
                {
                    if (o->SubType == 5)
                    {
                        VectorCopy(o->Target->Position, o->StartPosition);
                        o->Scale = Scale;
                        o->LifeTime = Random::Rand() % 4 + 12;
                        o->Gravity = 0;
                        o->TexType = BITMAP_SPARK + 1;
                    }
                    else
                    {
                        o->LifeTime = Random::Rand() % 8 + 8;
                    }

                    if (o->SubType == 7)
                    {
                        o->Scale += Scale;
                    }
                }
                break;
            case BITMAP_SPARK + 1:
                switch (o->SubType)
                {
                case 1:
                    Vector((float)(Random::Rand() % 360), (float)(Random::Rand() % 360), (float)(Random::Rand() % 360),
                           o->Angle);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(0.f, -50.f, 0.f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                    break;
                case 2:
                    o->LifeTime = 15;
                    Vector(0.f, 0.f, 0.f, o->Angle);
                    VectorCopy(o->Position, o->StartPosition);
                    o->Velocity[0] = (o->Target->Position[0] - o->Position[0]) / 10.f;
                    o->Velocity[1] = (o->Target->Position[1] - o->Position[1]) / 10.f;
                    o->Velocity[2] = (o->Target->Position[2] - o->Position[2]) / 10.f;
                    break;
                case 3:
                    o->LifeTime = 5;
                    break;
                case 4:
                    o->LifeTime = 10;
                    o->Alpha = 0.1f;
                    Vector(0.f, 0.f, 0.f, o->Angle);
                    VectorCopy(o->Position, o->StartPosition);
                    o->Velocity[0] = (o->Target->Position[0] - o->Position[0]) / 6.f;
                    o->Velocity[1] = (o->Target->Position[1] - o->Position[1]) / 6.f;
                    o->Velocity[2] = (o->Target->Position[2] - o->Position[2]) / 6.f;
                    break;
                case 5:
                    o->LifeTime = 10;
                    Vector(0.f, 0.f, Angle[2], o->Angle);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(-(Random::Rand() % 2 + 2.f), 0.f, 0.f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                    break;
                case 6:
                    if (Random::Rand() % 50 == 0)
                    {
                        o->LifeTime = 50;
                        o->Gravity = 1.0f + (float)(Random::Rand() % 20) / 5.f;
                        o->Scale = (float)(Random::Rand() % 5) / 10.0f + 1.0f;
                    }
                    else
                        o->LifeTime = 0;
                    break;
                case 7:
                    o->Alpha = 1.0f;
                    o->Position[0] += -30.0f + (float)(Random::Rand() % 60);
                    o->Position[1] += -30.0f + (float)(Random::Rand() % 60);
                    o->Position[2] += -30.0f + (float)(Random::Rand() % 60);
                    o->LifeTime = 30;
                    o->Gravity = 1.3f;
                    o->Scale = (float)(Random::Rand() % 5) / 10.0f + 1.0f;
                    break;
                case 8:
                    o->LifeTime = 10;
                    break;
                case 9:
                {
                    o->LifeTime = 30;
                    Vector(0.0f, (float)(Random::Rand() % 360), 0.0f, o->Angle);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(0.0f, 0.0f, (float)(Random::Rand() % 10) + 160.0f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                    VectorAdd(o->Velocity, o->Position, o->Position);
                    Vector(12.0f, 0.0f, -2.0f, o->Velocity);
                }
                break;
                case 10:
                    o->Alpha = 1.0f;
                    o->Velocity[0] = -4.0f + (float)(Random::Rand() % 8);
                    o->Velocity[1] = 0.0f;
                    o->Velocity[2] = -4.0f + (float)(Random::Rand() % 8);
                    o->LifeTime = 20;
                    o->Scale = (float)(Random::Rand() % 5) / 10.0f + 1.0f;
                    break;
                case 13:
                case 11:
                    o->Alpha = 1.0f;
                    o->Velocity[0] = -4.0f + (float)(Random::Rand() % 8);
                    o->Velocity[1] = (float)(Random::Rand() % 4);
                    o->Velocity[2] = (float)(Random::Rand() % 4);
                    o->LifeTime = 30;
                    o->Scale = (float)(Random::Rand() % 5) / 10.0f + 1.0f;
                    break;
                case 12:
                    o->TexType = BITMAP_SHINY;
                    o->Alpha = 1.0f;

                    vec3_t p1, p2;
                    Vector(0.f, -100.f, 0.f, p1);
                    AngleMatrix(o->Angle, Matrix);
                    VectorRotate(p1, Matrix, p2);
                    VectorAdd(o->Position, p2, o->Position);

                    o->Position[0] += -8.0f + (float)(Random::Rand() % 16);
                    o->Position[1] += -8.0f + (float)(Random::Rand() % 16);
                    o->Position[2] += 150.0f;

                    o->Velocity[0] = -1.0f + (float)(Random::Rand() % 20) / 10.f;
                    o->Velocity[1] = -1.0f + (float)(Random::Rand() % 20) / 10.f;
                    o->Velocity[2] = -(float)(Random::Rand() % 3) - 3.0f;
                    o->LifeTime = 40;
                    o->Scale = -(float)(Random::Rand() % 15) / 10.0f + Scale;
                    break;
                case 14:
                    if (Random::Rand() % 2 == 0)
                    {
                        o->Alpha = 1.0f;
                        o->Velocity[0] = -4.0f + (float)(Random::Rand() % 4);
                        o->Velocity[1] = (float)(Random::Rand() % 4);
                        o->Velocity[2] = (float)(Random::Rand() % 4);
                        o->LifeTime = 30;
                        o->Scale = (float)(Random::Rand() % 5) / 10.0f + 0.4f;
                    }
                    break;
                case 15:
                    if (Random::Rand() % 3 == 0)
                    {
                        o->Alpha = 1.0f;
                        o->LifeTime = 35;
                        o->Velocity[2] = -((float)(Random::Rand() % 5) + 5) * 0.5f;
                    }
                    break;
                case 16:
                case 18:
                {
                    o->Alpha = 1.0f;
                    o->LifeTime = 100;
                    if (o->SubType == 18)
                    {
                        o->LifeTime = 80;
                    }
                    o->Frame = 77;
                    o->Scale = -(float)(Random::Rand() % 3) / 3.0f + Scale + 0.01f;

                    o->Velocity[0] = (float)(Random::Rand() % 50) / 10.0f - 2.5f;
                    o->Velocity[1] = (float)(Random::Rand() % 4) / 10.0f - 0.2f;
                    if (o->SubType == 18)
                    {
                        o->Velocity[1] = (float)(Random::Rand() % 50) / 10.0f - 2.5f;
                    }
                    o->Velocity[2] = (float)(Random::Rand() % 50) / 10.0f - 2.5f;

                    vec3_t p1, p2;
                    Vector(o->Velocity[0] * 10.0f, o->Velocity[1] * 10.0f, o->Velocity[2] * 10.0f + 100.0f, p1);
                    AngleMatrix(o->Angle, Matrix);
                    VectorRotate(p1, Matrix, p2);
                    VectorAdd(o->Position, p2, o->Position);

                    o->Gravity = 3.5f;
                }
                break;
                case 17:
                {
                    o->LifeTime = 200;
                    o->Scale += (float)(Random::Rand() % 3) * 0.1f;
                    o->Gravity = (float)(Random::Rand() % 5) * 0.3f + 2.0f;
                    o->Rotation = (float)(Random::Rand() % 20) * 0.0001f + 0.002f;
                    o->Alpha = (float)(Random::Rand() % 10) * 0.1f + 0.5f;
                    VectorCopy(o->Position, o->StartPosition);
                }
                break;
                case 19:
                {
                    o->LifeTime = 50;
                    o->Gravity = 1.0f + (float)(Random::Rand() % 20) * 0.1;
                    o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) - 5.f;
                    o->Scale = (float)(Random::Rand() % 10) * 0.08f + 0.8f;
                    VectorCopy(Light, o->Light);
                }
                break;
                case 20:
                {
                    o->Scale = Scale + (Random::Rand() % 10) * 0.02f;
                    o->LifeTime = Random::Rand() % 10 + 60;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = (float)(Random::Rand() % 10 + 15);
                    Vector((float)(Random::Rand() % 40 - 20) * 0.1f, (float)(Random::Rand() % 40 - 20) * 0.1f, 0.f, p);
                    VectorScale(p, 2.5f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
                break;

                case 21:
                {
                    vec3_t vSpeed;
                    vSpeed[0] = -8.0f + (float)(Random::Rand() % 16);
                    vSpeed[1] = -8.0f + (float)(Random::Rand() % 16);
                    vSpeed[2] = -8.0f + (float)(Random::Rand() % 16);

                    VectorNormalize(vSpeed);
                    VectorScale(vSpeed, 12.0f, vSpeed);
                    VectorCopy(vSpeed, o->Velocity);

                    o->LifeTime = Random::Rand() % 10 + 20;
                    o->Scale = (float)(Random::Rand() % 20) / 20.0f + 1.0f;
                }
                break;
                case 22:
                {
                    vec3_t vSpeed;
                    vSpeed[0] = -8.0f + (float)(Random::Rand() % 16);
                    vSpeed[1] = -8.0f + (float)(Random::Rand() % 16);
                    vSpeed[2] = -8.0f + (float)(Random::Rand() % 16);

                    VectorNormalize(vSpeed);
                    VectorScale(vSpeed, 14.0f, vSpeed);
                    VectorCopy(vSpeed, o->Velocity);

                    o->Scale = (float)(Random::Rand() % 20) / 20.0f + 1.0f;
                    o->LifeTime = Random::Rand() % 10 + 20;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = 20.0f; //(float)(Random::Rand()%10+15);
                    Vector((float)(Random::Rand() % 40 - 20) * 0.1f, (float)(Random::Rand() % 40 - 20) * 0.1f, 0.f, p);
                    VectorScale(p, 2.5f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
                break;
                case 23:
                    o->Alpha = 1.0f;
                    o->Velocity[0] = (float)(-1 + Random::Rand() % 3) * 1.5f;
                    o->Velocity[1] = (float)(-1 + Random::Rand() % 3) * 1.5f;
                    o->Velocity[2] = (float)(-1 + Random::Rand() % 3) * 1.5f;
                    o->LifeTime = 20;
                    o->Rotation = 0;
                    o->Scale = (float)(Random::Rand() % 5) / 10.0f + 0.8f;
                    break;
                case 24:
                    o->Alpha = 1.0f;
                    o->Velocity[0] = (float)(-1 + Random::Rand() % 3) * 2.0f;
                    o->Velocity[1] = (float)(-1 + Random::Rand() % 3) * 2.0f;
                    o->Velocity[2] = (float)(-1 + Random::Rand() % 3) * 2.0f;
                    o->LifeTime = 16;
                    o->Rotation = 0;
                    o->Scale = (float)(Random::Rand() % 5) / 10.0f + 0.4f;
                    break;
                case 25:
                    o->Alpha = 1.0f;
                    o->Velocity[0] = -2.0f + (float)(Random::Rand() % 6);
                    o->Velocity[1] = (float)(Random::Rand() % 4);
                    o->Velocity[2] = (float)(Random::Rand() % 4);
                    o->LifeTime = 20;
                    break;
                case 26:
                    o->LifeTime = 20;
                    Vector(0.f, 0.f, 0.f, o->Angle);
                    VectorCopy(o->Position, o->StartPosition);
                    o->Velocity[0] = (o->Target->Position[0] - o->Position[0]) / 20.f;
                    o->Velocity[1] = (o->Target->Position[1] - o->Position[1]) / 20.f;
                    o->Velocity[2] = (o->Target->Position[2] - o->Position[2]) / 20.f;
                    //Vector(1.f, 0.f, 0.f, o->Light);
                    break;
                case 27:
                {
                    vec3_t vSpeed;
                    vSpeed[0] = -8.0f + (float)(Random::Rand() % 16);
                    vSpeed[1] = -8.0f + (float)(Random::Rand() % 16);
                    vSpeed[2] = -8.0f + (float)(Random::Rand() % 16);

                    VectorNormalize(vSpeed);
                    VectorScale(vSpeed, 12.0f, vSpeed);
                    VectorCopy(vSpeed, o->Velocity);

                    o->LifeTime = Random::Rand() % 10 + 10;
                    o->Scale = (float)(Random::Rand() % 20) / 20.0f + 1.0f;
                }
                break;
                case 28:
                {
                    o->Scale = (float)(Random::Rand() % 20) / 20.0f + 1.0f;
                    o->LifeTime = Random::Rand() % 10 + 20;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = 20.0f;
                    Vector((float)(Random::Rand() % 40 - 20) * 0.1f, (float)(Random::Rand() % 40 - 20) * 0.1f, 0.f, p);
                    VectorScale(p, 2.5f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
                break;
                case 29:
                {
                    o->Scale = (float)(Random::Rand() % 20) / 20.0f + 0.5f;
                    o->LifeTime = Random::Rand() % 10 + 10;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = -20.0f;
                    Vector((float)(Random::Rand() % 40 - 20) * 0.1f, (float)(Random::Rand() % 40 - 20) * 0.1f, 0.f, p);
                    VectorScale(p, 2.5f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
                break;
                case 30:
                {
                    o->LifeTime = Random::Rand() % 5 + 50;

                    o->Scale = (float)(Random::Rand() % 10) / 10.0f + 0.2f;

                    o->Velocity[0] = -2.0f + (float)(Random::Rand() % 5);
                    o->Velocity[1] = -2.0f + (float)(Random::Rand() % 5);
                    o->Velocity[2] = -2.0f + (float)(Random::Rand() % 5);

                    o->Gravity = 0.5f;
                }
                break;
                case 31:
                {
                    o->Scale = (float)(Random::Rand() % 4 + 4) * 0.1f;
                    o->LifeTime = Random::Rand() % 16 + 24;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = (float)(Random::Rand() % 16 + 6);
                    Vector(0.f, (float)(Random::Rand() % 20 + 20) * 0.1f, 0.f, p);

                    VectorScale(p, 3.f, p);

                    VectorRotate(p, Matrix, o->Velocity);
                }
                break;
                }
                break;
            case BITMAP_SPARK + 2:
                if (o->SubType == 0)
                {
                    o->LifeTime = 16;
                    o->Scale = Scale + (float)(Random::Rand() % 10 - 5) * 0.03f;
                    o->Position[0] += (float)(Random::Rand() % 10 - 5);
                    o->Position[1] += (float)(Random::Rand() % 10 - 5);
                    o->Position[2] += (float)(Random::Rand() % 10 - 5);
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 12;
                }
                else if (o->SubType == 2 || o->SubType == 3)
                {
                    o->Scale = 0.4f;
                    o->LifeTime = 16;
                }
                break;

            case BITMAP_EXPLOTION_MONO:
            case BITMAP_EXPLOTION:
                o->LifeTime = 20;
                o->Scale = Scale;
                if (o->SubType == 2)
                {
                    o->LifeTime = 30;
                }

                {
                    if (o->SubType == 10)
                    {
                        PlayBuffer(SOUND_MOONRABBIT_EXPLOSION);
                    }
                    else
                    {
                        if (SceneFlag != LOG_IN_SCENE)
                            PlayBuffer(SOUND_EXPLOTION01);
                    }
                }
                break;
            case BITMAP_SUMMON_SAHAMUTT_EXPLOSION:
                o->LifeTime = 16;
                o->Scale = Scale;
                break;
            case BITMAP_SPOT_WATER:
                o->LifeTime = 32;
                o->Scale = (float)((Random::Rand() % 170 + 1) * 0.01f);
                break;
            case BITMAP_FLARE_RED:
                o->LifeTime = 18;
                HandPosition(o);
                break;

            case BITMAP_EXPLOTION + 1:
                o->LifeTime = 12;
                o->Scale = Scale;
                PlayBuffer(SOUND_EXPLOTION01);
                break;

            case BITMAP_SHINY:
                o->LifeTime = 18;
                o->Angle[0] = 45.f;
                if (o->SubType == 2)
                {
                    o->LifeTime = 25;
                    o->Rotation = (float)(Random::Rand() % 360);

                    o->Velocity[0] = -0.1f;
                    o->Velocity[1] = -0.5f;
                    o->Velocity[2] = -1.f;
                }
                else if (o->SubType == 3)
                {
                    o->Alpha = 1.0f;
                    o->Velocity[0] = -4.0f + (float)(Random::Rand() % 8);
                    o->Velocity[1] = (float)(Random::Rand() % 4);
                    o->Velocity[2] = (float)(Random::Rand() % 4);
                    o->LifeTime = 30;
                    o->Scale = (float)(Random::Rand() % 10) / 20.0f + 0.5f;
                }
                else if (o->SubType == 4)
                {
                    o->Scale = Scale + (Random::Rand() % 10) * 0.02f;
                    o->LifeTime = Random::Rand() % 10 + 15;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = (float)(Random::Rand() % 10 + 10);
                    Vector((float)(Random::Rand() % 40 - 20) * 0.1f, (float)(Random::Rand() % 40 - 20) * 0.1f, 0.f, p);
                    VectorScale(p, 2.0f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = Random::Rand() % 10 + 10;
                    o->Scale = Scale + (Random::Rand() % 10) * 0.02f;
                    o->Position[0] += (float)(Random::Rand() % 10 - 5);
                    o->Position[1] += (float)(Random::Rand() % 10 - 5);
                    o->Gravity = -(float)(Random::Rand() % 10) * 0.3f;
                }
                else if (o->SubType == 6)
                {
                    o->Scale = (float)(Random::Rand() % 5) / 10.0f + 0.5f;
                    o->StartPosition[0] = o->Scale;
                    o->LifeTime = Random::Rand() % 10 + 60;
                    o->Gravity = 20.0f;

                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Angle[1] = (float)(Random::Rand() % 360);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(1, 1, 1, p);
                    VectorScale(p, 8.0f, p);
                    VectorRotate(p, Matrix, o->Velocity);

                    o->Rotation = Random::Rand() % 20 - 10;
                }
                else if (o->SubType == 7)
                {
                    o->Scale = 0.1f; //(float)(Random::Rand()%5)/6.0f+0.5f;
                    o->StartPosition[0] = o->Scale;
                    o->LifeTime = Random::Rand() % 10 + 20;
                    o->Position[0] += (float)(Random::Rand() % 50 - 25);
                    o->Position[1] += (float)(Random::Rand() % 50 - 25);
                    o->Position[2] += (float)(Random::Rand() % 50 - 25);

                    o->Gravity = 1.0f;

                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Angle[1] = (float)(Random::Rand() % 360);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(0.5f, 0.5f, 0.5f, p);
                    VectorScale(p, 0.8f, p);
                    VectorRotate(p, Matrix, o->Velocity);

                    o->Rotation = Random::Rand() % 20 - 10;
                }
                else if (o->SubType == 8)
                {
                    o->Scale = (float)(Random::Rand() % 5) / 10.0f + 0.5f;
                    o->StartPosition[0] = o->Scale;
                    o->LifeTime = Random::Rand() % 10 + 40;
                    o->Gravity = 20.0f;
                    Vector(0, 0, 1.0f, o->Velocity);

                    o->Rotation = Random::Rand() % 20 - 10;
                }
                else if (o->SubType == 9)
                {
                    o->Scale = (float)(Random::Rand() % 5) / 10.0f + 0.5f;
                    o->StartPosition[0] = o->Scale;
                    o->LifeTime = Random::Rand() % 10 + 60;
                    o->Gravity = 20.0f;

                    o->Angle[0] = (float)(Random::Rand() % 360);
                    o->Angle[1] = (float)(Random::Rand() % 360);
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    Vector(1, 1, 1, p);
                    VectorScale(p, 8.0f, p);
                    VectorRotate(p, Matrix, o->Velocity);

                    o->Rotation = Random::Rand() % 20 - 10;
                }
                break;
            case BITMAP_CHERRYBLOSSOM_EVENT_PETAL:
            {
                if (o->SubType == 0)
                {
                    o->Alpha = 1.0f;
                    o->LifeTime = 30;
                    o->Scale = (float)(Random::Rand() % 10) / 20.0f + 0.5f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = -(float)(Random::Rand() % 10 + 10);
                    Vector(0.0f, 0.0f, 0.0f, o->Angle);
                    o->Velocity[2] = -4.0f + (float)(Random::Rand() % 8);
                    o->Velocity[1] = (float)(Random::Rand() % 4);
                    o->Velocity[0] = (float)(Random::Rand() % 4);
                }
                else if (o->SubType == 1)
                {
                    o->Alpha = 1.0f;
                    o->LifeTime = 70;
                    o->Alpha = 1.0f;

                    o->Velocity[0] = -2.0f + (float)(Random::Rand() % 6);
                    o->Velocity[1] = (float)(Random::Rand() % 4);
                    o->Velocity[2] = (float)(Random::Rand() % 4);

                    // o->Velocity[0] = -2.0f + (float)(Random::Rand()%2);
                    // o->Velocity[1] = (float)(Random::Rand()%2);
                    // o->Velocity[2] = (float)(Random::Rand()%2);
                    o->Rotation = (float)(Random::Rand() % 360);
                }
            }
            break;

            case BITMAP_CHERRYBLOSSOM_EVENT_FLOWER:
            {
                if (o->SubType == 0)
                {
                    vec3_t vSpeed;
                    vSpeed[0] = -8.0f + (float)(Random::Rand() % 16);
                    vSpeed[1] = -8.0f + (float)(Random::Rand() % 16);
                    vSpeed[2] = -8.0f + (float)(Random::Rand() % 16);

                    VectorNormalize(vSpeed);
                    VectorScale(vSpeed, 14.0f, vSpeed);
                    VectorCopy(vSpeed, o->Velocity);

                    o->Alpha = 1.0f;
                    // o->Scale = (float)(Random::Rand()%20)/20.0f+1.0f;	//(1~2 20단계)
                    o->LifeTime = Random::Rand() % 30 + 20;
                    o->Angle[2] = (float)(Random::Rand() % 360);
                    o->Rotation = (float)(Random::Rand() % 360);
                    AngleMatrix(o->Angle, Matrix);
                    o->Gravity = 20.0f; //(float)(Random::Rand()%10+15);
                    Vector((float)(Random::Rand() % 40 - 20) * 0.1f, (float)(Random::Rand() % 40 - 20) * 0.1f, 0.f, p);
                    VectorScale(p, 2.5f, p);
                    VectorRotate(p, Matrix, o->Velocity);
                }
            }
            break;
            case BITMAP_SHINY + 1:
                if (o->SubType == 5)
                {
                    o->LifeTime = 14;
                    // Vector(0.f,-(float)(Random::Rand()%16+32)*0.1f,0.f,o->Velocity);
                    // o->Scale = (float)(Random::Rand()%70+40)*0.009f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = 0.0f;
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    //Vector ( 0.5f, 0.5f, 0.5f, o->Light );
                }
                else
                {
                    o->LifeTime = 36;
                    o->Angle[0] = 45.f;
                    if (o->SubType != 99)
                    {
                        HandPosition(o);
                    }
                }
                break;
            case BITMAP_SHINY + 2:
                o->LifeTime = 18;
                HandPosition(o);
                break;
            case BITMAP_SHINY + 4:
                o->LifeTime = 20;
                if (o->SubType == 1)
                {
                    o->LifeTime = 15;
                    o->Gravity = 0.f;
                    o->Rotation = (float)(Random::Rand() % 360);
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 8;
                }
                break;
            case BITMAP_SHINY + 6:
                if (o->SubType == 0)
                {
                    o->Alpha = 1.0f;
                    o->Position[0] += -5.0f + (float)(Random::Rand() % 10);
                    o->Position[1] += -5.0f + (float)(Random::Rand() % 10);
                    o->Position[2] += -5.0f + (float)(Random::Rand() % 10);
                    o->LifeTime = 30;
                    o->Gravity = 1.3f;
                    o->Scale += (float)(Random::Rand() % 3) / 10.0f;
                }
                else if (o->SubType == 1)
                {
                    o->Alpha = 1.0f;
                    o->LifeTime = Random::Rand() % 3 + 10;
                    o->Scale = 0.3f;

                    o->Position[0] += (float)(Random::Rand() % 50 - 25);
                    o->Position[1] += (float)(Random::Rand() % 50 - 25);
                    o->Position[2] += (float)(Random::Rand() % 50 - 25);
                    o->Rotation = Random::Rand() % 20 - 10;
                }
                break;
            case BITMAP_PIN_LIGHT:
                o->Alpha = 1.0f;

                {
                    o->Position[0] += -5.0f + (float)(Random::Rand() % 10);
                    o->Position[1] += -5.0f + (float)(Random::Rand() % 10);
                    o->Position[2] += -5.0f + (float)(Random::Rand() % 10);
                }
                o->LifeTime = 30;
                o->Gravity = 10.0f;
                o->Scale += (float)(Random::Rand() % 5) / 10.0f;
                if (o->SubType == 2)
                {
                    o->Gravity = -5.0f;
                }
                else if (o->SubType == 3)
                {
                    o->Gravity = -5.0f;
                    o->TexType = BITMAP_SHINY + 6;
                    o->Rotation = Random::Rand() % 360;
                }
                break;
            case BITMAP_ORORA:
                o->Scale = 0.2f;
                switch (o->SubType)
                {
                case 0:
                case 1:	o->LifeTime = 100;	break;
                case 2:
                case 3:	o->LifeTime = 25;	break;
                }
                break;
            case BITMAP_SNOW_EFFECT_1:
            case BITMAP_SNOW_EFFECT_2:
                o->Scale = Scale + (Random::Rand() % 10) * 0.02f;
                o->LifeTime = Random::Rand() % 10 + 30;
                o->Angle[2] = (float)(Random::Rand() % 360);
                AngleMatrix(o->Angle, Matrix);
                o->Gravity = (float)(Random::Rand() % 10 + 20);
                Vector((float)(Random::Rand() % 40 - 20) * 0.1f, (float)(Random::Rand() % 40 - 20) * 0.1f, 0.f, p);
                VectorScale(p, 1.5f, p);
                VectorRotate(p, Matrix, o->Velocity);
                break;

            case BITMAP_DS_EFFECT:
                o->Scale = Scale + (Random::Rand() % 10) * 0.02f;
                o->LifeTime = 100;
                break;
            case BITMAP_BLOOD:
            case BITMAP_BLOOD + 1:
                o->LifeTime = 12;
                o->Scale = (float)(Random::Rand() % 4 + 8) * 0.05f;
                o->Angle[0] = (float)(Random::Rand() % 360);
                // o->Gravity = (float)(Random::Rand()%16+32)*0.1f;
                AngleMatrix(Angle, Matrix);
                Vector(0.f, -(float)(Random::Rand() % 16 + 8), (float)(Random::Rand() % 6 - 3), p);
                VectorRotate(p, Matrix, o->Velocity);
                if (o->Type == BITMAP_BLOOD + 1)
                {
                    Vector(0.1f, 0.f, 0.f, o->Light);
                }
                break;
            case BITMAP_FIRECRACKER:
                o->Angle[0] = o->Angle[1] = o->Angle[2] = 0.0f;
                o->Rotation = (float)(Random::Rand() % 360);
                if (SubType == -1)
                {
                    o->LifeTime = 2;
                    o->Scale = 0.25f;
                }
                else
                {
                    int iSize = 15 + SubType;
                    o->Velocity[0] = (float)(Random::Rand() % iSize - iSize / 2) * 0.15f;
                    o->Velocity[1] = (float)(Random::Rand() % iSize - iSize / 2) * 0.15f;
                    o->Velocity[2] = (float)(Random::Rand() % iSize - iSize / 2) * 0.15f + 10.0f;
                    o->LifeTime = 50;
                    o->Scale = 0.10f;
                }
                break;
            case BITMAP_SWORD_FORCE:
                o->LifeTime = 10;
                o->Gravity = 0.1f;
                o->Rotation = o->Angle[2] + 135.f;
                break;
            case BITMAP_CLOUD:
                    if (o->SubType == 6)
                    {
                        o->LifeTime = 25 + Random::Rand() % 5;
                        o->Rotation = (float)(Random::Rand() % 360);
                        o->Scale = 0.2f;
                        o->Velocity[0] = (float)(Random::Rand() % 10 + 5) * 0.4f;
                        o->Velocity[1] = 0.f;
                        o->Velocity[2] = (float)(Random::Rand() % 10 + 5) * 0.2f;
                    }
                    else if (o->SubType == 8)
                    {
                        o->LifeTime = 300;
                        o->Gravity = (float)(Random::Rand() % 1000);
                        o->Alpha = 0.1f;

                        o->Position[0] += (float)(Random::Rand() % 500 - 250);
                        o->Position[1] += (float)(Random::Rand() % 500 - 250);
                        o->Position[2] += (float)(Random::Rand() % 20 - 20);

                        o->StartPosition[1] = (Random::Rand() % 100) / 100.f;
                        o->StartPosition[2] = o->Position[2];

                        o->Scale = (float)(Random::Rand() % 20 + 180) * 0.01f;
                        o->TurningForce[0] = Scale + Random::Rand() % 30 / 100.f;
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                    else if (o->SubType == 9)
                    {
                        o->LifeTime = 300;
                        o->Gravity = (float)(Random::Rand() % 1000);
                        o->Alpha = 0.1f;

                        o->Position[0] += (float)(Random::Rand() % 500 - 250);
                        o->Position[1] += (float)(Random::Rand() % 500 - 250);
                        o->Position[2] += (float)(Random::Rand() % 20 - 20);

                        o->StartPosition[1] = (Random::Rand() % 100) / 100.f;
                        o->StartPosition[2] = o->Position[2];

                        o->Scale = (((float)(Random::Rand() % 20 + 180) * 0.01f) * o->Scale);
                        o->TurningForce[0] = Random::Rand() % 10 / 100.f;
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                    else if (o->SubType == 10)
                    {
                        Vector(0.0f, 0.0f, 0.0f, o->Light);
                        o->LifeTime = 500;
                        o->Position[0] += (float)(Random::Rand() % 400 - 200);
                        o->Position[1] += (float)(Random::Rand() % 400 - 200);
                        o->Position[2] += (float)(Random::Rand() % 400 - 200);
                        VectorCopy(o->Position, o->StartPosition);
                        o->Scale = (float)(Random::Rand() % 15 + 10) / 15.0f + Scale;
                        float fTemp = (float)(Random::Rand() % 10 + 5) * 0.12f;
                        o->Velocity[0] = fTemp;
                        o->Velocity[1] = fTemp;
                        o->Velocity[2] = 0.0f;
                    }
                    else if (o->SubType == 11)
                    {
                        o->LifeTime = 500;
                        o->Position[0] += (float)(Random::Rand() % 400 - 200);
                        o->Position[1] += (float)(Random::Rand() % 400 - 200);
                        o->Position[2] += (float)(Random::Rand() % 400 - 200);
                        VectorCopy(o->Position, o->StartPosition);
                        o->Scale = (float)(Random::Rand() % 15 + 15) / 30.0f + Scale;
                        float fTemp = (float)(Random::Rand() % 10 + 5) * 0.12f;
                        o->Velocity[0] = fTemp;
                        o->Velocity[1] = fTemp;
                        o->Velocity[2] = 0.0f;
                    }
                    else if (o->SubType == 12)
                    {
                        o->LifeTime = 30;
                        o->Gravity = (float)(Random::Rand() % 1000);

                        o->Position[0] += (float)(Random::Rand() % 500 - 250); //*Scale;
                        o->Position[1] += (float)(Random::Rand() % 500 - 250); //*Scale;
                        o->Position[2] += (float)(Random::Rand() % 20 + 20);

                        o->StartPosition[1] = (Random::Rand() % 100) / 100.f;
                        o->StartPosition[2] = o->Position[2];

                        o->Scale = (float)(Random::Rand() % 20 + 180) * 0.01f;
                        o->TurningForce[0] = Scale + Random::Rand() % 30 / 100.f;
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                    else if (o->SubType == 13)
                    {
                        o->LifeTime = 30;
                        o->Rotation = Random::Rand() % 360;
                        o->Gravity = (float)(Random::Rand() % 50 - 25) / 10.0f;
                    }
                    else if (o->SubType == 14)
                    {
                        Vector(0.f, 0.f, 0.f, Light);
                        o->LifeTime = 25 + Random::Rand() % 5;
                        o->Rotation = float(Random::Rand() % 360);
                        o->Scale = Scale * 0.2f;
                        o->Velocity[0] = (float)(Random::Rand() % 10 + 5) * 0.4f;
                        o->Velocity[1] = 0.f;
                        o->Velocity[2] = (float)(Random::Rand() % 10 + 5) * 0.2f;
                    }
                    else if (o->SubType == 15)
                    {
                        o->LifeTime = 500;

                        o->Position[0] += (float)(Random::Rand() % 400 - 200);
                        o->Position[1] += (float)(Random::Rand() % 400 - 200);
                        o->Position[2] += (float)(Random::Rand() % 400 - 200);
                        VectorCopy(o->Position, o->StartPosition);

                        o->Rotation = Random::Rand() % 360;

                        o->Scale = (float)(Random::Rand() % 15 + 15) / 30.0f + Scale;

                        float fTemp = (float)(Random::Rand() % 10 + 5) * 0.08f;
                        o->Velocity[0] = fTemp;
                        o->Velocity[1] = fTemp;
                        o->Velocity[2] = 0.0f;

                        VectorCopy(o->Light, o->TurningForce);
                        o->Light[0] = 0.f;
                        o->Light[1] = 0.f;
                        o->Light[2] = 0.f;
                    }
                    else if (o->SubType == 16)
                    {
                        Vector(0.0f, 0.0f, 0.0f, o->Light);

                        o->LifeTime = 500;

                        o->Position[0] += (float)(Random::Rand() % 400 - 200);
                        o->Position[1] += (float)(Random::Rand() % 400 - 200);
                        o->Position[2] += (float)(Random::Rand() % 400 - 200);
                        VectorCopy(o->Position, o->StartPosition);

                        o->Rotation = Random::Rand() % 360;

                        o->Scale = (float)(Random::Rand() % 15 + 10) / 15.0f + Scale;

                        float fTemp = (float)(Random::Rand() % 10 + 5) * 0.05f;
                        o->Velocity[0] = fTemp;
                        o->Velocity[1] = fTemp;
                        o->Velocity[2] = 0.0f;
                    }
                    else if (o->SubType == 17)
                    {
                        o->TexType = BITMAP_EVENT_CLOUD;
                        o->LifeTime = 500;

                        o->Position[0] += (float)(Random::Rand() % 900 - 450);
                        o->Position[1] += (float)(Random::Rand() % 900 - 450);
                        o->Position[2] += (float)(Random::Rand() % 20 + 50);
                        VectorCopy(o->Position, o->StartPosition);

                        o->Rotation = Random::Rand() % 360;
                        o->Scale = (float)(Random::Rand() % 20 + 20) / 80.0f + Scale / 3.f;

                        float fTemp = (float)(Random::Rand() % 10 + 5) * 0.006f;
                        o->Velocity[0] = fTemp;
                        o->Velocity[1] = fTemp;
                        o->Velocity[2] = 0.0f;

                        VectorCopy(o->Light, o->TurningForce);
                        o->Light[0] = 0.f;
                        o->Light[1] = 0.f;
                        o->Light[2] = 0.f;
                    }
                    else if (o->SubType == 18)
                    {
                        o->TexType = BITMAP_CHROME + 2;

                        o->LifeTime = 160;
                        o->Light[0] = 0.f;
                        o->Light[1] = 0.f;
                        o->Light[2] = 0.f;
                        o->Gravity = (float)(Random::Rand() % 1000);

                        VectorCopy(Position, o->Position);
                        o->Position[2] += (float)(Random::Rand() % 80);
                        o->Rotation = Random::Rand() % 360;

                        o->StartPosition[0] = (Random::Rand() % 200 - 10) / 10.0f;
                        o->StartPosition[1] = (Random::Rand() % 200 - 10) / 10.0f;

                        o->Scale = (float)(Random::Rand() % 70 + 5) * 0.02f;
                        o->TurningForce[0] = float(Random::Rand() % 40 + 10) / 10000.f;
                        o->TurningForce[1] = Random::Rand() % 120 + 80;
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                    else if (o->SubType == 19)
                    {
                        o->TexType = BITMAP_CHROME + 2;

                        o->LifeTime = 60;
                        o->Light[0] = 0.f;
                        o->Light[1] = 0.f;
                        o->Light[2] = 0.f;
                        o->Gravity = (float)(Random::Rand() % 1000);

                        o->Position[0] += (float)(Random::Rand() % 500 - 250); //*Scale;
                        o->Position[1] += (float)(Random::Rand() % 500 - 250); //*Scale;
                        o->Position[2] += (float)(Random::Rand() % 20 + 20);
                        o->Rotation = Random::Rand() % 360;

                        o->StartPosition[1] = (Random::Rand() % 100) / 100.f;
                        o->StartPosition[2] = o->Position[2];

                        o->Scale = (float)(Random::Rand() % 90 + 220) * 0.02f;
                        o->TurningForce[0] = Scale + Random::Rand() % 20 / 100.f;
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                    else if (o->SubType == 20)
                    {
                        o->LifeTime = 300;
                        o->Gravity = (float)(Random::Rand() % 1000);
                        o->Alpha = 0.1f;

                        o->Position[0] += (float)(Random::Rand() % 500 - 250);
                        o->Position[1] += (float)(Random::Rand() % 500 - 250);
                        o->Position[2] += (float)(Random::Rand() % 20 - 20);

                        o->StartPosition[1] = (Random::Rand() % 100) / 100.f;
                        o->StartPosition[2] = o->Position[2];

                        o->Scale = (((float)(Random::Rand() % 20 + 180) * 0.01f) * o->Scale);
                        o->TurningForce[0] = Random::Rand() % 10 / 100.f;
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                    else if (o->SubType == 21)
                    {
                        o->LifeTime = 100;
                        o->Gravity = (float)(Random::Rand() % 1000);
                        o->Alpha = 0.6f;

                        o->Position[0] += (float)(Random::Rand() % 200 - 100);
                        o->Position[1] += (float)(Random::Rand() % 200 - 100);
                        o->Position[2] += (float)(Random::Rand() % 20 - 20);

                        o->StartPosition[1] = (Random::Rand() % 100) / 100.f;
                        o->StartPosition[2] = o->Position[2];

                        o->Scale = (((float)(Random::Rand() % 20 + 180) * 0.01f) * o->Scale);
                        o->TurningForce[0] = Random::Rand() % 10 / 100.f;
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                    else if (o->SubType == 22)
                    {
                        o->LifeTime = 80;
                        o->Gravity = (float)(Random::Rand() % 1000);
                        o->Alpha = 0.1f;

                        o->Position[0] += (float)(Random::Rand() % 20 - 10);
                        o->Position[1] += (float)(Random::Rand() % 20 - 10);
                        o->Position[2] += (float)(Random::Rand() % 20 - 20);

                        o->Scale = (((float)(Random::Rand() % 20 + 50) * 0.003f) * o->Scale);
                        Vector(0.f, 0.f, 0.f, o->TurningForce);

                        float fAngle = o->Angle[2] + Random::Rand() % 360;
                        vec3_t vAngle, vDirection;
                        Vector(0.f, 0.f, fAngle, vAngle);
                        AngleMatrix(vAngle, Matrix);
                        Vector(0.f, (Random::Rand() % 10) * 0.1f + 0.2f, 0.f, vDirection);
                        VectorRotate(vDirection, Matrix, o->Velocity);
                        o->Velocity[2] = 0;
                    }
                    else if (o->SubType == 23)
                    {
                        o->LifeTime = 80;
                        o->Gravity = (float)(Random::Rand() % 1000);
                        o->Alpha = 0.1f;

                        o->Position[0] += (float)(Random::Rand() % 6 - 3);
                        o->Position[1] += (float)(Random::Rand() % 6 - 3);
                        o->Position[2] += (float)(Random::Rand() % 6 - 3);

                        o->Scale = 0; //(((float)(Random::Rand()%20+20)*0.001f) * o->Scale);
                        Vector(0.f, 0.f, 0.f, o->TurningForce);
                        o->TurningForce[0] = ((Random::Rand() % 2 == 0) ? 1.0f : -1.0f);

                        float fAngle = o->Angle[2] + 90 + (Random::Rand() % 40) - 20;
                        vec3_t vAngle, vDirection;
                        Vector(0.f, 0.f, fAngle, vAngle);
                        AngleMatrix(vAngle, Matrix);
                        Vector(0.f, (Random::Rand() % 10) * 0.2f + 1.0f, 0.f, vDirection);
                        VectorRotate(vDirection, Matrix, o->Velocity);
                        o->Velocity[2] = 0;
                    }
                    else
                    {
                        o->LifeTime = 30;
                        o->Gravity = (float)(Random::Rand() % 1000);

                        o->Position[0] += (float)(Random::Rand() % 500 - 250); //*Scale;
                        o->Position[1] += (float)(Random::Rand() % 500 - 250); //*Scale;
                        o->Position[2] += (float)(Random::Rand() % 20 + 20);

                        o->StartPosition[1] = (Random::Rand() % 100) / 100.f;
                        o->StartPosition[2] = o->Position[2];

                        o->Scale = (float)(Random::Rand() % 20 + 180) * 0.01f;
                        o->TurningForce[0] = Scale + Random::Rand() % 30 / 100.f;
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                break;
            case BITMAP_TORCH_FIRE:
            {
                o->LifeTime = Random::Rand() % 5 + 60;
                o->Scale = (float)(Random::Rand() % 30 + 30) * 0.02f + Scale / 3.f;

                o->Position[0] += (float)(Random::Rand() % 4 - 2) * 0.25f;
                o->Position[1] += (float)(Random::Rand() % 4 - 2) * 0.25f;
                o->Position[2] += (float)(Random::Rand() % 10 - 5);

                o->Gravity = (float)(Random::Rand() % 2 + 10) * 0.5f;
            }
            break;

            case BITMAP_GHOST_CLOUD1:
            case BITMAP_GHOST_CLOUD2:
            {
                if (o->SubType == 0)
                {
                    o->LifeTime = 500;
                    o->Position[0] += (float)(Random::Rand() % 400 - 200);

                    o->Position[1] += (float)(Random::Rand() % 400 - 200);
                    o->Position[2] += (float)(Random::Rand() % 400 - 200);
                    VectorCopy(o->Position, o->StartPosition);
                    o->Scale = (float)(Random::Rand() % 15 + 15) / 30.0f + Scale;
                    float fTemp = (float)(Random::Rand() % 10 + 5) * 0.08f;
                    o->Velocity[0] = fTemp;
                    o->Velocity[1] = fTemp;
                    o->Velocity[2] = 0.0f;

                    // o->Rotation = Random::Rand()%360;

                    VectorCopy(o->Light, o->TurningForce);
                    o->Light[0] = 0.f;
                    o->Light[1] = 0.f;
                    o->Light[2] = 0.f;
                }
            }
            break;
            case BITMAP_LIGHT:
                if (0 == o->SubType || 8 == o->SubType)
                {
                    o->LifeTime = Random::Rand() % 10 + 10;
                    o->Gravity = Random::Rand() % 10 + 10.f;
                    o->Scale = (Random::Rand() % 50 + 50.f) / 100.f * Scale;
                }
                else if (o->SubType == 9)
                {
                    o->LifeTime = 40 * o->Scale;
                }
                else if (o->SubType == 7)
                {
                    o->LifeTime = Random::Rand() % 10 + 30;
                    o->Gravity = Random::Rand() % 10 + 10.f;
                    o->Scale = (Random::Rand() % 15 + 30.f) / 100.f * Scale;
                }
                else if (6 == o->SubType)
                {
                    o->LifeTime = Random::Rand() % 10 + 10;
                    o->Gravity = Random::Rand() % 10 + 10.f;
                    o->Scale = (Random::Rand() % 50 + 50.f) / 100.f * Scale;
                }
                else if (1 == o->SubType)
                {
                    o->LifeTime = 50;
                }
                else if (2 == o->SubType)
                {
                    o->LifeTime = Random::Rand() % 10 + 10;
                    o->Gravity = Random::Rand() % 10 + 10.f;
                    o->Scale = (Random::Rand() % 50 + 50.f) / 100.f * Scale;
                }
                else if (3 == o->SubType)
                {
                    o->LifeTime = 10;
                }
                else if (o->SubType == 4)
                {
                    o->LifeTime = 10;
                    o->Gravity = 0.f;
                    o->Rotation = Scale;
                    o->Scale = 2.f;
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = 50;
                }
                else if (o->SubType == 6)
                {
                    o->LifeTime = 2;
                }
                else if (o->SubType == 10)
                {
                    o->LifeTime = 100;
                    o->Scale = Scale + (Random::Rand() % 10) * 0.02f;
                }
                else if (o->SubType == 11)
                {
                    o->LifeTime = Random::Rand() % 10 + 130;
                    o->Gravity = Random::Rand() % 2 + 2.f;
                    o->Scale = (Random::Rand() % 20 + 20.f) / 100.f * Scale;
                }
                else if (o->SubType == 12)
                {
                    o->LifeTime = Random::Rand() % 10 + 100;
                    o->Gravity = Random::Rand() % 2 + 2.f;
                    o->Scale = (Random::Rand() % 20 + 20.f) / 100.f * Scale;
                }
                else if (o->SubType == 13)
                {
                    o->LifeTime = Random::Rand() % 10 + 100;
                    o->Gravity = Random::Rand() % 2 + 2.f;
                    o->Scale = (Random::Rand() % 20 + 20.f) / 100.f * Scale;
                }
                else if (o->SubType == 14)
                {
                    o->LifeTime = 50;
                    o->Scale = Scale + (Random::Rand() % 10) * 0.02f;
                }
                else if (o->SubType == 15)
                {
                    o->LifeTime = Random::Rand() % 10 + 100;
                    o->Gravity = Random::Rand() % 3 + 2.f;
                    o->Scale = (Random::Rand() % 20 + 20.f) / 100.f * Scale;
                    VectorCopy(Position, o->StartPosition);
                    o->StartPosition[2] = 0;
                    VectorCopy(Light, o->TurningForce);
                    o->Alpha = 0;
                }
                break;
            case BITMAP_POUNDING_BALL:
                if (o->SubType == 0)
                {
                    o->LifeTime = 24;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 128 + 128) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    Vector(0.5f, 0.5f, 0.5f, o->Light);
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 15;
                    Vector(0.f, -(float)(Random::Rand() % 16 + 32) * 0.1f, 0.f, o->Velocity);
                    o->Scale = (float)(Random::Rand() % 128 + 128) * 0.01f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    Vector(0.5f, 0.5f, 0.5f, o->Light);
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 20;
                    // Vector(0.f,-(float)(Random::Rand()%16+32)*0.1f,0.f,o->Velocity);
                    o->Scale = (float)(Random::Rand() % 128 + 80) * 0.009f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = 0.0f;
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    Vector(0.5f, 0.5f, 0.5f, o->Light);
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = Random::Rand() % 5 + 47;
                    o->Scale = (float)(Random::Rand() % 72 + 72) * 0.01f * Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (float)(Random::Rand() % 24 + 64) * 0.1f;
                    o->Alpha = 0;
                    VectorCopy(Light, o->TurningForce);
                    Vector(0, 0, 0, o->Light);
                }
                break;
            case BITMAP_ADV_SMOKE:
                o->LifeTime = 20 + Random::Rand() % 5;
                o->Rotation = 0.f;
                if (o->SubType == 0)
                {
                    o->Scale = 0.5f + (float)(Random::Rand() % 10) * 0.02f;
                    o->Velocity[0] = (float)(Random::Rand() % 10 + 5) * 0.4f;
                    o->Velocity[1] = (float)(Random::Rand() % 10 - 5) * 0.4f;
                    o->Velocity[2] = (float)(Random::Rand() % 10 + 5) * 0.2f;
                }
                else if (o->SubType == 2)
                {
                    o->Scale = Scale * 0.5f + (float)(Random::Rand() % 10) * 0.02f;
                    o->Velocity[0] = (float)(Random::Rand() % 10 + 5) * 0.4f;
                    o->Velocity[1] = (float)(Random::Rand() % 10 - 5) * 0.4f;
                    o->Velocity[2] = (float)(Random::Rand() % 10 + 5) * 0.2f;
                }
                else if (o->SubType == 3)
                {
                    o->Scale = Scale * 0.5f + (float)(Random::Rand() % 10) * 0.02f;
                    o->Alpha = 0.5f;
                    o->Velocity[0] = 0;
                    o->Velocity[1] = (float)(Random::Rand() % 10 - 5) * 0.4f;
                    o->Velocity[2] = 0;
                }
                else
                {
                    o->Scale = 1.f + (float)(Random::Rand() % 10) * 0.1f;
                    o->Velocity[0] = (float)(Random::Rand() % 10 + 5) * 0.2f;
                    o->Velocity[1] = (float)(Random::Rand() % 10 - 5) * 0.2f;
                    o->Velocity[2] = (float)(Random::Rand() % 10 + 5) * 0.1f;
                }
                break;
            case BITMAP_ADV_SMOKE + 1:
                o->LifeTime = 25 + Random::Rand() % 5;
                o->Rotation = (float)(Random::Rand() % 360);
                o->Scale = 0.5f;
                if (o->SubType == 1)
                {
                    o->Scale *= Scale;
                }
                o->Velocity[0] = (float)(Random::Rand() % 10 + 5) * 0.4f;
                o->Velocity[1] = 0.f;
                o->Velocity[2] = (float)(Random::Rand() % 10 + 5) * 0.2f;

            case BITMAP_TRUE_FIRE:
            case BITMAP_TRUE_BLUE:
                if (o->SubType == 7)
                {
                    o->Scale = Scale + (float)(Random::Rand() % 30) / 100.f;
                    o->LifeTime = 15;
                    o->Position[0] += (float)(Random::Rand() % 10) / 10.f - 0.5f;
                    o->Position[1] += (float)(Random::Rand() % 10) / 10.f - 0.5f;
                    o->Position[2] += (float)(Random::Rand() % 10) / 10.f - 0.5f;
                }
                else if (o->SubType == 5)
                    o->LifeTime = 20;
                else if (o->SubType == 6)
                    o->LifeTime = 32;
                else if (o->SubType == 8)
                {
                    o->LifeTime = 15;
                }
                else if (o->SubType == 9)
                {
                    o->LifeTime = 20;
                }
                else
                {
                    o->LifeTime = 24;
                }

                if (o->SubType == 8 || o->SubType == 9)
                {
                    o->Velocity[0] = (float)(Random::Rand() % 4 - 2) * 0.4f;
                    o->Velocity[1] = 0.f;
                    o->Velocity[2] = (float)(Random::Rand() % 4 + 2) * 0.2f;
                }
                else
                {
                    o->Velocity[0] = (float)(Random::Rand() % 10 - 5) * 0.4f;
                    o->Velocity[1] = 0.f;
                    o->Velocity[2] = (float)(Random::Rand() % 10 + 5) * 0.2f;
                }

                VectorCopy(o->Position, o->StartPosition);
                break;

            case BITMAP_HOLE:
                o->LifeTime = 30;
                o->Rotation = (float)(Random::Rand() % 360);
                Vector(0.1f, 0.1f, 0.1f, o->Light);
                break;
            case BITMAP_WATERFALL_1:
                o->LifeTime = 30;
                o->Rotation = (float)(Random::Rand() % 360);
                o->Velocity[2] = (float)(-(Random::Rand() % 5 + 7));

                Vector(0.2f, 0.2f, 0.2f, o->Light);

                if (o->SubType == 0)
                {
                    o->Scale = 1.6f;
                }
                else if (o->SubType == 1)
                {
                    o->Scale = (float)(Random::Rand() % 20 + 80) * 0.01f;
                    o->TexType = BITMAP_CLOUD + 2;
                }
                else if (o->SubType == 2)
                {
                    o->Scale = 1.6f + Scale;
                }
                break;

            case BITMAP_WATERFALL_5:
                if (o->SubType == 0)
                {
                    o->LifeTime = 30;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = 1.6f;
                    o->Velocity[2] = (float)(-(Random::Rand() % 5 + 7));

                    Vector(0.2f, 0.2f, 0.2f, o->Light);
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 20;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = 1.f;
                    o->Position[2] += 50.f;
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 20;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = 0.5f;
                    o->Position[2] += 50.f;
                    o->Velocity[2] = (float)((Random::Rand() % 5 + 10));
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = 20;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = 1.6f;
                    o->Velocity[2] = (float)(-(Random::Rand() % 5 + 7));
                }
                else if (o->SubType == 4)
                {
                    o->LifeTime = 6;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 4.f + o->Angle[0] * 1.2f;
                    o->Scale = Scale + (float)(Random::Rand() % 6) * 0.20f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    VectorCopy(o->Position, o->StartPosition);
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = 30;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = 1.6f * Scale;
                    o->Velocity[2] = (float)(-(Random::Rand() % 5 + 10));

                    Vector(0.2f, 0.2f, 0.2f, o->Light);
                }
                else if (o->SubType == 6)
                {
                    o->LifeTime = 30;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = Scale + 0.6f;
                    o->Velocity[2] = -(Random::Rand() % 5 + 12);

                    Vector(0.2f, 0.2f, 0.2f, o->Light);
                }
                else if (o->SubType == 7)
                {
                    o->TexType = (Random::Rand() % 2 == 0) ? BITMAP_WATERFALL_4 : BITMAP_WATERFALL_5;
                    o->LifeTime = 30;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = (float)(Random::Rand() % 50) * 0.05f + Scale;
                    o->Velocity[0] = -(Random::Rand() % 2 + 1);
                    o->Velocity[1] = -(Random::Rand() % 2 + 3);
                    o->Velocity[2] = (Random::Rand() % 3 + 3);
                }
                else if (o->SubType == 8)
                {
                    o->LifeTime = 30;
                    o->Velocity[2] = Random::Rand() % 3 + 1;
                    o->Scale = (Random::Rand() % 5 + 5) * 0.05f + Scale;
                }
                else if (o->SubType == 9)
                {
                    o->LifeTime = 30;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = 0.6f + Scale;
                    o->Velocity[2] = (float)(-(Random::Rand() % 5 + 7));

                    Vector(0.2f, 0.2f, 0.2f, o->Light);
                }
                break;

            case BITMAP_PLUS:
                o->LifeTime = 20;
                o->Scale = Scale;
                o->Position[0] += Random::Rand() % 30 - 15.f;
                o->Position[1] += Random::Rand() % 30 - 15.f;
                o->Position[2] += 240.f;
                break;

            case BITMAP_WATERFALL_2:
                o->LifeTime = 30;
                o->Rotation = (float)(Random::Rand() % 360);

                if (o->SubType == 2)
                {
                    o->LifeTime = 40;
                    o->Scale = (Random::Rand() % 6 + 6) * 0.1f + Scale;
                }
                else if (o->SubType == 6)
                {
                    o->LifeTime = Random::Rand() % 50 + 20;
                    o->Gravity = (float)(Random::Rand() % 20 + 10);
                    o->Scale *= 0.2f;
                    VectorCopy(o->Position, o->StartPosition);
                }
                else
                    o->Scale = (Random::Rand() % 6 + 6) * 0.1f;

                o->Velocity[2] = (float)(-(Random::Rand() % 3 + 3));

                if (SceneFlag == CHARACTER_SCENE)
                {
                    Vector(0.25f, 0.25f, 0.25f, o->Light);
                }
                else
                {
                    Vector(0.4f, 0.4f, 0.4f, o->Light);
                }

                o->Position[0] += Random::Rand() % 20 - 10.f;
                o->Position[1] += Random::Rand() % 20 - 10.f;
                o->Position[2] += Random::Rand() % 40 - 20.f;

                if (o->SubType == 1)
                {
                    Vector(0.0f, 0.4f, 0.4f, o->Light);
                    o->LifeTime = 50;
                    o->Velocity[2] = (float)(-(Random::Rand() % 3 + 3));
                }
                if (o->SubType == 3)
                {
                    o->TexType = BITMAP_LIGHT + 2;
                    VectorCopy(Light, o->Light);
                    o->LifeTime = 12;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = (Random::Rand() % 3 + 3) * 0.18f;
                    o->Velocity[2] = 2.0f;

                    o->Position[0] += Random::Rand() % 20 - 10.f;
                    o->Position[1] += Random::Rand() % 20 - 10.f;
                    o->Position[2] += Random::Rand() % 40 - 20.f;
                }
                if (o->SubType == 4)
                {
                    o->LifeTime = 70;
                    o->Scale = (Random::Rand() % 6 + 6) * 0.1f + Scale;
                }
                if (o->SubType == 5)
                {
                    o->LifeTime = 40;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = (Random::Rand() % 2 + 2);
                    o->Scale = (Random::Rand() % 6 + 6) * 0.1f + Scale;
                    o->Velocity[0] = -(Random::Rand() % 2 + 2);
                    o->Velocity[1] = -(Random::Rand() % 2 + 2);
                    o->Velocity[2] = (Random::Rand() % 2 + 1);
                    o->Position[0] += Random::Rand() % 60 - 30.f;
                    o->Position[1] += Random::Rand() % 60 - 30.f;
                    o->Position[2] += Random::Rand() % 10;
                    break;
                }
                if (o->SubType == 11)
                {
                    o->LifeTime = 30;
                    o->Velocity[2] = Random::Rand() % 5 + 5;
                    o->Scale = (Random::Rand() % 10 + 10) * 0.05f * Scale;
                }
                break;
            case BITMAP_WATERFALL_3:
            case BITMAP_WATERFALL_4:
                if (o->SubType == 0)
                {
                    o->LifeTime = 20;
                    o->Velocity[2] = (float)(Random::Rand() % 5 + 2);
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 10;
                    o->Velocity[2] = (float)(Random::Rand() % 2 + 2);
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 6;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 4.f + o->Angle[0] * 1.2f;
                    o->Scale = Scale + (float)(Random::Rand() % 6) * 0.10f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    VectorCopy(o->Position, o->StartPosition);
                    break;
                }
                else if (o->SubType == 3)
                {
                    o->LifeTime = 60;
                    o->Velocity[2] = -1.0f;
                    o->Scale *= (Random::Rand() % 10 + 15) * 0.02f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += Random::Rand() % 40 - 20.f;
                    o->Position[2] += Random::Rand() % 25 - 10.f;
                    break;
                }
                else if (o->SubType == 12)
                {
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->LifeTime = (Random::Rand() % 2 - 1) + 5;
                    float fIntervalScale = Scale * 0.3f;
                    o->Scale += ((float((Random::Rand() % 20) - 10) / 2.0f) * ((fIntervalScale / 2.f)));
                    o->Position[0] += (float)(Random::Rand() % 20) - 10.f;
                    o->Position[1] += (float)(Random::Rand() % 20) - 10.f;
                    o->Position[2] += (float)(Random::Rand() % 20) - 10.f;

                    break;
                }
#ifdef ASG_ADD_MAP_KARUTAN
                else if (o->SubType == 16)
                {
                    o->LifeTime = 30;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = 0.6f + Scale;
                    o->Velocity[2] = (float)(Random::Rand() % 3 + 5);
                    break;
                }
#endif	// ASG_ADD_KARURAN

                o->Rotation = (float)(Random::Rand() % 360);
                o->Scale = (Random::Rand() % 10 + 10) * 0.02f;

                if (o->SubType == 4)
                {
                    o->LifeTime = 20;
                    o->Velocity[2] = Random::Rand() % 5 + 2;
                    o->Scale = (Random::Rand() % 10 + 10) * 0.02f + Scale;
                }
                else if (o->SubType == 5 || o->SubType == 6)
                {
                    o->LifeTime = 20;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 2.f;
                    o->Scale = (Random::Rand() % 10 + 10) * 0.02f + Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += Random::Rand() % 40 - 20.f;
                    o->Position[1] += Random::Rand() % 40 - 20.f;
                    o->Position[2] -= 50.f;
                    break;
                }
                else if (o->SubType == 7)
                {
                    o->LifeTime = 60;
                    o->Velocity[2] = (Random::Rand() % 4) * 0.1f + 0.8f;
                    o->Scale *= (Random::Rand() % 10 + 15) * 0.02f;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += Random::Rand() % 18 - 9.f;
                    o->Position[2] += Random::Rand() % 18 - 9.f;
                    break;
                }
                else if (o->SubType == 8)
                {
                    o->LifeTime = 30;
                    o->Velocity[2] = Random::Rand() % 5 + 5;
                    o->Scale = (Random::Rand() % 10 + 10) * 0.05f;
                }
                else if (o->SubType == 9)
                {
                    o->LifeTime = 30;
                    o->Velocity[2] = Random::Rand() % 5 + 2;
                    o->Scale = (Random::Rand() % 5 + 5) * 0.05f + Scale;
                }
                else if (o->SubType == 10)
                {
                    o->LifeTime = 20;
                    o->Gravity = ((Random::Rand() % 200) / 100.f) + 2.f;
                    o->Scale = (Random::Rand() % 10 + 10) * 0.02f + Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Velocity[0] = -(Random::Rand() % 2 + 1);
                    o->Velocity[1] = -(Random::Rand() % 2 + 2);
                }
                else if (o->SubType == 11)
                {
                    o->LifeTime = 20;
                    o->Scale = Scale + (Random::Rand() % 10 - 5) * 0.05f;
                    o->Rotation = (float)(Random::Rand() % 360);

                    vec3_t vAngle, vPos, vPos2;
                    Vector(0.f, 5.f, 0.f, vPos);
                    float fAngle = o->Angle[2] + (float)(Random::Rand() % 90 - 45) + 150;
                    Vector(0.f, 0.f, fAngle, vAngle);
                    AngleMatrix(vAngle, Matrix);
                    VectorRotate(vPos, Matrix, vPos2);
                    VectorCopy(vPos2, o->Velocity);

                    break;
                }
                else if (o->SubType == 13)
                {
                    o->LifeTime = 30;
                    o->Scale = Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Gravity = 2.5f + (float)(Random::Rand() % 10) * 0.1f;
                    break;
                }
                else if (o->SubType == 14)
                {
                    o->LifeTime = 30;
                    o->Velocity[2] = Random::Rand() % 5 + 5;
                    o->Scale = (Random::Rand() % 10 + 10) * 0.05f * Scale;
                }
                else if (o->SubType == 15)
                {
                    o->LifeTime = 20;
                    o->Gravity = ((Random::Rand() % 100) / 100.f) * 2.f;
                    o->Scale = (Random::Rand() % 10 + 10) * 0.02f + Scale;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Position[0] += Random::Rand() % 40 - 20.f;
                    o->Position[1] += Random::Rand() % 40 - 20.f;
                    o->Position[2] -= 50.f;
                    break;
                }
                o->Position[0] += Random::Rand() % 40 - 20.f;
                o->Position[1] += Random::Rand() % 40 - 20.f;
                o->Position[2] += Random::Rand() % 20 - 10.f;
                break;
            case BITMAP_SHOCK_WAVE:
                if (o->SubType == 3)
                {
                    o->LifeTime = 7;
                }
                else if (o->SubType == 0)
                {
                    o->LifeTime = 7;
                    o->Scale = Scale;
                    VectorCopy(Light, o->Light);
                }
                if (o->SubType == 4)
                {
                    o->Alpha = 1.0f;
                    o->LifeTime = 7;
                    o->Scale = Scale;
                    o->Gravity = 6.f;
                    VectorCopy(Light, o->Light);
                }
                break;
            case BITMAP_GM_AURORA:
                o->LifeTime = 20;
                break;
            case BITMAP_CURSEDTEMPLE_EFFECT_MASKER:
            {
                o->LifeTime = 30;
            }
            break;
            case BITMAP_RAKLION_CLOUDS:
            {
                o->Alpha = 1.f;
                o->LifeTime = 32;
                o->Rotation = (float)(Random::Rand() % 360);
            }
            break;
            case BITMAP_CHROME2:
            {
                o->LifeTime = Random::Rand() % 5 + 5;
                o->Rotation = Random::Rand() % 360;
                // 					o->Gravity  = Random::Rand()%3+2.f;
                // 					o->Scale    = (Random::Rand()%20+20.f)/100.f*Scale;
                VectorCopy(Position, o->StartPosition);
                o->Scale *= 1.0f + (Random::Rand() % 10) * 0.03f;
                // 					o->StartPosition[2] = 0;
                // 					VectorCopy(Light, o->TurningForce);
                // 					o->Alpha = 0;
            }
            break;
            case BITMAP_AG_ADDITION_EFFECT:
            {
                float _Scale = o->Scale;
                if (o->SubType == 0)
                {
                    o->LifeTime = 33 + Random::Rand() % 5;
                    o->Rotation = (float)(Random::Rand() % 90) + 270;
                    _Scale = (Random::Rand() % 20 + 20.0f) / 50.0f * 0.5f;
                }
                else if (o->SubType == 1)
                {
                    o->LifeTime = 27 + Random::Rand() % 5;
                    o->Rotation = (float)(Random::Rand() % 90);
                    _Scale = (Random::Rand() % 20 + 20.0f) / 50.0f * 1.5f;
                }
                else if (o->SubType == 2)
                {
                    o->LifeTime = 38 + Random::Rand() % 5;
                    o->Rotation = (float)(Random::Rand() % 90) + 135;
                    _Scale = (Random::Rand() % 20 + 20.0f) / 50.0f * 1.0f;
                }
                o->Scale = _Scale;
                o->Gravity = (float)(Random::Rand() % 16 + 12) * 0.1f;
                o->Alpha = 0;
                Vector(1.0f, 0.0f, 0.6f, Light);
                VectorCopy(Light, o->TurningForce);
                Vector(0, 0, 0, o->Light);
            }
            break;
            case BITMAP_SBUMB:
            {
                o->LifeTime = 4;
                o->Scale = Scale;
            }
            break;
            case BITMAP_DAMAGE1:
            {
                o->LifeTime = 5;
                o->Scale = Scale;
            }
            break;
            case BITMAP_SWORD_EFFECT_MONO:
            {
                o->LifeTime = 20;
                o->Scale = Scale;
            }
            break;
            case BITMAP_DAMAGE2:
            {
                o->LifeTime = 15;
                o->Scale = Scale * 0.9f + (Random::Rand() % 2 + 2) * 0.1f;
                o->Position[2] += 80.0f + Random::Rand() % 20;
            }
            break;
            }
            return i;
        }
    }
    return false;
}

void MoveParticles()
{
    // A particle its last move left below zero life is drawn so once, then counts from zero.
    for (int i = 0; i < MAX_PARTICLES; ++i)
    {
        if (Particles[i].Live && Particles[i].LifeTime < 0)
            Particles[i].LifeTime = 0;
    }

    if (g_pOption && !g_pOption->GetRenderAllEffects())
    {
        return;
    }

    for (int i = 0; i < 2; ++i)
    {
        g_vParticleWindVelo[i] += (Random::Rand() % 2001 - 1000) * (0.001f * 0.6f);
        g_vParticleWindVelo[i] = std::max<float>(-.6f, std::min<float>(g_vParticleWindVelo[i], .6f));
        g_vParticleWindVelo[i] *= FPS_ANIMATION_FACTOR;
    }

    for (int i = 0; i < 2; ++i)
    {
        g_vParticleWind[i] += g_vParticleWindVelo[i];
        g_vParticleWind[i] = std::max<float>(-1.7f, std::min<float>(g_vParticleWind[i], 1.7f));
        g_vParticleWind[i] *= FPS_ANIMATION_FACTOR;
    }

    int count = 0;

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        PARTICLE* o = &Particles[i];

        if (o->Live && Render::Effects::PreviewSlots::Moves(Render::Effects::PreviewSlots::List::Particle, i))
        {
            const Render::Effects::PreviewSlots::MoveSoundScope previewSound(
                Render::Effects::PreviewSlots::List::Particle, i);
            count++;
            o->LifeTime -= FPS_ANIMATION_FACTOR;
            if (o->LifeTime <= 0)
            {
                o->Live = false;
            }

            vec3_t Position;
            vec3_t TargetPosition;
            vec3_t Light;
            float Luminosity = 0.0f;
            float Height;
            float Matrix[3][4];

            if (o->bEnableMove)
            {
                MovePosition(o->Position, o->Angle, o->Velocity);
            }

            switch (o->Type)
            {
            case BITMAP_EFFECT:
                if (o->LifeTime >= 10)
                {
                    if (o->SubType == 2)
                    {
                        o->Light[0] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    }
                    else
                    {
                        o->Light[0] *= powf(1.16f, FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.16f, FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.16f, FPS_ANIMATION_FACTOR);
                    }
                }
                else
                {
                    if (o->SubType == 2)
                    {
                        o->Light[0] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    }
                    else
                    {
                        o->Light[0] *= powf(1.0f / (1.16f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.16f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.16f), FPS_ANIMATION_FACTOR);
                    }
                }
                o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                break;
            case BITMAP_FLOWER01:
            case BITMAP_FLOWER01 + 1:
            case BITMAP_FLOWER01 + 2:
                if (o->Frame == 0)
                {
                    if (o->SubType == 0)
                    {
                        o->Velocity[0] += ((float)(Random::Rand() % 32 - 16) * 0.1f) * FPS_ANIMATION_FACTOR;
                        o->Velocity[1] += ((float)(Random::Rand() % 32 - 16) * 0.1f) * FPS_ANIMATION_FACTOR;
                        o->Velocity[2] += ((float)(Random::Rand() % 32 - 16) * 0.1f) * FPS_ANIMATION_FACTOR;
                    }
                    else if (o->SubType == 1)
                    {
                        o->Velocity[0] += ((float)(Random::Rand() % 8 - 4) * 0.05f) * FPS_ANIMATION_FACTOR;
                        o->Velocity[1] += ((float)(Random::Rand() % 8 - 4) * 0.05f) * FPS_ANIMATION_FACTOR;
                        o->Velocity[2] -= ((float)(Random::Rand() % 8) * 0.05f) * FPS_ANIMATION_FACTOR;
                    }
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                }
                Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                if (o->Position[2] < Height)
                {
                    o->Position[2] = Height;
                    Vector(0.f, 0.f, 0.f, o->Velocity);
                    o->Frame = 1;
                }
                o->Rotation += (Random::Rand() % 16) * FPS_ANIMATION_FACTOR;
                break;
            case BITMAP_FLARE_BLUE:
                if (o->SubType == 0)
                {
                    o->Scale = 0.2f;//sin( WorldTime*0.001f )*0.2f+0.35f;

                    o->Velocity[2] += (0.4f) * FPS_ANIMATION_FACTOR;
                    o->Velocity[2] = std::min<float>(8.f * FPS_ANIMATION_FACTOR, o->Velocity[2]);

                    if (o->LifeTime < 5)
                    {
                        o->Light[0] *= 0.98f + (0.02f * 1 - FPS_ANIMATION_FACTOR);
                        o->Light[1] *= 0.98f + (0.02f * 1 - FPS_ANIMATION_FACTOR);
                        o->Light[2] *= 0.98f + (0.02f * 1 - FPS_ANIMATION_FACTOR);
                    }
                }
                else if (o->SubType == 1)
                {
                    o->Light[0] *= 0.99f + (0.01f * 1 - FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Scale += 1.5f * FPS_ANIMATION_FACTOR;
                }
                break;
            case BITMAP_FLARE + 1:
                if (o->SubType == 0)
                {
                    float count = (o->Velocity[0] + o->LifeTime) * 0.05f;
                    o->Position[0] = o->StartPosition[0] + sinf(count) * (105.f + o->Scale * -250);
                    o->Position[1] = o->StartPosition[1] - cosf(count) * (105.f + o->Scale * -250);
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;

                    o->Scale -= 0.0008f * FPS_ANIMATION_FACTOR;
                }
                break;
            case BITMAP_BLUE_BLUR:
                switch (o->SubType)
                {
                case 1:
                case 0:
                    Luminosity = (float)(o->LifeTime) / 20.f;
                    Vector(Luminosity * 1.f, Luminosity * 1.f, Luminosity * 1.f, o->Light);
                    if (o->SubType == 1)
                    {
                        o->Scale += FPS_ANIMATION_FACTOR * 0.19f;
                        o->Position[2] += (5.00f) * FPS_ANIMATION_FACTOR;
                    }
                    else
                        o->Scale += FPS_ANIMATION_FACTOR * 0.05f;

                    break;
                }
                break;
            case BITMAP_LIGHT + 2:
                if (o->SubType == 3)
                {
                    o->Gravity += 0.2f * FPS_ANIMATION_FACTOR;

                    //o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.03f * FPS_ANIMATION_FACTOR;

                    if (o->Scale < 0 || !o->Target->Live)
                        o->Live = false;
                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->StartPosition, o->Position);
                }
                else if (o->SubType == 5)
                {
                    o->TurningForce[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;

                    o->Position[0] += (o->TurningForce[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->TurningForce[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (o->TurningForce[2]) * FPS_ANIMATION_FACTOR;

                    o->Angle[0] += (0.5f * o->LifeTime) * FPS_ANIMATION_FACTOR;
                    o->Angle[1] += (0.5f * o->LifeTime) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.04f;
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    if (o->LifeTime < 20)
                    {
                        o->TurningForce[0] *= powf(0.6f, FPS_ANIMATION_FACTOR);
                        o->TurningForce[1] *= powf(0.6f, FPS_ANIMATION_FACTOR);
                    }
                    Vector(o->Alpha * 1.0f, o->Alpha * 0.0f, o->Alpha * 0.6f, o->Light);

                    if (o->Alpha < 0 || !o->Target->Live)
                        o->Live = false;
                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->StartPosition, o->Position);
                    o->Velocity[0] += (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Velocity[1] += (0.05f) * FPS_ANIMATION_FACTOR;

                    o->Rotation += (1.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 6)
                {
                    o->TurningForce[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;

                    o->Position[0] += (o->TurningForce[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->TurningForce[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (o->TurningForce[2]) * FPS_ANIMATION_FACTOR;

                    o->Angle[0] += (0.5f * o->LifeTime) * FPS_ANIMATION_FACTOR;
                    o->Angle[1] += (0.5f * o->LifeTime) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.04f;
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    if (o->LifeTime < 20)
                    {
                        o->TurningForce[0] *= powf(0.6f, FPS_ANIMATION_FACTOR);
                        o->TurningForce[1] *= powf(0.6f, FPS_ANIMATION_FACTOR);
                    }
                    Vector(o->Alpha * 1.0f, o->Alpha * 1.0f, o->Alpha * 1.0f, o->Light);

                    if (o->Alpha < 0)
                    {
                        o->Live = false;
                    }

                    o->Velocity[0] += (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Velocity[1] += (0.05f) * FPS_ANIMATION_FACTOR;

                    o->Rotation += (2.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 7)
                {
                    o->TurningForce[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;

                    o->Position[0] += (o->TurningForce[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->TurningForce[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (o->TurningForce[2]) * FPS_ANIMATION_FACTOR;

                    o->Angle[0] += (0.5f * o->LifeTime) * FPS_ANIMATION_FACTOR;
                    o->Angle[1] += (0.5f * o->LifeTime) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.04f;
                    o->TexType = BITMAP_LIGHT;
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    if (o->LifeTime < 20)
                    {
                        o->TurningForce[0] *= powf(0.6f, FPS_ANIMATION_FACTOR);
                        o->TurningForce[1] *= powf(0.6f, FPS_ANIMATION_FACTOR);
                    }
                    Vector(o->Alpha * o->Light[0], o->Alpha * o->Light[1], o->Alpha * o->Light[2], o->Light);

                    if (o->Alpha < 0)
                    {
                        o->Live = false;
                    }

                    o->Velocity[0] += (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Velocity[1] += (0.05f) * FPS_ANIMATION_FACTOR;

                    o->Rotation += (2.0f) * FPS_ANIMATION_FACTOR;

                    Luminosity = (float)(o->LifeTime) / 8.f * 0.02f;
                    o->Light[0] += (Luminosity) * FPS_ANIMATION_FACTOR;
                    o->Light[1] += (Luminosity) * FPS_ANIMATION_FACTOR;
                    o->Light[2] += (Luminosity) * FPS_ANIMATION_FACTOR;
                }
                else
                {
                    Luminosity = (float)(o->LifeTime) / 8.f * 0.02f;
                    o->Light[0] += (Luminosity) * FPS_ANIMATION_FACTOR;
                    o->Light[1] += (Luminosity) * FPS_ANIMATION_FACTOR;
                    o->Light[2] += (Luminosity) * FPS_ANIMATION_FACTOR;
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.1f * FPS_ANIMATION_FACTOR;
                }
                break;
            case BITMAP_GM_AURORA:
            {
                Luminosity = (float)(o->LifeTime) / 8.f * 0.04f;
                o->Light[0] -= (Luminosity) * FPS_ANIMATION_FACTOR;
                o->Light[1] -= (Luminosity) * FPS_ANIMATION_FACTOR;
                o->Light[2] -= (Luminosity) * FPS_ANIMATION_FACTOR;
            }
            break;
            case BITMAP_MAGIC + 1:
            {
                o->Light[0] *= powf(0.9f, FPS_ANIMATION_FACTOR);
                o->Light[1] *= powf(0.9f, FPS_ANIMATION_FACTOR);
                o->Light[2] *= powf(0.9f, FPS_ANIMATION_FACTOR);
                o->Scale += FPS_ANIMATION_FACTOR * 0.1f;
            }
            break;
            case BITMAP_BUBBLE:
                switch (o->SubType)
                {
                case 0:
                    o->Frame += REFERENCE_FRAME_STEP;
                    o->Position[0] += (float)(Random::Rand() % 20 - 10) * 2.5f * o->Scale * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (float)(Random::Rand() % 20 - 10) * 2.5f * o->Scale * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (float)(Random::Rand() % 20 + 10) * 2.5f * o->Scale * FPS_ANIMATION_FACTOR;
                    break;

                case 1:
                    o->Frame += REFERENCE_FRAME_STEP;
                    o->Position[0] += (float)(Random::Rand() % 30 - 15) * 1.f * o->Scale * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (float)(Random::Rand() % 30 - 15) * 1.f * o->Scale * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (float)(Random::Rand() % 20 + 10) * 0.3f * o->Scale * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.002f;
                    break;

                case 2:
                    o->Position[2] += (float)(Random::Rand() % 20 + 10) * 0.3f * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.005f;
                    break;

                case 3:
                    o->Frame += REFERENCE_FRAME_STEP;
                    o->Position[0] += (float)(Random::Rand() % 20 - 10) * 2.5f * o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (float)(Random::Rand() % 20 - 10) * 2.5f * o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (float)(Random::Rand() % 20 + 10) * 2.5f * o->Gravity * FPS_ANIMATION_FACTOR;
                    break;
                case 4:
                    o->Position[2] += (float)(Random::Rand() % 20 + 10) * 0.3f * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.005f;
                    if (o->Position[2] > 350)
                    {
                        o->Position[2] = 350;
                        o->LifeTime = 0;
                    }
                    break;
                case 5:
                    o->Frame += REFERENCE_FRAME_STEP;
                    o->Position[0] += (float)(Random::Rand() % 20 - 10) * 2.5f * o->Scale * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (float)(Random::Rand() % 20 - 10) * 2.5f * o->Scale * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (float)(Random::Rand() % 20 + 10) * 2.5f * o->Scale * FPS_ANIMATION_FACTOR;
                    if (o->Position[2] > 550)
                        o->Live = false;
                    break;
                }
                break;

            case BITMAP_EXPLOTION_MONO:
            case BITMAP_EXPLOTION:
                o->Frame = (20 - o->LifeTime) / 2;
                if (o->SubType == 2)
                {
                    float Life = 0;
                    if (o->LifeTime > 10)
                        Life = (o->LifeTime - 10) * FPS_ANIMATION_FACTOR;
                    else
                        Life = 1;
                    o->Frame = (20 - Life) / 2;
                    vec3_t  p, Angle;
                    if ((int)o->LifeTime == 20)
                    {
                        o->LifeTime = 19.9f;
                        for (int j = 0; j < 18; j++)
                        {
                            Vector(0.f, 200.f, 0.f, p);
                            Vector(0.f, 0.f, j * 20.f, Angle);
                            AngleMatrix(Angle, Matrix);
                            VectorRotate(p, Matrix, Position);
                            VectorAdd(Position, o->Position, Position);
                            Vector(1.f, 1.0f, 1.0f, Light);
                            CreateParticle(BITMAP_SMOKE, Position, o->Angle, Light, 35, 2.5f);

                            Vector(1.f, 1.f, 1.f, Light);
                            CreateParticle(BITMAP_EXPLOTION, Position, o->Angle, Light, 1);
                            //							Vector(0.3f,0.3f,0.3f,Light);
                            //							CreateParticle ( BITMAP_SMOKE+1, Position, o->Angle, Light );
                        }
                    }
                    else
                        if ((int)o->LifeTime == 10)
                        {
                            o->LifeTime = 9.9f;
                            for (int j = 0; j < 18; j++)
                            {
                                Vector(0.f, 400.f, 0.f, p);
                                Vector(0.f, 0.f, j * 20.f, Angle);
                                AngleMatrix(Angle, Matrix);
                                VectorRotate(p, Matrix, Position);
                                VectorAdd(Position, o->Position, Position);
                                Vector(0.6f, 0.6f, 0.6f, Light);
                                CreateParticle(BITMAP_SMOKE, Position, o->Angle, Light, 35, 2.5f);
                                CreateParticle(BITMAP_EXPLOTION, Position, o->Angle, Light, 1);
                                //							Vector(0.3f,0.3f,0.3f,Light);
                                //							CreateParticle ( BITMAP_SMOKE+1, Position, o->Angle, Light );
                            }
                        }
                        else
                            if ((int)o->LifeTime == 1)
                            {
                                o->LifeTime = 0.99f;
                                for (int j = 0; j < 18; j++)
                                {
                                    Vector(0.f, 600.f, 0.f, p);
                                    Vector(0.f, 0.f, j * 20.f, Angle);
                                    AngleMatrix(Angle, Matrix);
                                    VectorRotate(p, Matrix, Position);
                                    VectorAdd(Position, o->Position, Position);
                                    Vector(0.3f, 0.3f, 0.3f, Light);
                                    CreateParticle(BITMAP_SMOKE, Position, o->Angle, Light, 35, 2.5f);
                                    CreateParticle(BITMAP_EXPLOTION, Position, o->Angle, Light, 1);
                                }
                            }
                }
                if (o->SubType != 1)
                {
                    Luminosity = (float)(o->LifeTime) / 20.f;
                    Vector(Luminosity * 0.5f, Luminosity * 0.3f, Luminosity * 0.1f, Light);
                    AddTerrainLight(o->Position[0], o->Position[1], Light, 4, PrimaryTerrainLight);
                }
                break;
            case BITMAP_SUMMON_SAHAMUTT_EXPLOSION:
                o->Frame = (16 - o->LifeTime);
                break;
            case BITMAP_SPOT_WATER:
                o->Frame = (32 - o->LifeTime) / 4;
                break;
            case BITMAP_EXPLOTION + 1:
                o->Frame = (12 - o->LifeTime) / 3;
                break;
            case BITMAP_LIGHTNING + 1:
            {
                auto lifeTime = std::max<int>(0, o->LifeTime) * FPS_ANIMATION_FACTOR;
                o->Rotation = (float)((int)WorldTime % 1000) * 0.001f;
                Luminosity = (float)(lifeTime) / 10.f;
                Vector(Luminosity * 0.5f, Luminosity * 1.f, Luminosity * 0.8f, Light);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 3, PrimaryTerrainLight);
                if (o->SubType == 2)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.1f;
                    Vector(Luminosity * 0.5f, Luminosity * 1.f, Luminosity * 0.8f, o->Light);
                    VectorCopy(o->Target->Position, o->Position);
                    o->Position[2] += 80.f * FPS_ANIMATION_FACTOR;
                }
                break;
            }
            case BITMAP_LIGHTNING:
                o->Frame = Random::Rand() % 4;
                Luminosity = (float)(o->LifeTime) / 5.f;
                Vector(Luminosity * 1.f, Luminosity * 1.f, Luminosity * 1.f, o->Light);
                Vector(-Luminosity * 0.6f, -Luminosity * 0.6f, -Luminosity * 0.6f, Light);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 6, PrimaryTerrainLight);
                Vector(Luminosity * 0.2f, Luminosity * 0.4f, Luminosity * 1.f, Light);
                AddTerrainLight(o->Position[0], o->Position[1], Light, 4, PrimaryTerrainLight);
                break;
            case BITMAP_CHROME_ENERGY2:
                o->Gravity = 0.0f;
                Luminosity = (float)(o->LifeTime) / 24.f;
                o->Scale -= 0.04f * FPS_ANIMATION_FACTOR;
                o->Rotation += (5) * FPS_ANIMATION_FACTOR;
                o->Frame = (23 - o->LifeTime) / 6;
                break;
            case BITMAP_FIRE_CURSEDLICH:
            case BITMAP_FIRE_HIK2_MONO:
                if (o->SubType == 0)
                {
                    o->Scale -= (Random::Rand() % 20 + 10) * 0.001f * FPS_ANIMATION_FACTOR;
                    Luminosity -= 0.05f * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 1)
                {
                    o->Scale -= (Random::Rand() % 5 + 15) * 0.0016f * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;

                    if (o->Scale < 0 || !o->Target->Live)
                        o->Live = false;
                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->StartPosition, o->Position);
                }
                else if (o->SubType == 2)
                {
                    o->Scale -= (Random::Rand() % 20 + 10) * 0.004f * FPS_ANIMATION_FACTOR;
                    Luminosity -= 0.05f * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * 25.f * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 3)
                {
                    o->Scale -= 0.03f * FPS_ANIMATION_FACTOR; //(Random::Rand()%20+10)*0.001f;
                    Luminosity -= 0.05f * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;

                    if (o->Scale < 0)
                        o->Live = false;

                    if (o->Target->Live)
                    {
                        VectorSubtract(o->Position, o->StartPosition, o->Position);
                        VectorCopy(o->Target->Position, o->StartPosition);
                        VectorAdd(o->Position, o->StartPosition, o->Position);
                    }
                }
                else if (o->SubType == 4 || o->SubType == 9)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= (Random::Rand() % 3 + 6) * 0.01f * FPS_ANIMATION_FACTOR;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                    if (o->SubType == 9)
                    {
                        o->Rotation = 0.0f;
                        o->Position[2] += o->Gravity * 1.2f * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 5)
                {
                    if (o->LifeTime < 15)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= (Random::Rand() % 2 + 5) * 0.01f * FPS_ANIMATION_FACTOR;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 6)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= (Random::Rand() % 3 + 6) * 0.01f * FPS_ANIMATION_FACTOR;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[0] += (o->Velocity[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->Velocity[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 7)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= (Random::Rand() % 3 + 3) * 0.01f * FPS_ANIMATION_FACTOR;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += 3.0f * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 8)
                {
                    if (o->LifeTime < 5)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);

                    o->Scale += (Random::Rand() % 3 + 8) * 0.01f * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime < 3)
                    {
                        o->Scale += (10 - o->LifeTime) * 0.02f * FPS_ANIMATION_FACTOR;
                    }

                    AngleMatrix(o->Angle, Matrix);
                    vec3_t vMoveDir, vMoveVec;
                    Vector(0.0f, -1.0f, 0.0f, vMoveDir);
                    VectorRotate(vMoveDir, Matrix, vMoveVec);
                    VectorScale(vMoveVec, 8.0f, vMoveVec);
                    VectorAdd(o->Position, vMoveVec, o->Position);

                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->Target->Position, o->Position);

                    o->Rotation += (5.0f) * FPS_ANIMATION_FACTOR;
                }
                break;
            case BITMAP_LEAF_TOTEMGOLEM:
            {
                o->Velocity[2] += o->Gravity * FPS_ANIMATION_FACTOR;

                Height = RequestTerrainHeight(o->Position[0], o->Position[1]) + 20;
                if (o->Position[2] <= Height)
                {
                    Vector(0, 0, 0, o->Velocity);
                    o->Position[2] = Height;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.05f;
                    Vector(o->Alpha, o->Alpha, o->Alpha, o->Light);
                }
                else
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.01f;
                }
            }
            break;
            case BITMAP_FIRE:
            case BITMAP_FIRE + 2:
            case BITMAP_FIRE + 3:
                switch (o->SubType)
                {
                case    0:
                {
                    o->Gravity += 0.004f * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Scale -= 0.04f * FPS_ANIMATION_FACTOR;
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case	17:
                case    5:
                case    6:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Scale -= 0.04f * FPS_ANIMATION_FACTOR;
                    o->Rotation += (5) * FPS_ANIMATION_FACTOR;
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case    7:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Frame = (15 - o->LifeTime) / 6;
                    o->Scale -= 0.04f * FPS_ANIMATION_FACTOR;
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case    8:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Rotation += (5) * FPS_ANIMATION_FACTOR;
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case    9:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Position[0] = o->Target->Position[0] + o->StartPosition[0];
                    o->Position[1] = o->Target->Position[1] + o->StartPosition[1];
                    o->Position[2] = o->Target->Position[2] + o->StartPosition[2];
                    o->Gravity += (((Random::Rand() % 60) + 60) / 100) * FPS_ANIMATION_FACTOR;
                    o->Scale -= o->Gravity * FPS_ANIMATION_FACTOR / 90.f;
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case    11:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    if (o->LifeTime > 12)
                    {
                        o->Frame = (24 - o->LifeTime) / 3;
                    }
                    o->Scale += FPS_ANIMATION_FACTOR * 0.04f;
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case	10:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case    12:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Rotation += ((float)(Random::Rand() % 10 + 10.f)) * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.04f * FPS_ANIMATION_FACTOR;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case    13:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Rotation += ((float)(Random::Rand() % 10 + 10.f)) * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.04f * FPS_ANIMATION_FACTOR;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case 14:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Rotation += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    if (o->Light[2] <= 0.05f || o->Scale <= 0.0f)
                        o->Live = false;
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case 15:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Scale -= 0.04f * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    if (o->Light[2] <= 0.05f || o->Scale <= 0.0f)
                        o->Live = false;
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                case 16:
                {
                    o->Frame = (3 - o->LifeTime);
                    o->Light[0] *= powf(1.0f / (1.7f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.7f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.7f), FPS_ANIMATION_FACTOR);
                    o->Scale *= powf(1.1f, FPS_ANIMATION_FACTOR);
                }break;
                case 18:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Scale += o->Gravity * FPS_ANIMATION_FACTOR;
                    VectorScale(o->Velocity, powf(0.98f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                    VectorScale(o->Light, powf(0.95f, FPS_ANIMATION_FACTOR), o->Light);
                }
                break;
                default:
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    o->Scale += o->Gravity * FPS_ANIMATION_FACTOR;
                    VectorScale(o->Velocity, powf(0.98f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                }
                break;
                }
                break;
            case BITMAP_FIRE + 1:
                if (o->SubType == 1)
                {
                    //					o->Gravity += 0.02f;
                    //					o->Scale += o->Gravity;
                    VectorScale(o->Velocity, powf(1.05f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Position[2] += o->Gravity * 20.f * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) * 0.2f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                }
                else if (o->SubType == 2)
                {
                    //					o->Gravity += 0.02f;
                    //					o->Scale += o->Gravity;
                    //     				VectorScale(o->Velocity, powf(1.05f, FPS_ANIMATION_FACTOR), o->Velocity);
                    //					o->Position[2] += (o->Gravity*20.f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) * 0.2f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                }
                else if (o->SubType == 3)
                {
                    o->Gravity += (0.02f) * FPS_ANIMATION_FACTOR;
                    o->Scale += o->Gravity * FPS_ANIMATION_FACTOR;
                    VectorScale(o->Velocity, powf(1.05f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Position[2] += o->Gravity * 20.f * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) * 0.2f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                }
                else if (o->SubType == 4)
                {
                    //     				Luminosity = (float)(o->LifeTime)/5.f;
                    //					Vector(o->TurningForce[0]*Luminosity,o->TurningForce[1]*Luminosity,o->TurningForce[2]*Luminosity,o->Light);
                    float count = (o->Velocity[0] + o->LifeTime) * 0.1f;
                    o->Position[0] = o->StartPosition[0] + sinf(count) * 120.f;
                    o->Position[1] = o->StartPosition[1] - cosf(count) * 120.f;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.002f * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 5)
                {
                    //					Luminosity = (float)(o->LifeTime)*0.2f;
                    //					Vector(o->TurningForce[0]*Luminosity,o->TurningForce[1]*Luminosity,o->TurningForce[2]*Luminosity,o->Light);
                    o->Position[0] += ((float)(cos(o->Angle[2]) * 20.0f)) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += ((float)(sin(o->Angle[2]) * 20.0f)) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (1) * FPS_ANIMATION_FACTOR;
                    //o->Scale += FPS_ANIMATION_FACTOR * 0.003f;
                }
                else if (o->SubType == 6)
                {
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (4) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 7)
                {
                    VectorScale(o->Velocity, powf(1.05f, FPS_ANIMATION_FACTOR), o->Velocity);
                    Luminosity = (float)(o->LifeTime) * 0.2f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                }
                else if (o->SubType == 8 || o->SubType == 9)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.13f;
                    o->Rotation += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.13f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.13f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.13f), FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 0)
                {
                    o->Gravity += (0.02f) * FPS_ANIMATION_FACTOR;
                    o->Scale += o->Gravity * FPS_ANIMATION_FACTOR;
                    VectorScale(o->Velocity, powf(1.05f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Position[2] += o->Gravity * 20.f * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) * 0.2f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                }
                break;
            case BITMAP_FLAME:
                if (o->LifeTime <= 0)
                {
                    o->Live = false;
                    break;
                }

                switch (o->SubType)
                {
                case 1:
                    if ((int)o->LifeTime == 10)
                    {
                        o->Velocity[1] += (32 * 0.2f) * FPS_ANIMATION_FACTOR;
                        o->Scale -= 0.15f * FPS_ANIMATION_FACTOR;
                    }
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Light[0] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[1] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[2] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    break;
                case 5:
                    if ((int)o->LifeTime == 10)
                    {
                        o->Velocity[1] += (32 * 0.2f) * FPS_ANIMATION_FACTOR;
                        o->Scale *= powf(0.8f, FPS_ANIMATION_FACTOR);
                    }
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Light[0] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[1] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[2] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    break;
                case 2:
                    if (o->LifeTime < 10)
                    {
                        //                        o->Light[0] *= powf(1.0f / ((15-o->LifeTime)), FPS_ANIMATION_FACTOR);
                        //                        o->Light[1] *= powf(1.0f / ((15-o->LifeTime)), FPS_ANIMATION_FACTOR);
                        //                        o->Light[2] *= powf(1.0f / ((15-o->LifeTime)), FPS_ANIMATION_FACTOR);
                    }
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Light[0] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[1] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[2] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    break;

                case 3:
                    o->Rotation = (float)(Random::Rand() % 360);
                    break;

                case 4:
                    o->Position[0] += (o->Target->Position[0] - o->StartPosition[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->Target->Position[1] - o->StartPosition[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Target->Position[2] - o->StartPosition[2] + o->Gravity * FPS_ANIMATION_FACTOR;
                    VectorCopy(o->Target->Position, o->StartPosition);
                    o->Gravity += (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Light[0] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[1] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[2] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    break;
                case 8:
                {
                    if (o->StartPosition[0] < o->Position[0])
                        o->Rotation += (2.0f) * FPS_ANIMATION_FACTOR;
                    else
                        o->Rotation -= (2.0f) * FPS_ANIMATION_FACTOR;

                    o->Position[2] += (o->Gravity / 2.f) * FPS_ANIMATION_FACTOR;
                    o->Scale -= o->Gravity * FPS_ANIMATION_FACTOR / 95.f;
                    if (o->Scale <= 0.0f)
                        o->Live = false;

                    o->Light[0] *= powf(1.0f / (1.007f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.007f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.007f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 7:
                {
                    if (o->StartPosition[0] < o->Position[0])
                        o->Rotation += (2.0f) * FPS_ANIMATION_FACTOR;
                    else
                        o->Rotation -= (2.0f) * FPS_ANIMATION_FACTOR;

                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -= o->Gravity * FPS_ANIMATION_FACTOR / 95.f;
                    if (o->Scale <= 0.0f)
                        o->Live = false;

                    o->Light[0] *= powf(1.0f / (1.007f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.007f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.007f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 9:
                {
                    if (o->StartPosition[0] < o->Position[0])
                        o->Rotation += (0.5f) * FPS_ANIMATION_FACTOR;
                    else
                        o->Rotation -= (0.5f) * FPS_ANIMATION_FACTOR;

                    o->Position[2] += o->Gravity * 1.2f * FPS_ANIMATION_FACTOR;
                    o->Scale -= o->Gravity * FPS_ANIMATION_FACTOR / 98.f;
                    if (o->Scale <= 0.0f)
                        o->Live = false;

                    o->Light[0] *= powf(1.0f / (1.008f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.008f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.008f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 10:
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->Velocity[0] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Velocity[1] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Light[0] = (float)(o->LifeTime) / 10.f;
                    o->Light[1] = o->Light[0];
                    o->Light[2] = o->Light[0];
                    o->Velocity[2] += (0.3f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.07f;
                    break;
                case 11:
                    o->Light[0] *= powf(1.0f / (1.008f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.008f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.008f), FPS_ANIMATION_FACTOR);
                    break;
                }
                break;
            case BITMAP_FIRE_RED:
                if (o->LifeTime <= 0)
                    o->Live = false;
                break;
            case BITMAP_RAIN_CIRCLE:
            case BITMAP_RAIN_CIRCLE + 1:
                if (o->LifeTime <= 0) o->Live = false;
                if (o->SubType == 1)
                {
                    o->Scale += o->Gravity * FPS_ANIMATION_FACTOR;
                }
                else
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                }
                if (M34CryWolf1st::IsCyrWolf1st() == true)
                {
                    Vector(1.0f, 1.0f, 0.7f, o->Light);
                }
                else
                {
                    if (o->SubType == 2)
                    {
                        Vector(0.03f, 0.03f, 0.03f, Light);
                        VectorSubtractScaled(o->Light, Light, o->Light, FPS_ANIMATION_FACTOR);
                    }
                    else
                    {
                        Vector(0.05f, 0.05f, 0.05f, Light);
                        VectorSubtractScaled(o->Light, Light, o->Light, FPS_ANIMATION_FACTOR);
                    }
                }
                break;
            case BITMAP_ENERGY:
            {
                o->Rotation += (o->Gravity) * FPS_ANIMATION_FACTOR;

                if (o->SubType == 1)
                {
                    o->Light[1] = o->Light[2] = o->Light[0] = o->LifeTime / 15.f;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.1f;
                }
                else if (o->SubType == 2)
                {
                    o->Light[0] -= (0.01f) * FPS_ANIMATION_FACTOR;
                    o->Light[1] -= (0.01f) * FPS_ANIMATION_FACTOR;
                    o->Light[2] -= (0.01f) * FPS_ANIMATION_FACTOR;
                }
                // ChainLighting
                else if (o->SubType == 3 || o->SubType == 4 || o->SubType == 5)
                {
                    BMD* pModel = &Models[o->Target->Type];
                    vec3_t vRelativePos, vPos;
                    Vector(0.f, 0.f, 0.f, vRelativePos);

                    if (o->SubType == 3)
                    {
                        pModel->TransformPosition(o->Target->BoneTransform[37], vRelativePos, vPos, true);
                        VectorCopy(vPos, o->Position);
                    }
                    else if (o->SubType == 4)
                    {
                        pModel->TransformPosition(o->Target->BoneTransform[28], vRelativePos, vPos, true);
                        VectorCopy(vPos, o->Position);
                    }
                    else if (o->SubType == 5)
                    {
                        VectorCopy(o->Target->Position, o->Position);
                        o->Position[2] += (80.f) * FPS_ANIMATION_FACTOR;
                    }

                    o->Light[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 7)
                {
                    VectorScale(o->Light, powf(0.97f, FPS_ANIMATION_FACTOR), o->Light);
                }
            }
            break;
            case BITMAP_MAGIC:
                if (o->SubType == 0)
                {
                    o->Scale -= 0.05f * FPS_ANIMATION_FACTOR;

                    o->Light[0] -= (0.01f) * FPS_ANIMATION_FACTOR;
                    o->Light[1] -= (0.01f) * FPS_ANIMATION_FACTOR;
                    o->Light[2] -= (0.01f) * FPS_ANIMATION_FACTOR;
                }
                break;
            case BITMAP_FLARE:  //
                if (o->SubType == 0 || o->SubType == 3 || o->SubType == 6
                    || o->SubType == 10
                    )
                {
                    float count = (o->Velocity[0] + o->LifeTime) * 0.1f;
                    if (o->SubType == 10)
                    {
                        o->Position[0] = o->StartPosition[0];
                        o->Position[1] = o->StartPosition[1];
                    }
                    else
                    {
                        o->Position[0] = o->StartPosition[0] + sinf(count) * 40.f;
                        o->Position[1] = o->StartPosition[1] - cosf(count) * 40.f;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;

                    o->Scale -= 0.002f * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 2)
                {
                    o->Position[0] = o->StartPosition[0];
                    o->Position[1] = o->StartPosition[1];
                    o->Position[2] += o->Gravity * ((60 - o->LifeTime) / 10) * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.002f * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 5)
                {
                    float count = (o->Velocity[0] + o->LifeTime) * 0.1f;
                    o->Position[0] = o->StartPosition[0] + sinf(count) * 40.f;
                    o->Position[1] = o->StartPosition[1] - cosf(count) * 40.f;
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.002f * FPS_ANIMATION_FACTOR;

                    o->StartPosition[0] += (2.5f) * FPS_ANIMATION_FACTOR;
                }

                if (o->SubType == 4)
                {
                    float count = (o->Velocity[0] + o->LifeTime) * 0.1f;
                    o->Position[0] = o->StartPosition[0] + sinf(count) * 40.f;
                    o->Position[1] = o->StartPosition[1] - cosf(count) * 40.f;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.004f * FPS_ANIMATION_FACTOR;

                    if (o->LifeTime <= 30)
                    {
                        o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    }
                }
                else if (o->LifeTime <= 20)
                {
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 11)
                {
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Scale += 1.5f * FPS_ANIMATION_FACTOR;
                }
                else
                    if (o->SubType == 12)
                    {
                        float count = (o->Velocity[0] + o->LifeTime) * 0.1f;

                        {
                            o->Position[0] = o->StartPosition[0] + sinf(count) * 110.f;
                            o->Position[1] = o->StartPosition[1] - cosf(count) * 110.f;
                        }
                        o->Position[2] += ((o->Gravity + 0.1f)) * FPS_ANIMATION_FACTOR;

                        o->Scale -= 0.002f * FPS_ANIMATION_FACTOR;
                        if (o->LifeTime <= 35)
                        {
                            o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                            o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                            o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                        }
                    }
                if (o->SubType == 0)
                {
                    if ((o->Target->CurrentAction >= PLAYER_WALK_MALE && o->Target->CurrentAction <= PLAYER_RUN_RIDE_WEAPON) ||
                        (o->Target->CurrentAction >= PLAYER_ATTACK_SKILL_SWORD1 && o->Target->CurrentAction <= PLAYER_ATTACK_SKILL_SWORD5)
                        || (o->Target->CurrentAction == PLAYER_RAGE_UNI_RUN || o->Target->CurrentAction == PLAYER_RAGE_UNI_RUN_ONE_RIGHT))
                    {
                        o->SubType = 1;
                        o->LifeTime = std::min<int>(20, o->LifeTime);
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                        VectorCopy(o->Position, o->StartPosition);
                    }
                }
                break;
            case BITMAP_FLARE_RED:
                o->Scale = sinf(o->LifeTime * 10.f * (Q_PI / 180.f)) * 3.f;
                HandPosition(o);
                break;
            case BITMAP_CLUD64:
            {
                if (o->SubType == 0)
                {
                    Luminosity = (float)(o->LifeTime) / 10.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Gravity -= 0.01f * FPS_ANIMATION_FACTOR;
                    o->Position[2] -= o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.03f * FPS_ANIMATION_FACTOR;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.05f;
                }
                else if (o->SubType == 1 || o->SubType == 2)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.5f;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->Live = false;
                }
                else if (o->SubType == 3)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.08f;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->Live = false;
                }
                else if (o->SubType == 5)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.08f;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->Live = false;
                }
                else if (o->SubType == 6)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 3) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= (Random::Rand() % 5 + 55) * 0.001f * FPS_ANIMATION_FACTOR;
                    }
                    else if (o->Scale < 0.1f)
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->StartPosition, o->Position);
                }
                else if (o->SubType == 7)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                        VectorScale(o->Light, powf(0.9f, FPS_ANIMATION_FACTOR), o->Light);
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (float)(Random::Rand() % 20) * 0.005f;
                    }

                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->Scale += ((float)(Random::Rand() % 10) * 0.01f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 8)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                        VectorScale(o->Light, powf(0.9f, FPS_ANIMATION_FACTOR), o->Light);
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (float)(Random::Rand() % 20) * 0.005f;
                    }

                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->Scale += ((float)(Random::Rand() % 10) * 0.01f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 9)
                {
                    o->Scale *= powf(0.98f + ((float)(Random::Rand() % 20 - 10) * 0.002f), FPS_ANIMATION_FACTOR);

                    o->Light[0] *= powf(0.95f + ((float)(Random::Rand() % 20 - 10) * 0.002f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(0.95f + ((float)(Random::Rand() % 20 - 10) * 0.002f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(0.95f + ((float)(Random::Rand() % 20 - 10) * 0.002f), FPS_ANIMATION_FACTOR);
                    o->Alpha *= powf(0.95f + ((float)(Random::Rand() % 20 - 10) * 0.002f), FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 10)
                {
                    o->Scale -= (Random::Rand() % 5 + 15) * 0.0016f * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;

                    if (o->Scale < 0 || !o->Target->Live)
                        o->Live = false;
                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->StartPosition, o->Position);
                }
                if (o->SubType == 11)
                {
                    Luminosity = (float)(o->LifeTime) / 10.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Gravity -= 0.01f * FPS_ANIMATION_FACTOR;
                    o->Position[2] -= o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -= 0.03f * FPS_ANIMATION_FACTOR;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.05f;
                }
            }
            break;
            case BITMAP_LIGHT + 3:
            {
                if (o->SubType == 0)
                {
                    float _Angle = (o->Velocity[0] + o->LifeTime) * 0.1f;
                    o->Position[0] = o->StartPosition[0] + sinf(_Angle) * 35.f;
                    o->Position[1] = o->StartPosition[1] - cosf(_Angle) * 35.f;
                    o->Position[2] += o->Gravity * 0.1f * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.001f;
                }
#ifdef PJH_ADD_PANDA_PET
                else if (o->SubType == 1)
                {
                    o->Scale = sinf(o->LifeTime * 2.f * (Q_PI / 180.f));
                }
#endif //PJH_ADD_PANDA_PET
            }
            break;

            case BITMAP_TWINTAIL_WATER:
            {
                if (o->SubType == 0 || o->SubType == 1)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.013f;
                }
                else if (o->SubType == 2)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.026f;
                }

                o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                o->Alpha -= FPS_ANIMATION_FACTOR * 0.05f;
                o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
            }
            break;
            case BITMAP_SMOKE:
                switch (o->SubType)
                {
                case 0:
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Gravity += 0.2f * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 36:
                    if (o->LifeTime < 23)
                    {
                        o->Gravity += (0.1f * o->Scale) * FPS_ANIMATION_FACTOR;
                        o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                        o->Position[1] += (o->Gravity) * FPS_ANIMATION_FACTOR;
                        o->Scale -= 0.08f * FPS_ANIMATION_FACTOR;
                    }
                    else
                        VectorAdd(o->Target->Position, o->StartPosition, o->Position);
                    o->Rotation += (0.01f) * FPS_ANIMATION_FACTOR;
                    break;
                case 37:
                    o->Position[2] -= (o->TurningForce[2] * 0.8f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] -= (o->TurningForce[1] * 0.8f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.08f;
                    o->Rotation += (0.01f) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    break;
                case 38:
                    o->Scale += FPS_ANIMATION_FACTOR * 0.09f;
                    o->Light[0] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    break;
                case 33:
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    Vector(Luminosity * 0.4f, Luminosity * 0.4f, Luminosity, o->Light);
                    VectorScale(o->Velocity, powf(0.001f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += (0.01f * 2) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (o->Scale) * FPS_ANIMATION_FACTOR;
                    break;
                case 32:
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    Vector(Luminosity * 0.8f, Luminosity * 0.8f, Luminosity, o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.1f;
                    break;
                case 23:
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    Vector(Luminosity * 0.1f, Luminosity, Luminosity * 0.6f, o->Light);
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 3:
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    Vector(Luminosity * 0.8f, Luminosity * 0.8f, Luminosity, o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.1f;
                    break;
                case 11:
                case 14:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * o->TurningForce[0], Luminosity * o->TurningForce[1], Luminosity * o->TurningForce[2], o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Position[2] -= (1.f) * FPS_ANIMATION_FACTOR;
                    break;
                case 17:
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    Luminosity = (Luminosity > 1.0f ? 1.0f - Luminosity : Luminosity);
                    Vector(Luminosity * o->TurningForce[0], Luminosity * o->TurningForce[1], Luminosity * o->TurningForce[2], o->Light);
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 15:
                    Luminosity = (float)(o->LifeTime) / 40.f;
                    Vector(Luminosity * 0.5f, Luminosity * 0.5f, Luminosity * 0.5f, o->Light);
                    o->Gravity += ((Random::Rand() % 20) / 500.f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += ((Random::Rand() % 100 - 20) / 100.f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += ((Random::Rand() % 100 - 20) / 100.f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += (Random::Rand() % 10) * FPS_ANIMATION_FACTOR / 1000.f;
                    o->Rotation = o->Scale;
                    break;
                case 1:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * 0.5f, Luminosity * 1.f, Luminosity * 0.8f, o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 2:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Gravity -= (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] -= (o->Gravity * 0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                    break;
                case 16:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Gravity -= (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] -= (o->Gravity * 0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                    break;
                case 12:
                    Luminosity = (float)(o->LifeTime) / 40.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 13:
                    Luminosity = (float)(o->LifeTime) / 20.f;
                    Vector(Luminosity * 1.f, Luminosity * 0.5f, Luminosity * 0.1f, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.09f;
                    break;
                case 18:
                    Luminosity = (float)(o->LifeTime) / 20.f;
                    Vector(Luminosity * 1.f, Luminosity * 1.f, Luminosity * 1.f, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.09f;
                    break;
                case 4:
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    Vector(Luminosity * 120.f / 255.f, Luminosity * 100.7f / 255.f, Luminosity * 80.f / 255.f, o->Light);
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 5:
                    Luminosity = (float)(o->LifeTime) / 10.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Gravity -= (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] -= (o->Gravity * (0.2f * (Random::Rand() % 2 + 1))) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                    break;
                case 6:
                    Luminosity = 0.6f;
                    o->LifeTime = 10;
                    o->Position[2] = o->Rotation + sinf((WorldTime + o->Gravity) / 5000.0f) * 20.0f;
                    o->Scale = sinf(((int)(o->Gravity + WorldTime) % 1800 * 0.1f * (Q_PI / 180.f))) * 0.5f + 1.8f;

                    Vector(Luminosity * 0.6f, Luminosity * 0.5f, Luminosity * 0.4f, o->Light);
                    break;
                case 7:
                    Luminosity = 1.0f;

                    o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                    o->Gravity += (1.0f) * FPS_ANIMATION_FACTOR;
                    o->Velocity[1] -= (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime < 5)
                    {
                        Luminosity = (float)(o->LifeTime) / 8.f;
                        o->Scale -=  FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    Vector(Luminosity * 0.725f, Luminosity * 0.572f, Luminosity * 0.333f, o->Light);
                    break;
                case 8:
                    o->Gravity += (0.02f) * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime > 5)
                    {
                        o->Scale += o->Gravity * FPS_ANIMATION_FACTOR;
                        o->Position[2] += o->Gravity * 20.f * FPS_ANIMATION_FACTOR;

                        VectorScale(o->Velocity, powf(1.05f, FPS_ANIMATION_FACTOR), o->Velocity);
                        Luminosity = (float)(o->LifeTime) / 24.f;
                        Vector(Luminosity, Luminosity, Luminosity, o->Light);
                        VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    }
                    else
                    {
                        Vector(o->Light[0] / 2.0f, o->Light[1] / 2.0f, o->Light[2] / 2.0f, o->Light);
                        Vector(0.f, 0.f, 0.f, o->Velocity);
                    }
                    break;
                case 9:
                    Luminosity = (float)(o->LifeTime) / 10.f;
                    Vector(Luminosity * 250.f / 255.f, Luminosity * 156.7f / 255.f, 0.f, o->Light);
                    o->Gravity += (0.5f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.1f;
                    break;
                case 10:
                    Luminosity = (float)(o->LifeTime) / 16.f;
                    Vector(Luminosity * 1.f, Luminosity * 0.1f, Luminosity * 0.1f, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 19:
                    Luminosity = (float)(o->LifeTime) / 40.f;
                    Vector(Luminosity * 0.5f, Luminosity * 0.5f, Luminosity * 0.5f, o->Light);
                    o->Gravity += ((Random::Rand() % 20) / 500.f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += ((Random::Rand() % 100 - 20) / 100.f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += ((Random::Rand() % 100 - 20) / 100.f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += (Random::Rand() % 10) * FPS_ANIMATION_FACTOR / 1000.f;
                    o->Rotation = o->Scale;
                    break;
                case 20:
                    Luminosity = (float)(o->LifeTime) / 40.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Gravity += ((Random::Rand() % 20) / 500.f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += ((Random::Rand() % 100 - 20) / 100.f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += ((Random::Rand() % 100 - 20) / 100.f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += (Random::Rand() % 10) * FPS_ANIMATION_FACTOR / 1000.f;
                    o->Rotation = o->Scale;
                    break;
                case 21:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                    o->Gravity -= (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] -= (o->Gravity * 0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                    break;
                case 22:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * 0.9f, Luminosity * 0.5f, Luminosity * 0.5f, o->Light);
                    o->Gravity -= (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += (o->Gravity * sinf(WorldTime) * 0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.04f;
                    break;
                case 24:
                    Luminosity = (float)(o->LifeTime) / 32.f;
                    Vector(Luminosity * 0.2f, Luminosity * 0.5f, Luminosity * 0.35f, o->Light);
                    o->Gravity += (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 25:
                    Luminosity = (float)(o->LifeTime) / 20.f;
                    Vector(Luminosity * 1.f, Luminosity * 1.f, Luminosity * 1.f, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.09f;
                    break;
                case 35:
                    o->Light[0] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.06f;
                    break;
                case 34:
                    o->Light[0] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.06f;
                    break;
                case 26:
                    Luminosity = (float)(o->LifeTime) / 20.f;
                    Vector(o->Light[0] * Luminosity * 1.f, o->Light[1] * Luminosity * 1.f, o->Light[2] * Luminosity * 1.f, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.15f;
                    break;
                case 27:
                    Vector(o->Light[0] * 0.92f, o->Light[1] * 0.92f, o->Light[2] * 0.92f, o->Light);
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 28:
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime >= 9) o->Scale -= FPS_ANIMATION_FACTOR* 0.4f;
                    else o->Scale *= powf(1.2f, FPS_ANIMATION_FACTOR);
                    Vector(o->Light[0] * 0.92f, o->Light[1] * 0.92f, o->Light[2] * 0.92f, o->Light);
                    break;
                case 29:
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime >= 9) o->Scale -= FPS_ANIMATION_FACTOR * 0.4f;
                    else o->Scale *= powf(1.2f, FPS_ANIMATION_FACTOR);
                    Vector(1.0f, 1.0f, 1.0f, o->Light);
                    break;
                case 30:
                    o->Scale += FPS_ANIMATION_FACTOR * 0.15f;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    Vector(1.0f, 3.0f, 1.0f, o->Light);
                    break;
                case 31:
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.05f;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    if (o->Scale <= 0.0f && o->Light[2] <= 0.0f)
                        o->Live = false;
                    break;
                case 40:
                {
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * 0.5f, Luminosity * 0.5f, Luminosity * 1.0f, o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                }
                break;
                case 41:
                {
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * 0.5f, Luminosity * 1.f, Luminosity * 0.8f, o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                }
                break;
                case 42:
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    Vector(Luminosity * 127.f / 255.f, Luminosity * 255.f / 255.f,
                        Luminosity * 200.f / 255.f, o->Light);
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 43:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.08f;
                }
                break;
                case 44:
                {
                    if (o->LifeTime >= 30)
                    {
                        o->Light[0] *= powf(1.07f, FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.07f, FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.07f, FPS_ANIMATION_FACTOR);
                    }
                    else
                    {
                        o->Light[0] *= powf(1.0f / (1.07f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.07f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.07f), FPS_ANIMATION_FACTOR);
                    }
                    o->Scale += FPS_ANIMATION_FACTOR * 0.02f;
                    o->Position[2] += (0.8f) * FPS_ANIMATION_FACTOR;
                    o->Rotation += (o->Gravity / 50.0f) * FPS_ANIMATION_FACTOR;
                }
                break;
                case 45:
                {
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 46:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->LifeTime = 0;

                    o->Gravity -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += ((o->Scale + o->Gravity) * 1.5f) * FPS_ANIMATION_FACTOR;
                    o->Scale += o->Scale * FPS_ANIMATION_FACTOR / 100.0f;
                }
                break;
                case 47:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->LifeTime = 0;

                    o->Scale += 1.0f * FPS_ANIMATION_FACTOR;
                }
                break;
                case 59:
                    Luminosity = (float)(o->LifeTime) / 40.f;
                    Vector(Luminosity * 0.9f, Luminosity * 0.9f, Luminosity * 0.9f, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.09f;
                    break;
                case 48:
                    Luminosity = (float)(o->LifeTime) / 40.f;
                    Vector(Luminosity * 0.4f, Luminosity * 0.4f, Luminosity * 0.4f, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.09f;
                    break;
                case 49:
                {
                    if (o->LifeTime < 100)
                    {
                        o->Light[0] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                    }
                    else
                    {
                        o->Light[0] *= powf(1.03f, FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.03f, FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.03f, FPS_ANIMATION_FACTOR);
                    }

                    if (o->Light[0] <= 0.01f)
                        o->LifeTime = 0;

                    VectorScale(o->Velocity, powf(0.001f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += (Random::Rand() % 15 + 4) * (0.001f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (o->Scale * 6.0f) * FPS_ANIMATION_FACTOR;
                    o->Rotation += ((Random::Rand() % 10 + 10) * 0.1f * o->Angle[0]) * FPS_ANIMATION_FACTOR;
                }
                break;
                case 50:
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    else if (o->Alpha < 0.5f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 0.5f;
                    }
                    if (o->Alpha < 0.1f)
                    {
                        o->Live = false;
                    }
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.02f;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    break;
                case 51:
                    Luminosity = (float)(o->LifeTime) / 20.f;
                    VectorScale(o->TurningForce, Luminosity, o->Light);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.09f;
                    break;
                case 52:
                {
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.06f;
                    o->Light[0] *= powf(1.0f / (1.07f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.07f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.07f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 53:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * 1.f, Luminosity * 1.f, Luminosity * 1.f, o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 54:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->LifeTime = 0;

                    o->Gravity -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += ((o->Scale + o->Gravity) * 1.5f) * FPS_ANIMATION_FACTOR;
                    o->Scale += o->Scale * FPS_ANIMATION_FACTOR / 100.0f;
                }
                break;
                case 55:
                {
                    o->Gravity += (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;

                    o->Light[0] *= powf(1.0f / (1.08f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.08f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.08f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 56:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * 0.5f, Luminosity * 0.1f, Luminosity * 0.8f, o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 57:
                    Luminosity = (float)(o->LifeTime) / 32.f;
                    Vector(Luminosity * 0.5f, Luminosity * 0.1f, Luminosity * 0.8f, o->Light);
                    o->Gravity += (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 58:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * o->StartPosition[0], Luminosity * o->StartPosition[1],
                        Luminosity * o->StartPosition[2], o->Light);
                    VectorScale(o->Velocity, powf(0.4f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    break;
                case 60:
                {
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * 0.4f, Luminosity * 0.4f, Luminosity * 0.4f, o->Light);
                    o->Gravity -= (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += (o->Gravity * sinf(WorldTime) * 0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.04f;
                }
                break;
                case 61:
                {
                    Luminosity = (float)(o->LifeTime) / 8.f;
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                }
                break;
                case 62:
                {
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    //Vector(Luminosity*0.9f,Luminosity*0.4f,Luminosity*0.1f,o->Light);
                    Vector(Luminosity * 0.9f, Luminosity * 0.9f, Luminosity * 0.9f, o->Light);
                    VectorScale(o->Velocity, powf(0.001f, FPS_ANIMATION_FACTOR), o->Velocity);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                }
                break;
                case 63:
                {
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.5f;
                    o->Velocity[1] += (1.5f) * FPS_ANIMATION_FACTOR;
                }
                break;
                case 64:
                {
                    Luminosity = (float)(o->LifeTime) / 24.f;
                    Vector(Luminosity * 0.1f, Luminosity * 0.7f, Luminosity * 0.4f, o->Light);

                    MovePosition(o->Position, o->Angle, o->Velocity);

                    o->Rotation += 0.05f * FPS_ANIMATION_FACTOR; //(Random::Rand()%100)/100.f) ;

                    o->Gravity -= (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += (o->Gravity * sinf(WorldTime) * 0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;

                    o->Scale += (float)(Random::Rand() % 15 + 15) * 0.01f * FPS_ANIMATION_FACTOR;

                    if (16 > o->LifeTime)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                }
                break;
                case 65:
                {
                    Luminosity = (float)(o->LifeTime) / 40.f;
                    Vector(Luminosity * 0.4f, Luminosity * 0.4f, Luminosity * 0.4f, o->Light);
                    o->Gravity -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += (o->Gravity * sinf(WorldTime) * 0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                }
                break;
                case 66:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->LifeTime = 0;

                    o->Gravity -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += (o->TurningForce[0] * (o->Scale + o->Gravity) * 1.0f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->TurningForce[1] * (o->Scale + o->Gravity) * 1.0f) * FPS_ANIMATION_FACTOR;
                    o->Scale += o->Scale * FPS_ANIMATION_FACTOR / 100.0f;
                }
                break;
                case 67:
                {
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.01f;

                    if (o->Alpha < 0.1f)
                    {
                        o->Live = false;
                    }
                    o->Light[0] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);

                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Rotation += (0.01f) * FPS_ANIMATION_FACTOR;
                }
                break;
                case 68:
                {
                    Luminosity = (float)(o->LifeTime) / 40.f;
                    Vector(Luminosity * 0.4f, Luminosity * 0.4f, Luminosity * 0.4f, o->Light);
                    o->Velocity[0] += ((0.03f * o->Velocity[0])) * FPS_ANIMATION_FACTOR;
                    o->Velocity[1] += ((0.03f * o->Velocity[1])) * FPS_ANIMATION_FACTOR;
                    o->Velocity[2] += ((0.03f * o->Velocity[2])) * FPS_ANIMATION_FACTOR;

                    MovePosition(o->Position, o->Angle, o->Velocity);

                    if (30 > o->LifeTime)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.02f;
                    }
                }
                break;
#ifdef ASG_ADD_MAP_KARUTAN
                case 69:
                    Luminosity = (float)(o->LifeTime) / 50.f;
                    Vector(Luminosity * o->Angle[0], Luminosity * o->Angle[1], Luminosity * o->Angle[2], o->Light);
                    o->Gravity -= (0.04f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += (o->Gravity * sinf(WorldTime) * 0.05f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.04f;
                    break;
#endif	// ASG_ADD_MAP_KARUTAN
                }
                break;
            case BITMAP_SMOKE + 2:
                Luminosity = 1.f;
                if (o->LifeTime < 10) Luminosity -= (float)(10 - o->LifeTime) * 0.1f;
                Vector(Luminosity, Luminosity, Luminosity, o->Light);
                AngleMatrix(o->Angle, Matrix);
                VectorRotate(o->StartPosition, Matrix, Position);
                VectorCopy(o->Target->Position, TargetPosition);
                VectorAdd(TargetPosition, Position, o->Position);
                o->Angle[1] += (5.f) * FPS_ANIMATION_FACTOR;
                o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                break;
            case BITMAP_SMOKE + 3:
                switch (o->SubType)
                {
                case 0:
                    if (o->TurningForce[0] > 0.1f) o->TurningForce[0] -= (0.015f) * FPS_ANIMATION_FACTOR;
                    if (o->TurningForce[1] > 0.1f) o->TurningForce[0] -= (0.005f) * FPS_ANIMATION_FACTOR;
                    //o->TurningForce[1] -= (0.001f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 55.f;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                    o->Rotation += (o->Angle[0]) * FPS_ANIMATION_FACTOR;
                    break;
                case 1:
                    Luminosity = (float)(o->LifeTime) / 55.f;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    o->Gravity += (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                    o->Rotation += (o->Angle[0]) * FPS_ANIMATION_FACTOR;
                    break;
                case 2:
                    if (o->TurningForce[1] > 0.1f) o->TurningForce[1] -= (0.005f) * FPS_ANIMATION_FACTOR;
                    if (o->TurningForce[2] > 0.1f) o->TurningForce[2] -= (0.015f) * FPS_ANIMATION_FACTOR;
                    Luminosity = (float)(o->LifeTime) / 55.f;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    o->Gravity += (0.2f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                    o->Rotation += (o->Angle[0]) * FPS_ANIMATION_FACTOR;
                    break;
                case 3:
                    if (o->Light[0] <= 0.05f)
                        o->Live = false;
                    o->Light[0] *= powf(1.0f / (1.012f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.012f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.012f), FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.01f;
                    o->Rotation += (o->Gravity / 2.0f) * FPS_ANIMATION_FACTOR;

                    if (o->Gravity <= 0.0f)
                        o->Gravity = -o->Gravity;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    break;
                case 4:
                    if (o->Light[0] <= 0.05f)
                        o->Live = false;
                    o->Light[0] *= powf(1.0f / (1.012f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.012f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.012f), FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.01f;
                    o->Rotation += (o->Gravity / 2.0f) * FPS_ANIMATION_FACTOR;

                    if (o->Gravity <= 0.0f)
                        o->Gravity = -o->Gravity;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    break;
                }
                break;
            case BITMAP_SMOKELINE1:
            case BITMAP_SMOKELINE2:
            case BITMAP_SMOKELINE3:
                if (o->SubType == 0 || o->SubType == 5)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    else if (o->Alpha < 0.7f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 5 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 0.7f;
                    }

                    if (o->Alpha < 0.1f)
                    {
                        o->Live = false;
                    }
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    o->Scale += (Random::Rand() % 3 + 6) * 0.01f * FPS_ANIMATION_FACTOR; // 0.07f;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    if (o->SubType == 5)
                    {
                        VectorSubtract(o->Position, o->StartPosition, o->Position);
                        VectorCopy(o->Target->Position, o->StartPosition);
                        VectorAdd(o->Position, o->StartPosition, o->Position);
                    }
                }
                else if (o->SubType == 1)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 5 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                    {
                        o->Live = false;
                    }
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 10 + 10) * 0.001f; // 0.07f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->StartPosition, o->Position);
                }
                else if ((o->SubType == 2) || (o->SubType == 3))
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    else if (o->Alpha < 0.7f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 5 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 0.7f;
                    }

                    if (o->Alpha < 0.1f)
                    {
                        o->Live = false;
                    }
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    o->Scale += (Random::Rand() % 3 + 6) * 0.01f * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 4)
                {
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (0.8f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.01f;

                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.01f;

                    if (o->Alpha < 0.1f)
                    {
                        o->Live = false;
                    }
                    o->Light[0] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);
                }
                break;
            case BITMAP_LIGHTNING_MEGA1:
            case BITMAP_LIGHTNING_MEGA2:
            case BITMAP_LIGHTNING_MEGA3:
            {
                switch (o->SubType)
                {
                case 0:
                {
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.15f;

                    if (o->Alpha < 0.1f)
                    {
                        o->Live = false;
                    }
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                }
                break;
                }
            }
            break;
            case BITMAP_FIRE_HIK1:
            case BITMAP_FIRE_HIK1_MONO:
                if (o->SubType == 0 || o->SubType == 6)
                {
                    if (o->LifeTime < 15)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 5) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                    if (o->SubType == 6)
                    {
                        o->Rotation = 0.0f;
                        o->Position[2] += o->Gravity * 1.2f * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 1)
                {
                    if (o->LifeTime < 20)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 4) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 2)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 7) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[0] += (o->Velocity[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->Velocity[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 10)
                {
                    if (o->LifeTime < 15)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 5) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 3)
                {
                    if (o->LifeTime < 15)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 2) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 4)
                {
                    if (o->LifeTime < 5)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);

                    o->Scale += (Random::Rand() % 3 + 8) * 0.01f * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime < 3)
                    {
                        o->Scale += (10 - o->LifeTime) * 0.02f * FPS_ANIMATION_FACTOR;
                    }

                    AngleMatrix(o->Angle, Matrix);
                    vec3_t vMoveDir, vMoveVec;
                    Vector(0.0f, -1.0f, 0.0f, vMoveDir);
                    VectorRotate(vMoveDir, Matrix, vMoveVec);
                    VectorScale(vMoveVec, 8.0f, vMoveVec);
                    VectorAdd(o->Position, vMoveVec, o->Position);

                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->Target->Position, o->Position);

                    o->Rotation += (5.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 5)
                {
                    if (o->LifeTime < 15)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 5) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                break;
            case BITMAP_FIRE_HIK3:
            case BITMAP_FIRE_HIK3_MONO:
                if (o->SubType == 0 || o->SubType == 6)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 7) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                    if (o->SubType == 6)
                    {
                        o->Rotation = 0.0f;
                        o->Position[2] += o->Gravity * 1.2f * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 1)
                {
                    if (o->LifeTime < 15)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 6) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 2)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 7) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[0] += (o->Velocity[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->Velocity[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 3)
                {
                    if (o->LifeTime < 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 7) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 4)
                {
                    if (o->LifeTime < 15)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 4 + 5) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;//*((float)o->LifeTime/39.0f)));
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 5)
                {
                    if (o->LifeTime < 4)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);

                    o->Scale += (Random::Rand() % 3 + 8) * 0.01f * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime < 3)
                    {
                        o->Scale += (10 - o->LifeTime) * 0.02f * FPS_ANIMATION_FACTOR;
                    }

                    AngleMatrix(o->Angle, Matrix);
                    vec3_t vMoveDir, vMoveVec;
                    Vector(0.0f, -1.0f, 0.0f, vMoveDir);
                    VectorRotate(vMoveDir, Matrix, vMoveVec);
                    VectorScale(vMoveVec, 8.0f, vMoveVec);
                    VectorAdd(o->Position, vMoveVec, o->Position);

                    VectorSubtract(o->Position, o->StartPosition, o->Position);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorAdd(o->Position, o->Target->Position, o->Position);

                    o->Rotation += (5.0f) * FPS_ANIMATION_FACTOR;
                }
                break;
            case BITMAP_LIGHT + 1:
                if (o->SubType == 2)
                {
                    o->Scale *= powf(0.92f, FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 3)
                {
                    o->Scale *= powf(1.3f, FPS_ANIMATION_FACTOR);
                    o->Light[0] *= powf(0.9f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(0.9f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(0.9f, FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 5)
                {
                    o->LifeTime = 5;
                    o->Light[0] *= powf(0.7f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(0.7f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(0.7f, FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 4)
                {
                }
                else
                {
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    o->Position[1] -= (1.f) * FPS_ANIMATION_FACTOR;
                    o->Gravity += (1.f) * FPS_ANIMATION_FACTOR;
                    o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);
                }
                break;
            case BITMAP_BLOOD:
            case BITMAP_BLOOD + 1:
                o->Frame = (12 - o->LifeTime) / 3;
                //o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                //o->Gravity -= 1.5f;
                VectorScale(o->Velocity, powf(0.95f, FPS_ANIMATION_FACTOR), o->Velocity);
                VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                break;
            case BITMAP_SPARK:
                Luminosity = (float)(o->LifeTime) / 16.f;
                if (o->LifeTime < 0)
                {
                    o->Live = false;
                }
                if (o->SubType == 11)
                {
                    Vector(Luminosity, Luminosity * 0.3f, Luminosity * 0.3f, o->Light);
                }
                else
                    if (o->SubType != 8)
                        Vector(Luminosity, Luminosity, Luminosity, o->Light);
                o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                if (o->SubType == 5)
                {
                    o->Gravity -= (0.3f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 6)
                {
                    o->Gravity -= (0.3f) * FPS_ANIMATION_FACTOR;
                    Vector(0.9f, 0.9f, 0.9f, o->Light);
                }
                else if (o->SubType == 8 || o->SubType == 10)
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                }
                if (o->SubType == 7)
                    o->Gravity -= (0.6f) * FPS_ANIMATION_FACTOR;
                else if (o->SubType == 9)
                    o->Gravity -= (0.4f) * FPS_ANIMATION_FACTOR;
                else
                    o->Gravity -= (2.f) * FPS_ANIMATION_FACTOR;

                Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                if (o->Position[2] < Height)
                {
                    o->Position[2] = Height;
                    o->Gravity = -o->Gravity * 0.6f;
                    o->LifeTime -= 4 * FPS_ANIMATION_FACTOR;
                }
                VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                if (o->SubType == 5 || o->SubType == 6)
                {
                    vec3_t p;
                    VectorSubtract(o->StartPosition, o->Target->Position, p);
                    VectorCopy(o->Target->Position, o->StartPosition);
                    VectorSubtract(o->Position, p, o->Position);
                }
                break;
            case BITMAP_SPARK + 1:
                switch (o->SubType)
                {
                case 0:
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.5f;
                    if (o->Scale < 0.2f) o->Live = false;
                    break;
                case 1:
                    o->Scale -=  FPS_ANIMATION_FACTOR * 2.f;
                    if (o->Scale < 0.2f) o->Live = false;
                    break;
                case 2:
                    if (o->LifeTime <= 0) o->Live = false;
                    if (o->LifeTime > 5 && o->Target->Live == 0) o->LifeTime = 5;

                    o->Light[0] = o->LifeTime / 5.f;
                    o->Light[1] = o->LifeTime / 5.f;
                    o->Light[2] = o->LifeTime / 5.f;

                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    VectorAddScaled(o->StartPosition, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    VectorCopy(o->Position, o->StartPosition);
                    break;
                case 3:
                    o->Scale *= powf(0.8f, FPS_ANIMATION_FACTOR);
                    break;
                case 4:
                    if (o->LifeTime <= 0) o->Live = false;
                    if (o->LifeTime > 5 && o->Target->Live == 0) o->LifeTime = 5;

                    o->Light[0] = o->LifeTime / 5.f;
                    o->Light[1] = o->LifeTime / 5.f;
                    o->Light[2] = o->LifeTime / 5.f;

                    o->Scale += FPS_ANIMATION_FACTOR * 0.08f;

                    VectorAddScaled(o->StartPosition, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    VectorCopy(o->Position, o->StartPosition);

                    vec3_t p;
                    VectorSubtract(o->Target->Position, o->Target->StartPosition, p);
                    VectorAddScaled(o->Position, p, o->Position, FPS_ANIMATION_FACTOR);
                    break;
                case 5:
                    o->Scale *= powf(0.9f, FPS_ANIMATION_FACTOR);
                    o->Light[0] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    break;
                case 6:
                {
                    if (o->LifeTime <= 0) o->Live = false;
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    o->Position[1] -= (1.f) * FPS_ANIMATION_FACTOR;
                    o->Gravity += (0.1f) * FPS_ANIMATION_FACTOR;
                    float fLight = (float)(Random::Rand() % 10) / 100.0f + 0.7f;
                    Vector(o->Light[0], fLight, o->Light[2], o->Light);
                }
                break;
                case 7:
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.02f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    float fLight = (float)(Random::Rand() % 50) / 100.0f + 0.2f;
                    Vector(0.0f, fLight, 0.0f, o->Light);
                }
                break;
                case 8:
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.5f;
                    if (o->Scale < 0.2f) o->Live = false;
                }
                break;
                case 9:
                {
                    o->Velocity[0] -= (1.2f) * FPS_ANIMATION_FACTOR;
                    o->Velocity[2] -= (1.0f) * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.08f;
                    if (o->LifeTime <= 0)
                        o->Live = false;
                    if (o->Scale < 0.2f)
                        o->Live = false;
                }
                break;
                case 10:
                {
                    o->Light[0] *= powf(1.0f / (1.08f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.08f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.08f), FPS_ANIMATION_FACTOR);
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.03f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                break;
                case 13:
                case 11:
                {
                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.04f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                break;
                case 12:
                {
                    float fLight = Random::Rand() % 2;
                    Vector(fLight - 0.6f, fLight - 0.6f, fLight - 0.8f, o->Light);
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.04f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                break;
                case 14:
                {
                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                break;
                case 15:
                {
                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                break;
                case 16:
                case 18:
                {
                    float Height = RequestTerrainHeight(o->Position[0], o->Position[1]);

                    if (Height + 2.0f >= o->Position[2])
                        o->Frame = 88;

                    if (o->Frame == 77)
                    {
                        o->Gravity *= powf(1.03f, FPS_ANIMATION_FACTOR);
                        o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    }
                    else if (o->Frame == 88)
                    {
                        o->Gravity *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                        if (o->Gravity <= 0.1f)
                        {
                            o->Gravity = 0.1f;
                            o->Frame = 99;
                        }
                        o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    }
                    else if (o->Frame == 99)
                    {
                        o->Gravity *= powf(1.2f, FPS_ANIMATION_FACTOR);
                        o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    }

                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.007f;
                    if (o->Alpha <= 0.0f)
                        o->Live = false;
                }
                break;
                case 17:
                {
                    if (o->Position[2] >= o->StartPosition[2] + 350.0f)
                    {
                        o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    }

                    if (o->Light[0] <= 0.05f)
                        o->Live = false;

                    o->Position[0] += (sinf(WorldTime * o->Rotation) * o->Gravity * 0.3f) * FPS_ANIMATION_FACTOR;
                    //o->Position[1] += (sinf(WorldTime*o->Rotation)*o->Gravity*0.3f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                }
                break;
                case 19:
                {
                    if (o->LifeTime <= 0)
                        o->Live = false;

                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Gravity += (0.1f) * FPS_ANIMATION_FACTOR;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 20:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->Live = false;

                    o->Position[2] += ((o->Gravity * 0.5f)) * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (1.5f) * FPS_ANIMATION_FACTOR;

                    Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                    if (o->Position[2] < Height + 3.f)
                    {
                        o->Position[2] = Height + 3.f;
                        o->Gravity = -o->Gravity * 0.3f;
                        o->LifeTime -= 2 * FPS_ANIMATION_FACTOR;
                    }
                }
                break;
                case 21:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 22:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.05f)
                        o->Live = false;

                    o->Position[2] += ((o->Gravity * 0.5f)) * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (1.5f) * FPS_ANIMATION_FACTOR;

                    Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                    if (o->Position[2] < Height + 3.f)
                    {
                        o->Position[2] = Height + 3.f;
                        o->Gravity = -o->Gravity * 0.3f;
                        o->LifeTime -= 2 * FPS_ANIMATION_FACTOR;
                    }
                }
                break;
                case 23:
                {
                    if (o->LifeTime < 10 && o->Rotation == 0)
                    {
                        VectorScale(o->Velocity, -1, o->Velocity);
                        o->Rotation = 1;
                    }
                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.02f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.0001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                break;
                case 24:
                {
                    if (o->LifeTime < 10 && o->Rotation == 0)
                    {
                        VectorScale(o->Velocity, -1, o->Velocity);
                        o->Rotation = 1;
                    }

                    if (o->LifeTime <= 10)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.05f;
                        o->Light[0] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(o->Alpha, FPS_ANIMATION_FACTOR);
                    }

                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.02f;
                }
                break;
                case 25:
                {
                    if ((int)o->LifeTime == 19)
                    {
                        o->Velocity[0] -= (1.f) * FPS_ANIMATION_FACTOR;
                        o->Velocity[1] -= (1.f) * FPS_ANIMATION_FACTOR;
                        o->Velocity[2] -= (1.f) * FPS_ANIMATION_FACTOR;
                    }

                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Scale = sinf(o->LifeTime * (Q_PI / 40.f));
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                break;
                case 26:
                {
                    if (o->LifeTime <= 0)
                        o->Live = false;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);

                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.05f;
                    VectorAddScaled(o->StartPosition, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    VectorCopy(o->Position, o->StartPosition);
                }
                break;
                case 27:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    o->Scale *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                }
                break;
                case 28:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    o->Scale *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.03f)
                        o->Live = false;

                    o->Position[2] += ((o->Gravity * 0.5f)) * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (1.5f) * FPS_ANIMATION_FACTOR;

                    Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                    if (o->Position[2] < Height + 3.f)
                    {
                        o->Position[2] = Height + 3.f;
                        o->Gravity = -o->Gravity * 0.3f;
                        o->LifeTime -= 2 * FPS_ANIMATION_FACTOR;
                    }
                }
                break;
                case 29:
                {
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    o->Scale *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] <= 0.03f)
                        o->Live = false;

                    o->Position[2] += ((o->Gravity * 0.5f)) * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (1.5f) * FPS_ANIMATION_FACTOR;

                    Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                    if (o->Position[2] < Height + 3.f)
                    {
                        o->Position[2] = Height + 3.f;
                        o->Gravity = -o->Gravity * 0.3f;
                        o->LifeTime -= 2 * FPS_ANIMATION_FACTOR;
                    }
                }
                break;
                case 30:
                {
                    if (o->LifeTime <= 45)
                    {
                        o->Velocity[0] += (sinf(Q_PI / 180.0f * float(Random::Rand() % 360))) * FPS_ANIMATION_FACTOR;
                        o->Velocity[1] += (cosf(Q_PI / 180.0f * float(Random::Rand() % 360))) * FPS_ANIMATION_FACTOR;
                    }

                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);

                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;

                    o->LifeTime -= 1 * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime <= 0) o->Live = false;
                }
                break;
                case 31:
                {
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (2.f) * FPS_ANIMATION_FACTOR;

                    Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                    if (o->Position[2] < Height)
                    {
                        o->Position[2] = Height;
                        o->Gravity = -o->Gravity * 0.6f;
                        o->LifeTime -= 4 * FPS_ANIMATION_FACTOR;
                    }
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                }
                break;
                }
                break;
            case BITMAP_SPARK + 2:
            {
                if (o->SubType == 0)
                {
                    o->Frame = (16 - o->LifeTime) / 4;
                }
                else if (o->SubType == 1)
                {
                    if ((int)o->LifeTime % 3 == 0)
                    {
                        vec3_t vPos;
                        VectorCopy(o->Position, vPos);
                        vPos[0] += ((float)(Random::Rand() % 100 - 50));
                        vPos[1] += ((float)(Random::Rand() % 100 - 50));
                        vPos[2] += ((float)(Random::Rand() % 100 - 50));
                        CreateBomb(vPos, true);
                    }
                }
                else if ((o->SubType == 2 || o->SubType == 3) && o->Target != NULL)
                {
                    o->Frame = (16 - o->LifeTime) / 4;

                    // 플레이어 모델
                    BMD* pModel = &Models[o->Target->Type];
                    vec3_t vPos;

                    switch (o->SubType)
                    {
                    case 2:
                        // 플레이어 왼손
                        pModel->TransformByObjectBone(vPos, o->Target, 37);
                        break;
                    case 3:
                        // 플레이어 오른손
                        pModel->TransformByObjectBone(vPos, o->Target, 28);
                        break;
                    }

                    VectorCopy(vPos, o->Position);
                }
            }
            break;

            case BITMAP_SMOKE + 1:
            case BITMAP_SMOKE + 4:
                Luminosity = (float)(o->LifeTime) / 32.f;
                Vector(Luminosity, Luminosity, Luminosity, o->Light);
                o->Scale += FPS_ANIMATION_FACTOR * 0.08f;
                //o->Angle[0] += (4.f) * FPS_ANIMATION_FACTOR;
                VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                VectorScale(o->Velocity, powf(0.9f, FPS_ANIMATION_FACTOR), o->Velocity);

                if (o->SubType == 6)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.05f;
                    o->Position[2] += (4.0f) * FPS_ANIMATION_FACTOR;
                }
                else
                    if (o->SubType != 5)
                    {
                        o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]) + Bitmaps[o->Type].Height * o->Scale * 0.5f;
                    }
                break;

            case BITMAP_SHINY:
                if (o->SubType == 2)
                {
                    o->Rotation -= (12.f) * FPS_ANIMATION_FACTOR;

                    o->Velocity[2] -= ((float)(Random::Rand() % 8) * 0.05f) * FPS_ANIMATION_FACTOR;
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);

                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);

                    CreateSprite(BITMAP_LIGHT, o->Position, o->Scale / 1.5f, o->Light, NULL);
                }
                else if (o->SubType == 3)
                {
                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.04f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                else if (o->SubType == 4)
                {
                    o->Rotation += (20.f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += ((o->Gravity * 0.5f)) * FPS_ANIMATION_FACTOR;

                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    o->Gravity -= (1.5f) * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;

                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 5)
                {
                    o->Rotation += (10.f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;

                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                }
                else if (o->SubType == 6)
                {
                    o->Light[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] < 0.2f)
                    {
                        o->Live = false;
                    }

                    o->StartPosition[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    if (o->LifeTime < 60 && rand_fps_check(2))
                    {
                        o->Scale = 0;
                    }
                    else
                    {
                        o->Scale = o->StartPosition[0];
                    }

                    if (o->LifeTime < 60)
                    {
                        o->Velocity[0] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                        o->Velocity[1] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                        o->Velocity[2] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);

                        o->Position[2] -= ((o->Gravity * 0.1f)) * FPS_ANIMATION_FACTOR;
                        o->Gravity += (0.5f) * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 7)
                {
                    o->Scale = sinf(o->LifeTime * 2.f * (Q_PI / 180.f));
                }
                else if (o->SubType == 8)
                {
                    o->Light[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] < 0.2f)
                    {
                        o->Live = false;
                    }

                    o->StartPosition[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    if (o->LifeTime < 60 && rand_fps_check(2))
                    {
                        o->Scale = 0;
                    }
                    else
                    {
                        o->Scale = o->StartPosition[0];
                    }

                    if (o->LifeTime < 60)
                    {
                        o->Velocity[0] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                        o->Velocity[1] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                        o->Velocity[2] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);

                        o->Position[2] -= ((o->Gravity * 0.1f)) * FPS_ANIMATION_FACTOR;
                        o->Gravity += (0.5f) * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 9)
                {
                    o->Light[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);

                    if (o->Light[0] < 0.2f)
                    {
                        o->Live = false;
                    }

                    o->StartPosition[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    if (o->LifeTime < 60 && rand_fps_check(2))
                    {
                        o->Scale = 0;
                    }
                    else
                    {
                        o->Scale = o->StartPosition[0];
                    }

                    if (o->LifeTime < 60)
                    {
                        o->Velocity[0] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                        o->Velocity[1] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);
                        o->Velocity[2] *= powf(1.0f / (1.04f), FPS_ANIMATION_FACTOR);

                        o->Position[2] -= ((o->Gravity * 0.1f)) * FPS_ANIMATION_FACTOR;
                        o->Gravity += (0.5f) * FPS_ANIMATION_FACTOR;

                        if (rand_fps_check(5))
                        {
                            Position[0] = o->Position[0] + Random::Rand() % 40 - 20;
                            Position[1] = o->Position[1] + Random::Rand() % 40 - 20;
                            Position[2] = o->Position[2];
                            Vector(0.8f + (Random::Rand() % 200) * 0.001f, 0.5f + (Random::Rand() % 200) * 0.001f,
                                   0.1f + (Random::Rand() % 100) * 0.001f, Light);
                            CreateParticle(BITMAP_SHINY, Position, o->Angle, Light, 8);
                        }
                    }
                }
                else
                {
                    o->Scale = sinf(o->LifeTime * 10.f * (Q_PI / 180.f));
                    if (o->SubType == 1)
                    {
                        o->Scale *= powf(0.75f, FPS_ANIMATION_FACTOR);
                        o->Rotation -= (12.f) * FPS_ANIMATION_FACTOR;
                    }
                }
                break;
            case BITMAP_CHERRYBLOSSOM_EVENT_PETAL:
            {
                if (o->SubType == 0)
                {
                    o->Rotation = (float)(Random::Rand() % 360);
                    o->Scale = sinf(o->LifeTime * (Q_PI / 180.f));
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
                else if (o->SubType == 1)
                {
                    if ((int)o->LifeTime == 69)
                    {
                        o->Velocity[0] -= (1.f) * FPS_ANIMATION_FACTOR;
                        o->Velocity[1] -= (1.f) * FPS_ANIMATION_FACTOR;
                        o->Velocity[2] -= (1.f) * FPS_ANIMATION_FACTOR;
                    }

                    o->Light[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);

                    //o->Scale = sinf(o->LifeTime*(Q_PI/240.f));
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    // o->Rotation = (float)(Random::Rand()%360);
                    if (o->Alpha <= 0.0f) o->Live = false;
                }
            }
            break;
            case BITMAP_CHERRYBLOSSOM_EVENT_FLOWER:
            {
                if (o->SubType == 0)
                {
                    o->Scale = sinf(o->LifeTime * (Q_PI / 180.f));
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.002f;
                    if (o->Alpha <= 0.0f) o->Live = false;

                    o->Position[2] += ((o->Gravity * 0.5f)) * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (1.5f) * FPS_ANIMATION_FACTOR;

                    o->Rotation = (float)(Random::Rand() % 360);

                    Height = RequestTerrainHeight(o->Position[0], o->Position[1]);
                    if (o->Position[2] < Height + 3.f)
                    {
                        o->Position[2] = Height + 3.f;
                        o->Gravity = -o->Gravity * 0.3f;
                        o->LifeTime -= 2 * FPS_ANIMATION_FACTOR;
                    }
                }
            }
            break;
            case BITMAP_SHINY + 1:
                if (o->SubType == 99)
                {
                    VectorCopy(o->Target->Position, o->Position);
                    o->Position[2] += (50.f) * FPS_ANIMATION_FACTOR;
                    //                    o->Scale *= powf(0.75f, FPS_ANIMATION_FACTOR);
                    o->Rotation -= (1.f) * FPS_ANIMATION_FACTOR;
                }
                else
                {
                    if (o->SubType == 5)
                    {
                        VectorCopy(o->Target->Angle, o->Angle);
                        o->Scale -=  FPS_ANIMATION_FACTOR * 0.06f;
                        o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                    }
                    else
                    {
                        o->Scale = sinf(o->LifeTime * 5.f * (Q_PI / 180.f)) * 5.f;
                        //Luminosity = (float)(o->LifeTime)/36.f;
                        //Vector(Luminosity*0.6f,Luminosity*0.8f,Luminosity,o->Light);
                        if (o->SubType >= 2) {
                            o->Scale *= powf(0.75f, FPS_ANIMATION_FACTOR);
                            o->Rotation -= (12.f) * FPS_ANIMATION_FACTOR;
                        }
                        HandPosition(o);
                    }
                }
                break;
            case BITMAP_SHINY + 2:
                o->Scale = sinf(o->LifeTime * 10.f * (Q_PI / 180.f)) * 3.f;
                HandPosition(o);
                break;
            case BITMAP_SHINY + 4:
                if (o->SubType == 0)
                {
                    o->Scale = sinf(o->LifeTime * 10.f * (Q_PI / 180.f)) * 3.f + 2.f;
                    Luminosity = (float)(o->LifeTime) / 5.f;
                    Vector(Luminosity, Luminosity, Luminosity, o->Light);
                }
                else if (o->SubType == 1)
                {
                    o->Scale = sinf(o->Gravity * (Q_PI / 180.f)) * 3.f + 1.5f;
                    o->Gravity += ((15 - o->LifeTime) * 6.f) * FPS_ANIMATION_FACTOR;
                    if (o->Gravity > 90.f)
                    {
                        o->Gravity = 90.f;
                    }
                    if (o->LifeTime < 6)
                    {
                        o->Light[0] *= powf(0.5f, FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(0.5f, FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(0.5f, FPS_ANIMATION_FACTOR);
                    }
                }
                else if (o->SubType == 2)
                {
                    o->Scale *= powf(1.1f, FPS_ANIMATION_FACTOR);
                    VectorScale(o->Light, powf(0.9f, FPS_ANIMATION_FACTOR), o->Light);
                }
                break;
            case BITMAP_SHINY + 6:
                if (o->SubType == 0)
                {
                    o->Rotation += (5.f) * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.02f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f)
                        o->Live = false;
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    float fLight = (float)(Random::Rand() % 10) / 100.0f - 0.05f;
                    o->Light[0] += (fLight) * FPS_ANIMATION_FACTOR;
                    o->Light[1] += (fLight) * FPS_ANIMATION_FACTOR;
                    o->Light[2] += (fLight) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 1)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                    o->Rotation -= (5.f) * FPS_ANIMATION_FACTOR;
                }

                break;
            case BITMAP_PIN_LIGHT:
            {
                o->Scale -=  FPS_ANIMATION_FACTOR * 0.02f;
                o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                if (o->Alpha <= 0.0f)
                    o->Live = false;
                if (o->SubType == 1)
                {
                    float Matrix[3][4];
                    vec3_t p;
                    Vector(0.f, -150.f, 0.f, p);
                    AngleMatrix(o->Angle, Matrix);
                    VectorRotate(o->Position, Matrix, o->Position);
                }
                else
                {
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                }
                float fLight = (float)(Random::Rand() % 10) / 100.0f - 0.05f;
                o->Light[0] += (fLight) * FPS_ANIMATION_FACTOR;
                o->Light[1] += (fLight) * FPS_ANIMATION_FACTOR;
                o->Light[2] += (fLight) * FPS_ANIMATION_FACTOR;
            }
            break;
            case BITMAP_ORORA:
            {
                float fScale, fLight;
                BMD* pModel = &Models[o->Target->Type];
                vec3_t vRelativePos, vPos;
                Vector(0.f, 0.f, 0.f, vRelativePos);

                switch (o->SubType)
                {
                case 0:
                    fScale = 0.01f;
                    fLight = 1.05f;
                    o->Rotation += (5.f) * FPS_ANIMATION_FACTOR;
                    pModel->TransformByObjectBone(vPos, o->Target, 37);
                    break;
                case 1:
                    fScale = 0.01f;
                    fLight = 1.05f;
                    o->Rotation -= (5.f) * FPS_ANIMATION_FACTOR;
                    pModel->TransformByObjectBone(vPos, o->Target, 28);
                    break;
                case 2:
                    fScale = 0.04f;
                    //						fLight = 1.12f;
                    fLight = 1.33f;
                    o->Rotation += (20.f) * FPS_ANIMATION_FACTOR;
                    pModel->TransformByObjectBone(vPos, o->Target, 37);
                    break;
                case 3:
                    fScale = 0.04f;
                    //						fLight = 1.12f;
                    fLight = 1.33f;
                    o->Rotation -= (20.f) * FPS_ANIMATION_FACTOR;
                    pModel->TransformByObjectBone(vPos, o->Target, 28);
                    break;
                }

                VectorCopy(vPos, o->Position);
                o->Scale += fScale * FPS_ANIMATION_FACTOR;
                if (o->Scale >= 0.8f)
                {
                    o->Light[0] *= powf(1.0f / (fLight), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (fLight), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (fLight), FPS_ANIMATION_FACTOR);
                }
            }
            break;
            case BITMAP_SNOW_EFFECT_1:
            case BITMAP_SNOW_EFFECT_2:
                o->Rotation += (20.f) * FPS_ANIMATION_FACTOR;
                o->Position[2] += ((o->Gravity * 0.5f)) * FPS_ANIMATION_FACTOR;

                o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                o->Gravity -= (1.5f) * FPS_ANIMATION_FACTOR;
                if (o->LifeTime < 10)
                    o->Scale += FPS_ANIMATION_FACTOR * 0.01f;
                else
                    o->Scale -= 0.01f * FPS_ANIMATION_FACTOR;

                VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                break;

            case BITMAP_DS_EFFECT:
                o->Rotation += (10.f) * FPS_ANIMATION_FACTOR;

                if (o->Target != NULL)
                {
                    if (o->Target->CurrentAction != PLAYER_SANTA_2)
                    {
                        o->Live = false;
                    }
                }
                break;
            case BITMAP_FIRECRACKER:
                o->Velocity[2] -= (.5f) * FPS_ANIMATION_FACTOR;
                break;
            case BITMAP_SWORD_FORCE:
                o->Gravity += (0.01f) * FPS_ANIMATION_FACTOR;
                o->Scale += o->Gravity * FPS_ANIMATION_FACTOR;
                Luminosity = (float)(o->LifeTime) / 10.f;
                Vector(Luminosity, Luminosity, Luminosity, o->Light);
                break;
            case BITMAP_TORCH_FIRE:
                if (o->LifeTime <= 0)
                {
                    o->Live = false;
                }
                else
                {
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;

                    if (o->Position[2] >= 500.f)
                    {
                        o->Live = false;
                    }
                    if (o->LifeTime >= 20.f)
                    {
                        o->Scale -=  FPS_ANIMATION_FACTOR * 0.02f;
                        if (o->Scale <= 0.02f)
                        {
                            o->Live = false;
                        }
                    }
                }
                break;

            case BITMAP_GHOST_CLOUD1:
            case BITMAP_GHOST_CLOUD2:
            {
                if (o->SubType == 0)
                {
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);

                    vec3_t vTemp;
                    VectorSubtract(o->Position, o->StartPosition, vTemp);
                    float fTemp = VectorLength(vTemp);

                    float fSin = sinf(WorldTime * 0.001f);
                    if (fSin > 0.f)
                        o->Rotation += (0.2f + (Random::Rand() % 4 * 0.1f)) * FPS_ANIMATION_FACTOR;
                    else
                        o->Rotation -= (0.2f + (Random::Rand() % 4 * 0.1f)) * FPS_ANIMATION_FACTOR;

                    if (fTemp <= 20.f)
                    {
                        for (int i = 0; i < 3; ++i)
                        {
                            o->Light[i] = o->TurningForce[i] * 0.1f * (500 - o->LifeTime);
                            if (o->Light[i] > o->TurningForce[i])
                            {
                                o->Light[i] = o->TurningForce[i];
                            }
                        }
                    }
                    else
                    {
                        o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    }

                    if (fTemp > 500.0f)
                    {
                        o->Live = false;
                    }
                }
            }
            break;
            case BITMAP_CLOUD:
                if (o->SubType == 6)
                {
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->Velocity[0] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Velocity[1] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Velocity[2] += (0.6f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += ((float)(Random::Rand() % 4 - 2)) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += ((float)(Random::Rand() % 4 - 2)) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += ((float)(Random::Rand() % 4 - 2) * 0.8f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Light[0] = (float)(o->LifeTime) / 50.f;
                    o->Light[1] = o->Light[0];
                    o->Light[2] = o->Light[0];
                    o->Rotation += (1.f + Random::Rand() % 2) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 8)
                {
                    if (o->LifeTime <= 0) {
                        o->Live = false;
                    }
                    else if (o->LifeTime > 150) {
                        if (o->Alpha < 1.0f)
                            o->Alpha += FPS_ANIMATION_FACTOR * 0.04;
                        o->Position[2] += (1.f) * FPS_ANIMATION_FACTOR;
                    }
                    else {
                        if (o->Alpha > 0.1f)
                            o->Alpha -= FPS_ANIMATION_FACTOR * 0.025f;
                        o->Position[2] -= (0.5f) * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 9)
                {
                    if (o->LifeTime <= 0) {
                        o->Live = false;
                    }
                    else if (o->LifeTime > 150) {
                        if (o->Alpha < 1.0f)
                            o->Alpha += FPS_ANIMATION_FACTOR * 0.04;
                        o->Position[2] += (1.f) * FPS_ANIMATION_FACTOR;
                    }
                    else {
                        if (o->Alpha > 0.1f)
                            o->Alpha -= FPS_ANIMATION_FACTOR * 0.025f;
                        o->Position[2] -= (0.5f) * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 10)
                {
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->TurningForce[0] = 1.5f;

                    vec3_t vTemp;
                    VectorSubtract(o->Position, o->StartPosition, vTemp);
                    float fTemp = VectorLength(vTemp);

                    if (fTemp <= 300.0f)
                    {
                        o->Light[0] += (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Light[1] += (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Light[2] += (0.01f) * FPS_ANIMATION_FACTOR;
                        if (o->Light[0] >= 0.15f)
                            Vector(0.15f, 0.15f, 0.15f, o->Light);
                    }
                    else if (fTemp > 300.0f && fTemp <= 500.0f)
                    {
                        o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    }
                    else
                    {
                        o->Live = false;
                    }
                }
                else if (o->SubType == 11)
                {
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->TurningForce[0] = 1.5f;

                    vec3_t vTemp;
                    VectorSubtract(o->Position, o->StartPosition, vTemp);
                    float fTemp = VectorLength(vTemp);

                    o->Rotation += (0.5f + Random::Rand() % 2) * FPS_ANIMATION_FACTOR;

                    if (fTemp > 500.0f)
                    {
                        o->Live = false;
                    }
                }
                else if (o->SubType == 13)
                {
                    o->Rotation += (o->Gravity * 1.5f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 14)
                {
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->Velocity[0] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Velocity[1] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Velocity[2] += (0.6f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += ((float)(Random::Rand() % 4 - 2)) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += ((float)(Random::Rand() % 4 - 2)) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += ((float)(Random::Rand() % 4 - 2) * 0.8f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Light[0] = (float)(o->LifeTime) / 50.f;
                    o->Light[1] = o->Light[0];
                    o->Light[2] = o->Light[0];
                    o->Rotation += (1.f + Random::Rand() % 2) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 15)
                {
                    if (o->LifeTime <= 10)
                    {
                        o->Live = false;
                    }

                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);

                    vec3_t vTemp;
                    VectorSubtract(o->Position, o->StartPosition, vTemp);
                    float fTemp = VectorLength(vTemp);

                    o->Rotation += (0.5f + Random::Rand() % 2) * FPS_ANIMATION_FACTOR;

                    if (fTemp <= 50.f)
                    {
                        for (int i = 0; i < 3; ++i)
                        {
                            o->Light[i] = o->TurningForce[i] * 0.1f * (500 - o->LifeTime);
                            if (o->Light[i] > o->TurningForce[i])
                            {
                                o->Light[i] = o->TurningForce[i];
                            }
                        }
                    }
                    else
                    {
                        o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                        if (o->Light[0] < 0.001f)
                            o->Live = false;
                    }

                    if (fTemp > 500.0f)
                    {
                        o->Live = false;
                    }
                }
                else if (o->SubType == 16)
                {
                    if (o->LifeTime <= 10)
                    {
                        o->Live = false;
                    }

                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);

                    vec3_t vTemp;
                    VectorSubtract(o->Position, o->StartPosition, vTemp);
                    float fTemp = VectorLength(vTemp);

                    o->Rotation += (0.5f + Random::Rand() % 2) * FPS_ANIMATION_FACTOR;

                    if (fTemp <= 50.0f)
                    {
                        o->Light[0] += (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Light[1] += (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Light[2] += (0.01f) * FPS_ANIMATION_FACTOR;
                        if (o->Light[0] >= 0.2f)
                            Vector(0.2f, 0.2f, 0.2f, o->Light);
                    }
                    else
                    {
                        o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);

                        if (o->Light[0] < 0.001f)
                            o->Live = false;
                    }

                    if (fTemp >= 100.f)
                    {
                        o->Live = false;
                    }
                }
                else if (o->SubType == 17)
                {
                    if (o->LifeTime <= 10)
                    {
                        o->Live = false;
                    }
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);

                    vec3_t vTemp;
                    VectorSubtract(o->Position, o->StartPosition, vTemp);
                    float fTemp = VectorLength(vTemp);

                    o->Rotation += (0.08f + Random::Rand() % 2 * 0.15f) * FPS_ANIMATION_FACTOR;

                    if (o->LifeTime >= 400.f)
                    {
                        for (int i = 0; i < 3; ++i)
                        {
                            o->Light[i] = o->TurningForce[i] * 0.02f * (500 - o->LifeTime);
                            if (o->Light[i] > o->TurningForce[i])
                            {
                                o->Light[i] = o->TurningForce[i];
                            }
                        }
                    }
                    else
                    {
                        o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);

                        if (o->Light[0] < 0.015f)
                            o->Live = false;
                    }

                    if (fTemp > 500.0f)
                    {
                        o->Live = false;
                    }
                }
                else if (o->SubType == 18)
                {
                    Luminosity = 1.0f;
                    if (o->LifeTime > 90)
                    {
                        o->Light[0] += (0.002f) * FPS_ANIMATION_FACTOR;
                        o->Light[1] += (0.002f) * FPS_ANIMATION_FACTOR;
                        o->Light[2] += (0.0017f) * FPS_ANIMATION_FACTOR;
                    }
                    else if (o->LifeTime < 30)
                    {
                        o->Light[0] -= (0.004f) * FPS_ANIMATION_FACTOR;
                        o->Light[1] -= (0.004f) * FPS_ANIMATION_FACTOR;
                        o->Light[2] -= (0.0033f) * FPS_ANIMATION_FACTOR;
                    }
                    if (o->Scale > 0) o->Scale -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->TurningForce[1] > 0) o->TurningForce[1] -= (0.5f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] = o->Target->Position[0] + o->StartPosition[0] + cosf((WorldTime + o->Rotation) * o->TurningForce[0]) * o->TurningForce[1];
                    o->Position[1] = o->Target->Position[1] + o->StartPosition[1] + sinf((WorldTime + o->Rotation) * o->TurningForce[0]) * o->TurningForce[1];
                    o->Position[2] += ((Random::Rand() % 10) / 10.0f) * FPS_ANIMATION_FACTOR;

                    if (o->LifeTime <= 0)
                    {
                        o->Target->HiddenMesh = 0;
                        o->Live = false;
                    }
                }
                else if (o->SubType == 19)
                {
                    Luminosity = 1.0f;
                    if (o->LifeTime > 30)
                    {
                        o->Light[0] += (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Light[1] += (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Light[2] += (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Scale += FPS_ANIMATION_FACTOR * 0.01f;
                    }
                    else
                    {
                        o->Light[0] -= (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Light[1] -= (0.01f) * FPS_ANIMATION_FACTOR;
                        o->Light[2] -= (0.01f) * FPS_ANIMATION_FACTOR;
                    }
                    // o->Position[0] -= (4.0f+(Random::Rand()%100)*0.1f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (8.0f + (Random::Rand() % 200) * 0.1f) * FPS_ANIMATION_FACTOR;
                    //o->Position[2] = o->StartPosition[2] + sinf((WorldTime+o->Gravity)/5000.0f)*20.0f;

                    if (o->LifeTime <= 0)
                    {
                        o->Target->HiddenMesh = 0;
                        o->Live = false;
                    }
                }
                else if (o->SubType == 20)
                {
                    if (o->LifeTime <= 0) {
                        o->Live = false;
                    }
                    else if (o->LifeTime > 150) {
                        if (o->Alpha < 1.0f)
                            o->Alpha += FPS_ANIMATION_FACTOR * 0.04;
                        o->Position[2] += (1.f) * FPS_ANIMATION_FACTOR;
                    }
                    else {
                        if (o->Alpha > 0.1f)
                            o->Alpha -= FPS_ANIMATION_FACTOR * 0.025f;
                        o->Position[2] -= (0.5f) * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 21)
                {
                    if (o->LifeTime <= 0) {
                        o->Live = false;
                    }
                    else if (o->LifeTime > 50) {
                        if (o->Alpha < 1.0f)
                            o->Alpha += FPS_ANIMATION_FACTOR * 0.04;
                        o->Position[2] += (2.f) * FPS_ANIMATION_FACTOR;
                    }
                    else {
                        if (o->Alpha > 0.1f)
                            o->Alpha -= FPS_ANIMATION_FACTOR * 0.005f;
                        o->Position[2] -= (1.0f) * FPS_ANIMATION_FACTOR;
                    }
                }
                else if (o->SubType == 22)
                {
                    if (o->LifeTime <= 0) {
                        o->Live = false;
                    }
                    else if (o->LifeTime > 40)
                    {
                        if (o->Alpha < 1.0f)
                            o->Alpha += FPS_ANIMATION_FACTOR * 0.1f;
                        o->Position[2] += (0.5f) * FPS_ANIMATION_FACTOR;
                    }
                    else {
                        if (o->Alpha > 0.0f)
                            o->Alpha -= FPS_ANIMATION_FACTOR * 0.025f;
                        else
                            o->Live = false;
                        o->Position[2] -= (0.5f) * FPS_ANIMATION_FACTOR;
                    }

                    o->Scale += FPS_ANIMATION_FACTOR * 0.001f;
                }
                else if (o->SubType == 23)
                {
                    if (o->LifeTime <= 0) {
                        o->Live = false;
                    }
                    else if (o->LifeTime > 40)
                    {
                        if (o->Alpha < 1.0f)
                            o->Alpha += FPS_ANIMATION_FACTOR * 0.2f;
                        //o->Position[2] += (0.5f) * FPS_ANIMATION_FACTOR;

                        o->Scale += FPS_ANIMATION_FACTOR * 0.003f;
                    }
                    else
                    {
                        o->Velocity[0] *= powf(0.7f, FPS_ANIMATION_FACTOR);
                        o->Velocity[1] *= powf(0.7f, FPS_ANIMATION_FACTOR);

                        if (o->Alpha > 0.0f)
                            o->Alpha -= FPS_ANIMATION_FACTOR * (Random::Rand() % 10 * 0.01f);
                        else
                            o->Live = false;
                        o->Position[2] += (0.2f) * FPS_ANIMATION_FACTOR;

                        //o->Scale += FPS_ANIMATION_FACTOR * 0.0005f;
                    }
                    o->Rotation += (o->TurningForce[0] * 5.0f) * FPS_ANIMATION_FACTOR;
                }
                else
                {
                    Luminosity = 0.6f;
                    if (o->Target->Visible == true)
                    {
                        o->LifeTime = 50;
                    }
                    if (o->LifeTime <= 0)
                    {
                        o->Target->HiddenMesh = 0;
                        o->Live = false;
                    }

                    o->Position[2] = o->StartPosition[2] + sinf((WorldTime + o->Gravity) / 5000.0f) * 20.0f;
                }
                switch (o->SubType)
                {
                case    1:
                case    4:
                    o->Rotation = (WorldTime * 0.02f * o->TurningForce[0]) + o->StartPosition[1];
                    break;

                case    2:
                case    5:
                    o->Rotation = (WorldTime * (-0.02f) * o->TurningForce[0]) + o->StartPosition[1];
                    break;
                }
                break;

            case BITMAP_LIGHT:
                if (0 == o->SubType || 2 == o->SubType || o->SubType == 7 || o->SubType == 8)
                {
                    float fScale = (0 == o->SubType || o->SubType == 8) ? 0.5f : 4.f;
                    vec3_t vRandom;

                    if (o->SubType == 7)
                    {
                        fScale = sinf(WorldTime + o->LifeTime) * 5.f + 10.f;
                        o->Position[2] += fScale * FPS_ANIMATION_FACTOR;
                    }
                    else
                    {
                        vRandom[0] = ((float)(Random::Rand() % 2001 - 1000)) * (0.001f * 0.4f) * FPS_ANIMATION_FACTOR;
                        vRandom[1] = ((float)(Random::Rand() % 2001 - 1000)) * (0.001f * 0.4f) * FPS_ANIMATION_FACTOR;
                        vRandom[2] = 0.f;
                        VectorAdd(vRandom, g_vParticleWind, vRandom);
                        VectorScale(vRandom, fScale, vRandom);
                        VectorAdd(o->Position, vRandom, o->Position);
                        o->Position[2] += 5.f * fScale * FPS_ANIMATION_FACTOR;
                    }
                    if (0 == o->SubType || o->SubType == 8)
                    {
                        o->Scale -=  FPS_ANIMATION_FACTOR * 0.05f;
                    }
                    else if (o->SubType == 7)
                    {
                        //                        o->Scale = sin ( o->Gravity+WorldTime*0.001f )*0.2f+0.5f;
                        o->Rotation += (30.f) * FPS_ANIMATION_FACTOR;
                    }
                    else if (1 == o->SubType)
                    {
                        o->Scale *= powf(0.98f, FPS_ANIMATION_FACTOR);
                    }
                    else if (5 == o->SubType)
                    {
                        o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    }
                    else
                    {
                        o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    }
                    if (o->SubType == 7)
                    {
                        if (o->LifeTime < 10)
                        {
                            o->Light[0] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                            o->Light[1] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                            o->Light[2] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                        }
                    }
                    else
                    {
                        Vector(o->Scale, o->Scale, o->Scale, o->Light);
                    }
                    if (1 == o->SubType)
                    {
                        Vector(0.3f * o->Scale, 0.3f * o->Scale, 0.3f * o->Scale, o->Light);
                    }
                    if (5 == o->SubType)
                    {
                        Vector(0.3f * o->Scale, 0.3f * o->Scale, 0.3f * o->Scale, o->Light);
                    }
                    if (((0 == o->SubType || o->SubType == 8) && o->Scale <= 0.1f) || (o->SubType == 7 && o->Scale <= 0.1f) || (2 == o->SubType && o->Scale <= 0.3f))
                    {
                        o->LifeTime = -1;
                        o->Live = 0;
                    }
                    if (8 == o->SubType)
                    {
                        Vector(1.0f * o->Scale, 0.5f * o->Scale, 0.3f * o->Scale, o->Light);
                    }
                }
                else if (o->SubType == 6)
                {
                    float fScale = 0.5f;
                    vec3_t vRandom;
                    vRandom[0] = ((float)(Random::Rand() % 2001 - 1000)) * (0.001f * 0.4f) * FPS_ANIMATION_FACTOR;
                    vRandom[1] = ((float)(Random::Rand() % 2001 - 1000)) * (0.001f * 0.4f) * FPS_ANIMATION_FACTOR;
                    vRandom[2] = 0.f;
                    VectorScale(vRandom, fScale, vRandom);
                    VectorAdd(o->Position, vRandom, o->Position);
                    o->Position[2] += (5.f * fScale) * FPS_ANIMATION_FACTOR;
                    o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);

                    //                    Vector(o->Scale,o->Scale,o->Scale,o->Light);
                    o->Light[0] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                    if (o->Scale <= 0.1f)
                    {
                        o->LifeTime = -1;
                        o->Live = 0;
                    }
                }
                else if (1 == o->SubType)
                {
                    VectorScale(o->Light, powf(0.9f, FPS_ANIMATION_FACTOR), o->Light);
                    o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);
                }
                else if (5 == o->SubType)
                {
                    VectorScale(o->Light, powf(0.9f, FPS_ANIMATION_FACTOR), o->Light);
                    o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);
                }
                else if (3 == o->SubType)
                {
                    VectorScale(o->Light, powf(0.9f, FPS_ANIMATION_FACTOR), o->Light);
                    o->Scale *= powf(0.85f, FPS_ANIMATION_FACTOR);
                    o->Gravity += (5.f) * FPS_ANIMATION_FACTOR;

                    VectorCopy(o->Target->Position, o->Position);

                    o->Position[0] += (2.f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] -= (2.f) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 4)
                {
                    if (o->Target != NULL && o->Target->Type == MODEL_PLAYER && o->Target->Kind == KIND_PLAYER)
                    {
                        OBJECT* Owner = o->Target;
                        BMD* b = &Models[Owner->Type];

                        b->TransformPosition(Owner->BoneTransform[(int)o->Rotation], o->Angle, o->Position, false);

                        VectorAdd(o->Position, Owner->Position, o->Position);
                    }
                    else
                    {
                        o->Live = false;
                    }

                    o->Gravity += ((Random::Rand() % 40 + 60) / 100.f * 9.5f) * FPS_ANIMATION_FACTOR;
                    o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 400 + 400) / 10000.f;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;

                    o->Light[0] *= powf(1.0f / (1.35f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.35f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.35f), FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 9)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.011f;
                    if (!o->Live)
                        o->LifeTime = 0;
                    if (o->Scale <= 0.0f)
                        o->LifeTime = 0;

                    if (o->LifeTime >= 75)
                    {
                        o->Light[0] *= powf(1.05f, FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.05f, FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.05f, FPS_ANIMATION_FACTOR);
                    }
                    else
                    {
                        o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    }
                }
                else if (o->SubType == 10)
                {
                    o->Rotation -= (10) * FPS_ANIMATION_FACTOR;
                    if (o->Target != NULL)
                    {
                        if (o->Target->CurrentAction != PLAYER_SANTA_2)
                        {
                            o->Live = false;
                        }
                    }
                }
                else if (o->SubType == 11)
                {
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.0005f;
                }
                else if (o->SubType == 12)
                {
                    if (o->LifeTime > 80)
                        o->Scale += FPS_ANIMATION_FACTOR * 0.02f;
                    else
                        o->Scale -=  FPS_ANIMATION_FACTOR * 0.005f;
                }
                else if (o->SubType == 13)
                {
                    o->Position[1] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.001f;
                }
                else if (o->SubType == 14)
                {
                    VectorScale(o->Light, powf(0.98f, FPS_ANIMATION_FACTOR), o->Light);
                    o->Scale *= powf(0.95f, FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 15)
                {
                    o->StartPosition[2] += ((Random::Rand() % 10 + 5) * 0.01f) * FPS_ANIMATION_FACTOR;
                    o->Position[0] = o->StartPosition[0] + sinf(o->StartPosition[2]) * o->Gravity * 2;
                    o->Position[1] = o->StartPosition[1] + cosf(o->StartPosition[2]) * o->Gravity * 2;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->LifeTime > 20)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * 0.1f;
                        if (o->Alpha > 1.0f) o->Alpha = 1.0f;
                    }
                    else
                    {
                        o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                        if (o->Alpha > 1.0f) o->Alpha = 1.0f;
                    }
                    o->Light[0] = o->TurningForce[0] * o->Alpha;
                    o->Light[1] = o->TurningForce[1] * o->Alpha;
                    o->Light[2] = o->TurningForce[2] * o->Alpha;
                }
                break;
            case BITMAP_POUNDING_BALL:
                if (o->SubType == 0 && o->SubType == 1)
                {
                    o->Gravity += (0.004f) * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.02f;

                    o->Frame = (23 - o->LifeTime) / 6;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;

                    if (o->SubType == 1)
                    {
                        o->Light[0] = o->LifeTime / 10.f;
                        o->Light[1] = o->Light[0];
                        o->Light[2] = o->Light[0];
                    }
                }
                else if (o->SubType == 2)
                {
                    VectorCopy(o->Target->Angle, o->Angle);

                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.06f;
                    o->Position[2] += o->Gravity * 10.f * FPS_ANIMATION_FACTOR;
                    o->Light[0] = o->LifeTime / 10.f;
                    o->Light[1] = o->Light[0];
                    o->Light[2] = o->Light[0];
                }
                else if (o->SubType == 3)
                {
                    if (o->LifeTime < 15)
                    {
                        o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                    }
                    else if (o->Alpha < 1.0f)
                    {
                        o->Alpha += FPS_ANIMATION_FACTOR * (Random::Rand() % 2 + 2) * 0.1f;
                    }
                    else
                    {
                        o->Alpha = 1.0f;
                    }

                    if (o->Alpha < 0.1f)
                        o->Live = false;
                    Luminosity = o->Alpha;
                    Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                    if (o->Scale > 0)
                    {
                        o->Scale -= FPS_ANIMATION_FACTOR * (Random::Rand() % 3 + 5) * 0.01f;
                    }
                    else
                    {
                        o->Live = false;
                    }
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (3.0f) * FPS_ANIMATION_FACTOR;
                }
                break;
            case BITMAP_ADV_SMOKE:
                VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                o->Velocity[0] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                o->Velocity[1] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                o->Light[0] = (float)(o->LifeTime) / 10.f;
                o->Light[1] = o->Light[0];
                o->Light[2] = o->Light[0];
                if (o->SubType == 0)
                {
                    o->Velocity[2] += (0.3f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.07f;
                }
                else if (o->SubType == 2)
                {
                    o->Velocity[2] += (0.3f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.07f;
                }
                else if (o->SubType == 3)
                {
                    o->Velocity[1] += (0.1f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.2f;
                }

                else
                {
                    o->Velocity[2] += (0.3f) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.09f;
                }
                break;
            case BITMAP_ADV_SMOKE + 1:
                VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                o->Velocity[0] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                o->Velocity[1] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                o->Velocity[2] += (0.6f) * FPS_ANIMATION_FACTOR;
                o->Position[0] += ((float)(Random::Rand() % 4 - 2)) * FPS_ANIMATION_FACTOR;
                o->Position[1] += ((float)(Random::Rand() % 4 - 2)) * FPS_ANIMATION_FACTOR;
                o->Position[2] += ((float)(Random::Rand() % 4 - 2) * 0.8f) * FPS_ANIMATION_FACTOR;
                o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                if (o->SubType == 2)
                {
                    o->Light[0] = (float)(o->LifeTime) / 25.f * 2 - 1.f;
                    o->Light[1] = o->Light[0];
                    o->Light[2] = o->Light[0];
                }
                else
                {
                    o->Light[0] = (float)(o->LifeTime) / 25.f;
                    o->Light[1] = o->Light[0];
                    o->Light[2] = o->Light[0];
                }
                o->Rotation += (1.f + Random::Rand() % 2) * FPS_ANIMATION_FACTOR;
                break;

            case BITMAP_TRUE_FIRE:
            case BITMAP_TRUE_BLUE:
                if ((o->SubType == 1 || o->SubType == 2) && o->Target != NULL)
                {
                    if (o->Target->CurrentAction == 1)
                        o->LifeTime -= 2 * FPS_ANIMATION_FACTOR;
                }

                if (o->SubType >= 3 && o->SubType < 5 && o->Target != NULL)
                {
                    std::wstring name;
                    switch (o->SubType)
                    {
                    case 3: name = L"Monster82_LHand"; break;
                    case 4: name = L"Monster82_RHand"; break;
                    }
                    if (BoneManager::GetBonePosition(o->Target, name, TargetPosition)) {
                        vec3_t Direction;
                        VectorSubtract(o->Position, TargetPosition, Direction);

                        float length = VectorLength(Direction);
                        o->Scale -=  FPS_ANIMATION_FACTOR * (length * 0.003f);
                        o->Light[0] -= ((length * 0.08f)) * FPS_ANIMATION_FACTOR;
                        o->Light[1] -= ((length * 0.08f)) * FPS_ANIMATION_FACTOR;
                        o->Light[2] -= ((length * 0.08f)) * FPS_ANIMATION_FACTOR;
                    }
                }

                if (o->SubType == 8)
                {
                    vec3_t vPos, vRelativePos;
                    if (o->Target != NULL)
                    {
                        BMD* pModel = &Models[o->Target->Type];
                        VectorCopy(o->Target->Position, pModel->BodyOrigin);
                        Vector(6.f, 6.f, 0.f, vRelativePos);
                        pModel->TransformPosition(o->Target->BoneTransform[20], vRelativePos, vPos, true);
                    }

                    o->Position[0] = vPos[0];
                    o->Position[1] = vPos[1];
                }

                if (o->SubType == 7)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.1f;
                    o->Position[2] += (2.0f) * FPS_ANIMATION_FACTOR;
                }
                else
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.02f;

                if (o->Scale < 0)
                    o->Scale = 0.f;

                o->Velocity[0] *= powf(0.95f, FPS_ANIMATION_FACTOR);
                o->Velocity[1] *= powf(0.95f, FPS_ANIMATION_FACTOR);

                if (o->Type == 6)
                    o->Position[2] += (2.0f) * FPS_ANIMATION_FACTOR;
                else
                    o->Position[2] += (1.f) * FPS_ANIMATION_FACTOR;

                o->Light[0] = (float)(o->LifeTime) / 25.f;
                o->Light[1] = o->Light[0];
                o->Light[2] = o->Light[0];
                break;

            case BITMAP_HOLE:
                o->Rotation += (5.f) * FPS_ANIMATION_FACTOR;
                if (o->LifeTime < 20)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.08f;
                    if (o->LifeTime < 10)
                    {
                        o->Light[0] *= powf(1.0f / (1.3f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.3f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.3f), FPS_ANIMATION_FACTOR);
                    }
                }
                else if (o->LifeTime < 30)
                {
                    o->Light[0] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                }
                break;
            case BITMAP_WATERFALL_1:
                o->Scale -=  FPS_ANIMATION_FACTOR * 0.005f;
                if (o->LifeTime < 5)
                {
                    o->Light[0] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                }
                else if (o->LifeTime > 20)
                {
                    o->Light[0] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                }
                o->Velocity[2] += (0.1f) * FPS_ANIMATION_FACTOR;

                if (o->SubType == 1)
                {
                    if (o->Light[0] > 0.5f)
                    {
                        Vector(0.5f, 0.5f, 0.5f, o->Light);
                    }
                    o->Rotation += FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.01f;
                    o->Velocity[2] -= (0.4f) * FPS_ANIMATION_FACTOR;
                }
                break;

            case BITMAP_WATERFALL_5:
                if (o->SubType == 0)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.005f;
                    o->Velocity[2] += (0.1f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 1)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.1f;
                    o->Position[0] += (Random::Rand() % 10 - 5.f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (Random::Rand() % 10 - 5.f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 2)
                {
                    if (o->Scale < 1.0f)
                        o->Scale += FPS_ANIMATION_FACTOR * 0.1f;
                    o->Position[0] += (Random::Rand() % 10 - 5.f) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (Random::Rand() % 10 - 5.f) * FPS_ANIMATION_FACTOR;
                    o->Velocity[2] -= (1.0f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 3)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.005f;
                    o->Rotation += (4.f) * FPS_ANIMATION_FACTOR;
                    o->Velocity[2] += (0.1f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 4)
                {
                    o->Position[0] += ((float)(cos(o->Angle[2]) * 20.0f)) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += ((float)(sin(o->Angle[2]) * 20.0f)) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (1) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 5)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.005f;
                    o->Velocity[2] += (0.1f) * FPS_ANIMATION_FACTOR;
                }
                else if (o->SubType == 7)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.005f;
                    o->Rotation += (1) * FPS_ANIMATION_FACTOR;
                    o->Position[0] += (o->Velocity[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->Velocity[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += (o->Velocity[2]) * FPS_ANIMATION_FACTOR;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 8)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Velocity[2] -= (0.6f) * FPS_ANIMATION_FACTOR;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 9)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.005f;
                    o->Velocity[2] += (0.1f) * FPS_ANIMATION_FACTOR;
                }

                if (o->LifeTime < 8)
                {
                    o->Light[0] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                }
                else if (o->LifeTime > 20)
                {
                    o->Light[0] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                }
                break;

            case BITMAP_PLUS:
                o->Scale -=  FPS_ANIMATION_FACTOR * 0.01f;
                o->Position[0] += (Random::Rand() % 2 - 1) * FPS_ANIMATION_FACTOR;
                o->Position[1] += (Random::Rand() % 2 - 1) * FPS_ANIMATION_FACTOR;
                o->Position[2] += (2.f) * FPS_ANIMATION_FACTOR;

                o->Light[0] = o->LifeTime / 20.f;
                o->Light[1] = o->LifeTime / 20.f;
                o->Light[2] = o->LifeTime / 20.f;
                break;

            case BITMAP_WATERFALL_2:
                if (o->SubType == 5)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                    o->Velocity[2] += (0.1f) * FPS_ANIMATION_FACTOR;

                    o->Position[0] += (o->Velocity[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->Velocity[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR + o->Velocity[2];

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }

                o->Scale += FPS_ANIMATION_FACTOR * 0.03f;
                o->Velocity[0] = (Random::Rand() % 20 - 10) * 0.1f;
                o->Velocity[1] = (Random::Rand() % 20 - 10) * 0.1f;
                o->Velocity[2] += (0.1f) * FPS_ANIMATION_FACTOR;
                if (o->LifeTime < 10)
                {
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                }

                if (o->SubType == 1)
                {
                    o->Light[0] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.05f), FPS_ANIMATION_FACTOR);
                }
                if (o->SubType == 3)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.038f;
                    o->Velocity[2] -= (0.02f) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.02f), FPS_ANIMATION_FACTOR);
                }
                if (o->SubType == 4)
                {
                    o->Rotation -= (1.1f) * FPS_ANIMATION_FACTOR;
                }
                if (o->SubType == 6)
                {
                    o->Gravity += ((Random::Rand() % 5 + 1.5f * (o->LifeTime / 5.0f))) * FPS_ANIMATION_FACTOR;

                    o->Velocity[0] += (1) * FPS_ANIMATION_FACTOR;

                    o->Velocity[0] -= (100 * (20.0f / o->LifeTime)) * FPS_ANIMATION_FACTOR;
                    o->Rotation += (50.f) * FPS_ANIMATION_FACTOR;
                    AngleMatrix(o->Angle, Matrix);
                    VectorRotate(o->Velocity, Matrix, TargetPosition);
                    VectorAdd(o->StartPosition, TargetPosition, o->Position);
                    o->Scale += (1.0 / o->LifeTime) * 2.0f * FPS_ANIMATION_FACTOR;

                    o->Light[0] *= powf(0.8f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(0.77f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(0.77f, FPS_ANIMATION_FACTOR);

                    VectorCopy(o->StartPosition, o->Position);
                    o->StartPosition[2] = o->StartPosition[2] + Random::Rand() % 5 + 10.0f;
                    o->Position[2] = o->StartPosition[2] + o->Gravity;
                }
                break;

            case BITMAP_WATERFALL_3:
            case BITMAP_WATERFALL_4:
                if (o->SubType == 2)
                {
                    o->Position[0] += ((float)(cos(o->Angle[2]) * 20.0f)) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += ((float)(sin(o->Angle[2]) * 20.0f)) * FPS_ANIMATION_FACTOR;
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Rotation += (1) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 3)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.005f;
                    o->Velocity[2] -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 5)
                {
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 6)
                {
                    o->Position[2] += o->Gravity * FPS_ANIMATION_FACTOR;
                    o->Gravity += (0.05f) * FPS_ANIMATION_FACTOR;

                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.01f;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 7)
                {
                    o->Velocity[2] += (0.01f) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(0.97f, FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 8)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Velocity[2] -= (0.6f) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 10)
                {
                    o->Position[0] += (o->Velocity[0]) * FPS_ANIMATION_FACTOR;
                    o->Position[1] += (o->Velocity[1]) * FPS_ANIMATION_FACTOR;
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 11)
                {
                    VectorAddScaled(o->Position, o->Velocity, o->Position, FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.01f;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }
                else if (o->SubType == 12)
                {
                    o->Rotation += (((int)WorldTime % 360) * 0.01f) * FPS_ANIMATION_FACTOR;
                    o->Scale *= powf(0.92f, FPS_ANIMATION_FACTOR);
                    o->Light[0] *= powf(0.92f, FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(0.92f, FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(0.92f, FPS_ANIMATION_FACTOR);
                    o->Alpha *= powf(0.8f, FPS_ANIMATION_FACTOR);

                    break;
                }
                else if (o->SubType == 13)
                {
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    o->Scale += FPS_ANIMATION_FACTOR * 0.001f;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);

                    break;
                }
                else if (o->SubType == 14)
                {
                    o->Scale += FPS_ANIMATION_FACTOR * 0.05f;
                    o->Velocity[2] -= (0.6f) * FPS_ANIMATION_FACTOR;
                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 15)
                {
                    o->Position[2] -= (o->Gravity) * FPS_ANIMATION_FACTOR;
                    o->Gravity -= (0.05f) * FPS_ANIMATION_FACTOR;
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.05f;
                    //o->Velocity[2] -= (0.05f) * FPS_ANIMATION_FACTOR;

                    o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                    break;
                }
#ifdef ASG_ADD_MAP_KARUTAN
                else if (o->SubType == 16)
                {
                    o->Scale -=  FPS_ANIMATION_FACTOR * 0.005f;
                    o->Velocity[2] -= (0.1f) * FPS_ANIMATION_FACTOR;
                    if (o->LifeTime < 8)
                    {
                        o->Light[0] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.0f / (1.2f), FPS_ANIMATION_FACTOR);
                    }
                    else if (o->LifeTime > 20)
                    {
                        o->Light[0] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                        o->Light[1] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                        o->Light[2] *= powf(1.1f, FPS_ANIMATION_FACTOR);
                    }
                    break;
                }
#endif	// ASG_ADD_MAP_KARUTAN
                o->Scale += FPS_ANIMATION_FACTOR * 0.005f;
                o->Velocity[2] -= (2.5f) * FPS_ANIMATION_FACTOR;
                o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                break;

            case BITMAP_SHOCK_WAVE:
            {
                if (o->SubType == 3)
                {
                    o->Light[0] *= powf(1.0f / (1.8f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.8f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.8f), FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.3f;
                }
                else if (o->SubType == 0)
                {
                    o->Light[0] *= powf(1.0f / (1.5f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.5f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.5f), FPS_ANIMATION_FACTOR);
                    o->Scale += FPS_ANIMATION_FACTOR * 0.8f;
                }
                if (o->SubType == 4)
                {
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.001f;
                    if (o->Alpha <= 0.0f) o->Live = false;
                    o->Light[0] *= powf(1.0f / (1.01f), FPS_ANIMATION_FACTOR);
                    o->Light[1] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    o->Light[2] *= powf(1.0f / (1.03f), FPS_ANIMATION_FACTOR);
                    o->Scale += (o->Gravity * 0.015f) * FPS_ANIMATION_FACTOR;
                    o->Gravity += (2.4f) * FPS_ANIMATION_FACTOR;
                }
            }
            break;
            case BITMAP_CURSEDTEMPLE_EFFECT_MASKER:
            {
                o->Light[0] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                o->Light[1] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);
                o->Light[2] *= powf(1.0f / (1.1f), FPS_ANIMATION_FACTOR);

                o->Scale += FPS_ANIMATION_FACTOR * 0.02f;

                if (o->SubType == 0)
                {
                    vec3_t Light;
                    Vector(0.8f, 0.3f, 0.3f, Light);
                    if (rand_fps_check(2))
                        CreateParticle(BITMAP_CURSEDTEMPLE_EFFECT_MASKER, o->StartPosition, o->Angle, Light, 1, 1.3f);
                }
            }
            break;
            case BITMAP_RAKLION_CLOUDS:
            {
                const	float FORCESCALAR = 13.0f;
                const	float SCALEFACTOR = 0.065f;
                const	float LIGHTDIVIDEDFACTOR = 1.6f;
                const	float EPSILON_ = 0.01f;

                vec3_t	vForceVec_, vForceVec;
                float	fForceScalar;	fForceScalar = FORCESCALAR;

                float	MatRotation[3][4];
                vForceVec_[0] = 0.0f; vForceVec_[1] = -1.0f; vForceVec_[2] = 0.0f;

                AngleMatrix(o->Angle, MatRotation);
                VectorRotate(vForceVec_, MatRotation, vForceVec);
                vForceVec[0] = vForceVec[0] * fForceScalar;
                vForceVec[1] = vForceVec[1] * fForceScalar;
                vForceVec[2] = vForceVec[2] * fForceScalar;

                VectorAdd(o->Position, vForceVec, o->Position);
                o->Scale = o->Scale + SCALEFACTOR;
                o->Light[0] = o->Light[0] / LIGHTDIVIDEDFACTOR;
                o->Light[1] = o->Light[1] / LIGHTDIVIDEDFACTOR;
                o->Light[2] = o->Light[2] / LIGHTDIVIDEDFACTOR;
                //o->Alpha	= o->Alpha / LIGHTDIVIDEDFACTOR;

                if (o->Light[0] + o->Light[1] + o->Light[2] <= EPSILON_)
                {
                    o->Live = false;
                }

                if (rand_fps_check(10))
                {
                    const	float BASERANGE_SHINYSTAR = 70.0f * o->Scale;
                    float	fRand1, fRand2, fRand3;
                    vec3_t	v3Pos_ShinyStar, v3OffsetPos_ShinyStar;

                    fRand1 = (float)((Random::Rand() % 2000) - 1000) * 0.001f;
                    fRand2 = (float)((Random::Rand() % 2000) - 1000) * 0.001f;
                    fRand3 = (float)((Random::Rand() % 2000) - 1000) * 0.001f;

                    v3OffsetPos_ShinyStar[0] = BASERANGE_SHINYSTAR * fRand1;
                    v3OffsetPos_ShinyStar[1] = BASERANGE_SHINYSTAR * fRand2;
                    v3OffsetPos_ShinyStar[2] = BASERANGE_SHINYSTAR * fRand3;

                    VectorAdd(o->Position, v3OffsetPos_ShinyStar, v3Pos_ShinyStar);
                    CreateParticle(BITMAP_SHINY + 6, v3Pos_ShinyStar, o->Angle, o->Light, 0, 0.5f);
                }
            }
            break;
            case BITMAP_CHROME2:
            {
                if (o->Scale > 0) o->Scale -= FPS_ANIMATION_FACTOR * 0.1f;
                else o->Scale = 0;

                o->Rotation += (1.0f) * FPS_ANIMATION_FACTOR;
                o->Alpha -= FPS_ANIMATION_FACTOR * 0.05f;
                if (o->Target != NULL)
                {
                    o->Position[0] = o->Target->Position[0] - o->StartPosition[0];
                    o->Position[1] = o->Target->Position[1] - o->StartPosition[1];
                    o->Position[2] = o->Target->Position[2] - o->StartPosition[2];
                }
            }
            break;
            case BITMAP_AG_ADDITION_EFFECT:
            {
                if (o->LifeTime < 10)
                    o->Alpha -= FPS_ANIMATION_FACTOR * 0.1f;
                else
                    o->Alpha = 0.7f;

                if (o->Alpha < 0.1f)
                    o->Live = false;

                Luminosity = o->Alpha;
                Vector(o->TurningForce[0] * Luminosity, o->TurningForce[1] * Luminosity, o->TurningForce[2] * Luminosity, o->Light);
                vec3_t Temp_Pos;

                BMD* b = &Models[o->Target->Type];
                b->TransformByObjectBone(Temp_Pos, o->Target, 18);

                if (o->SubType == 0)
                {
                    o->Scale *= powf(1.05f, FPS_ANIMATION_FACTOR);
                    Temp_Pos[2] -= 10.0f;
                }
                else if (o->SubType == 1)
                {
                    o->Scale *= powf(1.02f, FPS_ANIMATION_FACTOR);
                    Temp_Pos[2] += 10.0f;
                }
                else if (o->SubType == 2)
                {
                    o->Scale *= powf(1.03f, FPS_ANIMATION_FACTOR);
                    Temp_Pos[2] += 25.0f;
                }
                VectorCopy(Temp_Pos, o->Position);

                if (!o->Live && g_isCharacterBuff(o->Target, eBuff_AG_Addition))
                {
                    float _Scale = (Random::Rand() % 20 + 20.0f) / 50.0f;
                    if (o->SubType == 0)
                        CreateParticleFpsChecked(BITMAP_AG_ADDITION_EFFECT, Temp_Pos, o->Angle, o->Light, 0, 1.0f, o->Target);
                    else if (o->SubType == 1)
                        CreateParticleFpsChecked(BITMAP_AG_ADDITION_EFFECT, Temp_Pos, o->Angle, o->Light, 1, 1.0f, o->Target);
                    else if (o->SubType == 2)
                        CreateParticleFpsChecked(BITMAP_AG_ADDITION_EFFECT, Temp_Pos, o->Angle, o->Light, 2, 1.0f, o->Target);
                }
            }
            break;
            case BITMAP_SBUMB:
            {
                o->Frame = 4 - o->LifeTime;
            }
            break;
            case BITMAP_DAMAGE1:
            {
                o->Scale *= powf(1.2f, FPS_ANIMATION_FACTOR);
                VectorScale(o->Light, powf(0.8f, FPS_ANIMATION_FACTOR), o->Light);
            }
            break;
            case BITMAP_SWORD_EFFECT_MONO:
            {
                if (o->SubType == 1)
                {
                    o->Scale *= powf(0.8f, FPS_ANIMATION_FACTOR);
                }
                else if (o->SubType == 0)
                {
                    o->Scale *= powf(1.2f, FPS_ANIMATION_FACTOR);
                }
                if (o->Scale > 6.0f)
                {
                    o->SubType = 1;
                    break;
                }
                else if (o->SubType == 1)
                {
                    if (o->Scale < 1)
                    {
                        o->Live = false;
                        break;
                    }
                }

                VectorScale(o->Light, powf(0.94f, FPS_ANIMATION_FACTOR), o->Light);
            }
            break;
            case BITMAP_DAMAGE2:
            {
                o->Scale *= powf(1.2f, FPS_ANIMATION_FACTOR);
                VectorScale(o->Light, powf(0.55f, FPS_ANIMATION_FACTOR), o->Light);
            }
            break;
            }
        }
    }

    // Damage numbers brighten each frame, as their draw brightened them.
    for (int i = 0; i < MAX_PARTICLES; ++i)
    {
        if (Particles[i].Live && Particles[i].Type == BITMAP_DAMAGE1)
            VectorScale(Particles[i].Light, 2.0f, Particles[i].Light);
    }
}

namespace
{
    bool ShouldRenderParticle(const PARTICLE* particle, BYTE pass)
    {
        if (!particle->Live) return false;
        if (pass == 1) return particle->Position[2] <= 350.f;
        if (pass == 2) return particle->Position[2] > 300.f;
        return true;
    }

    bool DrawCaseOverridesBlend(int type)
    {
        switch (type)
        {
        case BITMAP_CLUD64:
        case BITMAP_TWINTAIL_WATER:
        case BITMAP_SMOKE:
        case BITMAP_SMOKE + 1:
        case BITMAP_SMOKE + 3:
        case BITMAP_SMOKE + 4:
        case BITMAP_ADV_SMOKE + 1:
        case BITMAP_FIRE:
        case BITMAP_FIRE + 2:
        case BITMAP_FIRE + 3:
        case BITMAP_LIGHT + 2:
        case BITMAP_CLOUD:
        case BITMAP_SPARK:
        case BITMAP_SMOKELINE2:
            return true;
        default:
            return false;
        }
    }

    bool IsParticleReorderable(const PARTICLE* particle)
    {
        const bool changesDepth = (particle->Type == BITMAP_LIGHT && particle->SubType == 6)
            || (particle->Type == BITMAP_EXPLOTION && particle->SubType == 5);
        if (changesDepth || DrawCaseOverridesBlend(particle->Type)) return false;

        const BITMAP_t* bitmap = Bitmaps.GetTexture(particle->TexType);
        return bitmap != nullptr && bitmap->Components == 3;
    }

    std::size_t BuildParticleDrawOrder(BYTE pass, Render::Effects::DrawOrder::Entry* entries)
    {
        std::size_t count = 0;
        for (int particleIndex = 0; particleIndex < MAX_PARTICLES; particleIndex++)
        {
            const PARTICLE* particle = &Particles[particleIndex];
            if (!ShouldRenderParticle(particle, pass)) continue;

            entries[count++] = { particleIndex, particle->TexType, IsParticleReorderable(particle) };
        }
        return count;
    }
}

namespace
{
using Render::EffectDrawing::Blend;
using Render::EffectDrawing::Sprite;
using Render::EffectDrawing::Toggle;
} // namespace

// The sprites and state changes one particle draws with, given its quad size and its slot (some alternate by slot).
void DescribeParticle(const PARTICLE& particle, int i, float Width, float Height,
                      Render::EffectDrawing::EffectDrawer& out)
{
    const PARTICLE* o = &particle;
    int Frame;
    switch (o->Type)
    {
    case BITMAP_WATERFALL_1:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;

    case BITMAP_BUBBLE:
        Frame = o->Frame % 9;
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, 0.f, Frame % 3 * 0.25f + 0.005f,
                              Frame / 3 * 0.25f + 0.005f, 0.25f - 0.01f, 0.25f - 0.01f));
        break;
    case BITMAP_SPOT_WATER:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height * 0.125, o->Light, o->Angle[0], 0.f,
                              o->Frame % 8 * 0.125f, 1.f, 0.125f));
        break;

    case BITMAP_SPARK + 2:
        if (o->SubType == 0 || o->SubType == 2 || o->SubType == 3)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, 0.f, o->Frame % 2 * 0.5f,
                                  o->Frame / 2 * 0.5f, 0.5f, 0.5f));
        }
        break;

    case BITMAP_EXPLOTION_MONO:
    case BITMAP_EXPLOTION:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, 0.f, o->Frame % 4 * 0.25f + 0.005f,
                              o->Frame / 4 * 0.25f + 0.005f, 0.25f - 0.01f, 0.25f - 0.01f));
        break;
    case BITMAP_EXPLOTION + 1:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width * 0.25f, Height, o->Light, o->Angle[0],
                              o->Frame % 4 * 0.25f, 0.f, 0.25f, 1.f));
        break;
    case BITMAP_SUMMON_SAHAMUTT_EXPLOSION:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, 0.f, o->Frame % 4 * 0.25f + 0.005f,
                              o->Frame / 4 * 0.25f + 0.005f, 0.25f - 0.01f, 0.25f - 0.01f));
        break;
    case BITMAP_CLUD64:
    {
        if (o->SubType == 0 || o->SubType == 5 || o->SubType == 11)
        {
            out.SetState({.blend = Blend::Subtract});
        }

        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
    }
    break;
    case BITMAP_TORCH_FIRE:
    {
        vec3_t vPos;
        VectorCopy(o->Position, vPos);
        for (int i = 0; i < 3; ++i)
        {
            out.DrawSprite(Sprite(o->Type, vPos, Width, Height, o->Light, o->Rotation));
            vPos[2] -= 10.f;
        }
    }
    break;
    case BITMAP_GHOST_CLOUD1:
    case BITMAP_GHOST_CLOUD2:
    {
        out.DrawSprite(Sprite(o->Type, o->Position, Width, Height, o->Light, o->Rotation));
    }
    break;
    case BITMAP_LIGHT + 3:
    {
        out.DrawSprite(Sprite(o->Type, o->Position, Width, Height, o->Light, o->Rotation));
    }
    break;
    case BITMAP_TWINTAIL_WATER:
    {
        out.SetState({.blend = Blend::Glow});
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
    }
    break;
    case BITMAP_SMOKE:
        if (o->SubType == 2 || o->SubType == 5 || o->SubType == 12 || o->SubType == 14 || o->SubType == 15 ||
            o->SubType == 20 || o->SubType == 21 || o->SubType == 29)
            out.SetState({.blend = Blend::Subtract});
        if (o->SubType == 37 || o->SubType == 38 || o->SubType == 59)
            out.SetState({.blend = Blend::Subtract});
        if (o->SubType == 6)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light));
        }
        else
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        break;
    case BITMAP_SMOKE + 1:
    case BITMAP_SMOKE + 4:
        out.SetState({.blend = Blend::Blend3});
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_ADV_SMOKE + 1:
        if (o->SubType == 2)
        {
            out.SetState({.additiveTexture = Toggle::On});
            out.SetState({.blend = Blend::Blend3});
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
            out.SetState({.additiveTexture = Toggle::Off});
        }
        else
        {
            out.SetState({.blend = Blend::Blend3});
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        break;
    case BITMAP_SMOKE + 3:
        if (o->SubType == 3 || o->SubType == 4)
        {
            out.SetState({.blend = Blend::Subtract});
        }
        else
        {
            out.SetState({.blend = Blend::Blend3});
        }
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_LIGHTNING:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width * 0.25f, Height, o->Light, o->Angle[0],
                              o->Frame % 4 * 0.25f, 0.f, 0.25f, 1.f));
        break;
    case BITMAP_BLOOD + 1:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, 0.f, o->Frame % 2 * 0.5f,
                              o->Frame / 2 * 0.5f, 0.5f, 0.5f));
        break;
    case BITMAP_CHROME_ENERGY2:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width * 0.25f, Height, o->Light, o->Rotation,
                              o->Frame % 4 * 0.25f, 0.f, 0.25f, 1.f));
        break;
    case BITMAP_FIRE_CURSEDLICH:
    case BITMAP_FIRE_HIK2_MONO:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_LEAF_TOTEMGOLEM:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_FIRE:
    case BITMAP_FIRE + 2:
    case BITMAP_FIRE + 3:
        if (o->SubType == 17 || o->SubType == 5 || o->SubType == 7 || o->SubType == 8 || o->SubType == 11 ||
            o->SubType == 12 || o->SubType == 13)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width * 0.25f, Height, o->Light, o->Rotation,
                                  o->Frame % 4 * 0.25f, 0.f, 0.25f, 1.f));
        }
        else if (o->SubType == 18)
        {
            out.SetState({.blend = Blend::Blend3});
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        else if (o->SubType == 14 || o->SubType == 15)
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        else
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width * 0.25f, Height, o->Light, o->Angle[0],
                                  o->Frame % 4 * 0.25f, 0.f, 0.25f, 1.f));
        }
        break;
    case BITMAP_FIRECRACKER:
    {
        int iCount = i % 8 + 22;
        vec3_t Position;
        vec3_t Light;
        int iTemp = o->LifeTime / 4 + o->SubType;
        // int iTemp = 0;
        int iColor = iTemp / 10;
        int iColorChange = iTemp % 10;
        for (int j = iCount; j >= 0; --j)
        {
            for (int k = 0; k < 3; ++k)
            {
                Position[k] = o->Position[k] - (float)j * o->Velocity[k] * 0.1f;
                Light[k] =
                    (float)(std::min<int>(iCount - j, 10)) *
                    (o->Light[(k + iColor) % 3] * (10 - iColorChange) + o->Light[(k + iColor + 1) % 3] * iColorChange) *
                    ((float)std::min<int>(o->LifeTime, 10) * 0.001f);
            }
            out.DrawSprite(Sprite(o->TexType, Position, Width, Height, Light, o->Rotation));
        }
    }
    break;
    case BITMAP_FLARE:
        if (o->SubType == 11)
        {
            BITMAP_t* pBitmap = Bitmaps.GetTexture(o->TexType);
            Width = pBitmap->Width * 0.5f * o->Scale;
            Height = pBitmap->Height * 0.4f;

            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        else if (o->SubType != 4)
        {
            if (o->LifeTime != 60)
                out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        else
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        break;
    case BITMAP_FLARE_BLUE:
        if (o->SubType == 0)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        else if (o->SubType == 1)
        {
            BITMAP_t* pBitmap = Bitmaps.GetTexture(o->TexType);
            Width = pBitmap->Width * 0.2f * o->Scale;
            Height = pBitmap->Height * 0.3f;
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        break;
    case BITMAP_FLARE + 1:
        if (o->SubType == 0)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        break;
    case BITMAP_LIGHT + 2:
        if (o->SubType == 3 || o->SubType == 4 || o->SubType == 6) // || o->SubType == 7)
        {
            out.SetState({.blend = Blend::Subtract});
        }
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_MAGIC + 1:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_CLOUD:
    {
        float rotation = o->Rotation;
        switch (o->SubType)
        {
        case 10:
        case 12:
        case 7:
        case 14:
        case 16:
            out.SetState({.blend = Blend::Subtract});
            break;
        case 0:
        case 8:
        case 3:
        case 18:
            if ((i % 2) == 0)
            {
                rotation = (WorldTime * 0.02f * o->TurningForce[0]) + o->StartPosition[1];
            }
            else
            {
                rotation = (WorldTime * (-0.02f) * o->TurningForce[0]) + o->StartPosition[1];
            }
            break;
        }
        if (o->SubType == 8 || o->SubType == 9 || o->SubType == 20 || o->SubType == 21)
        {
            vec3_t Light;
            Light[0] = o->Light[0] * o->Alpha;
            Light[1] = o->Light[1] * o->Alpha;
            Light[2] = o->Light[2] * o->Alpha;
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, Light, rotation));
        }
        else if (o->SubType == 17)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, rotation));
        }
        else if (o->SubType == 18)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, rotation));
        }
        else if (o->SubType == 19)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, rotation));
        }
        else
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, rotation));
        break;
    }
    case BITMAP_SPARK:
        if (o->SubType == 10)
            out.SetState({.blend = Blend::Subtract});
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_FLAME:
        if (o->SubType == 11)
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        else
        {
            out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        }
        break;
    case BITMAP_CURSEDTEMPLE_EFFECT_MASKER:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_SHINY + 6:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        out.DrawSprite(Sprite(BITMAP_LIGHT, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_SMOKELINE2:
    {
        if (o->SubType == 3)
        {
            out.SetState({.blend = Blend::Subtract});
        }
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
    }
    break;
    case BITMAP_SBUMB:
    {
        // Subtype 1 (Phoenix Shot's blows) is drawn nearer the eye, so the body it lands on
        // doesn't hide it: along the view axis of the pass drawing it (g_Camera.Matrix, which
        // RenderSprite faces the quad with; its third row points back at the eye).
        constexpr float BlowNearer = 70.f;
        vec3_t at;
        VectorCopy(o->Position, at);
        if (o->SubType == 1)
        {
            VectorMA(at, BlowNearer, g_Camera.Matrix[2], at);
        }
        out.DrawSprite(Sprite(o->TexType, at, Width * 0.25f, Height, o->Light, 0.0f, o->Frame % 4 * 0.25f + 0.005f,
                              0.0f, 0.25f - 0.01f, 1.0f));
    }
    break;
    case BITMAP_DAMAGE1:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    case BITMAP_SWORD_EFFECT_MONO:
    {
        vec3_t vPos;
        VectorCopy(o->Position, vPos);
        vPos[2] += (31.0f * o->Scale);
        out.DrawSprite(Sprite(o->TexType, vPos, Width * 0.9f, Height * 1.1f, o->Light, o->Rotation));
    }
    break;
    case BITMAP_DAMAGE2:
    {
        vec3_t vLight;
        VectorCopy(o->Light, vLight);
        VectorScale(vLight, 1.4f, vLight);
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, vLight, o->Rotation));
    }
    break;
    case BITMAP_TRUE_FIRE:
    default:
        out.DrawSprite(Sprite(o->TexType, o->Position, Width, Height, o->Light, o->Rotation));
        break;
    }
}

void RenderParticles(BYTE byRenderOneMore)
{
    // As RenderSprites: without the option window (a test, the editor's preview before the UI) every effect draws.
    if (g_pOption && !g_pOption->GetRenderAllEffects())
    {
        return;
    }
    if (IsParticlesDisabledDebug())
    {
        return;
    }

    using Render::Effects::DrawOrder::Entry;
    static Entry drawOrder[MAX_PARTICLES];
    static Entry drawOrderScratch[MAX_PARTICLES];

    // A preview view's capture draws its particles whatever the world's camera sees (design 7a).
    const bool cullOffscreen = !IsEffectCullingDisabledDebug() && !Render::Effects::PreviewSlots::IsCapturing();
    const bool sortDraws = GameConfig::GetInstance().GetSortParticleDraws();
    std::size_t drawCount = MAX_PARTICLES;
    if (sortDraws)
    {
        drawCount = BuildParticleDrawOrder(byRenderOneMore, drawOrder);
        Render::Effects::DrawOrder::GroupByTexture(drawOrder, drawCount, drawOrderScratch);
    }

    Render::EffectDrawing::EffectDrawer& out = Render::EffectDrawing::ActiveEffectDrawer();
    for (std::size_t drawIndex = 0; drawIndex < drawCount; drawIndex++)
    {
        const int i = sortDraws ? drawOrder[drawIndex].particleIndex : static_cast<int>(drawIndex);
        const PARTICLE* o = &Particles[i];
        if (o->Live && Render::Effects::PreviewSlots::Draws(Render::Effects::PreviewSlots::List::Particle, i))
        {
            if (byRenderOneMore == 1)
            {
                if (o->Position[2] > 350.f) continue;
            }
            else if (byRenderOneMore == 2)
            {
                if (o->Position[2] <= 300.f) continue;
            }

            BITMAP_t* pBitmap = Bitmaps.GetTexture(o->TexType);
            float Width = pBitmap->Width * o->Scale;
            float Height = pBitmap->Height * o->Scale;

            // The depth test these two set stays for the particles after them, so they set it
            // whether or not they are drawn.
            if (o->Type == BITMAP_LIGHT && o->SubType == 6)
            {
                out.SetState({.depthTest = Toggle::On});
            }
            if (o->Type == BITMAP_EXPLOTION && o->SubType == 5)
            {
                out.SetState({.depthTest = Toggle::Off});
            }
            // The margin covers the few types drawn a little off their position. Damage numbers
            // brighten on every draw and firecrackers trail far behind theirs, so those always draw.
            if (cullOffscreen && o->Type != BITMAP_DAMAGE1 && o->Type != BITMAP_FIRECRACKER &&
                !TestFrustrum(o->Position, std::max(Width, Height) + 50.f))
            {
                FrameProfiler::Count(FrameProfiler::Counter::ParticlesCulled);
                continue;
            }
            if (pBitmap->Components == 3)
            {
                out.SetState({.blend = Blend::Glow});
            }
            else
            {
                out.SetState({.blend = Blend::AlphaTestKeepDepthMask});
            }

            DescribeParticle(*o, i, Width, Height, out);
        }
    }
}
