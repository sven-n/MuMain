#include "stdafx.h"

#include "SkillsJson.h"

#include "Core/Utilities/StringUtils.h"
#include "Data/GameData/ItemData/ItemJsonCommon.h"
#include "Data/GameData/ItemData/ItemJsonFormat.h"
#include "Data/GameData/SkillData/SkillNumber.h"

#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <span>

namespace Data::Skills
{
namespace
{
using Items::ItemDataIssue;
using Items::ItemDataIssueSeverity;
using Items::Json::OrderedJson;

namespace Keys
{
constexpr const char* Skills = "skills";
constexpr const char* Number = "number";
constexpr const char* DisplayName = "displayName";
constexpr const char* DutyClassRequirements = "dutyClassRequirements";
constexpr const char* ClassRequirements = "classRequirements";
constexpr const char* Requirements = "requirements";
constexpr const char* Energy = "energy";
constexpr const char* EnergyPerLevel = "energyPerLevel";
constexpr const char* Level = "level";
constexpr const char* Icon = "icon";
constexpr const char* Atlas = "atlas";
constexpr const char* Column = "column";
constexpr const char* Row = "row";
} // namespace Keys

// The icon atlases by SkillIconAtlas, None first; the normal ones are 12 x 9 cells, the master one 25 x 18.
struct IconAtlasShape
{
    const char* name;
    int columns;
    int rows;
};
constexpr std::array<IconAtlasShape, 6> IconAtlases = {{
    {"", 0, 0},
    {"skill1", 12, 9},
    {"skill2", 12, 9},
    {"skill3", 12, 9},
    {"command", 12, 9},
    {"master", 25, 18},
}};

// A field the file names by word: the names by value, and the value of a field that is left out.
struct NamedField
{
    const char* key;
    std::span<const char* const> names;
    int missing;
};

constexpr std::array<const char*, 4> TypeNames = {"attack", "buff", "debuff", "friendly"};
constexpr std::array<const char*, 5> UseTypeNames = {"normal", "master", "brand", "masterTree", "masterTreeCast"};
// The elements as the set options name them (29 ice to 35 water).
constexpr std::array<const char*, 7> MasteryTypeNames = {"ice",   "poison", "lightning", "fire",
                                                         "earth", "wind",   "water"};
// The mastery type of a skill of no element.
constexpr int NoMasteryType = 255;

// The named fields of a row, in the file's order. TAttribute is SKILL_ATTRIBUTE or const SKILL_ATTRIBUTE.
template <typename TAttribute, typename TVisit> void VisitNamedFields(TAttribute& skill, TVisit&& visit)
{
    visit(NamedField{"type", TypeNames, 0}, skill.TypeSkill);
    visit(NamedField{"useType", UseTypeNames, 0}, skill.SkillUseType);
    visit(NamedField{"masteryType", MasteryTypeNames, NoMasteryType}, skill.MasteryType);
}

// The requirements of a row as the items name them, in the file's order; the energy is the one of a skill without a
// level (EnergyOf).
template <typename TAttribute, typename TVisit> void VisitRequirements(TAttribute& skill, TVisit&& visit)
{
    visit("level", skill.Level);
    visit("strength", skill.Strength);
    visit("dexterity", skill.Dexterity);
    visit("leadership", skill.Charisma);
}

// The fields of a row before its class requirements, in the file's order. TAttribute is SKILL_ATTRIBUTE or const
// SKILL_ATTRIBUTE.
template <typename TAttribute, typename TVisit> void VisitFieldsBeforeClasses(TAttribute& skill, TVisit&& visit)
{
    visit("damage", skill.Damage);
    visit("mana", skill.Mana);
    visit("abilityGauge", skill.AbilityGuage);
    visit("distance", skill.Distance);
    visit("delay", skill.Delay);
    visit("brand", skill.SkillBrand);
    visit("killCount", skill.KillCount);
}

// The fields of a row after its class requirements, in the file's order.
template <typename TAttribute, typename TVisit> void VisitFieldsAfterClasses(TAttribute& skill, TVisit&& visit)
{
    visit("rank", skill.SkillRank);
    visit("magicIcon", skill.Magic_Icon);
    visit("itemSkill", skill.ItemSkill);
    visit("isDamage", skill.IsDamage);
    visit("effect", skill.Effect);
}

Items::Json::KeySet MakeEntryKeys()
{
    Items::Json::KeySet keys{Keys::Number,
                             Keys::DisplayName,
                             Keys::Requirements,
                             Keys::EnergyPerLevel,
                             Keys::DutyClassRequirements,
                             Keys::ClassRequirements,
                             Keys::Icon};
    const SKILL_ATTRIBUTE skill{};
    const auto add = [&](const char* key, const auto&) { keys.insert(key); };
    VisitFieldsBeforeClasses(skill, add);
    VisitFieldsAfterClasses(skill, add);
    VisitNamedFields(skill, [&](const NamedField& field, const auto&) { keys.insert(field.key); });
    return keys;
}

const Items::Json::KeySet& EntryKeys()
{
    static const Items::Json::KeySet keys = MakeEntryKeys();
    return keys;
}

const Items::Json::KeySet IconKeys{Keys::Atlas, Keys::Column, Keys::Row};

Items::Json::KeySet MakeRequirementKeys()
{
    Items::Json::KeySet keys{Keys::Energy};
    const SKILL_ATTRIBUTE skill{};
    VisitRequirements(skill, [&](const char* key, const auto&) { keys.insert(key); });
    return keys;
}

const Items::Json::KeySet& RequirementKeys()
{
    static const Items::Json::KeySet keys = MakeRequirementKeys();
    return keys;
}

void AddIssue(std::vector<ItemDataIssue>& issues, ItemDataIssueSeverity severity, const std::string& source,
              const std::string& field, const std::string& message)
{
    issues.push_back({severity, source, ItemDataIssue::NoItem, ItemDataIssue::NoItem, field, message});
}

// The range a field of type T reads in, within an int.
template <typename T> constexpr int LowestValue()
{
    return static_cast<int>(std::max<long long>(std::numeric_limits<T>::min(), std::numeric_limits<int>::min()));
}

template <typename T> constexpr int HighestValue()
{
    return static_cast<int>(std::min<long long>(std::numeric_limits<T>::max(), std::numeric_limits<int>::max()));
}

// The fields of one entry; false, with a fatal problem added, at the first value of the wrong form.
class EntryReader
{
public:
    EntryReader(size_t index, const std::string& source, std::vector<ItemDataIssue>& issues)
        : m_index(index), m_source(source), m_issues(issues)
    {
    }

