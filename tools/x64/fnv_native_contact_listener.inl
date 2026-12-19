// Native PC contact listener: 00453720, 00623430, 006235c0, 006238b0, 00623cb0.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "fnv_contact_listener.h"
#include "fnv_contact_event.h"
#include "fnv_contact_sound.h"
#include "fnv_collision_keys.h"
#include "fnv_native_task_interface.h"
#include "fnv_native_ai.h"
#include "ActorCause.h"
#include "bhkRigidBody.h"
#include "bhkWorld.h"
#include "hkpWorld.h"
#include "hkMemoryRouter.h"
#include "hkMemoryAllocator.h"
#include "hkpRigidBody.h"
#include "hkContactPoint.h"
#include "NiCollisionObject.h"
#include "PlayerCharacter.h"
#include "GrenadeProjectile.h"
#include "Setting.h"
#include <cmath>
#include "fnv_contact_values.inl"
#include "hkpShapeCollection.h"
#include "bhkShape.h"

// 0062b150 / 00c80020. GetShapeContainer returns the secondary base of
// the collection, not a shape at a fixed negative byte displacement.
unsigned int TESHavokUtilities_GetMaterial(const hkpCdBody* body, const NiPoint3* position)
{
    if (!body)
        return 0x24;
    if (body->m_shape && body->m_shape->m_userData)
        return reinterpret_cast<const bhkShape*>(body->m_shape->m_userData)->eMaterial & 31;
    const auto* root = reinterpret_cast<const hkpCollidable*>(FnvContact::Root(body));
    if ((root->m_broadPhaseHandle.m_collisionFilterInfo & 127) == 17)
        return position ? FnvCollision::LandMaterial(*position) : 2u;
    const auto* shape = (body->m_parent ? body->m_parent : body)->m_shape;
    if (!shape)
        return 0x24;
    const auto type = shape->m_type.m_kStorage;
    if (type == 8 || type == 10)
        shape = static_cast<const hkpShapeCollection*>(shape->GetShapeContainer());
    else if (type != 9)
        return 0x24;
    if (!shape || !shape->m_userData)
        return 0x24;
    // bhk shape material-by-key virtual (PC +0xe0). Key is uint32, not an address.
    auto* owner = reinterpret_cast<bhkShape*>(shape->m_userData);
    using MaterialAt = unsigned int (__thiscall*)(bhkShape*, unsigned int);
    return reinterpret_cast<MaterialAt>((*reinterpret_cast<void***>(owner))[0x38])(owner, body->m_shapeKey);
}

extern Setting g_011cc270, g_011ce75c;
extern PlayerCharacter* pPlayer;
void* hkpGetRigidBody(const void*);
TESObjectREFR* TESObjectREFR_FindReferenceFor3D(NiAVObject*);
float HK2NI(float);
float ComputeDistanceFactor(float mass, float velocity);

float __fastcall hkpRigidBody_getMass(hkpRigidBody* body)
{
    return body ? body->m_motion.GetMassValue() : 0.f;
}

namespace {
FOCollisionListener* currentListener = nullptr;

TESObjectREFR* ReferenceFor(hkpRigidBody* body)
{
    auto* collision = body ? FnvCollision::RigidCollision(body) : nullptr;
    return collision && collision->m_pkSceneObject ?
        TESObjectREFR_FindReferenceFor3D(collision->m_pkSceneObject) : nullptr;
}

bhkRigidBody* WrapperFor(hkpRigidBody* body)
{
    return body ? reinterpret_cast<bhkRigidBody*>(body->m_userData) : nullptr;
}

void ForwardContact(TESObjectREFR* ref, GPContact* event)
{
    if (ref && ref->IsProjectile() && static_cast<Projectile*>(ref)->GetProjectileType() == 3)
        static_cast<GrenadeProjectile*>(ref)->HandleContactHit(event);
}
}

struct FOCollisionListener::Impact
{
    NiPointer<bhkRigidBody> subject;
    float amount;
    NiPointer<ActorCause> source;
    Impact(bhkRigidBody* target, float damage, ActorCause* cause)
        : subject(target), amount(damage), source(cause) {}
};

FOCollisionListener::FOCollisionListener() { currentListener = this; }
FOCollisionListener::~FOCollisionListener()
{
    currentListener = nullptr;
    // Pending's destructor releases both retained references, without applying damage.
}

