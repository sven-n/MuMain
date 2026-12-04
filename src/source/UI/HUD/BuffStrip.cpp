
#include "stdafx.h"
#include "UI/HUD/BuffStrip.h"
#include "I18N/All.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInventory.h"

#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/Placement/WindowPlacement.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "UI/Scaling/UITransform.h"
#include "UI/Dialogs/ConfirmRequest.h"
#include "Network/Server/WSclient.h"
#include "Core/Utilities/StringUtils.h"
#include "Data/GameData/BuffData/BuffDatabase.h"
#include "GameLogic/Buffs/BuffServerValues.h"
#include "GameLogic/Buffs/BuffTooltipLines.h"
#include "Data/GameData/BuffData/BuffLineTexts.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameConfig/GameConfig.h"
#include "GameLogic/Buffs/BuffStripTime.h"
#include "GameLogic/Buffs/w_BuffTimeControl.h"
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>
#include <algorithm>
#include <array>
#include <span>
#include <vector>

using namespace SEASON3B;
using namespace mu::ui::window;

namespace
{
// Picks what the strip shows of the hero's buffs (Data/Buffs/Buffs.json): the highest tier of each family, without
// hidden effects; buffs sort to the front, debuffs to the back.
void BuffSort(std::list<eBuffState>& buffstate)
{
    OBJECT* pHeroObject = &Hero->Object;
    const int iBuffSize = std::min(static_cast<int>(g_CharacterBuffSize(pHeroObject)), static_cast<int>(eBuff_Count));
    std::array<int, eBuff_Count> active{};
    size_t count = 0;
    for (int i = 0; i < iBuffSize; ++i)
    {
        const eBuffState buf = g_CharacterBuff(pHeroObject, i);
        if (buf != eBuffNone)
            active[count++] = static_cast<int>(buf);
    }

    std::array<bool, eBuff_Count> shown{};
    g_BuffDatabase.PickShownOnStrip(std::span<const int>(active.data(), count), std::span<bool>(shown.data(), count));
    for (size_t i = 0; i < count; ++i)
    {
        if (!shown[i])
            continue;
        const auto buff = static_cast<eBuffState>(active[i]);
        if (g_BuffDatabase.Find(active[i])->kind == Data::Buffs::BuffKind::Debuff)
            buffstate.push_back(buff);
        else
            buffstate.push_front(buff);
    }
}

// One @spritesheet rect per 20x28 tile, 10 columns wide (generated in buff_strip.rcss). The
// real art is 200x224 (10x8 tiles) padded to a 256x256 texture, so tile indices are clamped to
// 89 (rows 0-8) -- ids beyond that already go out of UV [0,1] range in the original too.
const int kMaxTileIndex = 89; // rows 0-8, 10 cols
Rml::String BuildIconDecorator(eBuffState buff)
{
    const int buffId = static_cast<int>(buff);
    const bool isAtlas1 = (buffId < 81); // eBuff_Berserker, matches RenderBuffIcon()'s own branch
    const int rawIndex = isAtlas1 ? (buffId - 1) : (buffId - 81);
    const int tileIndex = std::min(std::max(rawIndex, 0), kMaxTileIndex);
    return "image(" + Rml::String(isAtlas1 ? "atlas1-" : "atlas2-") + std::to_string(tileIndex) + ")";
}

// The skill whose buff a right-click offers to cancel (Data/Buffs/Buffs.json); 0 if it can't be cancelled.
int CancellableSkill(eBuffState buff)
{
    const Data::Buffs::BuffDefinition* definition = g_BuffDatabase.Find(buff);
    return definition != nullptr ? definition->cancelSkill : 0;
}

// The original's tooltip rows (RenderBuffTooltip()): the buff's name in bold blue, its
// description lines, then the remaining duration in purple if it has one.
// The value lines (buffs design B7, B8, B26) replace the description; a buff without them shows its description.
std::vector<UI::RmlBridge::Tooltip::Line> BuildTooltip(eBuffState buff,
                                                       const std::vector<GameLogic::Buffs::BuffTooltipLine>& values)
{
    using UI::RmlBridge::Tooltip::LineColor;
    std::vector<UI::RmlBridge::Tooltip::Line> lines;
    std::list<std::wstring> tooltipinfo;
    g_BuffToolTipString(tooltipinfo, buff);

    bool first = true;
    for (const std::wstring& text : tooltipinfo)
    {
        UI::RmlBridge::Tooltip::Line line;
        line.text = StringUtils::WideToNarrow(text.c_str());
        if (first)
        {
            line.color = LineColor::Blue;
            line.bold = true;
        }
        else if (!values.empty() && text != L"\n")
        {
            continue;
        }
        first = false;
        lines.push_back(std::move(line));
    }
    for (const GameLogic::Buffs::BuffTooltipLine& value : values)
    {
        UI::RmlBridge::Tooltip::Line line;
        line.text = StringUtils::WideToNarrow(value.text.c_str());
        line.color = value.note ? LineColor::Gray : LineColor::White;
        lines.push_back(std::move(line));
    }

    std::wstring bufftime;
    if (GameLogic::Buffs::ShowsBuffTime(g_BuffDatabase.Find(buff)))
    {
        g_BuffStringTime(buff, bufftime);
    }
    if (!bufftime.empty())
    {
        wchar_t durLine[128] = {};
        mu_swprintf(durLine, I18N::Game::DurationPeriodS, bufftime.c_str());
        UI::RmlBridge::Tooltip::Line line;
        line.text = StringUtils::WideToNarrow(durLine);
        line.color = LineColor::Purple;
        lines.push_back(std::move(line));
    }
    return lines;
}
} // namespace

