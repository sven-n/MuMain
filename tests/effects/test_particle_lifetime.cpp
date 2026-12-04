#include "stdafx.h"

#include "doctest.h"

#include "EffectRecorder.h"
#include "EffectTestData.h"

#include "Core/Globals/_TextureIndex.h"
#include "Data/GameData/EffectData/EffectKind.h"
#include "Data/GameData/EffectData/EffectTypeCatalogue.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace EffectRecorder;
using Data::Effects::EffectKind;

namespace
{
// The particle lifetime baseline: one line per recorded call, the name of the type and the call, then the digest of
// its whole lifetime record. It is written with MSVC on x64.
const std::filesystem::path LifetimeBaseline = MU_PARTICLE_LIFETIME_BASELINE;

// The last bits of floats differ between platforms (their sinf, cosf and powf, and fused multiply-adds), so another
// platform has a file of its own with the lines whose digest differs there, read over the baseline. Every other line
// still has to match the baseline, and a line that differs and is not in the file fails.
#if defined(_MSC_VER) && defined(_M_X64)
constexpr const char* PlatformName = nullptr;
#elif defined(__APPLE__)
constexpr const char* PlatformName = "macos";
#elif defined(__linux__)
constexpr const char* PlatformName = "linux";
#else
constexpr const char* PlatformName = nullptr;
#endif

std::filesystem::path PlatformBaseline()
{
    std::filesystem::path file = LifetimeBaseline;
    return file.replace_extension(std::string(".") + PlatformName + ".txt");
}

// What a mismatch prints for each recording, ahead of the line of this platform's file; the first record of each
// part that differs is printed too (its first lines), to compare with the baseline platform's record.
// tests/effects/baseline/collect_lifetime_overrides.py takes these lines out of a CI log.
constexpr const char* BaselineLinePrefix = "lifetime baseline line: ";
// As tests/effects/baseline/collect_lifetime_overrides.py writes it.
constexpr const char* PlatformBaselineHeader =
    "# The particle lifetime lines whose digest differs on this platform from\n"
    "# ParticleLifetime.txt (written with MSVC on x64): the last bits of floats differ\n"
    "# between platforms. Filled by collect_lifetime_overrides.py from a test log.\n";
constexpr size_t PrintedRecordLines = 400;

constexpr const char* LifetimeBaselineHeader =
    "# What CreateParticle and the MoveParticles frames after it do for every particle\n"
    "# type: one line per recorded call, the name of the type and the call, then a\n"
    "# digest of its whole lifetime record (EffectRecorder::RecordParticleLifetime).\n"
    "# Moving a particle's creation or move into data leaves its lines as they are; a\n"
    "# deliberate change rewrites them (MU_EFFECT_RECORDER_WRITE=1).\n";

// The SubTypes other than 0 that a type's creation or move code tells apart.
const std::map<std::string, std::vector<int>, std::less<>> MoreSubTypes = {
    {"advSmoke", {2, 3}},
    {"advSmoke2", {1, 2, 5, 6}},
    {"agAdditionEffect", {1, 2}},
    {"blueBlur", {1}},
    {"bubble", {1, 2, 3, 4, 5}},
    {"cherryBlossomEventPetal", {1}},
    {"cloud", {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23}},
    {"cloud64", {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
    {"effect", {1, 2, 3, 4, 5, 6, 7}},
    {"energy", {1, 2, 3, 4, 5, 6, 7}},
    {"explosion", {1, 2, 10}},
    {"explosionMono", {1, 2, 10}},
    {"fire", {1, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18}},
    {"fire2", {1, 2, 3, 4, 5, 6, 7, 8, 9}},
    {"fire3", {1, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18}},
    {"fire5", {1, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18}},
    {"fireCursedLich", {1, 2, 3, 4, 5, 6, 7, 8, 9}},
    {"fireHik1", {1, 2, 3, 4, 5, 6, 10}},
    {"fireHik1Mono", {1, 2, 3, 4, 5, 6, 10}},
    {"fireHik2Mono", {1, 2, 3, 4, 5, 6, 7, 8, 9}},
    {"fireHik3", {1, 2, 3, 4, 5, 6}},
    {"fireHik3Mono", {1, 2, 3, 4, 5, 6}},
    {"flame", {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}},
    {"flare", {2, 3, 4, 5, 6, 10, 11, 12}},
    {"flareBlue", {1}},
    {"flower1", {1}},
    {"flower2", {1}},
    {"flower3", {1}},
    {"glitter", {1, 2, 3, 4, 5, 6, 7}},
    {"impact1", {1}},
    {"impact3", {1, 2, 3, 4, 5}},
    {"light", {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}},
    {"lightning2", {1, 2, 3, 4, 5}},
    {"orora", {1, 2, 3}},
    {"pinLight", {1, 2, 3}},
    {"poundingBall", {1, 2, 3}},
    {"rainCircle", {1, 2}},
    {"rainCircle2", {1, 2}},
    {"ring", {1, 2}},
    {"sbumb", {1}},
    {"shiny", {1, 2, 3, 4, 5, 6, 7, 8, 9}},
    {"shiny2", {2, 5, 99}},
    {"shiny5", {1}},
    {"shockWave", {3, 4}},
    {"smoke", {1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23,
               24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 40, 41, 42, 43, 44, 45, 46, 47,
               48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69}},
    {"smoke2", {1, 5, 6}},
    {"smoke4", {1, 2, 3, 4, 5, 6}},
    {"smoke5", {1, 5, 6}},
    {"smokeLine1", {1, 2, 3, 4, 5}},
    {"smokeLine2", {1, 2, 3, 4, 5, 6}},
    {"smokeLine3", {1, 2, 3, 4, 5}},
    {"spark", {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14}},
    {"spark3", {1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16,
                17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31}},
    {"sparks", {1, 2, 3}},
    {"swordEffectMono", {1}},
    {"trueBlue", {1, 2, 3, 4, 5, 6, 7, 8, 9}},
    {"trueFire", {1, 2, 3, 4, 5, 6, 7, 8, 9}},
    {"twinTailWater", {1, 2, 5, 6}},
    {"waterfall1", {1, 2}},
    {"waterfall2", {1, 2, 3, 4, 5, 6, 11}},
    {"waterfall3", {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}},
    {"waterfall4", {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}},
    {"waterfall5", {1, 2, 3, 4, 5, 6, 7, 8, 9}},
};

// The type and SubType ("cloud subType 8") of each particle that outlives LifetimeFrameLimit frames by design, with
// why. A recording of any other particle that the limit cuts off fails.
const std::map<std::string, std::string, std::less<>> PersistentParticles = {
    {"impact3 subType 5", "its move holds its life at 5 and only fades its light: an auto-load arrow's glow"},
    {"smoke subType 6", "its move holds its life at 10: the drifting fog of Tarkan's object 60"},
};

struct Recorded
{
    std::string description;
    Record record;
};

bool Truncated(const Record& record)
{
    return Find(record, "truncated").has_value();
}

bool Persistent(std::string_view description)
{
    for (const auto& [particle, reason] : PersistentParticles)
    {
        if (description.starts_with(particle + " "))
            return true;
    }
    return false;
}

// A baseline line's value: the record's digest, marked when the frame limit cut the recording off.
std::string BaselineValue(const Record& record)
{
    return std::to_string(Digest(record)) + (Truncated(record) ? " truncated" : "");
}

// The baseline is checked in this many parts, each a test case of its own, so each stays within the test timeout.
constexpr int LifetimeParts = 4;

// The lifetimes of the calls whose place in the list of every call (types in name order, then SubTypes, then
// conditions) is `part` modulo `parts`; without recording, only their descriptions. Splitting calls rather than
// types spreads each type's calls over the parts, so a type with many long-lived calls (smoke, cloud) does not
// weigh down one part.
std::vector<Recorded> RecordLifetimes(int part, int parts, bool record = true)
{
    Data::Effects::EffectTypeCatalogue catalogue;
    catalogue.Build(EffectKind::Particle,
                    EffectTestData::ShippedTypes().types[Data::Effects::ToIndex(EffectKind::Particle)]);
    std::vector<Recorded> records;
    size_t callIndex = 0;
    for (const std::string_view name : catalogue.GetNames(EffectKind::Particle))
    {
        std::vector<int> subTypes{0};
        if (const auto more = MoreSubTypes.find(name); more != MoreSubTypes.end())
        {
            subTypes.insert(subTypes.end(), more->second.begin(), more->second.end());
        }
        for (const int subType : subTypes)
        {
            ParticleCall call;
            call.type = *catalogue.FindType(EffectKind::Particle, name);
            call.subType = subType;
            for (const Conditions& conditions : AllConditions())
            {
                if (callIndex++ % static_cast<size_t>(parts) != static_cast<size_t>(part))
                {
                    continue;
                }
                records.push_back({std::string(name) + " " + DescribeArguments(call, conditions),
                                   record ? RecordParticleLifetime(call, conditions) : Record{}});
            }
        }
    }
    return records;
}

std::map<std::string, std::string> ReadDigests(const std::filesystem::path& file)
{
    std::map<std::string, std::string> digests;
    std::ifstream in(file);
    std::string line;
    while (std::getline(in, line))
    {
        const size_t tab = line.rfind('\t');
        if (line.empty() || line[0] == '#' || tab == std::string::npos)
        {
            continue;
        }
        digests[line.substr(0, tab)] = line.substr(tab + 1);
    }
    return digests;
}

// On the baseline's platform the baseline; on another, the file of that platform, with the lines that differ from
// the baseline there.
void WriteBaseline(const std::vector<Recorded>& records)
{
    std::filesystem::create_directories(LifetimeBaseline.parent_path());
    std::map<std::string, std::string> baseline;
    std::filesystem::path file = LifetimeBaseline;
    if constexpr (PlatformName != nullptr)
    {
        baseline = ReadDigests(LifetimeBaseline);
        file = PlatformBaseline();
    }
    std::ofstream out(file, std::ios::binary);
    out << (PlatformName == nullptr ? LifetimeBaselineHeader : PlatformBaselineHeader);
    for (const Recorded& recorded : records)
    {
        const std::string value = BaselineValue(recorded.record);
        if (PlatformName == nullptr || baseline[recorded.description] != value)
            out << recorded.description << '\t' << value << '\n';
    }
    MESSAGE("wrote " << file.string());
}

ParticleCall CallOf(int type, int subType = 0)
{
    ParticleCall call;
    call.type = type;
    call.subType = subType;
    return call;
}
} // namespace

TEST_CASE("A lifetime is recorded until the particle dies and two frames more [effects][lifetime]")
{
    EffectTestData::BuildShippedRegistry();
    // BITMAP_LIGHT SubType 1 is created with 50 life and moves it by the frame factor only.
    const Record whole = RecordParticleLifetime(CallOf(BITMAP_LIGHT, 1), {1.f, SlotPattern::A});
    CHECK(Find(whole, "frames") == "52");
    CHECK(Find(whole, "frame 49: Particles[0].Live") == "true");
    // Dead again as before the call, so the record leaves its Live out.
    CHECK_FALSE(Find(whole, "frame 50: Particles[0].Live").has_value());
    CHECK_FALSE(Truncated(whole));
    CHECK(Find(RecordParticleLifetime(CallOf(BITMAP_LIGHT, 1), {0.5f, SlotPattern::A}), "frames") == "102");
    // BITMAP_CLOUD SubType 8 lives 300 frames and only fades and sinks from its 150th.
    const Record cloud = RecordParticleLifetime(CallOf(BITMAP_CLOUD, 8), {1.f, SlotPattern::A});
    CHECK(std::stoi(Find(cloud, "frames").value_or("0")) > 300);
    CHECK_FALSE(Truncated(cloud));
}

TEST_CASE("A particle lifetime gives the same record when it is repeated [effects][lifetime]")
{
    EffectTestData::BuildShippedRegistry();
    const Conditions conditions{0.5f, SlotPattern::B};
    const Record first = RecordParticleLifetime(CallOf(BITMAP_EFFECT, 2), conditions);
    RecordParticleLifetime(CallOf(BITMAP_SMOKE, 3), conditions);
    const Record second = RecordParticleLifetime(CallOf(BITMAP_EFFECT, 2), conditions);
    INFO(ToText(Compare(first, second)));
    CHECK(first == second);
}

TEST_CASE("A particle's creation that writes into the caller's light shows in its record [effects][lifetime]")
{
    EffectTestData::BuildShippedRegistry();
    // BITMAP_AG_ADDITION_EFFECT sets the light it is given to (1, 0, 0.6) before it copies it into TurningForce: the
    // AG buff passes its object's own light.
    for (const int subType : {0, 1, 2})
    {
        for (const float frameFactor : {1.f, 0.5f})
        {
            const Record record =
                RecordParticleLifetime(CallOf(BITMAP_AG_ADDITION_EFFECT, subType), {frameFactor, SlotPattern::A});
            INFO("subType " << subType << " frameFactor " << frameFactor);
            CHECK(Find(record, "create: call.Light[0]") == "1");
            CHECK(Find(record, "create: call.Light[1]") == "0");
            CHECK(Find(record, "create: call.Light[2]") == "0.600000024");
            CHECK_FALSE(Find(record, "create: call.Position[0]").has_value());
        }
    }
}

TEST_CASE("A particle lifetime records each frame of the move [effects][lifetime]")
{
    EffectTestData::BuildShippedRegistry();
    const Record record = RecordParticleLifetime(CallOf(BITMAP_EFFECT), {1.f, SlotPattern::A});
    const std::optional<std::string> frames = Find(record, "frames");
    REQUIRE(frames.has_value());
    const int last = std::stoi(*frames);
    CHECK(last > 2);
    CHECK(Find(record, "create: Particles[0].Live") == "true");
    CHECK(Find(record, "frame 1: Particles[0].Live") == "true");
    CHECK(Find(record, "frame " + std::to_string(last) + ": draws.rand").has_value());
    // A young BITMAP_EFFECT gets brighter each frame.
    CHECK(Find(record, "frame 1: Particles[0].Light[0]") != Find(record, "frame 2: Particles[0].Light[0]"));
}

// MU_EFFECT_RECORDER_WRITE=1 writes the baseline anew from the current code.
TEST_CASE("The particle lifetime baseline has one line per recorded call [effects][lifetime]")
{
    if (std::getenv("MU_EFFECT_RECORDER_WRITE") != nullptr)
    {
        EffectTestData::BuildShippedRegistry();
        WriteBaseline(RecordLifetimes(0, 1));
        return;
    }
    const std::vector<Recorded> calls = RecordLifetimes(0, 1, false);
    const std::map<std::string, std::string> expected = ReadDigests(LifetimeBaseline);
    REQUIRE(expected.size() == calls.size());
    if constexpr (PlatformName != nullptr)
    {
        for (const auto& [description, digest] : ReadDigests(PlatformBaseline()))
        {
            CHECK_MESSAGE(expected.contains(description), description);
        }
    }
    for (const Recorded& call : calls)
    {
        CHECK_MESSAGE(expected.contains(call.description), call.description);
    }
}

namespace
{
// The whole lifetime record of each type of the part: a change to a type's creation or move, to the shared part of
// MoveParticles or to what a move spawns fails.
void CheckLifetimes(int part)
{
    if (std::getenv("MU_EFFECT_RECORDER_WRITE") != nullptr)
    {
        return;
    }
    EffectTestData::BuildShippedRegistry();
    std::map<std::string, std::string> expected = ReadDigests(LifetimeBaseline);
    if constexpr (PlatformName != nullptr)
    {
        for (auto& [description, digest] : ReadDigests(PlatformBaseline()))
            expected[description] = digest;
    }
    bool printedRecord = false;
    for (const Recorded& recorded : RecordLifetimes(part, LifetimeParts))
    {
        INFO(recorded.description);
        const auto digest = expected.find(recorded.description);
        REQUIRE(digest != expected.end());
        const std::string value = BaselineValue(recorded.record);
        CHECK(digest->second == value);
        if (digest->second != value)
        {
            const std::string line = BaselineLinePrefix + recorded.description + "\t" + value;
            MESSAGE(line);
            if (!printedRecord)
            {
                printedRecord = true;
                std::string lines;
                size_t count = 0;
                const std::string text = ToText(recorded.record);
                for (size_t start = 0; start < text.size() && count < PrintedRecordLines; ++count)
                {
                    const size_t end = text.find('\n', start);
                    lines += "record: " + text.substr(start, end - start + 1);
                    if (end == std::string::npos)
                        break;
                    start = end + 1;
                }
                MESSAGE("the first " << count << " lines of the record of " << recorded.description << ":\n" << lines);
            }
        }
        if (Truncated(recorded.record))
        {
            CHECK_MESSAGE(Persistent(recorded.description), "the particle outlives the frame limit");
        }
    }
}
} // namespace

TEST_CASE("Particle lifetimes, part 1 of 4, live as recorded [effects][lifetime]")
{
    CheckLifetimes(0);
}

TEST_CASE("Particle lifetimes, part 2 of 4, live as recorded [effects][lifetime]")
{
    CheckLifetimes(1);
}

TEST_CASE("Particle lifetimes, part 3 of 4, live as recorded [effects][lifetime]")
{
    CheckLifetimes(2);
}

TEST_CASE("Particle lifetimes, part 4 of 4, live as recorded [effects][lifetime]")
{
    CheckLifetimes(3);
}
