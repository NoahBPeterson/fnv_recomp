// Collision conversion uses the same point fitter in the full game and
// standalone Gamebryo builds. Original PC routine 00EADF30.
#include "NiBoxBV.h"
#include "NiCollisionConvert.h"
#include "NiMatrix3.h"
#include "MemoryManagerGlobals.h"
#include <new>

// @fnv 0x00eadf30
void NiBox::ComputeFromPoints(unsigned short count, const NiPoint3* points)
{
    NiPoint3 lo = points[0], hi = points[0];
    m_kCenter = points[0];
    for (unsigned i = 1; i < count; ++i)
    {
        const auto& p = points[i];
        m_kCenter += p;
        if (p.x < lo.x) lo.x = p.x;
        else if (p.x > hi.x) hi.x = p.x;
        if (p.y < lo.y) lo.y = p.y;
        else if (p.y > hi.y) hi.y = p.y;
        if (p.z < lo.z) lo.z = p.z;
        else if (p.z > hi.z) hi.z = p.z;
    }
    m_kCenter *= 1.0f / count;
    if (lo.x == hi.x || lo.y == hi.y || lo.z == hi.z)
    {
        // EAE42A: keep the mean center, including for unevenly spaced points.
        for (auto& axis : m_akAxis)
            axis = NiPoint3::ZERO;
        m_akAxis[0].x = m_akAxis[1].y = m_akAxis[2].z = 1.0f;
        m_afExtent[0] = (hi.x - lo.x) * 0.5f;
        m_afExtent[1] = (hi.y - lo.y) * 0.5f;
        m_afExtent[2] = (hi.z - lo.z) * 0.5f;
        for (float& extent : m_afExtent)
            if (extent <= 0)
                extent = 0.1f;
        return;
    }

    // EAE0F0 reads through EBX (the box center) on every iteration.
    // This is not the covariance of the individual input points.
    NiMatrix3 matrix = NiMatrix3::ZERO;
    auto& m = matrix.m_pEntry;
    for (unsigned i = 0; i < count; ++i)
    {
        m[0][0] += m_kCenter.x * m_kCenter.x;
        m[0][1] += m_kCenter.y * m_kCenter.x;
        m[0][2] += m_kCenter.z * m_kCenter.x;
        m[1][1] += m_kCenter.y * m_kCenter.y;
        m[1][2] += m_kCenter.z * m_kCenter.y;
        m[2][2] += m_kCenter.z * m_kCenter.z;
    }
    m[1][0] = m[0][1];
    m[2][0] = m[0][2];
    m[2][1] = m[1][2];
    float eigenvalues[3];
    matrix.EigenSolveSymmetric(eigenvalues, m_akAxis);

    // EAE187 seeds directly from point zero; only later points are projected.
    float minimum[3] = {points[0].x - m_kCenter.x, points[0].y - m_kCenter.y, points[0].z - m_kCenter.z};
    float maximum[3] = {minimum[0], minimum[1], minimum[2]};
    for (unsigned i = 1; i < count; ++i)
    {
        const float x = points[i].x - m_kCenter.x;
        const float y = points[i].y - m_kCenter.y;
        const float z = points[i].z - m_kCenter.z;
        for (unsigned j = 0; j < 3; ++j)
        {
            const NiPoint3& axis = m_akAxis[j];
            const float projection = axis.x * x + axis.y * y + axis.z * z;
            if (projection < minimum[j]) minimum[j] = projection;
            else if (projection > maximum[j]) maximum[j] = projection;
        }
    }
    for (unsigned j = 0; j < 3; ++j)
    {
        NiPoint3 offset = m_akAxis[j];
        offset *= (maximum[j] + minimum[j]) * 0.5f;
        m_kCenter += offset;
        m_afExtent[j] = (maximum[j] - minimum[j]) * 0.5f;
    }
}

namespace NiCollisionConvert
{
    BoxConverter box; // 0126FAAC

    // @fnv 0x00e9c850
    NiBoxBV* __cdecl ConvertToBoxBV(unsigned short count, const NiPoint3* points)
    {
        if (!count || !points)
            return nullptr;
        NiBox bounds;
        bounds.ComputeFromPoints(count, points);
        void* storage = g_memoryManager.Allocate(sizeof(NiBoxBV));
        if (!storage)
            return nullptr;
        auto* result = ::new (storage) NiBoxBV();
        result->m_kBox = bounds;
        return result;
    }
}
