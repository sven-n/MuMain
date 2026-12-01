#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"
#include "HeroScope.h"
#include "TooltipDataScope.h"

#include "Core/Platform/ProcessLocale.h"
#include "Core/Text/Utf8.h"
#include "Data/DataHandler/ItemData/ItemDataHandler.h"
#include "I18N/All.h"
#include "Data/DataHandler/MonsterData/MonsterDataHandler.h"
#include "Data/DataHandler/SkillData/SkillDataHandler.h"
#include "Data/GameData/BuffData/BuffDatabase.h"
#include "Data/GameData/ItemData/ItemDatabase.h"
#include "Data/GameData/ItemData/ItemDescriptionPlaceholders.h"
#include "Data/GameData/ItemData/ItemModelSlots.h"
#include "Data/GameData/ItemData/ItemType.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ItemDropModel.h"
#include "Engine/Object/ItemTooltipLayers.h"
#include "Engine/Object/ItemTooltipSnapshot.h"
#include "Engine/Object/ItemTooltipValues.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Buffs/BuffValues.h"
#include "GameLogic/Buffs/w_Buff.h"
#include "GameLogic/Items/CSItemOption.h"
#include "GameLogic/Items/ItemAddOptioninfo.h"
#include "GameLogic/Skills/SkillManager.h"
#include "Network/Server/SocketSystem.h"
#include "Network/Server/WSclient.h"
#include "Core/Utilities/_GlobalFunctions.h"
#include "UI/Core/UIManager.h"
#include "UI/Inventory/UIJewelHarmony.h"
#include "UI/Inventory/ItemMng.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <clocale>
#include <ctime>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef MU_ENABLE_CONTROL_SOCKET
#include "App/Control/ControlCommands.h"
#include "App/Control/ControlProtocol.h"
#endif

namespace
{
const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();
} // namespace

namespace
{
// A fixed width per character instead of the game's font, so the descriptions wrap the same on every platform.
int FixedWidthMeasure(const wchar_t*, size_t length)
{
    return static_cast<int>(length) * 4;
}

// The heroes the snapshot is recorded for: a new Dark Wizard, who lacks every requirement, and a level 400 Blade
// Master (a third class), who meets most of them.
void MakeNewDarkWizard(CHARACTER_ATTRIBUTE& hero)
{
    hero.Class = CLASS_WIZARD;
    hero.Level = 1;
    hero.Strength = 18;
    hero.Dexterity = 18;
    hero.Vitality = 15;
    hero.Energy = 30;
    // The seed spheres' life and mana per monster kill are shares of these.
    hero.LifeMax = 61;
    hero.ManaMax = 62;
}

void MakeBladeMaster(CHARACTER_ATTRIBUTE& hero)
{
    hero.Class = CLASS_BLADEMASTER;
    hero.Level = 400;
    hero.Strength = 2000;
    hero.Dexterity = 1000;
    hero.Vitality = 800;
    hero.Energy = 300;
    hero.LifeMax = 6000;
    hero.ManaMax = 1500;
}

// FNV-1a: a hash that is the same on every platform.
uint64_t StableHash(const std::string& text)
{
    uint64_t hash = 14695981039346656037ull;
    for (const unsigned char character : text)
    {
        hash = (hash ^ character) * 1099511628211ull;
    }
    return hash;
}

// The hash of an item's tooltips as recorded in item_tooltip_snapshot.txt.
std::string HashText(const std::string& text)
{
    char hash[17];
    std::snprintf(hash, sizeof(hash), "%016llx", static_cast<unsigned long long>(StableHash(text)));
    return hash;
}

// The game's process locale for the scope: macOS writes wide text (mu_swprintf) through LC_CTYPE, and in the test's
// "C" locale it leaves any text with a character above U+00FF unwritten, such as an ancient name with the English set
// names' typographic apostrophe (U+2019).
class ProcessLocaleScope
{
public:
    ProcessLocaleScope() : m_previous(std::setlocale(LC_ALL, nullptr))
    {
        Core::Platform::ApplyProcessLocale();
    }
    ~ProcessLocaleScope()
    {
        std::setlocale(LC_ALL, m_previous.c_str());
    }
    ProcessLocaleScope(const ProcessLocaleScope&) = delete;
    ProcessLocaleScope& operator=(const ProcessLocaleScope&) = delete;

private:
    std::string m_previous;
};

// The UI's language for the scope; the language before it comes back also when the test stops early.
class UiLocaleScope
{
public:
    explicit UiLocaleScope(const char* locale) : m_previous(I18N::GetCurrentLocale())
    {
        I18N::SetLocale(locale);
    }
    ~UiLocaleScope()
    {
        I18N::SetLocale(m_previous.c_str());
    }
    UiLocaleScope(const UiLocaleScope&) = delete;
    UiLocaleScope& operator=(const UiLocaleScope&) = delete;

private:
    std::string m_previous;
};

// A test's measure of description text for the scope; afterwards the game's font measures it again.
class TextMeasureScope
{
public:
    explicit TextMeasureScope(ItemTooltipTextMeasure measure)
    {
        SetItemTooltipTextMeasure(measure);
    }
    ~TextMeasureScope()
    {
        SetItemTooltipTextMeasure(nullptr);
    }
    TextMeasureScope(const TextMeasureScope&) = delete;
    TextMeasureScope& operator=(const TextMeasureScope&) = delete;
};
} // namespace

// Every item's tooltip at every level 0 to 15, in the 30 variants of WriteItemTooltipSnapshot (plain, full, ancient,
// the ancient bonus at levels 1 to 3, harmony, each option alone, the additional option at levels 2 to 7, option
// types 1 to 3 and types 2 and 3 at level 4, each excellent option alone, worn, broken and expired),
// for the two heroes, against the hashes recorded in item_tooltip_snapshot.txt: a tooltip that changes shows here.
// After a change that is meant, run the test with MU_TOOLTIP_SNAPSHOT_UPDATE=1 to record the new hashes; the control
// socket's `tooltip-snapshot` writes the full lines in the game to compare with.
TEST_CASE("Every item's tooltip is as recorded [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    const std::filesystem::path recordedFile = MU_TEST_TOOLTIP_SNAPSHOT;
    const bool update = std::getenv("MU_TOOLTIP_SNAPSHOT_UPDATE") != nullptr;
    std::map<std::string, std::string> recorded;
    if (!update)
    {
        std::ifstream in(recordedFile);
        REQUIRE(in);
        std::string hero;
        std::string item;
        std::string hash;
        while (in >> hero >> item >> hash)
        {
            recorded[hero + " " + item] = hash;
        }
    }

    // Each item is hashed as it is written and compared at once; only a changed item's text is kept, for the first
    // five, so the test holds one item's tooltips at a time.
    std::map<std::string, std::string> hashes;
    std::vector<std::pair<std::string, std::string>> changedTooltips;
    int changed = 0;
    const std::pair<const char*, void (*)(CHARACTER_ATTRIBUTE&)> heroes[] = {{"newDarkWizard", &MakeNewDarkWizard},
                                                                             {"bladeMaster", &MakeBladeMaster}};
    for (const auto& [name, make] : heroes)
    {
        HeroScope hero;
        make(hero.Hero());
        ::Hero->Class = hero.Hero().Class;
        ::Hero->Level = hero.Hero().Level;
        const int tooltips = Engine::Items::TooltipSnapshot::VisitItemTooltipSnapshots(
            [&, heroName = std::string(name)](int group, int number, const std::string& text)
            {
                const std::string key = heroName + " " + std::to_string(group) + "/" + std::to_string(number);
                const std::string hash = HashText(text);
                hashes[key] = hash;
                const auto found = recorded.find(key);
                if (!update && (found == recorded.end() || found->second != hash) && ++changed <= 5)
                {
                    changedTooltips.emplace_back(key, text);
                }
            });
        CHECK(tooltips == 911 * 30 * 16);
    }
    SetItemTooltipTextMeasure(nullptr);

    if (update)
    {
        std::ofstream out(recordedFile, std::ios::binary);
        for (const auto& [item, hash] : hashes)
        {
            out << item << ' ' << hash << '\n';
        }
        MESSAGE("recorded " << hashes.size() << " items in " << recordedFile.string());
        return;
    }
    for (const auto& [key, text] : changedTooltips)
    {
        INFO(key << " now:\n" << text);
        CHECK(false);
    }
    CHECK(changed == 0);
    CHECK(recorded.size() == hashes.size());
}

namespace
{
// The tooltip's line formatted as the game formats it. The tests write the English texts out, so they hold wherever
// the game keeps them (the .resx or the item data).
template <typename... Args> std::wstring Formatted(const wchar_t* format, Args... args)
{
    wchar_t text[256];
    mu_swprintf(text, format, args...);
    return text;
}

bool HasLine(const std::vector<ItemTooltipLine>& lines, const std::wstring& text, int color = -1)
{
    return std::any_of(lines.begin(), lines.end(), [&](const ItemTooltipLine& line)
                       { return line.text == text && (color < 0 || line.color == color); });
}
} // namespace

// The lines that depend on the durability or the expiry, which the snapshot's full items don't show apart, in English.
TEST_CASE("A tooltip's durability, count and expiry lines follow the item [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    // A weapon's durability, full, worn and broken, out of the same maximum.
    ItemCreationParams kris = Engine::Items::TooltipSnapshot::FullItemParameters(0, 0);
    const int maxDurability = kris.Durability;
    REQUIRE(maxDurability > 1);
    for (const int durability : {maxDurability, 1, 0})
    {
        INFO(durability);
        kris.Durability = static_cast<BYTE>(durability);
        const std::vector<ItemTooltipLine> lines = Engine::Items::TooltipSnapshot::TooltipOfParameters(kris);
        CHECK(HasLine(lines, Formatted(L"Durability: [%d/%d]", durability, maxDurability)));
    }

    // A stack's count.
    ItemCreationParams apples = Engine::Items::TooltipSnapshot::FullItemParameters(14, 0);
    apples.Durability = 3;
    CHECK(HasLine(Engine::Items::TooltipSnapshot::TooltipOfParameters(apples), Formatted(L"Number of items: %d", 3)));
    apples.Durability = 1;
    CHECK(HasLine(Engine::Items::TooltipSnapshot::TooltipOfParameters(apples), Formatted(L"Number of items: %d", 1)));

    // An expired item says so, in red, and shows no durability.
    kris.Durability = static_cast<BYTE>(maxDurability);
    kris.WithExpiration = true;
    kris.IsExpired = true;
    const std::vector<ItemTooltipLine> expired = Engine::Items::TooltipSnapshot::TooltipOfParameters(kris);
    CHECK(HasLine(expired, L"Expired Item", TEXT_COLOR_RED));
    CHECK_FALSE(HasLine(expired, Formatted(L"Durability: [%d/%d]", maxDurability, maxDurability)));

    // A timed item shows when it ends, in the local time, and no durability either.
    kris.IsExpired = false;
    // Made by the item manager, as the game makes it: its reference count (1) comes right after the expiry time, so a
    // read of more than the expiry time's own bytes would take it as the time's high half.
    mu::ui::window::CItemMng items;
    ITEM& timed = *items.CreateItemByParameters(&kris);
    timed.lExpireTime = 1767225600; // 2026-01-01 00:00 UTC
    const std::vector<ItemTooltipLine> timedLines = BuildItemTooltipLines(&timed, false);
    time_t expireTime = timed.lExpireTime;
    const tm* local = localtime(&expireTime);
    REQUIRE(local != nullptr);
    CHECK(HasLine(timedLines, L"Expiration Day", TEXT_COLOR_ORANGE));
    CHECK(HasLine(timedLines,
                  Formatted(L"%d-%02d-%02d  %02d:%02d", local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
                            local->tm_hour, local->tm_min),
                  TEXT_COLOR_BLUE));
    CHECK_FALSE(HasLine(timedLines, Formatted(L"Durability: [%d/%d]", maxDurability, maxDurability)));
    // Without its end date (the server sends it apart, and only for the inventory), it still shows its tooltip, but
    // no end, and no durability either.
    timed.lExpireTime = 0;
    const std::vector<ItemTooltipLine> withoutDate = BuildItemTooltipLines(&timed, false);
    CHECK_FALSE(withoutDate.empty());
    CHECK_FALSE(HasLine(withoutDate, L"Expiration Day", TEXT_COLOR_ORANGE));
    CHECK_FALSE(HasLine(withoutDate, Formatted(L"Durability: [%d/%d]", maxDurability, maxDurability)));
    items.DeleteItem(&timed);

    SetItemTooltipTextMeasure(nullptr);
}

