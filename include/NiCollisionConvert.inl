#include "NiCollisionConvert.h"
#include "NiSphereBV.h"
#include "NiPoint3.h"
#include "MemoryManagerGlobals.h"
#include <new>

namespace NiCollisionConvert
{
    // PC 0126FA68 is one complete object, constructed at 00FC7680 and
    // destroyed at process exit, not during NiCollisionSDM::Shutdown.
    static NiSphereBV sharedSphere;
    SphereConverter fastSphere; // PC 0126FAA4
    SphereConverter safeSphere; // PC 0126FAA8

    // @fnv 0x00e9c7d0
    NiSphereBV* __cdecl ConvertToSphereBV_Fast(float radius, const NiPoint3& center)
    {
        sharedSphere.m_kSphere = {center.x, center.y, center.z, radius};
        return &sharedSphere;
    }

    // @fnv 0x00e9c800
    NiSphereBV* __cdecl ConvertToSphereBV_Safe(float radius, const NiPoint3& center)
    {
        void* storage = g_memoryManager.Allocate(sizeof(NiSphereBV));
        return storage ? ::new (storage) NiSphereBV(radius, center) : nullptr;
    }

    void RegisterSphereConverters()
    {
        fastSphere = ConvertToSphereBV_Fast;
        safeSphere = ConvertToSphereBV_Safe;
    }

    void UnregisterSphereConverters()
    {
        fastSphere = nullptr;
        safeSphere = nullptr;
    }
}
