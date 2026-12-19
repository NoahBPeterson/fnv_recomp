#pragma once

#include "BSSimpleArray.h"
#include "NavMeshPtr.h"
#include "NiLayoutCheck.h"

class NavMeshCollection
{
public:
    // 004694e0 constructs the array at offset zero. 00464f60 copies a
    // retained handle from that array; this is not a NavMesh** buffer.
    BSSimpleArray<NavMeshPtr> meshes;

    NavMeshCollection();
    NavMeshPtr GetNavMeshAt(unsigned int aiNavMeshIndex);
    void AppendNavMesh(NiPointer<NavMesh> mesh);
    unsigned int FUN_0044ddc0();
    NavMeshPtr& FUN_00877a30(unsigned int i);
    void RemoveAndCollect(unsigned int index);
};

FNV_NI_LAYOUT_CHECK(NavMeshCollectionSize, sizeof(NavMeshCollection), 0x10, 0x18);
