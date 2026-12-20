#pragma once

#include "NiObject.h"

template <class T, int Degree>
class BSplineBasis
{
  public:
    int m_iNumControlPoints = 0;
    T m_afWeights[Degree + 1];
    T m_fLastTime = T(-1);
    int m_iMinControlPoint = 0;
    int m_iMaxControlPoint = Degree;

    void ComputeBasisWeights(float time, int& first, int& last);
};

template<> void BSplineBasis<float, 3>::ComputeBasisWeights(float, int&, int&);

// pdb: class NiBSplineBasisData, size 0x28, bases: NiObject, 1 members
class NiBSplineBasisData : public NiObject
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    ~NiBSplineBasisData() override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    BSplineBasis<float, 3>& GetBSplineBasis() { return m_kBasisDegree3; }

    BSplineBasis<float, 3> m_kBasisDegree3; // src: XBOX_RETAIL_PDB +0x8 (old: m_kBSplineBasis)
};
