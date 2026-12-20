#pragma once

#include "NiLODData.h"
#include "NiBound.h"

// PC 0x010a051c. Each bound is an inline sphere, not a scene pointer.
class NiScreenLODData : public NiLODData
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();

    NiScreenLODData();
    ~NiScreenLODData() override;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    int GetLODLevel(const NiCamera* camera, NiLODNode* node) const override;
    void UpdateWorldData(NiLODNode* node) override;
    NiLODData* Duplicate() override;
    int GetLODIndex(int index) const override;

    void SetNumProportions(unsigned count);
    void ComputeBound(NiLODNode* node);

    NiBound m_kBound;
    NiBound m_kWorldBound;
    unsigned m_uiProportionCount;
    float* m_pfProportions;
};

#if defined(_M_IX86)
static_assert(offsetof(NiScreenLODData, m_kBound) == 0x08);
static_assert(offsetof(NiScreenLODData, m_kWorldBound) == 0x18);
static_assert(offsetof(NiScreenLODData, m_uiProportionCount) == 0x28);
static_assert(offsetof(NiScreenLODData, m_pfProportions) == 0x2c);
static_assert(sizeof(NiScreenLODData) == 0x30);
#endif
