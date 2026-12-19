#include "fnv_collision_lookup.h"
#include "hkpAllCdPointCollector.h"
#include "hkpCollidable.h"
float HK2NI(float);

// DecalCaster::GetAVObject (00623290) and GetCollisionData (00623370)
// use the same collector entry, and always resolve the second collidable.
NiAVObject* FnvCollision::DecalObject(const hkpAllCdPointCollector* caster, int index, DecalHit& hit)
{
    if (!caster)
        return nullptr;
    const void* owner = ContactOwner<hkpCollidable>(caster->m_hits, index, hit, HK2NI);
    return SceneObject(static_cast<const hkpWorldObject*>(owner));
}
