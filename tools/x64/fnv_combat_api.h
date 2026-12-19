#pragma once

class CombatManager;
void CombatManager_Create();
extern CombatManager* g_011f1958;
namespace FnvCombat {
void Update(bool paused);
void UpdateCombatants();
void UpdateMainThread(bool paused);
void DestroyManager();
}
