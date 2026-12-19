#pragma once

#include "NiRTTI.h"
#include "fnv_collision_keys.h"
#include <cstring>

namespace FnvCollision {
// 004b59d0: the owner displacement is signed and usually points backwards.
template<class Collidable>
const void* Owner(const Collidable* item)
{
    return item ? reinterpret_cast<const char*>(item) + item->m_ownerOffset : nullptr;
}

// 006232f0 / 00623370: index by the native contact stride. The fourth
// component of a contact normal stores distance, not a scene coordinate.
template<class Collidable, class Hits, class Convert>
const void* ContactOwner(const Hits& hits, int index, DecalHit& hit, Convert convert)
{
    if (index < 0 || index >= hits.count || !hits.data)
        return nullptr;
    const auto& entry = hits.data[index];
    const auto* owner = Owner(static_cast<const Collidable*>(entry.rootB));
    if (owner) {
        const auto& p = entry.position;
        const auto& n = entry.normal;
        hit = {{convert(p.x), convert(p.y), convert(p.z)},
               {convert(n.x), convert(n.y), convert(n.z)}};
    }
    return owner;
}

// PC 006532c0 compares descriptor addresses along the base chain, not names.
inline bool IsKindOf(const NiRTTI* type, const NiRTTI* wanted)
{
    for (; type; type = type->m_pkBaseRTTI)
        if (type == wanted)
            return true;
    return false;
}

// 004b5a50 and 00c676e0 use the bhkNiCollisionObject key. Copy the
// pointer-sized part of the 8-byte property, ignoring the other word on x86.
template<class T, class Properties>
T* Lookup(const Properties& properties, const NiRTTI* key)
{
    for (int i = 0; i < properties.m_iElementCount; ++i)
    {
        const auto& entry = properties.m_data[i];
        if (entry.m_key == key)
        {
            T* object = nullptr;
            static_assert(sizeof object <= sizeof entry.m_uiFilterValue);
            std::memcpy(&object, &entry.m_uiFilterValue, sizeof object);
            return object;
        }
    }
    return nullptr;
}
}
