#include "App/stdafx.h"

#include <doctest.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <utility>

#include "Character/CharSelMainWin.h"
#include "Core/Input/Input.h"
#include "Core/Platform/WinCompat.h"
#include "Core/Globals/_enum.h"
#include "Data/GameConfig/GameConfig.h"
#include "Data/GameConfig/GameConfigConstants.h"
#include "Data/GameConfig/GameConfigValidation.h"
#include "../data/UserConfigFile.h"
#include "Core/Platform/WinIni.h"
#include "Render/Look/LookPreset.h"
#include "UI/Social/SocialWorkspace.h"
#include "Engine/Object/ZzzInventory.h"
#include "UI/Social/SocialWindowBase.h"
#include "UI/Dialogs/ChatCommandWindow.h"
#include "UI/HUD/CommandWindow.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Core/WindowManager.h"
#include "UI/NPCs/NPCShop.h"
#include "UI/Options/OptionWindow.h"
#include "UI/RmlBridge/RmlDocumentHints.h"
#include "UI/Scaling/UITransform.h"

using UI::Scaling::FontRole;
using mu::ui::window::CCommandWindow;

namespace
{
class RecordingUIObject final : public mu::ui::window::CObject
{
public:
    bool Render() override
    {
        renderMouseX = MouseX;
        renderMouseY = MouseY;
        renderTransform = UI::Scaling::GetActiveTransform();
        return true;
    }

    bool Update() override { return true; }
    bool UpdateMouseEvent() override { return true; }
    bool UpdateKeyEvent() override { return true; }
    float GetLayerDepth() override { return 1.0f; }

    int renderMouseX = -1;
    int renderMouseY = -1;
    UI::Scaling::Transform renderTransform{};
};
}

TEST_CASE("dialogs scale with the viewport and stop at a readable cap [ui][scaling]")
{
    const auto hd = UI::Scaling::PanelTransform(1280, 720);
    CHECK(hd.scaleX == doctest::Approx(1.5f));
    CHECK(hd.scaleY == doctest::Approx(1.5f));
    CHECK(hd.offsetX == doctest::Approx(160.0f));
    CHECK(hd.offsetY == doctest::Approx(0.0f));

    const auto fullHd = UI::Scaling::PanelTransform(1920, 1080);
    CHECK(fullHd.scaleX == doctest::Approx(2.0f));
    CHECK(fullHd.offsetX == doctest::Approx(320.0f));
    CHECK(fullHd.offsetY == doctest::Approx(60.0f));

    const auto fourK = UI::Scaling::PanelTransform(3840, 2160);
    CHECK(fourK.scaleX == doctest::Approx(2.0f));
    CHECK(fourK.offsetX == doctest::Approx(1280.0f));
    CHECK(fourK.offsetY == doctest::Approx(600.0f));
}

TEST_CASE("HUD fills the viewport while dialogs stay capped [ui][scaling]")
{
    const auto hud = UI::Scaling::ScreenOverlayTransform(1920, 1080);
    CHECK(UI::Scaling::PositionX(hud, 640.0f) == doctest::Approx(1920.0f));
    CHECK(UI::Scaling::PositionY(hud, 480.0f) == doctest::Approx(1080.0f));

    CHECK(UI::Scaling::BottomHudScale(1920, 1080) == doctest::Approx(2.0f));

    const auto dialog = UI::Scaling::PanelTransform(1920, 1080);
    CHECK(dialog.scaleX == doctest::Approx(2.0f));
    CHECK(dialog.offsetX == doctest::Approx(320.0f));
    CHECK(dialog.offsetY == doctest::Approx(60.0f));
}

TEST_CASE("docks use a moderate large-screen cap without changing dialogs [ui][scaling]")
{
    const auto smallDock = UI::Scaling::DockRightTransform(1280, 720);
    CHECK(smallDock.scaleX == doctest::Approx(1.5f));
    CHECK(smallDock.scaleY == doctest::Approx(1.5f));

    const auto fullHdDock = UI::Scaling::DockRightTransform(1920, 1080);
    CHECK(fullHdDock.scaleX == doctest::Approx(2.25f));
    CHECK(fullHdDock.scaleY == doctest::Approx(2.25f));
    CHECK(UI::Scaling::PositionY(fullHdDock, UI::Scaling::DockLogicalBottom) == doctest::Approx(978.0f));

    const auto fourKDock = UI::Scaling::DockRightTransform(3840, 2160);
    CHECK(fourKDock.scaleX == doctest::Approx(2.25f));
    CHECK(fourKDock.scaleY == doctest::Approx(2.25f));

    const auto fourKDialog = UI::Scaling::PanelTransform(3840, 2160);
    CHECK(fourKDialog.scaleX == doctest::Approx(2.0f));
    CHECK(fourKDialog.scaleY == doctest::Approx(2.0f));
}

TEST_CASE("inventory drag keeps the clicked point anchored to the item [ui][inventory]")
{
    const POINT offset = UI::Items::Drag::PickupOffset(180, 260, 40, 60, 183, 317, true);
    CHECK(offset.x == 3);
    CHECK(offset.y == 57);

    const POINT itemTopLeft = UI::Items::Drag::ItemTopLeft(183, 317, offset);
    CHECK(itemTopLeft.x == 180);
    CHECK(itemTopLeft.y == 260);
}

TEST_CASE("inventory item hover animation ignores world input capture [ui][inventory]")
{
    CHECK(UI::Items::ShouldAnimatePreview(true, false, false));
    CHECK(UI::Items::ShouldAnimatePreview(true, true, true));
    CHECK_FALSE(UI::Items::ShouldAnimatePreview(true, true, false));
    CHECK_FALSE(UI::Items::ShouldAnimatePreview(false, false, false));
}

TEST_CASE("display resolution options use unique supported sizes [ui][options]")
{
    std::vector<UI::Options::DisplayResolution> modes = {
        {1920, 1080}, {1280, 720}, {1920, 1080}, {0, 1080}, {3840, 2160},
    };

    const auto resolutions = UI::Options::NormalizeDisplayResolutions(std::move(modes));

    REQUIRE(resolutions.size() == 3);
    CHECK(resolutions[0] == UI::Options::DisplayResolution(1280, 720));
    CHECK(resolutions[1] == UI::Options::DisplayResolution(1920, 1080));
    CHECK(resolutions[2] == UI::Options::DisplayResolution(3840, 2160));
    CHECK(UI::Options::FindExactDisplayResolutionIndex(resolutions, 1920, 1080) == 1);
    CHECK(UI::Options::FindExactDisplayResolutionIndex(resolutions, 1600, 900) == -1);
    CHECK(UI::Options::FindClosestDisplayResolutionIndex(resolutions, 1366, 768) == 0);
}

TEST_CASE("UI scale options offer an ascending ladder around the default [ui][options]")
{
    const auto& choices = UI::Options::UIScalePercentChoices();

    REQUIRE(choices.size() >= 3);
    CHECK(std::is_sorted(choices.begin(), choices.end()));
    CHECK(std::adjacent_find(choices.begin(), choices.end()) == choices.end());
    // The default must be selectable, or "back to normal" would not be reachable from the row.
    CHECK(std::find(choices.begin(), choices.end(), CfgDefaults::CfgDefaultUIScalePercent) != choices.end());
    // Spans exactly what the config setter allows: nothing it would clamp away, both ends reachable.
    CHECK(choices.front() == CfgDefaults::CfgMinUIScalePercent);
    CHECK(choices.back() == CfgDefaults::CfgMaxUIScalePercent);

    // A config.ini value between two offered steps shows the nearer one, out-of-range values the
    // nearest end; exact values map to themselves.
    for (size_t i = 0; i < choices.size(); ++i)
        CHECK(UI::Options::FindClosestUIScaleIndex(choices[i]) == static_cast<int>(i));
    CHECK(UI::Options::FindClosestUIScaleIndex(choices.front() - 1000) == 0);
    CHECK(UI::Options::FindClosestUIScaleIndex(choices.back() + 1000) == static_cast<int>(choices.size()) - 1);
    // Midway between two steps, the lower one wins (ties resolve down, see the declaration).
    const int firstStep = choices[0];
    const int secondStep = choices[1];
    CHECK(UI::Options::FindClosestUIScaleIndex((firstStep + secondStep) / 2) == 0);
}

