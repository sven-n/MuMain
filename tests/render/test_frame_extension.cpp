#include <doctest.h>

#include "Render/Renderer/FrameDescription.h"
#include "Render/Renderer/FrameExtension.h"
#include "Render/Renderer/SceneLighting.h"

#include <vector>

namespace
{
class HdrExtension final : public mu::FrameExtension
{
public:
    explicit HdrExtension(bool hdr) : m_hdr(hdr) {}
    [[nodiscard]] bool NeedsHdrScene() const override
    {
        return m_hdr;
    }

private:
    bool m_hdr;
};

class VariantExtension final : public mu::FrameExtension
{
public:
    VariantExtension(std::string_view variant, bool uses) : m_variant(variant), m_uses(uses) {}
    [[nodiscard]] std::string_view ShaderVariant() const override
    {
        return m_variant;
    }
    [[nodiscard]] bool UsesShaderVariant() const override
    {
        return m_uses;
    }

private:
    std::string_view m_variant;
    bool m_uses;
};

// Writes its lane, after doubling what an earlier extension left there.
class LaneExtension final : public mu::FrameExtension
{
public:
    LaneExtension(std::size_t lane, float value, std::wstring_view command)
        : m_lane(lane), m_value(value), m_command(command)
    {
    }
    void AdjustDrawParameters(const mu::FrameDescription&, bool, mu::BlendMode,
                              mu::DrawParameters& parameters) const override
    {
        parameters[m_lane] = parameters[m_lane] * 2.0f + m_value;
    }
    [[nodiscard]] bool HandleDeveloperCommand(std::wstring_view command) override
    {
        return command == m_command;
    }

private:
    std::size_t m_lane;
    float m_value;
    std::wstring_view m_command;
};

// Leaves no extension registered for the next test.
struct Unregister
{
    std::vector<mu::FrameExtension*> extensions;
    ~Unregister()
    {
        for (mu::FrameExtension* extension : extensions)
        {
            mu::UnregisterFrameExtension(extension);
        }
    }
};

constexpr auto kAnyMode = static_cast<mu::BlendMode>(1);
const mu::FrameDescription kFrame{};
const mu::FrameDescription kHdrFrame = []
{
    mu::FrameDescription frame;
    frame.hdrScene = true;
    return frame;
}();
} // namespace

TEST_CASE("without frame extensions nothing asks for the HDR scene [render][frame_extension]")
{
    CHECK(mu::FrameExtensions().empty());
    CHECK_FALSE(mu::AnyNeedsHdrScene(mu::FrameExtensions()));
    CHECK(mu::DrawParametersFor(kFrame, true, kAnyMode, mu::FrameExtensions()) == mu::DrawParameters{});
    CHECK_FALSE(mu::HandleFrameExtensionCommand(L"$anything"));
}

TEST_CASE("any frame extension can ask for the HDR scene [render][frame_extension]")
{
    HdrExtension hdr(true);
    HdrExtension plain(false);
    Unregister unregister{{&hdr, &plain}};
    mu::RegisterFrameExtension(&plain);
    CHECK_FALSE(mu::AnyNeedsHdrScene(mu::FrameExtensions()));
    mu::RegisterFrameExtension(&hdr);
    CHECK(mu::AnyNeedsHdrScene(mu::FrameExtensions()));
    mu::UnregisterFrameExtension(&hdr);
    CHECK(mu::FrameExtensions().size() == 1);
    CHECK_FALSE(mu::AnyNeedsHdrScene(mu::FrameExtensions()));
}

TEST_CASE("the first frame extension that names a shader variant owns it [render][frame_extension]")
{
    VariantExtension none({}, true);
    VariantExtension warm("warm", false);
    VariantExtension cool("cool", true);
    Unregister unregister{{&none, &warm, &cool}};
    CHECK(mu::NamedShaderVariant(mu::FrameExtensions()).empty());
    CHECK_FALSE(mu::UsesNamedShaderVariant(mu::FrameExtensions()));
    mu::RegisterFrameExtension(&none);
    mu::RegisterFrameExtension(&cool, 1);
    mu::RegisterFrameExtension(&warm);
    // warm runs before cool: its variant is the frame's, and it doesn't use it now.
    CHECK(mu::NamedShaderVariant(mu::FrameExtensions()) == "warm");
    CHECK_FALSE(mu::UsesNamedShaderVariant(mu::FrameExtensions()));
    mu::UnregisterFrameExtension(&warm);
    CHECK(mu::NamedShaderVariant(mu::FrameExtensions()) == "cool");
    CHECK(mu::UsesNamedShaderVariant(mu::FrameExtensions()));
}

