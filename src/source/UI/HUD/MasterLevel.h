#ifndef __NEW_UI_MASTER_SKILL_TREE_H__
#define __NEW_UI_MASTER_SKILL_TREE_H__

#pragma once

#include "Data/GameData/SkillData/MasterSkillTooltip.h"
#include "Data/GameData/SkillData/MasterTreeNode.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/Core/WindowObject.h"
#include "UI/HUD/MasterLevelRmlModel.h"
#include "UI/RmlBridge/RmlThemedView.h"

namespace Rml
{
class ElementDocument;
}

constexpr auto MAX_MASTER_SKILL_CATEGORY = Data::Skills::MasterTreeColumnCount;
constexpr auto MAX_MASTER_SKILL_REQUIRES = Data::Skills::MasterTreeRequiredSkillCount;
constexpr auto MASTER_SKILL_LEVEL_REQ_FOR_NEXT_RANK = 10;
constexpr auto MAX_MASTER_TREE_RANK = 10;

struct _MASTER_SKILLTREE_DATA
{
    WORD Index;
    MASTER_SKILL_TREE_CLASS ClassCode;
    BYTE Group;
    BYTE RequiredPoints;
    BYTE MaxLevel;
    BYTE ArrowDirection;
    ActionSkillType RequireSkill[MAX_MASTER_SKILL_REQUIRES];
    ActionSkillType Skill;
    float DefValue;
};

// A tooltip's texts in the display language (Data::Skills::MasterTooltipText).
struct _MASTER_SKILL_TOOLTIP
{
    std::wstring Info1;
    std::wstring Info2;
    std::wstring Info3;
    std::wstring Info4;
    std::wstring Info5;
    std::wstring Info6;
    std::wstring Info7;
};

// The header texts of one class family's master skill tree (MasterLevel.cpp).
struct MasterTreeHeaderTexts;

namespace mu::ui::window
{
// The master skill tree. Drawn entirely by RmlUi (master_level.rml): the window keeps the tree
// data, the eligibility rules and the learn request, and publishes one row per node.
class CMasterLevel : public CObject
{
public:
    enum IMAGE_LIST
    {
        IMAGE_MASTER_INTERFACE = BITMAP_INTERFACE_MASTER_BEGIN,
    };

    CMasterLevel();
    ~CMasterLevel() override;

    BYTE GetConsumePoint() const;
    int GetCurSkillID() const;
    bool Create(CManager* pNewUIMng);
    void Release();

    // The tree of every class and the tooltips, from Data/Skills (Data::Skills::LoadMasterSkillTree); kept for
    // every window, as the data loads before the window exists.
    static void SetTreeData(std::vector<Data::Skills::MasterTreeNode> nodes,
                            std::vector<Data::Skills::MasterSkillTooltip> tooltips);
    void InitMasterSkillPoint();
    void SetMasterType(CLASS_TYPE Class);

    bool SetMasterSkillTreeInfo(int index, BYTE skillLevel, float value, float nextValue);
    void SkillUpgrade(int index, BYTE skillLevel, float value, float nextValue);

    bool Render() override;
    bool Update() override;
    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    float GetLayerDepth() override;

private:

    int CategoryPoint[MAX_MASTER_SKILL_CATEGORY];
    int skillPoint[MAX_MASTER_SKILL_CATEGORY][MAX_MASTER_TREE_RANK];
    BYTE ConsumePoint;
    int CurSkillID;
    MASTER_SKILL_TREE_CLASS classCode;
    const MasterTreeHeaderTexts* HeaderTexts;

    std::map<ActionSkillType, _MASTER_SKILL_TOOLTIP> map_masterSkillToolTip;
    std::map<BYTE, _MASTER_SKILLTREE_DATA> map_masterData;

    CManager* m_pNewUIMng;

    void BindRmlModel(Rml::DataModelConstructor& c, MasterLevelRmlModel& model);
    UI::RmlBridge::ThemedView<MasterLevelRmlModel> m_RmlView{"master_level",
        [this](Rml::DataModelConstructor& c, MasterLevelRmlModel& model) { BindRmlModel(c, model); },
        {{"Data/Interface/RmlUi/master_level.rml"}}};
    // Background-context companion: the black the original's padded background texture
    // leaves below the tree, under the bottom HUD (master_level_band.rml).
    UI::RmlBridge::ThemedView<> m_RmlBgView{{{"Data/Interface/RmlUi/master_level_band.rml"}}};

    // Set by the RmlUi events, read every frame: the node press opens its dialog from
    // Update(), the hovers show the matching hint.
    int m_PressedNodeId = -1;
    int m_HoveredNodeId = -1;
    bool m_bExperienceHovered = false;

    int SetDivideString(wchar_t* text, int isItemTollTip, int TextNum, int iTextColor, int iTextBold, bool isPercent);
    void LoadImages();
    void UnloadImages();

    void OnNodePressed(int nodeId);
    bool CheckAttributeArea(const _MASTER_SKILLTREE_DATA& skillData);
    bool CheckSkillPoint(WORD mLevelUpPoint, const _MASTER_SKILLTREE_DATA& skillData, BYTE skillLevel);
    bool CheckParentSkill(const _MASTER_SKILLTREE_DATA& masterSkill);
    bool CheckRankPoint(BYTE group, BYTE rank, BYTE skillLevel);
    bool CheckBeforeSkill(ActionSkillType skill, BYTE skillLevel);
    bool IsNodeUsable(const _MASTER_SKILLTREE_DATA& skillData);

    int GetBeforeSkillID(int index);

    void SetMasterSkillTreeData();
    void SetMasterSkillToolTipData();

    void ClearSkillTreeData();
    void ClearSkillTooltipData();

    void BuildRmlUi();
    void SyncRmlModel();
    void SyncBackgroundVisibility(bool visible);
    void SyncTransform();
    void SyncHeaderTexts();
    void RebuildNodeModel();
    void SyncHints();
    void ResetHints();
    bool ShowNodeHint(int nodeId);
    int BuildNodeHintLines(const _MASTER_SKILLTREE_DATA& skillData, const _MASTER_SKILL_TOOLTIP& tooltip);
    void ShowExperienceHint();
};
}

#endif