TEST_CASE("Layers add their lines to an item's tooltip, until removed [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    const ItemCreationParams kris = Engine::Items::TooltipSnapshot::FullItemParameters(0, 0);
    const std::vector<ItemTooltipLine> plain = Engine::Items::TooltipSnapshot::TooltipOfParameters(kris);

    const int first = Engine::Items::AddTooltipLinesLayer(
        [](const ITEM&, std::vector<ItemTooltipLine>& lines)
        {
            lines.push_back({L"\n"});
            lines.push_back({L"Rented", TEXT_COLOR_GREEN, true});
        });
    // More than the layers' rows: the rest is cut.
    const int second = Engine::Items::AddTooltipLinesLayer(
        [](const ITEM&, std::vector<ItemTooltipLine>& lines)
        {
            for (int i = 0; i < MaxItemLayerRows; ++i)
            {
                lines.push_back({L"Second", TEXT_COLOR_RED});
            }
        });

    const std::vector<ItemTooltipLine> both = Engine::Items::TooltipSnapshot::TooltipOfParameters(kris);
    CHECK(both.size() == plain.size() + MaxItemLayerRows);
    CHECK(HasLine(both, L"Rented", TEXT_COLOR_GREEN));
    CHECK(HasLine(both, L"Second", TEXT_COLOR_RED));

    Engine::Items::RemoveTooltipLinesLayer(first);
    CHECK_FALSE(HasLine(Engine::Items::TooltipSnapshot::TooltipOfParameters(kris), L"Rented", TEXT_COLOR_GREEN));
    Engine::Items::RemoveTooltipLinesLayer(second);
    CHECK(Engine::Items::TooltipSnapshot::TooltipOfParameters(kris).size() == plain.size());

    SetItemTooltipTextMeasure(nullptr);
}

TEST_CASE("Every built-in placeholder but {level} is a value the game computes for the item [data][items][tooltip]")
{
    using namespace Engine::Items::TooltipValues;
    const ItemTooltipValues values;
    const auto builtIns = Data::Items::GetBuiltInPlaceholders();
    for (const std::string_view name : builtIns)
    {
        INFO(std::string(name));
        // A number, or a text ({addOptionDuration}), and only one of them.
        const bool number = Engine::Items::TooltipValues::GetItemTooltipValue(values, name).has_value();
        const bool text = Engine::Items::TooltipValues::GetItemTooltipText(values, name).has_value();
        CHECK((number || text) == (name != Data::Items::LevelPlaceholder));
        CHECK_FALSE((number && text));
    }
    CHECK_FALSE(Engine::Items::TooltipValues::GetItemTooltipValue(values, "sparkle").has_value());
    CHECK_FALSE(Engine::Items::TooltipValues::GetItemTooltipText(values, "sparkle").has_value());
    // And the other way round: a value the game can fill that the placeholder checks don't know would make every
    // description using it fail to load.
    for (const std::string_view name : GetItemTooltipValueNames())
    {
        INFO(std::string(name));
        CHECK(std::find(builtIns.begin(), builtIns.end(), name) != builtIns.end());
    }
}

TEST_CASE("The tooltip's values of an item follow the item and the hero [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeNewDarkWizard(hero.Hero());

    using namespace Engine::Items::TooltipValues;
    ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(0, 0);
    params.Level = 7;
    ITEM kris;
    FillItemFromParameters(kris, params);
    const ItemTooltipValues values = Engine::Items::TooltipValues::ComputeItemTooltipValues(kris);
    CHECK(values.damageMin == kris.DamageMin);
    CHECK(values.damageMax == kris.DamageMax);
    CHECK(values.hasDamage);
    CHECK_FALSE(values.damageHarmonyBonus);
    CHECK(values.maxDurability > 0);
    CHECK(values.strength.required == kris.RequireStrength);
    CHECK(values.strength.missing == kris.RequireStrength - 18);
    CHECK_FALSE(values.strength.reduced);
    CHECK(Engine::Items::TooltipValues::GetItemTooltipValue(values, "requiredStrength") == values.strength.required);
    CHECK(Engine::Items::TooltipValues::GetItemTooltipValue(values, "missingStrength") == values.strength.missing);
    CHECK(Engine::Items::TooltipValues::GetItemTooltipValue(values, "maxDurability") == values.maxDurability);
    CHECK_FALSE(values.excellent);

    // A socket count past the item's sockets reads only its sockets: the strength socket's seed in the next field
    // isn't taken for a sixth socket.
    ITEM corrupted = kris;
    corrupted.SocketCount = 255;
    std::fill(std::begin(corrupted.SocketSeedID), std::end(corrupted.SocketSeedID), BYTE{0});
    std::fill(std::begin(corrupted.SocketSphereLv), std::end(corrupted.SocketSphereLv), BYTE{38});
    CHECK_FALSE(Engine::Items::TooltipValues::ComputeItemTooltipValues(corrupted).strength.reduced);

    // The Blade Master lacks nothing of it.
    MakeBladeMaster(hero.Hero());
    CHECK(Engine::Items::TooltipValues::ComputeItemTooltipValues(kris).strength.missing == 0);

    // A Jewel of Harmony option that lowers the strength requirement (a weapon's option 3, at level 13, on a +13
    // item) shows the lowered requirement, marked reduced (yellow); agility is untouched.
    ItemCreationParams refined = Engine::Items::TooltipSnapshot::FullItemParameters(0, 0);
    refined.Level = 13;
    refined.HasHarmonyOption = true;
    refined.HarmonyOptionType = 3;
    refined.HarmonyOptionLevel = 13;
    ITEM lowered;
    FillItemFromParameters(lowered, refined);
    StrengthenCapability capability{};
    g_pUIJewelHarmonyinfo->GetStrengthenCapability(&capability, &lowered, 0);
    REQUIRE(capability.SI_isNB);
    REQUIRE(capability.SI_NB.SI_force > 0);
    const ItemTooltipValues loweredValues = Engine::Items::TooltipValues::ComputeItemTooltipValues(lowered);
    CHECK(loweredValues.strength.required == lowered.RequireStrength - capability.SI_NB.SI_force);
    CHECK(loweredValues.strength.reduced);
    CHECK(loweredValues.dexterity.required == lowered.RequireDexterity);
    CHECK_FALSE(loweredValues.dexterity.reduced);
}

// Without a hero (an editor preview, before entering the world), the requirements are still shown and nothing is
// missing, instead of reading through a null hero.
TEST_CASE("The tooltip's values need no hero [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    NoHeroScope noHero;
    ITEM kris;
    FillItemFromParameters(kris, Engine::Items::TooltipSnapshot::FullItemParameters(0, 0));
    const ItemTooltipValues values = Engine::Items::TooltipValues::ComputeItemTooltipValues(kris);
    CHECK(values.strength.required == kris.RequireStrength);
    CHECK(values.strength.missing == 0);
    CHECK(values.level.missing == 0);
}

// A Jewel of Harmony option that brings a requirement to exactly 0 still shows the line, at 0 and in yellow, as the
// old code did: the Grand Viper Staff (5/10) asks for 37 agility, which its option 3 at level 12 takes off.
TEST_CASE("A requirement reduced to 0 still shows [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeNewDarkWizard(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(5, 10);
    params.Level = 13;
    params.HasHarmonyOption = true;
    params.HarmonyOptionType = 3;
    params.HarmonyOptionLevel = 12;
    ITEM staff;
    FillItemFromParameters(staff, params);
    const ItemTooltipValues values = Engine::Items::TooltipValues::ComputeItemTooltipValues(staff);
    REQUIRE(values.dexterity.reduced);
    REQUIRE(values.dexterity.required == 0);
    CHECK(HasLine(BuildItemTooltipLines(&staff, false), L"Agility Requirement: 0", TEXT_COLOR_YELLOW));

    SetItemTooltipTextMeasure(nullptr);
}

TEST_CASE("An item's tooltip shows the values and duration of its buff [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeNewDarkWizard(hero.Hero());

    // The Seal of Healing (13/62): its experience rate and life recovery, and how long it lasts, as its add option row
    // has them.
    ITEM seal;
    FillItemFromParameters(seal, Engine::Items::TooltipSnapshot::FullItemParameters(13, 62));
    const ITEM_ADD_OPTION& addOption = g_pItemAddOptioninfo->GetItemAddOtioninfo(seal.Type);
    REQUIRE(addOption.m_byValue1 != 0);
    const ItemTooltipValues values = Engine::Items::TooltipValues::ComputeItemTooltipValues(seal);
    CHECK(values.addOptionValue1 == addOption.m_byValue1);
    CHECK(values.addOptionValue2 == addOption.m_byValue2);
    CHECK(Engine::Items::TooltipValues::GetItemTooltipValue(values, "addOptionValue1") == static_cast<int>(addOption.m_byValue1));
    CHECK(values.addOptionTime == addOption.m_Time);
    // How long it lasts is written only when a line asks for it.
    const std::optional<std::string> duration =
        Engine::Items::TooltipValues::GetItemTooltipText(values, "addOptionDuration");
    REQUIRE(duration.has_value());
    CHECK_FALSE(duration->empty());
}

// The values and durations of the buffs that items give moved from the item add option table (ItemAddOption.bmd) to
// Data/Buffs/Buffs.json (buffs design B13). They are Webzen's Season 6 numbers, so every item buff keeps its item's
// row: its options in their order, under the names of Webzen's add option codes (zTeam's S6 ItemAddOption.h, IGCN's for
// 60 to 68), and its time.
TEST_CASE("Every item buff keeps the values and duration of its item's add option row [data][items][buffs]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeNewDarkWizard(hero.Hero());

    const std::map<int, std::string> names = {
        {1, "attackSpeedAny"},
        {2, "baseDamageBonus"},
        {3, "defenseBase"},
        {4, "maximumHealth"},
        {5, "maximumMana"},
        {6, "experienceRate"},
        {7, "bonusItemDropRate"},
        {8, "disableExperience"},
        {9, "totalStrength"},
        {10, "totalAgility"},
        {11, "totalVitality"},
        {12, "totalEnergy"},
        {13, "totalLeadership"},
        {14, "physicalBaseDmg"},
        {15, "wizardryBaseDmg"},
        {16, "mobility"},
        {53, "healthRecoveryMultiplier"},
        {54, "manaRecoveryMultiplier"},
        {55, "criticalDamageChance"},
        {56, "excellentDamageChance"},
        {60, "vulcanusExperienceRate"},
        {61, "vulcanusItemDropRate"},
        {62, "deathPenaltyProtection"},
        {63, "itemDurabilityProtection"},
        {65, "vitalityBonus"},
        {66, "maximumAbility"},
        {67, "maximumShield"},
        {68, "partyExperienceBonus"},
    };
    // Webzen's level options: the auras add their value per level of the hero.
    const std::set<int> perLevel = {66, 67};
    int itemBuffs = 0;
    for (const Data::Buffs::BuffDefinition& buff : g_BuffDatabase.GetAll())
    {
        if (!buff.item)
        {
            continue;
        }
        CAPTURE(buff.number);
        const ITEM_ADD_OPTION& row =
            g_pItemAddOptioninfo->GetItemAddOtioninfo(ITEMINDEX(buff.item->group, buff.item->number));
        const std::array<std::pair<int, int>, 2> options = {
            {{row.m_byOption1, row.m_byValue1}, {row.m_byOption2, row.m_byValue2}}};
        size_t powerUp = 0;
        for (const auto& [option, value] : options)
        {
            // A row's value without an option (the Jack O'Lantern items' second) adds nothing.
            if (option == 0)
            {
                continue;
            }
            REQUIRE(powerUp < buff.powerUps.size());
            const Data::Buffs::BuffPowerUp& entry = buff.powerUps[powerUp];
            CHECK(entry.attribute == names.at(option));
            if (perLevel.contains(option))
            {
                REQUIRE(entry.value.per.size() == 1);
                CHECK(entry.value.per.front().attribute == "level");
                CHECK(entry.value.per.front().times == value);
            }
            else
            {
                CHECK(entry.value == Data::Buffs::BuffValue{static_cast<double>(value)});
            }
            ++powerUp;
        }
        CHECK(powerUp == buff.powerUps.size());
        CHECK(GameLogic::Buffs::GetDuration(buff) == static_cast<int>(row.m_Time));
        ++itemBuffs;
    }
    CHECK(itemBuffs == 45);
}

