// src/gamebryo2.2/corelibs/nicollision/niobbleaf.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nicollision/niobbleaf.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiOBBNode.h"
#include "../../../../include/NiPick.h"
#include "nicollisionutils_decls.h"
#include <cfloat>

#if !defined(_WIN64)
static_assert(offsetof(NiPick, m_bFrontOnly) == 0x10 && offsetof(NiPick, m_bReturnNormal) == 0x31 &&
              offsetof(NiPick::Record, m_intersect) == 8 && offsetof(NiPick::Record, m_fDistance) == 0x14 &&
              offsetof(NiPick::Record, m_normal) == 0x28, "PC OBB leaf pick result layout");
#endif

// @fnv 0x00ee8990
// src: COMMUNITY 0x00ee8990
bool NiObject_StreamCanSkip()
{
    return false;
}

inline NiPoint3::NiPoint3(float fX, float fY, float fZ)
{
    x = fX;
    y = fY;
    z = fZ;
}
inline NiPoint3 NiPoint3::operator-(const NiPoint3& pt) const
{
    return NiPoint3(x - pt.x, y - pt.y, z - pt.z);
}
inline NiPoint3 NiPoint3::operator+(const NiPoint3& pt) const
{
    return NiPoint3(x + pt.x, y + pt.y, z + pt.z);
}
inline NiPoint3 NiPoint3::operator/(float scalar) const
{
    float inverse = 1.0f / scalar;
    return NiPoint3(inverse * x, inverse * y, inverse * z);
}
inline NiPoint3 NiPoint3::operator*(float scalar) const
{
    return NiPoint3(scalar * x, scalar * y, scalar * z);
}
inline NiPoint3& NiPoint3::operator-=(const NiPoint3& pt)
{
    x -= pt.x;
    y -= pt.y;
    z -= pt.z;
    return *this;
}

inline NiPoint3 operator*(float k, const NiPoint3& p)
{
    return NiPoint3(k * p.x, k * p.y, k * p.z);
}

// The terminal-node test is slot 1 of the leaf vtable at 010F1B70.
bool NiOBBLeaf::IsTerminalNode()
{
    return true;
}

// Initializes a triangle node by computing its bounding box center, basis axes, and extents from three vertices.
// @fnv 0x00eb6b90
// pdb: NiOBBLeaf::NiOBBLeaf | NiOBBLeaf.obj | debug, object-file run extension, low
// pdb params: pRoot, pTriList, pVertex, pWVertex, usTriangle
// pdb locals: v0, lower, I, delta, z, b, radius, v2, basis, proj, upper, v1, usStart, extent, x, y, usIndex, center
NiOBBLeaf::NiOBBLeaf(NiOBBRoot* root, const unsigned short* indices, const NiPoint3* vertices,
                     NiPoint3* world, unsigned short triangle)
{
    // The PC truncates each index-list position to 16 bits before indexing.
    unsigned short start = static_cast<unsigned short>(3 * triangle);
    const NiPoint3* local[3];
    for (int i = 0; i < 3; ++i)
    {
        const unsigned short index = indices[start++];
        m_pWorldVertex[i] = world + index;
        local[i] = vertices + index;
    }

    NiPoint3& center = m_box.local.m_kCenter;
    NiPoint3* axis = m_box.local.m_akAxis;
    center = (*local[0] + *local[1] + *local[2]) / 3.0f;
    axis[0] = *local[1] - *local[0];
    axis[0].Unitize_004a0c10();
    axis[1] = *local[2] - *local[0];
    axis[1] -= axis[0].DotProduct(axis[1]) * axis[0];
    axis[1].Unitize_004a0c10();
    axis[2] = axis[0].Cross(axis[1]);

    float lower[3] = {};
    float upper[3] = {};
    for (const NiPoint3* vertex : local)
    {
        const NiPoint3 diff = *vertex - center;
        for (int i = 0; i < 3; ++i)
        {
            const float value = axis[i].DotProduct(diff);
            if (value < lower[i])
                lower[i] = value;
            else if (value > upper[i])
                upper[i] = value;
        }
    }
    float offset[3];
    for (int i = 0; i < 3; ++i)
    {
        m_box.local.m_afExtent[i] = 0.5f * (upper[i] - lower[i]);
        offset[i] = 0.5f * (upper[i] + lower[i]);
    }
    center += axis[0] * offset[0] + axis[1] * offset[1] + axis[2] * offset[2];

    NiTransform identity;
    identity.ResetToIdentity();
    m_box.Transform(identity);
    m_box.root = root;
}