    bool Read(const OrderedJson& json, SkillDefinition& skill)
    {
        if (!json.is_object())
        {
            return Fail("", "must be an object");
        }
        SKILL_ATTRIBUTE& attribute = skill.attribute;
        bool valid = ReadWhole(json, "", Keys::Number, 1, MaxSkillNumber, skill.number) &&
                     ReadDisplayName(json, skill.displayName);
        const auto readField = [&](const char* key, auto& value)
        {
            using Value = std::remove_reference_t<decltype(value)>;
            int number = 0;
            if (valid && json.contains(key))
            {
                valid = ReadWhole(json, "", key, LowestValue<Value>(), HighestValue<Value>(), number);
                value = static_cast<Value>(number);
            }
        };
        valid = valid && ReadRequirements(json, attribute);
        VisitFieldsBeforeClasses(attribute, readField);
        valid = valid && ReadDutyClasses(json, attribute) && ReadClasses(json, attribute);
        VisitFieldsAfterClasses(attribute, readField);
        VisitNamedFields(attribute,
                         [&](const NamedField& field, BYTE& value) { valid = valid && ReadNamed(json, field, value); });
        return valid && ReadIcon(json, attribute) && WarnUnknown(json, EntryKeys(), "");
    }

private:
    bool Fail(const std::string& key, const std::string& message)
    {
        AddIssue(m_issues, ItemDataIssueSeverity::Fatal, m_source, SkillField(m_index, key), message);
        return false;
    }

    // The whole number at `key` of `json`, which is the entry's field `prefix` ("" for the entry itself).
    bool ReadWhole(const OrderedJson& json, const std::string& prefix, const char* key, int low, int high, int& value)
    {
        const std::string field = SkillField(m_index, prefix.empty() ? std::string(key) : prefix + "." + key);
        // A missing field reads as null, which is no whole number.
        static const OrderedJson Missing;
        const auto found = json.find(key);
        return Items::Json::ReadWholeNumberInRange(
            found == json.end() ? Missing : *found, field, low, high, value,
            [this](const std::string& name, const std::string& message)
            { AddIssue(m_issues, ItemDataIssueSeverity::Fatal, m_source, name, message); });
    }

