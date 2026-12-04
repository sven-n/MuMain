#include "stdafx.h"

#include "MasterSkillTreeJson.h"

#include "Data/GameData/ItemData/ItemJsonCommon.h"
#include "Data/GameData/SkillData/SkillNumber.h"

#include <algorithm>
#include <set>
#include <utility>

namespace Data::Skills
{
namespace
{
using Items::ItemDataIssue;
using Items::ItemDataIssueSeverity;
using Items::Json::OrderedJson;

namespace Keys
{
constexpr const char* Nodes = "nodes";
constexpr const char* Tooltips = "tooltips";
constexpr const char* Classes = "classes";
constexpr const char* Index = "index";
constexpr const char* Column = "column";
constexpr const char* Skill = "skill";
constexpr const char* RequiredPoints = "requiredPoints";
constexpr const char* MaxLevel = "maxLevel";
constexpr const char* Arrow = "arrow";
constexpr const char* RequiredSkills = "requiredSkills";
constexpr const char* DefaultValue = "defaultValue";
} // namespace Keys

// In the order of MasterTooltipText.
constexpr std::array<const char*, static_cast<size_t>(MasterTooltipText::Count)> TextKeys = {"levelLine",
                                                                                             "effect",
                                                                                             "pointsLine",
                                                                                             "brandRequirement",
                                                                                             "rankRequirement",
                                                                                             "firstSkillRequirement",
                                                                                             "secondSkillRequirement"};

// The class names of the item and skill data, by the tree's class bits.
constexpr std::array<std::pair<const char*, MASTER_SKILL_TREE_CLASS>, 7> ClassNames = {{
    {"darkKnight", MASTER_SKILL_TREE_CLASS_BLADEMASTER},
    {"darkWizard", MASTER_SKILL_TREE_CLASS_GRANDMASTER},
    {"fairyElf", MASTER_SKILL_TREE_CLASS_HIGHELF},
    {"summoner", MASTER_SKILL_TREE_CLASS_DIMENSIONMASTER},
    {"magicGladiator", MASTER_SKILL_TREE_CLASS_DUELMASTER},
    {"darkLord", MASTER_SKILL_TREE_CLASS_LORDEMPEROR},
    {"rageFighter", MASTER_SKILL_TREE_CLASS_TEMPLEKNIGHT},
}};

// The server and the tree name a node by a byte, as they do its points and levels.
constexpr int MaxNodeIndex = 255;
constexpr int MaxByteValue = 255;

// The tooltip formats the level line into a row of 100 characters, the other texts into a buffer of 512, and cuts what
// doesn't fit. It passes the rank, level and max level to the level line, the skill's value to the effect, the points
// to the points line and nothing to the rest: the most characters, the most conversions and their letter.
struct TextFormat
{
    size_t length;
    int conversions;
    char conversion;
};

constexpr size_t TextLength = 255;
constexpr std::array<TextFormat, static_cast<size_t>(MasterTooltipText::Count)> TextFormats = {{
    {63, 3, 'd'},
    {TextLength, 1, 'f'},
    {TextLength, 1, 'd'},
    {TextLength, 0, 'd'},
    {TextLength, 0, 'd'},
    {TextLength, 0, 'd'},
    {TextLength, 0, 'd'},
}};

const Items::Json::KeySet NodeKeys{Keys::Classes, Keys::Index,          Keys::Column,
                                   Keys::Skill,   Keys::RequiredPoints, Keys::MaxLevel,
                                   Keys::Arrow,   Keys::RequiredSkills, Keys::DefaultValue};

void AddIssue(std::vector<ItemDataIssue>& issues, ItemDataIssueSeverity severity, const std::string& source,
              const std::string& field, const std::string& message)
{
    issues.push_back({severity, source, ItemDataIssue::NoItem, ItemDataIssue::NoItem, field, message});
}

std::string EntryField(const char* list, size_t entry, std::string_view key)
{
    std::string field = std::string(list) + "[" + std::to_string(entry) + "]";
    return key.empty() ? field : field + "." + std::string(key);
}

// UTF-16 units, as the tooltip holds the text.
size_t WideLength(std::string_view text)
{
    constexpr unsigned char ContinuationMask = 0xC0;
    constexpr unsigned char Continuation = 0x80;
    constexpr unsigned char FourByteMask = 0xF8;
    constexpr unsigned char FourByteLead = 0xF0;
    size_t length = 0;
    for (const char c : text)
    {
        const auto byte = static_cast<unsigned char>(c);
        if ((byte & ContinuationMask) != Continuation)
        {
            ++length;
        }
        if ((byte & FourByteMask) == FourByteLead)
        {
            ++length;
        }
    }
    return length;
}

bool IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

// The conversions of a printf format, or -1 when one is not `conversion` as the texts write it: %d, or %f with an
// optional 0 flag and a precision of one digit, as in %0.2f.
int CountSafeConversions(std::string_view text, char conversion)
{
    int conversions = 0;
    for (size_t at = text.find('%'); at != std::string_view::npos; at = text.find('%', at))
    {
        ++at;
        if (at < text.size() && text[at] == '%')
        {
            ++at;
            continue;
        }
        if (conversion == 'f')
        {
            if (at < text.size() && text[at] == '0')
            {
                ++at;
            }
            if (at + 1 < text.size() && text[at] == '.' && IsDigit(text[at + 1]))
            {
                at += 2;
            }
        }
        if (at >= text.size() || text[at] != conversion)
        {
            return -1;
        }
        ++at;
        ++conversions;
    }
    return conversions;
}

// The class names of a list into their bits; false, with a fatal problem added, for anything else.
template <typename TFail> bool ReadClasses(const OrderedJson& json, MASTER_SKILL_TREE_CLASS& classes, TFail&& fail)
{
    if (!json.is_array() || json.empty())
    {
        return fail("must be a list of class names");
    }
    for (const OrderedJson& name : json)
    {
        const auto found = std::find_if(ClassNames.begin(), ClassNames.end(),
                                        [&](const auto& entry) { return name.is_string() && name == entry.first; });
        if (found == ClassNames.end())
        {
            return fail(name.dump() + " names no class: darkKnight, darkWizard, fairyElf, summoner, "
                                      "magicGladiator, darkLord or rageFighter");
        }
        classes |= found->second;
    }
    return true;
}

OrderedJson WriteClasses(MASTER_SKILL_TREE_CLASS classes)
{
    OrderedJson json = OrderedJson::array();
    for (const auto& [name, bit] : ClassNames)
    {
        if ((classes & bit) != 0)
        {
            json.push_back(name);
        }
    }
    return json;
}

// The file's version and its list `key`; nullptr, with a fatal problem added, without them.
const OrderedJson* ReadList(std::string_view text, const std::string& source, int formatVersion, const char* key,
                            OrderedJson& root, std::vector<ItemDataIssue>& issues)
{
    if (!Items::Json::ReadFileVersion(text, source, formatVersion, root, issues))
    {
        return nullptr;
    }
    Items::Json::WarnAboutUnknownKeys(root, {Items::Json::Keys::FormatVersion, key}, "",
                                      [&](const std::string& field, const std::string& message)
                                      { AddIssue(issues, ItemDataIssueSeverity::Warning, source, field, message); });
    const auto entries = root.find(key);
    if (entries == root.end() || !entries->is_array())
    {
        AddIssue(issues, ItemDataIssueSeverity::Fatal, source, key, "missing or not a list");
        return nullptr;
    }
    return &*entries;
}

std::string WriteList(int formatVersion, const char* key, OrderedJson entries)
{
    OrderedJson root = OrderedJson::object();
    root[Items::Json::Keys::FormatVersion] = formatVersion;
    root[key] = std::move(entries);
    return root.dump(Items::Json::Indent, ' ', false, OrderedJson::error_handler_t::replace) + "\n";
}

// Reads the fields of one entry, each problem a fatal one: a whole number in a range, the classes, the unknown keys.
class EntryReader
{
public:
    EntryReader(const OrderedJson& json, const char* list, size_t index, const std::string& source,
                std::vector<ItemDataIssue>& issues)
        : m_json(json), m_list(list), m_index(index), m_source(source), m_issues(issues)
    {
    }

