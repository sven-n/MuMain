#include "Render/Renderer/FrameExtension.h"

#include <algorithm>
#include <vector>

namespace mu
{
namespace
{
struct Entry
{
    FrameExtension* extension;
    int order;
};

// Function-local so registrars in other files' static initialisers find it constructed.
std::vector<Entry>& Entries()
{
    static std::vector<Entry> entries;
    return entries;
}

std::vector<FrameExtension*>& Ordered()
{
    static std::vector<FrameExtension*> ordered;
    return ordered;
}

void Reorder()
{
    std::vector<FrameExtension*>& ordered = Ordered();
    ordered.clear();
    for (const Entry& entry : Entries())
    {
        ordered.push_back(entry.extension);
    }
}
} // namespace

void RegisterFrameExtension(FrameExtension* extension, int order)
{
    std::vector<Entry>& entries = Entries();
    if (!extension || std::ranges::any_of(entries, [extension](const Entry& e) { return e.extension == extension; }))
    {
        return;
    }
    const auto after = std::ranges::upper_bound(entries, order, {}, &Entry::order);
    entries.insert(after, {extension, order});
    Reorder();
}

void UnregisterFrameExtension(FrameExtension* extension)
{
    std::erase_if(Entries(), [extension](const Entry& e) { return e.extension == extension; });
    Reorder();
}

std::span<FrameExtension* const> FrameExtensions()
{
    return Ordered();
}

bool AnyNeedsHdrScene(std::span<FrameExtension* const> extensions)
{
    return std::ranges::any_of(extensions, [](const FrameExtension* e) { return e->NeedsHdrScene(); });
}

namespace
{
const FrameExtension* ShaderVariantOwner(std::span<FrameExtension* const> extensions)
{
    const auto owner =
        std::ranges::find_if(extensions, [](const FrameExtension* e) { return !e->ShaderVariant().empty(); });
    return owner != extensions.end() ? *owner : nullptr;
}
} // namespace

std::string_view NamedShaderVariant(std::span<FrameExtension* const> extensions)
{
    const FrameExtension* const owner = ShaderVariantOwner(extensions);
    return owner ? owner->ShaderVariant() : std::string_view{};
}

bool UsesNamedShaderVariant(std::span<FrameExtension* const> extensions)
{
    const FrameExtension* const owner = ShaderVariantOwner(extensions);
    return owner && owner->UsesShaderVariant();
}

DrawParameters DrawParametersFor(const FrameDescription& frame, bool blendEnabled, BlendMode mode,
                                 std::span<FrameExtension* const> extensions)
{
    DrawParameters parameters{};
    for (const FrameExtension* extension : extensions)
    {
        extension->AdjustDrawParameters(frame, blendEnabled, mode, parameters);
    }
    return parameters;
}

ToneMapParameters ToneMapParametersFor(const FrameDescription& frame, std::span<FrameExtension* const> extensions)
{
    ToneMapParameters parameters{};
    for (const FrameExtension* extension : extensions)
    {
        extension->AdjustToneMapParameters(frame, parameters);
    }
    return parameters;
}

void AdjustUiModelLightingFor(const FrameDescription& frame, SceneLightingUniform& lighting,
                              std::span<FrameExtension* const> extensions)
{
    for (const FrameExtension* extension : extensions)
    {
        extension->AdjustUiModelLighting(frame, lighting);
    }
}

ToneMapParameters UiModelToneMapParametersFor(const FrameDescription& frame,
                                              std::span<FrameExtension* const> extensions)
{
    ToneMapParameters parameters = ToneMapParametersFor(frame, extensions);
    for (const FrameExtension* extension : extensions)
    {
        extension->AdjustUiModelToneMap(frame, parameters);
    }
    return parameters;
}

SurfaceMaterial SurfaceMaterialFor(const FrameDescription& frame, const SurfaceSource& source,
                                   std::span<FrameExtension* const> extensions)
{
    SurfaceMaterial material{source.specularStrength, 0.0f, 0.0f, 0.0f};
    for (const FrameExtension* extension : extensions)
    {
        extension->AdjustSurfaceMaterial(frame, source, material);
    }
    return material;
}

const GradingTable* GradingTableFor(const FrameDescription& frame, std::span<FrameExtension* const> extensions)
{
    for (const FrameExtension* extension : extensions)
    {
        if (const GradingTable* table = extension->ProvideGradingTable(frame))
        {
            return table;
        }
    }
    return nullptr;
}

bool HandleFrameExtensionCommand(std::wstring_view command)
{
    return std::ranges::any_of(FrameExtensions(),
                               [command](FrameExtension* e) { return e->HandleDeveloperCommand(command); });
}

} // namespace mu
