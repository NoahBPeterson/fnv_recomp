#pragma once

#include "NiObject.h"

class NiCamera;
class NiLODNode;

// pdb: class NiLODData, size 0x8, bases: NiObject, 0 members
class NiLODData : public NiObject
{
  public:
    static const NiRTTI ms_RTTI;

    NiLODData();
    ~NiLODData() override;
    const NiRTTI* GetRTTI() const override;
    bool IsEqual(NiObject*) const override;

    // PC vtable 0x010a2254: the last four slots are pure virtual.
    virtual int GetLODLevel(const NiCamera*, NiLODNode*) const = 0;
    virtual void UpdateWorldData(NiLODNode*) = 0;
    virtual NiLODData* Duplicate() = 0;
    virtual int GetLODIndex(int) const = 0;
};
