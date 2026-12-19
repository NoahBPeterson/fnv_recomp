// The shared BSShaderLightingProperty and this unit's light list.
#ifndef FNV_BSSHADERLIGHTINGPROPERTY_H
#define FNV_BSSHADERLIGHTINGPROPERTY_H

#include "../../include/BSShaderLightingProperty.h"
#include "../../include/BSShaderNoLightingProperty.h"
class ShadowSceneLight;
class CloningProcess;
class bsshaderlightingproperty_NodePool
{
  public:
    void* NiGeometry_AddProperty();
};
// The light list at BSShaderLightingProperty+0x60 (NiTPointerList<ShadowSceneLight*>): the constructor (0x00b71720)
// calls 0x00b71300 on it with ecx = this+0x60, so 0x00b71300/0x00b713c0 are list operations.
class ShadowSceneLightPointerList
{
  public:
    void RemoveAll();
    void InsertAfter(void* position, void* const& element);
};
#endif
