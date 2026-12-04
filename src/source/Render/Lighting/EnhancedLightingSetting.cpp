#include "stdafx.h"

#include "Render/Lighting/EnhancedLightingSetting.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Render/Look/LookProfileSetting.h"
#include "Render/Renderer/MuRenderer.h"

namespace Render::Lighting
{
namespace
{
bool ApplyToRenderer(bool enabled)
{
    if (mu::GetRenderer().SetEnhancedLighting(enabled))
    {
        mu::log::Get("render")->info("Enhanced lighting {}", enabled ? "on" : "off");
        return true;
    }
    mu::log::Get("render")->warn("Enhanced lighting requested but unavailable; drawing Classic lighting");
    return false;
}
} // namespace

bool SetEnhancedLightingEnabled(bool enabled)
{
    return ApplyToRenderer(enabled);
}

bool EnhancedLightingActive()
{
    return mu::GetRenderer().Frame().enhancedLighting;
}

void ApplyTuning(mu::SceneLighting& lighting)
{
    using Data::Maps::LookValue;
    lighting.diffuseScale = Look::Value(LookValue::DiffuseScale);
    lighting.ambient = Look::Value(LookValue::DiffuseAmbient);
    lighting.diffuseFloor = Look::Value(LookValue::DiffuseFloor);
    lighting.rimStrength = Look::Value(LookValue::RimStrength);
    lighting.rimPower = Look::Value(LookValue::RimPower);
    lighting.specularScale = Look::Value(LookValue::SpecularScale);
    lighting.specularPower = Look::Value(LookValue::SpecularPower);
}

} // namespace Render::Lighting
