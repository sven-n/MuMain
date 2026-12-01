#pragma once

#include <string>

namespace Data::CameraData
{
// Reads Data/Camera/PlayerZoom.json into CurrentPlayerZoom(). False, with the problems in `errorMessage`, when the
// file can't be read or is wrong.
bool LoadPlayerZoom(std::string& errorMessage);
} // namespace Data::CameraData
