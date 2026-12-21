#pragma once

class PlayerCharacter;

// PC 011DEA3C: one non-owning view of the current player. Main publishes
// it before form registration and TESDataHandler clears it after deletion.
extern PlayerCharacter* g_thePlayer;
