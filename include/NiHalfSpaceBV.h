#pragma once

#include "NiBoundingVolume.h"
#include "NiPlane.h"
#include <cstddef>

class NiHalfSpaceBV : public NiBoundingVolume
{
public:
    NiPlane m_kHalfSpacePlane;
    NiPoint3 m_kCenter;

    NiHalfSpaceBV(const NiPoint3& point, const NiPoint3& normal);
    NiHalfSpaceBV(const NiHalfSpaceBV& source);
    void SetFromPlane(const NiPlane& plane);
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
static_assert(sizeof(NiHalfSpaceBV) == 0x20 && offsetof(NiHalfSpaceBV, m_kHalfSpacePlane) == 4 &&
              offsetof(NiHalfSpaceBV, m_kCenter) == 0x14, "PC NiHalfSpaceBV layout");
#endif