TEST_CASE("UI scale percent clamps to the supported range [config][ui]")
{
    auto& config = GameConfig::GetInstance();
    const int previous = config.GetUIScalePercent();

    config.SetUIScalePercent(CfgDefaults::CfgMinUIScalePercent - 10);
    CHECK(config.GetUIScalePercent() == CfgDefaults::CfgMinUIScalePercent);
    config.SetUIScalePercent(CfgDefaults::CfgMaxUIScalePercent + 100);
    CHECK(config.GetUIScalePercent() == CfgDefaults::CfgMaxUIScalePercent);
    config.SetUIScalePercent(125);
    CHECK(config.GetUIScalePercent() == 125);

    config.SetUIScalePercent(previous);
}

TEST_CASE("UI scale percent grows the UI only as far as the original screen fits [config][ui][scaling]")
{
    auto& config = GameConfig::GetInstance();
    const int previous = config.GetUIScalePercent();

    // 1920x1080 holds the 640x480 screen at 2.25: 125 % and 150 % stop there.
    for (int percent : {125, 150})
    {
        config.SetUIScalePercent(percent);
        CHECK(UI::Scaling::TypographyScale(1920, 1080) == doctest::Approx(2.25f));
        CHECK(UI::Scaling::PanelTransform(1920, 1080).offsetY == doctest::Approx(0.f));
        CHECK(UI::Scaling::DockRightTransform(1920, 1080).scaleX == doctest::Approx(2.25f));
        CHECK(UI::Scaling::BottomHudScale(1920, 1080) == doctest::Approx(2.25f));
    }
    // 1280x720 at 125 %: 1.5 x 1.25 would overflow; the window holds 1.5.
    config.SetUIScalePercent(125);
    CHECK(UI::Scaling::TypographyScale(1280, 720) == doctest::Approx(1.5f));
    // Below 100 % nothing is capped.
    config.SetUIScalePercent(75);
    CHECK(UI::Scaling::TypographyScale(1280, 720) == doctest::Approx(1.125f));
    CHECK(UI::Scaling::BottomHudScale(1920, 1080) == doctest::Approx(1.5f));

    config.SetUIScalePercent(previous);
}

TEST_CASE("VSync preference defaults on and remains mutable [config][render]")
{
    CHECK(CfgDefaults::CfgDefaultVSync);

    auto& config = GameConfig::GetInstance();
    const bool previous = config.GetVSyncEnabled();

    config.SetVSyncEnabled(false);
    CHECK_FALSE(config.GetVSyncEnabled());
    config.SetVSyncEnabled(true);
    CHECK(config.GetVSyncEnabled());

    config.SetVSyncEnabled(previous);
}

TEST_CASE("inventory drag centers items without a grid pickup anchor [ui][inventory]")
{
    const POINT offset = UI::Items::Drag::PickupOffset(0, 0, 40, 60, 183, 317, false);
    CHECK(offset.x == 20);
    CHECK(offset.y == 30);
}

TEST_CASE("inventory drag keeps border drops in their original slots [ui][inventory]")
{
    constexpr int gridLeft = 100;
    constexpr int gridTop = 200;
    const UI::Items::GridGeometry grid{
        gridLeft, gridTop, mu::ui::window::INVENTORY_SQUARE_WIDTH, mu::ui::window::INVENTORY_SQUARE_HEIGHT, 8, 8};
    int column = -1;
    int row = -1;

    const POINT leftOffset = UI::Items::Drag::PickupOffset(gridLeft, gridTop, 40, 40, 101, 201, true);
    const POINT leftTopLeft = UI::Items::Drag::ItemTopLeft(101, 201, leftOffset);
    CHECK(leftTopLeft.x == gridLeft);
    CHECK(leftTopLeft.y == gridTop);
    REQUIRE(grid.ItemCellAt(static_cast<float>(leftTopLeft.x), static_cast<float>(leftTopLeft.y), column, row));
    CHECK(column == 0);
    CHECK(row == 0);

    constexpr int rightItemLeft = gridLeft + 6 * mu::ui::window::INVENTORY_SQUARE_WIDTH;
    const POINT rightOffset = UI::Items::Drag::PickupOffset(rightItemLeft, gridTop, 40, 40,
                                                            rightItemLeft + 39, gridTop + 39, true);
    const POINT rightTopLeft = UI::Items::Drag::ItemTopLeft(rightItemLeft + 39, gridTop + 39, rightOffset);
    CHECK(rightTopLeft.x == rightItemLeft);
    CHECK(rightTopLeft.y == gridTop);
    REQUIRE(grid.ItemCellAt(static_cast<float>(rightTopLeft.x), static_cast<float>(rightTopLeft.y), column, row));
    CHECK(column == 6);
    CHECK(row == 0);
}

TEST_CASE("inventory drag anchor survives dock scaling [ui][inventory]")
{
    const auto dock = UI::Scaling::DockRightTransform(1920, 1080);
    constexpr int itemLeft = 465;
    constexpr int itemTop = 200;
    constexpr int pointerOffsetX = 38;
    constexpr int pointerOffsetY = 37;
    const float windowPointerX = UI::Scaling::PositionX(dock, itemLeft + pointerOffsetX);
    const float windowPointerY = UI::Scaling::PositionY(dock, itemTop + pointerOffsetY);
    const int logicalPointerX = static_cast<int>(std::floor(UI::Scaling::LogicalX(dock, windowPointerX)));
    const int logicalPointerY = static_cast<int>(std::floor(UI::Scaling::LogicalY(dock, windowPointerY)));

    const POINT offset = UI::Items::Drag::PickupOffset(itemLeft, itemTop, 40, 40,
                                                       logicalPointerX, logicalPointerY, true);
    const POINT itemTopLeft = UI::Items::Drag::ItemTopLeft(logicalPointerX, logicalPointerY, offset);
    CHECK(itemTopLeft.x == itemLeft);
    CHECK(itemTopLeft.y == itemTop);
}

TEST_CASE("inventory rejects item footprints beyond the final column [ui][inventory]")
{
    constexpr int columnCount = 8;
    constexpr int rowCount = 8;
    constexpr int itemWidth = 2;
    constexpr int itemHeight = 1;

    CHECK(UI::Items::Grid::Fits(columnCount - itemWidth, itemWidth, itemHeight, columnCount, rowCount));
    CHECK_FALSE(UI::Items::Grid::Fits(columnCount - 1, itemWidth, itemHeight, columnCount, rowCount));
}

TEST_CASE("inventory consumes picked-item presses before world input [ui][inventory]")
{
    CHECK(UI::Items::Drag::ShouldConsumePanelPress(true, true));
    CHECK_FALSE(UI::Items::Drag::ShouldConsumePanelPress(true, false));
    CHECK_FALSE(UI::Items::Drag::ShouldConsumePanelPress(false, true));
}

