#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"

#include "Data/DataHandler/SkillData/MasterSkillTreeStorage.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/SkillData/MasterSkillTreeJson.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace
{
using Data::Items::ItemDataIssue;
using Data::Items::ItemDataIssueSeverity;
using Data::Skills::MasterSkillTooltip;
using Data::Skills::MasterTooltipText;
using Data::Skills::MasterTreeNode;

const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();

const MasterTreeNode* FindNode(const std::vector<MasterTreeNode>& nodes, MASTER_SKILL_TREE_CLASS treeClass, int index)
{
    const auto found = std::find_if(nodes.begin(), nodes.end(), [&](const MasterTreeNode& node)
                                    { return (node.classes & treeClass) != 0 && node.index == index; });
    return found != nodes.end() ? &*found : nullptr;
}

const MasterSkillTooltip* FindTooltip(const std::vector<MasterSkillTooltip>& tooltips, int skill)
{
    const auto found = std::find_if(tooltips.begin(), tooltips.end(),
                                    [&](const MasterSkillTooltip& tooltip) { return tooltip.skill == skill; });
    return found != tooltips.end() ? &*found : nullptr;
}

std::vector<ItemDataIssue> ReadNodes(const std::string& entries, std::vector<MasterTreeNode>& nodes)
{
    std::vector<ItemDataIssue> issues;
    Data::Skills::ReadMasterSkillTreeJson(R"({"formatVersion": 1, "nodes": [)" + entries + "]}", "MasterSkillTree.json",
                                          nodes, issues);
    return issues;
}

std::vector<ItemDataIssue> ReadTooltips(const std::string& entries, std::vector<MasterSkillTooltip>& tooltips)
{
    std::vector<ItemDataIssue> issues;
    Data::Skills::ReadMasterSkillTooltipsJson(R"({"formatVersion": 1, "tooltips": [)" + entries + "]}",
                                              "MasterSkillTooltips.json", tooltips, issues);
    return issues;
}

// The field of the first problem of that severity, or "" for none.
std::string FirstField(const std::vector<ItemDataIssue>& issues, ItemDataIssueSeverity severity)
{
    const auto found = std::find_if(issues.begin(), issues.end(),
                                    [&](const ItemDataIssue& issue) { return issue.severity == severity; });
    return found != issues.end() ? found->field : "";
}
} // namespace

TEST_CASE(
    "MasterSkillTree.json and MasterSkillTooltips.json: the shipped files load without problems and save as they are")
{
    ClientDataScope client(ClientDirectory);
    const Data::Skills::MasterSkillTreeLoadResult loaded = Data::Skills::LoadMasterSkillTreeFiles();
    for (const ItemDataIssue& issue : loaded.issues)
    {
        CHECK_MESSAGE(false, issue.ToString());
    }
    // Every node and tooltip of the Season 6 MasterSkillTreeData.bmd and MasterSkillTooltip_eng.bmd.
    CHECK(loaded.nodes.size() == 293);
    CHECK(loaded.tooltips.size() == 299);

    const std::optional<std::string> tree = Data::ReadTextFile(Data::Skills::GetMasterSkillTreeFile());
    const std::optional<std::string> tooltips = Data::ReadTextFile(Data::Skills::GetMasterSkillTooltipsFile());
    REQUIRE(tree.has_value());
    REQUIRE(tooltips.has_value());
    CHECK(Data::Skills::WriteMasterSkillTreeJson(loaded.nodes) == *tree);
    CHECK(Data::Skills::WriteMasterSkillTooltipsJson(loaded.tooltips) == *tooltips);
}