// The auras (13/104 and 13/105) add their row's value per level of the hero; the value is computed from the hero's
// level as the table holds it, so a term's attribute name has to be resolved when the table is built.
TEST_CASE("An aura's value is its row's value times the hero's level [data][items][buffs]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeNewDarkWizard(hero.Hero());
    hero.Hero().Level = 150;

    for (const int itemType : {ITEMINDEX(13, 104), ITEMINDEX(13, 105)})
    {
        CAPTURE(itemType);
        const Data::Buffs::BuffDefinition* buff =
            g_BuffDatabase.FindByItem(itemType / MAX_ITEM_INDEX, itemType % MAX_ITEM_INDEX);
        REQUIRE(buff != nullptr);
        REQUIRE(buff->powerUps.size() == 1);
        const Data::Buffs::BuffValue& value = buff->powerUps.front().value;
        CHECK(value.values == 0);
        REQUIRE(value.per.size() == 1);
        CHECK(value.per.front().heroAttribute == Data::Buffs::BuffTermAttribute::Level);
        const int rowValue = g_pItemAddOptioninfo->GetItemAddOtioninfo(itemType).m_byValue1;
        REQUIRE(rowValue != 0);
        CHECK(GameLogic::Buffs::GetPowerUpValue(*buff, 0) == rowValue * 150);
    }
}

// The character stats add up the hero's buffs by attribute name. Each buff the stats checked one by one before gives
// its item's row value under the attribute of the stat it raised, so every stat keeps its number.
TEST_CASE("The stats read each item buff's value by the attribute of its stat [data][items][buffs]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;

    struct Reader
    {
        eBuffState buff;
        int itemType;
        Data::Buffs::BuffAttributeName attribute;
    };
    constexpr std::array<Reader, 12> readers = {{
        {eBuff_EliteScroll2, ITEM_SCROLL_OF_DEFENSE, "defenseBase"},
        {eBuff_EliteScroll3, ITEM_SCROLL_OF_WRATH, "physicalBaseDmg"},
        {eBuff_EliteScroll4, ITEM_SCROLL_OF_WIZARDRY, "wizardryBaseDmg"},
        {eBuff_Hellowin2, ITEM_JACK_OLANTERN_WRATH, "baseDamageBonus"},
        {eBuff_Hellowin3, ITEM_JACK_OLANTERN_CRY, "defenseBase"},
        {eBuff_CherryBlossom_Petal, ITEM_CHERRY_BLOSSOM_FLOWER_PETAL, "baseDamageBonus"},
        {eBuff_SecretPotion1, ITEM_ELIXIR_OF_STRENGTH, "totalStrength"},
        {eBuff_SecretPotion2, ITEM_ELIXIR_OF_AGILITY, "totalAgility"},
        {eBuff_SecretPotion3, ITEM_ELIXIR_OF_HEALTH, "totalVitality"},
        {eBuff_SecretPotion4, ITEM_ELIXIR_OF_ENERGY, "totalEnergy"},
        {eBuff_SecretPotion5, ITEM_ELIXIR_OF_CONTROL, "totalLeadership"},
        {eBuff_Scroll_Battle, ITEM_SCROLL_OF_BATTLE, "criticalDamageChance"},
    }};
    for (const Reader& reader : readers)
    {
        CAPTURE(static_cast<int>(reader.buff));
        const Data::Buffs::BuffDefinition* buff = g_BuffDatabase.Find(reader.buff);
        REQUIRE(buff != nullptr);
        REQUIRE(buff->item.has_value());
        CHECK(ITEMINDEX(buff->item->group, buff->item->number) == reader.itemType);
        Buff active;
        active.RegisterBuff(reader.buff);
        CHECK(GameLogic::Buffs::SumPowerUps(active, reader.attribute) ==
              static_cast<int>(g_pItemAddOptioninfo->GetItemAddOtioninfo(reader.itemType).m_byValue1));
    }
}

// Two buffs of one attribute add up; the Seal of Strength (13/96) counts, which the stats had no check for.
TEST_CASE("The stats add up the values of every buff the hero has by attribute [data][items][buffs]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;

    // Its buff (104) has no name in eBuffState.
    const Data::Buffs::BuffDefinition* sealOfStrength = g_BuffDatabase.FindByItem(13, 96);
    REQUIRE(sealOfStrength != nullptr);
    Buff active;
    active.RegisterBuff(eBuff_EliteScroll2);
    active.RegisterBuff(static_cast<eBuffState>(sealOfStrength->number));
    CHECK(GameLogic::Buffs::SumPowerUps(active, "defenseBase") == 60 + 60);
    CHECK(GameLogic::Buffs::SumPowerUps(active, "baseDamageBonus") == 50);
    CHECK(GameLogic::Buffs::SumPowerUps(active, "physicalBaseDmg") == 0);
    active.UnRegisterBuff(eBuff_EliteScroll2);
    CHECK(GameLogic::Buffs::SumPowerUps(active, "defenseBase") == 60);
}

// A value only raises its attribute, so a debuff's power-up would raise what the debuff lowers: it adds nothing (and
// Buffs.json warns about it).
TEST_CASE("A debuff's power-ups add nothing to the stats [data][items][buffs]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;

    const std::vector<Data::Buffs::BuffDefinition> shipped = g_BuffDatabase.GetAll();
    std::vector<Data::Buffs::BuffDefinition> changed = shipped;
    const auto debuff = std::find_if(changed.begin(), changed.end(), [](const Data::Buffs::BuffDefinition& buff)
                                     { return buff.kind == Data::Buffs::BuffKind::Debuff; });
    REQUIRE(debuff != changed.end());
    Data::Buffs::BuffPowerUp lower;
    lower.attribute = "defenseBase";
    lower.value.values = 20;
    debuff->powerUps = {lower};
    const int number = debuff->number;
    const std::string locale = g_BuffDatabase.GetDisplayLocale();
    g_BuffDatabase.Build(changed, locale);

    Buff active;
    active.RegisterBuff(static_cast<eBuffState>(number));
    active.RegisterBuff(eBuff_EliteScroll2);
    CHECK(GameLogic::Buffs::SumPowerUps(active, "defenseBase") == 60);
    g_BuffDatabase.Build(shipped, locale);
}

// The stat functions add each buff to the stat its attribute names: a buff on the hero raises the stat by its item's
// row value, from a character machine that is otherwise the same.
TEST_CASE("The character stats raise the stat of each buff's attribute [data][items][buffs]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    hero.HeroCharacter().Class = CLASS_KNIGHT;
    hero.Hero().Class = CLASS_KNIGHT;

    struct Stat
    {
        eBuffState buff;
        int itemType;
        std::function<int(CHARACTER_MACHINE&)> read;
    };
    const auto defense = [](CHARACTER_MACHINE& machine)
    {
        machine.CalculateDefense();
        return static_cast<int>(machine.Character.Defense);
    };
    const auto damage = [](CHARACTER_MACHINE& machine)
    {
        machine.CalculateDamage();
        return static_cast<int>(machine.Character.AttackDamageMinRight);
    };
    const auto wizardry = [](CHARACTER_MACHINE& machine)
    {
        machine.CalculateMagicDamage();
        return static_cast<int>(machine.Character.MagicDamageMin);
    };
    // A stat of CalculateBasicState, which adds to the machine's Add* fields.
    const auto basic = [](WORD CHARACTER_ATTRIBUTE::* added)
    {
        return [added](CHARACTER_MACHINE& machine)
        {
            machine.CalculateBasicState();
            return static_cast<int>(machine.Character.*added);
        };
    };
    // The same stat of getAllAddStateOnlyExValues, by its place among the five.
    const auto exValue = [](size_t stat)
    {
        return [stat](CHARACTER_MACHINE& machine)
        {
            std::array<int, 5> values{};
            machine.getAllAddStateOnlyExValues(values[0], values[1], values[2], values[3], values[4]);
            return values[stat];
        };
    };
    const std::vector<Stat> stats = {
        {eBuff_EliteScroll2, ITEM_SCROLL_OF_DEFENSE, defense},
        {eBuff_EliteScroll3, ITEM_SCROLL_OF_WRATH, damage},
        {eBuff_EliteScroll4, ITEM_SCROLL_OF_WIZARDRY, wizardry},
        // baseDamageBonus raises the physical damage and the wizardry.
        {eBuff_Hellowin2, ITEM_JACK_OLANTERN_WRATH, damage},
        {eBuff_Hellowin2, ITEM_JACK_OLANTERN_WRATH, wizardry},
        {eBuff_SecretPotion1, ITEM_ELIXIR_OF_STRENGTH, basic(&CHARACTER_ATTRIBUTE::AddStrength)},
        {eBuff_SecretPotion2, ITEM_ELIXIR_OF_AGILITY, basic(&CHARACTER_ATTRIBUTE::AddDexterity)},
        {eBuff_SecretPotion3, ITEM_ELIXIR_OF_HEALTH, basic(&CHARACTER_ATTRIBUTE::AddVitality)},
        {eBuff_SecretPotion4, ITEM_ELIXIR_OF_ENERGY, basic(&CHARACTER_ATTRIBUTE::AddEnergy)},
        {eBuff_SecretPotion5, ITEM_ELIXIR_OF_CONTROL, basic(&CHARACTER_ATTRIBUTE::AddCharisma)},
        {eBuff_SecretPotion1, ITEM_ELIXIR_OF_STRENGTH, exValue(0)},
        {eBuff_SecretPotion2, ITEM_ELIXIR_OF_AGILITY, exValue(1)},
        {eBuff_SecretPotion3, ITEM_ELIXIR_OF_HEALTH, exValue(2)},
        {eBuff_SecretPotion4, ITEM_ELIXIR_OF_ENERGY, exValue(3)},
        {eBuff_SecretPotion5, ITEM_ELIXIR_OF_CONTROL, exValue(4)},
    };
    const auto statOf = [](const Stat& stat)
    {
        auto machine = std::make_unique<CHARACTER_MACHINE>();
        for (ITEM& equipped : machine->Equipment)
        {
            equipped = ITEM{};
            equipped.Type = -1;
        }
        machine->Character.Class = CLASS_KNIGHT;
        machine->Character.Strength = machine->Character.Dexterity = machine->Character.Energy = 900;
        return stat.read(*machine);
    };
    for (size_t row = 0; row < stats.size(); ++row)
    {
        const Stat& stat = stats[row];
        CAPTURE(row);
        const int plain = statOf(stat);
        hero.HeroCharacter().Object.m_BuffMap.RegisterBuff(stat.buff);
        const int buffed = statOf(stat);
        hero.HeroCharacter().Object.m_BuffMap.UnRegisterBuff(stat.buff);
        const int value = static_cast<int>(g_pItemAddOptioninfo->GetItemAddOtioninfo(stat.itemType).m_byValue1);
        REQUIRE(value > 0);
        CHECK(buffed - plain == value);
    }
}

