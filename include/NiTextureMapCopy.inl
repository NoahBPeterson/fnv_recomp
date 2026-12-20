#include "NiStream.h"
#include "NiTexturingProperty.h"
#include "NiTextureTransform.h"

inline NiTexturingProperty::Map::TexturePtr::TexturePtr(const TexturePtr& kPtr) : m_pObject(kPtr.m_pObject)
{
    if (m_pObject)
        m_pObject->NiRefObject::IncRefCount();
}

// Copy-constructs a NiTexturingProperty::Map, copying flags and texture, and deep-copying the texture transform if present.
// @fnv 0x00a6a8b0
NiTexturingProperty::Map::Map(const Map& kMap) : m_uFlags(kMap.m_uFlags), m_spTexture(kMap.m_spTexture)
{
    if (kMap.m_pkTextureTransform)
    {
        const auto& src = *kMap.m_pkTextureTransform;
        m_pkTextureTransform = new TextureMapTransform(
            src.translate, src.rotate, src.scale, src.center, src.method);
    }
    else
    {
        m_pkTextureTransform = 0;
    }
}
