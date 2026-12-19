// PC 00c69010 / 00c66c90. WorldExt owns the back pointer after the
// hkpWorld base. Both worlds use the same simulation and reference paths.
#include "hkpWorldCinfo.h"
#include "hkpCollisionInput.h"
#include "fnv_native_havok_ref.h"
#include "fnv_setting_globals.h"

static_assert(sizeof(hkpWorld) == (sizeof(void*) == 4 ? 848 : 1040));
static_assert(offsetof(hkpWorld, step) == (sizeof(void*) == 4 ? 0x1d0 : 0x290));
static_assert(offsetof(hkpWorld, solver) == (sizeof(void*) == 4 ? 0x1e0 : 0x2a0));
static_assert(offsetof(hkpWorld, m_broadPhaseExtents) == offsetof(hkpWorld, solver) + sizeof(FnvWorld::Solver));

void InitializeWorld(hkpCollisionDispatcher*);
hkpCollisionFilter* DAT_012677a8 = nullptr;
unsigned DAT_012677a4 = 0;

bhkWorld::bhkWorld(const hkpWorldCinfo& config)
    : pDebugger(nullptr), bAdded(false), bEnabled(false), bDebugDisplay(false),
      pTrapListener(nullptr), pWaterListener(nullptr), pAcousticSpaceListener(nullptr)
{
    // The five Queue members allocate and zero their own pointer arrays.
    if (*g_01267b34.Float() > 1.f)
        *g_01267b34.Float() = 1.f;
    auto* child = FnvHavok::Own(new WorldExt(&config));
    if (auto* filter = DAT_012677a8)
    {
        filter->addReference();
        static_cast<hkpCollisionFilter*>(child->m_collisionFilter)->removeReference();
        child->m_collisionFilter = filter;
        static_cast<hkpCollisionInput*>(child->m_collisionInput)->m_filter.m_storage = filter;
        child->hkpWorld_updateCollisionFilterOnWorld(0, 1);
    }
    // Transfer the initial reference to the wrapper (PC add then release).
    phkObject = child;
    child->owner = this;
    InitializeWorld(static_cast<hkpCollisionDispatcher*>(child->m_collisionDispatcher));
    fOriginalTau = child->solver.tau;
    fOriginalDamping = child->solver.damping;
    ++DAT_012677a4;
}

// 00c68750 / 00c66c00: the broad phase can quantize the request. Accumulate
// the effective displacement, not the unrounded target.
float NI2HK_004a3e90(float);
void bhkWorld::SetOrigin(const NiPoint3& center)
{
    hkVector4 delta, effective;
    delta.x = NI2HK_004a3e90(center.x) - Origin[0];
    delta.y = NI2HK_004a3e90(center.y) - Origin[1];
    delta.z = NI2HK_004a3e90(center.z) - Origin[2];
    delta.w = -Origin[3];
    GetHkpWorld()->shiftBroadPhase(delta, effective, 0);
    for (unsigned i = 0; i != 4; ++i)
        Origin[i] += effective.elements[i];
}

void bhkWorld::vf49() { StepSimulation(); }

#include "fnv_world_factory.h"
#include "fnv_native_allocator.h"
#include "hkpEntityListener.h"
#include "hkpWorldObject.h"

// 00c87a40: a body returns its owning simulation. The world overrides
// the same slot to return the simulation itself.
void* bhkSerializable::v37()
{
    return phkObject ? static_cast<hkpWorldObject*>(phkObject)->m_world : nullptr;
}

bhkRefObject::~bhkRefObject()
{
    AutoMemContext context(16);
    if (phkObject)
        phkObject->removeReference();
}

bhkSerializable::~bhkSerializable()
{
    AutoMemContext context(16);
    FnvMemory::Free(pInfo);
    pInfo = nullptr;
}

// 00c6aca0. Release the simulation before deleting the listeners it
// calls on shutdown. Member destructors handle the five queues.
bhkWorld::~bhkWorld()
{
    AutoMemContext context(16);
    --DAT_012677a4;
    if (pDebugger)
        static_cast<hkReferencedObject*>(pDebugger)->removeReference();
    if (auto* simulation = GetHkpWorld())
    {
        FnvCellPhysics::DetachActivation(this);
        simulation->owner = nullptr;
        phkObject = nullptr;
        simulation->removeReference();
    }
    for (int i = 0; i < pEntityListenerA.m_iElementCount; ++i)
        delete static_cast<hkpEntityListener*>(pEntityListenerA.m_data[i]);
    pEntityListenerA.m_iElementCount = 0;
    while (auto* node = ActionList.next)
    {
        ActionList.next = node->next;
        if (node->owner)
            node->owner->DecRefCount();
        FnvMemory::Free(node);
    }
    if (ActionList.owner)
        ActionList.owner->DecRefCount();
}