// The server marks an item's guardian (380) option with one bit of its option flags and no byte of its own; such an
// item shows its 380 lines.
TEST_CASE("An item from the server with a guardian option shows its 380 lines [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    TextMeasureScope measure(&FixedWidthMeasure);

    // Bone Blade (0/22) +9 as the server writes it: group and number, level, durability, the option flags, then the
    // additional option's byte (level 2) and the excellent options' byte.
    const auto fromServer = [](ItemOptionFlags flags)
    {
        const std::array<BYTE, 7> itemData{0x00, 22, 9, 40, static_cast<BYTE>(flags), 0x02, 0x01};
        return ParseItemData(itemData);
    };
    const ItemOptionFlags optionAndExcellent = ItemOptionFlags::HasOption | ItemOptionFlags::HasExcellent;
    const ItemCreationParams guarded = fromServer(optionAndExcellent | ItemOptionFlags::HasGuardian);
    const ItemCreationParams plain = fromServer(optionAndExcellent);
    CHECK(guarded.HasGuardianOption);
    CHECK_FALSE(plain.HasGuardianOption);
    CHECK(guarded.OptionLevel == 2);
    CHECK(guarded.ExcellentFlags == 0x01);

    // The flag takes no byte. The sockets are the only bytes read after it: they read the same with it, and the item
    // is as long (CalcItemLength finds where the next item of a packet starts). Their first byte is the bonus option
    // (high half) and the socket count (low half), then comes one byte per socket.
    const auto socketed = [](ItemOptionFlags flags)
    { return std::array<BYTE, 9>{0x00, 22, 9, 40, static_cast<BYTE>(flags), 0x02, 0x32, 0x0A, 0x0B}; };
    const ItemOptionFlags optionAndSockets = ItemOptionFlags::HasOption | ItemOptionFlags::HasSockets;
    for (const ItemOptionFlags flags : {optionAndSockets, optionAndSockets | ItemOptionFlags::HasGuardian})
    {
        CAPTURE(static_cast<int>(flags));
        const std::array<BYTE, 9> itemData = socketed(flags);
        CHECK(CalcItemLength(itemData) == static_cast<int>(itemData.size()));
        const ItemCreationParams params = ParseItemData(itemData);
        CHECK(params.HasGuardianOption == ((flags & ItemOptionFlags::HasGuardian) != 0));
        CHECK(params.SocketBonusOption == 3);
        CHECK(params.SocketCount == 2);
        CHECK(params.SocketOptions[0] == 0x0A);
        CHECK(params.SocketOptions[1] == 0x0B);
    }

    ITEM withGuardian;
    FillItemFromParameters(withGuardian, guarded);
    ITEM without;
    FillItemFromParameters(without, plain);
    // The Bone Blade's row in ItemAddOption.bmd has both its 380 options. Checked on the row: GetItemAddOtioninfoText
    // writes two lines even for a row that has none.
    const ITEM_ADD_OPTION& addOption = g_pItemAddOptioninfo->GetItemAddOtioninfo(withGuardian.Type);
    REQUIRE(addOption.m_byOption1 != 0);
    REQUIRE(addOption.m_byOption2 != 0);
    std::vector<std::wstring> lines380;
    g_pItemAddOptioninfo->GetItemAddOtioninfoText(lines380, withGuardian.Type);
    const std::vector<ItemTooltipLine> guardedLines = BuildItemTooltipLines(&withGuardian, false);
    const std::vector<ItemTooltipLine> plainLines = BuildItemTooltipLines(&without, false);
    for (const std::wstring& line : lines380)
    {
        CHECK(HasLine(guardedLines, line, TEXT_COLOR_REDPURPLE));
        CHECK_FALSE(HasLine(plainLines, line));
    }
}

// A bundle holds ten jewels per level step; every other item holds none, a single jewel and any equipment too.
TEST_CASE("Only a bundle has a bundle count [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeNewDarkWizard(hero.Hero());

    const auto bundleCount = [](int group, int number, int level)
    {
        ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(group, number);
        params.Level = static_cast<BYTE>(level);
        ITEM item;
        FillItemFromParameters(item, params);
        return Engine::Items::TooltipValues::ComputeItemTooltipValues(item).bundleCount;
    };
    CHECK(bundleCount(12, 30, 2) == 30); // Bundle of Jewel of Bless +2
    CHECK(bundleCount(14, 13, 0) == 0);  // Jewel of Bless
    CHECK(bundleCount(0, 0, 3) == 0);    // Kris +3
}

// The ground labels take the basic values while their rules name none of the stat lines' values: every other value and
// state is the full computation's, and the left-out ones stay 0.
TEST_CASE("The basic tooltip values are the full ones but for the stat lines' [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeNewDarkWizard(hero.Hero());

    using namespace Engine::Items::TooltipValues;
    using Data::Items::TooltipState;
    using Data::Items::TooltipValue;
    const auto at = [](int group, int number, int level)
    {
        ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(group, number);
        params.Level = static_cast<BYTE>(level);
        return params;
    };
    ItemCreationParams rapier = at(0, 2, 9); // Ceto's Rapier +9, excellent, with luck
    rapier.IsAncient = true;
    rapier.AncientDiscriminator = 1;
    rapier.HasExcellentOption = true;
    rapier.ExcellentFlags = 1;
    rapier.WithLuck = true;
    ItemCreationParams kris = at(0, 0, 13); // a Jewel of Harmony option lowering the strength requirement
    kris.HasHarmonyOption = true;
    kris.HarmonyOptionType = 3;
    kris.HarmonyOptionLevel = 13;
    // With the set item and the Kris: a bundle, a seal (its add option), second-tier wings and a skill book.
    const std::vector<ItemCreationParams> items{rapier, kris, at(12, 30, 2), at(13, 62, 0), at(12, 3, 5), at(15, 0, 0)};
    for (const ItemCreationParams& params : items)
    {
        CAPTURE(params.Group);
        CAPTURE(params.Number);
        ITEM item;
        FillItemFromParameters(item, params);
        const ItemTooltipValues all = ComputeItemTooltipValues(item);
        const ItemTooltipValues basics = ComputeItemTooltipValues(item, TooltipValueScope::Basics);
        for (size_t index = 0; index < static_cast<size_t>(TooltipValue::Count); ++index)
        {
            const auto value = static_cast<TooltipValue>(index);
            const std::string name(Data::Items::GetBuiltInPlaceholderName(value));
            CAPTURE(name);
            if (NeedsAllTooltipValues(value))
            {
                CHECK(GetItemTooltipValue(basics, value).value_or(0) == 0);
            }
            else
            {
                CHECK(GetItemTooltipValue(basics, value) == GetItemTooltipValue(all, value));
            }
        }
        CHECK(std::wstring(GetItemTooltipText(basics, TooltipValue::Name)) ==
              GetItemTooltipText(all, TooltipValue::Name));
        for (size_t index = 0; index < static_cast<size_t>(TooltipState::Count); ++index)
        {
            const auto state = static_cast<TooltipState>(index);
            CAPTURE(index);
            if (NeedsAllTooltipValues(state))
            {
                CHECK_FALSE(GetItemTooltipState(basics, state));
            }
            else
            {
                CHECK(GetItemTooltipState(basics, state) == GetItemTooltipState(all, state));
            }
        }
    }

    // Today's standard rules need only the basic values; a rule on a requirement needs them all.
    for (const Data::Items::GroundLabelRule& rule : g_ItemDatabase.GetGroundLabels().standard)
    {
        CAPTURE(rule.style);
        CHECK_FALSE(NeedsAllTooltipValues(rule.when));
    }
    Data::Items::TooltipCondition strength;
    strength.kind = Data::Items::TooltipCondition::Kind::Value;
    strength.value = TooltipValue::RequiredStrength;
    CHECK(NeedsAllTooltipValues(std::vector<Data::Items::TooltipCondition>{strength}));
}

TEST_CASE("An item's duration text follows the UI's language [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    using Data::Items::TooltipValue;
    using Engine::Items::TooltipValues::GetItemTooltipText;

    // An hour and a second: the words for hours and seconds differ between English and German.
    ItemTooltipValues values;
    values.addOptionTime = 3601;
    const auto written = [&]
    {
        std::wstring text;
        g_StringTime(values.addOptionTime, text, true);
        return text;
    };
    I18N::SetLocale("en");
    const std::wstring english = GetItemTooltipText(values, TooltipValue::AddOptionDuration);
    CHECK(english == written());
    // The same time after a language change is written again in the new language.
    I18N::SetLocale("de");
    const std::wstring german = GetItemTooltipText(values, TooltipValue::AddOptionDuration);
    CHECK(german == written());
    CHECK(german != english);
    I18N::SetLocale("en");
    CHECK(GetItemTooltipText(values, TooltipValue::AddOptionDuration) == english);
}

// Luck's two lines are its option texts (Data/Items/Tooltips/OptionTexts.json) in the UI's language, the critical
// damage rate with the value of its definition (Data/Items/Options/Luck.json).
TEST_CASE("An item's luck lines are its option texts in the UI's language [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    ItemCreationParams kris = Engine::Items::TooltipSnapshot::FullItemParameters(0, 0);
    kris.WithLuck = true;

    const std::vector<ItemTooltipLine> english = Engine::Items::TooltipSnapshot::TooltipOfParameters(kris);
    CHECK(HasLine(english, L"Luck (success rate of Jewel of Soul +25%)", TEXT_COLOR_BLUE));
    CHECK(HasLine(english, L"Luck (critical damage rate +5%)", TEXT_COLOR_BLUE));
    {
        UiLocaleScope german("de");
        const std::vector<ItemTooltipLine> lines = Engine::Items::TooltipSnapshot::TooltipOfParameters(kris);
        CHECK(HasLine(lines, L"Glück (Erfolgsrate von Juwel der Seele +25%)", TEXT_COLOR_BLUE));
        CHECK(HasLine(lines, L"Glück (kritische Schadensrate +5%)", TEXT_COLOR_BLUE));
    }
    CHECK(Engine::Items::TooltipSnapshot::TooltipOfParameters(kris).size() == english.size());
}

// The tooltip rows are shared by all tooltips, and each tooltip starts with every row empty, white and not bold. The
// Horn of Fenrir's colour lines set their colour but no bold, so they were bold after a tooltip that had a bold row
// there (O31): a tooltip drawn after one that left every row bold and red is the one drawn alone.
TEST_CASE("A tooltip keeps no bold and no colour of the tooltip drawn before [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    // The black Horn of Fenrir.
    ItemCreationParams fenrir = Engine::Items::TooltipSnapshot::FullItemParameters(13, 37);
    fenrir.HasExcellentOption = true;
    fenrir.ExcellentFlags = 1;
    const auto drawnAfter = [&](bool bold, int color)
    {
        for (int row = 0; row < MaxTextListRows; ++row)
        {
            TextBold[row] = bold;
            TextListColor[row] = color;
        }
        return Engine::Items::TooltipSnapshot::TooltipOfParameters(fenrir);
    };

    const std::vector<ItemTooltipLine> alone = drawnAfter(false, TEXT_COLOR_WHITE);
    const std::vector<ItemTooltipLine> afterBold = drawnAfter(true, TEXT_COLOR_RED);
    REQUIRE(afterBold.size() == alone.size());
    for (size_t line = 0; line < alone.size(); ++line)
    {
        CAPTURE(line);
        CHECK(afterBold[line].text == alone[line].text);
        CHECK(afterBold[line].color == alone[line].color);
        CHECK(afterBold[line].bold == alone[line].bold);
    }
    const auto finalDamage = std::find_if(alone.begin(), alone.end(), [](const ItemTooltipLine& line)
                                          { return line.text == Formatted(I18N::Game::IncreaseFinalDamageD, 10); });
    REQUIRE(finalDamage != alone.end());
    CHECK_FALSE(finalDamage->bold);
}