// The shop holds the pointer by its drawn panel (RmlPointer's IsPointWithin(), tested with the
// slot placement); a shop with no panel drawn leaves it to the world.
TEST_CASE("store window without a drawn panel leaves the pointer to the world [ui][store]")
{
    const float previousX = g_fWindowMouseX;
    const float previousY = g_fWindowMouseY;
    g_fWindowMouseX = 100.f;
    g_fWindowMouseY = 200.f;

    {
        mu::ui::window::CNPCShop shop;
        shop.SetSellingItem(true);
        CHECK(shop.UpdateMouseEvent());
    }

    g_fWindowMouseX = previousX;
    g_fWindowMouseY = previousY;
}

TEST_CASE("right dock anchors existing panel columns to the viewport edge [ui][scaling]")
{
    const auto dock = UI::Scaling::DockRightTransform(1920, 1080);
    CHECK(UI::Scaling::PositionX(dock, 450.0f) == doctest::Approx(1492.5f));
    CHECK(UI::Scaling::PositionX(dock, 640.0f) == doctest::Approx(1920.0f));
    CHECK(UI::Scaling::LogicalX(dock, 1492.5f) == doctest::Approx(450.0f));
}

TEST_CASE("docked command window ends at the bottom HUD top [ui][scaling]")
{
    CHECK(UI::Scaling::PositionY(
        UI::Scaling::DockRightTransform(1280, 1024),
        CCommandWindow::COMMAND_WINDOW_HEIGHT) == doctest::Approx(922.0f));
}

TEST_CASE("dockable command windows share the HUD boundary [ui][scaling]")
{
    CHECK(UI::Scaling::DockLogicalBottom == 432);
    CHECK(CCommandWindow::COMMAND_WINDOW_HEIGHT == UI::Scaling::DockLogicalBottom);
    CHECK(mu::ui::window::CChatCommandWindow::WindowHeight == UI::Scaling::DockLogicalBottom);
}

TEST_CASE("command windows render between HUD and modal layers [ui][scaling]")
{
    CCommandWindow commandWindow;
    mu::ui::window::CChatCommandWindow commandListWindow;

    CHECK(UI::RmlBridge::ForegroundPanelLayerDepth > 10.6f);
    CHECK(UI::RmlBridge::ForegroundPanelLayerDepth < 10.7f);
    CHECK(commandWindow.GetLayerDepth() == doctest::Approx(UI::RmlBridge::ForegroundPanelLayerDepth));
    CHECK(commandListWindow.GetLayerDepth()
          == doctest::Approx(UI::RmlBridge::ForegroundPanelLayerDepth));
}

TEST_CASE("input screen bounds accept only positive resize dimensions [ui][scaling]")
{
    class TestInput final : public CInput
    {
    };

    TestInput input;
    input.SetScreenSize(800, 600);
    CHECK(input.GetScreenWidth() == 800);
    CHECK(input.GetScreenHeight() == 600);

    input.SetScreenSize(0, 720);
    CHECK(input.GetScreenWidth() == 800);
    CHECK(input.GetScreenHeight() == 600);

    input.SetScreenSize(1280, 1024);
    CHECK(input.GetScreenWidth() == 1280);
    CHECK(input.GetScreenHeight() == 1024);
}

TEST_CASE("character selection controls scale from 800x600 and cap at 2x [ui][scaling]")
{
    CHECK(UI::CharacterSelection::CalculateLayout(640, 480).scale == doctest::Approx(1.0f));
    CHECK(UI::CharacterSelection::CalculateLayout(800, 600).scale == doctest::Approx(1.0f));
    CHECK(UI::CharacterSelection::CalculateLayout(1280, 1024).scale == doctest::Approx(1.6f));
    CHECK(UI::CharacterSelection::CalculateLayout(1920, 1080).scale == doctest::Approx(1.8f));
    CHECK(UI::CharacterSelection::CalculateLayout(3840, 2160).scale == doctest::Approx(2.0f));
}

TEST_CASE("character selection layout keeps scaled controls and symmetric margins [ui][scaling]")
{
    const auto native = UI::CharacterSelection::CalculateLayout(800, 600);
    CHECK(native.window.x == 22);
    CHECK(native.window.y == 526);
    CHECK(native.window.width == 756);
    CHECK(native.window.height == 30);
    CHECK(native.buttons[CSMW_BTN_CREATE].width == 54);
    CHECK(native.buttons[CSMW_BTN_CREATE].height == 30);
    CHECK(native.information.width == 534);
    CHECK(native.decoration.x == 611);
    CHECK(native.decoration.width == 189);

    const auto sxga = UI::CharacterSelection::CalculateLayout(1280, 1024);
    CHECK(sxga.window.x == 35);
    CHECK(sxga.window.y == 902);
    CHECK(sxga.window.width == 1210);
    CHECK(sxga.buttons[CSMW_BTN_CREATE].width == 86);
    CHECK(sxga.buttons[CSMW_BTN_CREATE].height == 48);
    CHECK(sxga.information.width == 856);
    CHECK(sxga.decoration.x == 978);
    CHECK(sxga.decoration.width == 302);

    const auto fullHd = UI::CharacterSelection::CalculateLayout(1920, 1080);
    CHECK(fullHd.window.x == 40);
    CHECK(fullHd.window.y == 947);
    CHECK(fullHd.window.width == 1840);
    CHECK(fullHd.buttons[CSMW_BTN_CREATE].width == 97);
    CHECK(fullHd.buttons[CSMW_BTN_CREATE].height == 54);
    CHECK(fullHd.information.width == 1440);

    const auto fourK = UI::CharacterSelection::CalculateLayout(3840, 2160);
    CHECK(fourK.window.x == 44);
    CHECK(fourK.window.width == 3752);
    CHECK(fourK.buttons[CSMW_BTN_CREATE].width == 108);
    CHECK(fourK.buttons[CSMW_BTN_CREATE].height == 60);
    CHECK(fourK.information.width == 3308);
}

TEST_CASE("managed windows run in the manager's units and leave the pointer alone [ui][scaling]")
{
    const unsigned int previousWidth = WindowWidth;
    const unsigned int previousHeight = WindowHeight;
    const int previousMouseX = MouseX;
    const int previousMouseY = MouseY;
    const float previousWindowMouseX = g_fWindowMouseX;
    const float previousWindowMouseY = g_fWindowMouseY;
    const auto previousTransform = UI::Scaling::GetActiveTransform();

    WindowWidth = 1920;
    WindowHeight = 1080;
    g_fWindowMouseX = 1605.0f;
    g_fWindowMouseY = 456.0f;
    UI::Scaling::SetActiveTransform(UI::Scaling::ScreenOverlayTransform(WindowWidth, WindowHeight));
    MouseX = 535;
    MouseY = 202;

    RecordingUIObject object;
    mu::ui::window::CManager manager;
    manager.AddUIObj(mu::ui::window::INTERFACE_INVENTORY, &object);

    manager.Render();

    const float typography = UI::Scaling::TypographyScale(WindowWidth, WindowHeight);
    CHECK(object.renderMouseX == 535);
    CHECK(object.renderMouseY == 202);
    CHECK(object.renderTransform.scaleX == doctest::Approx(typography));
    CHECK(object.renderTransform.scaleY == doctest::Approx(typography));
    CHECK(object.renderTransform.offsetX == doctest::Approx(0.0f));
    CHECK(UI::Scaling::GetActiveTransform().scaleX == doctest::Approx(3.0f));
    CHECK(UI::Scaling::GetActiveTransform().offsetX == doctest::Approx(0.0f));

    UI::Scaling::SetActiveTransform(previousTransform);
    WindowWidth = previousWidth;
    WindowHeight = previousHeight;
    MouseX = previousMouseX;
    MouseY = previousMouseY;
    g_fWindowMouseX = previousWindowMouseX;
    g_fWindowMouseY = previousWindowMouseY;
}

