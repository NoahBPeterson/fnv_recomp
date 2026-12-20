#pragma once

#include "NiPoint3.h"
#include "NiQuaternion.h"

template<class T> class NiTPrimitiveArray;
typedef NiTPrimitiveArray<const char*> NiViewerStringsArray;

struct NiStream;
class NiTransform;

// pdb: class NiQuatTransform, size 0x20, 3 members
class NiQuatTransform
{
public:
    float m_kTranslate; // src: XBOX_RETAIL_PDB +0x0 (old: x)
    float y;
    float z;
    float m_kRotate; // src: XBOX_RETAIL_PDB +0xc (old: qx)
    float qy;
    float qz;
    float qw;
    float m_fScale; // src: XBOX_RETAIL_PDB +0x1c (old: scale)

    NiQuatTransform();
    NiQuatTransform& operator=(const NiQuatTransform& rhs) = default;
    bool operator==(const NiQuatTransform& other) const;

    void ApplyTo(NiTransform& local) const;
    void SetTranslate(const NiPoint3& value);
    void* GetRotate();
    void SetRotate(const NiQuaternion& value);
    float GetScale();
    void SetScale(float value);

    bool IsInvalid() const;
    bool IsTranslateValid();
    bool IsRotateValid();
    bool IsScaleValid();
    bool IsMarkedInvalid();
    bool IsMarkedInvalid() const;
    bool IsTranslateXNotNegatedConstant();
    void SetTranslateValid(bool valid);
    void SetRotateValid(bool bValid);
    void SetScaleValid(bool valid);
    void MakeInvalid();

    // Accumulation uses the hierarchical pair for a single child; weighted
    // deltas use componentwise translation with the ordinary pair.
    void Invert(NiQuatTransform& dest) const;
    void HierInvert(NiQuatTransform& dest) const;
    NiQuatTransform operator*(const NiQuatTransform& other) const;
    NiQuatTransform HierApply(const NiQuatTransform& other) const;

    void LoadBinary(NiStream* stream);
    void LoadBinary(NiStream& kStream);
    void SaveBinary(NiStream* stream);
    void GetViewerStrings(NiViewerStringsArray* strings);
};
