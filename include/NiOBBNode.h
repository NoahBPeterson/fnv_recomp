#pragma once

#include "NiOBBox.h"
#include "NiOBBContact.h"

class NiPick;

// PC tables 010F1B58 and 010F1B70 share this five-slot interface.
class NiOBBNode
{
public:
    NiOBBNode() = default;
    NiOBBNode(NiOBBRoot* root, unsigned short count, const unsigned short* indices,
              const NiPoint3* vertices, NiPoint3* world, int binSize);
    NiOBBNode(const NiOBBNode&) = delete;
    NiOBBNode& operator=(const NiOBBNode&) = delete;
    static void* operator new(size_t size);
    static void operator delete(void* memory) noexcept;

    virtual ~NiOBBNode();
    virtual bool IsTerminalNode();
    virtual bool CompareTreeRecursive(NiOBBNode* other, NiAVObject* object0, NiAVObject* object1,
                                      int depth0, int depth1, int stamp0, int stamp1);
    virtual int Intersect(NiOBBNode* other, NiAVObject* root0, NiAVObject* root1,
                          NiAVObject* object0, NiAVObject* object1, int depth0, int depth1,
                          int stamp0, int stamp1, bool* hit);
    virtual int TestChildren(const NiPoint3& origin, const NiPoint3& direction, NiPick* pick,
                             bool& intersects, NiAVObject* object, int stamp);

    NiOBBox m_box;
    NiOBBNode* m_pLeft = nullptr;
    NiOBBNode* m_pRight = nullptr;
    int m_uiChangeStamp = 0;

    bool HasChildren();
    int NiOBBNode_BoxBoxCollision(NiOBBNode* other, NiAVObject* root0, NiAVObject* root1,
                                  NiAVObject* object0, NiAVObject* object1, bool* hit);
    void ComputeWeightedCovariance(NiMatrix3& covariance, const unsigned short* indices, const NiPoint3* vertices,
                                   const float* area, const NiPoint3* centroid, int first, int last, const int* order);
    void ComputeBox(NiOBBRoot* root, const unsigned short* indices, const NiPoint3* vertices,
                    const float* area, const NiPoint3* centroid, int first, int last, const int* order);
    void DivideTriangles(const NiPoint3* centroid, int first, int last, const int* order,
                         int& left, int& right, int* scratch);
    void BuildNode(NiOBBRoot* root, const unsigned short* indices, const NiPoint3* vertices, NiPoint3* world,
                   const float* area, const NiPoint3* centroid, int first, int last, int* order, int* scratch, int binSize);
};

class NiOBBLeaf : public NiOBBNode
{
public:
    NiOBBLeaf(NiOBBRoot* root, const unsigned short* indices, const NiPoint3* vertices,
              NiPoint3* world, unsigned short triangle);
    bool IsTerminalNode() override;
    bool CompareTreeRecursive(NiOBBNode*, NiAVObject*, NiAVObject*, int, int, int, int) override;
    int Intersect(NiOBBNode*, NiAVObject*, NiAVObject*, NiAVObject*, NiAVObject*, int, int, int, int, bool*) override;
    int TestChildren(const NiPoint3&, const NiPoint3&, NiPick*, bool&, NiAVObject*, int) override;
    int FaceFaceCollision(NiOBBLeaf* other, NiAVObject* root0, NiAVObject* root1,
                          NiAVObject* object0, NiAVObject* object1, bool* hit);
    NiPoint3* m_pWorldVertex[3];
};

#if !defined(_WIN64)
static_assert(sizeof(NiOBBNode) == 0x8c && offsetof(NiOBBNode, m_box) == 4 &&
              offsetof(NiOBBNode, m_pLeft) == 0x80 && offsetof(NiOBBNode, m_pRight) == 0x84 &&
              offsetof(NiOBBNode, m_uiChangeStamp) == 0x88, "PC OBB node layout");
static_assert(sizeof(NiOBBLeaf) == 0x98 && offsetof(NiOBBLeaf, m_pWorldVertex) == 0x8c, "PC OBB leaf layout");
#endif
