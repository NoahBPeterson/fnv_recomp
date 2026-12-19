#include "fnv_contact_event.h"
#include "fnv_collision_lookup.h"
#include "hkpContactListener.h"
#include "hkpWorld.h"
#include "hkMonitorStream.h"
#include <intrin.h>
#include <cmath>
#include <algorithm>

namespace FnvContact {
static void Record(const char* label)
{
    auto* stream = hkMonitorStream::getInstancePtr();
    if (stream && stream->m_end.m_storage < stream->m_capacityMinus16.m_storage) {
        auto* record = reinterpret_cast<hkMonitorStream::TimerCommand*>(stream->m_end.m_storage);
        record->m_commandAndMonitor = label;
        _ReadWriteBarrier();
        record->m_time0 = static_cast<unsigned>(__rdtsc());
        stream->m_end.m_storage = reinterpret_cast<char*>(record + 1);
    }
}

void Notify(hkpWorld* world, hkpEntity* a, hkpEntity* b, GPContact& event)
{
    const auto invoke = [](void* listener, GPContact& contact) {
        Record("TtcpAddCb");
        static_cast<hkpContactListener*>(listener)->vf04(&contact);
        Record("Et");
    };
    if (world)
        Dispatch(world->m_contactListeners, event, nullptr, invoke);
    if (a && a->m_contactListeners.m_iElementCount)
        Dispatch(a->m_contactListeners, event, a, invoke);
    if (b && b->m_contactListeners.m_iElementCount)
        Dispatch(b->m_contactListeners, event, b, invoke);
}

static hkpEntity* Other(const hkpConstraintInstance& pair, hkpEntity* first)
{
    return pair.m_entities[pair.m_entities[0] == first ? 1 : 0];
}

static void Velocity(const hkpEntity* body, const hkContactPoint& point, float (&out)[3])
{
    const auto& motion = body->m_motion;
    const auto& center = motion.m_kMotionState.m_kSweptTransform.m_vCenterOfMass1.m_vComponents;
    const auto& pos = point.m_position.m_vComponents;
    const auto& spin = motion.m_kAngularVelocity.m_vComponents;
    const auto& linear = motion.m_kTranslationalVelocity.m_vComponents;
    const auto offset = _mm_sub_ps(pos, center);
    for (int i = 0; i < 3; ++i) {
        const int j = (i + 1) % 3, k = (i + 2) % 3;
        out[i] = linear.m128_f32[i] + (spin.m128_f32[j] * offset.m128_f32[k]
                                      - spin.m128_f32[k] * offset.m128_f32[j]);
    }
}

static float ProjectedSpeed(hkpEntity* a, hkpEntity* b, const hkContactPoint& point)
{
    float va[3], vb[3];
    Velocity(a, point, va);
    Velocity(b, point, vb);
    float speed = 0.f;
    for (int i = 0; i < 3; ++i)
        speed += (va[i] - vb[i]) * point.m_separatingNormal.m_vComponents.m128_f32[i];
    return speed;
}
}

extern float DAT_010c7948[256];

// 00cfd800. Extra shape keys follow the fixed-size contact properties and
// are ordered by constraint entity, not necessarily by callback argument.
hkpEntity* hkpSimpleConstraintContactMgr::setContactPointProperties(
    const hkpCdBody& a, const hkpCdBody& b, int capacity, hkCPProperties* props)
{
    auto* first = m_pHavokConstraint.m_entities[0];
    auto* second = m_pHavokConstraint.m_entities[1];
    const auto& ma = first->m_material;
    const auto& mb = second->m_material;
    props->m_fSlipAngle = FnvContact::Friction(std::sqrt(ma.m_friction * mb.m_friction), DAT_010c7948);
    props->m_fElasticity = static_cast<unsigned char>(fnv_FloatToInt(
        std::sqrt(ma.m_restitution * mb.m_restitution) * 128.f));
    props->m_usFlags = 0;
    const auto* root = reinterpret_cast<const hkpCollidable*>(FnvContact::Root(&a));
    const bool ordered = FnvCollision::Owner(root) == first;
    const auto* atom = m_kSimpleContactConstraintData.m_atom;
    const unsigned limit = capacity > 0 ? static_cast<unsigned>(capacity) : 0;
    const unsigned n = (std::min)(limit, static_cast<unsigned>(atom->m_numUserDatasForBodyA));
    const unsigned m = (std::min)(limit - n, static_cast<unsigned>(atom->m_numUserDatasForBodyB));
    auto* keys = reinterpret_cast<unsigned*>(props + 1);
    FnvContact::ShapeKeys(ordered ? &a : &b, keys, n);
    FnvContact::ShapeKeys(ordered ? &b : &a, keys + n, m);
    return ordered ? first : second;
}

// 00cfce80: the result goes back to the caller, but a modified velocity
// is committed only when neither the world nor an entity rejected the TOI.
int hkpSimpleConstraintContactMgr::addToiImpl(
    const hkpCdBody& a, const hkpCdBody& b, const hkProcessCollisionInputStub& input,
    hkProcessCollisionOutputStub& output, float time, hkContactPoint& point,
    const hkGskCacheStub* cache, float& velocity, hkCPProperties* properties)
{
    auto* first = setContactPointProperties(a, b, 7, properties);
    GPContact event(&a, &b, &point, cache, properties, velocity, this, &input, &output, time);
    FnvContact::Notify(m_pOwningWorld, first, FnvContact::Other(m_pHavokConstraint, first), event);
    return event.FinishToi(velocity, [&] { removeToiImpl(output.m_pConstraintOwner, properties); });
}