// @fnv 0x00eb72b0
// pdb: NiOBBLeaf::ComputeBarycenter | NiOBBLeaf.obj | debug, object-file run extension, low
// pdb params: v0, v1, v2, p, pCenter
// pdb locals: e1, fM01, fM11, fM00, e0, e2, fR0, fR1, fInvdet
void __cdecl ComputeBarycentric(const NiPoint3& a, const NiPoint3& b, const NiPoint3& base,
                                const NiPoint3& point, NiPoint3& out)
{
    const NiPoint3 p = a - base;
    const NiPoint3 q = b - base;
    const NiPoint3 r = point - base;
    const float pp = p.DotProduct(p);
    const float pq = p.DotProduct(q);
    const float qq = q.DotProduct(q);
    const float pr = p.DotProduct(r);
    const float qr = q.DotProduct(r);
    // The PC rounds the dot products, inverse determinant and coordinates individually.
    const float inverse = static_cast<float>(1.0 / (double(pp) * qq - double(pq) * pq));
    out.x = static_cast<float>((double(qq) * pr - double(pq) * qr) * inverse);
    out.y = static_cast<float>((double(pp) * qr - double(pq) * pr) * inverse);
    out.z = static_cast<float>(1.0 - out.x - out.y);
}

// Finds up to two intersection times and points where the moving segment start+velocity*t to end+velocity*t crosses the plane defined by normal and plane.
// @fnv 0x00eb7440
// pdb: NiOBBLeaf::TentativeCollision | NiOBBLeaf.obj | retail, object-file run extension, low
// pdb params: fDT, N, fC, V, q0, q1, fT0, p0, fT1, p1
// pdb locals: fC11, fT, fC00, fC10, iFirstFound, fDelTime, fMinTime, fMaxTime, fS, fC01, p
int __cdecl IntersectPlane(float duration, const NiPoint3& normal, float plane, const NiPoint3& velocity,
                           const NiPoint3& start, const NiPoint3& end, float& time0, NiPoint3& point0,
                           float& time1, NiPoint3& point1)
{
    const NiPoint3 initial = 0.0f * velocity;
    const NiPoint3 finalOffset = duration * velocity;
    const float d00 = (start + initial).DotProduct(normal) - plane;
    const float d01 = (end + initial).DotProduct(normal) - plane;
    const float d10 = (start + finalOffset).DotProduct(normal) - plane;
    const float d11 = (end + finalOffset).DotProduct(normal) - plane;

    bool found = false;
    const auto addPoint = [&](float time, const NiPoint3& point)
    {
        if (!found)
        {
            time0 = time;
            point0 = point;
            found = true;
            return false;
        }
        if (time0 > time)
        {
            time1 = time0;
            point1 = point0;
            time0 = time;
            point0 = point;
        }
        else
        {
            time1 = time;
            point1 = point;
        }
        return true;
    };

    // Check the swept segment's four sides in PC order. An entire side
    // on the plane supersedes a single endpoint found on a previous side.
    if (double(d00) * d01 <= 0.0)
    {
        if (d00 == 0.0f && d01 == 0.0f)
        {
            time0 = time1 = 0.0f;
            point0 = start + initial;
            point1 = end + initial;
            return 1;
        }
        const float t = static_cast<float>(d00 / (double(d00) - d01));
        addPoint(0.0f, ((1.0f - t) * start + t * end) + initial);
    }
    if (double(d00) * d10 <= 0.0)
    {
        if (d00 == 0.0f && d10 == 0.0f)
        {
            time0 = 0.0f;
            time1 = duration;
            point0 = start + initial;
            point1 = start + finalOffset;
            return 1;
        }
        const float time = static_cast<float>(0.0 + double(duration) * d00 / (double(d00) - d10));
        if (addPoint(time, start + time * velocity))
            return 1;
    }
    if (double(d01) * d11 <= 0.0)
    {
        if (d01 == 0.0f && d11 == 0.0f)
        {
            time0 = 0.0f;
            time1 = duration;
            point0 = end + initial;
            point1 = end + finalOffset;
            return 1;
        }
        const float time = static_cast<float>(0.0 + double(duration) * d01 / (double(d01) - d11));
        if (addPoint(time, end + time * velocity))
            return 1;
    }
    if (double(d10) * d11 <= 0.0)
    {
        if (d10 == 0.0f && d11 == 0.0f)
        {
            time0 = time1 = duration;
            point0 = start + finalOffset;
            point1 = end + finalOffset;
            return 1;
        }
        const float t = static_cast<float>(d10 / (double(d10) - d11));
        if (addPoint(duration, ((1.0f - t) * start + t * end) + finalOffset))
            return 1;
    }
    if (!found)
        return 0;
    time1 = time0;
    point1 = point0;
    return 1;
}

