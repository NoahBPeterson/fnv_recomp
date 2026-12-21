#define FNV64_NIPOINTER_INLINE_READS
#include "../../../include/NavMeshTriangle.h"
#include "../../../include/NiColorA.h"
#include "../../../include/PathingLOSMap.h"
#include "../../../include/NavMesh.h"
#include "../../../include/NiAVObject.h"
#include "../../../include/NiAlphaProperty.h"
#include "../../../include/NiMaterialProperty.h"
#include "../../../include/NiNode.h"
#include "../../../include/NiObject.h"
#include "../../../include/NiProperty.h"
#include "../../../include/NiSortAdjustNode.h"
#include "../../../include/NavMeshPtr.h"
#include "../../../include/NiColor.h"
#include "../../../include/NiUpdateData.h"

// src/fallout_shared/pathfinding/pathinglosmap.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/fallout shared/pathfinding/pathinglosmap.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

// Runs the destructor and, when flags has bit 0 set, frees the object with operator delete, then returns this.
// @fnv 0x006e1440
// pdb: PathingLOSMap::`scalar deleting destructor' | PathingLOSMap.obj | retail, vtable slot, high
void* PathingLOSMap::DestroyAndFree(unsigned int flags)
{
    this->PathingLOSMap::~PathingLOSMap();
    if (flags & 1)
        NiMemObject::operator delete(this, sizeof(PathingLOSMap));
    return this;
}

// Looks up aNavMeshID in the map at this+8 and returns a pointer into the buffer at this+0x18 offset by the stored offset, or null if not found.
// @fnv 0x006e1610
// pdb: PathingLOSMap::GetArrayForNavMesh | PathingLOSMap.obj | debug, object-file gap fill, medium
// pdb params: aNavMeshID
// pdb locals: ioffset
char* PathingLOSMap::GetTriangleScore(unsigned int aNavMeshID)
{
    unsigned int ioffset;
    if (NavMeshToOffsetMap.GetAt(aNavMeshID, ioffset))
        return pTriangleScores + ioffset;
    else
        return 0;
}

// Pathfind tests the bool returned in AL by GetAt (00853130).
// @fnv 0x006e1650
// pdb: PathingLOSMap::GetOffsetForNavMesh | PathingLOSMap.obj | debug, object-file gap fill, medium
// pdb params: aNavMeshID, aRetOffset
bool PathingLOSMap::GetMapValue(unsigned int uiKey, unsigned int& ruiValue)
{
    return NavMeshToOffsetMap.GetAt(uiKey, ruiValue);
}

// Returns the smaller of the two char arguments.
// @fnv 0x006e1f80
char MinChar(char a, char b)
{
    char result;
    if (a < b)
        result = a;
    else
        result = b;
    return result;
}

// Returns the larger of the two char arguments.
// @fnv 0x006e1fb0
char MaxChar(char acFirst, char acSecond)
{
    char c;
    if (acFirst > acSecond)
        c = acFirst;
    else
        c = acSecond;
    return c;
}

// @fnv 0x006e1fe0
void NiSortAdjustNode::SetArraySize(unsigned int aSize)
{
    m_kChildren.SetSize(aSize);
}

// Looks up aiNavMeshID in the map at offset 8 and returns whether GetAt found an entry.
// @fnv 0x006e2050
// pdb: PathingLOSMap::IsNavMeshInMap | PathingLOSMap.obj | debug, object-file run extension, low
// pdb params: aiNavMeshID
// pdb locals: idummy
bool PathingLOSMap::HasNavMeshEntry(unsigned int aiNavMeshID)
{
    unsigned int idummy;
    return NavMeshToOffsetMap.GetAt(aiNavMeshID, idummy);
}

// @fnv 0x006e1770
bool PathingLOSMap::GetUnseenNavMeshAndTriangle(NavMeshPtr* aRetNavMesh, unsigned short* aRetTriangle)
{
    if (!NavMeshes.iSize)
        return false;
    for (unsigned i = 0; i < iTotalTriangleCount; ++i)
    {
        if (pTriangleScores[i] <= 0 && GetNavMeshAndTriangleForIndex(i, aRetNavMesh, aRetTriangle))
            return true;
    }
    return false;
}

// @fnv 0x006e2000
void PathingLOSMap::ClampNonPositiveTextChars()
{
    for (unsigned i = 0; i < iTotalTriangleCount; ++i)
        if (pTriangleScores[i] <= 0)
            pTriangleScores[i] = 0x7f;
}

// @fnv 0x006e1470
// The buffer uses ordinary game storage, not the enclosing NiMemObject heap.
// Member destruction then releases the mesh array, map, and NiRefObject.
PathingLOSMap::~PathingLOSMap()
{
    delete[] pTriangleScores;
}

// @fnv 0x006e1500
// 00559450 dereferences the handle, 0084e3a0 reads the form ID and
// 00558200 reads the triangle array's size, not a Havok object count.
bool PathingLOSMap::BuildNavMeshMap(BSSimpleArray<NavMeshPtr>& navMeshes)
{
    iTotalTriangleCount = 0;
    for (unsigned i = 0; i < navMeshes.iSize; ++i)
    {
        const NavMeshPtr& mesh = navMeshes.pBuffer[i];
        NavMeshToOffsetMap.SetAt(mesh.m_pObject->iFormID, iTotalTriangleCount);
        iTotalTriangleCount += mesh.m_pObject->Triangles.iSize;
        NavMeshes.Add(mesh);
    }
    delete[] pTriangleScores;
    pTriangleScores = nullptr;
    pTriangleScores = new char[iTotalTriangleCount];
    for (unsigned i = 0; i < iTotalTriangleCount; ++i)
        pTriangleScores[i] = 0x7f;
    return true;
}