CBuffStrip::CBuffStrip()
{
}

CBuffStrip::~CBuffStrip()
{
    Release();
}

bool CBuffStrip::Create(CManager* pNewUIMng)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(mu::ui::window::INTERFACE_BUFF_WINDOW, this);

    // Guarded so the doc/model are created once, even though Create() re-runs on resolution change.
    if (!m_RmlView.Document() && RmlUiRuntime::Instance().IsCreated())
    {
        BuildRmlUi();
        
    }
        // Not Show()n here -- Create() runs before SceneFlag reaches MAIN_SCENE; SyncDocVisibility()
        // (called every frame) shows it once the scene gate allows it.

    Show(true);

    return true;
}

void CBuffStrip::BindRmlModel(Rml::DataModelConstructor& c, BuffStripRmlModel& model)
{
    // See CCharMakeWin::BindRmlModel()'s comment on why this must re-run in full every
    // call, including on a theme switch -- no guard here.
    auto buff = c.RegisterStruct<BuffEntry>();
    buff.RegisterMember("decorator", &BuffEntry::decorator);
    buff.RegisterMember("has_bar", &BuffEntry::hasBar);
    buff.RegisterMember("bar_width", &BuffEntry::barWidth);
    buff.RegisterMember("debuff", &BuffEntry::debuff);
    buff.RegisterMember("countdown", &BuffEntry::countdown);
    c.RegisterArray<std::vector<BuffEntry>>();

    c.BindEventCallback("buff_cancel",
        [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& args)
        {
            if (event.GetParameter<int>("button", -1) != 1 || args.empty())
                return;
            OnBuffRightClick(args[0].Get<int>());
        });
    c.BindEventCallback("buff_hover",
        [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& args)
        {
            if (!args.empty())
                m_Tooltip.Enter(event, args[0].Get<int>(-1));
        });
    c.BindEventCallback("buff_leave",
        [this](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList&) { m_Tooltip.Leave(event); });

    c.Bind("buffs", &model.buffs);
}

void CBuffStrip::BuildRmlUi()
{
    m_RmlView.Ensure();
}

void CBuffStrip::Release()
{
    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }

    // Hide the doc directly since RmlUi renders last in the frame regardless of scene (see CLoginWin::PreRelease()).
    if (m_RmlView.Document())
        m_RmlView.Document()->Hide();

    m_RmlView.Release();
}

bool CBuffStrip::UpdateMouseEvent()
{
    // RmlUi's own context does hit-testing now; never consumes the legacy mouse event.
    return true;
}

bool CBuffStrip::UpdateKeyEvent()
{
    return true;
}

bool CBuffStrip::Update()
{
    SyncRmlModel();
    return true;
}

bool CBuffStrip::Render()
{
    // RmlUi's #panel owns all visuals now; SyncRmlModel() (from Update()) keeps it current.
    return true;
}

