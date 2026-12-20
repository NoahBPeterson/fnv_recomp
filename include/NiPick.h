#pragma once

#include "NiAVObject.h"
#include "NiPoint2.h"
#include "NiPoint3.h"
#include "NiTMallocInterface.h"
#include "NiTPrimitiveArray.h"

class NiNode;
class NiPickResults;
class PickRecord;
class PickNode;
class NiPoint3;

// pdb: class NiPick, size 0x34, 13 members
class NiPick
{
public:
    enum PickType { FIND_ALL = 0, FIND_FIRST = 1 };
    enum SortType { SORT = 0, NO_SORT = 1 };
    enum IntersectType { BOUND_INTERSECT = 0, TRIANGLE_INTERSECT = 1 };
    enum CoordinateType { MODEL_COORDINATES = 0, WORLD_COORDINATES = 1 };

    class Record
    {
    public:
        explicit Record(NiAVObject* object);
        void SetObject(NiAVObject* object);
        static void* operator new(size_t size) noexcept;
        static void operator delete(void* pointer) noexcept;

        NiPointer<NiAVObject> m_spObject; // src: XBOX_RETAIL_PDB +0x0 (old: m_pReferencedObject)
        NiPointer<NiNode> m_spProxyParent; // src: XBOX_RETAIL_PDB +0x4 (old: m_pParentNode)
        NiPoint3 m_intersect; // src: XBOX_RETAIL_PDB +0x8 (old: m_vPoint)
        float m_fDistance; // src: XBOX_RETAIL_PDB +0x14 (old: m_fHitDistance)
        unsigned short m_usTriangleIndex; // src: XBOX_RETAIL_PDB +0x18 (old: m_usFlags)
        unsigned short m_usVertexIndex[3]; // src: XBOX_RETAIL_PDB +0x1a (old: m_ausPadding)
        float m_texture[2];
        NiPoint3 m_normal; // src: XBOX_RETAIL_PDB +0x28 (old: m_vHitNormal)
        float m_color[4]; // src: XBOX_RETAIL_PDB +0x34 (old: m_kDiffuseColor)

        NiAVObject* AnimatingText_GetFullText();
        const NiPoint2* FUN_00891170();
    };

    class Results : public NiTPrimitiveArray<Record*>
    {
    public:
        // The array retains allocated records across picks. Only the first
        // m_uiValidCount entries describe the current pick.
        unsigned int m_uiValidCount;

        Results(unsigned int initialSize, unsigned int growBy);
        ~Results() override;
        Results(const Results&) = delete;
        Results& operator=(const Results&) = delete;
        Record* AddNew(NiAVObject* object);
        Record* ProcessArray_GetItem(unsigned int);
        void SortResults();
        void FindClosest();
    };

    unsigned int m_ePickType; // src: XBOX_RETAIL_PDB +0x0 (old: pickType)
    unsigned int m_eSortType; // src: XBOX_RETAIL_PDB +0x4 (old: sortType)
    unsigned int m_eIntersectType; // src: XBOX_RETAIL_PDB +0x8 (old: intersectType)
    unsigned int m_eCoordinateType; // src: XBOX_RETAIL_PDB +0xc (old: coordinateType)
    unsigned char m_bFrontOnly; // src: XBOX_RETAIL_PDB +0x10 (old: frontOnly)
    unsigned char m_bObserveAppCullFlag; // src: XBOX_RETAIL_PDB +0x11 (old: returnNormals)
    unsigned char returnTextures;
    unsigned char returnColors;
    NiPointer<NiAVObject> m_spRoot; // +0x14
    Results m_pickResults; // +0x18
    Record* m_pLastAddedRecord; // +0x2c
    unsigned char m_bReturnTexture; // src: XBOX_RETAIL_PDB +0x30 (old: flags30)
    unsigned char m_bReturnNormal; // src: XBOX_RETAIL_PDB +0x31 (old: flags31)
    unsigned char m_bReturnSmoothNormal; // src: XBOX_RETAIL_PDB +0x32 (old: flags32)
    unsigned char m_bReturnColor; // src: XBOX_RETAIL_PDB +0x33 (old: flags33)

    NiPick();
    NiPick(int initialSize, int growBy);
    ~NiPick();
    Record* AddResult(NiAVObject* object)
    {
        return m_pickResults.AddNew(object);
    }
    NiAVObject* GetRoot() const
    {
        return m_spRoot.m_pObject;
    }
    void SetTarget_00705fc0(NiAVObject*);
    void SetTarget_00705fc0(void*);
    void SetTarget_00705fc0(PickNode*);
    void SetByteAtOffset17(bool);
    void SetByteAtOffset17(int);
    bool FUN_00e98e20(const NiPoint3&, const NiPoint3&, bool);
    bool FUN_00e98e20(const NiPoint3&, const NiPoint3&, int);
    bool FUN_00e98e20(NiPoint3*, NiPoint3*, int);
    bool FUN_00e98e20(NiPoint3&, NiPoint3&, bool);
    Results* FUN_00500940();
    PickRecord* FUN_00500940(unsigned int);
    void FUN_006ecd40(int);
    void FUN_006ecd40(unsigned int);
    void SetByteAtOffset30(bool);
    void SetByteAtOffset30(int);
    bool PerformPick(const NiPoint3&, const NiPoint3&, bool);
    NiAVObject* AnimatingText_GetFullText();
    const NiPoint2* FUN_00891170();
    Record* ProcessArray_GetItem(unsigned int);
    NiPickResults* GetResults();
    void RadioEntry_Data_SetLastSignalStrength(bool bValue);
    void* ScalarDeletingDestructor(unsigned int flags);
    void InvokeCallbacks();
    void FindHighestPriorityCallback();
    void Clear() throw();
};
