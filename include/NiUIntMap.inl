#pragma once

#include "NiScalarMapInstances.inl"

// PC vtables 0106cf68 / 0106cf88, constructor 006e2080.
#ifndef _WIN64
static_assert(sizeof(NiTMapItem<unsigned, unsigned>) == 12, "PC unsigned map entry");
static_assert(sizeof(NiTMap<unsigned, unsigned>) == 16, "PC unsigned map");
#endif

FNV_INSTANTIATE_SCALAR_MAP(unsigned, unsigned);
