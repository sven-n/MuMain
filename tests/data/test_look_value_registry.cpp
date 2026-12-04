#include "stdafx.h"

#include "doctest.h"

#include "Data/GameData/MapData/LookProfile.h"
#include "Data/GameData/MapData/LookProfileEdits.h"
#include "Render/Look/LookLayers.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

using Data::Maps::LookValue;

namespace
{
// Built during static initialisation before the registration below, as the client's look state is: building it
// must not read the values, or the registration would be refused.
Render::Look::LookLayers s_layersBuiltFirst{[](const Data::Maps::LightMoodData&) {}};

// Registered as a frame extension would, from a static initialiser, before anything reads the values.
const std::optional<LookValue> s_extra = Data::Maps::RegisterLookValue("test.extra", 0.5, 0.0, 1.0);
const std::optional<LookValue> s_taken = Data::Maps::RegisterLookValue("lighting.diffuse.scale", 0.5, 0.0, 1.0);
const std::optional<LookValue> s_outOfRange = Data::Maps::RegisterLookValue("test.outOfRange", 2.0, 0.0, 1.0);
const std::optional<LookValue> s_empty = Data::Maps::RegisterLookValue("", 0.0, 0.0, 1.0);
// The file's own keys are not dotted.
const std::optional<LookValue> s_fileKey = Data::Maps::RegisterLookValue("maps", 0.0, 0.0, 1.0);
const std::optional<LookValue> s_trailingDot = Data::Maps::RegisterLookValue("test.", 0.0, 0.0, 1.0);
} // namespace

TEST_CASE("a registered look value follows the built-in ones [data][look][registry]")
{
    REQUIRE(s_extra.has_value());
    CHECK(static_cast<std::size_t>(*s_extra) == Data::Maps::LookValueCount);
    CHECK(Data::Maps::LookValueInfoCount() == Data::Maps::LookValueCount + 1);
    CHECK(std::string(Data::Maps::Info(*s_extra).name) == "test.extra");
    CHECK(Data::Maps::FindLookValue("test.extra") == s_extra);
    CHECK(Data::Maps::BuiltInLookValues()[*s_extra] == 0.5);
    CHECK(Data::Maps::IsRegisteredValue(*s_extra));
    CHECK_FALSE(Data::Maps::IsRegisteredValue(LookValue::DiffuseScale));
    CHECK_FALSE(Data::Maps::IsMoodValue(*s_extra));
}

TEST_CASE("a look value is refused when its name is taken or not dotted, or its built-in value out of range "
          "[data][look][registry]")
{
    CHECK_FALSE(s_taken.has_value());
    CHECK_FALSE(s_outOfRange.has_value());
    CHECK_FALSE(s_empty.has_value());
    CHECK_FALSE(s_fileKey.has_value());
    CHECK_FALSE(s_trailingDot.has_value());
    // Registration closed when the values were first read.
    (void)Data::Maps::LookValueInfos();
    CHECK_FALSE(Data::Maps::RegisterLookValue("test.late", 0.0, 0.0, 1.0).has_value());
}

TEST_CASE("look values compare by what they hold, whatever has been written [data][look][registry]")
{
    REQUIRE(s_extra.has_value());
    Data::Maps::LookOverrides written;
    written[*s_extra] = 0.25;
    written[*s_extra].reset();
    CHECK(written == Data::Maps::LookOverrides{});
    CHECK_FALSE(Data::Maps::LookOverrides{}[*s_extra].has_value());

    Data::Maps::LookValues zeros;
    zeros[LookValue::DiffuseScale] = 0.0;
    CHECK(zeros == Data::Maps::LookValues{});
    CHECK(Data::Maps::LookValues{}[*s_extra] == 0.0);
}

TEST_CASE("the look profile reads, layers and writes a registered value [data][look][registry]")
{
    REQUIRE(s_extra.has_value());
    const std::string text = R"({
  "formatVersion": 2,
  "default": { "test.extra": 0.25 },
  "environments": { "dark": { "test.extra": 0.75 } },
  "maps": [ { "maps": [3], "name": "Noria", "environment": "dark" }, { "maps": [4], "test.extra": 1 } ]
})";
    Data::Maps::LookProfileData data;
    std::vector<Data::Items::ItemDataIssue> issues;
    Data::Maps::ReadLookProfileJson(text, "Look.json", data, issues);
    REQUIRE(issues.empty());
    CHECK(data.ForWorld(0)[*s_extra] == 0.25);
    CHECK(data.ForWorld(3)[*s_extra] == 0.75);
    CHECK(data.ForWorld(4)[*s_extra] == 1.0);

    Data::Maps::LookProfileData written;
    Data::Maps::ReadLookProfileJson(Data::Maps::WriteLookProfileJson(data), "Look.json", written, issues);
    REQUIRE(issues.empty());
    CHECK(written == data);

    Data::Maps::LookProfileData rejected;
    Data::Maps::ReadLookProfileJson(R"({ "formatVersion": 2, "default": { "test.extra": 2 } })", "Look.json", rejected,
                                    issues);
    CHECK_FALSE(issues.empty());
}

TEST_CASE("the look edits set and clear a registered value on a map [data][look][registry]")
{
    REQUIRE(s_extra.has_value());
    Data::Maps::LookProfileData profile;
    const std::array edits{Data::Maps::LookValueEdit{*s_extra, 0.75}};
    const Data::Maps::LookEditOutcome set =
        Data::Maps::ApplyLookEdits(profile, edits, Data::Maps::LookScope::Map(7), "Atlans");
    REQUIRE(set.applied);
    CHECK(profile.ForWorld(7)[*s_extra] == 0.75);
    CHECK(profile.ForWorld(0)[*s_extra] == 0.5);

    const std::array outOfRange{Data::Maps::LookValueEdit{*s_extra, 3.0}};
    CHECK_FALSE(Data::Maps::ApplyLookEdits(profile, outOfRange, Data::Maps::LookScope::Map(7)).applied);

    REQUIRE(Data::Maps::ClearLookValue(profile, *s_extra, Data::Maps::LookScope::Map(7)).applied);
    CHECK(profile.FindMap(7) == nullptr); // the entry named nothing else
    CHECK(profile.ForWorld(7)[*s_extra] == 0.5);
}
