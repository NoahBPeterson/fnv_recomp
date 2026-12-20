// NiCollisionTraversals.obj. Compiled here and in the isolated scene build.
#include "NiPickTraversal.h"
#include "NiPick.h"
#include "NiSwitchNode.h"
#include "NiSceneTypes.h"
#include "NiGeometryRTTI.h"
#include "NiTriBasedGeom.h"
#include "NiTriShapeData.h"
#include "NiTriStripsData.h"
#include "NiAdditionalGeometryData.h"
#include "NiGeometryIterators.h"
#include "NiRayTriangle.h"

namespace NiPickIntersections
{
bool pickParticles;
bool pickLines;

static NiPoint3 difference(const NiPoint3& a, const NiPoint3& b)
{
    NiPoint3 v;
    v.x = a.x - b.x;
    v.y = a.y - b.y;
    v.z = a.z - b.z;
    return v;
}

static NiPoint3 rayPoint(const NiPoint3& origin, NiPoint3 direction, float distance)
{
    direction *= distance;
    direction += origin;
    return direction;
}

static bool firstUnsorted(const NiPick& pick)
{
    return pick.m_ePickType == NiPick::FIND_FIRST && pick.m_eSortType == NiPick::NO_SORT;
}

// @fnv 0x00eada70
bool RayIntersectsBound(const NiAVObject& object, const NiPoint3& origin, const NiPoint3& direction)
{
    const NiBound& bound = object.GetBoundingVolume();
    const NiPoint3 delta = difference(origin, bound.m_kCenter);
    const float distance = static_cast<float>(delta.DotProduct(delta) - double(bound.m_fRadius) * bound.m_fRadius);
    if (distance <= 0.0f)
        return true;
    const float projection = direction.DotProduct(delta);
    if (projection >= 0.0f)
        return false;
    return double(projection) * projection >= double(distance) * direction.DotProduct(direction);
}

// Transform both parts of the ray by the same inverse scale. The hit
// parameter is then already in the caller's units, even for a scaled mesh.
static NiPoint3 inverseRotate(const NiMatrix3& rotation, const NiPoint3& point, float scale)
{
    NiPoint3 result;
    const auto& m = rotation.m_pEntry;
    for (unsigned i = 0; i < 3; ++i)
        result.components[i] = static_cast<float>(double(m[0][i]) * point.x +
            double(m[1][i]) * point.y + double(m[2][i]) * point.z);
    result *= scale;
    return result;
}

struct HitWeights
{
    float w, u, v;
    float blend(float a, float b, float c) const
    {
        return w * a + u * b + v * c;
    }
};

static void sampleAttributes(NiPick::Record& record, const NiPick& pick, NiTriBasedGeomData& data,
                             const NiTransform& world, const NiPoint3 (&p)[3], HitWeights weights, bool fast)
{
    const auto& ids = record.m_usVertexIndex;
    if (pick.m_bReturnTexture)
    {
        NiGeometryIterator uv;
        data.GetTextureSetIterator(0, uv);
        if (uv.data || data.m_pkTexture)
        {
            NiPoint2 tex[3];
            for (unsigned k = 0; k < 3; ++k)
            {
                if (uv.data)
                    uv.Get(ids[k], tex[k]);
                else
                    tex[k] = data.m_pkTexture[ids[k]];
            }
            record.m_texture[0] = weights.blend(tex[0].x, tex[1].x, tex[2].x);
            record.m_texture[1] = weights.blend(tex[0].y, tex[1].y, tex[2].y);
        }
        else
            record.m_texture[0] = record.m_texture[1] = 0;
    }
    else
        record.m_texture[0] = record.m_texture[1] = 0;

    if (pick.m_bReturnNormal)
    {
        NiGeometryIterator normals;
        data.GetNormalsIterator(normals);
        NiPoint3 normal;
        if (normals.data || (pick.m_bReturnSmoothNormal && data.m_pkNormal))
        {
            NiPoint3 n[3];
            for (unsigned k = 0; k < 3; ++k)
            {
                if (normals.data)
                    normals.Get(ids[k], n[k]);
                else
                    n[k] = data.m_pkNormal[ids[k]];
            }
            for (unsigned k = 0; k < 3; ++k)
                normal.components[k] = weights.blend(n[0].components[k], n[1].components[k], n[2].components[k]);
        }
        else
            normal = difference(p[1], p[0]).Cross(difference(p[2], p[0]));
        normal.Unitize_004a0c10();
        record.m_normal = pick.m_eCoordinateType == NiPick::WORLD_COORDINATES ? world.m_Rotate * normal : normal;
    }
    else
        record.m_normal = NiPoint3::ZERO;

    if (pick.m_bReturnColor)
    {
        NiGeometryIterator colors;
        data.GetColorsIterator(colors);
        if (colors.data || data.m_pkColor)
        {
            float rgba[3][4];
            for (unsigned k = 0; k < 3; ++k)
            {
                if (colors.data)
                    colors.Get(ids[k], rgba[k]);
                else
                {
                    const auto& c = data.m_pkColor[ids[k]];
                    rgba[k][0] = c.r;
                    rgba[k][1] = c.g;
                    rgba[k][2] = c.b;
                    rgba[k][3] = c.a;
                }
            }
            for (unsigned k = 0; k < 4; ++k)
                record.m_color[k] = weights.blend(rgba[0][k], rgba[1][k], rgba[2][k]);
            return;
        }
        // The generic PC path leaves the pooled color untouched here.
        if (!fast)
            return;
    }
    for (float& channel : record.m_color)
        channel = 1.0f;
}

enum class MeshPath { General, OneStrip, Shape };

// Shared body of the three PC loops. The shape path tests lock ownership
// for positions. Both other paths test whether direct positions exist.
static bool intersectMesh(const NiPoint3& origin, const NiPoint3& direction, NiPick& pick,
                          NiTriBasedGeom& geometry, MeshPath path)
{
    const NiTransform& world = geometry.m_kWorld;
    const float inverseScale = 1.0f / world.m_fScale;
    const auto start = inverseRotate(world.m_Rotate, difference(origin, world.m_Translate), inverseScale);
    const auto localDirection = inverseRotate(world.m_Rotate, direction, inverseScale);
    auto& data = *static_cast<NiTriBasedGeomData*>(geometry.m_spModelData.m_pObject);
    const unsigned short count = data.GetActiveTriangleCount();
    const auto* vertices = data.m_pkVertex;
    NiGeometryIterator positions;
    bool locked = false;
    if (!vertices)
    {
        auto* stream = data.m_spAdditionalGeomData.m_pObject;
        if (stream && stream->IsPacked())
        {
            locked = data.LockPackedVertexData(true);
            data.GetVerticesIterator(positions);
        }
    }

    const unsigned short* list = nullptr;
    if (path == MeshPath::Shape)
        list = static_cast<NiTriShapeData&>(data).GetTriangleList();
    else if (path == MeshPath::OneStrip)
        list = static_cast<NiTriStripsData&>(data).m_pusStripLists;

    if ((!vertices && !positions.data) || (path != MeshPath::General && !list))
    {
        // PC returns directly here, with only distance set on the record.
        auto* hit = pick.AddResult(&geometry);
        const NiPoint3 offset = difference(world.m_Translate, origin);
        hit->m_fDistance = offset.ComputeMagnitude();
        return true;
    }

    bool found = false;
    for (unsigned short tri = 0; tri < count; ++tri)
    {
        unsigned short ids[3];
        if (path == MeshPath::General)
            data.GetTriangleIndices(tri, ids, ids + 1, ids + 2);
        else if (path == MeshPath::OneStrip)
        {
            ids[0] = list[tri + (tri & 1)];
            ids[1] = list[tri + 1 - (tri & 1)];
            ids[2] = list[tri + 2];
            if (ids[0] == ids[1] || ids[1] == ids[2])
                continue;
        }
        else
        {
            for (unsigned i = 0; i < 3; ++i)
                ids[i] = list[3u * tri + i];
        }
        NiPoint3 p[3];
        for (unsigned i = 0; i < 3; ++i)
        {
            if (path == MeshPath::Shape ? locked : !vertices)
                positions.Get(ids[i], p[i]);
            else
                p[i] = vertices[ids[i]];
        }
        NiPoint3 point;
        float distance, u, v;
        if (!RayTriangleIntersector::IntersectRayTriangle(start, localDirection, p[0], p[1], p[2],
                pick.m_bFrontOnly != 0, point, distance, u, v))
            continue;
        found = true;
        auto& hit = *pick.AddResult(&geometry);
        if (pick.m_eCoordinateType == NiPick::WORLD_COORDINATES)
            point = rayPoint(world.m_Translate, world.m_Rotate * point, world.m_fScale);
        hit.m_intersect = point;
        hit.m_fDistance = distance;
        hit.m_usTriangleIndex = tri;
        for (unsigned i = 0; i < 3; ++i)
            hit.m_usVertexIndex[i] = ids[i];
        sampleAttributes(hit, pick, data, world, p, {1.0f - (u + v), u, v}, path != MeshPath::General);
        if (firstUnsorted(pick))
            break;
    }
    if (locked)
        data.UnlockPackedVertexData();
    return found;
}

// @fnv 0x00e993d0
bool FindIntersectionsOneStripFastPath(const NiPoint3& origin, const NiPoint3& direction,
                                       NiPick& pick, NiTriBasedGeom& geometry)
{
    return intersectMesh(origin, direction, pick, geometry, MeshPath::OneStrip);
}

// @fnv 0x00e9a280
bool FindIntersectionsTriShapeFastPath(const NiPoint3& origin, const NiPoint3& direction,
                                       NiPick& pick, NiTriBasedGeom& geometry)
{
    return intersectMesh(origin, direction, pick, geometry, MeshPath::Shape);
}

// @fnv 0x00e9b4f0
bool FindIntersectionsTriBasedGeom(const NiPoint3& origin, const NiPoint3& direction,
                                   NiPick& pick, NiTriBasedGeom& geometry)
{
    if (pick.m_eIntersectType != NiPick::BOUND_INTERSECT && !geometry.m_spSkinInstance.m_pObject)
    {
        if (geometry.IsKindOfType(&NiGeometryTypes::NiTriStrips))
        {
            auto* data = static_cast<NiTriStripsData*>(geometry.m_spModelData.m_pObject);
            if (data->m_usStrips == 1)
                return FindIntersectionsOneStripFastPath(origin, direction, pick, geometry);
        }
        else if (geometry.IsKindOfType(&NiGeometryTypes::NiTriShape))
            return FindIntersectionsTriShapeFastPath(origin, direction, pick, geometry);
        return intersectMesh(origin, direction, pick, geometry, MeshPath::General);
    }

    const NiBound& bound = static_cast<const NiAVObject&>(geometry).GetBoundingVolume();
    const NiPoint3 delta = difference(bound.m_kCenter, origin);
    if (direction.DotProduct(delta) < 0)
        return false;
    auto* hit = pick.AddResult(&geometry);
    hit->m_fDistance = delta.ComputeMagnitude();
    if (pick.m_eIntersectType == NiPick::TRIANGLE_INTERSECT)
        hit->m_intersect = rayPoint(origin, direction, hit->m_fDistance);
    return true;
}

// @fnv 0x00e9c680
bool FindIntersectionsSwitchNode(const NiPoint3& origin, const NiPoint3& direction, NiPick& pick, NiSwitchNode& node)
{
    const int index = node.m_iIndex;
    if (index < 0)
        return false;
    if (firstUnsorted(pick) && pick.m_pickResults.m_uiValidCount)
        return true;
    if (static_cast<unsigned>(index) >= node.m_kChildren.m_usSize)
        return false;
    auto* child = node.m_kChildren.m_pBase[index].m_pObject;
    return child && FindIntersections(origin, direction, pick, child);
}

// @fnv 0x00e9c6f0
bool FindIntersectionsNode(const NiPoint3& origin, const NiPoint3& direction, NiPick& pick, NiNode& node)
{
    if (pick.m_eIntersectType == NiPick::BOUND_INTERSECT && pick.m_ePickType == NiPick::FIND_FIRST)
    {
        pick.AddResult(&node);
        return true;
    }
    if (node.IsKindOfType(&NiSceneTypes::SwitchNode))
        return FindIntersectionsSwitchNode(origin, direction, pick, static_cast<NiSwitchNode&>(node));

    bool found = false;
    for (unsigned i = 0; i < node.m_kChildren.m_usSize; ++i)
    {
        if (firstUnsorted(pick) && pick.m_pickResults.m_uiValidCount)
            return true;
        auto* child = node.m_kChildren.m_pBase[i].m_pObject;
        if (child && FindIntersections(origin, direction, pick, child))
            found = true;
    }
    return found;
}

// @fnv 0x00e9c490
bool FindIntersections(const NiPoint3& origin, const NiPoint3& direction, NiPick& pick, NiAVObject* root)
{
    if (!root || (pick.m_bObserveAppCullFlag && (root->m_uFlags & 1)))
        return false;
    auto* node = root->IsSceneNode();
    if (node && (node->m_uFlags & (1u << 21)))
        return false;
    if (!RayIntersectsBound(*root, origin, direction) && !(node && (node->m_uFlags & (1u << 13))))
        return false;
    if (node)
        return FindIntersectionsNode(origin, direction, pick, *node);
    if (auto* geometry = root->IsTriBasedGeometry())
        return FindIntersectionsTriBasedGeom(origin, direction, pick, *geometry);

    // On PC these two optional paths append a record but still return false.
    const bool line = pickLines && root->IsKindOfType(&NiGeometryTypes::NiLines);
    if (line || (pickParticles && root->IsKindOfType(&NiGeometryTypes::NiParticles)))
    {
        const NiPoint3 offset = difference(root->m_kWorld.m_Translate, origin);
        if (direction.DotProduct(offset) < 0)
            return false;
        auto* record = pick.AddResult(root);
        record->m_fDistance = offset.ComputeMagnitude();
        if (!line && pick.m_eIntersectType == NiPick::TRIANGLE_INTERSECT)
            record->m_intersect = rayPoint(origin, direction, record->m_fDistance);
    }
    return false;
}
} // namespace NiPickIntersections
