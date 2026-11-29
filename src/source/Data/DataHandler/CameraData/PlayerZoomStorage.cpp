#include "stdafx.h"

#include "PlayerZoomStorage.h"

#include "Data/DataHandler/DataIssueReport.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/CameraData/PlayerZoom.h"

namespace Data::CameraData
{
bool LoadPlayerZoom(std::string& errorMessage)
{
    const std::filesystem::path file = PlayerZoomFile;
    const std::string source = file.generic_string();
    std::vector<Items::ItemDataIssue> issues;
    PlayerZoom zoom;
    if (const std::optional<std::string> text = ReadTextFile(file))
    {
        ReadPlayerZoomJson(*text, source, zoom, issues);
    }
    else
    {
        issues.push_back({Items::ItemDataIssueSeverity::Fatal, source, Items::ItemDataIssue::NoItem,
                          Items::ItemDataIssue::NoItem, "", "could not be read"});
    }
    LogDataIssues("PlayerZoom", issues);
    if (Items::HasFatal(issues))
    {
        errorMessage = DescribeFatalIssues("camera zoom", file, issues);
        return false;
    }
    SetPlayerZoom(zoom);
    return true;
}
} // namespace Data::CameraData