TEST_CASE("frame extensions run by order, then registration, once each [render][frame_extension]")
{
    LaneExtension late(0, 1.0f, L"$late");
    LaneExtension early(0, 3.0f, L"$early");
    LaneExtension second(1, 5.0f, L"$second");
    Unregister unregister{{&late, &early, &second}};
    mu::RegisterFrameExtension(&late, 10);
    mu::RegisterFrameExtension(&early, -10);
    mu::RegisterFrameExtension(&second, 10);
    mu::RegisterFrameExtension(&early, 20);

    const auto extensions = mu::FrameExtensions();
    REQUIRE(extensions.size() == 3);
    CHECK(extensions[0] == &early);
    CHECK(extensions[1] == &late);
    CHECK(extensions[2] == &second);
    // Lane 0: early writes 3, late doubles it and adds 1; lane 1 is second's alone.
    CHECK(mu::DrawParametersFor(kFrame, true, kAnyMode, extensions) == mu::DrawParameters{7.0f, 5.0f});
    CHECK(mu::HandleFrameExtensionCommand(L"$second"));
    CHECK_FALSE(mu::HandleFrameExtensionCommand(L"$other"));
}

TEST_CASE("frame extensions set the composite's tone-map parameters in order [render][frame_extension]")
{
    // Writes lane 0 only in the HDR scene; lane 1 always, after doubling what an earlier one left.
    class ToneMapExtension final : public mu::FrameExtension
    {
    public:
        explicit ToneMapExtension(float value) : m_value(value) {}
        void AdjustToneMapParameters(const mu::FrameDescription& frame,
                                     mu::ToneMapParameters& parameters) const override
        {
            if (frame.hdrScene)
            {
                parameters[0] = m_value;
            }
            parameters[1] = parameters[1] * 2.0f + m_value;
        }

    private:
        float m_value;
    };

    CHECK(mu::ToneMapParametersFor(kHdrFrame, mu::FrameExtensions()) == mu::ToneMapParameters{});
    ToneMapExtension first(1.0f);
    ToneMapExtension second(3.0f);
    Unregister unregister{{&first, &second}};
    mu::RegisterFrameExtension(&first);
    mu::RegisterFrameExtension(&second);
    CHECK(mu::ToneMapParametersFor(kHdrFrame, mu::FrameExtensions()) == mu::ToneMapParameters{3.0f, 5.0f, 0.0f, 0.0f});
    CHECK(mu::ToneMapParametersFor(kFrame, mu::FrameExtensions()) == mu::ToneMapParameters{0.0f, 5.0f, 0.0f, 0.0f});
}

TEST_CASE("frame extensions give the UI models their own lighting and tone map [render][frame_extension]")
{
    // Lights the UI models apart from the scene and halves their composite's lane 0.
    class UiModelExtension final : public mu::FrameExtension
    {
    public:
        void AdjustToneMapParameters(const mu::FrameDescription&, mu::ToneMapParameters& parameters) const override
        {
            parameters[0] = 2.0f;
        }
        void AdjustUiModelLighting(const mu::FrameDescription&, mu::SceneLightingUniform& lighting) const override
        {
            lighting.diffuseCurve[1] = lighting.diffuseCurve[1] * 2.0f + 1.0f;
        }
        void AdjustUiModelToneMap(const mu::FrameDescription&, mu::ToneMapParameters& parameters) const override
        {
            parameters[0] *= 0.5f;
        }
    };

    mu::SceneLightingUniform lighting{};
    lighting.diffuseCurve[1] = 0.25f;
    mu::AdjustUiModelLightingFor(kHdrFrame, lighting, mu::FrameExtensions());
    CHECK(lighting.diffuseCurve[1] == 0.25f);
    CHECK(mu::UiModelToneMapParametersFor(kHdrFrame, mu::FrameExtensions()) == mu::ToneMapParameters{});

    UiModelExtension first;
    UiModelExtension second;
    Unregister unregister{{&first, &second}};
    mu::RegisterFrameExtension(&first);
    mu::RegisterFrameExtension(&second);
    mu::AdjustUiModelLightingFor(kHdrFrame, lighting, mu::FrameExtensions());
    CHECK(lighting.diffuseCurve[1] == 4.0f);
    // The composite's parameters first (2), then each UI model adjustment.
    CHECK(mu::ToneMapParametersFor(kHdrFrame, mu::FrameExtensions())[0] == 2.0f);
    CHECK(mu::UiModelToneMapParametersFor(kHdrFrame, mu::FrameExtensions())[0] == 0.5f);
}