TEST_CASE("MasterSkillTree.json: nodes have the values of MasterSkillTreeData.bmd")
{
    ClientDataScope client(ClientDirectory);
    const Data::Skills::MasterSkillTreeLoadResult loaded = Data::Skills::LoadMasterSkillTreeFiles();

    const MasterTreeNode* first = FindNode(loaded.nodes, MASTER_SKILL_TREE_CLASS_BLADEMASTER, 1);
    REQUIRE(first != nullptr);
    CHECK(first->classes == MASTER_SKILL_TREE_CLASS_BLADEMASTER);
    CHECK(first->column == 0);
    CHECK(first->skill == 300);
    CHECK(first->requiredPoints == 1);
    CHECK(first->maxLevel == 20);
    CHECK(first->arrow == 4);
    CHECK(first->requiredSkills == std::array{0, 0});
    CHECK(first->defaultValue == 12.04f);

    const MasterTreeNode* twoParents = FindNode(loaded.nodes, MASTER_SKILL_TREE_CLASS_DUELMASTER, 48);
    REQUIRE(twoParents != nullptr);
    CHECK(twoParents->column == 1);
    CHECK(twoParents->skill == 485);
    CHECK(twoParents->requiredSkills == std::array{481, 482});
    CHECK(twoParents->defaultValue == 5.02f);

    const MasterTreeNode* noValue = FindNode(loaded.nodes, MASTER_SKILL_TREE_CLASS_HIGHELF, 47);
    REQUIRE(noValue != nullptr);
    CHECK(noValue->column == 1);
    CHECK(noValue->skill == 418);
    CHECK(noValue->requiredPoints == 10);
    CHECK(noValue->maxLevel == 10);
    CHECK(noValue->requiredSkills == std::array{414, 0});
    CHECK(noValue->defaultValue == -1.0f);

    const MasterTreeNode* last = FindNode(loaded.nodes, MASTER_SKILL_TREE_CLASS_TEMPLEKNIGHT, 92);
    REQUIRE(last != nullptr);
    CHECK(last->column == 2);
    CHECK(last->skill == 608);
    CHECK(last->requiredSkills == std::array{606, 0});
    CHECK(last->defaultValue == 43.19f);
}

TEST_CASE("MasterSkillTooltips.json: tooltips have the texts of MasterSkillTooltip_<lang>.bmd")
{
    ClientDataScope client(ClientDirectory);
    const Data::Skills::MasterSkillTreeLoadResult loaded = Data::Skills::LoadMasterSkillTreeFiles();

    const MasterSkillTooltip* first = FindTooltip(loaded.tooltips, 300);
    REQUIRE(first != nullptr);
    CHECK(first->classes == (MASTER_SKILL_TREE_CLASS_BLADEMASTER | MASTER_SKILL_TREE_CLASS_GRANDMASTER |
                             MASTER_SKILL_TREE_CLASS_HIGHELF | MASTER_SKILL_TREE_CLASS_DIMENSIONMASTER |
                             MASTER_SKILL_TREE_CLASS_DUELMASTER | MASTER_SKILL_TREE_CLASS_LORDEMPEROR));
    CHECK(first->Text(MasterTooltipText::LevelLine).Get("en") == "Rank %d, Skill Level: %d/20");
    CHECK(first->Text(MasterTooltipText::PointsLine).Get("en") == "Required Point: %d point");
    CHECK(first->Text(MasterTooltipText::RankRequirement).IsEmpty());

    const MasterSkillTooltip* requirements = FindTooltip(loaded.tooltips, 305);
    REQUIRE(requirements != nullptr);
    CHECK(requirements->Text(MasterTooltipText::RankRequirement).Get("en") ==
          "Requires Rank 2 skill of Lv. 10 or higher.");
    CHECK(requirements->Text(MasterTooltipText::FirstSkillRequirement).Get("en") ==
          "Requires Rank 1 'Durability Reduction (1)' of Lv. 10 or higher");

    // The Portuguese and Spanish texts, read from Windows-1252.
    const MasterSkillTooltip* translated = FindTooltip(loaded.tooltips, 548);
    REQUIRE(translated != nullptr);
    CHECK(translated->classes == MASTER_SKILL_TREE_CLASS_TEMPLEKNIGHT);
    CHECK(translated->Text(MasterTooltipText::LevelLine).Get("pt") == "Posição %d, nível de habilidade %d/20");
    CHECK(translated->Text(MasterTooltipText::LevelLine).Get("de") ==
          translated->Text(MasterTooltipText::LevelLine).GetNeutral());
}

TEST_CASE("MasterSkillTree.json: a node twice for a class, an unknown class and a value out of range are fatal")
{
    std::vector<MasterTreeNode> nodes;
    const std::string node = R"({"classes": ["darkKnight"], "index": 1, "skill": 300})";
    CHECK(FirstField(ReadNodes(node + "," + node, nodes), ItemDataIssueSeverity::Fatal) == "nodes[1].index");
    CHECK(nodes.size() == 1);

    nodes.clear();
    CHECK(ReadNodes(node + R"(, {"classes": ["darkWizard"], "index": 1, "skill": 300})", nodes).empty());
    CHECK(nodes.size() == 2);

    CHECK(FirstField(ReadNodes(R"({"classes": ["knight"], "index": 1, "skill": 300})", nodes),
                     ItemDataIssueSeverity::Fatal) == "nodes[0].classes");
    CHECK(FirstField(ReadNodes(R"({"classes": ["darkKnight"], "index": 256, "skill": 300})", nodes),
                     ItemDataIssueSeverity::Fatal) == "nodes[0].index");
    CHECK(FirstField(ReadNodes(R"({"classes": ["darkKnight"], "index": 1, "skill": 300, "column": 3})", nodes),
                     ItemDataIssueSeverity::Fatal) == "nodes[0].column");
    CHECK(FirstField(
              ReadNodes(R"({"classes": ["darkKnight"], "index": 1, "skill": 300, "requiredSkills": [1, 2, 3]})", nodes),
              ItemDataIssueSeverity::Fatal) == "nodes[0].requiredSkills");
}