TEST_CASE("The Weapon of Archangel shows its reward weapon's skill mana from the skill data [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeNewDarkWizard(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    int mana = 0;
    gSkillManager.GetSkillInformation(AT_SKILL_CYCLONE, 1, nullptr, &mana, nullptr);
    REQUIRE(mana > 0);
    ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(13, 19);
    params.Level = 1;
    const std::vector<ItemTooltipLine> lines = Engine::Items::TooltipSnapshot::TooltipOfParameters(params);
    SetItemTooltipTextMeasure(nullptr);
    const std::wstring expected = L"Cyclone Cutting skill (Mana:" + std::to_wstring(mana) + L")";
    CHECK(std::any_of(lines.begin(), lines.end(), [&](const ItemTooltipLine& line) { return line.text == expected; }));
}

TEST_CASE("An item's lines drawn after its options follow them [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);
    const auto indexOf = [](const std::vector<ItemTooltipLine>& lines, std::wstring_view start)
    {
        const auto found = std::find_if(lines.begin(), lines.end(),
                                        [&](const ItemTooltipLine& line) { return line.text.starts_with(start); });
        return found != lines.end() ? static_cast<int>(found - lines.begin()) : -1;
    };

    // The Elite Transfer Skeleton Ring's vitality is the hero's level.
    const std::vector<ItemTooltipLine> ring = Engine::Items::TooltipSnapshot::TooltipOfParameters(Engine::Items::TooltipSnapshot::FullItemParameters(13, 39));
    CHECK(indexOf(ring, L"vitality +" + std::to_wstring(hero.Hero().Level)) >= 0);

    // The Pet Skeleton leaves out the blank line after the options (its own tooltip layout change hides
    // blankAfterOptions): one blank line, its options', comes before its lines, not two.
    const std::vector<ItemTooltipLine> pet = Engine::Items::TooltipSnapshot::TooltipOfParameters(Engine::Items::TooltipSnapshot::FullItemParameters(13, 123));
    const int equipping = indexOf(pet, L"Equipping along with a Skeleton");
    REQUIRE(equipping > 1);
    CHECK(pet[equipping - 1].text == L"\n");
    CHECK(pet[equipping - 2].text != L"\n");
    // The Panda Ring's blank line is there.
    const std::vector<ItemTooltipLine> panda = Engine::Items::TooltipSnapshot::TooltipOfParameters(Engine::Items::TooltipSnapshot::FullItemParameters(13, 76));
    const int transform = indexOf(panda, L"Transform");
    REQUIRE(transform > 0);
    CHECK(panda[transform - 1].text == L"\n");
    SetItemTooltipTextMeasure(nullptr);
}

TEST_CASE("The item names of windows and ground labels come from the name lines [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());

    // Without name lines: the name, " +level" above +0, and no "Excellent" or set name.
    CHECK(GetItemNameText(ITEM_SWORD, 0) == L"Kris");
    CHECK(GetItemNameText(ITEM_SWORD, 5) == L"Kris +5");
    ITEM kris;
    FillItemFromParameters(kris, Engine::Items::TooltipSnapshot::FullItemParameters(0, 0));
    kris.ExcellentFlags = 1;
    CHECK(GetItemNameText(kris.Type, kris.Level, &kris) == L"Kris");

    // A name line's text at its levels; the standard name where none holds.
    CHECK(GetItemNameText(ITEM_BOX_OF_LUCK, 4) == L"Olive of love");
    CHECK(GetItemNameText(ITEM_LOST_MAP, 0) == L"Lost Map");
    CHECK(GetItemNameText(ITEM_LOST_MAP, 3) == L"Lost Map +3");
    CHECK(GetItemNameText(ITEM_SPIRIT, 0) == L"Spirit of Dark horse");
    // The Weapon of Archangel's level names the weapon; a dropped one keeps it (CreateItemDrop), so its ground label
    // names the right one.
    CHECK(GetItemNameText(ITEM_WEAPON_OF_ARCHANGEL, 0) == L"Absolute Staff of Archangel");
    CHECK(GetItemNameText(ITEM_WEAPON_OF_ARCHANGEL, 1) == L"Absolute Sword of Archangel");
    CHECK(GetItemNameText(ITEM_WEAPON_OF_ARCHANGEL, 2) == L"Absolute Crossbow of Archangel");

    // A line's condition on the item: without the item, its options read 0.
    CHECK(GetItemNameText(ITEM_HORN_OF_FENRIR, 0) == L"Horn of Fenrir");
    ITEM horn;
    FillItemFromParameters(horn, Engine::Items::TooltipSnapshot::FullItemParameters(13, 37));
    horn.ExcellentFlags = 1;
    CHECK(GetItemNameText(horn.Type, 0, &horn) == L"Horn of Fenrir +Destroy");

    wchar_t name[64] = L"";
    GetItemName(ITEM_BOX_OF_LUCK, 4, name);
    CHECK(std::wstring(name) == L"Olive of love");
    CHECK(GetItemNameText(-1, 0).empty());
}

// The item cases moved into the data with their translations: a lost language or a broken placeholder shows here, as
// the tooltip snapshot is English.
TEST_CASE("The item cases' lines are in the UI's language [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    TextMeasureScope measure(&FixedWidthMeasure);
    UiLocaleScope german("de");

    const auto lines = [](int group, int number, int level)
    {
        ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(group, number);
        params.Level = static_cast<BYTE>(level);
        std::vector<std::wstring> texts;
        for (const ItemTooltipLine& line : Engine::Items::TooltipSnapshot::TooltipOfParameters(params))
        {
            texts.push_back(line.text);
        }
        return texts;
    };
    const auto has = [](const std::vector<std::wstring>& texts, const std::wstring& text)
    { return std::find(texts.begin(), texts.end(), text) != texts.end(); };

    const std::vector<std::wstring> bundle = lines(12, 30, 0);
    const std::vector<std::wstring> arrows = lines(4, 15, 1);
    const std::vector<std::wstring> boxOfLuck = lines(14, 11, 14);
    const std::vector<std::wstring> jackOLantern = lines(14, 46, 0);

    CHECK(has(bundle, L"10 Juwel des Segens kombiniert"));
    CHECK(has(bundle, L"Kann nach dem Zerlegen verwendet werden"));
    CHECK(has(arrows, L"Erhöht den Schaden um 3%"));
    CHECK(has(arrows, L"Zusätzlicher Schaden +1"));
    CHECK(has(boxOfLuck, L"Freier Eintritt nach Kalima"));
    CHECK(has(boxOfLuck, L"Kann nicht verkauft werden."));
    CHECK(std::any_of(jackOLantern.begin(), jackOLantern.end(),
                      [](const std::wstring& text)
                      {
                          return text.starts_with(L"Angriffsgeschwindigkeit +") &&
                                 text.find(L'{') == std::wstring::npos;
                      }));
}

TEST_CASE("A ground label takes its look from the item's own style or else the standard rules [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());

    // The item at `level`, dropped and drawn with `modelType` (its own model when left out), as CreateItemDrop does.
    const auto at = [](int group, int number, int level)
    {
        ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(group, number);
        params.Level = static_cast<BYTE>(level);
        return params;
    };
    const auto label = [](const ItemCreationParams& params, int modelType = -1)
    {
        ITEM item;
        FillItemFromParameters(item, params);
        OBJECT object{};
        object.Type = modelType >= 0 ? modelType : Data::Items::ToModelSlot(item.Type);
        return DescribeGroundItemLabel(&object, &item);
    };
    const auto rgb = [](DWORD red, DWORD green, DWORD blue) { return red + (green << 8) + (blue << 16) + 0xFF000000u; };
    const DWORD black = rgb(0, 0, 0);

    // An item's own style: a ticket, a jewel in bold.
    const GroundItemLabel ticket = label(at(13, 46, 0));
    CHECK(ticket.text == L"Devil Square Ticket");
    CHECK(ticket.textColor == rgb(0xe5, 0x87, 0x21));
    CHECK(ticket.backgroundColor == black);
    CHECK_FALSE(ticket.bold);
    CHECK(ticket.style == "ticket");
    const GroundItemLabel bless = label(at(14, 13, 0));
    CHECK(bless.textColor == rgb(0xff, 0xcc, 0x19));
    CHECK(bless.bold);
    // Only at its levels: the Pink Chocolate Box is pink at +0 and +1 (drawn as an event model at +1), white above.
    CHECK(label(at(14, 32, 1), MODEL_EVENT + 21).textColor == rgb(0xff, 0x4c, 0xff));
    CHECK(label(at(14, 32, 2)).textColor == rgb(0xff, 0xff, 0xff));
    // An own style has no options after the name.
    ItemCreationParams luckyTicket = at(13, 46, 0);
    luckyTicket.WithLuck = true;
    CHECK(label(luckyTicket).text == L"Devil Square Ticket");

    // The standard rules: by level, ...
    CHECK(label(at(0, 0, 0)).textColor == rgb(0xb2, 0xb2, 0xb2));
    CHECK(label(at(0, 0, 3)).textColor == rgb(0xff, 0x7f, 0x33));
    CHECK(label(at(0, 0, 9)).textColor == rgb(0xff, 0xcc, 0x19));
    // (by the style's name: other styles look the same, such as "orbOfSummoning" as "level0")
    CHECK(label(at(0, 0, 0)).style == "level0");
    CHECK(label(at(0, 0, 9)).style == "level7up");
    // ... blue with an option below +7, the options after the name, ...
    ItemCreationParams luckyKris = at(0, 0, 3);
    luckyKris.WithLuck = true;
    const GroundItemLabel lucky = label(luckyKris);
    CHECK(lucky.textColor == rgb(0x66, 0xb2, 0xff));
    CHECK(lucky.text == std::wstring(L"Kris +3") + I18N::Game::Luck);
    CHECK(lucky.style == "withOptions");
    // ... green when excellent (active excellent options), not wings with the excellent byte, ...
    const auto excellent = [&](int group, int number)
    {
        ItemCreationParams params = at(group, number, 0);
        params.HasExcellentOption = true;
        params.ExcellentFlags = 1;
        return label(params).textColor;
    };
    CHECK(excellent(0, 0) == rgb(0x19, 0xff, 0x7f));
    CHECK(excellent(12, 0) == rgb(0xb2, 0xb2, 0xb2));
    CHECK(excellent(12, 3) == rgb(0xb2, 0xb2, 0xb2));
    // ... and the Horn of Fenrir with a colour, until its options move into data, ...
    CHECK(excellent(13, 37) == rgb(0x19, 0xff, 0x7f));
    // ... a set item green on blue and bold after its set's name, but not an item whose discriminator names no set.
    ItemCreationParams rapier = at(0, 2, 0);
    rapier.IsAncient = true;
    rapier.AncientDiscriminator = 1;
    const GroundItemLabel setItem = label(rapier);
    CHECK(setItem.text == L"Ceto's Rapier");
    CHECK(setItem.textColor == rgb(0, 0xff, 0));
    CHECK(setItem.backgroundColor == rgb(0x3c, 0x3c, 0xc8));
    CHECK(setItem.bold);
    ItemCreationParams kris = at(0, 0, 0);
    kris.IsAncient = true;
    kris.AncientDiscriminator = 1;
    CHECK(label(kris).textColor == rgb(0xb2, 0xb2, 0xb2));
    // The set name is the item's, also for an item drawn as an event model, whose model names no item.
    const GroundItemLabel eventModelSetItem = label(rapier, MODEL_EVENT + 5);
    CHECK(eventModelSetItem.text == L"Ceto's Rapier");
    CHECK(eventModelSetItem.textColor == rgb(0, 0xff, 0));
    // A tag is the drawn model's item's: the Weapon of Archangel at +0 is drawn as the divine staff.
    CHECK(label(at(13, 19, 0), MODEL_DIVINE_STAFF_OF_ARCHANGEL).textColor == rgb(0xff, 0x19, 0xff));
    CHECK(label(at(13, 19, 3)).textColor == rgb(0xff, 0x7f, 0x33));

    // Zen shows its amount, its level.
    ITEM zen;
    FillItemFromParameters(zen, at(14, 15, 0));
    zen.Level = 123456;
    OBJECT zenObject{};
    zenObject.Type = MODEL_ZEN;
    const GroundItemLabel zenLabel = DescribeGroundItemLabel(&zenObject, &zen);
    CHECK(zenLabel.text == L"Zen 123456");
    CHECK(zenLabel.textColor == rgb(0xff, 0xcc, 0x19));
}