TEST_CASE("world viewport spans the window while docks remain at the rounded HUD top [ui][scaling]")
{
    const auto hd = UI::Scaling::WorldViewport(1280, 720, false);
    CHECK(hd.width == 1280);
    CHECK(hd.height == 720);
    CHECK(UI::Scaling::WorldViewportAspect(1280, 720, false) == doctest::Approx(1280.0f / 720.0f));
    const auto hdDock = UI::Scaling::DockRightTransform(1280, 720);
    CHECK(UI::Scaling::PositionY(hdDock, 432.0f) == doctest::Approx(644.0f));

    const auto sxga = UI::Scaling::WorldViewport(1280, 1024, false);
    CHECK(sxga.width == 1280);
    CHECK(sxga.height == 1024);
    const auto sxgaDock = UI::Scaling::DockRightTransform(1280, 1024);
    CHECK(UI::Scaling::PositionY(sxgaDock, 432.0f) == doctest::Approx(922.0f));

    const auto topView = UI::Scaling::WorldViewport(1920, 1200, true);
    CHECK(topView.width == 1920);
    CHECK(topView.height == 1200);
}

TEST_CASE("world viewport clamps zero and tiny dimensions before deriving aspect [ui][scaling]")
{
    const auto zeroNormal = UI::Scaling::WorldViewport(0, 0, false);
    CHECK(zeroNormal.width == 1);
    CHECK(zeroNormal.height == 1);
    CHECK(UI::Scaling::WorldViewportAspect(0, 0, false) == doctest::Approx(1.0f));

    const auto tinyNormal = UI::Scaling::WorldViewport(640, 1, false);
    CHECK(tinyNormal.width == 640);
    CHECK(tinyNormal.height == 1);
    CHECK(UI::Scaling::WorldViewportAspect(640, 1, false) == doctest::Approx(640.0f));

    const auto zeroTopView = UI::Scaling::WorldViewport(0, 0, true);
    CHECK(zeroTopView.width == 1);
    CHECK(zeroTopView.height == 1);
    CHECK(UI::Scaling::WorldViewportAspect(0, 0, true) == doctest::Approx(1.0f));

    const auto tinyTopView = UI::Scaling::WorldViewport(640, 1, true);
    CHECK(tinyTopView.width == 640);
    CHECK(tinyTopView.height == 1);
    CHECK(UI::Scaling::WorldViewportAspect(640, 1, true) == doctest::Approx(640.0f));
}

TEST_CASE("legacy UI preserves logical input and world-overlay coordinates [ui][scaling]")
{
    const auto legacy = UI::Scaling::LegacyUiTransform(1280, 720);
    CHECK(UI::Scaling::PositionX(legacy, 123.0f) == doctest::Approx(246.0f));
    CHECK(UI::Scaling::PositionY(legacy, 45.0f) == doctest::Approx(67.5f));
    CHECK(UI::Scaling::SizeX(legacy, 190.0f) == doctest::Approx(380.0f));
    CHECK(UI::Scaling::SizeY(legacy, 13.0f) == doctest::Approx(19.5f));
    CHECK(UI::Scaling::FontPointSize(FontRole::Normal, legacy) == 11);
    CHECK(UI::Scaling::FontPointSize(FontRole::Fixed, legacy) == 13);
}

TEST_CASE("the friend family keeps its windows in dp, above a bottom HUD [ui][scaling][social]")
{
    const unsigned int previousWidth = WindowWidth;
    const unsigned int previousHeight = WindowHeight;
    WindowWidth = 1920;
    WindowHeight = 1080;

    CHECK(UI::Social::DpRatio() == doctest::Approx(UI::Scaling::TypographyScale(1920, 1080)));
    CHECK(UI::Social::WorkspaceWidth() == static_cast<int>(1920 / UI::Social::DpRatio()));
    CHECK(UI::Social::WorkspaceHeight() == static_cast<int>(1080 / UI::Social::DpRatio()));
    // No workspace document: nothing stands at the bottom, so the whole window is free.
    CHECK(UI::Social::FreeAreaBottomPx() == doctest::Approx(1080.f));
    CHECK(UI::Social::FreeAreaBottom() == UI::Social::WorkspaceHeight());

    WindowWidth = previousWidth;
    WindowHeight = previousHeight;
}

// A HUD narrower than the window leaves a strip beside it; a full-screen overlay (a map's weather, a
// message box's dim) stopped at the HUD's top left that strip unlit below 100 % UI scale.
TEST_CASE("screen overlays cover the whole window [ui][scaling]")
{
    const auto screen = UI::Scaling::ScreenOverlayTransform(3840, 2160);
    const float screenHeight = UI::Scaling::ScreenOverlayFullHeight(3840, 2160);

    CHECK(UI::Scaling::SizeY(screen, screenHeight) == doctest::Approx(2160.0f));
    CHECK(UI::Scaling::ScreenOverlayFullHeight(640, 480) == doctest::Approx(480.0f));
}

TEST_CASE("positions include offsets and sizes do not [ui][scaling]")
{
    const auto transform = UI::Scaling::PanelTransform(1920, 1080);
    CHECK(UI::Scaling::PositionX(transform, 10.0f) == doctest::Approx(340.0f));
    CHECK(UI::Scaling::PositionY(transform, 20.0f) == doctest::Approx(100.0f));
    CHECK(UI::Scaling::SizeX(transform, 10.0f) == doctest::Approx(20.0f));
    CHECK(UI::Scaling::SizeY(transform, 20.0f) == doctest::Approx(40.0f));
    CHECK(UI::Scaling::LogicalX(transform, 340.0f) == doctest::Approx(10.0f));
    CHECK(UI::Scaling::LogicalY(transform, 100.0f) == doctest::Approx(20.0f));
}

TEST_CASE("screen overlays fill the window [ui][scaling]")
{
    const auto transform = UI::Scaling::ScreenOverlayTransform(1280, 720);
    CHECK(transform.scaleX == doctest::Approx(2.0f));
    CHECK(transform.scaleY == doctest::Approx(1.5f));
    CHECK(transform.offsetX == doctest::Approx(0.0f));
    CHECK(transform.offsetY == doctest::Approx(0.0f));
}

TEST_CASE("Windows content scaling enlarges capped UI without double-scaling Retina [ui][scaling]")
{
    CHECK(UI::Scaling::ContentScaleFromMetrics(2.0f, 1.0f) == doctest::Approx(2.0f));
    CHECK(UI::Scaling::ContentScaleFromMetrics(2.0f, 2.0f) == doctest::Approx(1.0f));
    CHECK(UI::Scaling::ContentScaleFromMetrics(0.0f, 0.0f) == doctest::Approx(1.0f));

    const float previousScale = UI::Scaling::GetWindowContentScale();
    UI::Scaling::SetWindowContentScale(2.0f);

    const auto dialog = UI::Scaling::PanelTransform(3840, 2160);
    CHECK(dialog.scaleX == doctest::Approx(4.0f));
    CHECK(dialog.scaleY == doctest::Approx(4.0f));
    CHECK(dialog.offsetX == doctest::Approx(640.0f));
    CHECK(dialog.offsetY == doctest::Approx(120.0f));
    CHECK(UI::Scaling::CachedFontPointSize(FontRole::Normal) == 32);

    UI::Scaling::SetWindowContentScale(previousScale);
}

TEST_CASE("login and character scenes use the full reference viewport [ui][scaling]")
{
    const auto viewport = UI::Scaling::FullReferenceViewport();
    CHECK(viewport.x == 0);
    CHECK(viewport.y == 0);
    CHECK(viewport.width == 640);
    CHECK(viewport.height == 480);
}

