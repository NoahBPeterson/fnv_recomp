#pragma once

#include "NiPointer.h"
#include "NiTArray.h"

class NiShaderConstantMapEntry;
using NiShaderEntryPtr = NiPointer<NiShaderConstantMapEntry>;
using NiShaderEntryArray = NiTArray<NiShaderEntryPtr, NiTNewInterface<NiShaderEntryPtr>>;

// PC 00E86F40: shared by the map's two object arrays and AddFirstEmpty.
template<> void NiShaderEntryArray::SetAt(unsigned int, const NiShaderEntryPtr&);
