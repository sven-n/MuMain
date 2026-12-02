#include "stdafx.h"

#ifdef _EDITOR

#include "FileCheckArea.h"

#include "../MuEditor/Core/MuEditorCore.h"
#include "../MuEditor/UI/Common/MuEditorWindowIds.h"
#include "Data/DataHandler/BuffData/BuffStorage.h"
#include "Data/DataHandler/EffectData/EffectTypeStorage.h"
#include "Data/DataHandler/ItemData/ItemJsonStorage.h"
#include "Data/DataHandler/MapData/MapObjectSoundStorage.h"
#include "Data/DataHandler/MapData/WarpStorage.h"
#include "Data/DataHandler/ModelData/ModelFileDataHandler.h"
#include "Data/DataHandler/SkillData/MasterSkillStorage.h"
#include "Data/DataHandler/SkillData/SkillStorage.h"
#include "Data/GameData/ItemData/ItemDatabase.h"
#include "Data/GameData/ItemData/ItemOptionValidation.h"
#include "Data/GameData/MapData/LightMood.h"
#include "Data/GameData/MapData/LookProfile.h"
#include "Data/GameData/MapData/MapObjectSoundDatabase.h"
#include "Data/GameData/MapData/WarpDatabase.h"
#include "Data/GameData/SkillData/MasterSkillsJson.h"
#include "Data/GameData/BuffData/BuffDatabase.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameData/SkillData/SkillReferences.h"
#include "Data/GameData/ServerListData/ServerListJson.h"
#include "I18N/All.h"
#include "Render/Look/LookFileSystem.h"
#include "Render/Look/LookFiles.h"
#include "imgui.h"

#include <iterator>
#include <set>
#include <utility>

namespace MuEditor::DataChecks
{
using Data::Items::ItemDataIssue;

FileCheckArea::FileCheckArea(const char* const* name, CheckFiles check, bool ToolWindows::* tool,
                             const char* toolWindowId)
    : m_name(name), m_check(std::move(check)), m_tool(tool), m_toolWindowId(toolWindowId)
{
}

const char* FileCheckArea::GetName() const
{
    return *m_name;
}

void FileCheckArea::Check(std::vector<ItemDataIssue>& issues)
{
    std::vector<ItemDataIssue> found = m_check();
    issues.insert(issues.end(), std::make_move_iterator(found.begin()), std::make_move_iterator(found.end()));
}

void FileCheckArea::RenderSubject(const ItemDataIssue& issue) const
{
    ImGui::TextUnformatted(issue.source.c_str());
}

void FileCheckArea::Open(const ItemDataIssue&, bool clicked)
{
    if (!clicked || m_tool == nullptr)
    {
        return;
    }
    g_MuEditorCore.GetToolWindows().*m_tool = true;
    ImGui::SetWindowFocus(m_toolWindowId);
}

std::unique_ptr<DataCheckArea> CreateServerListCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::ServerList,
        []
        {
            return Data::ServerList::LoadServerListFile(Data::ServerList::ServerListFile, I18N::GetAvailableLocales())
                .issues;
        },
        &ToolWindows::serverList, WindowIds::ServerList);
}

std::unique_ptr<DataCheckArea> CreateEffectCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::EffectTypes,
        [] { return Data::Effects::LoadEffectTypeFiles(Data::Effects::GetEffectDataDirectory()).issues; },
        &ToolWindows::effectBrowser, WindowIds::EffectBrowser);
}

std::unique_ptr<DataCheckArea> CreateModelFileCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::ModelFiles, [] { return Data::Models::ReadGameModelFileTable().issues; }, nullptr, nullptr);
}

std::unique_ptr<DataCheckArea> CreateBuffCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::Buffs,
        []
        {
            // The file as the game reads it, its items checked against the item list as the item tools have it.
            Data::Buffs::BuffsLoadResult loaded = Data::Buffs::LoadBuffsFile(Data::Buffs::GetBuffsFile());
            if (!Data::Items::HasFatal(loaded.issues))
            {
                Data::Buffs::ValidateBuffItemsInGame(loaded.buffs, Data::Buffs::GetBuffsFile().generic_string(),
                                                     loaded.issues);
            }
            // The master skills' buff parts against those buffs, and the skill tooltip's buff texts (buffs design
            // B9, B18), as the game reads them at start.
            Data::Skills::MasterSkillsLoadResult masters =
                Data::Skills::LoadMasterSkillsFile(Data::Skills::GetMasterSkillsFile());
            // Like the game, which reads the master skills only after Buffs.json loaded.
            if (!Data::Items::HasFatal(loaded.issues) && !Data::Items::HasFatal(masters.issues))
            {
                Data::Skills::ValidateMasterSkillBuffs(
                    masters.skills, {}, loaded.buffs, [](int skill) { return Data::Skills::FindSkillDataBuff(skill); },
                    Data::Skills::GetMasterSkillsFile().generic_string(), masters.issues);
            }
            Data::Buffs::BuffTextsLoadResult texts = Data::Buffs::LoadBuffTextsFile(Data::Buffs::GetBuffTextsFile());
            for (auto* more : {&masters.issues, &texts.issues})
            {
                loaded.issues.insert(loaded.issues.end(), std::make_move_iterator(more->begin()),
                                     std::make_move_iterator(more->end()));
            }
            return loaded.issues;
        },
        nullptr, nullptr);
}

