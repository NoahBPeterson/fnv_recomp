#pragma once

#include "NiLODData.h"
#include "NiPoint3.h"

class CloningProcess;

// pdb: class NiRangeLODData, size 0x28, bases: NiLODData, 4 members
class NiRangeLODData : public NiLODData
{
  public:
    struct Range
    {
        float m_fNearPlane;
        float m_fFarPlane;
        float m_fWorldNear;
        float m_fWorldFar;
    };

    NiPoint3 m_kCenter;
    NiPoint3 m_kWorldCenter;
    unsigned int m_uiRangeCount;
    Range* m_pRanges;

    NiPoint3& GetWorldCenter()
    {
        return m_kWorldCenter;
    }
    const NiPoint3& GetWorldCenter() const
    {
        return m_kWorldCenter;
    }
    void SetWorldCenter(const NiPoint3& center)
    {
        GetWorldCenter() = center;
    }

    static const NiRTTI ms_RTTI;
    NiRangeLODData() noexcept;
    ~NiRangeLODData() override;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& arCloning) override;
    void LoadBinary(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    int GetLODLevel(const NiCamera*, NiLODNode*) const override;
    void UpdateWorldData(NiLODNode*) override;
    NiLODData* Duplicate() override;
    int GetLODIndex(int) const override;

    void __thiscall SetRangeCount(unsigned int count);
    void SetGridPosition(const NiPoint3& c);
    void SetRange(unsigned int i, float fNear, float fFar);
    void CopyTo(NiRangeLODData* pkDest, CloningProcess* kCloning);
};

NiObject* CreateRangeLODData();