// Clips barycentric coordinates to the positive octant and updates the bound and point when a nearer candidate is found.
// @fnv 0x00eb7dc0
// src: GAMEBRYO_LIB 0x00eb7dc0
// pdb: NiOBBLeaf::TestEdgeTri | NiOBBLeaf.obj | retail, upstream name already matches, high
// pdb params: edge0, edge1, pVer, N, fC, V, fDT, fTMin, pmin
// pdb locals: fT0, p1, p0, fT1, fT, pBary0, fA2, fA1, pBary1, fA0, fS
int __cdecl NiOBBLeaf_TestEdgeTri(const NiPoint3& edge0, const NiPoint3& edge1, NiPoint3* const* tri,
                                 const NiPoint3& normal, float plane, const NiPoint3& velocity,
                                 float duration, float& minTime, NiPoint3& minPoint)
{
    float time0, time1;
    NiPoint3 point0, point1, bary0, bary1;
    if (!IntersectPlane(duration, normal, plane, velocity, edge0, edge1, time0, point0, time1, point1))
        return 0;
    ComputeBarycentric(*tri[0], *tri[1], *tri[2], point0, bary0);
    ComputeBarycentric(*tri[0], *tri[1], *tri[2], point1, bary1);

    // The PC clips against the first negative coordinate in x/y/z order,
    // then checks the other two at that crossing. It does not re-clip.
    const float a[] = {bary0.x, bary0.y, bary0.z};
    const float b[] = {bary1.x, bary1.y, bary1.z};
    for (int i = 0; i < 3; ++i)
    {
        if (!(a[i] < 0.0f))
            continue;
        if (b[i] < 0.0f)
            return 0;

        const float t = static_cast<float>(a[i] / (double(a[i]) - b[i]));
        const double complement = 1.0 - t;
        for (int j = 0; j < 3; ++j)
        {
            if (j == i)
                continue;
            const float clipped = static_cast<float>(double(t) * b[j] + complement * a[j]);
            if (!(clipped >= 0.0f))
                return 0;
        }
        const float time = static_cast<float>(double(t) * time1 + complement * time0);
        if (time < minTime)
        {
            minTime = time;
            minPoint = static_cast<float>(complement) * point0 + t * point1;
        }
        return 1;
    }
    if (time0 < minTime)
    {
        minTime = time0;
        minPoint = point0;
    }
    return 1;
}

