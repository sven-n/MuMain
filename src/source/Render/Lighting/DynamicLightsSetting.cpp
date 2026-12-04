#include "stdafx.h"

#include "Render/Lighting/DynamicLightsSetting.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Render/Lighting/EnhancedLightingSetting.h"
#include "Render/Look/LookProfileSetting.h"
#include "Render/Lighting/SunShadow.h"
#include "Render/Renderer/MuRenderer.h"
#include "World/MapInfra/MapManager.h"
#include "Scenes/SceneCore.h"

namespace Render::Lighting
{
namespace
{
bool s_dynamicLightsEnabled = false;
bool s_sunlightEnabled = false;
} // namespace

void SetDynamicLightsEnabled(bool enabled)
{
    s_dynamicLightsEnabled = enabled;
    if (enabled && !EnhancedLightingActive())
    {
        mu::log::Get("render")->info("Enhanced dynamic lights on (applied once Enhanced lighting is on)");
        return;
    }
    mu::log::Get("render")->info("Enhanced dynamic lights {}", enabled ? "on" : "off");
}

bool DynamicLightsActive()
{
    return s_dynamicLightsEnabled && EnhancedLightingActive();
}

void SetSunlightEnabled(bool enabled)
{
    s_sunlightEnabled = enabled;
    mu::log::Get("render")->info("Enhanced sunlight {}", enabled ? "on" : "off");
}

bool SunlightActive()
{
    return s_sunlightEnabled && DynamicLightsActive();
}

namespace
{
std::optional<FrameSunDirections> s_frameSun;
FrameShadowLook s_frameShadowLook;
bool s_frameSunShadowsWanted = false;
bool s_frameSunShadows = false;
} // namespace

bool SunShadowsWanted()
{
    return s_frameSunShadowsWanted;
}

bool SunShadowsActive()
{
    return s_frameSunShadows;
}

float SunShadowShare()
{
    return s_frameSunShadows ? s_frameShadowLook.sunShadowStrength : 0.f;
}

const FrameShadowLook& FrameShadowValues()
{
    return s_frameShadowLook;
}

std::optional<FrameSunDirections> FrameSun()
{
    return s_frameSun;
}

void UpdateFrameSun()
{
    using Data::Maps::LookValue;
    s_frameShadowLook = {static_cast<float>(Render::Look::Value(LookValue::GroundShadowAngle)),
                         static_cast<float>(Render::Look::Value(LookValue::FlatSunShadow)),
                         static_cast<float>(Render::Look::Value(LookValue::SunShadowStrength)),
                         static_cast<std::size_t>(Render::Look::Value(LookValue::GroundShadowLights))};
    s_frameSun.reset();
    s_frameSunShadowsWanted = false;
    s_frameSunShadows = false;
    if (!SunlightActive())
    {
        return;
    }
    const float fall = gMapManager.InBattleCastle() ? kSunShadowFallBattleCastle : kSunShadowFall;
    s_frameSun =
        FrameSunDirections{SunDirection(s_frameShadowLook.shadowAngle, fall), SunDirection(kBakedSunShadowAngle, fall)};
    s_frameSunShadowsWanted = SceneFlag == MAIN_SCENE && s_frameShadowLook.sunShadowStrength > 0.0f &&
                              mu::GetRenderer().SunShadowsAvailable();
    // The map a frame draws was asked for by the frame before: until it is there, the flat shadows stay.
    s_frameSunShadows = s_frameSunShadowsWanted && mu::GetRenderer().Frame().sunShadowResolution > 0u;
}

glm::vec3 FollowFrameSun(const glm::vec3& baked)
{
    return s_frameSun ? FollowSun(baked, s_frameSun->baked, s_frameSun->sun) : baked;
}

} // namespace Render::Lighting
