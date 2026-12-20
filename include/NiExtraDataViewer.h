#pragma once

#include "NiViewerStrings.h"

class NiExtraData;

// PC 00a7b580 emits only the extra data title and name, not the NiObject rows.
void GetExtraDataViewerStrings(const NiExtraData& data, NiViewerStringsArray* strings);
void GetVectorExtraDataViewerStrings(const NiExtraData& data, const float* values, NiViewerStringsArray* strings);
