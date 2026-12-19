// fallout_shared/pathfinding/navmesharray.h: declares NavMeshCollection
#ifndef NAVMESHARRAY_H
#define NAVMESHARRAY_H

#include "navmesharray_decls.h"
#include "../../../include/PathingNavMeshes.h"
// @fnv 0x00464f60
// pdb: NavMeshArray::GetNavMeshByIndex | TESDataHandler.obj | debug, call graph, high
// pdb params: aiNavMeshIndex
NavMeshPtr NavMeshCollection::GetNavMeshAt(unsigned int aiNavMeshIndex)
{
    if (aiNavMeshIndex >= meshes.GetSize())
        return NavMeshPtr();
    return meshes.GetAt(aiNavMeshIndex);
}

// 00719b20 is shared with other four-byte array instantiations on Win32.
// The callback receives the stored handle first, the search key second.
template <>
unsigned BSSimpleArray<NavMeshPtr>::Find(const NavMeshPtr& value, unsigned start,
                                        bool (__cdecl* compare)(const NavMeshPtr&, const NavMeshPtr&))
{
    for (unsigned i = start; i < iSize; ++i)
        if (pBuffer && compare(pBuffer[i], value))
            return i;
    return ~0u;
}
#endif