// @fnv 0x00eb8250
// src: GAMEBRYO_LIB 0x00eb8250
// pdb: NiOBBLeaf::FindIntersection | NiOBBLeaf.obj | retail, object-file gap fill, high
// pdb params: pVer0, pVer1, V, fDT, fTMin, pmin
// pdb locals: edge1, N, iResult, edge0, fC
int __cdecl NiOBBLeaf_FindIntersection(NiPoint3* const* edges, NiPoint3* const* tri,
                                       const NiPoint3& velocity, float duration, float& minTime, NiPoint3& minPoint)
{
    const NiPoint3 normal = (*tri[1] - *tri[0]).Cross(*tri[2] - *tri[0]);
    const float plane = normal.DotProduct(*tri[0]);
    // All three edges can improve the time; the first wins ties.
    int result = NiOBBLeaf_TestEdgeTri(*edges[0], *edges[1], tri, normal, plane, velocity, duration, minTime, minPoint);
    result |= NiOBBLeaf_TestEdgeTri(*edges[0], *edges[2], tri, normal, plane, velocity, duration, minTime, minPoint);
    result |= NiOBBLeaf_TestEdgeTri(*edges[1], *edges[2], tri, normal, plane, velocity, duration, minTime, minPoint);
    return result;
}

// Computes the earliest collision time and contact point between two physical objects using their shapes, velocities, and duration.
// @fnv 0x00eb83b0
// pdb: NiOBBLeaf::FindIntersection | NiOBBLeaf.obj | retail, call graph, high
int __cdecl ComputeContactTime(NiOBBLeaf* first, NiOBBLeaf* second, float* time, NiPoint3* point)
{
    const float duration = first->m_box.root->GetDeltaTime();
    const NiPoint3& v0 = first->m_box.root->GetSourceVelocity();
    const NiPoint3& v1 = second->m_box.root->GetSourceVelocity();
    float time0 = FLT_MAX;
    float time1 = FLT_MAX;
    NiPoint3 point0, point1;
    const int hit0 = NiOBBLeaf_FindIntersection(first->m_pWorldVertex, second->m_pWorldVertex,
                                               v0 - v1, duration, time0, point0);
    const int hit1 = NiOBBLeaf_FindIntersection(second->m_pWorldVertex, first->m_pWorldVertex,
                                               v1 - v0, duration, time1, point1);
    // Undo the relative motion in the frame of the triangle that was held still.
    if (hit0 && (!hit1 || time0 <= time1))
    {
        *time = time0;
        *point = point0 + time0 * v1;
    }
    else if (hit1)
    {
        *time = time1;
        *point = point1 + time1 * v0;
    }
    return hit0 || hit1;
}

// @fnv 0x00eb85d0
// src: GAMEBRYO_LIB 0x00eb85d0
// pdb: NiOBBLeaf::FaceFaceCollision | NiOBBLeaf.obj | retail, upstream name already matches, high
// pdb params: pTestLeaf, pkRoot0, pkRoot1, pkObj0, pkObj1, bCollision
// pdb locals: intr, iIntersects
int NiOBBLeaf::FaceFaceCollision(NiOBBLeaf* other, NiAVObject* root0, NiAVObject* root1,
                                 NiAVObject* object0, NiAVObject* object1, bool* hit)
{
    OBBCollisionRecord contact{};
    contact.root0 = root0;
    contact.root1 = root1;
    contact.object0 = object0;
    contact.object1 = object1;
    if (!ComputeContactTime(this, other, &contact.time, &contact.point))
        return 0;

    *hit = true;
    contact.vertices0 = m_pWorldVertex;
    contact.vertices1 = other->m_pWorldVertex;
    m_box.ComputeNormal(contact.point, contact.normal0);
    other->m_box.ComputeNormal(contact.point, contact.normal1);
    return NiOBBNode_CollisionCallback(&contact);
}

static void RefreshLeafBounds(NiOBBNode& node, NiAVObject* object, int stamp)
{
    if (stamp != node.m_uiChangeStamp)
    {
        node.m_box.Transform(object->m_kWorld);
        node.m_uiChangeStamp = stamp;
    }
}

