#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiUnionBV.h"
#include "MemoryManagerGlobals.h"
#include "NiTriangleTest.h"
#include "NiVolumeQueries.h"

// @fnv 0x00e9e980
bool __cdecl NiUnionBV_UnionOtherTestIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    auto& group = static_cast<NiUnionBV&>(first);
    const auto& children = group.m_kBoundingVolume;
    for (unsigned i = 0; i < children.m_usSize; ++i)
    {
        if (NiBoundingVolume_TestIntersect(time, *children.m_pBase[i], v0, second, v1))
        {
            group.m_uiWhichObjectIntersect = i;
            return true;
        }
    }
    return false;
}

// @fnv 0x00e9e9e0
bool __cdecl NiUnionBV_UnionUnionTestIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    auto& a = static_cast<NiUnionBV&>(first);
    auto& b = static_cast<NiUnionBV&>(second);
    const auto& left = a.m_kBoundingVolume;
    const auto& right = b.m_kBoundingVolume;
    for (unsigned i = 0; i < left.m_usSize; ++i)
    {
        for (unsigned j = 0; j < right.m_usSize; ++j)
        {
            if (NiBoundingVolume_TestIntersect(time, *left.m_pBase[i], v0, *right.m_pBase[j], v1))
            {
                a.m_uiWhichObjectIntersect = i;
                b.m_uiWhichObjectIntersect = j;
                return true;
            }
        }
    }
    return false;
}

// @fnv 0x00e9eae0
bool __cdecl NiUnionBV_UnionOtherFindIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    auto& group = static_cast<NiUnionBV&>(first);
    const auto& children = group.m_kBoundingVolume;
    for (unsigned i = 0; i < children.m_usSize; ++i)
    {
        if (NiBoundingVolume_FindIntersect(time, *children.m_pBase[i], v0, second, v1,
            contactTime, point, calcNormals, normal0, normal1))
        {
            group.m_uiWhichObjectIntersect = i;
            return true;
        }
    }
    return false;
}

// @fnv 0x00e9eb60
bool __cdecl NiUnionBV_UnionUnionFindIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    auto& a = static_cast<NiUnionBV&>(first);
    auto& b = static_cast<NiUnionBV&>(second);
    const auto& left = a.m_kBoundingVolume;
    const auto& right = b.m_kBoundingVolume;
    for (unsigned i = 0; i < left.m_usSize; ++i)
    {
        for (unsigned j = 0; j < right.m_usSize; ++j)
        {
            if (NiBoundingVolume_FindIntersect(time, *left.m_pBase[i], v0, *right.m_pBase[j], v1,
                contactTime, point, calcNormals, normal0, normal1))
            {
                a.m_uiWhichObjectIntersect = i;
                b.m_uiWhichObjectIntersect = j;
                return true;
            }
        }
    }
    return false;
}

// @fnv 0x00e9ea70
bool __cdecl NiUnionBV_UnionTriTestIntersect(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity)
{
    auto& group = static_cast<NiUnionBV&>(volume);
    const auto& children = group.m_kBoundingVolume;
    for (unsigned i = 0; i < children.m_usSize; ++i)
    {
        if (NiBoundingVolume_TestTriIntersect(time, *children.m_pBase[i], velocity, a, b, c, triVelocity))
        {
            group.m_uiWhichObjectIntersect = i;
            return true;
        }
    }
    return false;
}

// @fnv 0x00e9ec10
bool __cdecl NiUnionBV_UnionTriFindIntersect(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity,
    float& contactTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    auto& group = static_cast<NiUnionBV&>(volume);
    const auto& children = group.m_kBoundingVolume;
    for (unsigned i = 0; i < children.m_usSize; ++i)
    {
        // The PC stops on the first successful child, not the earliest contact.
        if (NiBoundingVolume_FindTriIntersect(time, *children.m_pBase[i], velocity, a, b, c, triVelocity,
            contactTime, point, calcNormals, normal0, normal1))
        {
            group.m_uiWhichObjectIntersect = i;
            return true;
        }
    }
    return false;
}

#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiRefObject.h"
#include "../../../../include/NiGPUProgram.h"
#include "../../../../include/NiD3DShaderProgram.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiBoundingVolume.h"

typedef unsigned int NiUInt32;

// @fnv 0x0DBBC10
NiUInt32 NiD3DShaderProgram::GetCodeSize() const
{
    return m_uiCodeSize;
}

// @fnv 0x00e9efb0
NiBoundingVolume* NiUnionBV::Clone()
{
    void* p = g_memoryManager.Allocate(sizeof(NiUnionBV));
    return p ? ::new (p) NiUnionBV(*this) : nullptr;
}

// @fnv 0x00e9e860
void NiUnionBV::RemoveAllBoundingVolumes()
{
    for (unsigned int i = 0; i < m_kBoundingVolume.m_usSize; ++i)
        delete m_kBoundingVolume.m_pBase[i];
    m_kBoundingVolume.RemoveAll();
}
