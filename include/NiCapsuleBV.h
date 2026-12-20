#pragma once

#include "NiBoundingVolume.h"
#include "NiSegment.h"
#include <cstddef>

class NiCapsuleBV : public NiBoundingVolume
{
public:
    NiPoint3 m_kCenter;
    NiPoint3 m_kAxis;
    float m_fExtent;
    NiCapsule m_kCapsule;

    NiCapsuleBV();
    NiCapsuleBV(const NiCapsuleBV& source);
    void UpdateSegment();
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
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
static_assert(sizeof(NiCapsuleBV) == 0x3c && offsetof(NiCapsuleBV, m_kCenter) == 4 &&
              offsetof(NiCapsuleBV, m_kAxis) == 0x10 && offsetof(NiCapsuleBV, m_fExtent) == 0x1c &&
              offsetof(NiCapsuleBV, m_kCapsule) == 0x20 &&
              offsetof(NiCapsuleBV, m_kCapsule) + offsetof(NiSegment, m_kDirection) == 0x2c &&
              offsetof(NiCapsuleBV, m_kCapsule) + offsetof(NiCapsule, m_fRadius) == 0x38, "PC NiCapsuleBV layout");
#endif