// @fnv 0x00eb8680
// src: XBOX_PDB 0x00eb8680
// pdb: NiOBBLeaf::TestCollision | NiOBBLeaf.obj | retail, upstream name already matches, high
// pdb params: pTestNode, pkObj0, pkObj1, iMaxDepth, iTestMaxDepth, uiChangeStamp0, uiChangeStamp1
// pdb locals: iTMDm1
bool NiOBBLeaf::CompareTreeRecursive(NiOBBNode* other, NiAVObject* object0, NiAVObject* object1,
                                     int depth0, int depth1, int stamp0, int stamp1)
{
    RefreshLeafBounds(*this, object0, stamp0);
    RefreshLeafBounds(*other, object1, stamp1);
    if (!m_box.TestIntersection(other->m_box))
        return false;
    if (other->IsTerminalNode() || depth1 == 0 || (!other->m_pLeft && !other->m_pRight))
        return true;
    return CompareTreeRecursive(other->m_pLeft, object0, object1, depth0, depth1 - 1, stamp0, stamp1) ||
           CompareTreeRecursive(other->m_pRight, object0, object1, depth0, depth1 - 1, stamp0, stamp1);
}

// @fnv 0x00eb8790
// src: XBOX_PDB 0x00eb8790
// pdb: NiOBBLeaf::FindCollisions | NiOBBLeaf.obj | retail, upstream name already matches, high
// pdb params: pTestNode, pkRoot0, pkRoot1, pkObj0, pkObj1, iMaxDepth, iTestMaxDepth, uiChangeStamp0, uiChangeStamp1, bCollision
// pdb locals: ret
int NiOBBLeaf::Intersect(NiOBBNode* other, NiAVObject* root0, NiAVObject* root1,
                         NiAVObject* object0, NiAVObject* object1, int depth0, int depth1,
                         int stamp0, int stamp1, bool* hit)
{
    RefreshLeafBounds(*this, object0, stamp0);
    RefreshLeafBounds(*other, object1, stamp1);
    if (!m_box.TestIntersection(other->m_box))
        return 0;

    if (!other->IsTerminalNode())
    {
        if (depth1 != 0 && (other->m_pLeft || other->m_pRight))
        {
            int result = Intersect(other->m_pLeft, root0, root1, object0, object1,
                                   depth0, depth1 - 1, stamp0, stamp1, hit);
            if (result >= 1)
                return result;
            result = Intersect(other->m_pRight, root0, root1, object0, object1,
                               depth0, depth1 - 1, stamp0, stamp1, hit);
            return result >= 1 ? result : 0;
        }
    }
    else if (depth0 < 0 && depth1 < 0)
    {
        // Only an actual terminal node carries a world triangle.
        return FaceFaceCollision(static_cast<NiOBBLeaf*>(other), root0, root1, object0, object1, hit);
    }
    return NiOBBNode_BoxBoxCollision(other, root0, root1, object0, object1, hit);
}

// @fnv 0x00eb8930
// src: XBOX_PDB 0x00eb8930
// pdb: NiOBBLeaf::FindIntersections | NiOBBLeaf.obj | retail, upstream name already matches, high
// pdb params: origin, dir, pick, bIntersects, pObj, uiChangeStamp
// pdb locals: fTriParam2, fTriParam1, fLineParam, intersect, pRecord, v0, normal, v1
int NiOBBLeaf::TestChildren(const NiPoint3& origin, const NiPoint3& direction, NiPick* pick,
                            bool& intersects, NiAVObject* object, int stamp)
{
    RefreshLeafBounds(*this, object, stamp);
    NiPoint3 point;
    float distance, u, v;
    intersects = RayTriangleIntersector::IntersectRayTriangle(
        origin, direction, *m_pWorldVertex[0], *m_pWorldVertex[1], *m_pWorldVertex[2],
        pick->m_bFrontOnly != 0, point, distance, u, v);
    if (!intersects)
        return 0;

    NiPick::Record* record = pick->AddResult(object);
    record->m_intersect = point;
    record->m_fDistance = distance;
    if (pick->m_bReturnNormal)
    {
        const NiPoint3 edge0 = *m_pWorldVertex[1] - *m_pWorldVertex[0];
        const NiPoint3 edge1 = *m_pWorldVertex[2] - *m_pWorldVertex[0];
        NiPoint3 normal = edge0.Cross(edge1);
        normal.Unitize_004a0c10();
        record->m_normal = normal;
    }
    // The return value controls traversal; the out parameter reports the hit.
    return 0;
}
