// PC mesh viewer virtuals (slot 24). Preserve parent-first order and
// pass each formatted line to the same owning array used by NiObject.
#include "NiViewerStrings.h"
#include "NiAdditionalGeometryData.h"
#include "NiTriShapeData.h"
#include "NiTriStripsData.h"
#include "NiRTTI.h"

// @fnv 0x00a688b0
void NiGeometryData::GetViewerStrings(NiViewerStringsArray* lines)
{
    NiObject::GetViewerStrings(lines);
    AppendViewerString(*lines, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("m_usVertices", m_usVertices));
    AppendViewerString(*lines, NiGetViewerString_00a7d5a0("m_pkVertex", m_pkVertex));
    AppendViewerString(*lines, NiGetViewerString_00a7d5a0("m_pkNormal", m_pkNormal));
    AppendViewerString(*lines, NiGetViewerString_00a7d4d0("NormalBinormalTangent", m_usDataFlags & NBT_METHOD_MASK));
    AppendViewerString(*lines, m_kBound.GetViewerString_00a7fb20("m_kBound"));
    AppendViewerString(*lines, NiGetViewerString_00a7d5a0("m_pkColor", m_pkColor));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("Num Texture Sets", m_usDataFlags & TEXTURE_SET_MASK));
    AppendViewerString(*lines, NiGetViewerString_00a7d5a0("m_pkTexture", m_pkTexture));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("m_usDirtyFlags", m_usDirtyFlags));
    AppendViewerString(*lines, NiGetViewerString_00a7d410("m_ucKeepFlags", m_ucKeepFlags));
    AppendViewerString(*lines, NiGetViewerString_00a7d410("m_ucCompressFlags", m_ucCompressFlags));
    if (m_spAdditionalGeomData.m_pObject)
        m_spAdditionalGeomData.m_pObject->GetViewerStrings(lines);
    else
        AppendViewerString(*lines, NiGetViewerString_00a7d4d0("m_spAdditionalGeomData", 0));
}

// @fnv 0x00a8aab0
void NiTriBasedGeomData::GetViewerStrings(NiViewerStringsArray* lines)
{
    NiGeometryData::GetViewerStrings(lines);
    AppendViewerString(*lines, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("m_usTriangles", m_usTriangles));
}

// @fnv 0x00a7bd60
void NiTriShapeData::GetViewerStrings(NiViewerStringsArray* lines)
{
    NiTriBasedGeomData::GetViewerStrings(lines);
    AppendViewerString(*lines, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    AppendViewerString(*lines, NiGetViewerString_00a7d510("m_uiTriListLength", m_uiTriListLength));
    AppendViewerString(*lines, NiGetViewerString_00a7d5a0("m_pusTriList", m_pusTriList));
}

// @fnv 0x00a76430
void NiTriStripsData::GetViewerStrings(NiViewerStringsArray* lines)
{
    NiTriBasedGeomData::GetViewerStrings(lines);
    AppendViewerString(*lines, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    AppendViewerString(*lines, NiGetViewerString_00a7d490("m_usStrips", m_usStrips));
    AppendViewerString(*lines, NiGetViewerString_00a7d5a0("m_pusStripLengths", m_pusStripLengths));
    AppendViewerString(*lines, NiGetViewerString_00a7d5a0("m_pusStripLists", m_pusStripLists));
}
