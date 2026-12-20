#pragma once

class NiSkinInstance;
class NiTransform;

void __cdecl _NiAlignedFree(void* pvMem);

namespace FnvSkin
{
    bool MatricesCurrent(const NiSkinInstance& skin, unsigned frame, unsigned rows);
    bool UpdateMatrices(NiSkinInstance& skin, const NiTransform& world, unsigned frame,
                        bool transpose, unsigned rows, bool palettized);
}