FOCollisionListener* FOCollisionListener_GetSingleton()
{
    return currentListener ? currentListener : new FOCollisionListener;
}

// 00553440 / 00541c80: the world's slot 37 returns phkObject (00d47a30).
void RegisterCollisionListener(bhkWorld* wrapper, hkpContactListener* listener)
{
    auto* world = wrapper ? static_cast<hkpWorld*>(wrapper->phkObject) : nullptr;
    if (world)
        FnvContact::Append(world->m_contactListeners, listener, hkMemoryRouter::getInstance().heap());
}

void FOCollisionListener::ProcessRequests()
{
    requests.Drain([](Impact& impact) {
        auto* wrapper = impact.subject.m_pObject;
        if (!wrapper || !(impact.amount > 0.f))
            return;
        auto* target = ReferenceFor(static_cast<hkpRigidBody*>(wrapper->phkObject));
        if (!target)
            return;
        auto* cause = impact.source.m_pObject;
        target->SetActorCause(cause);
        if (AILinearTaskThreadManager_ShouldQueue3DTask())
            TaskQueueInterface::GetInstance()->QueueUpdateDestructibleObject(target, impact.amount, false);
        else
            target->DamageObject(impact.amount, false);
        if ((target->iFormFlags & 0x800000u) && pPlayer && cause && cause->pActor == pPlayer)
            pPlayer->SetEffectValue(10, 8.f, 0);
    });
}

void FOCollisionListener::vf04(GPContact* event)
{
    if (!event || event->iFlag || !event->pBodyA || !event->pBodyB)
        return;
    auto* a = reinterpret_cast<const hkpCollidable*>(FnvContact::Root(event->pBodyA));
    auto* b = reinterpret_cast<const hkpCollidable*>(FnvContact::Root(event->pBodyB));
    auto* bodyA = static_cast<hkpRigidBody*>(hkpGetRigidBody(a));
    auto* bodyB = static_cast<hkpRigidBody*>(hkpGetRigidBody(b));

    // Sound uses scene units; the physics damage settings use Havok units.
    const float impulse = std::fabs(HK2NI(event->velocity));
    if (FnvContact::Audible(impulse, *g_011cc270.Float())) {
        if (FnvContact::Suppress(a->m_broadPhaseHandle.m_collisionFilterInfo,
                                 b->m_broadPhaseHandle.m_collisionFilterInfo))
            return;
        if (event->pPoint) {
            ImpactSound::ImpactData sound{};
            const auto& pos = event->pPoint->m_position.m_vComponents;
            sound.kPos.x = HK2NI(pos.m128_f32[0]);
            sound.kPos.y = HK2NI(pos.m128_f32[1]);
            sound.kPos.z = HK2NI(pos.m128_f32[2]);
            sound.fImpulse = impulse;
            sound.friction = event->properties ? DAT_010c7948[event->properties->m_fSlipAngle] : 0.3f;
            sound.cMaterialA = static_cast<char>(TESHavokUtilities_GetMaterial(event->pBodyA, &sound.kPos));
            sound.cMaterialB = static_cast<char>(TESHavokUtilities_GetMaterial(event->pBodyB, &sound.kPos));
            sound.uiKey = (sound.cMaterialA + 1) * (sound.cMaterialB + 1);
            sound.pObjectA = reinterpret_cast<ImpactSound::ImpactObject*>(WrapperFor(bodyA));
            sound.pObjectB = reinterpret_cast<ImpactSound::ImpactObject*>(WrapperFor(bodyB));
            ImpactSound::ImpactMixer_PlayCollisionSound(&sound);
        }
    }

    auto* refA = ReferenceFor(bodyA);
    auto* refB = ReferenceFor(bodyB);
    const float speed = std::fabs(event->velocity);
    if (speed >= *g_011ce75c.Float()) {
        const auto store = [this](hkpRigidBody* target, float amount, TESObjectREFR* other) {
            requests.Push(WrapperFor(target), amount, other ? other->GetActorCause() : nullptr);
        };
        FnvContact::StoreImpact(speed, bodyA, bodyB, refA, refB, hkpRigidBody_getMass, ComputeDistanceFactor, store);
        FnvContact::StoreImpact(speed, bodyB, bodyA, refB, refA, hkpRigidBody_getMass, ComputeDistanceFactor, store);
    }
    ForwardContact(refA, event);
    ForwardContact(refB, event);
}
