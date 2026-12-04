#include "stdafx.h"

#include "doctest.h"

#include "Render/Look/GraphicsQuality.h"

using Render::Look::GraphicsQuality;
using Render::Look::GraphicsQualitySettings;

TEST_CASE("each graphics quality tier is found again from its own settings, and a changed setting matches none "
          "[render][look][quality]")
{
    for (const GraphicsQuality quality : Render::Look::GraphicsQualities)
    {
        CHECK(Render::Look::MatchingQuality(Render::Look::QualitySettings(quality)) == quality);
    }

    GraphicsQualitySettings custom = Render::Look::QualitySettings(GraphicsQuality::High);
    custom.ambientOcclusion = false;
    CHECK_FALSE(Render::Look::MatchingQuality(custom).has_value());
}

TEST_CASE("higher graphics quality tiers never draw less [render][look][quality]")
{
    for (std::size_t i = 1; i < Render::Look::GraphicsQualities.size(); ++i)
    {
        const GraphicsQualitySettings lower = Render::Look::QualitySettings(Render::Look::GraphicsQualities[i - 1]);
        const GraphicsQualitySettings higher = Render::Look::QualitySettings(Render::Look::GraphicsQualities[i]);
        CHECK(higher.antialiasing > lower.antialiasing);
        CHECK(higher.sunlight >= lower.sunlight);
        CHECK(higher.ambientOcclusion >= lower.ambientOcclusion);
        CHECK(higher.bloom >= lower.bloom);
    }
}
