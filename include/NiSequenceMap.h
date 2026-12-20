#pragma once
#include "NiLayoutCheck.h"
#include "NiPointer.h"
#include "NiTStringPointerMap.h"

class NiSequence;
using SequenceRef = NiPointer<NiSequence>;
using SequenceMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, const char*, SequenceRef>;
using SequencePointerMap = NiTPointerMap<const char*, SequenceRef>;
using SequenceStringMap = NiTStringTemplateMap<SequencePointerMap, SequenceRef>;
using SequenceTable = NiTStringPointerMap<SequenceRef>;

template<> SequenceTable::NiTStringPointerMap(unsigned int, bool);
template<> SequenceTable::~NiTStringPointerMap();
template<> void SequenceMapBase::RemoveAll();
template<> void SequenceMapBase::SetAt(const char* key, SequenceRef value);

FNV_NI_LAYOUT_CHECK(SequenceMapSize, sizeof(SequenceTable), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(SequenceMapEntrySize, sizeof(SequenceMapBase::EntryType), 12, 24);
