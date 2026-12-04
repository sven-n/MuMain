#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

// The player's camera zoom (Data/Camera/PlayerZoom.json, docs/camera-data.md): the rungs of the zoom ladder and how
// the wheel moves along it. The values here are the ones of the shipped file; the game reads the file at start-up.
namespace Data::CameraData
{
struct ZoomLevel
{
    double distance = 0.0;  // from the hero, in world units
    double viewScale = 1.0; // of the far plane at this rung

    bool operator==(const ZoomLevel&) const = default;
};

// The ladder always has this many rungs: the camera keeps the rung's number.
constexpr int ZoomLevelCount = 8;

struct PlayerZoom
{
    std::array<ZoomLevel, ZoomLevelCount> levels{
        {{1000, 1.0}, {1100, 1.0}, {1200, 1.0}, {1300, 1.0}, {1400, 1.04}, {1500, 1.08}, {1600, 1.23}, {1700, 1.33}}};
    // In the main scene, the object and terrain culling and the fog follow the rung's viewScale too, not only the far
    // plane: a ladder that pulls the camera further back needs it to keep ground up to the screen edge.
    bool scaleSceneWithZoom = false;
    // The wheel zooms only while Ctrl is held.
    bool wheelNeedsCtrl = false;
    // The zoom starts locked; F10 toggles it.
    bool lockedAtStart = true;

    bool operator==(const PlayerZoom&) const = default;
};

constexpr int PlayerZoomFormatVersion = 1;

// The file, relative to the client folder.
constexpr const char* PlayerZoomFile = "Data/Camera/PlayerZoom.json";

// Reads the file's text into `zoom`, which stays as it was when an issue is fatal.
void ReadPlayerZoomJson(std::string_view text, const std::string& source, PlayerZoom& zoom,
                        std::vector<Items::ItemDataIssue>& issues);

// The text of the file with these settings; flags with their default value are left out.
std::string WritePlayerZoomJson(const PlayerZoom& zoom);

// The settings in use.
const PlayerZoom& CurrentPlayerZoom();
void SetPlayerZoom(const PlayerZoom& zoom);
} // namespace Data::CameraData
