#pragma once

class CHARACTER;

namespace GameLogic::Combat
{
// Plays a Summoner curse cast (Sleep, Blind, Thorns, Berserker, Weakness, Innovation) on `character`: the cast
// action for the mount it rides, with `skill` stored as the skill the cast draws.
void PlaySummonerCastAction(CHARACTER* character, int skill);
} // namespace GameLogic::Combat
