#pragma once
#include "BSSimpleArray.h"
#include "NavMeshPtr.h"
#include "NiLayoutCheck.h"
#include "NiPoint3.h"
#include "NiRefObject.h"
#include "NiTMap.h"
#include <stddef.h>

class NiSortAdjustNode;

// pdb: class PathingLOSMap, size 0x50, bases: NiRefObject, 11 members
class PathingLOSMap : public NiRefObject
{
public:
    NiTMap<unsigned, unsigned> NavMeshToOffsetMap;
    char* pTriangleScores;
    BSSimpleArray<NavMeshPtr> NavMeshes;
    unsigned int iTotalTriangleCount;
    unsigned int iTotalTrianglesSeen;
    unsigned int iTotalTrianglesUnseen;
    signed char flag38;
    signed char flag39;
    NiPoint3 Center;
    float fRadius;
    float fSightRadius;

    PathingLOSMap(NiPoint3 aCenter, float afRadius);
    virtual ~PathingLOSMap();
    PathingLOSMap(const PathingLOSMap&) = delete;
    PathingLOSMap& operator=(const PathingLOSMap&) = delete;

    void* DestroyAndFree(unsigned int flags);
    bool BuildNavMeshMap(BSSimpleArray<NavMeshPtr>& navMeshes);
    char* GetTriangleScore(unsigned int aNavMeshID);
    float GetRatio() const;
    bool GetMapValue(unsigned int uiKey, unsigned int& ruiValue);
    char GetLOSValue(unsigned int aiOffset, unsigned short aOffset);
    bool GetNavMeshAndTriangleForIndex(unsigned int aiIndex, NavMeshPtr* aRetNavMesh, unsigned short* aRetTriangle);
    bool GetUnseenNavMeshAndTriangle(NavMeshPtr* aRetNavMesh, unsigned short* aRetTriangle);
    NiSortAdjustNode* CreateSortAdjustNode();
    void ClampNonPositiveTextChars();
    bool HasNavMeshEntry(unsigned int aiNavMeshID);
};

FNV_NI_LAYOUT_CHECK(LOSMapSize, sizeof(PathingLOSMap), 0x50, 0x78);
FNV_NI_LAYOUT_CHECK(LOSOffsets, offsetof(PathingLOSMap, NavMeshToOffsetMap), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(LOSScores, offsetof(PathingLOSMap, pTriangleScores), 0x18, 0x30);
FNV_NI_LAYOUT_CHECK(LOSMeshes, offsetof(PathingLOSMap, NavMeshes), 0x1c, 0x38);
FNV_NI_LAYOUT_CHECK(LOSCount, offsetof(PathingLOSMap, iTotalTriangleCount), 0x2c, 0x50);
FNV_NI_LAYOUT_CHECK(LOSFlags, offsetof(PathingLOSMap, flag38), 0x38, 0x5c);
FNV_NI_LAYOUT_CHECK(LOSCenter, offsetof(PathingLOSMap, Center), 0x3c, 0x60);
FNV_NI_LAYOUT_CHECK(LOSRadius, offsetof(PathingLOSMap, fRadius), 0x48, 0x6c);
