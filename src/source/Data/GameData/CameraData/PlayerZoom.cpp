#include "stdafx.h"

#include "PlayerZoom.h"

#include "Data/GameData/ItemData/ItemJsonCommon.h"

#include <cmath>

namespace Data::CameraData
{
namespace
{
using Items::ItemDataIssue;
using Items::ItemDataIssueSeverity;
using Items::Json::OrderedJson;

constexpr const char* LevelsKey = "levels";
constexpr const char* DistanceKey = "distance";
constexpr const char* ViewScaleKey = "viewScale";
constexpr const char* ScaleSceneKey = "scaleSceneWithZoom";
constexpr const char* WheelNeedsCtrlKey = "wheelNeedsCtrl";
constexpr const char* LockedAtStartKey = "lockedAtStart";

PlayerZoom g_playerZoom;

void AddFatal(std::vector<ItemDataIssue>& issues, const std::string& source, const std::string& field,
              const std::string& message)
{
    Items::Json::AddFileIssue(issues, source, ItemDataIssue::NoItem, field, message);
}

bool ReadPositive(const OrderedJson& level, const char* key, double& value)
{
    const auto found = level.find(key);
    if (found == level.end() || !found->is_number())
    {
        return false;
    }
    value = found->get<double>();
    return std::isfinite(value) && value > 0.0;
}

bool ReadLevels(const OrderedJson& root, const std::string& source, PlayerZoom& zoom,
                std::vector<ItemDataIssue>& issues)
{
    const auto levels = root.find(LevelsKey);
    if (levels == root.end() || !levels->is_array() || levels->size() != zoom.levels.size())
    {
        AddFatal(issues, source, LevelsKey, "must be a list of " + std::to_string(ZoomLevelCount) + " levels");
        return false;
    }
    bool valid = true;
    for (size_t i = 0; i < zoom.levels.size(); ++i)
    {
        const OrderedJson& json = (*levels)[i];
        ZoomLevel& level = zoom.levels[i];
        const std::string field = std::string(LevelsKey) + "[" + std::to_string(i) + "]";
        if (!json.is_object() || !ReadPositive(json, DistanceKey, level.distance) ||
            !ReadPositive(json, ViewScaleKey, level.viewScale))
        {
            AddFatal(issues, source, field, "needs a distance and a viewScale above 0");
            valid = false;
        }
        else if (i > 0 && level.distance <= zoom.levels[i - 1].distance)
        {
            AddFatal(issues, source, field, "the distance must be larger than the one of the level before");
            valid = false;
        }
    }
    return valid;
}

bool ReadFlag(const OrderedJson& root, const char* key, const std::string& source, bool& value,
              std::vector<ItemDataIssue>& issues)
{
    const auto found = root.find(key);
    if (found == root.end())
    {
        return true;
    }
    if (!found->is_boolean())
    {
        AddFatal(issues, source, key, "must be true or false");
        return false;
    }
    value = found->get<bool>();
    return true;
}
} // namespace

void ReadPlayerZoomJson(std::string_view text, const std::string& source, PlayerZoom& zoom,
                        std::vector<ItemDataIssue>& issues)
{
    OrderedJson root;
    if (!Items::Json::ReadFileVersion(text, source, PlayerZoomFormatVersion, root, issues))
    {
        return;
    }

    PlayerZoom read;
    bool valid = ReadLevels(root, source, read, issues);
    valid = ReadFlag(root, ScaleSceneKey, source, read.scaleSceneWithZoom, issues) && valid;
    valid = ReadFlag(root, WheelNeedsCtrlKey, source, read.wheelNeedsCtrl, issues) && valid;
    valid = ReadFlag(root, LockedAtStartKey, source, read.lockedAtStart, issues) && valid;
    for (const auto& [key, value] : root.items())
    {
        if (key != Items::Json::Keys::FormatVersion && key != LevelsKey && key != ScaleSceneKey &&
            key != WheelNeedsCtrlKey && key != LockedAtStartKey)
        {
            issues.push_back({ItemDataIssueSeverity::Warning, source, ItemDataIssue::NoItem, ItemDataIssue::NoItem, key,
                              "unknown field, ignored"});
        }
    }
    if (valid)
    {
        zoom = read;
    }
}

std::string WritePlayerZoomJson(const PlayerZoom& zoom)
{
    const PlayerZoom defaults;
    OrderedJson root;
    root[Items::Json::Keys::FormatVersion] = PlayerZoomFormatVersion;
    if (zoom.scaleSceneWithZoom != defaults.scaleSceneWithZoom)
    {
        root[ScaleSceneKey] = zoom.scaleSceneWithZoom;
    }
    if (zoom.wheelNeedsCtrl != defaults.wheelNeedsCtrl)
    {
        root[WheelNeedsCtrlKey] = zoom.wheelNeedsCtrl;
    }
    if (zoom.lockedAtStart != defaults.lockedAtStart)
    {
        root[LockedAtStartKey] = zoom.lockedAtStart;
    }
    OrderedJson levels = OrderedJson::array();
    for (const ZoomLevel& level : zoom.levels)
    {
        OrderedJson json;
        json[DistanceKey] = level.distance;
        json[ViewScaleKey] = level.viewScale;
        levels.push_back(std::move(json));
    }
    root[LevelsKey] = std::move(levels);
    return root.dump(Items::Json::Indent) + "\n";
}

const PlayerZoom& CurrentPlayerZoom()
{
    return g_playerZoom;
}

void SetPlayerZoom(const PlayerZoom& zoom)
{
    g_playerZoom = zoom;
}
} // namespace Data::CameraData
