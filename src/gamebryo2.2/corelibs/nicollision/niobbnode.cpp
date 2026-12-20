#include "NiOBBNode.h"
#include "NiAVObject.h"
#include "NiCollisionData.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_allocator.h"
#include <cmath>
#include <new>

namespace
{
NiPoint3 Difference(NiPoint3 left, const NiPoint3& right)
{
    left.x -= right.x;
    left.y -= right.y;
    left.z -= right.z;
    return left;
}

void Refresh(NiOBBNode& node, NiAVObject* object, int stamp)
{
    if (node.m_uiChangeStamp != stamp)
    {
        node.m_box.Transform(object->m_kWorld);
        node.m_uiChangeStamp = stamp;
    }
}

bool Stationary(const NiPoint3& v)
{
    return v.x == 0 && v.y == 0 && v.z == 0;
}
}

void* NiOBBNode::operator new(size_t size)
{
    return g_memoryManager.Allocate(static_cast<unsigned>(size));
}

void NiOBBNode::operator delete(void* memory) noexcept
{
    g_memoryManager.Deallocate(memory);
}

// @fnv 0x00eb8ab0 (deleting destructor at 00EB6B50)
NiOBBNode::~NiOBBNode()
{
    if (m_pLeft)
    {
        delete m_pLeft;
        delete m_pRight;
    }
}

bool NiOBBNode::IsTerminalNode()
{
    return false;
}

// @fnv 0x00eb6b70
bool NiOBBNode::HasChildren()
{
    return m_pLeft || m_pRight;
}

// @fnv 0x00eba1b0
NiOBBNode::NiOBBNode(NiOBBRoot* root, unsigned short count, const unsigned short* indices,
                     const NiPoint3* vertices, NiPoint3* world, int binSize)
{
    auto* area = static_cast<float*>(_NiMalloc_00aa1070(count * sizeof(float)));
    auto* centroid = static_cast<NiPoint3*>(g_memoryManager.Allocate(count * sizeof(NiPoint3)));
    // PC geometry setup increments a 16-bit cursor once per index.
    unsigned short cursor = 0;
    for (unsigned short i = 0; i < count; ++i)
    {
        const NiPoint3& a = vertices[indices[cursor++]];
        const NiPoint3& b = vertices[indices[cursor++]];
        const NiPoint3& c = vertices[indices[cursor++]];
        const NiPoint3 normal = Difference(b, a).Cross(Difference(c, a));
        area[i] = 0.5f * static_cast<float>(std::sqrt(static_cast<double>(normal.DotProduct(normal))));
        ::new (centroid + i) NiPoint3(a);
        centroid[i] += b;
        centroid[i] += c;
        centroid[i] *= 1.0f / 3.0f;
    }
    auto* order = static_cast<int*>(_NiMalloc_00aa1070(count * sizeof(int)));
    for (int i = 0; i < count; ++i)
        order[i] = i;
    auto* scratch = static_cast<int*>(_NiMalloc_00aa1070(count * sizeof(int)));
    BuildNode(root, indices, vertices, world, area, centroid, 0, count - 1, order, scratch, binSize);
    _NiFree_00aa10f0(scratch);
    _NiFree_00aa10f0(order);
    g_memoryManager.Deallocate(centroid);
    _NiFree_00aa10f0(area);
}

// @fnv 0x00eb8ae0
void NiOBBNode::ComputeWeightedCovariance(NiMatrix3& covariance, const unsigned short* indices,
    const NiPoint3* vertices, const float* area, const NiPoint3* centroid, int first, int last, const int* order)
{
    float total = 0, sums[3][3] = {};
    NiPoint3 center = NiPoint3::ZERO;
    for (int i = first; i <= last; ++i)
    {
        const int t = order[i];
        const NiPoint3& c = centroid[t];
        const unsigned short* face = indices + 3 * t;
        const NiPoint3& p = vertices[face[0]];
        const NiPoint3& q = vertices[face[1]];
        const NiPoint3& r = vertices[face[2]];
        const float weight = area[t];
        total += weight;
        NiPoint3 contribution = c;
        contribution *= weight;
        center += contribution;
        for (int j = 0; j < 3; ++j)
            for (int k = j; k < 3; ++k)
            {
                const double product = double(c.components[j]) * c.components[k] +
                                       double(p.components[j]) * p.components[k] +
                                       double(q.components[j]) * q.components[k] +
                                       double(r.components[j]) * r.components[k];
                sums[j][k] = static_cast<float>(sums[j][k] + product * weight);
            }
    }

    const float inverse = 1.0f / total;
    const float factor = 0.25f * inverse;
    center *= inverse;
    m_box.local.m_kCenter = center;
    for (int j = 0; j < 3; ++j)
        for (int k = j; k < 3; ++k)
            covariance.m_pEntry[j][k] = covariance.m_pEntry[k][j] =
                static_cast<float>(double(factor) * sums[j][k] - double(center.components[j]) * center.components[k]);
}

