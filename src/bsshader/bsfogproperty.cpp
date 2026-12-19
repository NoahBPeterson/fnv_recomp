// bsshader/bsfogproperty.cpp: FogPropertyWithBase (8 functions)

#include "../../include/NiStream.h"
#include "bsfogproperty_decls.h"
#include "../../include/MemoryManager.h"
#include "../../include/NiObjectNET.h"
#include "../../include/NiPointer.h"
#include "../../include/NiTArray.h"
#include "../../include/NiTNewInterface.h"

inline NiColor::NiColor() : r(0), g(0), b(0)
{}

// @fnv 0x00bb8180
// pdb: BSFogProperty::BSFogProperty | BSFogProperty.obj | retail, call graph (shared callers), high
FogPropertyWithBase::FogPropertyWithBase()
{
    m_fFogStartDistance = (1.0 - m_fDepth * DAT_010b9e30) * DAT_0103a480;
    m_fFogEndDistance = 163840.0f;
    m_kFogPlane.m_kNormal = 0.0f;
    m_kFogPlane.y = 0.0f;
    m_kFogPlane.z = 0.0f;
    m_kFogPlane.m_fConstant = 0.0f;
    m_fAlpha = 1.0f;
}

// Stores a scaled depth value at offset 0x2c and the constant 163840.0f at offset 0x30.
// @fnv 0x00bb8140
void __fastcall SetDepthParams(FogPropertyWithBase* property, void*, float afDepth)
{
    property->m_fFogStartDistance = (1.0 - afDepth * DAT_010b9e30) * DAT_0103a480;
    property->m_fFogEndDistance = 163840.0f;
}

#include "../../include/NiMemObject.h"
typedef char _sizecheck_NiMemObject[sizeof(NiMemObject) == 1 ? 1 : -1];

// The decomp's texture, material and shade teardown paths all name this
// non-deleting base destructor DestroyFogProperty. PC callers pass this in ECX.
// @fnv 0x00a5c240
void __fastcall DestroyFogProperty(void* object)
{
    static_cast<NiObjectNET*>(object)->NiObjectNET::~NiObjectNET();
}

extern int BSFogProperty_ms_RTTI; // src: XBOX_RETAIL_PDB 0x012007e0 (old: gSetting/g_012007e0)

// @fnv 0x00bb8170
// src: XBOX_PDB 0x00bb8170
int* __cdecl BSFogProperty_GetRTTI()
{
    return &BSFogProperty_ms_RTTI;
}

extern char const* const g_012007e0_arg1;

// @fnv 0x00a99f20
// src: COMMUNITY 0x00a99f20
char const* const* __cdecl NiFogProperty_GetRTTI()
{
    return &g_012007e0_arg1;
}

void __cdecl _delete(void*, unsigned int);
// @fnv 0x00a99f40
void* __fastcall DestroyFogProperty(NiFogProperty* property, void*, unsigned int auiFlags)
{
    property->NiObjectNET::~NiObjectNET();
    if (auiFlags & 1)
        _delete(property, sizeof(NiFogProperty));
    return property;
}

void __cdecl ReleaseObjectArray(void*);
extern int DAT_010a1458;
extern MemoryManager g_memoryManager;
// The original vftable's RTTI identifies this array specialization.
class NiMetricsOutputModule;
// @fnv 0x00a9bbc0
// pdb: NiPointer<NiMetricsOutputModule>::NiPointer<NiMetricsOutputModule> | NiMetricsLayer.obj | debug, object-file run extension, low
// pdb params: pObject
void* __fastcall DestroyObjectArray(
    NiTArray<NiPointer<NiMetricsOutputModule>, NiTNewInterface<NiPointer<NiMetricsOutputModule> > >* array,
    void*, unsigned int auiFlags)
{
    void* p = array->m_pBase;
    *(void**)array = (void*)&DAT_010a1458;
    ReleaseObjectArray(p);
    if (auiFlags & 1)
        g_memoryManager._DeallocateAlias(array);
    return array;
}


// @fnv 0x00a99f30
void __fastcall BSFogProperty_DestroyFogProperty_Thunk(NiFogProperty* property)
{
    property->NiObjectNET::~NiObjectNET();
}
