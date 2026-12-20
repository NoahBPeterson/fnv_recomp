#pragma once

#include "NiBoundingVolume.h"
#include "NiSphere.h"
#include <cstddef>

class NiPoint3;

// pdb: class NiSphereBV, size 0x14, bases: NiBoundingVolume, 1 members
class NiSphereBV : public NiBoundingVolume
{
public:
    NiSphere m_kSphere; // src: XBOX_RETAIL_PDB +0x4 (old: m_kBoundingSphere)

    NiSphereBV();
    NiSphereBV(float radius, const NiPoint3& center);
    void LoadBinary(NiStream& kStream) override;
    void SaveBinary(NiStream& kStream) override;
    int F3() const override;
    void v5(NiBoundingVolume* model, void* transform) override;
    NiBoundingVolume* v6() override;
    NiBoundingVolume* Clone() override;
    void Copy(const NiBoundingVolume& other) override;
    bool IsEqual(const NiBoundingVolume& other) const override;
    bool IsDifferent(NiBoundingVolume* other) override;
    void AddViewerStrings(char* prefix, NiTPrimitiveArray<char*>* strings) override;
};

#if !defined(_WIN64)
static_assert(sizeof(NiSphereBV) == 0x14 && offsetof(NiSphereBV, m_kSphere) == 4 &&
              offsetof(NiSphere, m_fRadius) == 0xc, "PC NiSphereBV layout");
#endif