// @fnv 0x00eb94e0
void NiOBBNode::ComputeBox(NiOBBRoot* root, const unsigned short* indices, const NiPoint3* vertices,
    const float* area, const NiPoint3* centroid, int first, int last, const int* order)
{
    NiBox& box = m_box.local;
    NiMatrix3 covariance;
    float eigenvalue[3];
    ComputeWeightedCovariance(covariance, indices, vertices, area, centroid, first, last, order);
    covariance.EigenSolveSymmetric(eigenvalue, box.m_akAxis);
    float lower[3] = {}, upper[3] = {};
    for (int i = first; i <= last; ++i)
    {
        const unsigned short* face = indices + 3 * order[i];
        for (int j = 0; j < 3; ++j)
        {
            const NiPoint3 delta = Difference(vertices[face[j]], box.m_kCenter);
            for (int k = 0; k < 3; ++k)
            {
                const float projection = delta.Dot(box.m_akAxis[k]);
                if (projection < lower[k])
                    lower[k] = projection;
                else if (projection > upper[k])
                    upper[k] = projection;
            }
        }
    }
    NiPoint3 offset = NiPoint3::ZERO;
    for (int k = 0; k < 3; ++k)
    {
        box.m_afExtent[k] = (upper[k] - lower[k]) * 0.5f;
        NiPoint3 delta = box.m_akAxis[k];
        delta *= (upper[k] + lower[k]) * 0.5f;
        offset += delta;
    }
    box.m_kCenter += offset;
    NiTransform identity;
    identity.ResetToIdentity();
    m_box.Transform(identity);
    m_box.root = root;
}

// @fnv 0x00eb8dc0
void NiOBBNode::DivideTriangles(const NiPoint3* centroid, int first, int last, const int* order,
                                int& left, int& right, int* scratch)
{
    const int middle = (first + last) / 2;
    for (const NiPoint3& axis : m_box.local.m_akAxis)
    {
        left = first - 1;
        right = last + 1;
        for (int i = first; i <= last; ++i)
        {
            const int t = order[i];
            const float projection = Difference(centroid[t], m_box.local.m_kCenter).Dot(axis);
            if (projection > 0 || (!(projection < 0) && i <= middle))
                scratch[++left] = t;
            else
                scratch[--right] = t;
        }
        if (left >= first && right <= last)
            return;
    }
    left = middle;
    right = middle + 1;
    for (int i = first; i <= last; ++i)
        scratch[i] = order[i];
}

// @fnv 0x00eb9fa0
void NiOBBNode::BuildNode(NiOBBRoot* root, const unsigned short* indices, const NiPoint3* vertices,
    NiPoint3* world, const float* area, const NiPoint3* centroid, int first, int last,
    int* order, int* scratch, int binSize)
{
    ComputeBox(root, indices, vertices, area, centroid, first, last, order);
    if (last - first < binSize)
    {
        m_pLeft = m_pRight = nullptr;
        return;
    }
    int left, right;
    DivideTriangles(centroid, first, last, order, left, right, scratch);
    // At the next level the input and partition workspaces trade places.
    auto buildChild = [&](NiOBBNode*& child, int start, int end)
    {
        if (start < end)
        {
            child = new NiOBBNode;
            child->BuildNode(root, indices, vertices, world, area, centroid, start, end, scratch, order, binSize);
        }
        else if (start == end)
            child = new NiOBBLeaf(root, indices, vertices, world, static_cast<unsigned short>(scratch[start]));
    };
    buildChild(m_pLeft, first, left);
    buildChild(m_pRight, right, last);
}

// @fnv 0x00eb9a50
int __stdcall NiOBBNode_CollisionCallback(OBBCollisionRecord* record)
{
    auto handler = [](NiAVObject* root, NiAVObject* object) -> NiOBBCollideCallback
    {
        if (!root)
            return nullptr;
        auto* data = static_cast<NiCollisionData*>(root->m_spCollisionObject.m_pObject);
        if (!data)
            data = static_cast<NiCollisionData*>(object->m_spCollisionObject.m_pObject);
        return data ? data->m_pfnCollideCallback : nullptr;
    };
    int first = 0, second = 0;
    if (auto callback = handler(record->root0, record->object0))
        first = callback(record);
    if (auto callback = handler(record->root1, record->object1))
    {
        // The PC caller reverses the roots and normals only, even for triangle contacts.
        NiAVObject* root = record->root0;
        record->root0 = record->root1;
        record->root1 = root;
        const NiPoint3 normal = record->normal0;
        record->normal0 = record->normal1;
        record->normal1 = normal;
        second = callback(record);
    }
    if (first == 2 || second == 2)
        return 2;
    return first || second;
}

