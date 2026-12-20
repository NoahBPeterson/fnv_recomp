#include "NiGeometryTransform.h"
#include "NiGeometryData.h"
#include "NiTransform.h"

// PC 00A7FF70. Use the active count, not the allocated vertex capacity.
// A left transform is expressed in the local basis before editing the data.
void FnvGeometry::ApplyTransform(NiGeometryData& data, const NiTransform& local,
                                 const NiMatrix3& rotation, const NiPoint3& translation, bool onLeft)
{
    const unsigned short count = data.GetActiveVertexCount();
    NiPoint3* const vertices = data.m_pkVertex;
    NiPoint3* const normals = data.m_pkNormal;
    NiMatrix3 m = rotation;
    NiPoint3 t = translation;
    if (onLeft)
    {
        m = local.m_Rotate.TransposeTimes(rotation * local.m_Rotate);
        t += rotation * local.m_Translate;
        t.x -= local.m_Translate.x;
        t.y -= local.m_Translate.y;
        t.z -= local.m_Translate.z;
        t = t * local.m_Rotate;
        t *= 1.0f / local.m_fScale;
    }
    if (vertices)
    {
        for (unsigned i = 0; i < count; ++i)
        {
            vertices[i] = m * vertices[i];
            vertices[i] += t;
        }
    }
    if (normals)
    {
        // A singular inverse leaves the adjugate in place. No normalization.
        NiMatrix3 inverse;
        m.Inverse(inverse);
        for (unsigned i = 0; i < count; ++i)
            normals[i] = normals[i] * inverse;
    }
    data.m_kBound.ComputeFromPoints(count, static_cast<const NiPoint3*>(vertices));
}
