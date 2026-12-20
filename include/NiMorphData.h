#pragma once

#include "NiObject.h"
#include "NiMemObject.h"
#include "NiFixedString.h"
#include "NiAVObject.h"

class NiPoint3;
class NiInterpolator;

// pdb: class NiMorphData, size 0x18, bases: NiObject, 4 members
class NiMorphData : public NiObject
{
  public:
    class MorphTarget : public NiMemObject
    {
      public:
        NiPoint3* m_aTargetVerts; // src: XBOX_RETAIL_PDB +0x0 (old: m_pkVertexPositions)
        NiFixedString m_kName;
        float m_fLegacyWeight; // src: XBOX_RETAIL_PDB +0x8 (old: m_fMorphWeight)
        NiPointer<NiInterpolator> m_spLegacyInterpolator; // src: XBOX_RETAIL_PDB +0xc (old: m_spTargetInterpolator)

        MorphTarget();
        ~MorphTarget();
        static void* operator new[](size_t size);
        static void operator delete[](void* p);
        void LoadBinary(NiStream& stream, unsigned int vertices);
        void RegisterName(NiStream& stream);
        bool IsEqual(const MorphTarget& other, unsigned int vertices) const;
        const NiFixedString& GetName();
    };

    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiMorphData() : m_uiNumTargets(0), m_uiNumVertsPerTarget(0), m_aMorphTargets(nullptr), m_bRelativeTargets(false) {}
    ~NiMorphData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    MorphTarget* GetTarget(unsigned int i) const
    {
        return i < m_uiNumTargets ? &m_aMorphTargets[i] : nullptr;
    }

    unsigned int m_uiNumTargets;
    unsigned int m_uiNumVertsPerTarget;
    MorphTarget* m_aMorphTargets; // src: XBOX_RETAIL_PDB +0x10 (old: m_pMorphTargets)
    bool m_bRelativeTargets; // src: XBOX_RETAIL_PDB +0x14 (old: m_bTargetsAreRelative)
    unsigned char m_aucPad[3];
};