TEST_CASE("frame extensions set a surface material's lanes after the model's specular [render][frame_extension]")
{
    // Writes lane 1 for one model's mesh, not on skin; lane 2 always, after doubling what an earlier one left.
    class MaterialExtension final : public mu::FrameExtension
    {
    public:
        explicit MaterialExtension(float value) : m_value(value) {}
        void AdjustSurfaceMaterial(const mu::FrameDescription&, const mu::SurfaceSource& source,
                                   mu::SurfaceMaterial& material) const override
        {
            if (source.model == "Helm01" && source.mesh == 1 && !source.skinOrHair)
            {
                material[1] = m_value;
            }
            material[2] = material[2] * 2.0f + m_value;
        }

    private:
        float m_value;
    };

    const mu::SurfaceSource helm{.model = "Helm01", .mesh = 1, .specularStrength = 0.6f};
    CHECK(mu::SurfaceMaterialFor(kFrame, helm, mu::FrameExtensions()) == mu::SurfaceMaterial{0.6f, 0.0f, 0.0f, 0.0f});
    MaterialExtension first(1.0f);
    MaterialExtension second(3.0f);
    Unregister unregister{{&first, &second}};
    mu::RegisterFrameExtension(&first);
    mu::RegisterFrameExtension(&second);
    CHECK(mu::SurfaceMaterialFor(kFrame, helm, mu::FrameExtensions()) == mu::SurfaceMaterial{0.6f, 3.0f, 5.0f, 0.0f});
    const mu::SurfaceSource skin{.model = "Helm01", .mesh = 1, .skinOrHair = true};
    CHECK(mu::SurfaceMaterialFor(kFrame, skin, mu::FrameExtensions()) == mu::SurfaceMaterial{0.0f, 0.0f, 5.0f, 0.0f});
}

TEST_CASE("the first frame extension with a grading table supplies it [render][frame_extension]")
{
    // Supplies its table only for HDR frames.
    class TableExtension final : public mu::FrameExtension
    {
    public:
        explicit TableExtension(std::uint64_t revision) : m_table{{}, revision} {}
        [[nodiscard]] const mu::GradingTable* ProvideGradingTable(const mu::FrameDescription& frame) const override
        {
            return frame.hdrScene ? &m_table : nullptr;
        }

    private:
        mu::GradingTable m_table;
    };

    CHECK(mu::GradingTableFor(kHdrFrame, mu::FrameExtensions()) == nullptr);
    mu::FrameExtension none;
    TableExtension first(1u);
    TableExtension second(2u);
    Unregister unregister{{&none, &first, &second}};
    mu::RegisterFrameExtension(&none);
    mu::RegisterFrameExtension(&first);
    mu::RegisterFrameExtension(&second);
    const mu::GradingTable* table = mu::GradingTableFor(kHdrFrame, mu::FrameExtensions());
    REQUIRE(table != nullptr);
    CHECK(table->revision == 1u);
    CHECK(mu::GradingTableFor(kFrame, mu::FrameExtensions()) == nullptr);
}

TEST_CASE("a frame extension's defaults leave the frame as it is [render][frame_extension]")
{
    mu::FrameExtension defaults;
    mu::DrawParameters parameters{};
    defaults.AdjustDrawParameters(kFrame, true, kAnyMode, parameters);
    CHECK_FALSE(defaults.NeedsHdrScene());
    CHECK(defaults.ShaderVariant().empty());
    CHECK_FALSE(defaults.UsesShaderVariant());
    CHECK(parameters == mu::DrawParameters{});
    mu::ToneMapParameters toneMap{};
    defaults.AdjustToneMapParameters(kHdrFrame, toneMap);
    CHECK(toneMap == mu::ToneMapParameters{});
    mu::SurfaceMaterial material{0.5f, 0.0f, 0.0f, 0.0f};
    defaults.AdjustSurfaceMaterial(kFrame, {.model = "Helm01"}, material);
    CHECK(material == mu::SurfaceMaterial{0.5f, 0.0f, 0.0f, 0.0f});
    mu::SceneLightingUniform lighting{};
    lighting.diffuseCurve[1] = 0.3f;
    defaults.AdjustUiModelLighting(kHdrFrame, lighting);
    CHECK(lighting.diffuseCurve[1] == 0.3f);
    defaults.AdjustUiModelToneMap(kHdrFrame, toneMap);
    CHECK(toneMap == mu::ToneMapParameters{});
    CHECK(defaults.ProvideGradingTable(kHdrFrame) == nullptr);
    CHECK_FALSE(defaults.HandleDeveloperCommand(L"$look linear on"));
}