TEST_CASE("active transform round trips [ui][scaling]")
{
    const auto previous = UI::Scaling::GetActiveTransform();
    const UI::Scaling::Transform transform{1.25f, 1.5f, 30.0f, 40.0f, 1.2f};

    UI::Scaling::SetActiveTransform(transform);
    const auto active = UI::Scaling::GetActiveTransform();
    CHECK(active.scaleX == doctest::Approx(transform.scaleX));
    CHECK(active.scaleY == doctest::Approx(transform.scaleY));
    CHECK(active.offsetX == doctest::Approx(transform.offsetX));
    CHECK(active.offsetY == doctest::Approx(transform.offsetY));
    CHECK(active.typographyScale == doctest::Approx(transform.typographyScale));

    UI::Scaling::SetActiveTransform(previous);
}

TEST_CASE("scoped active transform restores transform and logical mouse [ui][scaling]")
{
    const auto previousTransform = UI::Scaling::GetActiveTransform();
    const int previousMouseX = MouseX;
    const int previousMouseY = MouseY;
    const float previousWindowMouseX = g_fWindowMouseX;
    const float previousWindowMouseY = g_fWindowMouseY;

    const UI::Scaling::Transform base{1.0f, 1.0f, 0.0f, 0.0f, 1.0f};
    const UI::Scaling::Transform regional{2.0f, 2.0f, 100.0f, 200.0f, 2.0f};
    UI::Scaling::SetActiveTransform(base);
    MouseX = 7;
    MouseY = 9;
    g_fWindowMouseX = 300.0f;
    g_fWindowMouseY = 500.0f;

    {
        UI::Scaling::ScopedActiveTransform scoped(regional, true);
        CHECK(UI::Scaling::GetActiveTransform().offsetX == doctest::Approx(100.0f));
        CHECK(MouseX == 100);
        CHECK(MouseY == 150);
    }

    CHECK(UI::Scaling::GetActiveTransform().offsetX == doctest::Approx(0.0f));
    CHECK(MouseX == 7);
    CHECK(MouseY == 9);

    UI::Scaling::SetActiveTransform(previousTransform);
    MouseX = previousMouseX;
    MouseY = previousMouseY;
    g_fWindowMouseX = previousWindowMouseX;
    g_fWindowMouseY = previousWindowMouseY;
}

TEST_CASE("native text pixel size follows the native renderer's typography curve [ui][scaling]")
{
    const float previousContentScale = UI::Scaling::GetWindowContentScale();
    UI::Scaling::SetWindowContentScale(1.0f);

    // Measured on the native client's docked inventory/character windows: 13 px at 1024x768 and
    // 14 px at 1280x800, while the panel itself scales by 1.6 and 1.67.
    CHECK(UI::Scaling::NativeTextPixelSize(FontRole::Normal, UI::Scaling::DockRightTransform(1024, 768))
          == doctest::Approx(13.0f));
    CHECK(UI::Scaling::NativeTextPixelSize(FontRole::Bold, UI::Scaling::DockRightTransform(1280, 800))
          == doctest::Approx(14.0f));
    CHECK(UI::Scaling::NativeTextPixelSize(FontRole::Normal, UI::Scaling::PanelTransform(640, 480))
          == doctest::Approx(11.0f));

    // The renderer opens fonts at a rounded point size, so a fractional content scale follows that
    // rounding: 16 pt * 1.1 opens at 18 pt, drawn at 11/16 of it.
    UI::Scaling::SetWindowContentScale(1.1f);
    const auto reference = UI::Scaling::PanelTransform(640, 480);
    CHECK(UI::Scaling::NativeTextPixelSize(FontRole::Normal, reference) == doctest::Approx(18.0f * 11.0f / 16.0f));

    UI::Scaling::SetWindowContentScale(previousContentScale);
}

TEST_CASE("native text in a box shrinks to fit it down to the minimum size [ui][scaling]")
{
    const float previousContentScale = UI::Scaling::GetWindowContentScale();
    UI::Scaling::SetWindowContentScale(1.0f);

    const auto dock = UI::Scaling::DockRightTransform(1024, 768);
    const float textPx = UI::Scaling::NativeTextPixelSize(FontRole::Bold, dock);
    CHECK(UI::Scaling::NativeTextPixelSizeInBox(FontRole::Bold, dock, 60.0f, 72.0f) == doctest::Approx(textPx));
    CHECK(UI::Scaling::NativeTextPixelSizeInBox(FontRole::Bold, dock, 76.0f, 72.0f)
          == doctest::Approx(textPx * 72.0f / 76.0f));

    const float minimumPx = static_cast<float>(UI::Scaling::CachedFontPointSize(FontRole::Bold)) *
                            static_cast<float>(UI::Scaling::MinimumFontPointSize(FontRole::Bold)) /
                            static_cast<float>(UI::Scaling::MaximumFontPointSize(FontRole::Bold));
    CHECK(UI::Scaling::NativeTextPixelSizeInBox(FontRole::Bold, dock, 1000.0f, 72.0f) == doctest::Approx(minimumPx));
    CHECK(UI::Scaling::MinimumTextPixelSize(FontRole::Bold) == doctest::Approx(minimumPx));

    UI::Scaling::SetWindowContentScale(previousContentScale);
}

TEST_CASE("text fitted to a width follows the native box rule for any size [ui][scaling]")
{
    // Fits: unchanged. Too wide: scaled by box / measured width.
    CHECK(UI::Scaling::FitTextPixelSizeToWidth(16.0f, 100.0f, 120.0f, 12.0f) == doctest::Approx(16.0f));
    CHECK(UI::Scaling::FitTextPixelSizeToWidth(16.0f, 100.0f, 100.0f, 12.0f) == doctest::Approx(16.0f));
    CHECK(UI::Scaling::FitTextPixelSizeToWidth(16.0f, 128.0f, 112.0f, 12.0f) == doctest::Approx(14.0f));
    // Not below the minimum size: the text overflows its box from there on.
    CHECK(UI::Scaling::FitTextPixelSizeToWidth(16.0f, 200.0f, 100.0f, 12.0f) == doctest::Approx(12.0f));
    // A text already at or below the minimum size is never enlarged to it.
    CHECK(UI::Scaling::FitTextPixelSizeToWidth(11.0f, 200.0f, 100.0f, 12.0f) == doctest::Approx(11.0f));
    // Nothing measured: unchanged.
    CHECK(UI::Scaling::FitTextPixelSizeToWidth(16.0f, 0.0f, 100.0f, 12.0f) == doctest::Approx(16.0f));
}

