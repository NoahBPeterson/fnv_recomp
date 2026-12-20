#pragma once

class NiPoint3;
class NiSphereBV;
class NiBoxBV;

namespace NiCollisionConvert
{
    using SphereConverter = NiSphereBV* (__cdecl*)(float, const NiPoint3&);
    extern SphereConverter fastSphere;
    extern SphereConverter safeSphere;
    using BoxConverter = NiBoxBV* (__cdecl*)(unsigned short, const NiPoint3*);
    extern BoxConverter box;
    NiBoxBV* __cdecl ConvertToBoxBV(unsigned short count, const NiPoint3* points);

    // The fast result is borrowed and overwritten by the next call.
    NiSphereBV* __cdecl ConvertToSphereBV_Fast(float radius, const NiPoint3& center);
    NiSphereBV* __cdecl ConvertToSphereBV_Safe(float radius, const NiPoint3& center);
    void RegisterSphereConverters();
    void UnregisterSphereConverters();
}
