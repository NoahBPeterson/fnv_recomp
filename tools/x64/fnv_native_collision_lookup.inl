// One owner for the PC methods shared between the /Od and /O2 recipes.
#include "fnv_collision_lookup.h"
#include "bhkCollisionObject.h"
#include "NiAVObject.h"
#include "hkpRigidBody.h"
#include "bhkWorldObject.h"
namespace FnvStartup { extern const NiRTTI NiAVObjectRTTI; }

// PC initializers 00fb5d70, 00fbcc60, 00fbca00.
const NiRTTI NiCollisionObject::ms_RTTI("NiCollisionObject", &NiObject::ms_RTTI);
const NiRTTI bhkNiCollisionObject::ms_RTTI("bhkNiCollisionObject", &NiCollisionObject::ms_RTTI);
const NiRTTI bhkCollisionObject::ms_kRTTI("bhkCollisionObject", &bhkNiCollisionObject::ms_RTTI);
// 00fbd750: descriptor 01268168, checked by 004b5ad0.
static const NiRTTI phantomType("bhkPCollisionObject", &bhkNiCollisionObject::ms_RTTI);
const NiRTTI* NiCollisionObject::GetRTTI() const { return &ms_RTTI; }
const NiRTTI* bhkNiCollisionObject::GetRTTI() const { return &ms_RTTI; }
const NiRTTI* bhkCollisionObject::GetRTTI() const { return &ms_kRTTI; }
#include "fnv_collision_keys.h"
const NiRTTI* FnvCollision::BaseType() { return &bhkNiCollisionObject::ms_RTTI; }
const NiRTTI* FnvCollision::ObjectType() { return &bhkCollisionObject::ms_kRTTI; }

namespace {
bhkCollisionObject* CheckedCollision(NiCollisionObject* candidate)
{
    if (!candidate || !FnvCollision::IsKindOf(candidate->GetRTTI(), &bhkCollisionObject::ms_kRTTI))
        return nullptr;
    return static_cast<bhkCollisionObject*>(candidate);
}
}

// 0043b610 -> 006838b0
bhkCollisionObject* bhkCollisionObject::GetFromNiAVObject(NiAVObject* object)
{
    return CheckedCollision(object ? object->m_spCollisionObject.m_pObject : nullptr);
}

// 004b5a20 -> 004b5a50
bhkCollisionObject* bhkCollisionObject::GetFromRigidBody(const hkpRigidBody* body)
{
    return CheckedCollision(FnvCollision::FromWorldObject(body));
}

NiCollisionObject* FnvCollision::FromWorldObject(const hkpWorldObject* object)
{
    return object ? Lookup<NiCollisionObject>(object->m_properties, BaseType()) : nullptr;
}

NiAVObject* FnvCollision::SceneObject(const hkpWorldObject* object)
{
    auto* collision = FromWorldObject(object);
    return collision ? collision->m_pkSceneObject : nullptr;
}

NiAVObject* FnvCollision::PhantomScene(const hkpWorldObject* object)
{
    auto* collision = FromWorldObject(object);
    if (collision && IsKindOf(collision->GetRTTI(), &phantomType) && collision->m_pkSceneObject)
        return collision->m_pkSceneObject;
    // 004b5a80 / 00c85c80: the wrapper may refer to a different object.
    auto* wrapper = object ? reinterpret_cast<bhkWorldObject*>(object->m_userData) : nullptr;
    auto* wrapped = wrapper ? static_cast<hkpWorldObject*>(wrapper->phkObject) : nullptr;
    return wrapped ? Lookup<NiAVObject>(wrapped->m_properties, &FnvStartup::NiAVObjectRTTI) : nullptr;
}

NiCollisionObject* FnvCollision::RigidCollision(const hkpWorldObject* object)
{
    return CheckedCollision(FromWorldObject(object));
}
