#pragma once

// A place for a layer to take over the follow camera's view for a while (a server's own event watched from above, a
// view of its own), without editing DefaultCamera. The game places the camera first; a layer that takes the frame
// moves it from there. Without a layer, or when none takes the frame, nothing changes.
namespace Camera
{
// The follow camera's view for this frame, as the game placed it. Units and angles as in CameraState (Angle[0] is the
// tilt from looking straight down, negative; Angle[2] the turn around the vertical).
struct FollowCameraView
{
    float Position[3];
    float Angle[3];
    // How far the scene is drawn. A layer that pulls the camera back may raise it: culling and fog follow.
    float FarPlane;
};

// Returns true when the layer took this frame (and changed the view), false to leave it to the next layer.
using FollowCameraLayer = bool (*)(FollowCameraView& view);

// Layers are asked in the order they were added; the first that takes the frame wins. Returns the number to remove
// it with.
int AddFollowCameraLayer(FollowCameraLayer layer);
void RemoveFollowCameraLayer(int id);

// Asks the layers; true when one took the frame.
bool ApplyFollowCameraLayers(FollowCameraView& view);
} // namespace Camera
