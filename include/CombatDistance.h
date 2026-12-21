#pragma once

class Actor;

// PC 009a64d0. The third parameter controls the vertical overlap test.
float __cdecl CombatUtilities_GetDistanceBetweenFacingActors(Actor* attacker, Actor* target, bool melee);
