#include "stdafx.h"
#include "doctest.h"

#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/CameraData/PlayerZoom.h"
#include "Data/GameData/ItemData/ItemDataIssue.h"

#include <filesystem>
#include <string>
#include <vector>

namespace
{
using namespace Data::CameraData;
using Data::Items::HasFatal;
using Data::Items::ItemDataIssue;

PlayerZoom Read(const std::string& text, std::vector<ItemDataIssue>& issues)
{
    PlayerZoom zoom;
    ReadPlayerZoomJson(text, "test", zoom, issues);
    return zoom;
}
} // namespace

TEST_CASE("The shipped camera zoom is the built-in ladder and is saved unchanged [player_zoom]")
{
    const auto text = Data::ReadTextFile(std::filesystem::path(MU_TEST_DATA_DIR) / "Camera" / "PlayerZoom.json");
    REQUIRE(text);
    std::vector<ItemDataIssue> issues;
    const PlayerZoom zoom = Read(*text, issues);
    CHECK(issues.empty());
    CHECK(zoom == PlayerZoom{});
    CHECK(WritePlayerZoomJson(zoom) == *text);
}

TEST_CASE("A longer ladder with the wheel on Ctrl is read as written [player_zoom]")
{
    PlayerZoom written;
    written.levels[7] = {2000, 1.5};
    written.scaleSceneWithZoom = true;
    written.wheelNeedsCtrl = true;
    written.lockedAtStart = false;

    std::vector<ItemDataIssue> issues;
    CHECK(Read(WritePlayerZoomJson(written), issues) == written);
    CHECK(issues.empty());
}

TEST_CASE("A wrong camera zoom file is refused and changes nothing [player_zoom]")
{
    PlayerZoom shorter;
    shorter.levels[7] = {1000, 1.0}; // not larger than the rung before
    for (const std::string& text :
         {WritePlayerZoomJson(shorter), std::string(R"({"formatVersion": 1, "levels": []})"), std::string("not json")})
    {
        CAPTURE(text);
        std::vector<ItemDataIssue> issues;
        CHECK(Read(text, issues) == PlayerZoom{});
        CHECK(HasFatal(issues));
    }
}
