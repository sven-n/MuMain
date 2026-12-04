#include "stdafx.h"
#include "Engine/Object/Movement/WasdWalk.h"

#include "Camera/CameraState.h"
#include "Core/Input/KeyState.h"
#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/Movement/FrameTime.h"
#include "Engine/Object/PlayerActionState.h"
#include "Engine/Object/WasdMovement.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Scenes/SceneCore.h"
#include "UI/Core/WindowSystem.h"

#include <algorithm>
#include <cmath>

extern int TargetX;
extern int TargetY;
extern int g_iFollowCharacter;
extern bool InputEnable;
extern EGameScene SceneFlag;
extern CameraState g_Camera;

namespace Engine::Characters
{
namespace
{
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
constexpr float kOctantRad = 3.14159265358979323846f / 4.0f;
constexpr int kMaxLookaheadTiles = 6;
constexpr int kReissueRemainingTiles = 2;
constexpr float kSameDirCooldownSec = 0.14f;
constexpr float kTurnCooldownSec = 0.06f;

bool s_wasdWalking = false;
int s_wasdStepX = 0;
int s_wasdStepY = 0;
float s_wasdCooldownSec = 0.0f;

bool IsTileWalkable(int x, int y)
{
    if (x < 0 || x >= TERRAIN_SIZE || y < 0 || y >= TERRAIN_SIZE)
        return false;

    const WORD attr = TerrainWall[TERRAIN_INDEX(x, y)];
    if ((attr & (TW_NOMOVE | TW_NOGROUND)) != 0)
        return false;

    // Outside safe zones, occupied tiles block movement just like PathFinding2.
    if ((attr & TW_SAFEZONE) == 0 && (attr & TW_CHARACTER) != 0)
        return false;

    return true;
}

int CountWalkableRun(int startX, int startY, int stepX, int stepY)
{
    int steps = 0;
    for (int i = 1; i <= kMaxLookaheadTiles; ++i)
    {
        const int nx = startX + stepX * i;
        const int ny = startY + stepY * i;
        if (!IsTileWalkable(nx, ny))
            break;

        // Avoid cutting across blocked diagonal corners.
        if (stepX != 0 && stepY != 0)
        {
            const int prevX = startX + stepX * (i - 1);
            const int prevY = startY + stepY * (i - 1);
            if (!IsTileWalkable(prevX + stepX, prevY) && !IsTileWalkable(prevX, prevY + stepY))
                break;
        }
        steps = i;
    }
    return steps;
}

bool CanHeroWalkByKeyboard(const CHARACTER* c, const OBJECT* o)
{
    if (c == nullptr || o == nullptr || !o->Live || c->Dead > 0)
        return false;

    if (o->Teleport == TELEPORT_BEGIN || o->Teleport == TELEPORT || o->Alpha < 0.7f)
        return false;

    if (g_isCharacterBuff(const_cast<OBJECT*>(o), eDeBuff_Stun) ||
        g_isCharacterBuff(const_cast<OBJECT*>(o), eDeBuff_Sleep) ||
        g_isCharacterBuff(const_cast<OBJECT*>(o), eDeBuff_Harden) ||
        g_isCharacterBuff(const_cast<OBJECT*>(o), eDeBuff_CursedTempleRestraint))
    {
        return false;
    }

    const bool isAllowedAction =
        (o->CurrentAction != PLAYER_SHOCK && !Engine::Object::IsAttackAction(o->CurrentAction) &&
         (o->CurrentAction < PLAYER_SKILL_SLEEP || o->CurrentAction > PLAYER_SKILL_LIGHTNING_SHOCK) &&
         o->CurrentAction != PLAYER_RECOVER_SKILL &&
         (o->CurrentAction < PLAYER_SKILL_THRUST || o->CurrentAction > PLAYER_SKILL_HP_UP_OURFORCES)) ||
        (o->CurrentAction >= PLAYER_STOP_TWO_HAND_SWORD_TWO && o->CurrentAction <= PLAYER_RUN_TWO_HAND_SWORD_TWO) ||
        (o->CurrentAction >= PLAYER_DARKLORD_STAND && o->CurrentAction <= PLAYER_RUN_RIDE_HORSE) ||
        (o->CurrentAction >= PLAYER_FENRIR_RUN && o->CurrentAction <= PLAYER_FENRIR_WALK_ONE_LEFT) ||
        (o->CurrentAction >= PLAYER_RAGE_FENRIR_WALK && o->CurrentAction <= PLAYER_RAGE_FENRIR_STAND_ONE_LEFT);

    return isAllowedAction;
}

void StopWasdWalk(CHARACTER* c)
{
    if (!s_wasdWalking)
        return;

    s_wasdWalking = false;
    s_wasdStepX = 0;
    s_wasdStepY = 0;
    s_wasdCooldownSec = 0.0f;

    if (c != nullptr && c->Object.Live && c->Dead == 0)
    {
        LetHeroStop(c, TRUE);
        SetPlayerStop(c);
    }
}
} // namespace

void ComputeWasdTileStep(int forward, int strafe, float cameraYawDeg, int& outStepX, int& outStepY)
{
    if (forward == 0 && strafe == 0)
    {
        outStepX = 0;
        outStepY = 0;
        return;
    }

    const float yawRad = cameraYawDeg * kDegToRad;
    const float sinYaw = std::sin(yawRad);
    const float cosYaw = std::cos(yawRad);

    const float worldX = static_cast<float>(forward) * sinYaw + static_cast<float>(strafe) * cosYaw;
    const float worldY = static_cast<float>(forward) * cosYaw - static_cast<float>(strafe) * sinYaw;

    const float angle = std::atan2(worldY, worldX);
    const float snapped = std::round(angle / kOctantRad) * kOctantRad;
    outStepX = static_cast<int>(std::lround(std::cos(snapped)));
    outStepY = static_cast<int>(std::lround(std::sin(snapped)));
}

bool WasdLetterHotkeyAllowedNow()
{
    return WasdLetterHotkeyAllowed(WasdMovementEnabled(), Core::Input::IsKeyDown(VK_SHIFT));
}

void ResetWasdWalk()
{
    s_wasdWalking = false;
    s_wasdStepX = 0;
    s_wasdStepY = 0;
    s_wasdCooldownSec = 0.0f;
}

bool UpdateWasdWalk(CHARACTER* c, OBJECT* o)
{
    s_wasdCooldownSec = std::max(0.0f, s_wasdCooldownSec - FrameSeconds());

    if (SceneFlag != MAIN_SCENE || !WasdMovementEnabled())
    {
        StopWasdWalk(c);
        return false;
    }

    const bool textInputActive = InputEnable || RmlUiRuntime::Instance().IsTextInputActive() ||
                                 (g_pNewUISystem && g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_CHATINPUTBOX));

