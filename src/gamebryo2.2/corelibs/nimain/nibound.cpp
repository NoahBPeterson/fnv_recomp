
// src/gamebryo2.2/corelibs/nimain/nibound.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nibound.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "NiDefaultBound.h"
#include <cmath>
#include "fnv_native_viewer_strings.inl"

// PC 0x006240d0 constructs the center only. The caller supplies the radius.
NiBound::NiBound() = default;

// @fnv 0x00a7ee30 - center of the coordinate extrema, then the farthest sample.
// This is not the sphere through the corners of the bounding box.
void NiBound::ComputeFromPoints(int count, const NiPoint3* points)
{
    if (count <= 0)
    {
        m_kCenter = NiPoint3::ZERO;
        m_fRadius = 0.0f;
        return;
    }

    NiPoint3 low = points[0];
    NiPoint3 high = points[0];
    for (int i = 1; i < count; ++i)
    {
        const NiPoint3& p = points[i];
        if (p.x < low.x) low.x = p.x;
        if (p.y < low.y) low.y = p.y;
        if (p.z < low.z) low.z = p.z;
        if (p.x > high.x) high.x = p.x;
        if (p.y > high.y) high.y = p.y;
        if (p.z > high.z) high.z = p.z;
    }
    m_kCenter.x = (low.x + high.x) * 0.5f;
    m_kCenter.y = (low.y + high.y) * 0.5f;
    m_kCenter.z = (low.z + high.z) * 0.5f;
    float maxSquared = 0.0f;
    for (int i = 0; i < count; ++i)
    {
        // PC rounds the deltas to floats but not the individual products.
        const double x = points[i].x - m_kCenter.x;
        const double y = points[i].y - m_kCenter.y;
        const double z = points[i].z - m_kCenter.z;
        const float squared = static_cast<float>(x * x + y * y + z * z);
        if (squared > maxSquared)
            maxSquared = squared;
    }
    m_fRadius = static_cast<float>(std::sqrt(static_cast<double>(maxSquared)));
}

// The morph and geometry units pass their vertex count as an unsigned word.
// The PC callee interprets the widened argument as signed.
void NiBound::ComputeBoundingSphere(unsigned int vertexCount, const NiPoint3* vertices)
{
    ComputeFromPoints(static_cast<int>(vertexCount), vertices);
}

// PC 0x011f4288: zero-initialized until the NiMain startup reset. Scene
// queries use this bound when the object has not allocated a world bound.
NiBound DAT_011f4288;

// At these PC call sites the folded 0x006815c0 accessor returns the
// center at byte zero of the bound, not a navigation mesh record.
NiPoint3& NiBound::GetNavMeshData()
{
    return m_kCenter;
}

const NiPoint3& NiBound::GetNavMeshData() const
{
    return m_kCenter;
}

// Formats and returns a string containing the prefix, center coordinates, and bound radius.
// @fnv 0x00a7fb20
// src: XBOX_PDB 0x00a7fb20
// pdb: NiBound::GetViewerString | NiBound.obj | retail, string-set bridge, high
// pdb params: pPrefix
// pdb locals: pString, uiLen
char* NiBound::GetViewerString_00a7fb20(const char* pPrefix)
{
    return FormatViewerText(pPrefix, 0x41, "%s = (%g, %g, %g) , %g",
                            m_kCenter.x, m_kCenter.y, m_kCenter.z, m_fRadius);
}

// @fnv 0x00a7f3f0
// The PC uses the incoming center as the interpolation origin, checks
// containment before taking the square root, and leaves the old center
// alone for very small separations (011ab3c0).
void NiBound::Merge(const NiBound* incoming)
{
    const auto& center = incoming->m_kCenter;
    const float dx = m_kCenter.x - center.x;
    const float dy = m_kCenter.y - center.y;
    const float dz = m_kCenter.z - center.z;
    const float squared = dx * dx + dy * dy + dz * dz;
    const float difference = incoming->m_fRadius - m_fRadius;
    const float limit = difference * difference;
    if (difference >= 0.0f) {
        if (limit >= squared) {
            m_kCenter = center;
            m_fRadius = incoming->m_fRadius;
            return;
        }
    } else if (!(limit < squared)) {
        return;
    }

    const float distance = static_cast<float>(std::sqrt(static_cast<double>(squared)));
    if (distance > 1.0e-6f) {
        const float fraction = (distance - difference) / (distance + distance);
        m_kCenter.x = center.x + dx * fraction;
        m_kCenter.y = center.y + dy * fraction;
        m_kCenter.z = center.z + dz * fraction;
    }
    m_fRadius = (distance + incoming->m_fRadius + m_fRadius) * 0.5f;
}
