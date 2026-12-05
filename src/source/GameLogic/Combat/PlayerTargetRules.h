#pragma once

class CHARACTER;

// A place for servers with player-versus-player events of their own (an arena, a team match) to make another player a
// target without Ctrl, the way the Chaos Castle does, without editing CheckAttack.
namespace GameLogic::Combat
{
// Asked for the player under the cursor (never the hero, never a dead one) before the Ctrl and outlaw checks. Return
// true to make it a target: the hero attacks it on a click and with skills, as a monster. Called every frame while
// the cursor is on a player: it must be cheap.
using PlayerTargetRule = bool (*)(const CHARACTER& target);

// Rules are asked in the order they were added; the first true wins. Returns the number to remove it with.
int AddPlayerTargetRule(PlayerTargetRule rule);
void RemovePlayerTargetRule(int id);

bool IsPlayerTargetByRule(const CHARACTER& target);
} // namespace GameLogic::Combat