std::unique_ptr<DataCheckArea> CreateSkillCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::Skills,
        []
        {
            // The file as the game reads it, and what names a skill checked against its skills: the master skills,
            // the items as the item tools have them and the buffs.
            Data::Skills::SkillsLoadResult loaded = Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile());
            std::set<int> numbers;
            for (const Data::Skills::SkillDefinition& skill : loaded.skills)
            {
                numbers.insert(skill.number);
            }
            const Data::Skills::SkillExists isSkill = [&numbers](int skill) { return numbers.count(skill) == 1; };
            const Data::Skills::MasterSkillsLoadResult masters =
                Data::Skills::LoadMasterSkillsFile(Data::Skills::GetMasterSkillsFile());
            Data::Skills::ValidateMasterSkillNumbers(
                masters.skills, isSkill, Data::Skills::GetMasterSkillsFile().generic_string(), loaded.issues);
            Data::Skills::ValidateItemSkills(g_ItemDatabase.GetAllSlots(), isSkill, loaded.issues);
            Data::Skills::ValidateBuffCancelSkills(g_BuffDatabase.GetAll(), isSkill,
                                                   Data::Buffs::GetBuffsFile().generic_string(), loaded.issues);
            return loaded.issues;
        },
        &ToolWindows::skillEditor, WindowIds::SkillEditor);
}

std::unique_ptr<DataCheckArea> CreateMapSoundCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::MapSounds,
        []
        {
            // The table as the Map Editor has it, read back as the file would be.
            std::vector<Data::Items::ItemDataIssue> issues;
            Data::Maps::MakeMapObjectSoundsFileText(Data::Maps::GetMapObjectSoundsFile(),
                                                    g_MapObjectSoundDatabase.GetAll(), issues);
            return issues;
        },
        &ToolWindows::mapEditor, WindowIds::MapEditor);
}

std::unique_ptr<DataCheckArea> CreateWarpCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::WarpList,
        []
        {
            // The list as the game and the Warp List have it, read back as the file would be.
            std::vector<ItemDataIssue> issues;
            const std::string source = Data::Maps::GetWarpsFile().generic_string();
            Data::Maps::MakeWarpsFileText(Data::Maps::GetWarpsFile(), g_WarpDatabase.GetList(), issues);
            Data::Maps::ValidateWarpItemsInGame(g_WarpDatabase.GetList(), source, issues);
            return issues;
        },
        &ToolWindows::warpList, WindowIds::WarpList);
}

std::unique_ptr<DataCheckArea> CreateLookCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::GraphicsLook,
        []
        {
            Render::Look::DiskLookFileSystem files;
            return Render::Look::LoadLookFiles(files, Data::Maps::LookProfileFile, Data::Maps::LightMoodFile).issues;
        },
        &ToolWindows::graphicsLook, WindowIds::GraphicsLook);
}

std::unique_ptr<DataCheckArea> CreateItemOptionCheckArea()
{
    return std::make_unique<FileCheckArea>(
        &I18N::Editor::ItemOptions,
        []
        {
            std::vector<ItemDataIssue> issues;
            const Data::Items::ItemOptionDatabase options =
                Data::Items::LoadItemOptionFiles(true, I18N::GetAvailableLocales(), issues);
            if (!Data::Items::HasFatal(issues))
            {
                Data::Items::ValidateOptionDefinitionUse(g_ItemDatabase.GetAllSlots(), options, issues);
                Data::Items::ValidateAncientBonusNames(options, issues);
            }
            return issues;
        },
        &ToolWindows::itemOptions, WindowIds::ItemOptions);
}
} // namespace MuEditor::DataChecks

#endif // _EDITOR
