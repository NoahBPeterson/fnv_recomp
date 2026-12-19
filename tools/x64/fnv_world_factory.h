#pragma once

class bhkWorld;
class TESObjectCELL;
class NiPoint3;

bhkWorld* TESObjectCELL_CreateWorld(const NiPoint3& center);

namespace FnvCellPhysics {
constexpr float InteriorSize = 3250.f;
void ClampSeenRadius();
bhkWorld* CreateInterior(TESObjectCELL&);
void FinishWorld(bhkWorld*);
void DetachActivation(bhkWorld*);
void DestroyActivation();
void ClearExteriorWater();
}
