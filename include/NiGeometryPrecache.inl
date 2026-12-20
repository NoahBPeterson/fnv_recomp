#include "NiGeometryPrecache.h"
#include "NiGeometryData.h"
#include "NiLayoutCheck.h"
#include "NiSkinData.h"
#include "NiSkinInstance.h"
#include "NiTriShapeData.h"
#include "NiTriStripsData.h"

FNV_NI_LAYOUT_CHECK(NiPrecache_dirty, offsetof(NiGeometryData, m_usDirtyFlags), 0x0e, 0x16);
FNV_NI_LAYOUT_CHECK(NiPrecache_keep, offsetof(NiGeometryData, m_ucKeepFlags), 0x38, 0x58);
FNV_NI_LAYOUT_CHECK(NiPrecache_skin_data, offsetof(NiSkinInstance, m_pSkinData), 0x08, 0x10);

// @fnv 0x00e6fa90
void __stdcall ApplyPacketUpdate(NiGeometryData* data, NiSkinInstance* skin,
                                 NiSkinPartition::Partition* partition)
{
    if (!data || (data->m_usDirtyFlags & NiGeometryData::CONSISTENCY_MASK) != NiGeometryData::STATIC)
        return;

    // The zero-keep path also preserves the NBT method but not the texture set.
    const unsigned char keep = data->m_ucKeepFlags;
    const unsigned short flags = data->m_usDataFlags;
    data->Replace(data->m_usVertices,
                  (keep & 0x01) ? data->m_pkVertex : nullptr,
                  (keep & 0x02) ? data->m_pkNormal : nullptr,
                  (keep & 0x04) ? data->m_pkColor : nullptr,
                  (keep & 0x08) ? data->m_pkTexture : nullptr,
                  (keep & 0x08) ? (flags & NiGeometryData::TEXTURE_SET_MASK) : 0,
                  flags & NiGeometryData::NBT_METHOD_MASK);

    // Partition uploads use the skin's bone weights, not the mesh's index lists.
    if (partition) {
        if (!(keep & 0x20))
            static_cast<NiSkinData*>(skin->m_pSkinData.m_pObject)->FreeBoneVertData();
        return;
    }
    if (keep & 0x10)
        return;

    if (data->IsKindOfType(&NiTriShapeData::ms_kRTTI)) {
        auto* shape = static_cast<NiTriShapeData*>(data);
        shape->Replace(shape->m_usTriangles, nullptr);
    } else if (data->IsKindOfType(&NiTriStripsData::ms_kRTTI)) {
        auto* strips = static_cast<NiTriStripsData*>(data);
        strips->Replace(strips->m_usStrips, strips->m_pusStripLengths, nullptr);
    }
}