// The drawn model a drop takes, which the ground label's tag conditions read: the Weapon of Archangel's level picks one of
// the divine weapons, a chocolate box opened at +1 and a Box of Luck's kinds have models of their own.
TEST_CASE("A dropped item is drawn with its own model but for some items at some levels [data][items][tooltip]")
{
    using Engine::Items::Drops::DrawnModel;
    CHECK(DrawnModel(ITEM_WEAPON_OF_ARCHANGEL, 0) == MODEL_DIVINE_STAFF_OF_ARCHANGEL);
    CHECK(DrawnModel(ITEM_WEAPON_OF_ARCHANGEL, 1) == MODEL_DIVINE_SWORD_OF_ARCHANGEL);
    CHECK(DrawnModel(ITEM_WEAPON_OF_ARCHANGEL, 2) == MODEL_DIVINE_CB_OF_ARCHANGEL);
    CHECK(DrawnModel(ITEM_WEAPON_OF_ARCHANGEL, 3) == Data::Items::ToModelSlot(ITEM_WEAPON_OF_ARCHANGEL));
    CHECK(DrawnModel(ITEM_RED_CHOCOLATE_BOX, 1) == MODEL_EVENT + 22);
    CHECK(DrawnModel(ITEM_RED_CHOCOLATE_BOX, 0) == Data::Items::ToModelSlot(ITEM_RED_CHOCOLATE_BOX));
    CHECK(DrawnModel(ITEM_BOX_OF_LUCK, 2) == MODEL_EVENT + 5);
    CHECK(DrawnModel(ITEM_BOX_OF_LUCK, 4) == Data::Items::ToModelSlot(ITEM_BOX_OF_LUCK));
    CHECK(DrawnModel(ITEM_GEMSTONE, 0) == MODEL_GEMSTONE);
    CHECK(DrawnModel(ITEM_ZEN, 0) == MODEL_ZEN);
    CHECK(DrawnModel(Data::Items::MakeItemType(0, 1), 9) == Data::Items::ToModelSlot(Data::Items::MakeItemType(0, 1)));
}

// The option lines are the lines the full item has and the plain one doesn't (luck, skill, the option, the excellent
// options); an item's restriction drawn after its options comes after the last of them.
TEST_CASE("A transformation ring's restriction comes after its option lines [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    // Its start: the line wraps at the tooltip's width.
    const std::wstring restriction = L"Unable to Equip with a Different";
    for (const int number : {10, 39, 41, 68, 76, 122})
    {
        INFO("13/" << number);
        // A transformation ring links no options: one linked for the test gives it option lines to come after.
        const int type = Data::Items::MakeItemType(13, number);
        const Data::Items::ItemDefinition shipped = *g_ItemDatabase.Find(type);
        Data::Items::ItemDefinition linked = shipped;
        linked.options.push_back("excellentDefense");
        g_ItemDatabase.Set(linked);
        const std::vector<ItemTooltipLine> plain = Engine::Items::TooltipSnapshot::TooltipOfParameters(Engine::Items::TooltipSnapshot::FullItemParameters(13, number));
        ItemCreationParams full = Engine::Items::TooltipSnapshot::FullItemParameters(13, number);
        full.WithLuck = true;
        full.WithSkill = true;
        full.WithOption = true;
        full.OptionLevel = 4;
        full.HasExcellentOption = true;
        full.ExcellentFlags = 63;
        const std::vector<ItemTooltipLine> lines = Engine::Items::TooltipSnapshot::TooltipOfParameters(full);

        const auto at = std::find_if(lines.begin(), lines.end(),
                                     [&](const ItemTooltipLine& line) { return line.text.starts_with(restriction); });
        std::string shown;
        for (const ItemTooltipLine& line : lines)
        {
            shown += Core::Text::ToUtf8(line.text.c_str()) + " | ";
        }
        INFO(shown);
        g_ItemDatabase.Set(shipped);
        if (at == lines.end())
        {
            CHECK(at != lines.end());
            continue;
        }
        int lastOption = -1;
        for (int index = 0; index < static_cast<int>(lines.size()); ++index)
        {
            const bool inPlain = std::any_of(plain.begin(), plain.end(), [&](const ItemTooltipLine& line)
                                             { return line.text == lines[index].text; });
            if (!inPlain && lines[index].text != L"\n")
            {
                lastOption = index;
            }
        }
        CHECK(lastOption >= 0);
        CHECK(at - lines.begin() > lastOption);
    }

    SetItemTooltipTextMeasure(nullptr);
}

TEST_CASE("A class condition holds for a hero of that class [data][items][tooltip]")
{
    HeroScope hero;
    Data::Items::TooltipCondition darkLord;
    std::string error;
    REQUIRE(Data::Items::ReadTooltipCondition("class:darkLord", darkLord, error));
    CHECK(Data::Items::WriteTooltipCondition(darkLord) == "class:darkLord");
    CHECK_FALSE(Data::Items::ReadTooltipCondition("class:darkLrod", darkLord, error));
    CHECK(error.find("names no class") != std::string::npos);
    REQUIRE(Data::Items::ReadTooltipCondition("class:darkLord", darkLord, error));

    const ItemTooltipValues values;
    const std::vector<Data::Items::TooltipCondition> conditions = {darkLord};
    ::Hero->Class = CLASS_DARK_LORD;
    CHECK(Engine::Items::TooltipValues::AreTooltipConditionsMet(conditions, 0, 0, values));
    ::Hero->Class = CLASS_WIZARD;
    CHECK_FALSE(Engine::Items::TooltipValues::AreTooltipConditionsMet(conditions, 0, 0, values));
    // A Lord Emperor is a Dark Lord too.
    ::Hero->Class = CLASS_LORDEMPEROR;
    CHECK(Engine::Items::TooltipValues::AreTooltipConditionsMet(conditions, 0, 0, values));
}

// The second chain's cases with conditions, as the tooltip shows them: the Command Fruit's class line, white for a
// Dark Lord and dark red for the other classes, and the Wizard's Ring's lines by its level.
TEST_CASE("The Command Fruit's class line and the Wizard's Ring's lines follow the hero and the level "
          "[data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    ItemCreationParams fruit = Engine::Items::TooltipSnapshot::FullItemParameters(13, 15);
    fruit.Level = 4;
    ::Hero->Class = CLASS_DARK_LORD;
    CHECK(HasLine(Engine::Items::TooltipSnapshot::TooltipOfParameters(fruit), L"Can be equipped by Dark Lord", TEXT_COLOR_WHITE));
    ::Hero->Class = CLASS_LORDEMPEROR;
    CHECK(HasLine(Engine::Items::TooltipSnapshot::TooltipOfParameters(fruit), L"Can be equipped by Dark Lord", TEXT_COLOR_WHITE));
    ::Hero->Class = CLASS_WIZARD;
    CHECK(HasLine(Engine::Items::TooltipSnapshot::TooltipOfParameters(fruit), L"Can be equipped by Dark Lord", TEXT_COLOR_DARKRED));

    // The Wizard's Ring: +0 and +3 can't be repaired and show their durability; +1 and +2 are the event rings, which
    // say instead when they can be dropped and that they can't be stored, traded or sold.
    for (const int level : {0, 1, 2, 3})
    {
        INFO("+" << level);
        ItemCreationParams ring = Engine::Items::TooltipSnapshot::FullItemParameters(13, 20);
        ring.Level = static_cast<BYTE>(level);
        const std::vector<ItemTooltipLine> lines = Engine::Items::TooltipSnapshot::TooltipOfParameters(ring);
        const bool eventRing = level == 1 || level == 2;
        CHECK(HasLine(lines, L"Cannot Repair", TEXT_COLOR_RED) == !eventRing);
        CHECK(std::any_of(lines.begin(), lines.end(),
                          [](const ItemTooltipLine& line) { return line.text.starts_with(L"Durability:"); }) ==
              !eventRing);
        CHECK(HasLine(lines, L"Can be dropped after level 40") == (level == 1));
        CHECK(HasLine(lines, L"Can be dropped after level 80") == (level == 2));
        CHECK(HasLine(lines, L"Cannot be sold.", TEXT_COLOR_RED) == eventRing);
    }

    SetItemTooltipTextMeasure(nullptr);
}

// The standard name's color, by precedence: ancient, socket, excellent with an option, +7 and above, an option, else
// white. The name is the tooltip's first line that isn't blank.
TEST_CASE("A tooltip's name color goes by the item's kind, level and options in their order [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);
    const auto name = [](int level, bool luck, bool excellent, bool ancient)
    {
        ItemCreationParams kris = Engine::Items::TooltipSnapshot::FullItemParameters(0, 0);
        kris.Level = static_cast<BYTE>(level);
        kris.WithLuck = luck;
        kris.HasExcellentOption = excellent;
        kris.ExcellentFlags = excellent ? 1 : 0;
        kris.IsAncient = ancient;
        kris.AncientDiscriminator = ancient ? 1 : 0;
        const std::vector<ItemTooltipLine> lines = Engine::Items::TooltipSnapshot::TooltipOfParameters(kris);
        const auto name = std::find_if(lines.begin(), lines.end(),
                                       [](const ItemTooltipLine& line) { return line.text != L"\n"; });
        REQUIRE(name != lines.end());
        return *name;
    };

    const ItemTooltipLine plain = name(0, false, false, false);
    CHECK(plain.text == L"Kris");
    CHECK(plain.color == TEXT_COLOR_WHITE);
    CHECK(name(0, true, false, false).color == TEXT_COLOR_BLUE);
    CHECK(name(7, false, false, false).color == TEXT_COLOR_YELLOW);
    // +7 and above wins over an option, excellent with an option over the level, ancient over all.
    CHECK(name(9, true, false, false).color == TEXT_COLOR_YELLOW);
    CHECK(name(9, true, true, false).color == TEXT_COLOR_GREEN);
    CHECK(name(9, true, true, true).color == TEXT_COLOR_GREEN_BLUE);

    // In the item names' language, with translated item names on.
    const std::string uiLocale = I18N::GetCurrentLocale();
    const bool translateItemNames = g_ItemDataHandler.GetTranslateItemNames();
    g_ItemDataHandler.SetTranslateItemNames(true);
    I18N::SetLocale("pt");
    const std::wstring portuguese = name(9, false, false, false).text;
    I18N::SetLocale(uiLocale.c_str());
    g_ItemDataHandler.SetTranslateItemNames(translateItemNames);
    CHECK(portuguese == L"Cris +9");

    SetItemTooltipTextMeasure(nullptr);
}

// The quests, the mixes, the server's messages and the ground labels name an item with GetItemName: for every item at
// every level, the name is the tooltip's first line that isn't blank, which the recorded snapshot covers.
TEST_CASE("Every item's name at every level is its tooltip's name [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    int names = 0;
    int different = 0;
    for (const Data::Items::ItemDefinition& definition : g_ItemDatabase.GetAllSlots())
    {
        if (!definition.Exists())
        {
            continue;
        }
        for (int level = 0; level < Data::Items::ItemLevelCount; ++level)
        {
            ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(definition.group, definition.number);
            params.Level = static_cast<BYTE>(level);
            const std::vector<ItemTooltipLine> lines = Engine::Items::TooltipSnapshot::TooltipOfParameters(params);
            // The name is the first line that isn't blank.
            const auto first = std::find_if(lines.begin(), lines.end(),
                                            [](const ItemTooltipLine& line) { return line.text != L"\n"; });
            if (first == lines.end())
            {
                continue;
            }
            const int type = definition.group * MAX_ITEM_INDEX + definition.number;
            const std::wstring name = GetItemNameText(type, level);
            wchar_t buffer[128] = L"";
            GetItemName(type, level, buffer);
            ++names;
            if (name != first->text || std::wstring(buffer) != name)
            {
                if (++different <= 5)
                {
                    INFO(definition.group << "/" << definition.number << " +" << level);
                    CHECK(Core::Text::ToUtf8(name.c_str()) == Core::Text::ToUtf8(first->text.c_str()));
                    CHECK(Core::Text::ToUtf8(buffer) == Core::Text::ToUtf8(name.c_str()));
                }
            }
        }
    }
    SetItemTooltipTextMeasure(nullptr);
    CHECK(names > 911 * 10);
    CHECK(different == 0);
}