// @fnv 0x006e1670
// Offsets are starts, so only a strictly larger offset selects the prior mesh.
bool PathingLOSMap::GetNavMeshAndTriangleForIndex(unsigned aiIndex, NavMeshPtr* aRetNavMesh, unsigned short* aRetTriangle)
{
    unsigned previousOffset = 0;
    unsigned index = 0;
    for (; index < NavMeshes.iSize; ++index)
    {
        unsigned offset;
        if (!NavMeshToOffsetMap.GetAt(NavMeshes.pBuffer[index].m_pObject->iFormID, offset))
            return false;
        if (offset > aiIndex)
            break;
        previousOffset = offset;
    }
    if (!index)
        return false;
    *aRetTriangle = static_cast<unsigned short>(aiIndex - previousOffset);
    *aRetNavMesh = NavMeshes.pBuffer[index - 1];
    return true;
}




void* __cdecl BSTestObjects_CreateCircle(float, int, void*);
void* __cdecl BSTestObjects_CreateCappedCylinder(float, float, float, int, int, void*);
void __cdecl AddNoLightingPropertyRecurse(void*);
void __cdecl FUN_00b57e30(void*, int, int);
// This external call passes three trivial 12-byte vertices by value.  The
// shared NiPoint3 copy constructor must not change that calling sequence.
struct DebugTriangleVertex
{
    float components[3];
};
NiAVObject* __cdecl MakeTriangle(DebugTriangleVertex, DebugTriangleVertex, DebugTriangleVertex, const NiColorA*, int);

// @fnv 0x006e1800
// pdb: PathingLOSMap::CreateDebugGeometry | PathingLOSMap.obj | debug, object-file run extension, low
// pdb locals: ismallestVal, UpdateData, pLOSGeometry, spAlphaProp, spmat, ilargestVal, i, cscore, verts, spmesh, ustriangle, fgreenvalue, colora, ptriangle, fredvalue, spTri, v, pcenterCylinder, pradiusDebugGeometry, color, pradiusCircle
NiSortAdjustNode* PathingLOSMap::CreateSortAdjustNode()
{
    NiSortAdjustNode* rootNode = new NiSortAdjustNode(0);
    NiPointer<NiAlphaProperty> spA(new NiAlphaProperty());
    spA->NiAlphaProperty_SetAlphaBlending(true);
    NiPointer<NiMaterialProperty> spB(new NiMaterialProperty());
    spB->NiMaterialProperty_SetEmittance((const NiColor*)&NiPoint3(1.0f, 1.0f, 1.0f));
    spB->NiMaterialProperty_SetAlpha(0.75f);
    rootNode->NiAVObject::AttachProperty((NiObject*)(NiAlphaProperty*)spA);
    rootNode->NiAVObject::AttachProperty((NiObject*)(NiMaterialProperty*)spB);

    char highest = (char)0x81;
    char low = (char)0x7f;
    for (unsigned int i = 0; i < iTotalTriangleCount; ++i)
    {
        char c = pTriangleScores[i];
        if (c == 0x7f)
            continue;
        highest = MaxChar(highest, c);
        low = MinChar(low, c);
    }

    rootNode->SetArraySize(iTotalTriangleCount + 10);

    for (unsigned int j = 0; j < iTotalTriangleCount; ++j)
    {
        NavMeshPtr p2;
        unsigned short p0;
        if (!GetNavMeshAndTriangleForIndex(j, &p2, &p0))
            continue;
        char a = pTriangleScores[j];
        if (a == 0x7f)
            continue;
        float p = (a < 0) ? ((float)a / low * 0.5 + 0.5) : 0.0;
        float h1 = (a > 0) ? ((float)a / highest * 0.5 + 0.5) : 0.0;
        NiColorA h0(p, h1, 0.0f, 0.75f);
        NiPoint3 cf[3];
        NavMeshTriangle* h = p2->GetTriangle(p0);
        if (!h->GetFlag(0x20))
        {
            for (unsigned int k = 0; k < 3; ++k)
            {
                cf[k] = p2->GetVertex_0068f0a0(h->GetVert_005582d0(k));
                cf[k].z += 5.0;
            }
            NiPointer<NiAVObject> spC(MakeTriangle(*(DebugTriangleVertex*)&cf[0], *(DebugTriangleVertex*)&cf[1], *(DebugTriangleVertex*)&cf[2], &h0, 1));
            rootNode->AttachChildInAvailableSlot(spC, 1);
        }
    }

    if (this->fRadius != 0.0)
    {
        NiSortAdjustNode* p4 = new NiSortAdjustNode(0);
        NiColorA vec(1.0f, 1.0f, 0.0f, 0.5f);
        for (unsigned int m = 0; m < 5; ++m)
        {
            void* ac = BSTestObjects_CreateCircle(this->fRadius, 0x24, &vec);
            ((NiAVObject*)ac)->NiAVObject_SetTranslate_004bc1f0(Center.x, Center.y, (float)((double)m * 25.0 + Center.z));
            p4->AttachChildInAvailableSlot((NiAVObject*)ac, 1);
        }
        void* ac1 = BSTestObjects_CreateCappedCylinder(16.0f, 16.0f, 400.0f, 10, 10, &vec);
        ((NiSortAdjustNode*)ac1)->NiAVObject_SetTranslate(Center);
        p4->AttachChildInAvailableSlot((NiAVObject*)ac1, 1);
        AddNoLightingPropertyRecurse(p4);
        FUN_00b57e30(p4, 0, 0);
        rootNode->AttachChildInAvailableSlot((NiAVObject*)p4, 1);
    }

    rootNode->UpdateProperties();
    NiUpdateData updateData(0.0f, false, false);
    rootNode->Update(updateData);
    return rootNode;
}
