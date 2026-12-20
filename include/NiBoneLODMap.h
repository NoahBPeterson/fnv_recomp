#pragma once
#include "NiTPointerMap.h"
#include "NiLayoutCheck.h"

class NiNode;
using NodeMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, NiNode*, unsigned>;
using NodePointerMap = NiTPointerMap<NiNode*, unsigned>;

template<> NodeMapBase::NiTMapBase(unsigned);
template<> NodeMapBase::~NiTMapBase();
template<> NodePointerMap::NiTPointerMap(unsigned);
template<> NodePointerMap::~NiTPointerMap();
template<> void NodeMapBase::RemoveAll();
template<> void NodeMapBase::SetAt(NiNode*, unsigned);
template<> bool NodeMapBase::GetAt(NiNode*, unsigned&) const;

FNV_NI_LAYOUT_CHECK(BoneNodeMapSize, sizeof(NodePointerMap), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(BoneNodeItemSize, sizeof(NodeMapBase::EntryType), 12, 24);

using UsedLODMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, bool>;
using UsedLODMap = NiTPointerMap<unsigned, bool>;

template<> UsedLODMapBase::NiTMapBase(unsigned);
template<> UsedLODMapBase::~NiTMapBase();
template<> UsedLODMap::NiTPointerMap(unsigned);
template<> UsedLODMap::~NiTPointerMap();
template<> void UsedLODMapBase::RemoveAll();
template<> void UsedLODMapBase::SetAt(unsigned, bool);

FNV_NI_LAYOUT_CHECK(UsedLODMapSize, sizeof(UsedLODMap), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(UsedLODItemSize, sizeof(UsedLODMapBase::EntryType), 12, 16);