// The ten jewel and stone bundles name their count, 10 per level from 10 at +0, in the item names' language.
TEST_CASE("A bundle's name has its count at every level [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;

    const std::pair<int, std::wstring> bundles[] = {
        {30, L"Bundle of Jewel of Bless"},        {31, L"Bundle of Jewel of Soul"},
        {136, L"Bundle of Jewel of Life"},        {137, L"Bundle of Jewel of Creation"},
        {138, L"Bundle of Jewel of Guardian"},    {139, L"Bundle of Gemstone"},
        {140, L"Bundle of Jewel of Harmony"},     {141, L"Bundle of Jewel of Chaos"},
        {142, L"Bundle of Lower Refining Stone"}, {143, L"Bundle of Higher Refining Stone"},
    };
    for (const auto& [number, name] : bundles)
    {
        for (int level = 0; level <= 3; ++level)
        {
            INFO("12/" << number << " +" << level);
            CHECK(GetItemNameText(ITEM_WING + number, level) == name + L" x" + std::to_wstring(10 * (level + 1)));
        }
    }

    // In another language, with translated item names on: the translated name, the same count.
    const std::string uiLocale = I18N::GetCurrentLocale();
    const bool translateItemNames = g_ItemDataHandler.GetTranslateItemNames();
    g_ItemDataHandler.SetTranslateItemNames(true);
    I18N::SetLocale("es");
    const std::wstring spanish = GetItemNameText(ITEM_WING + 142, 3);
    I18N::SetLocale(uiLocale.c_str());
    g_ItemDataHandler.SetTranslateItemNames(translateItemNames);
    CHECK(spanish == L"Fardo de Piedras de Más Baja Refinación x40");
}

TEST_CASE("With translated item names off, the names are English and the rest of the tooltip is translated "
          "[data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);
    const std::string uiLocale = I18N::GetCurrentLocale();
    const bool translateItemNames = g_ItemDataHandler.GetTranslateItemNames();
    g_ItemDataHandler.SetTranslateItemNames(false);
    I18N::SetLocale("de");
    const auto has = [](const std::vector<ItemTooltipLine>& lines, std::wstring_view start)
    {
        return std::any_of(lines.begin(), lines.end(),
                           [&](const ItemTooltipLine& line) { return line.text.starts_with(start); });
    };

    // The Wings of Elf: the standard name, the stat lines of the tooltip file.
    const std::vector<ItemTooltipLine> wings = Engine::Items::TooltipSnapshot::TooltipOfParameters(Engine::Items::TooltipSnapshot::FullItemParameters(12, 0));
    // A name line's text, here the +0 Transformation Ring's.
    const std::vector<ItemTooltipLine> ring = Engine::Items::TooltipSnapshot::TooltipOfParameters(Engine::Items::TooltipSnapshot::FullItemParameters(13, 10));

    I18N::SetLocale(uiLocale.c_str());
    g_ItemDataHandler.SetTranslateItemNames(translateItemNames);
    SetItemTooltipTextMeasure(nullptr);

    CHECK(has(wings, L"Wings of Elf"));
    CHECK(has(wings, L"Verteidigung:"));
    CHECK(has(wings, L"Haltbarkeit:"));
    CHECK_FALSE(has(wings, L"Defense:"));
    CHECK(std::any_of(ring.begin(), ring.end(),
                      [](const ItemTooltipLine& line) { return line.text.ends_with(L"Transformation Ring"); }));
}

// A full item's durability is the one the repair window counts as full (CalcMaxDurability): it grows with the level,
// an excellent or ancient option raises it, a staff or stick starts from its magic durability, and the item's byte
// holds at most 255.
TEST_CASE("An item's full durability follows its level, options and magic durability [data][items][tooltip]")
{
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());

    const auto full = [](int group, int number, int level, BYTE excellent, BYTE ancient)
    {
        ItemCreationParams params = Engine::Items::TooltipSnapshot::FullItemParameters(group, number);
        params.Level = static_cast<BYTE>(level);
        params.HasExcellentOption = excellent > 0;
        params.ExcellentFlags = excellent;
        params.IsAncient = ancient > 0;
        params.AncientDiscriminator = ancient;
        return static_cast<int>(Engine::Items::TooltipSnapshot::FullDurability(params));
    };
    // The Kris (0/0): 20 at +0, 34 at +9, 15 more with an excellent option, 20 more as an ancient item.
    CHECK(full(0, 0, 0, 0, 0) == 20);
    CHECK(full(0, 0, 9, 0, 0) == 34);
    CHECK(full(0, 0, 0, 1, 0) == 35);
    CHECK(full(0, 0, 0, 0, 1) == 40);
    // The Skull Staff (5/0) and the Storm Blitz Stick (5/19) have no durability of their own, only a magic one.
    CHECK(full(5, 0, 0, 0, 0) == 20);
    CHECK(full(5, 19, 0, 0, 0) == 95);
    // The Dark Horse (13/4) is at 255 already; its excellent option's 15 more don't fit the byte.
    CHECK(full(13, 4, 0, 1, 0) == 255);
}

#ifdef MU_ENABLE_CONTROL_SOCKET
namespace
{
std::string RunCommand(std::string (*command)(const App::Control::Request&, std::unique_ptr<App::Control::Act>&),
                       const std::string& raw)
{
    std::unique_ptr<App::Control::Act> act;
    return command(App::Control::Request::Parse(raw), act);
}
} // namespace

// Without `durability`, `tooltip` and `repair-tooltip` make a full item, at the durability the repair window counts as
// full, so its repair costs nothing; the item's level and options count. The drawn repair tooltip's RepairEnable stays
// as it is.
TEST_CASE("The item commands make a full item when the durability is left out [data][items][tooltip][control]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    SetItemTooltipTextMeasure(&FixedWidthMeasure);

    const std::pair<const char*, int> items[] = {
        {R"("group":0,"number":0,"level":9)", 34}, // the Kris +9
        {R"("group":0,"number":0,"excellent":1)", 35},
        {R"("group":0,"number":0,"ancient":1)", 40},
        {R"("group":5,"number":0)", 20},  // the Skull Staff
        {R"("group":5,"number":19)", 95}, // the Storm Blitz Stick
    };
    const int repairEnable = RepairEnable;
    RepairEnable = 7;
    for (const auto& [fields, full] : items)
    {
        INFO(fields);
        const std::string durability = Core::Text::ToUtf8(Formatted(L"Durability: [%d/%d]", full, full).c_str());
        const std::string tooltip =
            RunCommand(&App::Control::Commands::ItemTooltip, std::string(R"({"cmd":"tooltip",)") + fields + "}");
        CHECK(tooltip.find(durability) != std::string::npos);
        const std::string repair = RunCommand(&App::Control::Commands::RepairTooltip,
                                              std::string(R"({"cmd":"repair-tooltip",)") + fields + "}");
        CHECK(repair.find(durability) != std::string::npos);
        CHECK(repair.find("Repairing cost: 0") != std::string::npos);
    }
    CHECK(RepairEnable == 7);
    RepairEnable = repairEnable;

    // A durability given is kept.
    const std::string worn = RunCommand(&App::Control::Commands::ItemTooltip,
                                        R"({"cmd":"tooltip","group":0,"number":0,"level":9,"durability":20})");
    CHECK(worn.find("Durability: [20/34]") != std::string::npos);
    SetItemTooltipTextMeasure(nullptr);
}
#endif

// D72: the class lines are one layout line written for each class the item names (white for the hero who can use
// it, dark red for the others, none when every class can), and the boots' and gloves' +5 lines are layout lines.
TEST_CASE("The tooltip's class lines and the boots' and gloves' lines come from the layout [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    TextMeasureScope measure(&FixedWidthMeasure);
    HeroScope hero;
    const auto lines = [](int group, int number, int level)
    {
        ItemCreationParams parameters = Engine::Items::TooltipSnapshot::FullItemParameters(group, number);
        parameters.Level = static_cast<BYTE>(level);
        return Engine::Items::TooltipSnapshot::TooltipOfParameters(parameters);
    };
    const auto find = [](const std::vector<ItemTooltipLine>& tooltip, const std::wstring& text)
    {
        return std::find_if(tooltip.begin(), tooltip.end(), [&](const ItemTooltipLine& line) { return line.text == text; });
    };
    const auto has = [](const std::vector<ItemTooltipLine>& tooltip, const std::wstring& text)
    {
        return std::any_of(tooltip.begin(), tooltip.end(), [&](const ItemTooltipLine& line) { return line.text == text; });
    };

    MakeBladeMaster(hero.Hero());
    ::Hero->Class = hero.Hero().Class;
    // The Dragon Helm is the Dark Knight's.
    std::vector<ItemTooltipLine> helm = lines(7, 1, 0);
    auto knight = find(helm, L"Can be equipped by Dark Knight");
    REQUIRE(knight != helm.end());
    CHECK(knight->color == TEXT_COLOR_WHITE);
    CHECK_FALSE(knight->bold);
    // With the blank row before it.
    CHECK(std::prev(knight)->text == L"\n");
    // The Bronze Boots name three classes, in the classes' order.
    const std::vector<ItemTooltipLine> boots = lines(11, 0, 0);
    const auto first = find(boots, L"Can be equipped by Dark Knight");
    REQUIRE(first != boots.end());
    REQUIRE(std::next(first, 2) < boots.end());
    CHECK(std::next(first)->text == L"Can be equipped by Magic Gladiator");
    CHECK(std::next(first)->color == TEXT_COLOR_DARKRED);
    CHECK(std::next(first, 2)->text == L"Can be equipped by Dark Lord");
    // Every class can use the Kris: no class lines.
    const std::vector<ItemTooltipLine> kris = lines(0, 0, 0);
    CHECK(std::none_of(kris.begin(), kris.end(),
                       [](const ItemTooltipLine& line) { return line.text.starts_with(L"Can be equipped by"); }));
    // The Horn of Fenrir names every class too, but four of them at their second class: not every class can use it
    // from its first class, so the class lines would say so (its preset hides them). The original client left the
    // class lines out only for an item every class can use from level 1.
    const auto allClasses = [](int group, int number)
    {
        ITEM item{};
        FillItemFromParameters(item, Engine::Items::TooltipSnapshot::FullItemParameters(group, number));
        return Engine::Items::TooltipValues::ComputeItemTooltipValues(item).allClasses;
    };
    CHECK(allClasses(0, 0));
    CHECK_FALSE(allClasses(13, 37));

    // A level the class skips names its next class, the first that can use the item (a Magic Gladiator's second is
    // the Dual Master); a level above the third names no class, so the row is left out.
    BYTE(&required)[MAX_CLASS] = ItemAttribute[Data::Items::MakeItemType(7, 1)].RequireClass;
    std::array<BYTE, MAX_CLASS> savedClasses{};
    std::copy(std::begin(required), std::end(required), savedClasses.begin());
    required[CLASS_DARK] = 2;
    required[CLASS_DARK_LORD] = 4;
    const std::vector<ItemTooltipLine> skipping = lines(7, 1, 0);
    std::copy(savedClasses.begin(), savedClasses.end(), std::begin(required));
    const auto knightRow = find(skipping, L"Can be equipped by Dark Knight");
    REQUIRE(knightRow != skipping.end());
    REQUIRE(std::next(knightRow) != skipping.end());
    CHECK(std::next(knightRow)->text == L"Can be equipped by Dual Master");
    CHECK(std::count_if(skipping.begin(), skipping.end(),
                        [](const ItemTooltipLine& line) { return line.text.starts_with(L"Can be equipped by"); }) == 2);

    MakeNewDarkWizard(hero.Hero());
    ::Hero->Class = hero.Hero().Class;
    helm = lines(7, 1, 0);
    knight = find(helm, L"Can be equipped by Dark Knight");
    REQUIRE(knight != helm.end());
    CHECK(knight->color == TEXT_COLOR_DARKRED);

    // From +5 up, after the class lines and a blank row.
    CHECK_FALSE(has(lines(11, 0, 4), L"Increases moving speed"));
    const std::vector<ItemTooltipLine> fast = lines(11, 0, 5);
    const auto moving = find(fast, L"Increases moving speed");
    REQUIRE(moving != fast.end());
    CHECK(moving->color == TEXT_COLOR_BLUE);
    CHECK(moving->bold);
    CHECK(std::prev(moving)->text == L"\n");
    CHECK(has(lines(10, 0, 5), L"Swimming speed increase"));
    CHECK_FALSE(has(lines(10, 0, 5), L"Increases moving speed"));
}