TEST_CASE("scene windows grow like the native dialog text, never below the original's size [ui][scaling]")
{
    CHECK(UI::Scaling::TextGrowthScale(13.0f, 13.0f) == doctest::Approx(1.0f));
    CHECK(UI::Scaling::TextGrowthScale(15.0f, 13.0f) == doctest::Approx(15.0f / 13.0f));
    // Smaller text than at the reference size: the window keeps the original's fixed size.
    CHECK(UI::Scaling::TextGrowthScale(12.0f, 13.0f) == doctest::Approx(1.0f));
    CHECK(UI::Scaling::TextGrowthScale(12.0f, 0.0f) == doctest::Approx(1.0f));

    const float previousContentScale = UI::Scaling::GetWindowContentScale();
    UI::Scaling::SetWindowContentScale(1.0f);
    // Dialog text: 12 at 800x600, 13 at 1024x768 and 1280x720, 15 from 1280x1024 on (panel scale capped at 2).
    CHECK(UI::Scaling::SceneWindowScale(800, 600) == doctest::Approx(1.0f));
    CHECK(UI::Scaling::SceneWindowScale(1024, 768) == doctest::Approx(1.0f));
    CHECK(UI::Scaling::SceneWindowScale(1280, 720) == doctest::Approx(1.0f));
    CHECK(UI::Scaling::SceneWindowScale(1280, 1024) == doctest::Approx(15.0f / 13.0f));
    CHECK(UI::Scaling::SceneWindowScale(1920, 1080) == doctest::Approx(15.0f / 13.0f));
    CHECK(UI::Scaling::SceneWindowScale(2560, 1440) == doctest::Approx(15.0f / 13.0f));
    UI::Scaling::SetWindowContentScale(previousContentScale);

    // The character scene bar keeps the original's own rule: its 800x600 layout scaled to fit, in [1, 2].
    CHECK(UI::Scaling::SceneBarScale(800, 600) == doctest::Approx(1.0f));
    CHECK(UI::Scaling::SceneBarScale(1024, 768) == doctest::Approx(1.28f));
    CHECK(UI::Scaling::SceneBarScale(1280, 720) == doctest::Approx(1.2f));
    CHECK(UI::Scaling::SceneBarScale(2560, 1440) == doctest::Approx(2.0f));
}

TEST_CASE("layout typography grows gradually and fits bounded controls [ui][scaling]")
{
    const auto reference = UI::Scaling::PanelTransform(640, 480);
    CHECK(UI::Scaling::FontPointSize(FontRole::Normal, reference) == 11);
    CHECK(UI::Scaling::FontPointSize(FontRole::Bold, reference) == 11);
    CHECK(UI::Scaling::FontPointSize(FontRole::Big, reference) == 22);
    CHECK(UI::Scaling::FontPointSize(FontRole::Fixed, reference) == 13);

    const auto dialog = UI::Scaling::PanelTransform(1280, 720);
    CHECK(UI::Scaling::FontPointSize(FontRole::Normal, dialog) == 13);
    CHECK(UI::Scaling::MaximumFontPointSize(FontRole::Normal) == 16);
    CHECK(UI::Scaling::FontScaleForBounds(FontRole::Normal, dialog, 160.0f, 20.0f, 200.0f, 30.0f)
          == doctest::Approx(13.0f / 16.0f));
    CHECK(UI::Scaling::FontScaleForBounds(FontRole::Normal, dialog, 160.0f, 20.0f, 100.0f, 30.0f)
          == doctest::Approx(11.0f / 16.0f));

    // Text grows with the UI scale, capped like the panels, not with the dock's larger cap or the
    // stretched screen.
    const auto dock = UI::Scaling::DockRightTransform(1920, 1080);
    CHECK(UI::Scaling::FontPointSize(FontRole::Normal, dock) == 15);
    CHECK(UI::Scaling::FontPointSize(FontRole::Big, dock) == 30);
    CHECK(UI::Scaling::FontPointSize(FontRole::Fixed, dock) == 17);

    const auto fourK = UI::Scaling::ScreenOverlayTransform(3840, 2160);
    CHECK(UI::Scaling::FontPointSize(FontRole::Normal, fourK) == 15);
    CHECK(UI::Scaling::FontPointSize(FontRole::Big, fourK) == 30);
    CHECK(UI::Scaling::FontPointSize(FontRole::Fixed, fourK) == 17);
}

TEST_CASE("every transform sizes native text by the one typography scale [ui][scaling]")
{
    for (const auto [width, height] : {std::pair{1024, 768}, std::pair{1280, 720}, std::pair{1920, 1080},
                                       std::pair{3840, 2160}})
    {
        const float typography = UI::Scaling::TypographyScale(width, height);
        CHECK(typography == doctest::Approx(UI::Scaling::PanelTransform(width, height).scaleX));
        for (const auto& transform :
             {UI::Scaling::PanelTransform(width, height), UI::Scaling::DockRightTransform(width, height),
              UI::Scaling::ScreenOverlayTransform(width, height), UI::Scaling::TypographyUnitsTransform(width, height)})
        {
            CHECK(transform.typographyScale == doctest::Approx(typography));
            CHECK(UI::Scaling::NativeTextPixelSize(FontRole::Normal, transform)
                  == doctest::Approx(UI::Scaling::NativeTextPixelSize(FontRole::Normal, width, height)));
        }
    }
}

TEST_CASE("anisotropy defaults to 8x and reads its ini key [config][render][mipmap]")
{
    CHECK(CfgDefaults::CfgDefaultAnisotropy == 8);

    // The key as config.ini spells it, read the way GameConfig::Load reads it.
    const std::filesystem::path file = std::filesystem::temp_directory_path() / "mu_anisotropy_test.ini";
    const auto readAnisotropy = [&file]()
    {
        return GameConfigValidation::ValidateAnisotropy(
            static_cast<int>(GetPrivateProfileIntW(CfgSections::CfgSectionRender, CfgKeys::CfgKeyAnisotropy,
                                                   CfgDefaults::CfgDefaultAnisotropy, file.wstring().c_str())));
    };

    {
        std::ofstream ini(file, std::ios::trunc);
        ini << "[Render]\nVSync=1\n";
    }
    CHECK(readAnisotropy() == 8);

    {
        std::ofstream ini(file, std::ios::trunc);
        ini << "[Render]\nAnisotropy=4\n";
    }
    CHECK(readAnisotropy() == 4);

    {
        std::ofstream ini(file, std::ios::trunc);
        ini << "[render]\nanisotropy=-3\n";
    }
    CHECK(readAnisotropy() == 1);
    std::filesystem::remove(file);

    auto& config = GameConfig::GetInstance();
    const int previousAnisotropy = config.GetAnisotropy();
    config.SetAnisotropy(0);
    CHECK(config.GetAnisotropy() == 1);
    // The upper bound is the GPU's and is applied by the renderer.
    config.SetAnisotropy(32);
    CHECK(config.GetAnisotropy() == 32);
    config.SetAnisotropy(previousAnisotropy);
}

TEST_CASE("the look preset reads Classic or Enhanced and defaults to CfgDefaultLook [config][render][look]")
{
    const LookPreset defaultLook = *GameConfigValidation::ParseLook(CfgDefaults::CfgDefaultLook);
    CHECK(defaultLook == LookPreset::Classic);
    CHECK(GameConfigValidation::ParseLook(L"Enhanced") == LookPreset::Enhanced);
    CHECK(GameConfigValidation::ParseLook(L" enhanced ") == LookPreset::Enhanced);
    CHECK(GameConfigValidation::ParseLook(L"CLASSIC") == LookPreset::Classic);
    CHECK_FALSE(GameConfigValidation::ParseLook(L"Custom").has_value());
    CHECK_FALSE(GameConfigValidation::ParseLook(L"").has_value());
    CHECK(std::wstring(GameConfigValidation::FormatLook(LookPreset::Enhanced)) == L"Enhanced");
    CHECK(GameConfigValidation::ParseLook(GameConfigValidation::FormatLook(LookPreset::Classic)) ==
          LookPreset::Classic);

    const std::filesystem::path file = std::filesystem::temp_directory_path() / "mu_look_preset_test.ini";
    const auto write = [&file](const char* text)
    {
        std::ofstream ini(file, std::ios::trunc);
        ini << text;
    };

    // A fresh configuration (no file, or no Look): the default.
    std::filesystem::remove(file);
    CHECK(ReadLookPreset(file) == defaultLook);
    write("[Render]\nVSync=1\n");
    CHECK(ReadLookPreset(file) == defaultLook);

    write("[Render]\nLook=Enhanced\n");
    CHECK(ReadLookPreset(file) == LookPreset::Enhanced);
    write("[Render]\nLook=Classic\n");
    CHECK(ReadLookPreset(file) == LookPreset::Classic);

    // An invalid value counts as the default.
    write("[Render]\nLook=Shiny\n");
    CHECK(ReadLookPreset(file) == defaultLook);
    std::filesystem::remove(file);
}

