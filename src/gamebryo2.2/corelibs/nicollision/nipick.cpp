// Pick records, results and collision stream registration.
#include "NiPickResults.inl"
#include "nipick_decls.h"
#include "../../../../include/NiStream.h"
#include "NiBoundingVolumeStream.h"
#include "NiTriangleTest.h"
#include "NiVolumeQueries.h"
#include "NiCollisionConvert.h"
#include "NiCollisionData.h"
#include "NiRTTI.h"

#include "NiPickQuery.inl"

extern int DAT_0126fa60;
void __cdecl InitNiStreamCallbacks();
void __cdecl NiCollisionSDM_Shutdown();
void __cdecl NiStaticDataManager_AddLibrary(void*, void*);

struct FUN_00e99300_shell
{
    void* __thiscall NiCollisionSDM_NiCollisionSDM();
};

// Increments DAT_0126fa60 and, when the previous value was zero, registers InitNiStreamCallbacks and FUN_00e99260 via FUN_00aa2080; returns this.
// @fnv 0x00e99300
// src: COMMUNITY 0x00e99300
// pdb: NiCollisionSDM::NiCollisionSDM | NiCollisionSDM.obj | retail, upstream name already matches, high
void* __thiscall FUN_00e99300_shell::NiCollisionSDM_NiCollisionSDM()
{
    void* result = this;
    int iPreviousCount = DAT_0126fa60;
    DAT_0126fa60 = DAT_0126fa60 + 1;
    if (iPreviousCount == 0)
        NiStaticDataManager_AddLibrary((void*)InitNiStreamCallbacks, (void*)NiCollisionSDM_Shutdown);
    return result;
}

void* __cdecl _NiMalloc(unsigned int);
// PC 0126FA5C
bool g_bCollisionSDMInitialized;

// @fnv 0x00e98ff0
// pdb: NiCollisionSDM::Init | NiCollisionSDM.obj | retail, object-file run extension, low
// pdb locals: pFTF, uiSize, pFIF, pTIF, pTTF, uiSizeSqr
void __cdecl InitNiStreamCallbacks()
{
    if (g_bCollisionSDMInitialized)
        return;
    g_bCollisionSDMInitialized = true;
    NiStream::RegisterObjectLoader(NiCollisionData::ms_RTTI.m_pcName, NiCollisionData::CreateObject);
    using namespace NiVolumeStream;
    loaders[Box] = NiBoxBV_CreateFromStream;
    loaders[Capsule] = fnv_00ea04b0::NiCapsuleBV_CreateFromStream;
    loaders[HalfSpace] = NiHalfSpaceBV_CreateFromStream;
    loaders[LegacyLozenge] = ConvertLozengeToSphereBoundingVolume;
    loaders[Sphere] = NiSphereBV_CreateFromStream;
    loaders[Union] = NiUnionBV_CreateFromStream;

    auto* a = static_cast<NiCollision::VolumeTest**>(_NiMalloc(Count * Count * sizeof(NiCollision::VolumeTest*)));
    NiCollision::InitializeVolumeTests(a);

    auto* b = static_cast<NiCollision::VolumeFind**>(_NiMalloc(Count * Count * sizeof(NiCollision::VolumeFind*)));
    NiCollision::InitializeVolumeFinders(b);

    auto* pTableC = static_cast<NiCollision::TriangleTest**>(_NiMalloc(Count * sizeof(NiCollision::TriangleTest*)));
    pTableC[Sphere] = SphereTriangleSweepTest;
    pTableC[Box] = NiBoxBV_BoxTriTestIntersect;
    pTableC[Capsule] = CapsuleTriangleIntersect;
    pTableC[LegacyLozenge] = nullptr;
    pTableC[Union] = NiUnionBV_UnionTriTestIntersect;
    pTableC[HalfSpace] = NiHalfSpaceBV_HalfSpaceTriTestIntersect;

    auto* pTableD = static_cast<NiCollision::TriangleFind**>(_NiMalloc(Count * sizeof(NiCollision::TriangleFind*)));
    pTableD[Sphere] = SphereTriangleCollision;
    pTableD[Box] = NiBoxBV_BoxTriFindIntersect;
    pTableD[Capsule] = NiCapsuleBV_CapsuleTriFindIntersect;
    pTableD[LegacyLozenge] = nullptr;
    pTableD[Union] = NiUnionBV_UnionTriFindIntersect;
    pTableD[HalfSpace] = NiHalfSpaceBV_HalfSpaceTriFindIntersect;

    NiCollision::volumeTests = a;
    NiCollision::volumeFinders = b;
    NiCollision::triangleTests = pTableC;
    NiCollision::triangleFinders = pTableD;
    NiCollisionConvert::RegisterSphereConverters();
    NiCollisionConvert::box = NiCollisionConvert::ConvertToBoxBV;
}

// @fnv 0x00e99260
// src: COMMUNITY 0x00e99260
// pdb: NiCollisionSDM::Shutdown | NiCollisionSDM.obj | retail, upstream name already matches, high
void __cdecl NiCollisionSDM_Shutdown()
{
    if (g_bCollisionSDMInitialized)
    {
        g_bCollisionSDMInitialized = false;
        NiStream::UnregisterObjectLoader(NiCollisionData::ms_RTTI.m_pcName);
        for (auto& loader : NiVolumeStream::loaders)
            loader = nullptr;
        NiFree(NiCollision::volumeTests);
        NiFree(NiCollision::volumeFinders);
        NiFree(NiCollision::triangleTests);
        NiFree(NiCollision::triangleFinders);
        NiCollision::volumeTests = nullptr;
        NiCollision::volumeFinders = nullptr;
        NiCollision::triangleTests = nullptr;
        NiCollision::triangleFinders = nullptr;
        NiCollisionConvert::UnregisterSphereConverters();
        NiCollisionConvert::box = nullptr;
    }
}