    // "requirements" and "energyPerLevel": the energy is a requirement of a skill without a level, and for a skill with
    // one the factor its needed energy grows with (CSkillManager::GetSkillInformation_Energy); both are
    // SKILL_ATTRIBUTE::Energy.
    bool ReadRequirements(const OrderedJson& json, SKILL_ATTRIBUTE& skill)
    {
        if (const auto found = json.find(Keys::Requirements); found != json.end())
        {
            if (!found->is_object())
            {
                return Fail(Keys::Requirements, R"(must be an object: {"level": 30, "strength": 100, ...})");
            }
            bool valid = true;
            VisitRequirements(skill,
                              [&](const char* key, auto& value)
                              {
                                  using Value = std::remove_reference_t<decltype(value)>;
                                  int number = 0;
                                  if (valid && found->contains(key))
                                  {
                                      valid =
                                          ReadWhole(*found, Keys::Requirements, key, 0, HighestValue<Value>(), number);
                                      value = static_cast<Value>(number);
                                  }
                              });
            if (valid && found->contains(Keys::Energy))
            {
                if (skill.Level != 0)
                {
                    return Fail(std::string(Keys::Requirements) + "." + Keys::Energy,
                                "is energyPerLevel for a skill with a level");
                }
                int energy = 0;
                valid = ReadWhole(*found, Keys::Requirements, Keys::Energy, 0, HighestValue<int>(), energy);
                skill.Energy = energy;
            }
            if (!valid || !WarnUnknown(*found, RequirementKeys(), std::string(Keys::Requirements) + "."))
            {
                return false;
            }
        }
        if (json.contains(Keys::EnergyPerLevel))
        {
            if (skill.Level == 0)
            {
                return Fail(Keys::EnergyPerLevel, "needs a level in requirements; a skill without one needs energy");
            }
            int factor = 0;
            if (!ReadWhole(json, "", Keys::EnergyPerLevel, 0, HighestValue<int>(), factor))
            {
                return false;
            }
            skill.Energy = factor;
        }
        return true;
    }

    // A named field: one of its names, or its missing value when left out.
    bool ReadNamed(const OrderedJson& json, const NamedField& field, BYTE& value)
    {
        const auto found = json.find(field.key);
        if (found == json.end())
        {
            value = static_cast<BYTE>(field.missing);
            return true;
        }
        const std::string text = found->is_string() ? found->get<std::string>() : "";
        const auto name = std::find(field.names.begin(), field.names.end(), text);
        if (name == field.names.end())
        {
            std::string known;
            for (const char* each : field.names)
            {
                known += (known.empty() ? "" : ", ") + std::string(each);
            }
            return Fail(field.key, "must be one of " + known);
        }
        value = static_cast<BYTE>(name - field.names.begin());
        return true;
    }

    bool ReadDisplayName(const OrderedJson& json, LocalizedString& text)
    {
        const auto field = json.find(Keys::DisplayName);
        if (field == json.end())
        {
            return Fail(Keys::DisplayName, "missing");
        }
        if (!Items::Json::ReadLocalizedString(
                *field, SkillField(m_index, Keys::DisplayName), text,
                [this](const std::string& name, const std::string& message)
                { AddIssue(m_issues, ItemDataIssueSeverity::Fatal, m_source, name, message); }))
        {
            return false;
        }
        if (text.GetNeutral().empty())
        {
            return Fail(Keys::DisplayName, "must have an English text");
        }
        WarnIfCut(std::string(LocalizedString::NeutralLocale), text.GetNeutral());
        for (const auto& [locale, name] : text.GetTranslations())
        {
            WarnIfCut(locale, name);
        }
        return true;
    }

    // The table keeps MAX_SKILL_NAME - 1 letters of a name.
    void WarnIfCut(const std::string& locale, const std::string& name)
    {
        if (StringUtils::NarrowToWide(name).size() >= MAX_SKILL_NAME)
        {
            AddIssue(m_issues, ItemDataIssueSeverity::Warning, m_source,
                     SkillField(m_index, std::string(Keys::DisplayName) + "." + locale),
                     "the " + locale + " name is cut to " + std::to_string(MAX_SKILL_NAME - 1) + " letters");
        }
    }

    bool ReadDutyClasses(const OrderedJson& json, SKILL_ATTRIBUTE& skill)
    {
        const auto field = json.find(Keys::DutyClassRequirements);
        if (field == json.end())
        {
            return true;
        }
        if (!field->is_array() || field->size() != MAX_DUTY_CLASS)
        {
            return Fail(Keys::DutyClassRequirements,
                        "must be a list of " + std::to_string(MAX_DUTY_CLASS) + " whole numbers");
        }
        for (size_t duty = 0; duty < MAX_DUTY_CLASS; ++duty)
        {
            int value = 0;
            if (!Items::Json::ReadWholeNumberInRange(
                    (*field)[duty], SkillField(m_index, Keys::DutyClassRequirements) + "[" + std::to_string(duty) + "]",
                    0, std::numeric_limits<BYTE>::max(), value,
                    [this](const std::string& name, const std::string& message)
                    { AddIssue(m_issues, ItemDataIssueSeverity::Fatal, m_source, name, message); }))
            {
                return false;
            }
            skill.RequireDutyClass[duty] = static_cast<BYTE>(value);
        }
        return true;
    }

