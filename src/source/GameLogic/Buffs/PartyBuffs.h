#pragma once

class OBJECT;

// The Rage Fighter's party buffs that come in a base and a master skill version, each version a
// buff of its own: the server sends the one the caster cast, never both. Whatever looks for the buff (its light, the
// MU Helper's recast, the character window) asks for any of them. The versions are the tiers of a family in
// Buffs.json: increaseHealth (130, 155) and increaseBlock (131, 153, 154).
namespace GameLogic::Buffs
{
// Whether the buff of that number is a version of Increase Health.
bool IsIncreaseHealth(int buffNumber);

// Whether the buff of that number is a version of Increase Block.
bool IsIncreaseBlock(int buffNumber);

// Whether the object has a version of Increase Health.
bool HasIncreaseHealth(const OBJECT* object);

// Whether the object has a version of Increase Block.
bool HasIncreaseBlock(const OBJECT* object);
} // namespace GameLogic::Buffs
