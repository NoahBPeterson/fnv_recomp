#pragma once

#include "NiBoundingVolume.h"
#include "NiBox.h"

// PC 010F1814. Only the volume owns a vtable; the box is plain data.
class NiBoxBV : public NiBoundingVolume
{
public:
    NiBox m_kBox;

    NiBoxBV();
    NiPoint3 GetNormal(int xSide, int ySide, int zSide, NiPoint3 velocity) const;
    NiBoxBV(const NiPoint3& extents, const NiPoint3& center, const NiPoint3& x,
            const NiPoint3& y, const NiPoint3& z);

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
static_assert(sizeof(NiBoxBV) == 0x40 && offsetof(NiBoxBV, m_kBox) == 4, "PC NiBoxBV layout");
#endif