TEST_CASE("MasterSkillTooltips.json: an unsafe English text is fatal, an unsafe translation is left out")
{
    std::vector<MasterSkillTooltip> tooltips;
    CHECK(FirstField(ReadTooltips(R"({"skill": 300, "classes": ["darkKnight"], "effect": "%s"})", tooltips),
                     ItemDataIssueSeverity::Fatal) == "tooltips[0].effect.en");
    CHECK(tooltips.empty());

    const auto issues = ReadTooltips(
        R"({"skill": 300, "classes": ["darkKnight"], "effect": {"en": "by %0.2f%%", "pt": "em %0,2f%%"}})", tooltips);
    CHECK(FirstField(issues, ItemDataIssueSeverity::Warning) == "tooltips[0].effect.pt");
    REQUIRE(tooltips.size() == 1);
    CHECK(tooltips[0].Text(MasterTooltipText::Effect).Get("pt") == "by %0.2f%%");
}

TEST_CASE("IsSafeTooltipText: only the conversions of the values the tooltip passes, in its buffers")
{
    using Data::Skills::IsSafeTooltipText;
    CHECK(IsSafeTooltipText(MasterTooltipText::LevelLine, "Rank %d, Skill Level: %d/%d"));
    CHECK(IsSafeTooltipText(MasterTooltipText::Effect, "by %0.2f%%."));
    CHECK(IsSafeTooltipText(MasterTooltipText::Effect, "by %f."));
    CHECK(IsSafeTooltipText(MasterTooltipText::Effect, "100%%"));
    CHECK(IsSafeTooltipText(MasterTooltipText::PointsLine, "Required Point: %d point"));
    CHECK(IsSafeTooltipText(MasterTooltipText::BrandRequirement, "100%%"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::LevelLine, "%d %d %d %d"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::LevelLine, "Rank %0.2f"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "by %0.2f%% and %0.2f."));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "decreases by 20% every time"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "by %d"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "by %e"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "by %-0.2f"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::PointsLine, "%d of %d"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::PointsLine, "%0.2f"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::BrandRequirement, "%d"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "%f %f %f"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "%s"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "%n"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "%100f"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "%.20f"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "%0.2."));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "%0,2f"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::Effect, "50%"));
    CHECK_FALSE(IsSafeTooltipText(MasterTooltipText::LevelLine, std::string(64, 'a')));
    CHECK(IsSafeTooltipText(MasterTooltipText::Effect, std::string(255, 'a')));
}

TEST_CASE("CheckValuelessEffects: a node without a value gets an effect without a conversion")
{
    std::vector<MasterTreeNode> nodes;
    REQUIRE(ReadNodes(R"({"classes": ["fairyElf"], "index": 47, "skill": 418, "defaultValue": -1},
                         {"classes": ["darkKnight"], "index": 1, "skill": 300, "defaultValue": 12.04})",
                      nodes)
                .empty());
    std::vector<MasterSkillTooltip> tooltips;
    REQUIRE(ReadTooltips(R"({"skill": 418, "classes": ["fairyElf"], "effect": {"en": "Learns it.", "es": "por %0.2f"}},
                            {"skill": 300, "classes": ["darkKnight"], "effect": "by %0.2f"})",
                         tooltips)
                .empty());

    std::vector<ItemDataIssue> issues;
    Data::Skills::CheckValuelessEffects(nodes, tooltips, "MasterSkillTooltips.json", issues);
    CHECK(FirstField(issues, ItemDataIssueSeverity::Fatal).empty());
    CHECK(FirstField(issues, ItemDataIssueSeverity::Warning) == "tooltips[skill 418].effect.es");
    CHECK_FALSE(tooltips[0].Text(MasterTooltipText::Effect).HasOwn("es"));
    CHECK(tooltips[1].Text(MasterTooltipText::Effect).Get("en") == "by %0.2f");

    tooltips.clear();
    REQUIRE(ReadTooltips(R"({"skill": 418, "classes": ["fairyElf"], "effect": "by %0.2f"})", tooltips).empty());
    issues.clear();
    Data::Skills::CheckValuelessEffects(nodes, tooltips, "MasterSkillTooltips.json", issues);
    CHECK(FirstField(issues, ItemDataIssueSeverity::Fatal) == "tooltips[skill 418].effect.en");
}