    bool ReadClasses(const OrderedJson& json, SKILL_ATTRIBUTE& skill)
    {
        const auto field = json.find(Keys::ClassRequirements);
        if (field == json.end())
        {
            return true;
        }
        if (!field->is_object())
        {
            return Fail(Keys::ClassRequirements, R"(must be an object of classes: {"darkWizard": 1, ...})");
        }
        const std::span<const char* const> classes = Items::GetClassKeys();
        for (const auto& [name, value] : field->items())
        {
            const auto found = std::find(classes.begin(), classes.end(), name);
            if (found == classes.end())
            {
                std::string known;
                for (const char* key : classes)
                {
                    known += (known.empty() ? "" : ", ") + std::string(key);
                }
                return Fail(std::string(Keys::ClassRequirements) + "." + name, "is no class: " + known);
            }
            int number = 0;
            if (!ReadWhole(*field, Keys::ClassRequirements, name.c_str(), 0, std::numeric_limits<BYTE>::max(), number))
            {
                return false;
            }
            skill.RequireClass[found - classes.begin()] = static_cast<BYTE>(number);
        }
        return true;
    }

    bool ReadIcon(const OrderedJson& json, SKILL_ATTRIBUTE& skill)
    {
        const auto field = json.find(Keys::Icon);
        if (field == json.end())
        {
            return true;
        }
        const std::string atlasName =
            field->is_object() && field->contains(Keys::Atlas) && (*field)[Keys::Atlas].is_string()
                ? (*field)[Keys::Atlas].get<std::string>()
                : "";
        const auto atlas = std::find_if(IconAtlases.begin() + 1, IconAtlases.end(),
                                        [&](const IconAtlasShape& shape) { return atlasName == shape.name; });
        if (atlas == IconAtlases.end())
        {
            return Fail(std::string(Keys::Icon) + "." + Keys::Atlas,
                        "must be skill1, skill2, skill3, command or master");
        }
        int column = 0;
        int row = 0;
        if (!ReadWhole(*field, Keys::Icon, Keys::Column, 0, atlas->columns - 1, column) ||
            !ReadWhole(*field, Keys::Icon, Keys::Row, 0, atlas->rows - 1, row))
        {
            return false;
        }
        skill.IconAtlas = static_cast<SkillIconAtlas>(atlas - IconAtlases.begin());
        skill.IconColumn = static_cast<BYTE>(column);
        skill.IconRow = static_cast<BYTE>(row);
        return WarnUnknown(*field, IconKeys, std::string(Keys::Icon) + ".");
    }

    bool WarnUnknown(const OrderedJson& json, const Items::Json::KeySet& keys, const std::string& prefix)
    {
        Items::Json::WarnAboutUnknownKeys(
            json, keys, SkillField(m_index, prefix), [this](const std::string& field, const std::string& message)
            { AddIssue(m_issues, ItemDataIssueSeverity::Warning, m_source, field, message); });
        return true;
    }

