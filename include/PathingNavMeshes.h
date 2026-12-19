#pragma once

#include "BSSimpleArray.h"
#include "NavMeshPtr.h"

namespace fnv_006d91d0 {
bool Pathing_GetAllLoadedNavmeshes(BSSimpleArray<NavMeshPtr>* apRetNavMeshes);
}

bool __cdecl NavMeshPtrEqual(const NavMeshPtr& left, const NavMeshPtr& right);

template <>
unsigned BSSimpleArray<NavMeshPtr>::Find(const NavMeshPtr& value, unsigned start,
                                        bool (__cdecl* compare)(const NavMeshPtr&, const NavMeshPtr&));
