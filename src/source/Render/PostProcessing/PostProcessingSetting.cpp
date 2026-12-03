#include "stdafx.h"

#include "Render/PostProcessing/PostProcessingSetting.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Data/GameConfig/GameConfig.h"
#include "Render/Look/LookProfileSetting.h"
#include "Render/PostProcessing/PlayerStyle.h"
#include "Render/Renderer/MuRenderer.h"

namespace Render::PostProcessing
{
namespace
{
bool ApplyToRenderer(bool enabled)
{
    if (mu::GetRenderer().SetPostProcessing(enabled))
    {
        mu::log::Get("render")->info("Post-processing {}", enabled ? "on" : "off");
        return true;
    }
    mu::log::Get("render")->warn("Post-processing requested but unavailable; frames stay unprocessed");
    return false;
}
} // namespace

bool SetPostProcessingEnabled(bool enabled)
{
    return ApplyToRenderer(enabled);
}

bool PostProcessingActive()
{
    const mu::FrameDescription& frame = mu::GetRenderer().Frame();
    return frame.postProcessed && frame.compositeLook;
}

bool SetPostProcessingView(std::wstring_view name)
{
    struct NamedView
    {
        std::wstring_view name;
        const char* logName;
        mu::PostProcessingView view;
    };
    static constexpr NamedView views[] = {
        {L"scene", "scene", mu::PostProcessingView::Scene},
        {L"source", "bloom source", mu::PostProcessingView::BloomSource},
        {L"bloom", "bloom", mu::PostProcessingView::Bloom},
    };
    for (const NamedView& entry : views)
    {
        if (entry.name == name)
        {
            mu::GetRenderer().SetPostProcessingView(entry.view);
            mu::log::Get("render")->info("Post-processing view: {}", entry.logName);
            return true;
        }
    }
    mu::log::Get("render")->warn("$post view expects scene, source or bloom");
    return false;
}

void SubmitPostProcessingLook()
{
    using Data::Maps::LookValue;
    // A strength of 0 removes the pass (FrameDescription), so the quality switches cost nothing when off.
    const GameConfig& config = GameConfig::GetInstance();
    mu::GetRenderer().SetPostProcessingLook(
        {config.GetBloom() ? Render::Look::Value(LookValue::BloomStrength) : 0.0f,
         Render::Look::Value(LookValue::BloomLevelFalloff), Render::Look::Value(LookValue::GradingStrength),
         config.GetAmbientOcclusion() ? Render::Look::Value(LookValue::AmbientOcclusionStrength) : 0.0f,
         Render::Look::Value(LookValue::AmbientOcclusionRadius), StyleParameters(config.GetStyle())});
}

} // namespace Render::PostProcessing