    bool Fail(const std::string& field, const std::string& message)
    {
        AddIssue(m_issues, ItemDataIssueSeverity::Fatal, m_source, field, message);
        return false;
    }

    std::string Field(std::string_view key) const
    {
        return EntryField(m_list, m_index, key);
    }

    // A field that is left out reads as 0 unless it is required.
    bool Whole(const char* key, int low, int high, int& value, bool required = false)
    {
        const auto found = m_json.find(key);
        if (found == m_json.end() && !required)
        {
            return true;
        }
        static const OrderedJson Missing;
        return Items::Json::ReadWholeNumberInRange(found == m_json.end() ? Missing : *found, Field(key), low, high,
                                                   value, [this](const std::string& field, const std::string& message)
                                                   { Fail(field, message); });
    }

    bool Classes(MASTER_SKILL_TREE_CLASS& classes)
    {
        const auto found = m_json.find(Keys::Classes);
        static const OrderedJson Missing;
        return ReadClasses(found == m_json.end() ? Missing : *found, classes,
                           [this](const std::string& message) { return Fail(Field(Keys::Classes), message); });
    }

    void WarnAboutUnknownKeys(const Items::Json::KeySet& keys)
    {
        Items::Json::WarnAboutUnknownKeys(
            m_json, keys, Field("") + ".", [this](const std::string& field, const std::string& message)
            { AddIssue(m_issues, ItemDataIssueSeverity::Warning, m_source, field, message); });
    }