void CBuffStrip::SyncRmlModel()
{
    if (!m_RmlView.Document()) return;

    std::list<eBuffState> buffstate;
    BuffSort(buffstate);

    m_ShownBuffs.assign(buffstate.begin(), buffstate.end());

    // Slot positions are the stylesheets' own: #panel wraps its 20x28 slots at 8 per row, which is
    // what native's own counters produced. Order here is the order they appear.
    const int countdownLimit = GameConfig::GetInstance().GetBuffCountdownSeconds();
    const BuffTimeControl& times = TheBuffTimeControl();
    m_BuildingEntries.clear();
    m_BuildingEntries.reserve(buffstate.size());
    for (eBuffState buff : buffstate)
    {
        BuffEntry entry;
        entry.decorator = BuildIconDecorator(buff);
        const Data::Buffs::BuffDefinition* definition = g_BuffDatabase.Find(buff);
        entry.debuff = definition != nullptr && definition->kind == Data::Buffs::BuffKind::Debuff;
        const GameLogic::Buffs::BuffStripTime time = GameLogic::Buffs::ComputeShownBuffTime(
            definition, times.GetRemainingMilliseconds(buff), times.GetFullMilliseconds(buff), countdownLimit);
        if (time.barPercent.has_value())
        {
            entry.hasBar = true;
            entry.barWidth = std::to_string(*time.barPercent) + "%";
        }
        if (time.countdownSeconds.has_value())
        {
            entry.countdown = std::to_string(*time.countdownSeconds);
        }
        m_BuildingEntries.push_back(std::move(entry));
    }

    // The strip changes only when a shown icon, bar percent or second does (coding rules, section 12).
    auto& model = m_RmlView.GetModel();
    if (m_BuildingEntries != model.buffs)
    {
        model.buffs.swap(m_BuildingEntries);
        m_RmlView.MarkDirty("buffs");
    }
    SyncTooltip();
}

void CBuffStrip::SyncTooltip()
{
    const int slot = m_Tooltip.Hovered();
    if (slot < 0 || slot >= static_cast<int>(m_ShownBuffs.size()))
    {
        m_Tooltip.Hide();
        return;
    }
    // Native RenderTipTextList() hung the box from the icon's centre, 20 of its 28 units down.
    UI::RmlBridge::ElementTooltip::Placement placement;
    placement.anchorAt = 20.f / 28.f;
    const auto buff = static_cast<eBuffState>(m_ShownBuffs[slot]);
    m_Tooltip.Show(BuildTooltip(buff, HoveredValueLines(buff)), placement);
}

const std::vector<GameLogic::Buffs::BuffTooltipLine>& CBuffStrip::HoveredValueLines(eBuffState buff)
{
    // The tooltip shows every frame; its value lines change only with the buff, the values the server sent, the
    // texts' language or the hero's attributes an own value reads (coding rules, section 12).
    const std::uint32_t sentVersion = GameLogic::Buffs::HeroServerBuffValues().Version();
    const std::uint32_t textsVersion = g_BuffLineTexts.Version();
    const GameLogic::Buffs::BuffCasterStats stats = GameLogic::Buffs::GetHeroCasterStats();
    if (m_ValueLines.buff != static_cast<int>(buff) || m_ValueLines.sentVersion != sentVersion ||
        m_ValueLines.textsVersion != textsVersion || m_ValueLines.stats != stats)
    {
        m_ValueLines.buff = static_cast<int>(buff);
        m_ValueLines.sentVersion = sentVersion;
        m_ValueLines.textsVersion = textsVersion;
        m_ValueLines.stats = stats;
        m_ValueLines.lines.clear();
        if (const Data::Buffs::BuffDefinition* entry = g_BuffDatabase.Find(buff); entry != nullptr)
        {
            m_ValueLines.lines =
                GameLogic::Buffs::BuildBuffValueLines(*entry, GameLogic::Buffs::HeroServerBuffValues(), stats);
        }
    }
    return m_ValueLines.lines;
}

void CBuffStrip::OnBuffRightClick(int slot)
{
    if (slot < 0 || slot >= static_cast<int>(m_ShownBuffs.size()))
        return;
    const int skill = CancellableSkill(static_cast<eBuffState>(m_ShownBuffs[slot]));
    if (skill == 0)
        return;

    wchar_t text[MAX_GLOBAL_TEXT_STRING];
    mu_swprintf(text, I18N::Game::CancelSkillQuestion, g_SkillDatabase.Get(skill).Name);

    UI::Dialogs::ConfirmRequest request;
    request.cancellable = true;
    request.lines = {{text, true, RGBA(255, 255, 0, 255)}};
    request.onAccept = [skill] { SocketClient->ToGameServer()->SendMagicEffectCancelRequest(skill, HeroKey); };
    UI::Dialogs::ShowConfirm(std::move(request));
}

float CBuffStrip::GetLayerDepth()
{
    return 0.95f;
}

void CBuffStrip::SyncDocVisibility(bool sceneAllowsShow)
{
    UI::RmlBridge::SyncDocumentVisibility(m_RmlView.Document(), IsVisible() && sceneAllowsShow);
}

void CBuffStrip::OpenningProcess()
{
}

void CBuffStrip::ClosingProcess()
{
}
