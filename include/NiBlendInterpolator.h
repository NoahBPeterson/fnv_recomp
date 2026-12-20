#pragma once

#include "NiInterpolator.h"
#include "StrArr.h"

class NiBlendInterpolator__InterpArrayItem;

// pdb: class NiBlendInterpolator, size 0x30, bases: NiInterpolator, 13 members
class NiBlendInterpolator : public NiInterpolator
{
  public:
    class InterpArrayItem;

    NiBlendInterpolator(bool managerControlled, float weightThreshold, unsigned char arraySize);
    virtual ~NiBlendInterpolator();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;

    virtual void LoadBinary(NiStream& kStream);
    bool RegisterStreamables(NiStream& stream) override;
    virtual void ProcessClone(CloningProcess& kCloning);
    void SetActiveTimeRange(float start, float end) override;

    virtual unsigned char AddInterpolatorItem(NiInterpolator* interpolator, float weight, char priority,
                                              float easeSpinner);
    virtual void RemoveInterpolatorAt(unsigned char ucIndex);
    virtual bool InterpolatorIsCorrectType(NiInterpolator* interpolator) = 0;
    virtual bool GrowInterpolatorArray();

    virtual void SaveBinary(NiStream& kStream);
    void CopyMembers(NiBlendInterpolator* dest, CloningProcess& process);
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void AppendInterpolatorStrings(StrArr* pkStrings);
    bool Probe(void* object);
    bool GetUpdateTimeForItem(float& time, unsigned char index);

    virtual bool IsEqual(NiObject* object) const;
    void NormalizeWeights();
    unsigned char FindHighestWeightIndex() const;
    NiInterpolator* GetInterpolator(unsigned char index) const;
    float GetLastEvaluationTime(unsigned char index) const;
    void UpdatePriorityData();
    void GetTimeRange(float* minTime, float* maxTime);

    unsigned char m_uFlags; // src: XBOX_RETAIL_PDB +0xc (old: m_uiObjectFlags)
    unsigned char m_ucArraySize;
    unsigned char m_ucInterpCount;
    unsigned char m_ucSingleIdx;
    char m_cHighPriority;
    char m_cNextHighPriority;
    unsigned char unk12[2];
    NiBlendInterpolator__InterpArrayItem* m_pkInterpArray; // src: XBOX_RETAIL_PDB +0x14 (old: m_pInterpArray)
    NiInterpolator* m_pkSingleInterpolator; // src: XBOX_RETAIL_PDB +0x18 (old: m_pSingleInterpolator)
    float m_fWeightThreshold;
    float m_fSingleTime; // src: XBOX_RETAIL_PDB +0x20 (old: m_fSingleInterpolatorTime)
    float m_fHighSumOfWeights;
    float m_fNextHighSumOfWeights;
    float m_fHighEaseSpinner; // src: XBOX_RETAIL_PDB +0x2c (old: m_fTrailingValue)

    static const float INVALID_TIME;
    static unsigned char ms_ucArrayGrowBy; // PC 0x011A83FF
};