TEST_CASE("anti-aliasing and anisotropy changes keep the look preset [config][render][look]")
{
    auto& config = GameConfig::GetInstance();
    const LookPreset previousLook = config.GetLook();
    const int previousSamples = config.GetAntialiasing();
    const int previousAnisotropy = config.GetAnisotropy();
    config.SetLook(LookPreset::Enhanced);
    config.SetAntialiasing(8);
    config.SetAnisotropy(2);
    CHECK(config.GetLook() == LookPreset::Enhanced);
    config.SetLook(LookPreset::Classic);
    config.SetAntialiasing(0);
    CHECK(config.GetLook() == LookPreset::Classic);
    config.SetLook(previousLook);
    config.SetAntialiasing(previousSamples);
    config.SetAnisotropy(previousAnisotropy);
}


TEST_CASE("each Enhanced feature switch loads and saves through its own config.ini key [config][render][look]")
{
    struct Switch
    {
        std::string key;
        bool (GameConfig::*get)() const;
        void (GameConfig::*set)(bool);
        // Without its key: the graphics switches are on, Enhanced Movement is off (the player turns it on).
        bool byDefault;
    };
    const std::array<Switch, 8> switches{{
        {"EnhancedLighting", &GameConfig::GetEnhancedLighting, &GameConfig::SetEnhancedLighting, true},
        {"DynamicLights", &GameConfig::GetDynamicLights, &GameConfig::SetDynamicLights, true},
        {"LightMood", &GameConfig::GetLightMood, &GameConfig::SetLightMood, true},
        {"PostProcessing", &GameConfig::GetPostProcessing, &GameConfig::SetPostProcessing, true},
        {"EnhancedMovement", &GameConfig::GetEnhancedMovement, &GameConfig::SetEnhancedMovement, false},
        {"Sunlight", &GameConfig::GetSunlight, &GameConfig::SetSunlight, true},
        {"Bloom", &GameConfig::GetBloom, &GameConfig::SetBloom, true},
        {"AmbientOcclusion", &GameConfig::GetAmbientOcclusion, &GameConfig::SetAmbientOcclusion, true},
    }};
    const UserConfigFile file;
    GameConfig& config = GameConfig::GetInstance();

    // Without the keys every switch has its default.
    file.Write("[Render]\nVSync=1\n");
    config.Load();
    for (const Switch& each : switches)
    {
        CAPTURE(each.key);
        CHECK((config.*each.get)() == each.byDefault);
    }

    for (const Switch& off : switches)
    {
        CAPTURE(off.key);
        // Loading: the key the file sets to 0 turns off its switch and no other (the others set to 1).
        std::string ini = "[Render]\n";
        for (const Switch& each : switches)
        {
            ini += each.key + (&each == &off ? "=0\n" : "=1\n");
        }
        file.Write(ini);
        config.Load();
        for (const Switch& each : switches)
        {
            CAPTURE(each.key);
            CHECK((config.*each.get)() == (&each != &off));
        }

        // Saving: every switch flips, so each setter must move its own member, and each switch
        // writes its new value under its own key.
        for (const Switch& each : switches)
        {
            (config.*each.set)(&each == &off);
        }
        config.Save();
        for (const Switch& each : switches)
        {
            CAPTURE(each.key);
            CHECK(file.ReadRender(each.key) == (&each == &off ? 1 : 0));
        }
    }
}

TEST_CASE("a new player's config.ini starts with Enhanced Movement off [config][render][movement]")
{
    // The client copies the template into the player's folder on the first start.
    std::ifstream ini(std::filesystem::path(MU_BIN_DIR) / "config.ini.template");
    REQUIRE(ini.is_open());
    std::string section;
    std::string value;
    for (std::string line; std::getline(ini, line);)
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (!line.empty() && line.front() == '[')
        {
            section = line;
        }
        else if (section == "[Render]" && line.rfind("EnhancedMovement=", 0) == 0)
        {
            value = line.substr(std::string("EnhancedMovement=").size());
        }
    }
    CHECK(value == "0");
    CHECK_FALSE(CfgDefaults::CfgDefaultEnhancedMovement);
}

TEST_CASE(
    "anti-aliasing defaults to CfgDefaultAntialiasing and keeps only off, 2, 4 and 8 [config][render][antialiasing]")
{
    CHECK(CfgDefaults::CfgDefaultAntialiasing == 4);

    // The key as config.ini spells it, read the way GameConfig::Load reads it.
    const std::filesystem::path file = std::filesystem::temp_directory_path() / "mu_antialiasing_test.ini";
    const auto readAntialiasing = [&file]()
    {
        return GameConfigValidation::ValidateAntialiasing(
            static_cast<int>(GetPrivateProfileIntW(CfgSections::CfgSectionRender, CfgKeys::CfgKeyAntialiasing,
                                                   CfgDefaults::CfgDefaultAntialiasing, file.wstring().c_str())));
    };

    {
        std::ofstream ini(file, std::ios::trunc);
        ini << "[Render]\nVSync=1\n";
    }
    CHECK(readAntialiasing() == CfgDefaults::CfgDefaultAntialiasing);

    {
        std::ofstream ini(file, std::ios::trunc);
        ini << "[Render]\nAntialiasing=2\n";
    }
    CHECK(readAntialiasing() == 2);

    {
        std::ofstream ini(file, std::ios::trunc);
        ini << "[Render]\nAntialiasing=0\n";
    }
    CHECK(readAntialiasing() == 0);

    {
        std::ofstream ini(file, std::ios::trunc);
        ini << "[render]\nantialiasing=16\n";
    }
    CHECK(readAntialiasing() == 8);
    std::filesystem::remove(file);

    CHECK(GameConfigValidation::ValidateAntialiasing(-1) == 0);
    CHECK(GameConfigValidation::ValidateAntialiasing(1) == 0);
    CHECK(GameConfigValidation::ValidateAntialiasing(3) == 2);
    CHECK(GameConfigValidation::ValidateAntialiasing(7) == 4);

    auto& config = GameConfig::GetInstance();
    const int previous = config.GetAntialiasing();
    config.SetAntialiasing(8);
    CHECK(config.GetAntialiasing() == 8);
    config.SetAntialiasing(5);
    CHECK(config.GetAntialiasing() == 4);
    config.SetAntialiasing(0);
    CHECK(config.GetAntialiasing() == 0);
    config.SetAntialiasing(previous);
}

TEST_CASE(
    "the Enhanced preset switches on all five features and anti-aliasing at full mood strength [config][render][look]")
{
    const Render::Look::LookFeatures enhanced = Render::Look::PresetFeatures(LookPreset::Enhanced);
    CHECK(enhanced.textureFiltering);
    CHECK(enhanced.enhancedLighting);
    CHECK(enhanced.dynamicLights);
    CHECK(enhanced.sunlight);
    CHECK(enhanced.lightMood);
    CHECK(enhanced.postProcessing);
    CHECK(enhanced.lightMoodStrength == 100);
    CHECK(enhanced.antialiasing);

    const Render::Look::LookFeatures classic = Render::Look::PresetFeatures(LookPreset::Classic);
    CHECK_FALSE(classic.textureFiltering);
    CHECK_FALSE(classic.enhancedLighting);
    CHECK_FALSE(classic.dynamicLights);
    CHECK_FALSE(classic.sunlight);
    CHECK_FALSE(classic.lightMood);
    CHECK_FALSE(classic.postProcessing);
    CHECK_FALSE(classic.antialiasing);
}