    // Shift + W/A/S/D runs the letter's hotkey (master tree, item slot, ...) instead of walking.
    const bool modifierHeld = Core::Input::IsKeyDown(VK_CONTROL) || Core::Input::IsKeyDown(VK_MENU) ||
                              Core::Input::IsKeyDown(VK_SHIFT);

    if (textInputActive || modifierHeld)
    {
        StopWasdWalk(c);
        return false;
    }

    int forward = 0;
    int strafe = 0;
    if (Core::Input::IsKeyDown('W'))
        forward += 1;
    if (Core::Input::IsKeyDown('S'))
        forward -= 1;
    if (Core::Input::IsKeyDown('D'))
        strafe += 1;
    if (Core::Input::IsKeyDown('A'))
        strafe -= 1;

    if (forward == 0 && strafe == 0)
    {
        StopWasdWalk(c);
        return false;
    }

    // A window that forbids moving (an NPC reply can open one mid-walk) also ends the route
    // already queued: MoveHero would walk it to the end, and releasing the key would not stop it.
    if (g_pNewUISystem && g_pNewUISystem->IsImpossibleSendMoveInterface())
    {
        StopWasdWalk(c);
        return false;
    }

    if (!CanHeroWalkByKeyboard(c, o))
    {
        s_wasdWalking = false;
        s_wasdStepX = 0;
        s_wasdStepY = 0;
        return false;
    }

    int stepX = 0;
    int stepY = 0;
    ComputeWasdTileStep(forward, strafe, g_Camera.Angle[2], stepX, stepY);

    const int curX = static_cast<int>(c->PositionX);
    const int curY = static_cast<int>(c->PositionY);

    int steps = CountWalkableRun(curX, curY, stepX, stepY);

    // Slide along walls when pressing a diagonal into an obstacle.
    if (steps == 0 && stepX != 0 && stepY != 0)
    {
        const int slideX = CountWalkableRun(curX, curY, stepX, 0);
        const int slideY = CountWalkableRun(curX, curY, 0, stepY);
        if (slideX >= slideY && slideX > 0)
        {
            stepY = 0;
            steps = slideX;
        }
        else if (slideY > 0)
        {
            stepX = 0;
            steps = slideY;
        }
    }

    if (steps == 0)
    {
        StopWasdWalk(c);
        return true;
    }

    const bool turned = (stepX != s_wasdStepX || stepY != s_wasdStepY);
    const int remainingSteps = c->Movement ? (c->Path.PathNum - c->Path.CurrentPath) : 0;
    const bool needNewPath = !c->Movement || turned || remainingSteps <= kReissueRemainingTiles;

    if (!needNewPath)
        return true;

    if (s_wasdCooldownSec > 0.0f && (!turned || s_wasdCooldownSec > kTurnCooldownSec))
        return true;

    const int targetTileX = std::clamp(curX + stepX * steps, 0, TERRAIN_SIZE - 1);
    const int targetTileY = std::clamp(curY + stepY * steps, 0, TERRAIN_SIZE - 1);

    if (targetTileX == curX && targetTileY == curY)
        return true;

    TargetX = targetTileX;
    TargetY = targetTileY;

    if (PathFinding2(c->PositionX, c->PositionY, TargetX, TargetY, &c->Path))
    {
        c->MovementType = MOVEMENT_MOVE;
        g_iFollowCharacter = -1;
        SendMove(c, o);
        s_wasdWalking = true;
        s_wasdStepX = stepX;
        s_wasdStepY = stepY;
        s_wasdCooldownSec = turned ? kTurnCooldownSec : kSameDirCooldownSec;
    }

    return true;
}
} // namespace Engine::Characters