    const OrderedJson& Json() const
    {
        return m_json;
    }

    const std::string& Source() const
    {
        return m_source;
    }

    std::vector<ItemDataIssue>& Issues()
    {
        return m_issues;
    }

private:
    const OrderedJson& m_json;
    const char* m_list;
    size_t m_index;
    const std::string& m_source;
    std::vector<ItemDataIssue>& m_issues;
};

bool ReadRequiredSkills(EntryReader& reader, MasterTreeNode& node)
{
    const auto found = reader.Json().find(Keys::RequiredSkills);
    if (found == reader.Json().end())
    {
        return true;
    }
    if (!found->is_array() || found->size() > node.requiredSkills.size())
    {
        return reader.Fail(reader.Field(Keys::RequiredSkills), "must be a list of up to 2 skill numbers");
    }
    for (size_t at = 0; at < found->size(); ++at)
    {
        const std::string field = reader.Field(Keys::RequiredSkills) + "[" + std::to_string(at) + "]";
        if (!Items::Json::ReadWholeNumberInRange((*found)[at], field, 0, MaxSkillNumber, node.requiredSkills[at],
                                                 [&](const std::string& name, const std::string& message)
                                                 { reader.Fail(name, message); }))
        {
            return false;
        }
    }
    return true;
}

bool ReadDefaultValue(EntryReader& reader, MasterTreeNode& node)
{
    const auto found = reader.Json().find(Keys::DefaultValue);
    if (found == reader.Json().end())
    {
        return true;
    }
    if (!found->is_number())
    {
        return reader.Fail(reader.Field(Keys::DefaultValue), "must be a number");
    }
    node.defaultValue = found->get<float>();
    return true;
}

bool ReadNode(EntryReader& reader, MasterTreeNode& node)
{
    if (!reader.Json().is_object())
    {
        return reader.Fail(reader.Field(""), R"(must be an object: {"classes": [...], "index": 1, "skill": 300})");
    }
    if (!reader.Classes(node.classes) || !reader.Whole(Keys::Index, 1, MaxNodeIndex, node.index, true) ||
        !reader.Whole(Keys::Column, 0, MasterTreeColumnCount - 1, node.column) ||
        !reader.Whole(Keys::Skill, 1, MaxSkillNumber, node.skill, true) ||
        !reader.Whole(Keys::RequiredPoints, 0, MaxByteValue, node.requiredPoints) ||
        !reader.Whole(Keys::MaxLevel, 0, MaxByteValue, node.maxLevel) ||
        !reader.Whole(Keys::Arrow, 0, MaxByteValue, node.arrow) || !ReadRequiredSkills(reader, node) ||
        !ReadDefaultValue(reader, node))
    {
        return false;
    }
    reader.WarnAboutUnknownKeys(NodeKeys);
    return true;
}

OrderedJson WriteNode(const MasterTreeNode& node)
{
    OrderedJson json = OrderedJson::object();
    json[Keys::Classes] = WriteClasses(node.classes);
    json[Keys::Index] = node.index;
    const auto writeIfSet = [&json](const char* key, int value)
    {
        if (value != 0)
        {
            json[key] = value;
        }
    };
    writeIfSet(Keys::Column, node.column);
    json[Keys::Skill] = node.skill;
    writeIfSet(Keys::RequiredPoints, node.requiredPoints);
    writeIfSet(Keys::MaxLevel, node.maxLevel);
    writeIfSet(Keys::Arrow, node.arrow);
    const auto [first, second] = node.requiredSkills;
    if (first != 0 || second != 0)
    {
        json[Keys::RequiredSkills] = second != 0 ? OrderedJson{first, second} : OrderedJson{first};
    }
    if (node.defaultValue != 0.0f)
    {
        json[Keys::DefaultValue] = Data::Json::WriteFloat(node.defaultValue);
    }
    return json;
}

// The text in `key`; an unsafe English one is fatal, an unsafe translation is left out with a warning.
bool ReadText(EntryReader& reader, MasterTooltipText which, LocalizedString& text)
{
    const char* key = TextKeys[static_cast<size_t>(which)];
    const auto found = reader.Json().find(key);
    if (found == reader.Json().end())
    {
        return true;
    }
    LocalizedString read;
    if (!Items::Json::ReadLocalizedString(*found, reader.Field(key), read,
                                          [&](const std::string& field, const std::string& message)
                                          { reader.Fail(field, message); }))
    {
        return false;
    }
    constexpr const char* Unsafe = "the tooltip can't format it: too long, or a conversion for a value it doesn't "
                                   "pass (%d in the level and points lines, one %0.2f in the effect, none elsewhere)";
    if (!IsSafeTooltipText(which, read.GetNeutral()))
    {
        return reader.Fail(reader.Field(key) + "." + std::string(LocalizedString::NeutralLocale), Unsafe);
    }
    text.Set(LocalizedString::NeutralLocale, read.GetNeutral());
    for (const auto& [locale, translation] : read.GetTranslations())
    {
        if (!IsSafeTooltipText(which, translation))
        {
            AddIssue(reader.Issues(), ItemDataIssueSeverity::Warning, reader.Source(), reader.Field(key) + "." + locale,
                     std::string(Unsafe) + "; the English text is shown");
            continue;
        }
        text.Set(locale, translation);
    }
    return true;
}

bool ReadTooltip(EntryReader& reader, MasterSkillTooltip& tooltip)
{
    if (!reader.Json().is_object())
    {
        return reader.Fail(reader.Field(""), R"(must be an object: {"skill": 300, "classes": [...], ...})");
    }
    if (!reader.Whole(Keys::Skill, 1, MaxSkillNumber, tooltip.skill, true) || !reader.Classes(tooltip.classes))
    {
        return false;
    }
    for (size_t text = 0; text < tooltip.texts.size(); ++text)
    {
        if (!ReadText(reader, static_cast<MasterTooltipText>(text), tooltip.texts[text]))
        {
            return false;
        }
    }
    Items::Json::KeySet keys{Keys::Skill, Keys::Classes};
    keys.insert(TextKeys.begin(), TextKeys.end());
    reader.WarnAboutUnknownKeys(keys);
    return true;
}

OrderedJson WriteTooltip(const MasterSkillTooltip& tooltip)
{
    OrderedJson json = OrderedJson::object();
    json[Keys::Skill] = tooltip.skill;
    json[Keys::Classes] = WriteClasses(tooltip.classes);
    for (size_t text = 0; text < tooltip.texts.size(); ++text)
    {
        if (!tooltip.texts[text].IsEmpty())
        {
            json[TextKeys[text]] = Items::Json::WriteLocalizedString(tooltip.texts[text]);
        }
    }
    return json;
}

// Records `key` (a node's index or a tooltip's skill) for each of the classes; false when one already has it.
bool TakeKey(std::set<std::pair<WORD, int>>& taken, MASTER_SKILL_TREE_CLASS classes, int key)
{
    bool fresh = true;
    for (const auto& [name, bit] : ClassNames)
    {
        if ((classes & bit) != 0 && !taken.emplace(static_cast<WORD>(bit), key).second)
        {
            fresh = false;
        }
    }
    return fresh;
}

// Reads every entry of the list with `read`; an entry whose `keyName` one of its classes already has is fatal.
template <typename TEntry, typename TRead, typename TKey>
void ReadEntries(const OrderedJson& list, const char* name, const char* keyName, const std::string& source,
                 std::vector<TEntry>& entries, std::vector<ItemDataIssue>& issues, TRead&& read, TKey&& key)
{
    std::set<std::pair<WORD, int>> taken;
    for (size_t index = 0; index < list.size(); ++index)
    {
        EntryReader reader(list[index], name, index, source, issues);
        TEntry entry;
        if (!read(reader, entry))
        {
            continue;
        }
        if (!TakeKey(taken, entry.classes, key(entry)))
        {
            reader.Fail(reader.Field(keyName), "an earlier entry has it for one of the same classes");
            continue;
        }
        entries.push_back(std::move(entry));
    }
}
} // namespace

void ReadMasterSkillTreeJson(std::string_view text, const std::string& source, std::vector<MasterTreeNode>& nodes,
                             std::vector<ItemDataIssue>& issues)
{
    OrderedJson root;
    const OrderedJson* list = ReadList(text, source, MasterSkillTreeFormatVersion, Keys::Nodes, root, issues);
    if (list == nullptr)
    {
        return;
    }
    ReadEntries(*list, Keys::Nodes, Keys::Index, source, nodes, issues, ReadNode,
                [](const MasterTreeNode& node) { return node.index; });
}

std::string WriteMasterSkillTreeJson(std::span<const MasterTreeNode> nodes)
{
    OrderedJson entries = OrderedJson::array();
    for (const MasterTreeNode& node : nodes)
    {
        entries.push_back(WriteNode(node));
    }
    return WriteList(MasterSkillTreeFormatVersion, Keys::Nodes, std::move(entries));
}

void ReadMasterSkillTooltipsJson(std::string_view text, const std::string& source,
                                 std::vector<MasterSkillTooltip>& tooltips, std::vector<ItemDataIssue>& issues)
{
    OrderedJson root;
    const OrderedJson* list = ReadList(text, source, MasterSkillTooltipsFormatVersion, Keys::Tooltips, root, issues);
    if (list == nullptr)
    {
        return;
    }
    ReadEntries(*list, Keys::Tooltips, Keys::Skill, source, tooltips, issues, ReadTooltip,
                [](const MasterSkillTooltip& tooltip) { return tooltip.skill; });
}

std::string WriteMasterSkillTooltipsJson(std::span<const MasterSkillTooltip> tooltips)
{
    OrderedJson entries = OrderedJson::array();
    for (const MasterSkillTooltip& tooltip : tooltips)
    {
        entries.push_back(WriteTooltip(tooltip));
    }
    return WriteList(MasterSkillTooltipsFormatVersion, Keys::Tooltips, std::move(entries));
}

void CheckValuelessEffects(std::span<const MasterTreeNode> nodes, std::vector<MasterSkillTooltip>& tooltips,
                           const std::string& source, std::vector<ItemDataIssue>& issues)
{
    for (MasterSkillTooltip& tooltip : tooltips)
    {
        const bool valueless = std::any_of(nodes.begin(), nodes.end(),
                                           [&](const MasterTreeNode& node)
                                           {
                                               return node.skill == tooltip.skill &&
                                                      (node.classes & tooltip.classes) != 0 &&
                                                      node.defaultValue == -1.0f;
                                           });
        if (!valueless)
        {
            continue;
        }
        const std::string field = std::string(Keys::Tooltips) + "[skill " + std::to_string(tooltip.skill) + "]." +
                                  TextKeys[static_cast<size_t>(MasterTooltipText::Effect)] + ".";
        constexpr const char* Valueless = "its node has no value (defaultValue -1), so the effect gets none to format";
        LocalizedString& effect = tooltip.texts[static_cast<size_t>(MasterTooltipText::Effect)];
        if (CountSafeConversions(effect.GetNeutral(), 'f') != 0)
        {
            AddIssue(issues, ItemDataIssueSeverity::Fatal, source, field + std::string(LocalizedString::NeutralLocale),
                     Valueless);
        }
        std::vector<std::string> unsafe;
        for (const auto& [locale, translation] : effect.GetTranslations())
        {
            if (CountSafeConversions(translation, 'f') != 0)
            {
                unsafe.push_back(locale);
            }
        }
        for (const std::string& locale : unsafe)
        {
            AddIssue(issues, ItemDataIssueSeverity::Warning, source, field + locale,
                     std::string(Valueless) + "; the English text is shown");
            effect.Set(locale, "");
        }
    }
}

bool IsSafeTooltipText(MasterTooltipText which, std::string_view text)
{
    const TextFormat& format = TextFormats[static_cast<size_t>(which)];
    const int conversions = CountSafeConversions(text, format.conversion);
    return WideLength(text) <= format.length && conversions >= 0 && conversions <= format.conversions;
}
} // namespace Data::Skills