namespace
{
// The [Window] value of `key` in the config.ini GameConfig uses, empty when the key is missing.
std::wstring ReadWindowKey(const wchar_t* key)
{
    std::array<wchar_t, 64> buffer{};
    GetPrivateProfileStringW(CfgSections::CfgSectionWindow, key, L"", buffer.data(), static_cast<DWORD>(buffer.size()),
                             GameConfig::GetInstance().GetConfigPath().wstring().c_str());
    return buffer.data();
}

std::string ReadText(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    REQUIRE_MESSAGE(stream.good(), file.generic_string());
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}
} // namespace

TEST_CASE("the window mode reads Windowed, Borderless or Fullscreen in any case [config][window]")
{
    using GameConfigValidation::FormatWindowMode;
    using GameConfigValidation::ParseWindowMode;

    CHECK(ParseWindowMode(L"Windowed") == WindowMode::Windowed);
    CHECK(ParseWindowMode(L" borderless ") == WindowMode::Borderless);
    CHECK(ParseWindowMode(L"FULLSCREEN") == WindowMode::Fullscreen);
    CHECK_FALSE(ParseWindowMode(L"").has_value());
    CHECK_FALSE(ParseWindowMode(L"1").has_value());
    CHECK_FALSE(ParseWindowMode(L"Exclusive").has_value());
    for (const WindowMode mode : {WindowMode::Windowed, WindowMode::Borderless, WindowMode::Fullscreen})
    {
        CHECK(ParseWindowMode(FormatWindowMode(mode)) == mode);
    }
}

TEST_CASE("an older config.ini's Windowed key picks the window mode when Mode is missing [config][window]")
{
    using GameConfigValidation::ResolveWindowMode;

    // Mode wins whenever it is valid.
    CHECK(ResolveWindowMode(L"Borderless", true) == WindowMode::Borderless);
    CHECK(ResolveWindowMode(L"Windowed", false) == WindowMode::Windowed);
    // Without it, Windowed=1 is a window and Windowed=0 the monitor's mode, as older clients did.
    CHECK(ResolveWindowMode(L"", true) == WindowMode::Windowed);
    CHECK(ResolveWindowMode(L"", false) == WindowMode::Fullscreen);
    CHECK(ResolveWindowMode(L"Exclusive", false) == WindowMode::Fullscreen);
    // Neither key: the default.
    CHECK(ResolveWindowMode(L"", std::nullopt) ==
          *GameConfigValidation::ParseWindowMode(CfgDefaults::CfgDefaultWindowMode));
    CHECK(ResolveWindowMode(L"", std::nullopt) == WindowMode::Windowed);
}

TEST_CASE("the window mode loads and saves through [Window] Mode and retires Windowed [config][window]")
{
    const UserConfigFile file;
    GameConfig& config = GameConfig::GetInstance();

    file.Write("[Window]\nWidth=1280\nHeight=720\n");
    config.Load();
    CHECK(config.GetWindowMode() == WindowMode::Windowed);

    // An older client's config.ini keeps its choice, and saving moves it to Mode.
    for (const auto& [legacy, expected] :
         {std::pair{"0", WindowMode::Fullscreen}, std::pair{"1", WindowMode::Windowed}})
    {
        CAPTURE(legacy);
        file.Write(std::string("[Window]\nWidth=1280\nHeight=720\nWindowed=") + legacy + "\n");
        config.Load();
        CHECK(config.GetWindowMode() == expected);
        // Loading alone leaves the file as it is, so the choice survives until Mode is written.
        CHECK(ReadWindowKey(CfgKeys::CfgKeyWindowed) == std::wstring(legacy, legacy + 1));
        config.Save();
        CHECK(ReadWindowKey(CfgKeys::CfgKeyWindowMode) == GameConfigValidation::FormatWindowMode(expected));
        CHECK(ReadWindowKey(CfgKeys::CfgKeyWindowed).empty());
        config.Load();
        CHECK(config.GetWindowMode() == expected);
    }

    // Mode wins over a leftover Windowed key.
    file.Write("[Window]\nMode=Borderless\nWindowed=1\n");
    config.Load();
    CHECK(config.GetWindowMode() == WindowMode::Borderless);

    // Every mode survives a save and a restart, and leaves the resolution alone.
    for (const WindowMode mode : {WindowMode::Windowed, WindowMode::Borderless, WindowMode::Fullscreen})
    {
        CAPTURE(GameConfigValidation::FormatWindowMode(mode));
        config.SetWindowSize(1600, 900);
        config.SetWindowMode(mode);
        config.Save();
        config.SetWindowMode(mode == WindowMode::Windowed ? WindowMode::Fullscreen : WindowMode::Windowed);
        config.Load();
        CHECK(config.GetWindowMode() == mode);
        CHECK(config.GetWindowWidth() == 1600);
        CHECK(config.GetWindowHeight() == 900);
    }
}

TEST_CASE("a new player's config.ini starts windowed through [Window] Mode [config][window]")
{
    const std::string ini = ReadText(std::filesystem::path(MU_BIN_DIR) / "config.ini.template");
    CHECK(ini.find("\nMode=Windowed") != std::string::npos);
    CHECK(ini.find("\nWindowed=") == std::string::npos);
}

TEST_CASE("the display mode row offers windowed, borderless and fullscreen [ui][options][window]")
{
    const auto& choices = UI::Options::WindowModeChoices();
    REQUIRE(choices.size() == 3);
    CHECK(choices[0] == WindowMode::Windowed);
    CHECK(choices[1] == WindowMode::Borderless);
    CHECK(choices[2] == WindowMode::Fullscreen);
    for (size_t i = 0; i < choices.size(); ++i)
    {
        CHECK(UI::Options::FindWindowModeIndex(choices[i]) == static_cast<int>(i));
    }

    // Borderless runs at the desktop's resolution; the other modes use the chosen one.
    CHECK(UI::Options::ResolutionChoosable(WindowMode::Windowed));
    CHECK_FALSE(UI::Options::ResolutionChoosable(WindowMode::Borderless));
    CHECK(UI::Options::ResolutionChoosable(WindowMode::Fullscreen));
}

TEST_CASE("both option window themes show the display mode row and lock the resolution [ui][options][window]")
{
    const std::filesystem::path rmlDir = std::filesystem::path(MU_BIN_DIR) / "Data/Interface/RmlUi";
    for (const char* theme : {"option_window.rml", "themes/modern/option_window.rml"})
    {
        CAPTURE(theme);
        const std::string markup = ReadText(rmlDir / theme);
        for (const char* required :
             {"{{window_mode_row_label}}", "{{window_mode_value_label}}", "data-for=\"label : window_mode_labels\"",
              "it_index == window_mode_index", "option_toggle_dropdown(11)", "option_dropdown_option_click(11, it_index)",
              "window_mode_tooltip", "data-class-locked=\"resolution_locked\""})
        {
            CAPTURE(required);
            CHECK(markup.find(required) != std::string::npos);
        }
        CHECK(markup.find("windowed_mode") == std::string::npos);
    }
}

TEST_CASE("a document hint starts a new line at each line break [ui][hints][window]")
{
    using UI::RmlBridge::DocumentHints::HintLines;
    CHECK(HintLines("One line") == std::vector<Rml::String>{"One line"});
    CHECK(HintLines("First\nSecond\nThird") == std::vector<Rml::String>{"First", "Second", "Third"});
    CHECK(HintLines("Trailing\n") == std::vector<Rml::String>{"Trailing", ""});
    CHECK(HintLines("") == std::vector<Rml::String>{""});
}
