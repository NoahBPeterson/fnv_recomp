// Shared by the game geometry data unit and the scene library.
#include "NiStream.h"
#include "NiTriShapeData.h"
#include "NiTriStripsData.h"
#include "NiTriShapeDynamicData.h"
#include "NiTriStripsDynamicData.h"
#include "NiAdditionalGeometryData.h"
#include <cstring>

// @fnv 0x00a67840
bool NiGeometryData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiGeometryData*>(object);
    if (m_usVertices != other->m_usVertices ||
        (m_pkVertex == nullptr) != (other->m_pkVertex == nullptr) ||
        m_ucKeepFlags != other->m_ucKeepFlags || m_ucCompressFlags != other->m_ucCompressFlags)
        return false;

    // PC 0x00439090 compares components, not the bit patterns of the floats.
    const auto equalPoint = [](const NiPoint3& a, const NiPoint3& b) {
        return a.x == b.x && a.y == b.y && a.z == b.z;
    };
    if (m_pkVertex)
    {
        for (unsigned int i = 0; i < m_usVertices; ++i)
            if (!equalPoint(m_pkVertex[i], other->m_pkVertex[i]))
                return false;
    }

    if ((m_pkNormal == nullptr) != (other->m_pkNormal == nullptr))
        return false;
    if (m_pkNormal)
    {
        const unsigned int method = m_usDataFlags & NBT_METHOD_MASK;
        if ((m_usDataFlags ^ other->m_usDataFlags) & NBT_METHOD_MASK)
            return false;
        const unsigned int count = method == NBT_METHOD_NONE ? m_usVertices : 3u * m_usVertices;
        for (unsigned int i = 0; i < count; ++i)
            if (!equalPoint(m_pkNormal[i], other->m_pkNormal[i]))
                return false;
    }

    if (!equalPoint(m_kBound.m_kCenter, other->m_kBound.m_kCenter) ||
        m_kBound.m_fRadius != other->m_kBound.m_fRadius)
        return false;

    // 0x00a67977 checks for missing right colors, then +0x2c (UVs), not
    // +0x28. Extra colors on the right alone do not fail the PC comparison.
    if ((m_pkColor && !other->m_pkColor) || (!m_pkTexture && other->m_pkTexture))
        return false;
    if (m_pkColor)
    {
        for (unsigned int i = 0; i < m_usVertices; ++i)
        {
            const NiColorA& a = m_pkColor[i];
            const NiColorA& b = other->m_pkColor[i];
            if (a.r != b.r || a.g != b.g || a.b != b.b || a.a != b.a)
                return false;
        }
    }

    if ((m_pkTexture == nullptr) != (other->m_pkTexture == nullptr))
        return false;
    if (m_pkTexture)
    {
        const unsigned int sets = m_usDataFlags & TEXTURE_SET_MASK;
        if ((m_usDataFlags ^ other->m_usDataFlags) & TEXTURE_SET_MASK)
            return false;
        const unsigned int count = sets * m_usVertices;
        for (unsigned int i = 0; i < count; ++i)
            if (!(m_pkTexture[i] == other->m_pkTexture[i]))
                return false;
    }

    const NiObject* left = m_spAdditionalGeomData.m_pObject;
    NiObject* right = other->m_spAdditionalGeomData.m_pObject;
    return left ? right && left->IsEqual(right) : !right;
}

// @fnv 0x00a8a9c0
bool NiTriBasedGeomData::IsEqual(NiObject* object) const
{
    return NiGeometryData::IsEqual(object) &&
           m_usTriangles == static_cast<const NiTriBasedGeomData*>(object)->m_usTriangles;
}

// The PC expects storage for every nonzero index or length count; it never
// dereferences or compares the addresses of empty arrays.
// @fnv 0x00a7b7e0
bool NiTriShapeData::IsEqual(NiObject* object) const
{
    if (!NiTriBasedGeomData::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiTriShapeData*>(object);
    if (m_uiTriListLength != other->m_uiTriListLength)
        return false;
    const unsigned int bytes = 2u * m_uiTriListLength;
    return !bytes || std::memcmp(m_pusTriList, other->m_pusTriList, bytes) == 0;
}

// @fnv 0x00a75f80
bool NiTriStripsData::IsEqual(NiObject* object) const
{
    if (!NiTriBasedGeomData::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiTriStripsData*>(object);
    if (m_usStrips != other->m_usStrips)
        return false;
    for (unsigned int i = 0; i < m_usStrips; ++i)
        if (m_pusStripLengths[i] != other->m_pusStripLengths[i])
            return false;

    // 0x00a75fd8 adds to AX and zero-extends the 16-bit result.
    const auto count = static_cast<unsigned short>(m_usTriangles + 2u * m_usStrips);
    for (unsigned int i = 0; i < count; ++i)
        if (m_pusStripLists[i] != other->m_pusStripLists[i])
            return false;
    return true;
}

// @fnv 0x00a817c0
// src: XBOX_PDB 0x00a817c0
// pdb: NiTriShapeDynamicData::IsEqual | NiTriShapeDynamicData.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pkData
bool NiTriShapeDynamicData::IsEqual(NiObject* pkObject) const
{
    if (!NiTriShapeData::IsEqual(pkObject))
        return false;
    const auto* other = static_cast<const NiTriShapeDynamicData*>(pkObject);
    return m_usActiveVertices == other->m_usActiveVertices && m_usActiveTriangles == other->m_usActiveTriangles;
}

// Compares this dynamic strips data with pkObject: true if IsEqual and both active vertex and triangle counts match.
// @fnv 0x00a92430
// pdb: NiTriStripsDynamicData::IsEqual | NiTriStripsDynamicData.obj | retail, object-file run extension, low
// pdb params: pkObject
// pdb locals: pkData
bool NiTriStripsDynamicData::IsEqual(NiObject* pkObject) const
{
    if (!NiTriStripsData::IsEqual(pkObject))
        return false;
    const auto* other = static_cast<const NiTriStripsDynamicData*>(pkObject);
    return m_usActiveVertices == other->m_usActiveVertices && m_usActiveTriangles == other->m_usActiveTriangles;
}
