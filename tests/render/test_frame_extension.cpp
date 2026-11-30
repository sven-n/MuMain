#include <doctest.h>

#include "Render/Renderer/FrameExtension.h"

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

// Writes its lane, after doubling what an earlier extension left there.
class LaneExtension final : public mu::FrameExtension
{
public:
    LaneExtension(std::size_t lane, float value, std::wstring_view command)
        : m_lane(lane), m_value(value), m_command(command)
    {
    }
    void AdjustDrawParameters(bool, mu::BlendMode, mu::DrawParameters& parameters) const override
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
} // namespace

TEST_CASE("without frame extensions only post-processing makes the scene HDR [render][frame_extension]")
{
    CHECK(mu::FrameExtensions().empty());
    CHECK_FALSE(mu::NeedsHdrScene(false, mu::FrameExtensions()));
    CHECK(mu::NeedsHdrScene(true, mu::FrameExtensions()));
    CHECK(mu::DrawParametersFor(true, kAnyMode, mu::FrameExtensions()) == mu::DrawParameters{});
    CHECK_FALSE(mu::HandleFrameExtensionCommand(L"$anything"));
}

TEST_CASE("any frame extension can ask for the HDR scene with post-processing off [render][frame_extension]")
{
    HdrExtension hdr(true);
    HdrExtension plain(false);
    Unregister unregister{{&hdr, &plain}};
    mu::RegisterFrameExtension(&plain);
    CHECK_FALSE(mu::NeedsHdrScene(false, mu::FrameExtensions()));
    mu::RegisterFrameExtension(&hdr);
    CHECK(mu::NeedsHdrScene(false, mu::FrameExtensions()));
    mu::UnregisterFrameExtension(&hdr);
    CHECK(mu::FrameExtensions().size() == 1);
    CHECK_FALSE(mu::NeedsHdrScene(false, mu::FrameExtensions()));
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
    CHECK(mu::DrawParametersFor(true, kAnyMode, extensions) == mu::DrawParameters{7.0f, 5.0f});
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
        void AdjustToneMapParameters(bool hdrScene, mu::ToneMapParameters& parameters) const override
        {
            if (hdrScene)
            {
                parameters[0] = m_value;
            }
            parameters[1] = parameters[1] * 2.0f + m_value;
        }

    private:
        float m_value;
    };

    CHECK(mu::ToneMapParametersFor(true, mu::FrameExtensions()) == mu::ToneMapParameters{});
    ToneMapExtension first(1.0f);
    ToneMapExtension second(3.0f);
    Unregister unregister{{&first, &second}};
    mu::RegisterFrameExtension(&first);
    mu::RegisterFrameExtension(&second);
    CHECK(mu::ToneMapParametersFor(true, mu::FrameExtensions()) == mu::ToneMapParameters{3.0f, 5.0f, 0.0f, 0.0f});
    CHECK(mu::ToneMapParametersFor(false, mu::FrameExtensions()) == mu::ToneMapParameters{0.0f, 5.0f, 0.0f, 0.0f});
}

TEST_CASE("a frame extension's defaults leave the frame as it is [render][frame_extension]")
{
    mu::FrameExtension defaults;
    mu::DrawParameters parameters{};
    defaults.AdjustDrawParameters(true, kAnyMode, parameters);
    CHECK_FALSE(defaults.NeedsHdrScene());
    CHECK(parameters == mu::DrawParameters{});
    mu::ToneMapParameters toneMap{};
    defaults.AdjustToneMapParameters(true, toneMap);
    CHECK(toneMap == mu::ToneMapParameters{});
    CHECK_FALSE(defaults.HandleDeveloperCommand(L"$look linear on"));
}