    size_t m_index;
    const std::string& m_source;
    std::vector<ItemDataIssue>& m_issues;
};

OrderedJson WriteEntry(const SkillDefinition& definition)
{
    const SKILL_ATTRIBUTE& skill = definition.attribute;
    OrderedJson json = OrderedJson::object();
    json[Keys::Number] = definition.number;
    json[Keys::DisplayName] = Items::Json::WriteLocalizedString(definition.displayName);
    const auto writeField = [&](const char* key, const auto& value)
    {
        if (value != 0)
        {
            json[key] = value;
        }
    };
    OrderedJson requirements = OrderedJson::object();
    VisitRequirements(skill,
                      [&](const char* key, const auto& value)
                      {
                          if (value != 0)
                          {
                              requirements[key] = value;
                          }
                      });
    if (skill.Level == 0 && skill.Energy != 0)
    {
        requirements[Keys::Energy] = skill.Energy;
    }
    if (!requirements.empty())
    {
        json[Keys::Requirements] = std::move(requirements);
    }
    if (skill.Level != 0 && skill.Energy != 0)
    {
        json[Keys::EnergyPerLevel] = skill.Energy;
    }
    VisitFieldsBeforeClasses(skill, writeField);
    if (std::any_of(std::begin(skill.RequireDutyClass), std::end(skill.RequireDutyClass),
                    [](BYTE duty) { return duty != 0; }))
    {
        json[Keys::DutyClassRequirements] = skill.RequireDutyClass;
    }
    OrderedJson classes = OrderedJson::object();
    const std::span<const char* const> classKeys = Items::GetClassKeys();
    for (size_t index = 0; index < classKeys.size(); ++index)
    {
        if (skill.RequireClass[index] != 0)
        {
            classes[classKeys[index]] = skill.RequireClass[index];
        }
    }
    if (!classes.empty())
    {
        json[Keys::ClassRequirements] = std::move(classes);
    }
    VisitFieldsAfterClasses(skill, writeField);
    VisitNamedFields(skill,
                     [&](const NamedField& field, const BYTE& value)
                     {
                         if (value != field.missing && value < field.names.size())
                         {
                             json[field.key] = field.names[value];
                         }
                     });
    if (skill.IconAtlas != SkillIconAtlas::None)
    {
        OrderedJson icon = OrderedJson::object();
        icon[Keys::Atlas] = IconAtlases[static_cast<size_t>(skill.IconAtlas)].name;
        icon[Keys::Column] = skill.IconColumn;
        icon[Keys::Row] = skill.IconRow;
        json[Keys::Icon] = std::move(icon);
    }
    return json;
}
} // namespace

std::string SkillField(size_t entry, std::string_view key)
{
    std::string field = std::string(Keys::Skills) + "[" + std::to_string(entry) + "]";
    if (!key.empty())
    {
        field += ".";
        field += key;
    }
    return field;
}

void ReadSkillsJson(std::string_view text, const std::string& source, std::vector<SkillDefinition>& skills,
                    std::vector<Items::ItemDataIssue>& issues, std::vector<size_t>* fileEntries)
{
    OrderedJson root;
    if (!Items::Json::ReadFileVersion(text, source, SkillsFormatVersion, root, issues))
    {
        return;
    }
    Items::Json::WarnAboutUnknownKeys(root, {Items::Json::Keys::FormatVersion, Keys::Skills}, "",
                                      [&](const std::string& field, const std::string& message)
                                      { AddIssue(issues, ItemDataIssueSeverity::Warning, source, field, message); });
    const auto entries = root.find(Keys::Skills);
    if (entries == root.end() || !entries->is_array())
    {
        AddIssue(issues, ItemDataIssueSeverity::Fatal, source, Keys::Skills, "missing or not a list of skills");
        return;
    }
    for (size_t index = 0; index < entries->size(); ++index)
    {
        SkillDefinition skill;
        if (EntryReader(index, source, issues).Read((*entries)[index], skill))
        {
            skills.push_back(std::move(skill));
            if (fileEntries != nullptr)
            {
                fileEntries->push_back(index);
            }
        }
    }
}

std::string WriteSkillsJson(std::span<const SkillDefinition> skills)
{
    OrderedJson entries = OrderedJson::array();
    for (const SkillDefinition& skill : skills)
    {
        entries.push_back(WriteEntry(skill));
    }
    OrderedJson root = OrderedJson::object();
    root[Items::Json::Keys::FormatVersion] = SkillsFormatVersion;
    root[Keys::Skills] = std::move(entries);
    const std::string text = root.dump(Items::Json::Indent, ' ', false, OrderedJson::error_handler_t::replace) + "\n";
    return Items::Json::PutListsOnOneLine(text, Keys::DutyClassRequirements);
}

void ValidateSkills(std::span<const SkillDefinition> skills, std::span<const size_t> entries, const std::string& source,
                    std::vector<Items::ItemDataIssue>& issues)
{
    const auto fileEntry = [&](size_t position) { return position < entries.size() ? entries[position] : position; };
    std::map<int, size_t> numbers;
    for (size_t position = 0; position < skills.size(); ++position)
    {
        const SkillDefinition& skill = skills[position];
        if (const auto [found, added] = numbers.emplace(skill.number, position); !added)
        {
            AddIssue(issues, ItemDataIssueSeverity::Fatal, source, SkillField(fileEntry(position), Keys::Number),
                     std::to_string(skill.number) + " is skills[" + std::to_string(fileEntry(found->second)) + "] too");
        }
    }
}
} // namespace Data::Skills