namespace
{
// Puts a changed item into the item database (ItemDatabase::Set, which every build has) and the item as it was back
// at the end, also when a check stops the test.
class ItemDefinitionScope
{
public:
    ItemDefinitionScope(Data::Items::ItemDefinition original, const Data::Items::ItemDefinition& changed)
        : m_original(std::move(original))
    {
        g_ItemDatabase.Set(changed);
    }
    ~ItemDefinitionScope()
    {
        g_ItemDatabase.Set(m_original);
    }
    ItemDefinitionScope(const ItemDefinitionScope&) = delete;
    ItemDefinitionScope& operator=(const ItemDefinitionScope&) = delete;

private:
    Data::Items::ItemDefinition m_original;
};
} // namespace

// D73: a line an item adds to its layout itself shows where it says, at its levels.
TEST_CASE("A line an item adds to its tooltip layout shows after its line [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    TextMeasureScope measure(&FixedWidthMeasure);
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    ::Hero->Class = hero.Hero().Class;

    const Data::Items::ItemDefinition* stored = g_ItemDatabase.Find(Data::Items::MakeItemType(7, 1));
    REQUIRE(stored != nullptr);
    Data::Items::ItemDefinition helm = *stored;
    Data::Items::ItemDescriptionLine own;
    own.text.Set("en", "A line of its own");
    own.color = Data::Items::ItemTextColor::Green;
    own.minLevel = 3;
    const std::wstring longText = L"A long line of its own, which the tooltip wraps to its width as it wraps the "
                                  L"item's description lines, not cut off";
    Data::Items::ItemDescriptionLine longLine;
    longLine.text.Set("en", Core::Text::ToUtf8(longText.c_str()));
    helm.tooltipLayoutChanges.hide = {"classLinesBlank"};
    helm.tooltipLayoutChanges.add = {{"classLines", {own, longLine}}};
    const ItemDefinitionScope changed(*stored, helm);
    const auto lines = [](int level)
    {
        ItemCreationParams parameters = Engine::Items::TooltipSnapshot::FullItemParameters(7, 1);
        parameters.Level = static_cast<BYTE>(level);
        return Engine::Items::TooltipSnapshot::TooltipOfParameters(parameters);
    };
    const std::vector<ItemTooltipLine> tooltip = lines(3);
    const auto knight = std::find_if(tooltip.begin(), tooltip.end(), [](const ItemTooltipLine& line)
                                     { return line.text == L"Can be equipped by Dark Knight"; });
    REQUIRE(knight != tooltip.end());
    REQUIRE(std::next(knight) != tooltip.end());
    CHECK(std::next(knight)->text == L"A line of its own");
    CHECK(std::next(knight)->color == TEXT_COLOR_GREEN);
    // Written as its description lines are: wrapped to the tooltip's width (50 letters of the test's measure), not cut
    // at the end of a row (99 letters).
    std::wstring joined;
    for (auto row = std::next(knight, 2); row != tooltip.end() && joined.size() < longText.size(); ++row)
    {
        CHECK(row->text.size() <= 50);
        joined += (joined.empty() ? L"" : L" ") + row->text;
    }
    CHECK(joined == longText);
    // The blank row before the class lines is hidden.
    CHECK(std::prev(knight)->text != L"\n");
    const std::vector<ItemTooltipLine> low = lines(2);
    CHECK(std::none_of(low.begin(), low.end(), [](const ItemTooltipLine& line) { return line.text == L"A line of its own"; }));
}

// D73: the lines an item adds have rows of their own (MaxItemAddedLineRows), wherever it adds them: added before the
// description, they take none of its rows, and the rest of the tooltip stays.
TEST_CASE("The lines an item adds to its tooltip layout have rows of their own [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    TextMeasureScope measure(&FixedWidthMeasure);
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    ::Hero->Class = hero.Hero().Class;
    const auto tooltipOfJewel = []()
    {
        return Engine::Items::TooltipSnapshot::TooltipOfParameters(
            Engine::Items::TooltipSnapshot::FullItemParameters(14, 13));
    };

    // The Jewel of Bless has a description.
    const Data::Items::ItemDefinition* stored = g_ItemDatabase.Find(Data::Items::MakeItemType(14, 13));
    REQUIRE(stored != nullptr);
    REQUIRE_FALSE(stored->description.empty());
    const std::vector<ItemTooltipLine> before = tooltipOfJewel();
    Data::Items::ItemDefinition jewel = *stored;
    Data::Items::ItemDescriptionLine own;
    own.text.Set("en", "Own");
    jewel.tooltipLayoutChanges.add = {
        {"blankAfterName", std::vector<Data::Items::ItemDescriptionLine>(MaxItemAddedLineRows + 4, own)}};
    const ItemDefinitionScope changed(*stored, jewel);
    const std::vector<ItemTooltipLine> after = tooltipOfJewel();

    const auto isOwn = [](const ItemTooltipLine& line) { return line.text == L"Own"; };
    CHECK(std::count_if(after.begin(), after.end(), isOwn) == MaxItemAddedLineRows);
    std::vector<std::wstring> beforeTexts;
    for (const ItemTooltipLine& line : before)
    {
        beforeTexts.push_back(line.text);
    }
    std::vector<std::wstring> rest;
    for (const ItemTooltipLine& line : after)
    {
        if (!isOwn(line))
        {
            rest.push_back(line.text);
        }
    }
    CHECK(rest == beforeTexts);
}

// A tooltip is built every frame it shows and keeps its item's built layout between them: the layout is built again
// once the item changes, and once it changes back.
TEST_CASE("A tooltip's layout follows a change of its item [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    TextMeasureScope measure(&FixedWidthMeasure);
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    ::Hero->Class = hero.Hero().Class;
    const auto hasOwnLine = []()
    {
        const std::vector<ItemTooltipLine> lines = Engine::Items::TooltipSnapshot::TooltipOfParameters(
            Engine::Items::TooltipSnapshot::FullItemParameters(14, 13));
        return std::any_of(lines.begin(), lines.end(), [](const ItemTooltipLine& line) { return line.text == L"Own"; });
    };

    const Data::Items::ItemDefinition* stored = g_ItemDatabase.Find(Data::Items::MakeItemType(14, 13));
    REQUIRE(stored != nullptr);
    CHECK_FALSE(hasOwnLine());
    {
        Data::Items::ItemDefinition jewel = *stored;
        Data::Items::ItemDescriptionLine own;
        own.text.Set("en", "Own");
        jewel.tooltipLayoutChanges.add = {{"blankAfterName", {own}}};
        const ItemDefinitionScope changed(*stored, jewel);
        CHECK(hasOwnLine());
        // The next frame's tooltip, from the kept layout.
        CHECK(hasOwnLine());
    }
    CHECK_FALSE(hasOwnLine());
}

// MuEditor's Item Tooltip shows the tooltip's name row: DescribeItemTooltipName gives the row the tooltip writes, for
// every item at every level, plain and with every option, and the name line that gives it.
TEST_CASE("The name row Item Tooltip shows is the tooltip's [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    TextMeasureScope measure(&FixedWidthMeasure);
    HeroScope hero;
    MakeBladeMaster(hero.Hero());
    ::Hero->Class = hero.Hero().Class;
    int compared = 0;
    for (const Data::Items::ItemDefinition& definition : g_ItemDatabase.GetAllSlots())
    {
        if (!definition.Exists())
        {
            continue;
        }
        for (const bool full : {false, true})
        {
            for (int level = 0; level < Data::Items::ItemLevelCount; ++level)
            {
                ItemCreationParams parameters =
                    Engine::Items::TooltipSnapshot::FullItemParameters(definition.group, definition.number);
                parameters.Level = static_cast<BYTE>(level);
                parameters.WithLuck = parameters.WithSkill = parameters.WithOption = full;
                parameters.OptionLevel = full ? 4 : 0;
                parameters.HasExcellentOption = full;
                parameters.ExcellentFlags = full ? 63 : 0;
                const std::vector<ItemTooltipLine> lines =
                    Engine::Items::TooltipSnapshot::TooltipOfParameters(parameters);
                // Without a tooltip (a timed item without its end, the Dark Lord's pets): nothing to compare.
                if (lines.size() < 2)
                {
                    continue;
                }
                ITEM item;
                FillItemFromParameters(item, parameters);
                const ItemTooltipNameRow name = DescribeItemTooltipName(item);
                INFO(definition.group << "/" << definition.number << " +" << level << (full ? " full" : ""));
                // After the first row.
                CHECK(name.text == lines[1].text);
                CHECK(name.color == lines[1].color);
                CHECK(lines[1].bold);
                ++compared;
            }
        }
    }
    CHECK(compared > 20000);

    // The Jewel of Bless's yellow is its first name line's; the Kris has none.
    const auto nameOf = [](int group, int number)
    {
        ITEM item;
        FillItemFromParameters(item, Engine::Items::TooltipSnapshot::FullItemParameters(group, number));
        return DescribeItemTooltipName(item);
    };
    CHECK(nameOf(14, 13).nameLine == std::optional<size_t>(0));
    CHECK_FALSE(nameOf(0, 0).nameLine.has_value());
}

// A label style's background alpha is the alpha the game draws the label's box with.
TEST_CASE("A ground label's background takes its style's alpha [data][items][tooltip]")
{
    ProcessLocaleScope locale;
    ClientDataScope client(ClientDirectory);
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    TooltipDataScope data;
    const Data::Items::GroundLabelFile shipped = g_ItemDatabase.GetGroundLabels();
    const auto ticketLabel = []
    {
        ITEM item;
        FillItemFromParameters(item, Engine::Items::TooltipSnapshot::FullItemParameters(13, 46));
        OBJECT object{};
        object.Type = Data::Items::ToModelSlot(item.Type);
        return DescribeGroundItemLabel(&object, &item);
    };
    // The Devil Square Ticket's style, "ticket", is opaque black behind its text.
    CHECK(ticketLabel().backgroundColor == 0xFF000000u);

    Data::Items::GroundLabelFile seeThrough = shipped;
    const auto ticket = std::find_if(seeThrough.styles.begin(), seeThrough.styles.end(),
                                     [](const Data::Items::GroundLabelStyle& style) { return style.name == "ticket"; });
    REQUIRE(ticket != seeThrough.styles.end());
    ticket->background = {0x10, 0x20, 0x30};
    ticket->backgroundAlpha = 0x80;
    g_ItemDatabase.SetGroundLabels(seeThrough);
    CHECK(ticketLabel().backgroundColor == 0x80302010u);
    g_ItemDatabase.SetGroundLabels(shipped);
}