// @fnv 0x00eb9b00
int NiOBBNode::NiOBBNode_BoxBoxCollision(NiOBBNode* other, NiAVObject* root0, NiAVObject* root1,
    NiAVObject* object0, NiAVObject* object1, bool* hit)
{
    OBBCollisionRecord contact;
    contact.root0 = root0;
    contact.root1 = root1;
    contact.object0 = object0;
    contact.object1 = object1;
    contact.vertices0 = contact.vertices1 = nullptr;
    if (Stationary(m_box.root->GetSourceVelocity()) && Stationary(other->m_box.root->GetSourceVelocity()))
    {
        contact.time = 0;
        contact.point = m_box.world.m_kCenter;
        contact.point += other->m_box.world.m_kCenter;
        contact.point *= 0.5f;
    }
    else if (!m_box.FindIntersection(other->m_box, contact.time, contact.point))
        return 0;
    *hit = true;
    m_box.ComputeNormal(contact.point, contact.normal0);
    other->m_box.ComputeNormal(contact.point, contact.normal1);
    return NiOBBNode_CollisionCallback(&contact);
}

// @fnv 0x00eb9430
int NiOBBNode::TestChildren(const NiPoint3& origin, const NiPoint3& direction, NiPick* pick,
                            bool& intersects, NiAVObject* object, int stamp)
{
    Refresh(*this, object, stamp);
    if (!m_box.TestIntersection(origin, direction))
        return 0;
    if (m_pLeft)
    {
        int result = m_pLeft->TestChildren(origin, direction, pick, intersects, object, stamp);
        if (result >= 1)
            return result;
    }
    if (m_pRight)
    {
        int result = m_pRight->TestChildren(origin, direction, pick, intersects, object, stamp);
        if (result >= 1)
            return result;
    }
    return 0;
}

// @fnv 0x00eb9180
bool NiOBBNode::CompareTreeRecursive(NiOBBNode* other, NiAVObject* object0, NiAVObject* object1,
    int depth0, int depth1, int stamp0, int stamp1)
{
    if (!other)
        return false;
    Refresh(*this, object0, stamp0);
    Refresh(*other, object1, stamp1);
    if (!m_box.TestIntersection(other->m_box))
        return false;
    if (!depth0 || !depth1)
        return true;
    if (IsTerminalNode())
    {
        if (other->IsTerminalNode() || !other->HasChildren())
            return true;
        return CompareTreeRecursive(other->m_pLeft, object0, object1, depth0, depth1 - 1, stamp0, stamp1) ||
               CompareTreeRecursive(other->m_pRight, object0, object1, depth0, depth1 - 1, stamp0, stamp1);
    }
    if (!m_pLeft || !m_pRight)
        return true;
    if (other->IsTerminalNode())
        return m_pLeft->CompareTreeRecursive(other, object0, object1, depth0 - 1, depth1, stamp0, stamp1) ||
               m_pRight->CompareTreeRecursive(other, object0, object1, depth0 - 1, depth1, stamp0, stamp1);
    auto compare = [&](NiOBBNode* a, NiOBBNode* b)
    {
        return a->CompareTreeRecursive(b, object0, object1, depth0 - 1, depth1 - 1, stamp0, stamp1);
    };
    return compare(m_pLeft, other->m_pLeft) || compare(m_pLeft, other->m_pRight) ||
           compare(m_pRight, other->m_pLeft) || compare(m_pRight, other->m_pRight);
}

// @fnv 0x00eb9cc0
int NiOBBNode::Intersect(NiOBBNode* other, NiAVObject* root0, NiAVObject* root1, NiAVObject* object0,
    NiAVObject* object1, int depth0, int depth1, int stamp0, int stamp1, bool* hit)
{
    if (!other)
        return 0;
    Refresh(*this, object0, stamp0);
    Refresh(*other, object1, stamp1);
    if (!m_box.TestIntersection(other->m_box))
        return 0;
    if (depth0 && depth1)
    {
        auto visit = [&](NiOBBNode* a, NiOBBNode* b, int da, int db)
        {
            return a->Intersect(b, root0, root1, object0, object1, da, db, stamp0, stamp1, hit);
        };
        if (IsTerminalNode())
        {
            if (!other->IsTerminalNode() && other->HasChildren())
            {
                int result = visit(this, other->m_pLeft, depth0, depth1 - 1);
                if (result < 1)
                    result = visit(this, other->m_pRight, depth0, depth1 - 1);
                return result >= 1 ? result : 0;
            }
        }
        else if (m_pLeft && m_pRight)
        {
            int result = visit(m_pLeft, other, depth0 - 1, depth1);
            if (result < 1)
                result = visit(m_pRight, other, depth0 - 1, depth1);
            return result >= 1 ? result : 0;
        }
    }
    return NiOBBNode_BoxBoxCollision(other, root0, root1, object0, object1, hit);
}
