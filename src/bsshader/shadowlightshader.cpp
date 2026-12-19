#include "../../include/BSShaderFactories.h"
#include "../../include/NiPointer.h"
#include "bsshadermanager_decls.h"
// bsshader/shadowlightshader.cpp: ShadowLightShader, ShaderS, ShaderAdapter, ObjectArray and more (59 functions)

#include <stdlib.h>
#include <stdio.h>
#include "../../include/NiPointer.h"
#include "../../include/NiPoint2.h"
#include "../../include/NiTransform.h"
#include <windows.h>

// The legacy declarations below use these shared base and container definitions.
#define FNV_LAYOUT_SUPPORT_H
#define FNV_NIREFOBJECT_H
#define FNV_JOIN_IMPL(a, b) a##b
#define FNV_JOIN(a, b) FNV_JOIN_IMPL(a, b)
#define FNV_STATIC_ASSERT(condition) typedef char FNV_JOIN(fnv_static_assert_, __LINE__)[(condition) ? 1 : -1]
#include "../../include/NiAVObject.h"
#include "NiMemObject.h"

extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);

inline unsigned int NiAtomicIncrement(unsigned int& value)
{
    return InterlockedIncrement(reinterpret_cast<volatile long*>(&value));
}
inline unsigned int NiAtomicSubtract(unsigned int& value)
{
    return InterlockedDecrement(reinterpret_cast<volatile long*>(&value));
}
inline void NiRefObject::IncRefCount()
{
    NiAtomicIncrement(m_uiRefCount);
}
inline void NiRefObject::DecRefCount()
{
    if (NiAtomicSubtract(m_uiRefCount) == 0)
        DeleteThis();
}
inline NiRefObject::NiRefObject() : m_uiRefCount(0)
{
    NiAtomicIncrement(ms_lObjectCount);
}

template <class T> inline NiPointer<T>::NiPointer()
{
    m_pObject = 0;
    if (m_pObject != 0)
        m_pObject->IncRefCount();
}
template <class T> inline NiPointer<T>::NiPointer(T* pkNew)
{
    m_pObject = pkNew;
    if (m_pObject != 0)
        m_pObject->IncRefCount();
}
template <class T> inline NiPointer<T>::NiPointer(const NiPointer& kSrc)
{
    m_pObject = kSrc.m_pObject;
    if (m_pObject != 0)
        m_pObject->IncRefCount();
}
template <class T> inline NiPointer<T>::~NiPointer()
{
    if (m_pObject != 0)
        m_pObject->DecRefCount();
}
template <class T> inline NiPointer<T>& NiPointer<T>::operator=(T* pkNew)
{
    if (m_pObject != pkNew)
    {
        if (m_pObject != 0)
            m_pObject->DecRefCount();
        m_pObject = pkNew;
        if (m_pObject != 0)
            m_pObject->IncRefCount();
    }
    return *this;
}
template <class T> inline NiPointer<T>& NiPointer<T>::operator=(const NiPointer& kSrc)
{
    if (m_pObject != kSrc.m_pObject)
    {
        if (m_pObject != 0)
            m_pObject->DecRefCount();
        m_pObject = kSrc.m_pObject;
        if (m_pObject != 0)
            m_pObject->IncRefCount();
    }
    return *this;
}
template <class T> inline NiPointer<T>::operator T*() const { return m_pObject; }
template <class T> inline T* NiPointer<T>::operator->() const { return m_pObject; }

#include "shadowlightshader_decls.h"
#include "shadowlightshader_effect.h"

// These shared declarations use the same reference-count operations as NiRefObject.
inline void NiD3DShaderConstantMap::IncRefCount() { NiRefObject::IncRefCount(); }
inline void NiD3DShaderConstantMap::DecRefCount() { NiRefObject::DecRefCount(); }
inline void NiShaderConstantMapEntry::IncRefCount() { NiRefObject::IncRefCount(); }
inline void NiShaderConstantMapEntry::DecRefCount() { NiRefObject::DecRefCount(); }
#include "../../include/BSFaceGenMorphData.h"
#include "../../include/BSShader.h"
#include "../../include/BSShaderPPLightingProperty.h"
#include "../../include/BSShaderAccumulator.h"
#include "../../include/GO.h"
#include "../../include/NiD3DPass.h"
#include "../../include/BSShaderStage.h"
#include "../../include/NiD3DPixelShader.h"
#include "../../include/NiD3DVertexShader.h"
#include "../../include/_D3DXMACRO.h"
#include "../../include/NiShaderConstantMapEntry.h"
#include "../../include/Vec4.h"

namespace BSBatchPass
{
// 0x00fb9b60/90 construct contiguous arrays, not one global per compiled
// shader. Vertex partitions are SLS1, SLS1S, SLS2; pixel partitions SLS1, SLS2.
NiPointer<NiD3DPixelShader> shadowPixelShaders[208];   // 0x011fda48
NiPointer<NiD3DVertexShader> shadowVertexShaders[156]; // 0x011fdd88
constexpr unsigned skinnedVertexStart = 31;           // 0x011fde04
constexpr unsigned model2VertexStart = 31 + 22;       // 0x011fde5c
constexpr unsigned model2PixelStart = 48;             // 0x011fdb08
static void ClearShadowPrograms()
{
    for (auto& program : shadowVertexShaders)
        program = nullptr;
    for (auto& program : shadowPixelShaders)
        program = nullptr;
}

// PC 0x00fb9bc0 constructs 759 smart pointers; 0x00fdcd80 destroys them.
// The presets below address individual slots of these tables. Indices use
// (PC target - table base) / 4, not the reconstructed DAT_ spelling.
NiPointer<NiD3DPass> shadowPasses[759]; // 0x011fdff8
unsigned int vertexEnable[759]{};       // 0x011fcc80
unsigned int pixelEnable[759]{};        // 0x011fc0a0
unsigned int vertexDisable[759]{};      // 0x011fb4c0
unsigned int pixelDisable[759]{};       // 0x011fa8e0

static void ClearShadowPasses()
{
    for (auto& pass : shadowPasses)
        pass = nullptr;
}

// PC 0x011febd8 / 0x011fec30. CreateConstantMaps leaves pixel slots 11..14
// unassigned; the masks and release loops still index all 22 positions.
NiPointer<NiShaderConstantMapEntry> vertexConstants[22];
NiPointer<NiShaderConstantMapEntry> pixelConstants[22];

static void ClearShadowConstants()
{
    for (auto& entry : vertexConstants)
        entry = nullptr;
    for (auto& entry : pixelConstants)
        entry = nullptr;
}
}

// Only the low byte of the enabled field participates in PC checks.
static bool ShadowConstantEnabled(const NiPointer<NiShaderConstantMapEntry>& entry)
{
    return (entry.m_pObject->m_bEnabled & 0xffu) != 0;
}

#if !defined(_WIN64)
static_assert(sizeof(BSBatchPass::shadowVertexShaders) == 0x270, "PC vertex programs");
static_assert(sizeof(BSBatchPass::shadowPixelShaders) == 0x340, "PC pixel programs");
static_assert(sizeof(BSBatchPass::shadowPasses) == 0xbdc, "PC shadow pass table");
static_assert(sizeof(BSBatchPass::vertexEnable) == 0xbdc && sizeof(BSBatchPass::pixelEnable) == 0xbdc &&
              sizeof(BSBatchPass::vertexDisable) == 0xbdc && sizeof(BSBatchPass::pixelDisable) == 0xbdc,
              "PC shadow pass masks");
static_assert(offsetof(NiD3DPass, m_uiRefCount) == 0x64, "PC pass references");
static_assert(sizeof(BSBatchPass::vertexConstants) == 0x58, "vertex entry table");
static_assert(sizeof(BSBatchPass::pixelConstants) == 0x58, "pixel entry table");
static_assert(offsetof(NiShaderConstantMapEntry, m_bEnabled) == 8, "entry enable byte");
static_assert(offsetof(NiShaderConstantMapEntry, m_uiRegisterCount) == 0x20, "register count");
static_assert(offsetof(NiD3DPass, m_spPixelShader) == 0x44, "pixel shader");
static_assert(offsetof(NiD3DPass, m_spVertexShader) == 0x5c, "vertex shader");
#endif

class D3DRenderStateGroup
{
public:
    static D3DRenderStateGroup* GetCurrentRenderStateGroup();
    void SetRenderState(unsigned int state, unsigned int value, bool save);
};

inline void NiD3DPass::IncRefCount() { ++m_uiRefCount; }
inline void NiD3DPass::DecRefCount()
{
    if (--m_uiRefCount == 0)
        DestroyPass();
}
inline D3DRenderStateGroup* NiD3DPass::GetRenderStateGroup()
{
    if (!m_pkRenderStateGroup)
        m_pkRenderStateGroup = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    return m_pkRenderStateGroup;
}
#include "../../include/MemoryManager.h"
#include "../../include/NiDefaultBound.h"
#include "../../include/NiPoint3.h"

// The shared GetEntry overloads currently place the string overload at 0x74.
// This unit calls the game's string lookup at vtable offset 0x70.
inline NiShaderConstantMapEntry* GetConstantMapEntry(NiD3DShaderConstantMap* map, const char* name)
{
    typedef NiShaderConstantMapEntry* (__thiscall* LookupFunction)(NiD3DShaderConstantMap*, const char*);
    return (*reinterpret_cast<LookupFunction**>(map))[0x70 / sizeof(void*)](map, name);
}

// Lazily creates the four NiD3DShaderConstantMap objects, registers their shader constants and caches the resulting handles in globals.
// @fnv 0x00b7e430
// src: XBOX_RETAIL_PDB 0x00b7e430
// pdb: ShadowLightShader::CreateConstantMaps | ShadowLightShader.obj | retail, string-set bridge, high
// pdb locals: uiDefinedMatrixFlags, uiConstantPoint4Flags, uiConstantMatrixFlags, uiConstantPoint1Flags
void ShadowLightShader::CreateConstantMaps()
{
    if (!m_spSecondShaderConstantMap.m_pObject)
    {
        m_spSecondShaderConstantMap = new NiD3DShaderConstantMap(m_pShaderObject, 0u);
        m_spSecondShaderConstantMap.m_pObject->AddConstant8(DAT_010A1E50, 0x20000009, 0, DAT_01011584, 0x0, 0, 0, false);
        m_spSecondShaderConstantMap.m_pObject->AddConstant8("SkinWorldViewProjTranspose", 0x20000009, 1, DAT_01011584, 0x0, 0,
                                                      0, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("ShadowProj", 0x10000009, 0, 18, 4, DAT_01011584, 0x40, 4,
                                                        DAT_011fd968, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("SkinWorldTranspose", 0x10000009, 0, 9, 4, DAT_01011584, 0x40,
                                                        4, DAT_011fec88, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("WorldTranspose", 0x10000009, 0, 8, 4, DAT_01011584, 0x40, 4,
                                                        DAT_011fecc8, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("ShadowProjData", 0x10000007, 0, 22, 1, DAT_01011584, 0x10, 4,
                                                        DAT_011fd874, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("ShadowProjTransform", 0x10000007, 0, 23, 1, DAT_01011584, 0x10,
                                                        4, DAT_011fd884, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("HighDetailRange", 0x10000007, 0, 12, 1, DAT_01011584, 0x10, 4,
                                                        DAT_011fa2e0, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("LightData", 0x10000009, 0, 25, 10, DAT_01011584, 0xa0, 4,
                                                        DAT_011fd9a8, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant(DAT_010AF60C, 0x10000007, 0, 14, 1, DAT_01011584, 0x10, 4,
                                                        DAT_011FA280, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant(DAT_010AF5E4, 0x10000007, 0, 15, 1, DAT_01011584, 0x10, 4,
                                                        DAT_011FA290, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("EyePosition", 0x10000007, 0, 16, 1, DAT_01011584, 0x10, 4,
                                                        DAT_011fd894, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("BoundCenter", 0x10000007, 0, 24, 1, DAT_01011584, 0x10, 4,
                                                        DAT_011fd8b4, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("LODLandParams", 0x10000007, 0, 19, 1, DAT_01011584, 0x10, 4,
                                                        DAT_011fa0b0, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("DepthData", 0x10000007, 0, 17, 1, DAT_01011584, 0x10, 4,
                                                        DAT_011fd954, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("PrevWorldViewPT", 0x10000009, 0, 35, 4, DAT_01011584, 0x40, 4,
                                                        DAT_011fed08, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("PrevWorldViewT", 0x10000009, 0, 39, 4, DAT_01011584, 0x40, 4,
                                                        DAT_011fed48, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("BoneMatrix3", 0x20000009, 1179648, 44, 54, 0, 0x0, 0, 0,
                                                        false);
        m_spSecondShaderConstantMap.m_pObject->AddConstant8("WorldViewTranspose", 0x20000009, 4, DAT_01011584, 0x0, 0, 0,
                                                      false);
        m_spSecondShaderConstantMap.m_pObject->AddConstant8("SkinWorldViewTranspose", 0x20000009, 5, DAT_01011584, 0x0, 0, 0,
                                                      false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("Time", 0x10000004, 0, 13, 1, DAT_01011584, 0x4, 4,
                                                        DAT_011fd868, false);
        m_spSecondShaderConstantMap.m_pObject->SetConstant("PrevBoneMatrix3", 0x10000009, 0, 98, 54, DAT_01011584, 0x360,
                                                        4, DAT_011fa580, false);
        BSBatchPass::vertexConstants[0] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, DAT_010A1E50);
        BSBatchPass::vertexConstants[1] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "WorldTranspose");
        BSBatchPass::vertexConstants[12] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "SkinWorldTranspose");
        BSBatchPass::vertexConstants[2] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "SkinWorldViewProjTranspose");
        BSBatchPass::vertexConstants[3] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "ShadowProj");
        BSBatchPass::vertexConstants[4] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "ShadowProjData");
        BSBatchPass::vertexConstants[5] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "ShadowProjTransform");
        BSBatchPass::vertexConstants[16] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "HighDetailRange");
        BSBatchPass::vertexConstants[6] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "LightData");
        BSBatchPass::vertexConstants[7] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, DAT_010AF60C);
        BSBatchPass::vertexConstants[8] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, DAT_010AF5E4);
        BSBatchPass::vertexConstants[9] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "EyePosition");
        BSBatchPass::vertexConstants[10] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "BoneMatrix3");
        BSBatchPass::vertexConstants[13] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "WorldViewTranspose");
        BSBatchPass::vertexConstants[14] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "SkinWorldViewTranspose");
        BSBatchPass::vertexConstants[15] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "Time");
        BSBatchPass::vertexConstants[17] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "BoundCenter");
        BSBatchPass::vertexConstants[21] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "LODLandParams");
        BSBatchPass::vertexConstants[18] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "DepthData");
        BSBatchPass::vertexConstants[19] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "PrevWorldViewPT");
        BSBatchPass::vertexConstants[20] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "PrevWorldViewT");
        BSBatchPass::vertexConstants[11] = GetConstantMapEntry(m_spSecondShaderConstantMap.m_pObject, "PrevBoneMatrix3");
        spDefaultVertexConstantMap = m_spSecondShaderConstantMap;
    }
    if (!m_spFirstShaderConstantMap.m_pObject)
    {
        m_spFirstShaderConstantMap = new NiD3DShaderConstantMap(m_pShaderObject, 2u);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("eye dir", 0x10000007, 0, 0, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fd8a4, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant(DAT_010AF568, 0x10000007, 0, 1, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011FA0C0, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("LightColors", 0x10000009, 0, 3, 10, DAT_01011584, 0xa0, 4,
                                                       DAT_011FA0D0, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("Light Direction", 0x10000007, 0, 18, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fd9a8, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("Light Position0", 0x10000007, 0, 19, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fd9b8, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("Light Position1", 0x10000007, 0, 20, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fd9c8, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("Light Position2", 0x10000007, 0, 21, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fd9d8, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("Light Position3", 0x10000007, 0, 22, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fd9e8, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("Emittance Color", 0x10000007, 0, 2, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fa270, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("EyePosition", 0x10000007, 0, 17, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fd894, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("Toggles", 0x10000007, 0, 27, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fa2d0, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("HairTint", 0x10000007, 0, 28, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fa090, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("STBBColorConstants", 0x10000007, 0, 30, 1, DAT_01011584, 0x10,
                                                       4, DAT_011fa2f0, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("LODTEXPARAMS", 0x10000007, 0, 31, 1, DAT_01011584, 0x10, 4,
                                                       DAT_011fa300, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("RefractionParams", 0x10000004, 0, 29, 1, DAT_01011584, 0x4, 4,
                                                       DAT_011fd944, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("FogParams", 0x10000004, 0, 14, 1, DAT_01011584, 0x4, 4,
                                                       DAT_011fd8c4, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("FogColor", 0x10000004, 0, 15, 1, DAT_01011584, 0x4, 4,
                                                       DAT_011fd8d4, false);
        m_spFirstShaderConstantMap.m_pObject->SetConstant("FogPlane", 0x10000004, 0, 16, 1, DAT_01011584, 0x4, 4,
                                                       DAT_011fd8e4, false);
        BSBatchPass::pixelConstants[15] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "HairTint");
        BSBatchPass::pixelConstants[0] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "eye dir");
        BSBatchPass::pixelConstants[1] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, DAT_010AF568);
        BSBatchPass::pixelConstants[2] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "LightColors");
        BSBatchPass::pixelConstants[6] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "Light Direction");
        BSBatchPass::pixelConstants[7] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "Light Position0");
        BSBatchPass::pixelConstants[8] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "Light Position1");
        BSBatchPass::pixelConstants[9] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "Light Position2");
        BSBatchPass::pixelConstants[10] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "Light Position3");
        BSBatchPass::pixelConstants[3] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "Emittance Color");
        BSBatchPass::pixelConstants[5] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "EyePosition");
        BSBatchPass::pixelConstants[4] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "Toggles");
        BSBatchPass::pixelConstants[16] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "RefractionParams");
        BSBatchPass::pixelConstants[17] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "FogParams");
        BSBatchPass::pixelConstants[18] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "FogColor");
        BSBatchPass::pixelConstants[19] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "FogPlane");
        BSBatchPass::pixelConstants[20] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "LODTEXPARAMS");
        BSBatchPass::pixelConstants[21] = GetConstantMapEntry(m_spFirstShaderConstantMap.m_pObject, "STBBColorConstants");
        spDefaultPixelConstantMap = m_spFirstShaderConstantMap;
    }
    if (!spTexEffectVConstantMap.m_pObject)
    {
        spTexEffectVConstantMap = new NiD3DShaderConstantMap(m_pShaderObject, 0u);
        spTexEffectVConstantMap.m_pObject->AddConstant8(DAT_010A1E50, 0x20000009, 0, DAT_01011584, 0x0, 0, 0, false);
        spTexEffectVConstantMap.m_pObject->AddConstant8("SkinWorldViewProjTranspose", 0x20000009, 4, DAT_01011584, 0x0, 0, 0,
                                             false);
        spTexEffectVConstantMap.m_pObject->SetConstant("BoneMatrix3", 0x20000009, 1179648, 14, 54, 0, 0x0, 0, 0, false);
        spTexEffectVConstantMap.m_pObject->SetConstant("EyePosition", 0x10000007, 0, 8, 1, DAT_01011584, 0x10, 4, DAT_011fd894,
                                               false);
        spTexEffectVConstantMap.m_pObject->SetConstant("U Offset", 0x10000004, 0, 9, 1, DAT_01011584, 0x4, 4, DAT_011fd85c,
                                               false);
        spTexEffectVConstantMap.m_pObject->SetConstant("V Offset", 0x10000004, 0, 10, 1, DAT_01011584, 0x4, 4, DAT_011fd860,
                                               false);
        spTexEffectVConstantMap.m_pObject->SetConstant("Z scaler", 0x10000004, 0, 11, 1, DAT_01011584, 0x4, 4, DAT_011fd864,
                                               false);
        spTexEffectVConstantMap.m_pObject->SetConstant("FogParam", 0x10000007, 0, 12, 1, DAT_01011584, 0x10, 4, DAT_011fd934,
                                               false);
        spTexEffectVConstantMap.m_pObject->SetConstant("FogColor", 0x10000007, 0, 13, 1, DAT_01011584, 0x10, 4, DAT_011fd924,
                                               false);
    }
    if (!m_spFillColorConstantMap.m_pObject)
    {
        m_spFillColorConstantMap = new NiD3DShaderConstantMap(m_pShaderObject, 2u);
        m_spFillColorConstantMap.m_pObject->SetConstant("Fill Color", 0x10000007, 0, 0, 1, DAT_01011584, 0x10, 4,
                                                     DAT_011fd8f4, false);
        m_spFillColorConstantMap.m_pObject->SetConstant("Rim Color", 0x10000007, 0, 1, 1, DAT_01011584, 0x10, 4,
                                                     DAT_011fd904, false);
        m_spFillColorConstantMap.m_pObject->SetConstant("fVars", 0x10000007, 0, 2, 1, DAT_01011584, 0x10, 4, DAT_011fd914,
                                                     false);
    }
}

void* __cdecl memcpy(void*, const void*, unsigned int);
#pragma function(memcpy)

struct __declspec(align(16)) Mat16
{
    float m[4][4];
};

// Reset SkinWorldTranspose to identity when enabled and skin data is present.
// @fnv 0x00b79050
// pdb: ShadowLightShader::SetupGeometryConstants_SkinToCube | ShadowLightShader.obj | debug, call graph, low
// pdb params: apSkin
// pdb locals: kD3DMat
void __stdcall ResetTransform(int param_1)
{
    if (ShadowConstantEnabled(BSBatchPass::vertexConstants[12]) && param_1 != 0)
    {
        Mat16 identityMat;
        identityMat.m[0][1] = identityMat.m[0][2] = identityMat.m[0][3] = identityMat.m[1][0] = identityMat.m[1][2] =
            identityMat.m[1][3] = identityMat.m[2][0] = identityMat.m[2][1] = identityMat.m[2][3] =
                identityMat.m[3][0] = identityMat.m[3][1] = identityMat.m[3][2] = 0.0f;
        identityMat.m[0][0] = identityMat.m[1][1] = identityMat.m[2][2] = identityMat.m[3][3] = 1.0f;
        memcpy((void*)DAT_011fec88, &identityMat, 0x40);
    }
}

extern float _DAT_011f940c;
extern const double _DAT_01012640;
extern const double _DAT_0104eea0;

// Update the refraction time only when its vertex constant is enabled.
// @fnv 0x00b790d0
// pdb: ShadowLightShader::SetupGeometryConstants_RefractionTime | ShadowLightShader.obj | debug, call graph, low
// pdb params: pprop
void __stdcall UpdateScaledValue(const char* param_1)
{
    if (ShadowConstantEnabled(BSBatchPass::vertexConstants[15]))
    {
        *(float*)DAT_011fd868 = (_DAT_011f940c / _DAT_01012640) * _DAT_0104eea0 * *(const int*)(param_1 + 0xe4);
    }
}


inline Vec4::Vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}

extern Vec4 _DAT_011FA0C0[];

// For message 0x93/0x1f1-0x1f5 sets an object field from param_2[9]+2, then writes two Vec4 flag vectors into _DAT_011FA0C0 based on param_2[11].
// @fnv 0x00b79410
// src: COMMUNITY 0x00b79410
// pdb: ShadowLightShader::SetupGeometryConstants_LandTextureMask | ShadowLightShader.obj | debug, upstream name already matches, high
// pdb params: epass, apRenderPass
// pdb locals: ic0, bset, ic1, itexture, kmask
void __stdcall ShadowLightShader_SetupGeometryConstants_LandTextureMask(unsigned int epass, unsigned char* apRenderPass)
{
    int iSlotA;
    int iSlotB;

    switch (epass)
    {
    case 0x93:
    case 0x1f1:
    case 0x1f2:
    case 0x1f3:
    case 0x1f4:
    case 0x1f5: {
        iSlotA = 2;
        iSlotB = 3;
        int iValue = apRenderPass[9] + 2;
        if (iValue <= 3)
            iValue = 3;
        BSBatchPass::pixelConstants[2]->m_uiRegisterCount = iValue;
        break;
    }
    case 0x1f6:
        iSlotA = 0;
        iSlotB = 27;
        break;
    default:
        return;
    }

    int c = apRenderPass[11];
    _DAT_011FA0C0[iSlotA] =
        Vec4(c == 1 ? 1.0f : 0.0f, c == 2 ? 1.0f : 0.0f, c == 3 ? 1.0f : 0.0f, c == 4 ? 1.0f : 0.0f);
    _DAT_011FA0C0[iSlotB] =
        Vec4(c == 5 ? 1.0f : 0.0f, c == 6 ? 1.0f : 0.0f, c == 7 ? 1.0f : 0.0f, c == 8 ? 1.0f : 0.0f);
}

extern const float g_011c3bb8_arg1;
extern float DAT_011fd948;

// @fnv 0x00b796f0
// src: COMMUNITY 0x00b796f0
// pdb: ShadowLightShader::SetupGeometryConstants_RefractionPower | ShadowLightShader.obj | debug, upstream name already matches, high
// pdb params: pprop
void __stdcall ShadowLightShader_SetupGeometryConstants_RefractionPower(const char* pprop)
{
    if (ShadowConstantEnabled(BSBatchPass::pixelConstants[16]))
    {
        *const_cast<float*>(DAT_011fd944) = *(const float*)(pprop + 0xe0);
        if ((*(const unsigned int*)(pprop + 0x24) & 0x10) > 0)
            DAT_011fd948 = g_011c3bb8_arg1;
        else
            DAT_011fd948 = 1.0f;
    }
}

extern float DAT_011fa304;
extern float DAT_011fa308;
extern float DAT_011fa30c;

struct Float4
{
    float x, y, z, w;
};

// Update LODTEXPARAMS from the four property floats when enabled.
// @fnv 0x00b798c0
// src: COMMUNITY 0x00b798c0
// pdb: ShadowLightShader::SetupGeometryConstants_LODTexParams | ShadowLightShader.obj | debug, upstream name already matches, high
// pdb params: pprop
// pdb locals: texparams
void __stdcall ShadowLightShader_SetupGeometryConstants_LODTexParams(const float* pprop)
{
    if (ShadowConstantEnabled(BSBatchPass::pixelConstants[20]))
    {
        Float4 v;
        v.x = pprop[0x3c];
        v.y = pprop[0x3d];
        v.w = pprop[0x3e];
        v.z = pprop[0x3f];

        *reinterpret_cast<Float4*>(const_cast<float*>(DAT_011fa300)) = v;
    }
}

// Assigns pObj to the NiPointer at pThis+0x5c, releasing the old object and incrementing the new one's reference count.
// @fnv 0x00b79950
// src: GAMEBRYO_LIB 0x00b79950
// pdb: NiD3DPass::SetVertexShader | NiXenonErrorShader.obj | debug, upstream name already matches, high
// pdb params: pkVertexShader
void __fastcall NiD3DPass_SetVertexShader(char* pkVertexShader, int, NiRefObject* pObj)
{
    NiPointer<NiRefObject>& spMember = *(NiPointer<NiRefObject>*)(pkVertexShader + 0x5c);
    if (spMember.m_pObject != pObj)
    {
        if (spMember.m_pObject)
            spMember.m_pObject->DecRefCount();

        spMember.m_pObject = pObj;

        if (spMember.m_pObject)
            spMember.m_pObject->IncRefCount();
    }
}

class NiMatrix3;
class NiPoint3;

void __cdecl BuildTransformMatrix(float*, NiMatrix3 const&, NiPoint3 const&, float);

// @fnv 0x00b799a0
// src: COMMUNITY 0x00b799a0
void __cdecl NiD3DUtility_GetD3DFromNi_(float* pDest, const char* pTransform)
{
    BuildTransformMatrix(pDest, *(const NiMatrix3*)pTransform, *(const NiPoint3*)(pTransform + 0x24),
                         *(const float*)(pTransform + 0x30));
}

// @fnv 0x00b79db0
void __fastcall SetField60And64(char* thisPtr, int, int aiValue, char b)
{
    *(int*)(thisPtr + 0x60) = aiValue;
    *(thisPtr + 0x64) = b;
}

// @fnv 0x00b7a6f0
// src: COMMUNITY 0x00b7a6f0
int __fastcall ShadowLightShader_GetShaderDeclaration(unsigned char* _this, int, unsigned char* a1, unsigned char* pFlagsSource)
{
    if (*reinterpret_cast<int*>(a1 + 0xbc) != 0)
        return *reinterpret_cast<int*>(_this + 0x70);
    if (pFlagsSource && (*reinterpret_cast<unsigned int*>(pFlagsSource + 0x20) & 0x1000) > 0)
        return *reinterpret_cast<int*>(_this + 0x74);
    if ((*reinterpret_cast<unsigned int*>(pFlagsSource + 0x20) & 0x4000) > 0)
        return *reinterpret_cast<int*>(_this + 0x78);
    return *reinterpret_cast<int*>(_this + 0x6c);
}

// The virtual call at +0x128 receives every pass, including empty slots.
// @fnv 0x00b78a40
// src: COMMUNITY 0x00b78a40
// pdb: ShadowLightShader::ClearPassStages | ShadowLightShader.obj | retail, upstream name already matches, high
// pdb locals: i
void __fastcall ShadowLightShader_ClearPassStages(BSShader* shader)
{
    for (const auto& pass : BSBatchPass::shadowPasses)
        shader->ClearTextureStages(pass.m_pObject);
}

extern float DAT_012023e0;
extern float DAT_011fd958;

// @fnv 0x00b78a70
// src: COMMUNITY 0x00b78a70
// pdb: ShadowLightShader::UpdateFarNear | ShadowLightShader.obj | debug, upstream name already matches, high
void ShadowLightShader_UpdateFarNear()
{
    const_cast<float*>(DAT_011fd954)[0] = 1.0f / DAT_012023e0;
    DAT_011fd958 = 0.0f;
}

extern const double runtimeInitializationDouble5;
extern float DAT_011f474c;
extern float DAT_011f4750;
extern float DAT_011f95f4;
extern float DAT_011f95f8;
extern float DAT_011f95fc;
extern float DAT_011f9600;



// @fnv 0x00b79100
// src: COMMUNITY 0x00b79100
// pdb: ShadowLightShader::SetupGeometryConstants_HighDetailRange | ShadowLightShader.obj | debug, upstream name already matches, high
// pdb params: apGeometry
// pdb locals: adjustedLoadedRange, ploadedRange
void __stdcall ShadowLightShader_SetupGeometryConstants_HighDetailRange(int apGeometry)
{
    if (ShadowConstantEnabled(BSBatchPass::vertexConstants[16]))
    {
        Vec4 v;
        v.x = DAT_011f95f4 - DAT_011f474c;
        v.y = DAT_011f95f8 - DAT_011f4750;
        v.z = DAT_011f95fc - runtimeInitializationDouble5;
        v.w = DAT_011f9600 - runtimeInitializationDouble5;
        *reinterpret_cast<Vec4*>(const_cast<float*>(DAT_011fa2e0)) = v;
    }
}

extern float DAT_011f474c;
extern float DAT_011f4750;
extern float DAT_011f4754;
extern float DAT_011fd8b8;
extern float DAT_011fd8bc;

// @fnv 0x00b79180
// src: COMMUNITY 0x00b79180
// pdb: ShadowLightShader::PostGeometry | ShadowLightShader.obj | retail, object-file run extension, low
// pdb note: debug build links it to ShadowLightShader::SetupGeometryConstants_WorldBoundCenter
// pdb params: apState
// pdb locals: auiCurrentPass, pprop
void __stdcall ShadowLightShader_SetupGeometryConstants_WorldBoundCenter(void* param_1)
{
    if (ShadowConstantEnabled(BSBatchPass::vertexConstants[17]))
    {
        const auto* geometry = static_cast<const NiAVObject*>(param_1);
        const auto* bound = reinterpret_cast<const NiBound*>(geometry->m_kWorldBound);
        const NiPoint3& center = (bound ? *bound : ::DAT_011f4288).m_kCenter;

        float vals[3];
        vals[0] = center.x - DAT_011f474c;
        vals[1] = center.y - DAT_011f4750;
        vals[2] = center.z - DAT_011f4754;
        *(float*)DAT_011fd8b4 = vals[0];
        DAT_011fd8b8 = vals[1];
        DAT_011fd8bc = vals[2];
    }
}


// @fnv 0x00b79930
// src: GUESS 0x00b79930 (confidence: high)
void __fastcall NiD3DPass_ReleasePassReference(NiD3DPass** slot)
{
    NiD3DPass* p = *slot;
    if (p && --p->m_uiRefCount == 0)
        p->DestroyPass();
}

extern MemoryManager g_memoryManager;
inline void* GO::operator new[](std::size_t size)
{
    return g_memoryManager.Allocate(size);
}


// Allocates an array of count GO objects via GO::operator new[] and returns the pointer.
// @fnv 0x00b79a60
GO* __cdecl AllocateGOArray(unsigned int count)
{
    return new GO[count];
}

struct FUN_00b79d80_obj
{
    char pad[0x24];
    bool flag;
};

// @fnv 0x00b79d80
// src: COMMUNITY 0x00b79d80
bool __fastcall NiD3DShader_SetUsesNiRenderState(FUN_00b79d80_obj* self, int edx, bool value)
{
    self->flag = value;
    return true;
}

struct FUN_00b79da0_obj
{
    char pad[0x20];
    bool flag;
};

// Stores the given boolean value into the flag field of the object.
// @fnv 0x00b79da0
// src: XBOX_PDB 0x00b79da0
void __fastcall NiD3DShaderInterface_SetIsBestImplementation(FUN_00b79da0_obj* self, int edx, bool value)
{
    self->flag = value;
}

extern const char g_012022b4_arg1[];

// @fnv 0x00b79dd0
// src: COMMUNITY 0x00b79dd0
const char* __cdecl ShadowLightShader_GetRTTI()
{
    return g_012022b4_arg1;
}

void __cdecl ShadowLightShader_PresetTextureEffectPasses_2x();

struct FUN_00b78980_shell
{
    void __thiscall ShadowLightShader_PresetZOnlyPasses_1x();
    void __thiscall ShadowLightShader_PresetAmbientPasses_1x();
    void __thiscall ConfigureRenderPasses();
    void __thiscall InitGraphicsResources();
    void __thiscall ShadowLightShader_PresetDiffuseDirPasses_1x();
    void __thiscall ShadowLightShader_PresetTexturePasses_1x();
    void __thiscall ShadowLightShader_PresetSpecularPasses_1x();
    void __thiscall ShadowLightShader_PresetEnvMapPasses_1x();
    void __thiscall ShadowLightShader_PresetFogPasses_1x();
    void __thiscall ConfigureBeamPasses();
    void __thiscall ShadowLightShader_PresetLandscape_1x();
    void __thiscall ShadowLightShader_PresetADTPasses_2x();
    void __thiscall ShadowLightShader_PresetADTSPasses_2x();
    void __thiscall ShadowLightShader_PresetADPasses_2x();
    void __thiscall ShadowLightShader_PresetDiffusePasses_2x();
    void __thiscall ShadowLightShader_PresetSpecularPasses_2x();
    void __thiscall ShadowLightShader_PresetEnvMapPasses_2x();
    void __thiscall ShadowLightShader_PresetLandscape_2x();
    void __thiscall ShadowLightShader_PresetRenderNormalsPasses_2x();
    void __thiscall ShadowLightShader_PresetDepthPasses_2x();
    void __thiscall ShadowLightShader_PresetVelocityPasses_2x();
    void __thiscall ShadowLightShader_PresetLocalMapPasses_2x();
    void __thiscall ShadowLightShader_PresetWaterFogPasses_2x();
    void __thiscall ShadowLightShader_ReloadShaders();
};

// @fnv 0x00b78980
// src: XBOX_RETAIL_PDB 0x00b78980
// pdb: ShadowLightShader::ReloadShaders | ShadowLightShader.obj | retail, object-file gap fill, high
void __thiscall FUN_00b78980_shell::ShadowLightShader_ReloadShaders()
{
    ((void(__thiscall*)(void*))(*(void***)this)[0x51])(this);
    ShadowLightShader_PresetZOnlyPasses_1x();
    ShadowLightShader_PresetAmbientPasses_1x();
    ConfigureRenderPasses();
    InitGraphicsResources();
    ShadowLightShader_PresetDiffuseDirPasses_1x();
    ShadowLightShader_PresetTexturePasses_1x();
    ShadowLightShader_PresetSpecularPasses_1x();
    ShadowLightShader_PresetEnvMapPasses_1x();
    ShadowLightShader_PresetFogPasses_1x();
    ConfigureBeamPasses();
    if (fnv_particle_shader_renderer_level >= 2)
    {
        ShadowLightShader_PresetADPasses_2x();
        ShadowLightShader_PresetADTPasses_2x();
        ShadowLightShader_PresetADTSPasses_2x();
        ShadowLightShader_PresetDiffusePasses_2x();
        ShadowLightShader_PresetSpecularPasses_2x();
        ShadowLightShader_PresetEnvMapPasses_2x();
        ShadowLightShader_PresetLandscape_2x();
        ShadowLightShader_PresetRenderNormalsPasses_2x();
        ShadowLightShader_PresetDepthPasses_2x();
        ShadowLightShader_PresetVelocityPasses_2x();
        ShadowLightShader_PresetLocalMapPasses_2x();
        ShadowLightShader_PresetTextureEffectPasses_2x();
        ShadowLightShader_PresetWaterFogPasses_2x();
    }
    else
    {
        ShadowLightShader_PresetLandscape_1x();
    }
}

namespace fnv_00b78ef0 {
struct Matrix_b78ef0
{
    float m[16];
};
void* __stdcall D3DXVec3TransformCoord_00ee6df8(NiPoint3* out, const NiPoint3* v, const Matrix_b78ef0* m);
extern float DAT_011f474c;
extern float DAT_011f4750;
extern float DAT_011f4754;
extern float DAT_011fa2a0;
extern float DAT_011fa2a4;
extern float DAT_011fa2a8;

// @fnv 0x00b78ef0
// pdb: ShadowLightShader::SetupGeometryConstants_EyePos | ShadowLightShader.obj | debug, call graph, low
// pdb params: epass, aWorld, d3dInvWorld
// pdb locals: eyepos, vEyeObjectPos, vEyePos, vEyeDir
void __stdcall UpdateEyePosition(unsigned int type, char* geom, Matrix_b78ef0 matrix)
{
    if (ShadowConstantEnabled(BSBatchPass::vertexConstants[9]) || ShadowConstantEnabled(BSBatchPass::pixelConstants[5]))
    {
        float* eyePos = (float*)DAT_011fd894;
        float* eyeDir = (float*)DAT_011fd8a4;
        switch (type)
        {
        case 0x244:
        case 0x245:
        case 0x246:
        case 0x247:
        case 0x248:
        case 0x249:
        case 0x24a:
        case 0x24b: {
            NiPoint3& pos = *(NiPoint3*)matrix.m;
            pos.x = DAT_011fa2a0;
            pos.y = DAT_011fa2a4;
            pos.z = DAT_011fa2a8;
            NiPoint3 dir;
            dir.x = pos.x - *(float*)(geom + 0x24);
            dir.y = pos.y - *(float*)(geom + 0x28);
            dir.z = pos.z - *(float*)(geom + 0x2c);
            dir.ComputeMagnitude();
            eyeDir[0] = dir.x;
            eyeDir[1] = dir.y;
            eyeDir[2] = dir.z;
            eyeDir[3] = 0.0f;
            pos.x -= DAT_011f474c;
            pos.y -= DAT_011f4750;
            pos.z -= DAT_011f4754;
            eyePos[0] = pos.x;
            eyePos[1] = pos.y;
            eyePos[2] = pos.z;
            eyePos[3] = 1.0f;
            break;
        }
        default: {
            NiPoint3 out;
            NiPoint3 pos;
            pos.x = DAT_011fa2a0;
            pos.y = DAT_011fa2a4;
            pos.z = DAT_011fa2a8;
            D3DXVec3TransformCoord_00ee6df8(&out, &pos, &matrix);
            eyePos[0] = out.x;
            eyePos[1] = out.y;
            eyePos[2] = out.z;
            eyePos[3] = *(float*)(geom + 0x30);
            break;
        }
        }
    }
}
}  // namespace fnv_00b78ef0

struct BSFogProperty;
BSFogProperty* __cdecl BSShaderManager_GetFogProperty(int);
extern unsigned char DAT_011f91c4;
extern float DAT_010af2f0;
extern float DAT_011fa2d4;
extern float DAT_011fa2d8;
extern float DAT_011fa2dc;
struct GeomS
{
    virtual void Gb0();
    virtual void Gb1();
    virtual void Gb2();
    virtual void Gb3();
    virtual void Gb4();
    virtual void Gb5();
    virtual void Gb6();
    virtual void Gb7();
    virtual void Gb8();
    virtual void Gb9();
    virtual void Gb10();
    virtual void Gb11();
    virtual void Gb12();
    virtual void Gb13();
    virtual void Gb14();
    virtual void Gb15();
    virtual void Gb16();
    virtual void Gb17();
    virtual void Gb18();
    virtual void Gb19();
    virtual void Gb20();
    virtual void Gb21();
    virtual void Gb22();
    virtual void Gb23();
    virtual void Gb24();
    virtual void Gb25();
    virtual void Gb26();
    virtual void Gb27();
    virtual void Gb28();
    virtual void Gb29();
    virtual void Gb30();
    virtual void Gb31();
    virtual void Gb32();
    virtual void Gb33();
    virtual void Gb34();
    virtual void Gb35();
    virtual void Gb36();
    virtual void Gb37();
    virtual void Gb38();
    virtual void Gb39();
    virtual void Gb40();
    virtual void Gb41();
    virtual void Gb42();
    virtual void Gb43();
    virtual void Gb44();
    virtual void Gb45();
    virtual void Gb46();
    virtual void Gb47();
    virtual void Gb48();
    virtual void Gb49();
    virtual void Gb50();
    virtual void Gb51();
    virtual void Gb52();
    virtual void Gb53();
    virtual void Gb54();
    virtual void Gb55();
    virtual void Gb56();
    virtual void Gb57();
    virtual void Gb58();
    virtual void Gb59();
    virtual void Gb60();
    virtual int GetFlag(int, int);
};
struct GeomData
{
    char pad[0x20];
    unsigned int uiFlags;
    char pad24[0xc];
    float fAlpha;
};
struct PropS
{
    char pad[8];
    unsigned char bFlag;
};
struct MatS
{
    char pad[0x18];
    unsigned short usFlags;
    unsigned char ucAlpha;
    unsigned short GetField(unsigned short usMask, unsigned short usPos) const
    {
        return (unsigned short)((usFlags & usMask) >> usPos);
    }
    bool GetBit(unsigned short usMask) const
    {
        return (usFlags & usMask) != 0;
    }
};
struct ShaderS
{
    virtual void Va0();
    virtual void Va1();
    virtual void Va2();
    virtual void Va3();
    virtual void Va4();
    virtual void Va5();
    virtual void Va6();
    virtual void Va7();
    virtual void Va8();
    virtual void Va9();
    virtual void Va10();
    virtual void Va11();
    virtual void Va12();
    virtual void Va13();
    virtual void Va14();
    virtual void Va15();
    virtual void Va16();
    virtual void Va17();
    virtual void Va18();
    virtual void Va19();
    virtual void Va20();
    virtual void Va21();
    virtual void Va22();
    virtual void Va23();
    virtual void Va24();
    virtual void Va25();
    virtual void Va26();
    virtual void Va27();
    virtual void Va28();
    virtual void Va29();
    virtual void Va30();
    virtual void Va31();
    virtual void Va32();
    virtual void Va33();
    virtual void Va34();
    virtual void Va35();
    virtual void Va36();
    virtual void Va37();
    virtual void Va38();
    virtual void Va39();
    virtual void Va40();
    virtual void Va41();
    virtual void Va42();
    virtual void Va43();
    virtual void Va44();
    virtual void Va45();
    virtual void Va46();
    virtual void Va47();
    virtual void Va48();
    virtual void Va49();
    virtual void Va50();
    virtual void Va51();
    virtual void Va52();
    virtual void Va53();
    virtual void Va54();
    virtual void Va55();
    virtual void Va56();
    virtual void Va57();
    virtual void Va58();
    virtual void Va59();
    virtual void Va60();
    virtual void Va61();
    virtual void Va62();
    virtual void Va63();
    virtual void Va64();
    virtual void Va65();
    virtual void Va66();
    virtual void Va67();
    virtual void Va68();
    virtual void Va69();
    virtual void Va70();
    virtual void Va71();
    virtual void Va72();
    virtual void Va73();
    virtual void Va74();
    virtual void Va75();
    virtual void Va76();
    virtual void Va77();
    virtual void Va78();
    virtual void Va79();
    virtual void Va80();
    virtual void Va81();
    virtual void Va82();
    virtual void Va83();
    virtual void Va84();
    virtual void SetFog(void*, BSFogProperty*, void*);
    void ShadowLightShader_UpdateTogglesConstantLand(void*, int, GeomS*, int);
    void ApplyFogAndAlpha(unsigned int uiPass, void* pArg2, GeomS* pGeom, void* pArg4, PropS* pProp, MatS* pMatrix);
};

// Sets fog or pass-specific state, then updates DAT_011fa2dc/DAT_011fa2d8 alpha values from the geometry and material flags.
// @fnv 0x00b795b0
// pdb: ShadowLightShader::SetupGeometryConstants_Toggles | ShadowLightShader.obj | debug, call graph, low
// pdb params: epass, pgeometry, pprop, pmaterialProperty, apRenderPass, palphaProp
// pdb locals: pmasktex
void ShaderS::ApplyFogAndAlpha(unsigned int uiPass, void* pArg2, GeomS* pGeom, void* pArg4, PropS* pProp, MatS* pMatrix)
{
    if (!ShadowConstantEnabled(BSBatchPass::pixelConstants[4]))
        return;
    if (uiPass - 0x1f7 <= 0x37)
        ShadowLightShader_UpdateTogglesConstantLand(pArg2, 0, pGeom, 0);
    else
        SetFog(pArg2, BSShaderManager_GetFogProperty(DAT_011f91c4), pArg4);
    if (pProp && !pProp->bFlag)
        DAT_011fa2d4 = 0.0f;
    if (!((((GeomData*)pGeom)->uiFlags & 0x4000) > 0) && (uiPass < 0x248 || uiPass > 0x24b))
    {
        if ((unsigned char)(pMatrix->usFlags >> 9) & 1)
        {
            float fRef = pMatrix->ucAlpha;
            float fAlpha = 1.0 > fRef ? 1.0f : fRef;
            DAT_011fa2dc = fAlpha / 255.0;
        }
        else
        {
            DAT_011fa2dc = pMatrix->GetBit(1) ? DAT_010af2f0 : 0.0f;
        }
        return;
    }
    if (uiPass - 0x248 <= 3)
    {
        DAT_011fa2dc = pGeom->GetFlag(5, 0) ? 1.0f : 0.0f;
        DAT_011fa2d8 = ((GeomData*)pGeom)->fAlpha;
    }
}

namespace fnv_00b7a170 {

// Initializes the shader system, clears constant map entries and pass arrays, releases stored passes, and zeroes the shader state buffers.
// @fnv 0x00b7a170
// pdb: ShadowLightShader::Initialize | ShadowLightShader.obj | retail, object-file run extension, low
// pdb locals: i
bool __fastcall ResetShaderState(BSShader* shader)
{
    shader->BSShader::Initialize();
    BSBatchPass::ClearShadowPrograms();
    BSBatchPass::ClearShadowPasses();
    BSBatchPass::ClearShadowConstants();
    for (auto& mask : BSBatchPass::vertexEnable)
        mask = 0;
    for (auto& mask : BSBatchPass::pixelEnable)
        mask = 0;
    for (auto& mask : BSBatchPass::vertexDisable)
        mask = 0;
    for (auto& mask : BSBatchPass::pixelDisable)
        mask = 0;
    return true;
}
}  // namespace fnv_00b7a170

namespace fnv_00b7a730 {
struct FUN_00b78980_shell
{
    void ShadowLightShader_PresetAmbientPasses_1x();
    void ConfigureRenderPasses();
    void InitGraphicsResources();
    void ShadowLightShader_PresetDiffuseDirPasses_1x();
    void ShadowLightShader_PresetTexturePasses_1x();
    void ShadowLightShader_PresetSpecularPasses_1x();
    void ShadowLightShader_PresetEnvMapPasses_1x();
    void ShadowLightShader_PresetFogPasses_1x();
    void ShadowLightShader_PresetLandscape_1x();
    void ConfigureBeamPasses();
    void ShadowLightShader_PresetZOnlyPasses_1x();
    void ShadowLightShader_PresetConstAlphaPasses_1x();
    void ShadowLightShader_PresetADTPasses_2x();
    void ShadowLightShader_PresetADTSPasses_2x();
    void ShadowLightShader_PresetADPasses_2x();
    void ShadowLightShader_PresetDiffusePasses_2x();
    void ShadowLightShader_PresetSpecularPasses_2x();
    void ShadowLightShader_PresetEnvMapPasses_2x();
    void ShadowLightShader_PresetLandscape_2x();
    void ShadowLightShader_PresetRenderNormalsPasses_2x();
    void ShadowLightShader_PresetDepthPasses_2x();
    void ShadowLightShader_PresetVelocityPasses_2x();
    void ShadowLightShader_PresetLocalMapPasses_2x();
    void ShadowLightShader_PresetWaterFogPasses_2x();
    bool InitializePasses();
};

// Resets all 0x2f7 NiD3DPass entries to DAT_011fdd88, then runs the base pass setup and, at particle shader level >= 2, the extra setup routines; returns true.
// @fnv 0x00b7a730
bool FUN_00b78980_shell::InitializePasses()
{
    for (auto& pass : BSBatchPass::shadowPasses)
    {
        NiD3DPass::CreateD3DPass(pass);
        pass->m_spVertexShader = BSBatchPass::shadowVertexShaders[0].m_pObject;
    }
    ShadowLightShader_PresetZOnlyPasses_1x();
    ShadowLightShader_PresetConstAlphaPasses_1x();
    ShadowLightShader_PresetAmbientPasses_1x();
    ConfigureRenderPasses();
    InitGraphicsResources();
    ShadowLightShader_PresetDiffuseDirPasses_1x();
    ShadowLightShader_PresetTexturePasses_1x();
    ShadowLightShader_PresetSpecularPasses_1x();
    ShadowLightShader_PresetEnvMapPasses_1x();
    ShadowLightShader_PresetFogPasses_1x();
    ConfigureBeamPasses();
    if (fnv_particle_shader_renderer_level >= 2)
    {
        ShadowLightShader_PresetADPasses_2x();
        ShadowLightShader_PresetADTPasses_2x();
        ShadowLightShader_PresetADTSPasses_2x();
        ShadowLightShader_PresetDiffusePasses_2x();
        ShadowLightShader_PresetSpecularPasses_2x();
        ShadowLightShader_PresetEnvMapPasses_2x();
        ShadowLightShader_PresetLandscape_2x();
        ShadowLightShader_PresetRenderNormalsPasses_2x();
        ShadowLightShader_PresetDepthPasses_2x();
        ShadowLightShader_PresetVelocityPasses_2x();
        ShadowLightShader_PresetLocalMapPasses_2x();
        ShadowLightShader_PresetTextureEffectPasses_2x();
        ShadowLightShader_PresetWaterFogPasses_2x();
    }
    else
    {
        ShadowLightShader_PresetLandscape_1x();
    }
    return true;
}
}  // namespace fnv_00b7a730

struct ShaderEntry
{
    const char* f00;
    const char* f01;
    const char* f02;
    const char* f03;
    const char* f04;
    const char* f05;
    const char* f06;
    const char* f07;
    const char* f08;
    const char* f09;
    const char* f10;
    const char* f11;
    const char* f12;
    const char* f13;
    const char* f14;
    const char* f15;
    const char* f16;
    const char* f17;
    const char* f18;
};
// The PC rows contain a path and nine pairs. Compile*Shader can append
// the HDR macro, so give it a writable list with room for a terminator.
struct ShadowShaderMacros
{
    _D3DXMACRO entries[11]{};

    explicit ShadowShaderMacros(const ShaderEntry& e)
        : entries{{e.f01, e.f02}, {e.f03, e.f04}, {e.f05, e.f06},
                  {e.f07, e.f08}, {e.f09, e.f10}, {e.f11, e.f12},
                  {e.f13, e.f14}, {e.f15, e.f16}, {e.f17, e.f18}}
    {}

    explicit ShadowShaderMacros(const char* const (&row)[19])
    {
        for (unsigned i = 0; i < 9; ++i)
            entries[i] = {row[2 * i + 1], row[2 * i + 2]};
    }
};

struct B71 : BSShader
{
    void ShadowLightShader_LoadVertexShaders();
};
// Fills a shader-entry table and creates/refreshes the vertex shader objects in three global arrays, releasing replaced ones.
// @fnv 0x00b71bf0
// src: XBOX_RETAIL_PDB 0x00b71bf0
// pdb: ShadowLightShader::LoadVertexShaders | ShadowLightShader.obj | retail, unique string literal, high
// pdb locals: pvs1sShader, pvs1Shader, ptempFName, pcacheFName, i, pvs2Filename
void B71::ShadowLightShader_LoadVertexShaders()
{
    ShaderEntry shaderEntries[156]{};
    char pathBuffers[2][260];
    shaderEntries[125].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[125].f01 = 0;
    shaderEntries[126].f00 = 0;
    shaderEntries[126].f01 = 0;
    shaderEntries[127].f00 = 0;
    shaderEntries[127].f01 = 0;
    shaderEntries[128].f00 = "lighting\\1x\\v\\diffusePt.v.hlsl";
    shaderEntries[128].f01 = 0;
    shaderEntries[129].f00 = "lighting\\1x\\v\\diffuseDir.v.hlsl";
    shaderEntries[129].f01 = 0;
    shaderEntries[130].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[130].f01 = 0;
    shaderEntries[131].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[131].f01 = "VC";
    shaderEntries[131].f02 = "";
    shaderEntries[131].f03 = 0;
    shaderEntries[132].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[132].f01 = "FACEGENBLEND";
    shaderEntries[132].f02 = "";
    shaderEntries[132].f03 = 0;
    shaderEntries[133].f00 = "lighting\\1x\\v\\specularPt.v.hlsl";
    shaderEntries[133].f01 = 0;
    shaderEntries[134].f00 = "lighting\\1x\\v\\specularDir.v.hlsl";
    shaderEntries[134].f01 = 0;
    shaderEntries[135].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[135].f01 = 0;
    shaderEntries[136].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[136].f01 = "FOG";
    shaderEntries[136].f02 = "";
    shaderEntries[136].f03 = 0;
    shaderEntries[137].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[137].f01 = "VC";
    shaderEntries[137].f02 = "";
    shaderEntries[137].f03 = 0;
    shaderEntries[138].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[138].f01 = "FOG";
    shaderEntries[138].f02 = "";
    shaderEntries[138].f03 = "VC";
    shaderEntries[138].f04 = "";
    shaderEntries[138].f05 = 0;
    shaderEntries[139].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[139].f01 = "FACEGENBLEND";
    shaderEntries[139].f02 = "";
    shaderEntries[139].f03 = 0;
    shaderEntries[140].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[140].f01 = "FACEGENBLEND";
    shaderEntries[140].f02 = "";
    shaderEntries[140].f03 = "FOG";
    shaderEntries[140].f04 = "";
    shaderEntries[140].f05 = 0;
    shaderEntries[141].f00 = "lighting\\1x\\v\\ambDiffuseDirAndPt.v.hlsl";
    shaderEntries[141].f01 = 0;
    shaderEntries[142].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[142].f01 = "FOG";
    shaderEntries[142].f02 = "";
    shaderEntries[142].f03 = "NO_TEX";
    shaderEntries[142].f04 = "";
    shaderEntries[142].f05 = 0;
    shaderEntries[143].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[143].f01 = "FOG";
    shaderEntries[143].f02 = "";
    shaderEntries[143].f03 = "TEX";
    shaderEntries[143].f04 = "";
    shaderEntries[143].f05 = 0;
    shaderEntries[144].f00 = "lighting\\1x\\v\\envmap.v.hlsl";
    shaderEntries[144].f01 = 0;
    shaderEntries[145].f00 = "lighting\\1x\\v\\vertDir.v.hlsl";
    shaderEntries[145].f01 = 0;
    shaderEntries[146].f00 = "lighting\\1x\\v\\vertDir.v.hlsl";
    shaderEntries[146].f01 = "VC";
    shaderEntries[146].f02 = "";
    shaderEntries[146].f03 = 0;
    shaderEntries[147].f00 = "lighting\\1x\\v\\vertDirAndPt.v.hlsl";
    shaderEntries[147].f01 = 0;
    shaderEntries[148].f00 = "lighting\\1x\\v\\vertDirAndPt.v.hlsl";
    shaderEntries[148].f01 = "VC";
    shaderEntries[148].f02 = "";
    shaderEntries[148].f03 = 0;
    shaderEntries[149].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[149].f01 = "SI";
    shaderEntries[149].f02 = "";
    shaderEntries[149].f03 = 0;
    shaderEntries[150].f00 = "lighting\\1x\\v\\land.v.hlsl";
    shaderEntries[150].f01 = 0;
    shaderEntries[151].f00 = "lighting\\1x\\v\\land.v.hlsl";
    shaderEntries[151].f01 = "LANDALPHA";
    shaderEntries[151].f02 = "";
    shaderEntries[151].f03 = 0;
    shaderEntries[152].f00 = "lighting\\1x\\v\\land.v.hlsl";
    shaderEntries[152].f01 = "LANDALPHA";
    shaderEntries[152].f02 = "";
    shaderEntries[152].f03 = "SI";
    shaderEntries[152].f04 = "";
    shaderEntries[152].f05 = 0;
    shaderEntries[153].f00 = "lighting\\1x\\v\\land.v.hlsl";
    shaderEntries[153].f01 = "PTLIGHT";
    shaderEntries[153].f02 = "";
    shaderEntries[153].f03 = 0;
    shaderEntries[154].f00 = "lighting\\1x\\v\\land.v.hlsl";
    shaderEntries[154].f01 = "LANDALPHA";
    shaderEntries[154].f02 = "";
    shaderEntries[154].f03 = "PTLIGHT";
    shaderEntries[154].f04 = "";
    shaderEntries[154].f05 = 0;
    shaderEntries[155].f00 = 0;
    shaderEntries[155].f01 = 0;
    shaderEntries[103].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[103].f01 = "SKIN";
    shaderEntries[103].f02 = "";
    shaderEntries[103].f03 = 0;
    shaderEntries[104].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[104].f01 = "SKIN";
    shaderEntries[104].f02 = "";
    shaderEntries[104].f03 = "FOG";
    shaderEntries[104].f04 = "";
    shaderEntries[104].f05 = "NO_TEX";
    shaderEntries[104].f06 = "";
    shaderEntries[104].f07 = 0;
    shaderEntries[105].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[105].f01 = "SKIN";
    shaderEntries[105].f02 = "";
    shaderEntries[105].f03 = "FOG";
    shaderEntries[105].f04 = "";
    shaderEntries[105].f05 = "TEX";
    shaderEntries[105].f06 = "";
    shaderEntries[105].f07 = 0;
    shaderEntries[106].f00 = "lighting\\1x\\v\\diffusePt.v.hlsl";
    shaderEntries[106].f01 = "SKIN";
    shaderEntries[106].f02 = "";
    shaderEntries[106].f03 = 0;
    shaderEntries[107].f00 = "lighting\\1x\\v\\diffuseDir.v.hlsl";
    shaderEntries[107].f01 = "SKIN";
    shaderEntries[107].f02 = "";
    shaderEntries[107].f03 = 0;
    shaderEntries[108].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[108].f01 = "SKIN";
    shaderEntries[108].f02 = "";
    shaderEntries[108].f03 = 0;
    shaderEntries[109].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[109].f01 = "SKIN";
    shaderEntries[109].f02 = "";
    shaderEntries[109].f03 = "VC";
    shaderEntries[109].f04 = "";
    shaderEntries[109].f05 = 0;
    shaderEntries[110].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[110].f01 = "SKIN";
    shaderEntries[110].f02 = "";
    shaderEntries[110].f03 = "FACEGENBLEND";
    shaderEntries[110].f04 = "";
    shaderEntries[110].f05 = 0;
    shaderEntries[111].f00 = "lighting\\1x\\v\\specularPt.v.hlsl";
    shaderEntries[111].f01 = "SKIN";
    shaderEntries[111].f02 = "";
    shaderEntries[111].f03 = 0;
    shaderEntries[112].f00 = "lighting\\1x\\v\\specularDir.v.hlsl";
    shaderEntries[112].f01 = "SKIN";
    shaderEntries[112].f02 = "";
    shaderEntries[112].f03 = 0;
    shaderEntries[113].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[113].f01 = "SKIN";
    shaderEntries[113].f02 = "";
    shaderEntries[113].f03 = 0;
    shaderEntries[114].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[114].f01 = "SKIN";
    shaderEntries[114].f02 = "";
    shaderEntries[114].f03 = "VC";
    shaderEntries[114].f04 = "";
    shaderEntries[114].f05 = 0;
    shaderEntries[115].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[115].f01 = "SKIN";
    shaderEntries[115].f02 = "";
    shaderEntries[115].f03 = "FOG";
    shaderEntries[115].f04 = "";
    shaderEntries[115].f05 = 0;
    shaderEntries[116].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[116].f01 = "SKIN";
    shaderEntries[116].f02 = "";
    shaderEntries[116].f03 = "FOG";
    shaderEntries[116].f04 = "";
    shaderEntries[116].f05 = "VC";
    shaderEntries[116].f06 = "";
    shaderEntries[116].f07 = 0;
    shaderEntries[117].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[117].f01 = "SKIN";
    shaderEntries[117].f02 = "";
    shaderEntries[117].f03 = "FACEGENBLEND";
    shaderEntries[117].f04 = "";
    shaderEntries[117].f05 = 0;
    shaderEntries[118].f00 = "lighting\\1x\\v\\ambDiffuseDirTexture.v.hlsl";
    shaderEntries[118].f01 = "SKIN";
    shaderEntries[118].f02 = "";
    shaderEntries[118].f03 = "FACEGENBLEND";
    shaderEntries[118].f04 = "";
    shaderEntries[118].f05 = "FOG";
    shaderEntries[118].f06 = "";
    shaderEntries[118].f07 = 0;
    shaderEntries[119].f00 = "lighting\\1x\\v\\ambDiffuseDirAndPt.v.hlsl";
    shaderEntries[119].f01 = "SKIN";
    shaderEntries[119].f02 = "";
    shaderEntries[119].f03 = 0;
    shaderEntries[120].f00 = "lighting\\1x\\v\\envmap.v.hlsl";
    shaderEntries[120].f01 = "SKIN";
    shaderEntries[120].f02 = "";
    shaderEntries[120].f03 = 0;
    shaderEntries[121].f00 = 0;
    shaderEntries[121].f01 = 0;
    shaderEntries[122].f00 = 0;
    shaderEntries[122].f01 = 0;
    shaderEntries[123].f00 = "lighting\\1x\\v\\base.v.hlsl";
    shaderEntries[123].f01 = "SKIN";
    shaderEntries[123].f02 = "";
    shaderEntries[123].f03 = "SI";
    shaderEntries[123].f04 = "";
    shaderEntries[123].f05 = 0;
    shaderEntries[124].f00 = 0;
    shaderEntries[124].f01 = 0;
    shaderEntries[0].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[0].f01 = 0;
    shaderEntries[1].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[1].f01 = "LOD";
    shaderEntries[1].f02 = "";
    shaderEntries[1].f03 = 0;
    shaderEntries[2].f00 = "lighting\\2x\\v\\landlod.v.hlsl";
    shaderEntries[2].f01 = "MODELSPACENORM";
    shaderEntries[2].f02 = "";
    shaderEntries[2].f03 = "LODLANDCLIP";
    shaderEntries[2].f04 = "";
    shaderEntries[2].f05 = "GEOMORPH";
    shaderEntries[2].f06 = "";
    shaderEntries[2].f07 = 0;
    shaderEntries[3].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[3].f01 = "SKIN";
    shaderEntries[3].f02 = "";
    shaderEntries[3].f03 = 0;
    shaderEntries[4].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[4].f01 = "PROJ_SHADOW";
    shaderEntries[4].f02 = "";
    shaderEntries[4].f03 = 0;
    shaderEntries[5].f00 = "lighting\\2x\\v\\landlod.v.hlsl";
    shaderEntries[5].f01 = "MODELSPACENORM";
    shaderEntries[5].f02 = "";
    shaderEntries[5].f03 = "PROJ_SHADOW";
    shaderEntries[5].f04 = "";
    shaderEntries[5].f05 = "LODLANDCLIP";
    shaderEntries[5].f06 = "";
    shaderEntries[5].f07 = "GEOMORPH";
    shaderEntries[5].f08 = "";
    shaderEntries[5].f09 = 0;
    shaderEntries[5].f10 = 0;
    shaderEntries[5].f11 = 0;
    shaderEntries[5].f12 = 0;
    shaderEntries[5].f13 = 0;
    shaderEntries[5].f14 = 0;
    shaderEntries[5].f15 = 0;
    shaderEntries[5].f16 = 0;
    shaderEntries[5].f17 = 0;
    shaderEntries[5].f18 = 0;
    shaderEntries[6].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[6].f01 = "SKIN";
    shaderEntries[6].f02 = "";
    shaderEntries[6].f03 = "PROJ_SHADOW";
    shaderEntries[6].f04 = "";
    shaderEntries[6].f05 = 0;
    shaderEntries[7].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[7].f01 = "STBB";
    shaderEntries[7].f02 = "";
    shaderEntries[7].f03 = 0;
    shaderEntries[8].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[8].f01 = "LIGHTS";
    shaderEntries[8].f02 = "2";
    shaderEntries[8].f03 = 0;
    shaderEntries[9].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[9].f01 = "LIGHTS";
    shaderEntries[9].f02 = "2";
    shaderEntries[9].f03 = "SKIN";
    shaderEntries[9].f04 = "";
    shaderEntries[9].f05 = 0;
    shaderEntries[10].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[10].f01 = "LIGHTS";
    shaderEntries[10].f02 = "2";
    shaderEntries[10].f03 = "PROJ_SHADOW";
    shaderEntries[10].f04 = "";
    shaderEntries[10].f05 = 0;
    shaderEntries[11].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[11].f01 = "LIGHTS";
    shaderEntries[11].f02 = "2";
    shaderEntries[11].f03 = "SKIN";
    shaderEntries[11].f04 = "";
    shaderEntries[11].f05 = "PROJ_SHADOW";
    shaderEntries[11].f06 = "";
    shaderEntries[11].f07 = 0;
    shaderEntries[12].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[12].f01 = "SPECULAR";
    shaderEntries[12].f02 = "";
    shaderEntries[12].f03 = 0;
    shaderEntries[13].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[13].f01 = "SPECULAR";
    shaderEntries[13].f02 = "";
    shaderEntries[13].f03 = "SKIN";
    shaderEntries[13].f04 = "";
    shaderEntries[13].f05 = 0;
    shaderEntries[14].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[14].f01 = "SPECULAR";
    shaderEntries[14].f02 = "";
    shaderEntries[14].f03 = "PROJ_SHADOW";
    shaderEntries[14].f04 = "";
    shaderEntries[14].f05 = 0;
    shaderEntries[15].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[15].f01 = "SPECULAR";
    shaderEntries[15].f02 = "";
    shaderEntries[15].f03 = "SKIN";
    shaderEntries[15].f04 = "";
    shaderEntries[15].f05 = "PROJ_SHADOW";
    shaderEntries[15].f06 = "";
    shaderEntries[15].f07 = 0;
    shaderEntries[16].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[16].f01 = "SPECULAR";
    shaderEntries[16].f02 = "";
    shaderEntries[16].f03 = "LIGHTS";
    shaderEntries[16].f04 = "2";
    shaderEntries[16].f05 = 0;
    shaderEntries[17].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[17].f01 = "SPECULAR";
    shaderEntries[17].f02 = "";
    shaderEntries[17].f03 = "LIGHTS";
    shaderEntries[17].f04 = "2";
    shaderEntries[17].f05 = "SKIN";
    shaderEntries[17].f06 = "";
    shaderEntries[17].f07 = 0;
    shaderEntries[18].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[18].f01 = "SPECULAR";
    shaderEntries[18].f02 = "";
    shaderEntries[18].f03 = "LIGHTS";
    shaderEntries[18].f04 = "2";
    shaderEntries[18].f05 = "PROJ_SHADOW";
    shaderEntries[18].f06 = "";
    shaderEntries[18].f07 = 0;
    shaderEntries[19].f00 = "lighting\\2x\\v\\ADTS.v.hlsl";
    shaderEntries[19].f01 = "SPECULAR";
    shaderEntries[19].f02 = "";
    shaderEntries[19].f03 = "LIGHTS";
    shaderEntries[19].f04 = "2";
    shaderEntries[19].f05 = "SKIN";
    shaderEntries[19].f06 = "";
    shaderEntries[19].f07 = "PROJ_SHADOW";
    shaderEntries[19].f08 = "";
    shaderEntries[19].f09 = 0;
    shaderEntries[19].f10 = 0;
    shaderEntries[19].f11 = 0;
    shaderEntries[19].f12 = 0;
    shaderEntries[19].f13 = 0;
    shaderEntries[19].f14 = 0;
    shaderEntries[19].f15 = 0;
    shaderEntries[19].f16 = 0;
    shaderEntries[19].f17 = 0;
    shaderEntries[19].f18 = 0;
    shaderEntries[20].f00 = "lighting\\2x\\v\\ADTS10.v.hlsl";
    shaderEntries[20].f01 = "LIGHTS";
    shaderEntries[20].f02 = "9";
    shaderEntries[20].f03 = 0;
    shaderEntries[21].f00 = "lighting\\2x\\v\\ADTS10.v.hlsl";
    shaderEntries[21].f01 = "LIGHTS";
    shaderEntries[21].f02 = "9";
    shaderEntries[21].f03 = "SKIN";
    shaderEntries[21].f04 = "";
    shaderEntries[21].f05 = 0;
    shaderEntries[22].f00 = "lighting\\2x\\v\\ADTS10.v.hlsl";
    shaderEntries[22].f01 = "LIGHTS";
    shaderEntries[22].f02 = "4";
    shaderEntries[22].f03 = 0;
    shaderEntries[23].f00 = "lighting\\2x\\v\\ADTS10.v.hlsl";
    shaderEntries[23].f01 = "OPT";
    shaderEntries[23].f02 = "";
    shaderEntries[23].f03 = "LIGHTS";
    shaderEntries[23].f04 = "4";
    shaderEntries[23].f05 = 0;
    shaderEntries[24].f00 = "lighting\\2x\\v\\ADTS10.v.hlsl";
    shaderEntries[24].f01 = "LIGHTS";
    shaderEntries[24].f02 = "4";
    shaderEntries[24].f03 = "SKIN";
    shaderEntries[24].f04 = "";
    shaderEntries[24].f05 = 0;
    shaderEntries[25].f00 = "lighting\\2x\\v\\ADTS10.v.hlsl";
    shaderEntries[25].f01 = "SPECULAR";
    shaderEntries[25].f02 = "";
    shaderEntries[25].f03 = "LIGHTS";
    shaderEntries[25].f04 = "4";
    shaderEntries[25].f05 = 0;
    shaderEntries[26].f00 = "lighting\\2x\\v\\ADTS10.v.hlsl";
    shaderEntries[26].f01 = "OPT";
    shaderEntries[26].f02 = "";
    shaderEntries[26].f03 = "SPECULAR";
    shaderEntries[26].f04 = "";
    shaderEntries[26].f05 = "LIGHTS";
    shaderEntries[26].f06 = "4";
    shaderEntries[26].f07 = 0;
    shaderEntries[27].f00 = "lighting\\2x\\v\\ADTS10.v.hlsl";
    shaderEntries[27].f01 = "SPECULAR";
    shaderEntries[27].f02 = "";
    shaderEntries[27].f03 = "LIGHTS";
    shaderEntries[27].f04 = "4";
    shaderEntries[27].f05 = "SKIN";
    shaderEntries[27].f06 = "";
    shaderEntries[27].f07 = 0;
    shaderEntries[28].f00 = "lighting\\2x\\v\\AD.v.hlsl";
    shaderEntries[28].f01 = "LIGHTS";
    shaderEntries[28].f02 = "2";
    shaderEntries[28].f03 = 0;
    shaderEntries[29].f00 = "lighting\\2x\\v\\AD.v.hlsl";
    shaderEntries[29].f01 = "LIGHTS";
    shaderEntries[29].f02 = "2";
    shaderEntries[29].f03 = "SKIN";
    shaderEntries[29].f04 = "";
    shaderEntries[29].f05 = 0;
    shaderEntries[30].f00 = "lighting\\2x\\v\\AD.v.hlsl";
    shaderEntries[30].f01 = "LIGHTS";
    shaderEntries[30].f02 = "2";
    shaderEntries[30].f03 = "PROJ_SHADOW";
    shaderEntries[30].f04 = "";
    shaderEntries[30].f05 = 0;
    shaderEntries[31].f00 = "lighting\\2x\\v\\AD.v.hlsl";
    shaderEntries[31].f01 = "LIGHTS";
    shaderEntries[31].f02 = "2";
    shaderEntries[31].f03 = "SKIN";
    shaderEntries[31].f04 = "";
    shaderEntries[31].f05 = "PROJ_SHADOW";
    shaderEntries[31].f06 = "";
    shaderEntries[31].f07 = 0;
    shaderEntries[32].f00 = "lighting\\2x\\v\\AD.v.hlsl";
    shaderEntries[32].f01 = "LIGHTS";
    shaderEntries[32].f02 = "3";
    shaderEntries[32].f03 = 0;
    shaderEntries[33].f00 = "lighting\\2x\\v\\AD.v.hlsl";
    shaderEntries[33].f01 = "LIGHTS";
    shaderEntries[33].f02 = "3";
    shaderEntries[33].f03 = "SKIN";
    shaderEntries[33].f04 = "";
    shaderEntries[33].f05 = 0;
    shaderEntries[34].f00 = "lighting\\2x\\v\\AD.v.hlsl";
    shaderEntries[34].f01 = "LIGHTS";
    shaderEntries[34].f02 = "3";
    shaderEntries[34].f03 = "PROJ_SHADOW";
    shaderEntries[34].f04 = "";
    shaderEntries[34].f05 = 0;
    shaderEntries[35].f00 = "lighting\\2x\\v\\AD.v.hlsl";
    shaderEntries[35].f01 = "LIGHTS";
    shaderEntries[35].f02 = "3";
    shaderEntries[35].f03 = "SKIN";
    shaderEntries[35].f04 = "";
    shaderEntries[35].f05 = "PROJ_SHADOW";
    shaderEntries[35].f06 = "";
    shaderEntries[35].f07 = 0;
    shaderEntries[36].f00 = "lighting\\2x\\v\\DiffusePt.v.hlsl";
    shaderEntries[36].f01 = "LIGHTS";
    shaderEntries[36].f02 = "2";
    shaderEntries[36].f03 = 0;
    shaderEntries[37].f00 = "lighting\\2x\\v\\DiffusePt.v.hlsl";
    shaderEntries[37].f01 = "LIGHTS";
    shaderEntries[37].f02 = "2";
    shaderEntries[37].f03 = "SKIN";
    shaderEntries[37].f04 = "";
    shaderEntries[37].f05 = 0;
    shaderEntries[38].f00 = "lighting\\2x\\v\\DiffusePt.v.hlsl";
    shaderEntries[38].f01 = "LIGHTS";
    shaderEntries[38].f02 = "3";
    shaderEntries[38].f03 = 0;
    shaderEntries[39].f00 = "lighting\\2x\\v\\DiffusePt.v.hlsl";
    shaderEntries[39].f01 = "LIGHTS";
    shaderEntries[39].f02 = "3";
    shaderEntries[39].f03 = "SKIN";
    shaderEntries[39].f04 = "";
    shaderEntries[39].f05 = 0;
    shaderEntries[40].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[40].f01 = 0;
    shaderEntries[41].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[41].f01 = "SKIN";
    shaderEntries[41].f02 = "";
    shaderEntries[41].f03 = 0;
    shaderEntries[42].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[42].f01 = "PROJ_SHADOW";
    shaderEntries[42].f02 = "";
    shaderEntries[42].f03 = 0;
    shaderEntries[43].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[43].f01 = "SKIN";
    shaderEntries[43].f02 = "";
    shaderEntries[43].f03 = "PROJ_SHADOW";
    shaderEntries[43].f04 = "";
    shaderEntries[43].f05 = 0;
    shaderEntries[44].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[44].f01 = "POINT";
    shaderEntries[44].f02 = "";
    shaderEntries[44].f03 = 0;
    shaderEntries[45].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[45].f01 = "SKIN";
    shaderEntries[45].f02 = "";
    shaderEntries[45].f03 = "POINT";
    shaderEntries[45].f04 = "";
    shaderEntries[45].f05 = 0;
    shaderEntries[46].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[46].f01 = "NUM_PT_LIGHTS";
    shaderEntries[46].f02 = "2";
    shaderEntries[46].f03 = "POINT";
    shaderEntries[46].f04 = "";
    shaderEntries[46].f05 = 0;
    shaderEntries[47].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[47].f01 = "NUM_PT_LIGHTS";
    shaderEntries[47].f02 = "2";
    shaderEntries[47].f03 = "SKIN";
    shaderEntries[47].f04 = "";
    shaderEntries[47].f05 = "POINT";
    shaderEntries[47].f06 = "";
    shaderEntries[47].f07 = 0;
    shaderEntries[48].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[48].f01 = "NUM_PT_LIGHTS";
    shaderEntries[48].f02 = "3";
    shaderEntries[48].f03 = "POINT";
    shaderEntries[48].f04 = "";
    shaderEntries[48].f05 = 0;
    shaderEntries[49].f00 = "lighting\\2x\\v\\Specular.v.hlsl";
    shaderEntries[49].f01 = "NUM_PT_LIGHTS";
    shaderEntries[49].f02 = "3";
    shaderEntries[49].f03 = "SKIN";
    shaderEntries[49].f04 = "";
    shaderEntries[49].f05 = "POINT";
    shaderEntries[49].f06 = "";
    shaderEntries[49].f07 = 0;
    shaderEntries[50].f00 = "lighting\\2x\\v\\EnvMap.v.hlsl";
    shaderEntries[50].f01 = "ENVMAP";
    shaderEntries[50].f02 = "";
    shaderEntries[50].f03 = 0;
    shaderEntries[51].f00 = "lighting\\2x\\v\\EnvMap.v.hlsl";
    shaderEntries[51].f01 = "SKIN";
    shaderEntries[51].f02 = "";
    shaderEntries[51].f03 = "ENVMAP";
    shaderEntries[51].f04 = "";
    shaderEntries[51].f05 = 0;
    shaderEntries[52].f00 = "lighting\\2x\\v\\EnvMap.v.hlsl";
    shaderEntries[52].f01 = "ENVMAP";
    shaderEntries[52].f02 = "";
    shaderEntries[52].f03 = "EYE";
    shaderEntries[52].f04 = 0;
    shaderEntries[52].f05 = 0;
    shaderEntries[53].f00 = "lighting\\2x\\v\\land.v.hlsl";
    shaderEntries[53].f01 = "PROJ_SHADOW";
    shaderEntries[53].f02 = "";
    shaderEntries[53].f03 = 0;
    shaderEntries[54].f00 = "lighting\\2x\\v\\land.v.hlsl";
    shaderEntries[54].f01 = "LANDALPHA";
    shaderEntries[54].f02 = "";
    shaderEntries[54].f03 = "PROJ_SHADOW";
    shaderEntries[54].f04 = "";
    shaderEntries[54].f05 = 0;
    shaderEntries[55].f00 = "lighting\\2x\\v\\landlighting.v.hlsl";
    shaderEntries[55].f01 = "DIFF";
    shaderEntries[55].f02 = "";
    shaderEntries[55].f03 = "PTLIGHT";
    shaderEntries[55].f04 = "";
    shaderEntries[55].f05 = 0;
    shaderEntries[56].f00 = "lighting\\2x\\v\\landlighting.v.hlsl";
    shaderEntries[56].f01 = "SPECULAR";
    shaderEntries[56].f02 = "";
    shaderEntries[56].f03 = 0;
    shaderEntries[57].f00 = 0;
    shaderEntries[58].f00 = "lighting\\2x\\v\\landlighting.v.hlsl";
    shaderEntries[58].f01 = "LANDALPHA";
    shaderEntries[58].f02 = "";
    shaderEntries[58].f03 = "DIFF";
    shaderEntries[58].f04 = "";
    shaderEntries[58].f05 = "PTLIGHT";
    shaderEntries[58].f06 = "";
    shaderEntries[58].f07 = 0;
    shaderEntries[59].f00 = "lighting\\2x\\v\\landlighting.v.hlsl";
    shaderEntries[59].f01 = "LANDALPHA";
    shaderEntries[59].f02 = "";
    shaderEntries[59].f03 = "SPECULAR";
    shaderEntries[59].f04 = "";
    shaderEntries[59].f05 = 0;
    shaderEntries[60].f00 = 0;
    shaderEntries[61].f00 = "lighting\\2x\\v\\landlighting.v.hlsl";
    shaderEntries[61].f01 = "SPECULAR";
    shaderEntries[61].f02 = "";
    shaderEntries[61].f03 = "PROJ_SHADOW";
    shaderEntries[61].f04 = "";
    shaderEntries[61].f05 = 0;
    shaderEntries[62].f00 = "lighting\\2x\\v\\landlighting.v.hlsl";
    shaderEntries[62].f01 = "LANDALPHA";
    shaderEntries[62].f02 = "";
    shaderEntries[62].f03 = "SPECULAR";
    shaderEntries[62].f04 = "";
    shaderEntries[62].f05 = "PROJ_SHADOW";
    shaderEntries[62].f06 = "";
    shaderEntries[62].f07 = 0;
    shaderEntries[63].f00 = "lighting\\2x\\v\\depthmap.v.hlsl";
    shaderEntries[63].f01 = "DEPTHMAP";
    shaderEntries[63].f02 = "";
    shaderEntries[63].f03 = 0;
    shaderEntries[64].f00 = "lighting\\2x\\v\\depthmap.v.hlsl";
    shaderEntries[64].f01 = "DEPTHMAP";
    shaderEntries[64].f02 = "";
    shaderEntries[64].f03 = "ALPHATEST";
    shaderEntries[64].f04 = "";
    shaderEntries[64].f05 = 0;
    shaderEntries[65].f00 = "lighting\\2x\\v\\depthmap.v.hlsl";
    shaderEntries[65].f01 = "DEPTHMAP";
    shaderEntries[65].f02 = "";
    shaderEntries[65].f03 = "SKIN";
    shaderEntries[65].f04 = "";
    shaderEntries[65].f05 = 0;
    shaderEntries[66].f00 = "lighting\\2x\\v\\depthmap.v.hlsl";
    shaderEntries[66].f01 = "DEPTHMAP";
    shaderEntries[66].f02 = "";
    shaderEntries[66].f03 = "SKIN";
    shaderEntries[66].f04 = "";
    shaderEntries[66].f05 = "ALPHATEST";
    shaderEntries[66].f06 = "";
    shaderEntries[66].f07 = 0;
    shaderEntries[67].f00 = "lighting\\2x\\v\\depthmap.v.hlsl";
    shaderEntries[67].f01 = "DEPTHMAP";
    shaderEntries[67].f02 = "";
    shaderEntries[67].f03 = "WATERDEPTH";
    shaderEntries[67].f04 = "";
    shaderEntries[67].f05 = 0;
    shaderEntries[68].f00 = "lighting\\2x\\v\\renderNormals.v.hlsl";
    shaderEntries[68].f01 = 0;
    shaderEntries[69].f00 = "lighting\\2x\\v\\renderNormals.v.hlsl";
    shaderEntries[69].f01 = "SKIN";
    shaderEntries[69].f02 = "";
    shaderEntries[69].f03 = 0;
    shaderEntries[70].f00 = "lighting\\2x\\v\\renderNormals.v.hlsl";
    shaderEntries[70].f01 = "FIRE";
    shaderEntries[70].f02 = "";
    shaderEntries[70].f03 = 0;
    shaderEntries[71].f00 = "lighting\\2x\\v\\renderNormals.v.hlsl";
    shaderEntries[71].f01 = "CLEAR";
    shaderEntries[71].f02 = "";
    shaderEntries[71].f03 = 0;
    shaderEntries[72].f00 = "lighting\\2x\\v\\renderNormals.v.hlsl";
    shaderEntries[72].f01 = "CLEAR";
    shaderEntries[72].f02 = "";
    shaderEntries[72].f03 = "SKIN";
    shaderEntries[72].f04 = "";
    shaderEntries[72].f05 = 0;
    shaderEntries[73].f00 = "lighting\\2x\\v\\renderDepth.v.hlsl";
    shaderEntries[73].f01 = 0;
    shaderEntries[74].f00 = "lighting\\2x\\v\\renderDepth.v.hlsl";
    shaderEntries[74].f01 = "SKIN";
    shaderEntries[74].f02 = "";
    shaderEntries[74].f03 = 0;
    shaderEntries[75].f00 = "lighting\\2x\\v\\renderDepth.v.hlsl";
    shaderEntries[75].f01 = "MODELSPACENORM";
    shaderEntries[75].f02 = "";
    shaderEntries[75].f03 = 0;
    shaderEntries[76].f00 = "lighting\\2x\\v\\renderVelocity.v.hlsl";
    shaderEntries[76].f01 = 0;
    shaderEntries[77].f00 = "lighting\\2x\\v\\renderVelocity.v.hlsl";
    shaderEntries[77].f01 = "SKIN";
    shaderEntries[77].f02 = "";
    shaderEntries[77].f03 = 0;
    shaderEntries[78].f00 = "lighting\\2x\\v\\land.v.hlsl";
    shaderEntries[78].f01 = 0;
    shaderEntries[79].f00 = "lighting\\2x\\v\\land.v.hlsl";
    shaderEntries[79].f01 = "LANDALPHA";
    shaderEntries[79].f02 = "";
    shaderEntries[79].f03 = 0;
    shaderEntries[80].f00 = "lighting\\2x\\v\\land.v.hlsl";
    shaderEntries[80].f01 = "LANDLO";
    shaderEntries[80].f02 = "";
    shaderEntries[80].f03 = "FOG";
    shaderEntries[80].f04 = "";
    shaderEntries[80].f05 = 0;
    shaderEntries[81].f00 = "lighting\\2x\\v\\land.v.hlsl";
    shaderEntries[81].f01 = "LANDALPHA";
    shaderEntries[81].f02 = "";
    shaderEntries[81].f03 = "SI";
    shaderEntries[81].f04 = "";
    shaderEntries[81].f05 = 0;
    shaderEntries[82].f00 = "lighting\\2x\\v\\land.v.hlsl";
    shaderEntries[82].f01 = "PTLIGHT";
    shaderEntries[82].f02 = "";
    shaderEntries[82].f03 = 0;
    shaderEntries[83].f00 = "lighting\\2x\\v\\land.v.hlsl";
    shaderEntries[83].f01 = "LANDALPHA";
    shaderEntries[83].f02 = "";
    shaderEntries[83].f03 = "PTLIGHT";
    shaderEntries[83].f04 = "";
    shaderEntries[83].f05 = 0;
    shaderEntries[84].f00 = "lighting\\2x\\v\\localMap.v.hlsl";
    shaderEntries[84].f01 = 0;
    shaderEntries[85].f00 = "lighting\\2x\\v\\localMap.v.hlsl";
    shaderEntries[85].f01 = "SKIN";
    shaderEntries[85].f02 = "";
    shaderEntries[85].f03 = 0;
    shaderEntries[86].f00 = "lighting\\2x\\v\\localMap.v.hlsl";
    shaderEntries[86].f01 = "CLEAR";
    shaderEntries[86].f02 = "";
    shaderEntries[86].f03 = 0;
    shaderEntries[87].f00 = "lighting\\1x\\v\\texEffect.v.hlsl";
    shaderEntries[87].f01 = 0;
    shaderEntries[88].f00 = "lighting\\1x\\v\\texEffect.v.hlsl";
    shaderEntries[88].f01 = "SKIN";
    shaderEntries[88].f02 = "";
    shaderEntries[88].f03 = 0;
    shaderEntries[89].f00 = "lighting\\2x\\v\\SimpleShadow.v.hlsl";
    shaderEntries[89].f01 = "SHADOWMAP";
    shaderEntries[89].f02 = "";
    shaderEntries[89].f03 = 0;
    shaderEntries[90].f00 = "lighting\\2x\\v\\SimpleShadow.v.hlsl";
    shaderEntries[90].f01 = "SHADOWMAP";
    shaderEntries[90].f02 = "";
    shaderEntries[90].f03 = "SKIN";
    shaderEntries[90].f04 = "";
    shaderEntries[90].f05 = 0;
    shaderEntries[91].f00 = "lighting\\2x\\v\\SimpleShadow.v.hlsl";
    shaderEntries[91].f01 = "SHADOWMAP";
    shaderEntries[91].f02 = "";
    shaderEntries[91].f03 = "LAND";
    shaderEntries[91].f04 = "";
    shaderEntries[91].f05 = "VC";
    shaderEntries[91].f06 = "";
    shaderEntries[91].f07 = 0;
    shaderEntries[92].f00 = "lighting\\2x\\v\\WaterFog.v.hlsl";
    shaderEntries[92].f01 = 0;
    shaderEntries[93].f00 = "lighting\\2x\\v\\WaterFog.v.hlsl";
    shaderEntries[93].f01 = "SKIN";
    shaderEntries[93].f02 = "";
    shaderEntries[93].f03 = 0;
    shaderEntries[94].f00 = "lighting\\2x\\v\\WaterFog.v.hlsl";
    shaderEntries[94].f01 = "TEXCOORD";
    shaderEntries[94].f02 = "";
    shaderEntries[94].f03 = 0;
    shaderEntries[95].f00 = "lighting\\2x\\v\\WaterFog.v.hlsl";
    shaderEntries[95].f01 = "SKIN";
    shaderEntries[95].f02 = "";
    shaderEntries[95].f03 = "TEXCOORD";
    shaderEntries[95].f04 = "";
    shaderEntries[95].f05 = 0;
    shaderEntries[96].f00 = "lighting\\2x\\v\\WaterFog.v.hlsl";
    shaderEntries[96].f01 = "VC";
    shaderEntries[96].f02 = "";
    shaderEntries[96].f03 = 0;
    shaderEntries[97].f00 = "lighting\\2x\\v\\WaterFog.v.hlsl";
    shaderEntries[97].f01 = "VC";
    shaderEntries[97].f02 = "";
    shaderEntries[97].f03 = "SKIN";
    shaderEntries[97].f04 = "";
    shaderEntries[97].f05 = 0;
    shaderEntries[98].f00 = "lighting\\2x\\v\\WaterFog.v.hlsl";
    shaderEntries[98].f01 = "VC";
    shaderEntries[98].f02 = "";
    shaderEntries[98].f03 = "TEXCOORD";
    shaderEntries[98].f04 = "";
    shaderEntries[98].f05 = 0;
    shaderEntries[99].f00 = "lighting\\2x\\v\\WaterFog.v.hlsl";
    shaderEntries[99].f01 = "VC";
    shaderEntries[99].f02 = "";
    shaderEntries[99].f03 = "SKIN";
    shaderEntries[99].f04 = "";
    shaderEntries[99].f05 = "TEXCOORD";
    shaderEntries[99].f06 = "";
    shaderEntries[99].f07 = 0;
    shaderEntries[100].f00 = "lighting\\2x\\v\\LandO.v.hlsl";
    shaderEntries[100].f01 = "FOG";
    shaderEntries[100].f02 = "";
    shaderEntries[100].f03 = 0;
    shaderEntries[101].f00 = "lighting\\2x\\v\\LandO.v.hlsl";
    shaderEntries[101].f01 = "FOG";
    shaderEntries[101].f02 = "";
    shaderEntries[101].f03 = "PROJ_SHADOW";
    shaderEntries[101].f04 = "";
    shaderEntries[101].f05 = 0;
    shaderEntries[102].f00 = "lighting\\2x\\v\\adts.v.hlsl";
    shaderEntries[102].f01 = "LIGHTS";
    shaderEntries[102].f02 = "0";
    shaderEntries[102].f03 = 0;

    auto load = [&](unsigned firstDefinition, unsigned firstProgram, int count,
                    const char* format, bool clearMissing) {
        for (int i = 0; i < count; ++i)
        {
            const auto& definition = shaderEntries[firstDefinition + i];
            auto& program = BSBatchPass::shadowVertexShaders[firstProgram + i];
            if (!definition.f00)
            {
                if (clearMissing)
                    program = nullptr;
                continue;
            }
            BSShader::GetShaderPath(definition.f00, pathBuffers[0]);
            sprintf_s(pathBuffers[1], sizeof(pathBuffers[1]), format, i);
            ShadowShaderMacros macros(definition);
            program = CompileVertexShader(pathBuffers[0], macros.entries, "vs_2_0", pathBuffers[1]);
        }
    };

    load(125, 0, 31, "SLS1%03i.vso", false);
    load(103, BSBatchPass::skinnedVertexStart, 22, "SLS1S%03i.vso", false);
    if (fnv_particle_shader_renderer_level >= 2)
        load(0, BSBatchPass::model2VertexStart, 103, "SLS2%03i.vso", true);
}

inline void NiD3DPixelShader::IncRefCount()
{
    NiAtomicIncrement(m_uiRefCount);
}
inline void NiD3DPixelShader::DecRefCount()
{
    if (NiAtomicSubtract(m_uiRefCount) == 0)
        DeleteThis();
}
inline void NiD3DVertexShader::IncRefCount()
{
    NiAtomicIncrement(m_uiRefCount);
}
inline void NiD3DVertexShader::DecRefCount()
{
    if (NiAtomicSubtract(m_uiRefCount) == 0)
        DeleteThis();
}

inline unsigned int NiD3DPass::GetStageCount() const
{
    return m_uiStageCount;
}
inline void NiD3DPass::AppendStage(BeamStage* stage)
{
    NiD3DPass_SetStage(m_uiCurrentStage, stage);
}
inline void NiD3DPass::SetRenderState(unsigned int state, unsigned int value, bool save)
{
    GetRenderStateGroup()->SetRenderState(state, value, save);
}
inline void NiD3DPass::SetVertexShader(NiD3DVertexShader* pkVertexShader)
{
    m_spVertexShader = pkVertexShader;
}
inline void NiD3DPass::SetPixelShader(NiD3DPixelShader* pkPixelShader)
{
    m_spPixelShader = pkPixelShader;
}

namespace fnv_00bebd20 {
typedef bool SAVETYPE;


class D3DRenderStateGroup
{
  public:
    static D3DRenderStateGroup* GetCurrentRenderStateGroup();
    void SetRenderState(unsigned int uiState, unsigned int uiValue, SAVETYPE bSave);
};

class BeamStage
{
  public:
    unsigned int unk00;
    unsigned int unk04;
    NiTexture* m_pkTexture;
    unsigned int m_uiTextureFormat;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    unsigned int m_uiRefCount;

    static void CreateNewStage(NiPointer<BeamStage>& spNewStage);
    void ReturnStageToPool();
    void SetTexture(NiTexture* pkTexture)
    {
        m_pkTexture = pkTexture;
    }
    void SetTextureFlags(unsigned int uiFlags)
    {
        m_uiTextureFormat = uiFlags;
    }
    bool SetClampMode(unsigned int eMode);
    void IncRefCount()
    {
        m_uiRefCount++;
    }
    void DecRefCount()
    {
        m_uiRefCount--;
        if (m_uiRefCount == 0)
            ReturnStageToPool();
    }
};

class D3DPassObj
{
  public:
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int m_uiStageMask;
    unsigned int m_uiNumberOfStages;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    D3DRenderStateGroup* m_pRenderStateGroup;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    NiPointer<NiD3DVertexShader> m_spVertexShaderObject;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    NiPointer<NiD3DPixelShader> m_spPixelShaderObject;
    unsigned int unk60;
    unsigned int m_uiRefCount;

    void DestroyPass();
    unsigned int GetStageCount() const
    {
        return m_uiNumberOfStages;
    }
    unsigned int GetStageMask() const
    {
        return m_uiStageMask;
    }
    bool SetStage(unsigned int uiStageNum, BeamStage* pkStage);
    void IncRefCount()
    {
        m_uiRefCount++;
    }
    void DecRefCount()
    {
        if (--m_uiRefCount == 0)
            DestroyPass();
    }
    void SetPixelShader(NiD3DPixelShader* pkVertexShader)
    {
        m_spPixelShaderObject = pkVertexShader;
    }
    void SetVertexShader(NiD3DVertexShader* pkPixelShader)
    {
        m_spVertexShaderObject = pkPixelShader;
    }
    void SetRenderState(unsigned int uiState, unsigned int uiValue, SAVETYPE bSave)
    {
        if (!m_pRenderStateGroup)
            m_pRenderStateGroup = D3DRenderStateGroup::GetCurrentRenderStateGroup();
        m_pRenderStateGroup->SetRenderState(uiState, uiValue, bSave);
    }
    D3DRenderStateGroup* GetRSGroup()
    {
        if (!m_pRenderStateGroup)
            m_pRenderStateGroup = D3DRenderStateGroup::GetCurrentRenderStateGroup();
        return m_pRenderStateGroup;
    }
    void SetRenderState3(unsigned int uiState, unsigned int uiValue, SAVETYPE bSave)
    {
        SetRenderState(uiState, uiValue, bSave);
    }
    bool SetDestructibleData(unsigned int uiStageNum, BeamStage* pkStage)
    {
        return SetStage(uiStageNum, pkStage);
    }
    void SetPS2(NiD3DPixelShader* pkShader)
    {
        SetPixelShader(pkShader);
    }
    void SetVS2(NiD3DVertexShader* pkShader)
    {
        SetVertexShader(pkShader);
    }
    void SetRenderState2(unsigned int uiState, unsigned int uiValue, SAVETYPE bSave)
    {
        GetRSGroup()->SetRenderState(uiState, uiValue, bSave);
    }
};

void SetupStage(BeamStage* apStage, unsigned int aiStageNum, unsigned int aiAddressValue, unsigned int aiMipFilter, unsigned int abAniso);

inline void CreateStage(NiPointer<BeamStage>& spStage, unsigned int uiStage, unsigned int a, unsigned int b,
                        unsigned int c)
{
    BeamStage::CreateNewStage(spStage);
    SetupStage(spStage, uiStage, a, b, c);
}
extern NiPointer<NiD3DVertexShader> DAT_011fdb08;
extern NiPointer<NiD3DVertexShader> DAT_011fdb0c;
extern NiPointer<NiD3DVertexShader> DAT_011fdb10;
extern NiPointer<NiD3DVertexShader> DAT_011fdb14;
extern NiPointer<NiD3DVertexShader> DAT_011fdb18;
extern NiPointer<NiD3DVertexShader> DAT_011fdb1c;
extern NiPointer<NiD3DVertexShader> DAT_011fdb20;
extern NiPointer<NiD3DVertexShader> DAT_011fdb24;
extern NiPointer<NiD3DVertexShader> DAT_011fdb28;
extern NiPointer<NiD3DVertexShader> DAT_011fdb2c;
extern NiPointer<NiD3DVertexShader> DAT_011fdb30;
extern NiPointer<NiD3DVertexShader> DAT_011fdb34;
extern NiPointer<NiD3DVertexShader> DAT_011fdb38;
extern NiPointer<NiD3DVertexShader> DAT_011fdb3c;
extern NiPointer<NiD3DVertexShader> DAT_011fdb40;
extern NiPointer<NiD3DVertexShader> DAT_011fdb44;
extern NiPointer<NiD3DVertexShader> DAT_011fdb48;
extern NiPointer<NiD3DVertexShader> DAT_011fdc20;
extern NiPointer<NiD3DVertexShader> DAT_011fdc24;
extern NiPointer<NiD3DVertexShader> DAT_011fdc28;
extern NiPointer<NiD3DVertexShader> DAT_011fdc2c;
extern NiPointer<NiD3DPixelShader> DAT_011fde5c;
extern NiPointer<NiD3DPixelShader> DAT_011fde60;
extern NiPointer<NiD3DPixelShader> DAT_011fde64;
extern NiPointer<NiD3DPixelShader> DAT_011fde68;
extern NiPointer<NiD3DPixelShader> DAT_011fde6c;
extern NiPointer<NiD3DPixelShader> DAT_011fde70;
extern NiPointer<NiD3DPixelShader> DAT_011fde74;
extern NiPointer<NiD3DPixelShader> DAT_011fde78;
extern NiPointer<NiD3DPixelShader> DAT_011fde7c;
extern NiPointer<NiD3DPixelShader> DAT_011fde80;
extern NiPointer<NiD3DPixelShader> DAT_011fde84;
extern NiPointer<NiD3DPixelShader> DAT_011fde88;
extern NiPointer<NiD3DPixelShader> DAT_011fdf58;
extern NiPointer<NiD3DPixelShader> DAT_011fdf5c;
extern NiPointer<NiD3DPixelShader> DAT_011fdf60;
extern NiPointer<NiD3DPixelShader> DAT_011fdf64;
extern NiPointer<D3DPassObj> DAT_011fe038;
extern NiPointer<D3DPassObj> DAT_011fe03c;
extern NiPointer<D3DPassObj> DAT_011fe040;
extern NiPointer<D3DPassObj> DAT_011fe044;
extern NiPointer<D3DPassObj> DAT_011fe3e4;
extern NiPointer<D3DPassObj> DAT_011fe3e8;
extern NiPointer<D3DPassObj> DAT_011fe3ec;
extern NiPointer<D3DPassObj> DAT_011fe3f0;
extern NiPointer<D3DPassObj> DAT_011fe3f4;
extern NiPointer<D3DPassObj> DAT_011fe408;
extern NiPointer<D3DPassObj> DAT_011fe40c;
extern NiPointer<D3DPassObj> DAT_011fe410;
extern NiPointer<D3DPassObj> DAT_011fe41c;
extern NiPointer<D3DPassObj> DAT_011fe420;
extern NiPointer<D3DPassObj> DAT_011fe424;
extern NiPointer<D3DPassObj> DAT_011fe428;
extern NiPointer<D3DPassObj> DAT_011fe438;
extern NiPointer<D3DPassObj> DAT_011fe43c;
extern NiPointer<D3DPassObj> DAT_011fe440;
extern NiPointer<D3DPassObj> DAT_011fe44c;
extern NiPointer<D3DPassObj> DAT_011fe450;
extern NiPointer<D3DPassObj> DAT_011fe454;
extern NiPointer<D3DPassObj> DAT_011fe464;
extern NiPointer<D3DPassObj> DAT_011fe468;
extern NiPointer<D3DPassObj> DAT_011fe46c;
extern NiPointer<D3DPassObj> DAT_011fe478;
extern NiPointer<D3DPassObj> DAT_011fe47c;
extern NiPointer<D3DPassObj> DAT_011fe480;
extern NiPointer<D3DPassObj> DAT_011fe490;
extern NiPointer<D3DPassObj> DAT_011fe494;
extern NiPointer<D3DPassObj> DAT_011fe498;
extern NiPointer<D3DPassObj> DAT_011fe8cc;

// For each global D3DPassObj, creates up to 8 stages via SetupStage, assigns shaders and render states, and sets render flags.
// @fnv 0x00bebd20
// src: COMMUNITY 0x00bebd20
// pdb: ShadowLightShader::PresetADTPasses_2x | ShadowLightShader_Preset_2x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetADTPasses_2x()
{
    NiPointer<D3DPassObj> spRenderPass;
    NiPointer<BeamStage> spStage;
    spRenderPass = DAT_011fe3e4;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde5c);
    spRenderPass->SetVertexShader(DAT_011fdb08);
    spRenderPass->SetRenderState(0x1b, 0, true);
    spRenderPass->SetRenderState(0xf, 0, true);
    spRenderPass->SetRenderState(7, 1, true);
    spRenderPass->SetRenderState(0x17, 4, true);
    spRenderPass->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[251] = 0x380;
    BSBatchPass::pixelEnable[251] = 0x2c;
    BSBatchPass::vertexDisable[251] = 0x300;
    BSBatchPass::pixelDisable[251] = 0;
    spRenderPass = DAT_011fe3e8;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde5c);
    spRenderPass->SetVertexShader(DAT_011fdb0c);
    BSBatchPass::vertexEnable[252] = 0x380;
    BSBatchPass::pixelEnable[252] = 0x2c;
    BSBatchPass::vertexDisable[252] = 0x300;
    BSBatchPass::pixelDisable[252] = 0x24;
    spRenderPass = DAT_011fe3ec;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde60);
    spRenderPass->SetVertexShader(DAT_011fdb10);
    BSBatchPass::vertexEnable[253] = 0x380;
    BSBatchPass::pixelEnable[253] = 0x2c;
    BSBatchPass::vertexDisable[253] = 0x300;
    BSBatchPass::pixelDisable[253] = 0x24;
    spRenderPass = DAT_011fe8cc;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 3, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 3, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde78);
    spRenderPass->SetVertexShader(DAT_011fdb28);
    spRenderPass->SetRenderState(0x1b, 0, true);
    spRenderPass->SetRenderState(7, 1, true);
    spRenderPass->SetRenderState(0x17, 4, true);
    spRenderPass->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[565] = 0x380;
    BSBatchPass::pixelEnable[565] = 0x40002c;
    BSBatchPass::vertexDisable[565] = 0x300;
    BSBatchPass::pixelDisable[565] = 0x400028;
    spRenderPass = DAT_011fe3f0;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spStage->SetClampMode(0);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spStage->SetClampMode(0);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 1, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde64);
    spRenderPass->SetVertexShader(DAT_011fdb14);
    spRenderPass->SetRenderState(0x1b, 0, true);
    spRenderPass->SetRenderState(0xf, 0, true);
    spRenderPass->SetRenderState(7, 1, true);
    spRenderPass->SetRenderState(0x17, 4, true);
    spRenderPass->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[254] = 0x420384;
    BSBatchPass::pixelEnable[254] = 0x20002c;
    BSBatchPass::vertexDisable[254] = 0x20380;
    BSBatchPass::pixelDisable[254] = 0x2c;
    spRenderPass = DAT_011fe3f4;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde5c);
    spRenderPass->SetVertexShader(DAT_011fdb18);
    spRenderPass->SetRenderState(0x1b, 0, true);
    spRenderPass->SetRenderState(0xf, 0, true);
    spRenderPass->SetRenderState(7, 1, true);
    spRenderPass->SetRenderState(0x17, 4, true);
    spRenderPass->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[255] = 0x380;
    BSBatchPass::pixelEnable[255] = 0x3c;
    BSBatchPass::vertexDisable[255] = 0x300;
    BSBatchPass::pixelDisable[255] = 0xc;
    spRenderPass = DAT_011fe408;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde5c);
    spRenderPass->SetVertexShader(DAT_011fdb2c);
    spRenderPass->SetRenderState(0x1b, 0, true);
    spRenderPass->SetRenderState(0xf, 0, true);
    spRenderPass->SetRenderState(7, 1, true);
    spRenderPass->SetRenderState(0x17, 4, true);
    spRenderPass->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[260] = 0x380;
    BSBatchPass::pixelEnable[260] = 0x3c;
    BSBatchPass::vertexDisable[260] = 0x300;
    BSBatchPass::pixelDisable[260] = 0xc;
    spRenderPass = DAT_011fe40c;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde68);
    spRenderPass->SetVertexShader(DAT_011fdb08);
    spRenderPass->SetRenderState(0x1b, 0, true);
    spRenderPass->SetRenderState(0xf, 0, true);
    spRenderPass->SetRenderState(7, 1, true);
    spRenderPass->SetRenderState(0x17, 4, true);
    spRenderPass->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[261] = 0xb80;
    BSBatchPass::pixelEnable[261] = 0x2c;
    BSBatchPass::vertexDisable[261] = 0x308;
    spRenderPass = DAT_011fe410;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde68);
    spRenderPass->SetVertexShader(DAT_011fdb18);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[262] = 0xb80;
    BSBatchPass::pixelEnable[262] = 0x3c;
    BSBatchPass::vertexDisable[262] = 0x300;
    BSBatchPass::pixelDisable[262] = 0xc;
    spRenderPass = DAT_011fe41c;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde68);
    spRenderPass->SetVertexShader(DAT_011fdb2c);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[265] = 0xb80;
    BSBatchPass::pixelEnable[265] = 0x3c;
    BSBatchPass::vertexDisable[265] = 0x300;
    BSBatchPass::pixelDisable[265] = 0xc;
    spRenderPass = DAT_011fe420;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde6c);
    spRenderPass->SetVertexShader(DAT_011fdb1c);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[266] = 0x3f0;
    BSBatchPass::pixelEnable[266] = 0x2c;
    BSBatchPass::vertexDisable[266] = 0x360;
    BSBatchPass::pixelDisable[266] = 8;
    spRenderPass = DAT_011fe424;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde70);
    spRenderPass->SetVertexShader(DAT_011fdb20);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[267] = 0x4203f0;
    BSBatchPass::pixelEnable[267] = 0x2c;
    BSBatchPass::vertexDisable[267] = 0x20360;
    BSBatchPass::pixelDisable[267] = 8;
    spRenderPass = DAT_011fe428;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde6c);
    spRenderPass->SetVertexShader(DAT_011fdb24);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[268] = 0x3f0;
    BSBatchPass::pixelEnable[268] = 0x3c;
    BSBatchPass::vertexDisable[268] = 0x360;
    BSBatchPass::pixelDisable[268] = 0xc;
    spRenderPass = DAT_011fe438;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde6c);
    spRenderPass->SetVertexShader(DAT_011fdb30);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[272] = 0x3f0;
    BSBatchPass::pixelEnable[272] = 0x3c;
    BSBatchPass::vertexDisable[272] = 0x360;
    BSBatchPass::pixelDisable[272] = 0xc;
    spRenderPass = DAT_011fe43c;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde74);
    spRenderPass->SetVertexShader(DAT_011fdb1c);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[273] = 0xbf0;
    BSBatchPass::pixelEnable[273] = 0x2c;
    BSBatchPass::vertexDisable[273] = 0x360;
    BSBatchPass::pixelDisable[273] = 8;
    spRenderPass = DAT_011fe440;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde74);
    spRenderPass->SetVertexShader(DAT_011fdb24);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[274] = 0xbf0;
    BSBatchPass::pixelEnable[274] = 0x3c;
    BSBatchPass::vertexDisable[274] = 0x360;
    BSBatchPass::pixelDisable[274] = 0xc;
    spRenderPass = DAT_011fe44c;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde74);
    spRenderPass->SetVertexShader(DAT_011fdb30);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[277] = 0xbf0;
    BSBatchPass::pixelEnable[277] = 0x3c;
    BSBatchPass::vertexDisable[277] = 0x360;
    BSBatchPass::pixelDisable[277] = 0xc;
    spRenderPass = DAT_011fe450;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde7c);
    spRenderPass->SetVertexShader(DAT_011fdb34);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[278] = 0x380;
    BSBatchPass::pixelEnable[278] = 0x2c;
    BSBatchPass::vertexDisable[278] = 0x300;
    BSBatchPass::pixelDisable[278] = 0;
    spRenderPass = DAT_011fe454;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde7c);
    spRenderPass->SetVertexShader(DAT_011fdb38);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[279] = 0x380;
    BSBatchPass::pixelEnable[279] = 0x3c;
    BSBatchPass::vertexDisable[279] = 0x300;
    BSBatchPass::pixelDisable[279] = 4;
    spRenderPass = DAT_011fe464;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde7c);
    spRenderPass->SetVertexShader(DAT_011fdb3c);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[283] = 0x380;
    BSBatchPass::pixelEnable[283] = 0x3c;
    BSBatchPass::vertexDisable[283] = 0x300;
    BSBatchPass::pixelDisable[283] = 4;
    spRenderPass = DAT_011fe468;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde80);
    spRenderPass->SetVertexShader(DAT_011fdb34);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[284] = 0xb80;
    BSBatchPass::pixelEnable[284] = 0x2c;
    BSBatchPass::vertexDisable[284] = 0x300;
    BSBatchPass::pixelDisable[284] = 0;
    spRenderPass = DAT_011fe46c;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde80);
    spRenderPass->SetVertexShader(DAT_011fdb38);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[285] = 0xb80;
    BSBatchPass::pixelEnable[285] = 0x3c;
    BSBatchPass::vertexDisable[285] = 0x300;
    BSBatchPass::pixelDisable[285] = 4;
    spRenderPass = DAT_011fe478;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde80);
    spRenderPass->SetVertexShader(DAT_011fdb3c);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[288] = 0xb80;
    BSBatchPass::pixelEnable[288] = 0x3c;
    BSBatchPass::vertexDisable[288] = 0x300;
    BSBatchPass::pixelDisable[288] = 4;
    spRenderPass = DAT_011fe47c;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde84);
    spRenderPass->SetVertexShader(DAT_011fdb40);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[289] = 0x3f0;
    BSBatchPass::pixelEnable[289] = 0x2c;
    BSBatchPass::vertexDisable[289] = 0x360;
    BSBatchPass::pixelDisable[289] = 0;
    spRenderPass = DAT_011fe480;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde84);
    spRenderPass->SetVertexShader(DAT_011fdb44);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[290] = 0x3f0;
    BSBatchPass::pixelEnable[290] = 0x3c;
    BSBatchPass::vertexDisable[290] = 0x360;
    BSBatchPass::pixelDisable[290] = 4;
    spRenderPass = DAT_011fe490;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde84);
    spRenderPass->SetVertexShader(DAT_011fdb48);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[294] = 0x3f0;
    BSBatchPass::pixelEnable[294] = 0x3c;
    BSBatchPass::vertexDisable[294] = 0x360;
    BSBatchPass::pixelDisable[294] = 4;
    spRenderPass = DAT_011fe494;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde88);
    spRenderPass->SetVertexShader(DAT_011fdb40);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[295] = 0xbf0;
    BSBatchPass::pixelEnable[295] = 0x2c;
    BSBatchPass::vertexDisable[295] = 0x360;
    BSBatchPass::pixelDisable[295] = 0;
    spRenderPass = DAT_011fe498;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde88);
    spRenderPass->SetVertexShader(DAT_011fdb44);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[296] = 0xbf0;
    BSBatchPass::pixelEnable[296] = 0x3c;
    BSBatchPass::vertexDisable[296] = 0x360;
    BSBatchPass::pixelDisable[296] = 4;
    spRenderPass = DAT_011fe498;
    if (spRenderPass->GetStageCount() < 8)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(0, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 1, 1, 2, 1);
        spRenderPass->SetStage(1, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 2, 1, 2, 1);
        spRenderPass->SetStage(2, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 3, 1, 2, 1);
        spRenderPass->SetStage(3, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 4, 1, 2, 1);
        spRenderPass->SetStage(4, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 5, 3, 0, 1);
        spStage->m_pkTexture = ::DAT_011f9534.m_pObject;
        spStage->m_uiTextureFormat = 1;
        spRenderPass->SetStage(5, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 6, 1, 2, 1);
        spRenderPass->SetStage(6, spStage);
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 7, 3, 0, 1);
        spRenderPass->SetStage(7, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fde88);
    spRenderPass->SetVertexShader(DAT_011fdb44);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[296] = 0xbf0;
    BSBatchPass::pixelEnable[296] = 0x3c;
    BSBatchPass::vertexDisable[296] = 0x360;
    BSBatchPass::pixelDisable[296] = 4;
    spRenderPass = DAT_011fe038;
    if (spRenderPass->GetStageCount() < 1)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(spRenderPass->m_uiStageMask, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fdf58);
    spRenderPass->SetVertexShader(DAT_011fdc20);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[16] = 0x4080;
    BSBatchPass::pixelEnable[16] = 0;
    spRenderPass = DAT_011fe03c;
    if (spRenderPass->GetStageCount() < 1)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(spRenderPass->m_uiStageMask, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fdf5c);
    spRenderPass->SetVertexShader(DAT_011fdc24);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 1, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[17] = 0x4080;
    BSBatchPass::pixelEnable[17] = 0;
    spRenderPass = DAT_011fe040;
    if (spRenderPass->GetStageCount() < 1)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(spRenderPass->m_uiStageMask, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fdf60);
    spRenderPass->SetVertexShader(DAT_011fdc28);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 0, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[18] = 0x8880;
    BSBatchPass::pixelEnable[18] = 0;
    spRenderPass = DAT_011fe044;
    if (spRenderPass->GetStageCount() < 1)
    {
        BeamStage::CreateNewStage(spStage);
        SetupStage(spStage, 0, 1, 2, 1);
        spRenderPass->SetStage(spRenderPass->m_uiStageMask, spStage);
    }
    spRenderPass->SetPixelShader(DAT_011fdf64);
    spRenderPass->SetVertexShader(DAT_011fdc2c);
    spRenderPass->SetRenderState2(0x1b, 0, true);
    spRenderPass->SetRenderState2(0xf, 1, true);
    spRenderPass->SetRenderState2(7, 1, true);
    spRenderPass->SetRenderState2(0x17, 4, true);
    spRenderPass->SetRenderState2(0xe, 1, true);
    BSBatchPass::vertexEnable[19] = 0x8880;
    BSBatchPass::pixelEnable[19] = 0;
}
}  // namespace fnv_00bebd20

struct GraphicsResource
{
    virtual void UnknownMethod();
    virtual void ReleaseSelf();
    volatile long refCount;
    void IncRefCount()
    {
        InterlockedIncrement(&refCount);
    }
    void DecRefCount()
    {
        if (InterlockedDecrement(&refCount) == 0)
            ReleaseSelf();
    }
};
struct GraphicsManager
{
    void SetNodeValue(unsigned int setting, unsigned int mode, unsigned int enabled);
};
struct RefSlot
{
    GraphicsResource* m_pObject;
    RefSlot& operator=(GraphicsResource* object)
    {
        if (m_pObject != object)
        {
            if (m_pObject != 0)
                m_pObject->DecRefCount();
            m_pObject = object;
            if (m_pObject != 0)
                m_pObject->IncRefCount();
        }
        return *this;
    }
};
struct GraphicsSystem : StageSet
{
    unsigned int GetVersion() const { return m_uiStageCount; }
    GraphicsManager* manager30;
    void* pixelConstants;
    char* pixelProgram;
    char* pixelEntry;
    char* pixelTarget;
    RefSlot material44;
    void* vertexConstants;
    unsigned int enabledStages;
    char* vertexProgram;
    char* vertexEntry;
    char* vertexTarget;
    RefSlot material5c;
    unsigned int unk60;
    unsigned int strongCount64;
    void FUN_00e80190();
};
static_assert(offsetof(GraphicsSystem, manager30) == offsetof(NiD3DPass, m_pkRenderStateGroup), "Pass state");
static_assert(offsetof(GraphicsSystem, strongCount64) == offsetof(NiD3DPass, m_uiRefCount), "Pass references");
struct ScopedSystem
{
    GraphicsSystem* ptr;
    ScopedSystem() : ptr(0)
    {}
    explicit ScopedSystem(GraphicsSystem* p) : ptr(p)
    {
        if (ptr)
            ++ptr->strongCount64;
    }
    ~ScopedSystem()
    {
        if (ptr && --ptr->strongCount64 == 0)
            ptr->FUN_00e80190();
    }
    void reset(GraphicsSystem* p)
    {
        if (p != ptr)
        {
            if (ptr && --ptr->strongCount64 == 0)
                ptr->FUN_00e80190();
            ptr = p;
            if (ptr)
                ++ptr->strongCount64;
        }
    }
    void resetFromGlobal(GraphicsSystem* const& p)
    {
        if (ptr != p)
        {
            if (ptr && --ptr->strongCount64 == 0)
                ptr->FUN_00e80190();
            ptr = p;
            if (ptr)
                ++ptr->strongCount64;
        }
    }
    GraphicsSystem* operator->() const
    {
        return ptr;
    }
};
struct ScopedTemporary
{
    StageReturn* ptr;
    ScopedTemporary() : ptr(0)
    {}
    ~ScopedTemporary()
    {
        if (ptr)
            ptr->DecRefCount();
    }
};
extern "C" GraphicsManager* __cdecl FUN_00e7f5d0();
// 0x011fe938/3c are pass slots 592/593. Each gets its own SLS2 vertex
// program (87/88), sharing pixel program 89 and the same state sequence.
// @fnv 0x00c00be0
// src: XBOX_RETAIL_PDB 0x00c00be0
// pdb: ShadowLightShader::PresetTextureEffectPasses_2x | ShadowLightShader_Preset_2x.obj | retail, object-file gap fill, high
// pdb locals: sppass, spstage
void __cdecl ShadowLightShader_PresetTextureEffectPasses_2x()
{
    using namespace BSBatchPass;
    NiPointer<NiD3DPass> pass;
    NiPointer<StageReturn> stage;
    for (unsigned i = 0; i < 2; ++i)
    {
        const unsigned slot = 592 + i;
        pass = shadowPasses[slot];
        if (pass->GetStageCount() < 2)
        {
            for (unsigned index = 0; index < 2; ++index)
            {
                AssignStageFromPool(stage.m_pObject);
                ConfigureBeamStage(stage.m_pObject, index, 1, 2, 1);
                pass->AppendStage(stage.m_pObject);
            }
        }
        pass->SetVertexShader(shadowVertexShaders[model2VertexStart + 87 + i].m_pObject);
        pass->SetPixelShader(shadowPixelShaders[model2PixelStart + 89].m_pObject);
        pass->SetRenderState(27, 1, true);
        pass->SetRenderState(19, 5, true);
        pass->SetRenderState(20, 6, true);
        pass->SetRenderState(171, 1, true);
        pass->SetRenderState(15, 0, true);
        pass->SetRenderState(7, 1, true);
        pass->SetRenderState(23, 3, true);
        pass->SetRenderState(14, 0, true);
        vertexEnable[slot] = 0;
        pixelEnable[slot] = 0;
    }
}

inline NiPoint2 NiPoint2::operator-(const NiPoint2& b) const
{
    NiPoint2 r = *this;
    r.x -= b.x;
    r.y -= b.y;
    return r;
}
inline NiPoint2 NiPoint2::operator*(float s) const
{
    NiPoint2 r = *this;
    r.x *= s;
    r.y *= s;
    return r;
}
inline NiPoint2 NiPoint2::operator+(const NiPoint2& b) const
{
    NiPoint2 r = b;
    r.x += x;
    r.y += y;
    return r;
}
// Exe 0x00b791f0: unit-local Vector4f view; declarations and layout are preserved.
struct ShadowlightshaderVector4fView
{
    float x, y, z, w;
    ShadowlightshaderVector4fView(float a, float b, float c, float d) : x(a), y(b), z(c), w(d)
    {}
};
struct Params
{
    int unk00, unk04, unk08, unk0c, unk10, unk14, unk18, unk1c;
    int unk20, unk24, unk28, unk2c, unk30, unk34, unk38, unk3c;
    int unk40, unk44, unk48, unk4c, unk50, unk54, unk58, unk5c;
    int unk60, unk64, unk68, unk6c, unk70, unk74, unk78, unk7c;
    float value80, value84, value88, x, y, z, w, a, b;
};

extern float DAT_011f940c, DAT_011f94ac;
extern float DAT_011ad838;
extern const float DAT_011ad808;
extern NiPoint2 DAT_011f962c, DAT_011f9634;
extern bool DAT_011f94aa;
float __cdecl BSMAX_00404010(float, float);
float __cdecl BSMIN(float, float);
// @fnv 0x00b791f0
// src: COMMUNITY 0x00b791f0
// pdb: ShadowLightShader::SetupGeometryConstants_LODLandParams | ShadowLightShader.obj | retail, upstream name already matches, high
// pdb params: epass, pprop, pgeometry
// pdb locals: lerpedcenter, translate, fcurrenttime, flerpval
void __stdcall ShadowLightShader_SetupGeometryConstants_LODLandParams(unsigned int epass, Params* pprop, Params* pgeometry)
{
    if (!ShadowConstantEnabled(BSBatchPass::vertexConstants[21]))
        return;
    if (epass == 254)
    {
        (*reinterpret_cast<ShadowlightshaderVector4fView*>(const_cast<float*>(DAT_011fa0b0))) =
            ShadowlightshaderVector4fView(pprop->value80, DAT_011ad808, 0.0f, 0.0f);
        return;
    }
    if (epass == 97)
    {
        (*reinterpret_cast<ShadowlightshaderVector4fView*>(const_cast<float*>(DAT_011fa0b0))) = ShadowlightshaderVector4fView(1.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    if (epass == 560)
    {
        struct Triple
        {
            float x, y, z;
        };
        Triple pos = *reinterpret_cast<Triple*>(&pgeometry->x);
        float ratio = (DAT_011f940c - DAT_011f94ac) / (DAT_011ad838 * 5.0);
        ratio = BSMIN(1.0f, BSMAX_00404010(0.0f, ratio));
        NiPoint2 uv = (DAT_011f962c - DAT_011f9634) * ratio + DAT_011f9634;
        if (ratio == 1.0f)
            DAT_011f94aa = false;
        (*reinterpret_cast<ShadowlightshaderVector4fView*>(const_cast<float*>(DAT_011fa0b0))) = *reinterpret_cast<ShadowlightshaderVector4fView*>(&pprop->z);
        reinterpret_cast<ShadowlightshaderVector4fView*>(const_cast<float*>(DAT_011fa0b0))->z = uv.x - pos.x;
        reinterpret_cast<ShadowlightshaderVector4fView*>(const_cast<float*>(DAT_011fa0b0))->w = uv.y - pos.y;
    }
}

struct NLPt3
{
    float x, y, z;
    NLPt3()
    {}
    NLPt3(float a, float b, float c) : x(a), y(b), z(c)
    {}
    float Dot(const NLPt3& p) const
    {
        const float& rz = z;
        return x * p.x + y * p.y + rz * p.z;
    }
};

struct NLPlane
{
    NLPt3 normal;
    float constant;
    NLPlane()
    {}
    NLPlane(float a, float b, float c, float d) : normal(a, b, c), constant(d)
    {}
};

extern NLPt3 DAT_011fa2a0;
extern NLPlane DAT_011f9604;
extern float DAT_011f9614;
extern float DAT_011f9618;

// @fnv 0x00b79730
// pdb: ShadowLightShader::SetupGeometryConstants_WaterFog | ShadowLightShader.obj | debug, object-file run extension, low
// pdb locals: knear, waterplane, eyepos, waterplanenormal, feyetoplanedist, kfar
void __cdecl UpdatePlaneFromPoint()
{
    if (ShadowConstantEnabled(BSBatchPass::pixelConstants[19]))
    {

        NLPt3 pt(DAT_011fa2a0.x, DAT_011fa2a0.y, DAT_011fa2a0.z);
        NLPlane plane;
        plane = DAT_011f9604;
        NLPt3 normal = DAT_011f9604.normal;
        float i = plane.normal.Dot(pt);
        NLPlane outPlane(normal.x, normal.y, normal.z, i - plane.constant);
        *(NLPlane*)DAT_011fd8e4 = outPlane;

        float m_fEndValue = DAT_011f9618;
        float dot = DAT_011f9614;
        if (m_fEndValue == 0.0f && dot == 0.0f)
        {
            *(NLPlane*)DAT_011fd8c4 = NLPlane(0.0f, 0.0f, -1.0f, 0.0f);
        }
        else
        {
            *(NLPlane*)DAT_011fd8c4 = NLPlane(m_fEndValue, m_fEndValue - dot, 1.0f, 1.0f);
        }
    }
}

struct ShaderBase
{
    ShaderBase();
    virtual ~ShaderBase();
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    int unk20;
    int unk24;
    NiPointer<NiRefObject> resource28;
    int unk2c;
    int unk30;
    int unk34;
    int unk38;
    int unk3c;
    int unk40;
    int unk44;
    int unk48;
    int unk4c;
    int unk50;
    int unk54;
    int unk58;
    int unk5c;
    int unk60;
    int unk64;
};
struct ShaderVector
{
    float x, y, z, w;
    ShaderVector(float a, float b, float c, float d) : x(a), y(b), z(c), w(d)
    {}
};
extern ShaderVector shaderConstant;
extern float DAT_012023e0;
struct FUN_00b79b00 : ShaderBase
{
    int mode;
    NiPointer<NiRefObject> resource6c, resource70, resource74, resource78;
    NiPointer<NiRefObject> resource7c, resource80, resource84, resource88;
    virtual ~FUN_00b79b00();
    FUN_00b79b00(NiRefObject*, NiRefObject*, NiRefObject*, NiRefObject*);
};
// @fnv 0x00b79b00
// pdb: ShadowLightShader::ShadowLightShader | ShadowLightShader.obj | retail, call graph, medium
// pdb params: apShaderDecl, apSkinnedShaderDecl, apModelSpaceNormShaderDecl, apSplatTexturingShaderDecl
FUN_00b79b00::FUN_00b79b00(NiRefObject* apResourceA, NiRefObject* apResourceB, NiRefObject* apResourceC,
                           NiRefObject* apResourceD)
{
    mode = 1;
    resource28 = apResourceA;
    resource6c = apResourceA;
    resource70 = apResourceB;
    resource74 = apResourceC;
    resource78 = apResourceD;
    resource80 = 0;
    resource7c = 0;
    resource88 = 0;
    resource84 = 0;
    shaderConstant = ShaderVector(1.0f / DAT_012023e0, 0, 0, 0);
    unk60 = 0;
}

namespace fnv_00b7a380 {

struct FUN_00e76700_desc
{
    virtual void v000();
    virtual void v001();
    virtual void v002();
    virtual void v003();
    virtual void v004();
    virtual void v005();
    virtual void v006();
    virtual void v007();
    virtual void v008();
    virtual void v009();
    virtual void v010();
    virtual void v011();
    virtual void v012();
    virtual void v013();
    virtual void v014();
    virtual void v015();
    virtual void v016();
    virtual void v017();
    virtual void v018();
    virtual void v019();
    virtual void v020();
    virtual void v021();
    virtual void v022();
    virtual void v023();
    virtual void v024();
    virtual void v025();
    virtual void v026();
    virtual void v027();
    virtual void v028();
    virtual void v029();
    virtual void v030();
    virtual void v031();
    virtual void v032();
    virtual void v033();
    virtual void v034();
    virtual void v035(int a0, int a1, int a2, int a3, int a4);
    virtual void v036();
    virtual void v037(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    virtual void v038();
    virtual void v039();
    virtual void v040();
    virtual void v041();
    virtual void v042();
    virtual void v043();
    virtual void v044();
    virtual void v045();
};
extern void* DAT_011f9508;
FUN_00e76700_desc* __cdecl NiDX9ShaderDeclaration_Create(void* apRenderer, int aiType, int aiFlag);

class FUN_00b79b00
{
  public:
    virtual void v000();
    virtual void v001();
    virtual void v002();
    virtual void v003();
    virtual void v004();
    virtual void v005();
    virtual void v006();
    virtual void v007();
    virtual void v008();
    virtual void v009();
    virtual void v010();
    virtual void v011();
    virtual void v012();
    virtual void v013();
    virtual void v014();
    virtual void v015();
    virtual void v016();
    virtual void v017();
    virtual void v018();
    virtual void v019();
    virtual void v020();
    virtual void v021();
    virtual void v022();
    virtual void v023();
    virtual void v024();
    virtual void v025();
    virtual void v026();
    virtual void v027();
    virtual void v028();
    virtual void v029();
    virtual void v030();
    virtual void v031();
    virtual void v032();
    virtual void v033();
    virtual void v034();
    virtual void v035();
    virtual void v036();
    virtual void v037();
    virtual void v038();
    virtual void v039();
    virtual void v040();
    virtual void v041();
    virtual void v042();
    virtual void v043();
    virtual void v044();
    virtual void v045();
    virtual void v046();
    virtual void v047();
    virtual void v048(FUN_00e76700_desc* apDesc);
    virtual void v049();
    virtual void v050();
    virtual void v051();
    virtual void v052();
    virtual void v053();
    virtual void v054();
    virtual void v055();
    virtual void v056();
    virtual void v057();
    virtual void v058();
    virtual void v059();
    virtual void v060();
    virtual void v061();
    virtual void v062();
    virtual void v063();
    virtual void v064();
    virtual void v065();
    virtual void v066();
    virtual void v067();
    virtual void v068();
    virtual void v069();
    virtual void v070();
    virtual void v071();
    virtual void v072();
    virtual void v073();
    virtual void v074();
    virtual void v075();
    virtual void v076();
    virtual void v077();
    virtual void v078();
    virtual void v079();
    virtual void v080();
    virtual void v081();
    virtual void v082();
    virtual void v083();
    virtual void v084();
    static void* operator new(unsigned int size)
    {
        return BSFaceGenMorphData::operator new(size);
    }
    FUN_00b79b00(FUN_00e76700_desc* ap0, FUN_00e76700_desc* ap1, FUN_00e76700_desc* ap2, FUN_00e76700_desc* ap3);
    char pad[0x88];
};

}  // namespace fnv_00b7a380

// Builds four morph descriptors via FUN_00e76700, fills them with v035/v037 entries, creates a FUN_00b79b00 from them, runs its setup calls and returns it.
// @fnv 0x00b7a380
// src: COMMUNITY 0x00b7a380
// pdb: ShadowLightShader::CreateShader | ShadowLightShader.obj | retail, upstream name already matches, high
// pdb locals: pModelSpaceNormShaderDecl, pSplatTexturingShaderDecl, spShaderDecl, eInput, pshader, pSkinnedShaderDecl
NiShader* BSShaderFactories::CreateShadowLight()
{
    using fnv_00b7a380::DAT_011f9508;
    using fnv_00b7a380::NiDX9ShaderDeclaration_Create;
    using fnv_00b7a380::FUN_00e76700_desc;
    using fnv_00b7a380::FUN_00b79b00;
    FUN_00e76700_desc* pDesc0 = NiDX9ShaderDeclaration_Create(DAT_011f9508, 6, 1);
    FUN_00e76700_desc* pDesc1 = NiDX9ShaderDeclaration_Create(DAT_011f9508, 8, 1);
    FUN_00e76700_desc* pDesc2 = NiDX9ShaderDeclaration_Create(DAT_011f9508, 3, 1);
    FUN_00e76700_desc* pDesc3 = NiDX9ShaderDeclaration_Create(DAT_011f9508, 8, 1);
    pDesc0->v035(0, 0, 0, 2, 0);
    pDesc0->v035(1, 3, 3, 2, 0);
    pDesc0->v035(2, 5, 4, 3, 0);
    pDesc0->v035(3, 7, 5, 1, 0);
    pDesc0->v035(4, 14, 13, 2, 0);
    pDesc0->v035(5, 15, 14, 2, 0);
    pDesc0->v045();
    pDesc1->v035(0, 0, 0, 2, 0);
    pDesc1->v035(1, 1, 1, 3, 0);
    pDesc1->v035(2, 2, 2, 4, 0);
    pDesc1->v035(3, 3, 3, 2, 0);
    pDesc1->v035(4, 5, 4, 3, 0);
    pDesc1->v035(5, 7, 5, 1, 0);
    pDesc1->v035(6, 14, 13, 2, 0);
    pDesc1->v035(7, 15, 14, 2, 0);
    pDesc1->v045();
    pDesc2->v035(0, 0, 0, 2, 0);
    pDesc2->v035(1, 3, 5, 1, 0);
    pDesc2->v037(0, 2, 5, (int)0x80000000, 0, 5, 1, 0);
    pDesc2->v045();
    pDesc3->v035(0, 0, 0, 2, 0);
    pDesc3->v035(1, 3, 3, 2, 0);
    pDesc3->v035(2, 5, 4, 3, 0);
    pDesc3->v035(3, 7, 5, 1, 0);
    pDesc3->v035(4, 14, 13, 2, 0);
    pDesc3->v035(5, 15, 14, 2, 0);
    pDesc3->v037(0, 6, 8, (int)0x80000000, 3, 5, 1, 0);
    pDesc3->v037(0, 7, 9, (int)0x80000001, 3, 5, 2, 0);
    pDesc3->v045();
    FUN_00b79b00* pShader = new FUN_00b79b00(pDesc0, pDesc1, pDesc2, pDesc3);
    pShader->v019();
    pShader->v081();
    pShader->v084();
    pShader->v071();
    pShader->v048(pDesc0);
    return reinterpret_cast<NiShader*>(pShader);
}

struct Counter
{
    unsigned int v;
    Counter& operator--()
    {
        --v;
        return *this;
    }
    operator unsigned int() const
    {
        return v;
    }
};
struct TmpA
{
    int unk00[24];
};
struct Tmp : TmpA, Counter
{
    void NiD3DTextureStage_ReturnStageToPool();
    void DecRef()
    {
        if (--*(Counter*)this == 0)
            NiD3DTextureStage_ReturnStageToPool();
    }
};
struct State
{
    void SetNodeValue(int s, int v, int f);
};
struct Pass
{
    int unk00[5];
    int m_14;
    unsigned int m_18;
    int unk1c[5];
    State* m_30;
    int unk34[4];
    NiPointer<NiD3DPixelShader> pixelShader;
    int unk48[5];
    NiPointer<NiD3DVertexShader> vertexShader;
    int unk60;
    unsigned int m_ref;
    __forceinline void IncRefCount() { ++m_ref; }
    __forceinline void DecRefCount() { if (--m_ref == 0) FUN_00e80190(); }
    void FUN_00e80190();
    void NiD3DPass_SetStage(int a, Tmp* t);
    State* GetState()
    {
        if (!m_30)
            m_30 = (State*)FUN_00e7f5d0();
        return m_30;
    }
};
using ::NiPointer;
template <class T> struct NiPtr2
{
    T* p;
    NiPtr2() : p(0)
    {}
    ~NiPtr2()
    {
        if (p)
            p->DecRef();
    }
    operator T*()
    {
        return p;
    }
};
void AssignStageFromPool(NiPtr2<Tmp>* out);
void ConfigureBeamStage(Tmp* apStage, bool aiStageNum, bool aiAddressValue, int aiMipFilter, bool abAniso);
extern NiPointer<Pass> DAT_011fe01c;
extern NiPointer<Pass> DAT_011fe048;
extern NiPointer<Pass> DAT_011fe04c;
extern NiPointer<Pass> DAT_011fe158;
extern NiPointer<Pass> DAT_011fe15c;
extern NiPointer<Pass> DAT_011fe160;
extern NiPointer<Pass> DAT_011fe164;
extern NiPointer<Pass> DAT_011fe168;
extern NiPointer<Pass> DAT_011fe16c;
extern NiPointer<Pass> DAT_011fe170;
extern NiPointer<Pass> DAT_011fe174;
extern NiPointer<Pass> DAT_011fe17c;
extern NiPointer<Pass> DAT_011fe180;
extern NiPointer<Pass> DAT_011fe184;
extern NiPointer<Pass> DAT_011feb50;
extern NiPointer<Pass> DAT_011feb54;

// @fnv 0x00be22b0
// src: COMMUNITY 0x00be22b0
// pdb: ShadowLightShader::PresetAmbientPasses_1x | ShadowLightShader_Preset_1x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetAmbientPasses_1x()
{
    NiPointer<Pass> pass;
    NiPtr2<Tmp> tmp;
    pass = DAT_011fe01c;
    unsigned int n = pass->m_18;
    if (n < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[0].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[0].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 2, 1);
    pass->GetState()->SetNodeValue(0xe, 0, 1);
    pass->GetState()->SetNodeValue(0x16, 1, 1);
    BSBatchPass::vertexEnable[9] = 0x800;
    BSBatchPass::pixelEnable[9] = 4;
    pass = DAT_011fe158;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[0].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[0].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[88] = 0;
    BSBatchPass::pixelEnable[88] = 4;
    pass = DAT_011fe17c;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[55].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[197].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[97] = 0x420304;
    BSBatchPass::pixelEnable[97] = 4;
    BSBatchPass::vertexDisable[97] = 0x20304;
    pass = DAT_011fe180;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[17].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[198].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[98] = 0x300;
    BSBatchPass::pixelEnable[98] = 4;
    pass = DAT_011fe184;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[155].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[199].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[99] = 0x300;
    BSBatchPass::pixelEnable[99] = 4;
    pass = DAT_011fe15c;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 1, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[24].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[36].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[89] = 0;
    BSBatchPass::pixelEnable[89] = 0x14;
    BSBatchPass::pixelDisable[89] = 4;
    pass = DAT_011fe160;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[0].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[0].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[90] = 0;
    BSBatchPass::pixelEnable[90] = 4;
    pass = DAT_011fe164;
    if (pass->m_18 < 2)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 1, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[24].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[36].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[91] = 0;
    BSBatchPass::pixelEnable[91] = 0x14;
    BSBatchPass::pixelDisable[91] = 4;
    pass = DAT_011fe168;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[31].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[0].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[92] = 0x800;
    BSBatchPass::pixelEnable[92] = 4;
    pass = DAT_011fe16c;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 1, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[51].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[36].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[93] = 0x800;
    BSBatchPass::pixelEnable[93] = 0x14;
    BSBatchPass::pixelDisable[93] = 4;
    pass = DAT_011fe170;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[31].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[0].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[94] = 0x800;
    BSBatchPass::pixelEnable[94] = 4;
    pass = DAT_011fe174;
    if (pass->m_18 < 2)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 1, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[51].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[36].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 1, 1);
    BSBatchPass::vertexEnable[95] = 0x800;
    BSBatchPass::pixelEnable[95] = 0x14;
    BSBatchPass::pixelDisable[95] = 4;
    pass = DAT_011feb50;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[24].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[37].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 0, 1);
    BSBatchPass::vertexEnable[726] = 0;
    BSBatchPass::pixelEnable[726] = 0x14;
    BSBatchPass::pixelDisable[726] = 4;
    pass = DAT_011feb54;
    if (pass->m_18 < 1)
    {
        AssignStageFromPool(&tmp);
        ConfigureBeamStage(tmp, 0, 1, 2, 1);
        pass->NiD3DPass_SetStage(pass->m_14, tmp);
    }
    pass->vertexShader = BSBatchPass::shadowVertexShaders[51].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[37].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 0, 1);
    BSBatchPass::vertexEnable[727] = 0x800;
    BSBatchPass::pixelEnable[727] = 0x14;
    BSBatchPass::pixelDisable[727] = 4;
    pass = DAT_011fe048;
    pass->vertexShader = BSBatchPass::shadowVertexShaders[24].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[38].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 0, 1);
    BSBatchPass::vertexEnable[20] = 0;
    BSBatchPass::pixelEnable[20] = 0x14;
    BSBatchPass::pixelDisable[20] = 4;
    pass = DAT_011fe04c;
    pass->vertexShader = BSBatchPass::shadowVertexShaders[51].m_pObject;
    pass->pixelShader = BSBatchPass::shadowPixelShaders[38].m_pObject;
    pass->GetState()->SetNodeValue(0x1b, 0, 1);
    pass->GetState()->SetNodeValue(0xf, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(0x17, 4, 1);
    pass->GetState()->SetNodeValue(0xe, 0, 1);
    BSBatchPass::vertexEnable[21] = 0x800;
    BSBatchPass::pixelEnable[21] = 0x14;
    BSBatchPass::pixelDisable[21] = 4;
}

extern GraphicsSystem* DAT_011fe1e8;
extern GraphicsSystem* DAT_011fe1ec;
extern GraphicsResource* DAT_011fddc8;
extern GraphicsResource* DAT_011fdabc;
extern GraphicsResource* DAT_011fde44;
extern NiPointer<NiRefObject> DAT_011f950c;

// Configures two graphics systems: sets materials and manager entries, and for version < 4 creates and registers four temporary resources per system.
// @fnv 0x00be7420
// pdb: ShadowLightShader::PresetAmbDiffDirAndPtPasses_1x | ShadowLightShader_Preset_1x.obj | debug, object-file gap fill, medium
// pdb locals: sppass, spstage
void __cdecl InitGraphicsResources()
{
    ScopedSystem system;
    ScopedTemporary temporary;
    system.reset(DAT_011fe1e8);

    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);

        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 3, 2, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);

        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 3, 2, 1);
        temporary.ptr->m_pkTexture = DAT_011f9538.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);

        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        temporary.ptr->m_pkTexture = DAT_011f950c.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
    }
    system->material5c = DAT_011fddc8;
    system->material44 = DAT_011fdabc;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[124] = 128;
    BSBatchPass::pixelEnable[124] = 12;

    system.resetFromGlobal(DAT_011fe1ec);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 3, 2, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 3, 2, 1);
        temporary.ptr->m_pkTexture = DAT_011f9538.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        temporary.ptr->m_pkTexture = DAT_011f950c.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
    }
    system->material5c = DAT_011fde44;
    system->material44 = DAT_011fdabc;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[125] = 0x880;
    BSBatchPass::pixelEnable[125] = 12;
}

extern GraphicsSystem* DAT_011fe4a8;
extern GraphicsSystem* DAT_011fe4b0;
extern GraphicsSystem* DAT_011fe4ac;
extern GraphicsSystem* DAT_011fe4b4;
extern GraphicsResource* DAT_011fdd98;
extern GraphicsResource* DAT_011fde14;
extern GraphicsResource* DAT_011fdd94;
extern GraphicsResource* DAT_011fde10;
extern GraphicsResource* DAT_011fda50;
extern GraphicsResource* DAT_011fda4c;
// @fnv 0x00be78e0
// src: COMMUNITY 0x00be78e0
// pdb: ShadowLightShader::PresetDiffuseLightPasses_1x | ShadowLightShader_Preset_1x.obj | debug, object-file gap fill, medium
// pdb locals: sppass, spstage
void __cdecl ShadowLightShader_PresetDiffuseDirPasses_1x()
{
    ScopedSystem system;
    ScopedTemporary temp;
    system.resetFromGlobal(DAT_011fe4a8);
    if (system->GetVersion() < 1)
    {
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
    }
    system->material5c = DAT_011fdd98;
    system->material44 = DAT_011fda50;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[300] = 128;
    BSBatchPass::pixelEnable[300] = 8;
    BSBatchPass::pixelDisable[300] = 8;
    system.resetFromGlobal(DAT_011fe4b0);
    if (system->GetVersion() < 1)
    {
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
    }
    system->material5c = DAT_011fde14;
    system->material44 = DAT_011fda50;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[302] = 2176;
    BSBatchPass::pixelEnable[302] = 8;
    BSBatchPass::pixelDisable[302] = 8;
    system.resetFromGlobal(DAT_011fe4ac);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 1, 3, 2, 1);
        temp.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 2, 3, 2, 1);
        temp.ptr->m_pkTexture = DAT_011f9538.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 3, 1, 2, 1);
        temp.ptr->m_pkTexture = DAT_011f950c.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
    }
    system->material5c = DAT_011fdd94;
    system->material44 = DAT_011fda4c;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[301] = 128;
    BSBatchPass::pixelEnable[301] = 8;
    BSBatchPass::pixelDisable[301] = 8;
    system.resetFromGlobal(DAT_011fe4b4);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 1, 3, 2, 1);
        temp.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 2, 3, 2, 1);
        temp.ptr->m_pkTexture = DAT_011f9538.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
        AssignStageFromPool(temp.ptr);
        ConfigureBeamStage(temp.ptr, 3, 1, 2, 1);
        temp.ptr->m_pkTexture = DAT_011f950c.m_pObject;
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temp.ptr);
    }
    system->material5c = DAT_011fde10;
    system->material44 = DAT_011fda4c;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    BSBatchPass::pixelEnable[303] = 8;
    BSBatchPass::pixelDisable[303] = 8;
    BSBatchPass::vertexEnable[303] = 2176;
}

namespace ShaderVariants {
struct RefObject
{
    virtual void slot0();
    virtual void DeleteThis();
    long m_iObjectReferenceCount;
};
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
struct ShaderRefPointer
{
    RefObject* object;
    __forceinline void operator=(RefObject* value)
    {
        RefObject* old = object;
        if (old != value)
        {
            if (old && InterlockedDecrement(&old->m_iObjectReferenceCount) == 0)
                old->DeleteThis();
            object = value;
            if (value)
                InterlockedIncrement(&value->m_iObjectReferenceCount);
        }
    }
};
struct RenderStateBlock
{
    void SetNodeValue(unsigned int, unsigned int, bool);
};
RenderStateBlock* FUN_00e7f5d0();
struct ShaderStage
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int texture;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    int references;
    void NiD3DTextureStage_ReturnStageToPool();
    __forceinline void Release()
    {
        --references;
        if (references == 0)
            NiD3DTextureStage_ReturnStageToPool();
    }
};
struct ShaderStagePointer
{
    ShaderStage* object;
    ShaderStagePointer() : object(0)
    {}
    ~ShaderStagePointer()
    {
        if (object)
            object->Release();
    }
};
void AssignStageFromPool(ShaderStagePointer*);
void ConfigureBeamStage(ShaderStage*, unsigned int, unsigned int, unsigned int, bool);
struct ShaderPass
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int stageCount;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    RenderStateBlock* state;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    ShaderRefPointer pixelShader;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    ShaderRefPointer vertexShader;
    unsigned int unk60;
    int references;
    __forceinline unsigned int Count()
    {
        return stageCount;
    }
    void FUN_00e80190();
    void NiD3DPass_SetStage(unsigned int, ShaderStage*);
    __forceinline RenderStateBlock* GetState()
    {
        if (!state)
            state = FUN_00e7f5d0();
        return state;
    }
};
struct ShaderPassPointer
{
    ShaderPass* object;
    ShaderPassPointer() : object(0)
    {}
    ~ShaderPassPointer()
    {
        if (object && --object->references == 0)
            object->FUN_00e80190();
    }
    __forceinline void operator=(ShaderPass* const& value)
    {
        if (object != value)
        {
            if (object && --object->references == 0)
                object->FUN_00e80190();
            object = value;
            if (object)
                ++object->references;
        }
    }
    __forceinline ShaderPass* operator->()
    {
        return object;
    }
};
extern RefObject* DAT_011fda54;
extern RefObject* DAT_011fda58;
extern RefObject* DAT_011fda5c;
extern RefObject* DAT_011fda60;
extern RefObject* DAT_011fdd9c;
extern RefObject* DAT_011fdda0;
extern RefObject* DAT_011fdda4;
extern RefObject* DAT_011fde18;
extern RefObject* DAT_011fde1c;
extern RefObject* DAT_011fde20;
extern ShaderPass* DAT_011fe520;
extern ShaderPass* DAT_011fe524;
extern ShaderPass* DAT_011fe528;
extern ShaderPass* DAT_011fe52c;
extern ShaderPass* DAT_011fe530;
extern ShaderPass* DAT_011fe534;
extern ShaderPass* DAT_011fe538;
extern ShaderPass* DAT_011fe540;
// @fnv 0x00be7f40
// src: COMMUNITY 0x00be7f40
// pdb: ShadowLightShader::PresetTexturePasses_1x | ShadowLightShader_Preset_1x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetTexturePasses_1x()
{
    ShaderPassPointer pass;
    ShaderStagePointer stage;
    pass = DAT_011fe520;
    if (pass->Count() < 1)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fdd9c;
    pass->pixelShader = DAT_011fda54;
    pass->GetState()->SetNodeValue(19, 9, 1);
    pass->GetState()->SetNodeValue(20, 1, 1);
    BSBatchPass::vertexEnable[330] = 0;
    BSBatchPass::pixelEnable[330] = 0;
    pass = DAT_011fe524;
    if (pass->Count() < 3)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fdda4;
    pass->pixelShader = DAT_011fda5c;
    pass->GetState()->SetNodeValue(19, 9, 1);
    pass->GetState()->SetNodeValue(20, 1, 1);
    BSBatchPass::vertexEnable[331] = 0;
    BSBatchPass::pixelEnable[331] = 0;
    pass = DAT_011fe528;
    if (pass->Count() < 2)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fdda0;
    pass->pixelShader = DAT_011fda60;
    pass->GetState()->SetNodeValue(19, 9, 1);
    pass->GetState()->SetNodeValue(20, 1, 1);
    BSBatchPass::vertexEnable[332] = 0;
    BSBatchPass::pixelEnable[332] = 16;
    pass = DAT_011fe52c;
    if (pass->Count() < 1)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fde18;
    pass->pixelShader = DAT_011fda54;
    pass->GetState()->SetNodeValue(19, 9, 1);
    pass->GetState()->SetNodeValue(20, 1, 1);
    BSBatchPass::vertexEnable[333] = 2048;
    BSBatchPass::pixelEnable[333] = 0;
    pass = DAT_011fe530;
    if (pass->Count() < 1)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fdda0;
    pass->pixelShader = DAT_011fda58;
    pass->GetState()->SetNodeValue(19, 9, 1);
    pass->GetState()->SetNodeValue(20, 1, 1);
    BSBatchPass::vertexEnable[334] = 0;
    BSBatchPass::pixelEnable[334] = 0;
    pass = DAT_011fe534;
    if (pass->Count() < 1)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fde1c;
    pass->pixelShader = DAT_011fda58;
    pass->GetState()->SetNodeValue(19, 9, 1);
    pass->GetState()->SetNodeValue(20, 1, 1);
    BSBatchPass::vertexEnable[335] = 2048;
    BSBatchPass::pixelEnable[335] = 0;
    pass = DAT_011fe538;
    if (pass->Count() < 3)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fde20;
    pass->pixelShader = DAT_011fda5c;
    pass->GetState()->SetNodeValue(19, 9, 1);
    pass->GetState()->SetNodeValue(20, 1, 1);
    BSBatchPass::vertexEnable[336] = 2048;
    BSBatchPass::pixelEnable[336] = 0;
    pass = DAT_011fe540;
    if (pass->Count() < 2)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fde1c;
    pass->pixelShader = DAT_011fda60;
    pass->GetState()->SetNodeValue(19, 9, 1);
    pass->GetState()->SetNodeValue(20, 1, 1);
    BSBatchPass::vertexEnable[338] = 2048;
    BSBatchPass::pixelEnable[338] = 16;
}

}

namespace fnv_00be8960 {
struct RefObject
{
    virtual void slot0();
    virtual void DeleteThis();
    long m_iObjectReferenceCount;
};
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
struct ShaderRefPointer
{
    RefObject* object;
    __forceinline void operator=(RefObject* value)
    {
        RefObject* old = object;
        if (old != value)
        {
            if (old && InterlockedDecrement(&old->m_iObjectReferenceCount) == 0)
                old->DeleteThis();
            object = value;
            if (value)
                InterlockedIncrement(&value->m_iObjectReferenceCount);
        }
    }
};
struct RenderStateBlock
{
    void SetNodeValue(unsigned int, unsigned int, bool);
};
RenderStateBlock* FUN_00e7f5d0();
struct ShaderStage
{
    unsigned int unk00;
    unsigned int unk04;
    void* texture;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    int references;
    void NiD3DTextureStage_ReturnStageToPool();
    __forceinline void Release()
    {
        --references;
        if (references == 0)
            NiD3DTextureStage_ReturnStageToPool();
    }
};
struct ShaderStagePointer
{
    ShaderStage* object;
    ShaderStagePointer() : object(0)
    {}
    ~ShaderStagePointer()
    {
        if (object)
            object->Release();
    }
};
void AssignStageFromPool(ShaderStagePointer*);
void ConfigureBeamStage(ShaderStage*, unsigned int, unsigned int, unsigned int, bool);
struct ShaderPass
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int stageCount;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    RenderStateBlock* state;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    ShaderRefPointer pixelShader;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    ShaderRefPointer vertexShader;
    unsigned int unk60;
    int references;
    __forceinline unsigned int Count()
    {
        return stageCount;
    }
    void FUN_00e80190();
    void NiD3DPass_SetStage(unsigned int, ShaderStage*);
    __forceinline RenderStateBlock* GetState()
    {
        if (!state)
            state = FUN_00e7f5d0();
        return state;
    }
};
struct ShaderPassPointer
{
    ShaderPass* object;
    ShaderPassPointer() : object(0)
    {}
    ~ShaderPassPointer()
    {
        if (object && --object->references == 0)
            object->FUN_00e80190();
    }
    __forceinline void operator=(ShaderPass* const& value)
    {
        if (object != value)
        {
            if (object && --object->references == 0)
                object->FUN_00e80190();
            object = value;
            if (object)
                ++object->references;
        }
    }
    __forceinline ShaderPass* operator->()
    {
        return object;
    }
};
extern ShaderPass* DAT_011fe548;
extern ShaderPass* DAT_011fe54c;
extern ShaderPass* DAT_011fe550;
extern ShaderPass* DAT_011fe554;
extern RefObject* DAT_011fddac;
extern RefObject* DAT_011fda68;
extern RefObject* DAT_011fdda8;
extern RefObject* DAT_011fda64;
extern RefObject* DAT_011fde28;
extern RefObject* DAT_011fde24;
// @fnv 0x00be8960
// src: COMMUNITY 0x00be8960
// pdb: ShadowLightShader::PresetSpecularPasses_1x | ShadowLightShader_Preset_1x.obj | debug, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetSpecularPasses_1x()
{
    ShaderPassPointer pass;
    ShaderStagePointer stage;
    pass = DAT_011fe548;
    if (pass->Count() < 1)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fddac;
    pass->pixelShader = DAT_011fda68;
    pass->GetState()->SetNodeValue(19, 2, 1);
    pass->GetState()->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[340] = 0x480;
    BSBatchPass::pixelEnable[340] = 8;
    pass = DAT_011fe54c;
    if (pass->Count() < 4)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 3, 2, true);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 3, 2, true);
        stage.object->texture = ::DAT_011f9538.m_pObject;
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 3, 1, 2, true);
        stage.object->texture = ::DAT_011f950c.m_pObject;
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fdda8;
    pass->pixelShader = DAT_011fda64;
    pass->GetState()->SetNodeValue(19, 2, 1);
    pass->GetState()->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[341] = 0x480;
    BSBatchPass::pixelEnable[341] = 8;
    pass = DAT_011fe550;
    if (pass->Count() < 1)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fde28;
    pass->pixelShader = DAT_011fda68;
    pass->GetState()->SetNodeValue(19, 2, 1);
    pass->GetState()->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[342] = 0xc80;
    BSBatchPass::pixelEnable[342] = 8;
    pass = DAT_011fe554;
    if (pass->Count() < 4)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 3, 2, true);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 3, 2, true);
        stage.object->texture = ::DAT_011f9538.m_pObject;
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 3, 1, 2, true);
        stage.object->texture = ::DAT_011f950c.m_pObject;
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fde24;
    pass->pixelShader = DAT_011fda64;
    pass->GetState()->SetNodeValue(19, 2, 1);
    pass->GetState()->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[343] = 0xc80;
    BSBatchPass::pixelEnable[343] = 8;
}
}  // namespace fnv_00be8960

extern GraphicsSystem* DAT_011fe908;
extern GraphicsSystem* DAT_011fe90c;
extern GraphicsSystem* DAT_011fe910;
extern GraphicsSystem* DAT_011fe914;
extern GraphicsResource* DAT_011fddd4;
extern GraphicsResource* DAT_011fde48;
extern GraphicsResource* DAT_011fdac8;
extern GraphicsResource* DAT_011fdacc;

// @fnv 0x00be8fb0
// src: COMMUNITY 0x00be8fb0
// pdb: ShadowLightShader::PresetEnvMapPasses_1x | ShadowLightShader_Preset_1x.obj | debug, upstream name already matches, high
// pdb locals: sppass, spstage
void __cdecl ShadowLightShader_PresetEnvMapPasses_1x()
{
    ScopedSystem system;
    ScopedTemporary temporary;

    system.resetFromGlobal(DAT_011fe908);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
    }
    system->material5c = DAT_011fddd4;
    system->material44 = DAT_011fdac8;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 3, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 0, 1);
    BSBatchPass::vertexEnable[580] = 1028;
    BSBatchPass::pixelEnable[580] = 36;
    BSBatchPass::pixelDisable[580] = 4;

    system.resetFromGlobal(DAT_011fe90c);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
    }
    system->material5c = DAT_011fddd4;
    system->material44 = DAT_011fdacc;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 3, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 0, 1);
    BSBatchPass::vertexEnable[581] = 1028;
    BSBatchPass::pixelEnable[581] = 36;
    BSBatchPass::pixelDisable[581] = 4;

    system.resetFromGlobal(DAT_011fe910);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
    }
    system->material5c = DAT_011fde48;
    system->material44 = DAT_011fdac8;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 3, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 0, 1);
    BSBatchPass::vertexEnable[582] = 3076;
    BSBatchPass::pixelEnable[582] = 36;
    BSBatchPass::pixelDisable[582] = 4;

    system.resetFromGlobal(DAT_011fe914);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(system->m_uiCurrentStage, temporary.ptr);
    }
    system->material5c = DAT_011fde48;
    system->material44 = DAT_011fdacc;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 3, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 0, 1);
    BSBatchPass::vertexEnable[583] = 3076;
    BSBatchPass::pixelEnable[583] = 36;
    BSBatchPass::pixelDisable[583] = 4;
}

namespace fnv_00beb070 {
struct RefObject
{
    virtual void slot0();
    virtual void DeleteThis();
    long m_iObjectReferenceCount;
};
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
struct ShaderRefPointer
{
    RefObject* object;
    __forceinline void operator=(RefObject* value)
    {
        RefObject* old = object;
        if (old != value)
        {
            if (old && InterlockedDecrement(&old->m_iObjectReferenceCount) == 0)
                old->DeleteThis();
            object = value;
            if (value)
                InterlockedIncrement(&value->m_iObjectReferenceCount);
        }
    }
};
struct RenderStateBlock
{
    void SetNodeValue(unsigned int, unsigned int, bool);
};
RenderStateBlock* FUN_00e7f5d0();
struct ShaderStage
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int texture;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    int references;
    void NiD3DTextureStage_ReturnStageToPool();
    __forceinline void Release()
    {
        --references;
        if (references == 0)
            NiD3DTextureStage_ReturnStageToPool();
    }
};
struct ShaderStagePointer
{
    ShaderStage* object;
    ShaderStagePointer() : object(0)
    {}
    ~ShaderStagePointer()
    {
        if (object)
            object->Release();
    }
};
void AssignStageFromPool(ShaderStagePointer*);
void ConfigureBeamStage(ShaderStage*, unsigned int, unsigned int, unsigned int, bool);
struct ShaderPass
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int stageCount;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    RenderStateBlock* state;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    ShaderRefPointer pixelShader;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    ShaderRefPointer vertexShader;
    unsigned int unk60;
    int references;
    __forceinline unsigned int Count()
    {
        return stageCount;
    }
    void FUN_00e80190();
    void NiD3DPass_SetStage(unsigned int, ShaderStage*);
    __forceinline void SetState(unsigned int key, unsigned int value, bool save)
    {
        if (!state)
            state = FUN_00e7f5d0();
        state->SetNodeValue(key, value, save);
    }
    __forceinline RenderStateBlock* GetState()
    {
        if (!state)
            state = FUN_00e7f5d0();
        return state;
    }
};
struct ShaderPassPointer
{
    ShaderPass* object;
    ShaderPassPointer() : object(0)
    {}
    ~ShaderPassPointer()
    {
        if (object && --object->references == 0)
            object->FUN_00e80190();
    }
    __forceinline void operator=(ShaderPass* const& value)
    {
        if (object != value)
        {
            if (object && --object->references == 0)
                object->FUN_00e80190();
            object = value;
            if (object)
                ++object->references;
        }
    }
    __forceinline ShaderPass* operator->()
    {
        return object;
    }
};
extern ShaderPass* DAT_011fdffc;
extern ShaderPass* DAT_011fe000;
extern ShaderPass* DAT_011fe004;
extern ShaderPass* DAT_011fe008;
extern ShaderPass* DAT_011fe00c;
extern RefObject* DAT_011fdd88;
extern RefObject* DAT_011fde04;
extern RefObject* DAT_011fda48;
extern float DAT_01200458;
// @fnv 0x00beb070
// src: COMMUNITY 0x00beb070
// pdb: ShadowLightShader::PresetZOnlyPasses_1x | ShadowLightShader_Preset_1x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetZOnlyPasses_1x()
{
    ShaderPassPointer pass;
    ShaderStagePointer stage;
    pass = DAT_011fdffc;
    pass->vertexShader = DAT_011fdd88;
    pass->pixelShader = DAT_011fda48;
    pass->GetState()->SetNodeValue(27, 0, 1);
    pass->GetState()->SetNodeValue(15, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(23, 4, 1);
    pass->GetState()->SetNodeValue(14, 1, 1);
    pass->GetState()->SetNodeValue(168, 0, 1);
    BSBatchPass::vertexEnable[1] = 0;
    BSBatchPass::pixelEnable[1] = 0;
    pass = DAT_011fe000;
    pass->vertexShader = DAT_011fdd88;
    pass->pixelShader = DAT_011fda48;
    AssignStageFromPool(&stage);
    ConfigureBeamStage(stage.object, 0, 1, 2, true);
    pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    pass->GetState()->SetNodeValue(27, 0, 1);
    pass->GetState()->SetNodeValue(15, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(23, 4, 1);
    pass->GetState()->SetNodeValue(14, 1, 1);
    pass->GetState()->SetNodeValue(168, 0, 1);
    BSBatchPass::vertexEnable[2] = 0;
    BSBatchPass::pixelEnable[2] = 0;
    pass = DAT_011fe004;
    pass->vertexShader = DAT_011fde04;
    pass->pixelShader = DAT_011fda48;
    pass->GetState()->SetNodeValue(27, 0, 1);
    pass->GetState()->SetNodeValue(15, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(23, 4, 1);
    pass->GetState()->SetNodeValue(14, 1, 1);
    pass->GetState()->SetNodeValue(168, 0, 1);
    BSBatchPass::vertexEnable[3] = 2048;
    BSBatchPass::pixelEnable[3] = 0;
    pass = DAT_011fe008;
    if (pass->Count() < 1)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fdd88;
    pass->pixelShader = DAT_011fda48;
    pass->GetState()->SetNodeValue(27, 0, 1);
    pass->GetState()->SetNodeValue(15, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(23, 4, 1);
    pass->GetState()->SetNodeValue(14, 1, 1);
    pass->GetState()->SetNodeValue(168, 0, 1);
    {
        float bias = DAT_01200458;
        pass->SetState(195, *(unsigned int*)&bias, 1);
    }
    BSBatchPass::vertexEnable[4] = 0;
    BSBatchPass::pixelEnable[4] = 0;
    pass = DAT_011fe00c;
    if (pass->Count() < 1)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
    }
    pass->vertexShader = DAT_011fde04;
    pass->pixelShader = DAT_011fda48;
    pass->GetState()->SetNodeValue(27, 0, 1);
    pass->GetState()->SetNodeValue(15, 1, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(23, 4, 1);
    pass->GetState()->SetNodeValue(14, 1, 1);
    pass->GetState()->SetNodeValue(168, 0, 1);
    {
        float bias = DAT_01200458;
        pass->SetState(195, *(unsigned int*)&bias, 1);
    }
    BSBatchPass::vertexEnable[5] = 2048;
    BSBatchPass::pixelEnable[5] = 0;
}
}  // namespace fnv_00beb070

struct BfPass : GraphicsSystem
{
    void NiD3DPass_SetVertexShader(GraphicsResource*);
    void NiD3DPass_SetPixelShader(GraphicsResource*);
    __forceinline GraphicsManager* Manager()
    {
        if (!manager30)
            manager30 = FUN_00e7f5d0();
        return manager30;
    }
};
struct BfResourcePair
{
    GraphicsResource* first;
    GraphicsResource* second;
    GraphicsResource* First() const
    {
        return first;
    }
};
extern BfResourcePair DAT_011fdd68[];
extern unsigned int DAT_011f91b0, DAT_011f948c;
extern float DAT_01200458;
extern GraphicsSystem *DAT_011fe24c, *DAT_011fe250, *DAT_011fe254, *DAT_011fe264, *DAT_011fe268, *DAT_011fe26c,
    *DAT_011fe278, *DAT_011fe27c, *DAT_011fe280, *DAT_011fe290, *DAT_011fe294, *DAT_011fe298, *DAT_011fe2a4,
    *DAT_011fe2a8, *DAT_011fe2ac, *DAT_011fe2bc, *DAT_011fe2c0, *DAT_011fe2c4, *DAT_011fe2d0, *DAT_011fe2d4,
    *DAT_011fe2d8, *DAT_011fe2e8, *DAT_011fe2ec, *DAT_011fe2f0, *DAT_011fe304, *DAT_011fe308, *DAT_011fe310,
    *DAT_011fe314, *DAT_011fe31c, *DAT_011fe320, *DAT_011fe324, *DAT_011fe32c, *DAT_011fe330, *DAT_011fe338,
    *DAT_011fe33c, *DAT_011fe340, *DAT_011fe348, *DAT_011fe34c, *DAT_011fe8bc, *DAT_011fe8c0, *DAT_011fe8c4;
extern GraphicsResource *DAT_011fde8c, *DAT_011fdb4c, *DAT_011fdb50, *DAT_011fdb54, *DAT_011fde90, *DAT_011fde94,
    *DAT_011fdb58, *DAT_011fdb5c, *DAT_011fdb60, *DAT_011fde98, *DAT_011fde9c, *DAT_011fdb64, *DAT_011fdb68,
    *DAT_011fdb6c, *DAT_011fdea0, *DAT_011fdea4, *DAT_011fdb70, *DAT_011fdb74, *DAT_011fdb78, *DAT_011fdea8,
    *DAT_011fdeac, *DAT_011fdb7c, *DAT_011fdb80, *DAT_011fdeb0, *DAT_011fdeb4, *DAT_011fdb84, *DAT_011fdeb8,
    *DAT_011fdb88, *DAT_011fdb8c, *DAT_011fdebc, *DAT_011fdec0, *DAT_011fdb90, *DAT_011fdec4, *DAT_011fdb94,
    *DAT_011fdb98, *DAT_011fdec8, *DAT_011fdfc0, *DAT_011fdfc4, *DAT_011fdfc8;
struct BfRef
{
    GraphicsSystem* ptr;
    BfRef() : ptr(0)
    {}
    ~BfRef()
    {
        if (ptr && --ptr->strongCount64 == 0)
            ptr->FUN_00e80190();
    }
    GraphicsSystem* operator->() const
    {
        return ptr;
    }
    __declspec(noinline) BfRef& AssignNiD3DPass(GraphicsSystem* const& other)
    {
        if (ptr != other)
        {
            if (ptr && --ptr->strongCount64 == 0)
                ptr->FUN_00e80190();
            ptr = other;
            if (ptr)
                ++ptr->strongCount64;
        }
        return *this;
    }
    __forceinline BfRef& Reset(GraphicsSystem* const& other)
    {
        if (ptr != other)
        {
            if (ptr && --ptr->strongCount64 == 0)
                ptr->FUN_00e80190();
            ptr = other;
            if (ptr)
                ++ptr->strongCount64;
        }
        return *this;
    }
};
// @fnv 0x00bf0720
// src: XBOX_RETAIL_PDB 0x00bf0720
// pdb: ShadowLightShader::PresetADTSPasses_2x | ShadowLightShader_Preset_2x.obj | retail, object-file gap fill, high
// pdb locals: sppass, spstage
void __cdecl ShadowLightShader_PresetADTSPasses_2x()
{
    BfRef p;
    ScopedTemporary t;
    p.Reset(DAT_011fe24c);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde8c);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb4c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[149] = 0x780;
    BSBatchPass::pixelEnable[149] = 0x2c;
    BSBatchPass::vertexDisable[149] = 0x300;
    BSBatchPass::pixelDisable[149] = 0x8;
    p.Reset(DAT_011fe250);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde8c);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb50);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[150] = 0x780;
    BSBatchPass::pixelEnable[150] = 0x3c;
    BSBatchPass::vertexDisable[150] = 0x300;
    BSBatchPass::pixelDisable[150] = 0xc;
    p.Reset(DAT_011fe254);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde8c);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb54);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[151] = 0x780;
    BSBatchPass::pixelEnable[151] = 0x3c;
    BSBatchPass::vertexDisable[151] = 0x300;
    BSBatchPass::pixelDisable[151] = 0xc;
    p.Reset(DAT_011fe264);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde90);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb4c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[155] = 0xf80;
    BSBatchPass::pixelEnable[155] = 0x2c;
    BSBatchPass::vertexDisable[155] = 0x300;
    BSBatchPass::pixelDisable[155] = 0x8;
    p.Reset(DAT_011fe268);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde90);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb50);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[156] = 0xf80;
    BSBatchPass::pixelEnable[156] = 0x3c;
    BSBatchPass::vertexDisable[156] = 0x300;
    BSBatchPass::pixelDisable[156] = 0xc;
    p.Reset(DAT_011fe26c);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde90);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb54);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[157] = 0xf80;
    BSBatchPass::pixelEnable[157] = 0x3c;
    BSBatchPass::vertexDisable[157] = 0x300;
    BSBatchPass::pixelDisable[157] = 0xc;
    p.Reset(DAT_011fe278);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde94);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb58);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[160] = 0x7f0;
    BSBatchPass::pixelEnable[160] = 0x2c;
    BSBatchPass::vertexDisable[160] = 0x360;
    BSBatchPass::pixelDisable[160] = 0x8;
    p.Reset(DAT_011fe27c);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde94);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb5c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[161] = 0x7f0;
    BSBatchPass::pixelEnable[161] = 0x3c;
    BSBatchPass::vertexDisable[161] = 0x360;
    BSBatchPass::pixelDisable[161] = 0xc;
    p.Reset(DAT_011fe280);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde94);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb60);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[162] = 0x7f0;
    BSBatchPass::pixelEnable[162] = 0x3c;
    BSBatchPass::vertexDisable[162] = 0x360;
    BSBatchPass::pixelDisable[162] = 0xc;
    p.Reset(DAT_011fe290);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde98);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb58);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[166] = 0xff0;
    BSBatchPass::pixelEnable[166] = 0x2c;
    BSBatchPass::vertexDisable[166] = 0x360;
    BSBatchPass::pixelDisable[166] = 0x8;
    p.Reset(DAT_011fe294);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde98);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb5c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[167] = 0xff0;
    BSBatchPass::pixelEnable[167] = 0x3c;
    BSBatchPass::vertexDisable[167] = 0x360;
    BSBatchPass::pixelDisable[167] = 0xc;
    p.Reset(DAT_011fe298);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde98);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb60);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[168] = 0xff0;
    BSBatchPass::pixelEnable[168] = 0x3c;
    BSBatchPass::vertexDisable[168] = 0x360;
    BSBatchPass::pixelDisable[168] = 0xc;
    p.Reset(DAT_011fe2a4);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde9c);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb64);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[171] = 0x780;
    BSBatchPass::pixelEnable[171] = 0x2c;
    BSBatchPass::vertexDisable[171] = 0x300;
    BSBatchPass::pixelDisable[171] = 0x0;
    p.Reset(DAT_011fe2a8);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde9c);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb68);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[172] = 0x780;
    BSBatchPass::pixelEnable[172] = 0x3c;
    BSBatchPass::vertexDisable[172] = 0x300;
    BSBatchPass::pixelDisable[172] = 0x4;
    p.Reset(DAT_011fe2ac);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fde9c);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb6c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[173] = 0x780;
    BSBatchPass::pixelEnable[173] = 0x3c;
    BSBatchPass::vertexDisable[173] = 0x300;
    BSBatchPass::pixelDisable[173] = 0x4;
    p.Reset(DAT_011fe2bc);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea0);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb64);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[177] = 0xf80;
    BSBatchPass::pixelEnable[177] = 0x2c;
    BSBatchPass::vertexDisable[177] = 0x300;
    BSBatchPass::pixelDisable[177] = 0x0;
    p.Reset(DAT_011fe2c0);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea0);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb68);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[178] = 0xf80;
    BSBatchPass::pixelEnable[178] = 0x3c;
    BSBatchPass::vertexDisable[178] = 0x300;
    BSBatchPass::pixelDisable[178] = 0x4;
    p.Reset(DAT_011fe2c4);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea0);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb6c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[179] = 0xf80;
    BSBatchPass::pixelEnable[179] = 0x3c;
    BSBatchPass::vertexDisable[179] = 0x300;
    BSBatchPass::pixelDisable[179] = 0x4;
    p.Reset(DAT_011fe2d0);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea4);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb70);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[182] = 0x7f0;
    BSBatchPass::pixelEnable[182] = 0x2c;
    BSBatchPass::vertexDisable[182] = 0x360;
    BSBatchPass::pixelDisable[182] = 0x8;
    p.Reset(DAT_011fe2d4);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea4);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb74);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[183] = 0x7f0;
    BSBatchPass::pixelEnable[183] = 0x3c;
    BSBatchPass::vertexDisable[183] = 0x360;
    BSBatchPass::pixelDisable[183] = 0xc;
    p.Reset(DAT_011fe2d8);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea4);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb78);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[184] = 0x7f0;
    BSBatchPass::pixelEnable[184] = 0x3c;
    BSBatchPass::vertexDisable[184] = 0x360;
    BSBatchPass::pixelDisable[184] = 0xc;
    p.Reset(DAT_011fe2e8);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea8);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb70);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[188] = 0xff0;
    BSBatchPass::pixelEnable[188] = 0x2c;
    BSBatchPass::vertexDisable[188] = 0x360;
    BSBatchPass::pixelDisable[188] = 0x8;
    p.Reset(DAT_011fe2ec);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea8);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb74);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[189] = 0xff0;
    BSBatchPass::pixelEnable[189] = 0x3c;
    BSBatchPass::vertexDisable[189] = 0x360;
    BSBatchPass::pixelDisable[189] = 0xc;
    p.Reset(DAT_011fe2f0);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdea8);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb78);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[190] = 0xff0;
    BSBatchPass::pixelEnable[190] = 0x3c;
    BSBatchPass::vertexDisable[190] = 0x360;
    BSBatchPass::pixelDisable[190] = 0xc;
    p.AssignNiD3DPass(DAT_011fe304);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdeac);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb7c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[195] = 0x80380;
    BSBatchPass::pixelEnable[195] = 0x13c;
    BSBatchPass::vertexDisable[195] = 0x300;
    BSBatchPass::pixelDisable[195] = 0x0;
    p.AssignNiD3DPass(DAT_011fe308);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdeac);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb80);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[196] = 0x80380;
    BSBatchPass::pixelEnable[196] = 0x13c;
    BSBatchPass::vertexDisable[196] = 0x300;
    BSBatchPass::pixelDisable[196] = 0x0;
    p.AssignNiD3DPass(DAT_011fe310);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdeb0);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb7c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[198] = 0x80b80;
    BSBatchPass::pixelEnable[198] = 0x13c;
    BSBatchPass::vertexDisable[198] = 0x300;
    BSBatchPass::pixelDisable[198] = 0x0;
    p.AssignNiD3DPass(DAT_011fe314);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdeb0);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb80);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[199] = 0x80b80;
    BSBatchPass::pixelEnable[199] = 0x13c;
    BSBatchPass::vertexDisable[199] = 0x300;
    BSBatchPass::pixelDisable[199] = 0x0;
    p.AssignNiD3DPass(DAT_011fe31c);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdeb4);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb84);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[201] = 0x80380;
    BSBatchPass::pixelEnable[201] = 0x13c;
    BSBatchPass::vertexDisable[201] = 0x300;
    BSBatchPass::pixelDisable[201] = 0x0;
    p.AssignNiD3DPass(DAT_011fe320);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdeb8);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb88);
    BSBatchPass::vertexEnable[202] = 0x80380;
    BSBatchPass::pixelEnable[202] = 0x13c;
    BSBatchPass::vertexDisable[202] = 0x300;
    BSBatchPass::pixelDisable[202] = 0x0;
    p.AssignNiD3DPass(DAT_011fe324);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdeb4);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb8c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[203] = 0x80380;
    BSBatchPass::pixelEnable[203] = 0x13c;
    BSBatchPass::vertexDisable[203] = 0x300;
    BSBatchPass::pixelDisable[203] = 0x0;
    p.AssignNiD3DPass(DAT_011fe32c);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdebc);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb84);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[205] = 0x80b80;
    BSBatchPass::pixelEnable[205] = 0x13c;
    BSBatchPass::vertexDisable[205] = 0x300;
    BSBatchPass::pixelDisable[205] = 0x0;
    p.AssignNiD3DPass(DAT_011fe330);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdebc);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb8c);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[206] = 0x80b80;
    BSBatchPass::pixelEnable[206] = 0x13c;
    BSBatchPass::vertexDisable[206] = 0x300;
    BSBatchPass::pixelDisable[206] = 0x0;
    p.AssignNiD3DPass(DAT_011fe338);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdec0);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb90);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[208] = 0x80780;
    BSBatchPass::pixelEnable[208] = 0x13c;
    BSBatchPass::vertexDisable[208] = 0x300;
    BSBatchPass::pixelDisable[208] = 0x0;
    p.AssignNiD3DPass(DAT_011fe33c);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdec4);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb94);
    BSBatchPass::vertexEnable[209] = 0x80780;
    BSBatchPass::pixelEnable[209] = 0x13c;
    BSBatchPass::vertexDisable[209] = 0x300;
    BSBatchPass::pixelDisable[209] = 0x0;
    p.AssignNiD3DPass(DAT_011fe340);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdec0);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb98);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[210] = 0x80780;
    BSBatchPass::pixelEnable[210] = 0x13c;
    BSBatchPass::vertexDisable[210] = 0x300;
    BSBatchPass::pixelDisable[210] = 0x0;
    p.AssignNiD3DPass(DAT_011fe348);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdec8);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb90);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[212] = 0x80f80;
    BSBatchPass::pixelEnable[212] = 0x13c;
    BSBatchPass::vertexDisable[212] = 0x300;
    BSBatchPass::pixelDisable[212] = 0x0;
    p.AssignNiD3DPass(DAT_011fe34c);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdec8);
    ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdb98);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(15, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(7, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(23, 4, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[213] = 0x80f80;
    BSBatchPass::pixelEnable[213] = 0x13c;
    BSBatchPass::vertexDisable[213] = 0x300;
    BSBatchPass::pixelDisable[213] = 0x0;
    p.AssignNiD3DPass(DAT_011fe8bc);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    if (DAT_011f91b0 == 1 || DAT_011f91b0 == 2)
        p->m_kStages.m_pBase[6].m_p->NiD3DTextureStage_SetFilterMode(0);
    else
        p->m_kStages.m_pBase[6].m_p->NiD3DTextureStage_SetFilterMode(1);
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdfc0);
    if (DAT_011f91b0 == 3)
        ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdd68[DAT_011f948c].First());
    else
        ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdd68[0].First());
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(19, 9, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(20, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 0, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(152, 63, 1);
    {
        union
        {
            float f;
            unsigned int u;
        } value;
        value.f = DAT_01200458;
        ((BfPass*)p.ptr)->Manager()->SetNodeValue(195, value.u, 1);
    }
    BSBatchPass::vertexEnable[561] = 0x184;
    BSBatchPass::pixelEnable[561] = 0x8;
    BSBatchPass::vertexDisable[561] = 0x100;
    p.AssignNiD3DPass(DAT_011fe8c0);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    if (DAT_011f91b0 == 1 || DAT_011f91b0 == 2)
        p->m_kStages.m_pBase[6].m_p->NiD3DTextureStage_SetFilterMode(0);
    else
        p->m_kStages.m_pBase[6].m_p->NiD3DTextureStage_SetFilterMode(1);
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdfc4);
    if (DAT_011f91b0 == 3)
        ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdd68[DAT_011f948c].First());
    else
        ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdd68[0].First());
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(19, 9, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(20, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 0, 1);
    {
        union
        {
            float f;
            unsigned int u;
        } value;
        value.f = DAT_01200458;
        ((BfPass*)p.ptr)->Manager()->SetNodeValue(195, value.u, 1);
    }
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(152, 63, 1);
    BSBatchPass::vertexEnable[562] = 0x984;
    BSBatchPass::pixelEnable[562] = 0x8;
    BSBatchPass::vertexDisable[562] = 0x100;
    p.AssignNiD3DPass(DAT_011fe8c4);
    if (p->GetVersion() < 8)
    {
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 0, 1, 2, 1);
        p->NiD3DPass_SetStage(0, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 1, 1, 2, 1);
        p->NiD3DPass_SetStage(1, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 2, 1, 2, 1);
        p->NiD3DPass_SetStage(2, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 3, 1, 2, 1);
        p->NiD3DPass_SetStage(3, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 4, 1, 2, 1);
        p->NiD3DPass_SetStage(4, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 5, 3, 0, 1);
        t.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        t.ptr->m_uiTextureFormat = 1;
        p->NiD3DPass_SetStage(5, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 6, 1, 2, 1);
        t.ptr->ApplyPairToState(0);
        p->NiD3DPass_SetStage(6, t.ptr);
        AssignStageFromPool(t.ptr);
        ConfigureBeamStage(t.ptr, 7, 3, 0, 1);
        p->NiD3DPass_SetStage(7, t.ptr);
    }
    if (DAT_011f91b0 == 1 || DAT_011f91b0 == 2)
        p->m_kStages.m_pBase[6].m_p->NiD3DTextureStage_SetFilterMode(0);
    else
        p->m_kStages.m_pBase[6].m_p->NiD3DTextureStage_SetFilterMode(1);
    ((BfPass*)p.ptr)->NiD3DPass_SetVertexShader(DAT_011fdfc8);
    if (DAT_011f91b0 == 3)
        ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdd68[DAT_011f948c].First());
    else
        ((BfPass*)p.ptr)->NiD3DPass_SetPixelShader(DAT_011fdd68[0].First());
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(27, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(19, 9, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(20, 1, 1);
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(14, 0, 1);
    {
        union
        {
            float f;
            unsigned int u;
        } value;
        value.f = DAT_01200458;
        ((BfPass*)p.ptr)->Manager()->SetNodeValue(195, value.u, 1);
    }
    ((BfPass*)p.ptr)->Manager()->SetNodeValue(152, 63, 1);
    BSBatchPass::vertexEnable[563] = 0x184;
    BSBatchPass::pixelEnable[563] = 0x8;
    BSBatchPass::vertexDisable[563] = 0x100;
}

extern GraphicsResource* DAT_011fdb9c;
extern GraphicsResource* DAT_011fdba0;
extern GraphicsResource* DAT_011fdba4;
extern GraphicsResource* DAT_011fdba8;
extern GraphicsResource* DAT_011fdbac;
extern GraphicsResource* DAT_011fdbb0;
extern GraphicsResource* DAT_011fdbb4;
extern GraphicsResource* DAT_011fdbb8;
extern GraphicsResource* DAT_011fdecc;
extern GraphicsResource* DAT_011fded0;
extern GraphicsResource* DAT_011fded4;
extern GraphicsResource* DAT_011fded8;
extern GraphicsResource* DAT_011fdedc;
extern GraphicsResource* DAT_011fdee0;
extern GraphicsResource* DAT_011fdee4;
extern GraphicsResource* DAT_011fdee8;
extern GraphicsSystem* DAT_011fe354;
extern GraphicsSystem* DAT_011fe358;
extern GraphicsSystem* DAT_011fe368;
extern GraphicsSystem* DAT_011fe36c;
extern GraphicsSystem* DAT_011fe378;
extern GraphicsSystem* DAT_011fe37c;
extern GraphicsSystem* DAT_011fe38c;
extern GraphicsSystem* DAT_011fe390;
extern GraphicsSystem* DAT_011fe39c;
extern GraphicsSystem* DAT_011fe3a0;
extern GraphicsSystem* DAT_011fe3b0;
extern GraphicsSystem* DAT_011fe3b4;
extern GraphicsSystem* DAT_011fe3c0;
extern GraphicsSystem* DAT_011fe3c4;
extern GraphicsSystem* DAT_011fe3d4;
extern GraphicsSystem* DAT_011fe3d8;

// @fnv 0x00bf66c0
// src: COMMUNITY 0x00bf66c0
// pdb: ShadowLightShader::PresetADPasses_2x | ShadowLightShader_Preset_2x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetADPasses_2x()
{
    ScopedSystem system;
    ScopedTemporary temporary;
    system.resetFromGlobal(DAT_011fe354);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdecc;
    system->material44 = DAT_011fdb9c;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[215] = 0x480;
    BSBatchPass::pixelEnable[215] = 0xc;
    BSBatchPass::pixelDisable[215] = 0;

    system.resetFromGlobal(DAT_011fe358);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdecc;
    system->material44 = DAT_011fdba0;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[216] = 0x480;
    BSBatchPass::pixelEnable[216] = 0x1c;
    BSBatchPass::pixelDisable[216] = 4;

    system.resetFromGlobal(DAT_011fe368);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fded0;
    system->material44 = DAT_011fdb9c;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[220] = 0xc80;
    BSBatchPass::pixelEnable[220] = 0xc;
    BSBatchPass::pixelDisable[220] = 0;

    system.resetFromGlobal(DAT_011fe36c);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fded0;
    system->material44 = DAT_011fdba0;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[221] = 0xc80;
    BSBatchPass::pixelEnable[221] = 0x1c;
    BSBatchPass::pixelDisable[221] = 4;

    system.resetFromGlobal(DAT_011fe378);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fded4;
    system->material44 = DAT_011fdba4;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[224] = 0x4f0;
    BSBatchPass::pixelEnable[224] = 0xc;
    BSBatchPass::vertexDisable[224] = 0x60;
    BSBatchPass::pixelDisable[224] = 0;

    system.resetFromGlobal(DAT_011fe37c);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fded4;
    system->material44 = DAT_011fdba8;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[225] = 0x4f0;
    BSBatchPass::pixelEnable[225] = 0x1c;
    BSBatchPass::vertexDisable[225] = 0x60;
    BSBatchPass::pixelDisable[225] = 4;

    system.resetFromGlobal(DAT_011fe38c);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fded8;
    system->material44 = DAT_011fdba4;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[229] = 0xcf0;
    BSBatchPass::pixelEnable[225] = 0xc;
    BSBatchPass::vertexDisable[225] = 0x60;
    BSBatchPass::pixelDisable[225] = 0;

    system.resetFromGlobal(DAT_011fe390);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fded8;
    system->material44 = DAT_011fdba8;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[230] = 0xcf0;
    BSBatchPass::pixelEnable[230] = 0x1c;
    BSBatchPass::vertexDisable[230] = 0x60;
    BSBatchPass::pixelDisable[230] = 4;

    system.resetFromGlobal(DAT_011fe39c);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdedc;
    system->material44 = DAT_011fdbac;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[233] = 0x480;
    BSBatchPass::pixelEnable[233] = 0xc;
    BSBatchPass::pixelDisable[233] = 0;

    system.resetFromGlobal(DAT_011fe3a0);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdedc;
    system->material44 = DAT_011fdbb0;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[234] = 0x480;
    BSBatchPass::pixelEnable[234] = 0x1c;
    BSBatchPass::pixelDisable[234] = 4;

    system.resetFromGlobal(DAT_011fe3b0);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdee0;
    system->material44 = DAT_011fdbac;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[238] = 0xc80;
    BSBatchPass::pixelEnable[238] = 0xc;
    BSBatchPass::pixelDisable[238] = 0;

    system.resetFromGlobal(DAT_011fe3b4);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdee0;
    system->material44 = DAT_011fdbb0;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[239] = 0xc80;
    BSBatchPass::pixelEnable[239] = 0x1c;
    BSBatchPass::pixelDisable[239] = 4;

    system.resetFromGlobal(DAT_011fe3c0);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdee4;
    system->material44 = DAT_011fdbb4;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[242] = 0x4f0;
    BSBatchPass::pixelEnable[242] = 0xc;
    BSBatchPass::vertexDisable[242] = 0x60;
    BSBatchPass::pixelDisable[242] = 0;

    system.resetFromGlobal(DAT_011fe3c4);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdee4;
    system->material44 = DAT_011fdbb8;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[243] = 0x4f0;
    BSBatchPass::pixelEnable[243] = 0x1c;
    BSBatchPass::vertexDisable[243] = 0x60;
    BSBatchPass::pixelDisable[243] = 4;

    system.resetFromGlobal(DAT_011fe3d4);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdee8;
    system->material44 = DAT_011fdbb4;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[247] = 0xcf0;
    BSBatchPass::pixelEnable[247] = 0xc;
    BSBatchPass::vertexDisable[247] = 0x60;
    BSBatchPass::pixelDisable[247] = 0;

    system.resetFromGlobal(DAT_011fe3d8);
    if (system->GetVersion() < 7)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 3, 1, 2, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 4, 3, 0, 1);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        system->NiD3DPass_SetStage(4, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 5, 1, 2, 1);
        system->NiD3DPass_SetStage(5, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 6, 3, 0, 1);
        system->NiD3DPass_SetStage(6, temporary.ptr);
    }
    system->material5c = DAT_011fdee8;
    system->material44 = DAT_011fdbb8;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(27, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(15, 0, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(7, 1, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(23, 4, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(14, 1, 1);
    BSBatchPass::vertexEnable[248] = 0xcf0;
    BSBatchPass::pixelEnable[248] = 0x1c;
    BSBatchPass::vertexDisable[248] = 0x60;
    BSBatchPass::pixelDisable[248] = 4;
}

extern GraphicsSystem* DAT_011fe4c0;
extern GraphicsSystem* DAT_011fe4cc;
extern GraphicsSystem* DAT_011fe4f0;
extern GraphicsSystem* DAT_011fe4fc;
extern GraphicsResource* DAT_011fdeec;
extern GraphicsResource* DAT_011fdef0;
extern GraphicsResource* DAT_011fdef4;
extern GraphicsResource* DAT_011fdef8;
extern GraphicsResource* DAT_011fdbbc;
extern GraphicsResource* DAT_011fdbc0;
// @fnv 0x00bf8f70
// src: COMMUNITY 0x00bf8f70
// pdb: ShadowLightShader::PresetDiffusePtPasses_2x | ShadowLightShader_Preset_2x.obj | retail, object-file gap fill, high
// pdb locals: sppass, spstage
void FUN_00b78980_shell::ShadowLightShader_PresetDiffusePasses_2x()
{
    ScopedSystem system;
    ScopedTemporary temporary;
    system.resetFromGlobal(DAT_011fe4c0);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        ConfigureBeamStage(temporary.ptr, 3, 3, 0, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
    }
    system->material5c = DAT_011fdeec;
    system->material44 = DAT_011fdbbc;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[306] = 128;
    BSBatchPass::pixelEnable[306] = 8;
    system.resetFromGlobal(DAT_011fe4cc);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        ConfigureBeamStage(temporary.ptr, 3, 3, 0, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
    }
    system->material5c = DAT_011fdef0;
    system->material44 = DAT_011fdbbc;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[309] = 2176;
    BSBatchPass::pixelEnable[309] = 8;
    system.resetFromGlobal(DAT_011fe4f0);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        temporary.ptr->m_uiTextureFormat = 1;
        ConfigureBeamStage(temporary.ptr, 3, 3, 0, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
    }
    system->material5c = DAT_011fdef4;
    system->material44 = DAT_011fdbc0;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[318] = 128;
    BSBatchPass::pixelEnable[318] = 8;
    system.resetFromGlobal(DAT_011fe4fc);
    if (system->GetVersion() < 4)
    {
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 0, 1, 2, 1);
        system->NiD3DPass_SetStage(0, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 1, 1, 2, 1);
        system->NiD3DPass_SetStage(1, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        ConfigureBeamStage(temporary.ptr, 2, 1, 2, 1);
        system->NiD3DPass_SetStage(2, temporary.ptr);
        AssignStageFromPool(temporary.ptr);
        temporary.ptr->m_pkTexture = DAT_011f9534.m_pObject;
        ConfigureBeamStage(temporary.ptr, 3, 3, 0, 1);
        system->NiD3DPass_SetStage(3, temporary.ptr);
    }
    system->material5c = DAT_011fdef8;
    system->material44 = DAT_011fdbc0;
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(19, 2, 1);
    if (!system->manager30)
        system->manager30 = FUN_00e7f5d0();
    system->manager30->SetNodeValue(20, 2, 1);
    BSBatchPass::vertexEnable[321] = 2176;
    BSBatchPass::pixelEnable[321] = 8;
}

namespace fnv_00bf96b0 {
struct RefObject
{
    virtual void slot0();
    virtual void DeleteThis();
    long m_iObjectReferenceCount;
};
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
struct ShaderRefPointer
{
    RefObject* object;
    __forceinline void operator=(RefObject* value)
    {
        RefObject* old = object;
        if (old != value)
        {
            if (old && InterlockedDecrement(&old->m_iObjectReferenceCount) == 0)
                old->DeleteThis();
            object = value;
            if (value)
                InterlockedIncrement(&value->m_iObjectReferenceCount);
        }
    }
};
struct RenderStateBlock
{
    void SetNodeValue(unsigned int, unsigned int, bool);
};
RenderStateBlock* FUN_00e7f5d0();
struct ShaderStage
{
    unsigned int unk00;
    unsigned int unk04;
    NiTexture* texture;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    int references;
    void NiD3DTextureStage_ReturnStageToPool();
    __forceinline void Release()
    {
        --references;
        if (references == 0)
            NiD3DTextureStage_ReturnStageToPool();
    }
};
struct ShaderStagePointer
{
    ShaderStage* object;
    ShaderStagePointer() : object(0)
    {}
    ~ShaderStagePointer()
    {
        if (object)
            object->Release();
    }
};
void AssignStageFromPool(ShaderStagePointer*);
void ConfigureBeamStage(ShaderStage*, unsigned int, unsigned int, unsigned int, bool);
struct ShaderPass
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int stageCount;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    RenderStateBlock* state;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    ShaderRefPointer pixelShader;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    ShaderRefPointer vertexShader;
    unsigned int unk60;
    int references;
    __forceinline unsigned int Count()
    {
        return stageCount;
    }
    void FUN_00e80190();
    void NiD3DPass_SetVertexShader(RefObject*);
    void NiD3DPass_SetPixelShader(RefObject*);
    void NiD3DPass_SetStage(unsigned int, ShaderStage*);
    __forceinline RenderStateBlock* GetState()
    {
        if (!state)
            state = FUN_00e7f5d0();
        return state;
    }
};
struct ShaderPassPointer
{
    ShaderPass* object;
    ShaderPassPointer() : object(0)
    {}
    ~ShaderPassPointer()
    {
        if (object && --object->references == 0)
            object->FUN_00e80190();
    }
    __forceinline void operator=(ShaderPass* const& value)
    {
        if (object != value)
        {
            if (object && --object->references == 0)
                object->FUN_00e80190();
            object = value;
            if (object)
                ++object->references;
        }
    }
    __forceinline ShaderPass* operator->()
    {
        return object;
    }
};
extern ShaderPass* DAT_011fe560;
extern RefObject* DAT_011fdefc;
extern RefObject* DAT_011fdbc4;
extern ShaderPass* DAT_011fe564;
extern RefObject* DAT_011fdbc8;
extern ShaderPass* DAT_011fe56c;
extern RefObject* DAT_011fdf00;
extern ShaderPass* DAT_011fe570;
extern ShaderPass* DAT_011fe578;
extern RefObject* DAT_011fdf04;
extern RefObject* DAT_011fdbcc;
extern ShaderPass* DAT_011fe57c;
extern RefObject* DAT_011fdbd0;
extern ShaderPass* DAT_011fe584;
extern RefObject* DAT_011fdf08;
extern ShaderPass* DAT_011fe588;
extern ShaderPass* DAT_011fe590;
extern RefObject* DAT_011fdf0c;
extern RefObject* DAT_011fdbd4;
extern ShaderPass* DAT_011fe594;
extern RefObject* DAT_011fdbd8;
extern ShaderPass* DAT_011fe59c;
extern RefObject* DAT_011fdf10;
extern ShaderPass* DAT_011fe5a0;
extern ShaderPass* DAT_011fe5a8;
extern RefObject* DAT_011fdf14;
extern RefObject* DAT_011fdbdc;
extern ShaderPass* DAT_011fe5ac;
extern RefObject* DAT_011fdbe0;
extern ShaderPass* DAT_011fe5b4;
extern RefObject* DAT_011fdf18;
extern ShaderPass* DAT_011fe5b8;
extern ShaderPass* DAT_011fe5c0;
extern RefObject* DAT_011fdf1c;
extern RefObject* DAT_011fdbe4;
extern ShaderPass* DAT_011fe5c4;
extern RefObject* DAT_011fdbe8;
extern ShaderPass* DAT_011fe5cc;
extern RefObject* DAT_011fdf20;
extern ShaderPass* DAT_011fe5d0;
// @fnv 0x00bf96b0
// src: COMMUNITY 0x00bf96b0
// pdb: ShadowLightShader::PresetSpecularPasses_2x | ShadowLightShader_Preset_2x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetSpecularPasses_2x()
{
    ShaderPassPointer pass;
    ShaderStagePointer stage;
    pass = DAT_011fe560;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 3, 0, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdefc;
    pass->pixelShader = DAT_011fdbc4;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[346] = 0x480;
    BSBatchPass::pixelEnable[346] = 0x28;
    pass = DAT_011fe564;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 3, 0, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdefc;
    pass->pixelShader = DAT_011fdbc8;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[347] = 0x480;
    BSBatchPass::pixelEnable[347] = 0x28;
    pass = DAT_011fe56c;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 3, 0, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf00;
    pass->pixelShader = DAT_011fdbc4;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[349] = 0xc80;
    BSBatchPass::pixelEnable[349] = 0x28;
    pass = DAT_011fe570;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 3, 0, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf00;
    pass->pixelShader = DAT_011fdbc8;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[350] = 0xc80;
    BSBatchPass::pixelEnable[350] = 0x28;
    pass = DAT_011fe578;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 3, 0, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf04;
    pass->pixelShader = DAT_011fdbcc;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[352] = 0x4f0;
    BSBatchPass::pixelEnable[352] = 0x28;
    BSBatchPass::vertexDisable[352] = 0x60;
    pass = DAT_011fe57c;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 3, 0, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf04;
    pass->pixelShader = DAT_011fdbd0;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[353] = 0x4f0;
    BSBatchPass::pixelEnable[353] = 0x28;
    BSBatchPass::vertexDisable[352] = 0x60;
    pass = DAT_011fe584;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 3, 0, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf08;
    pass->pixelShader = DAT_011fdbcc;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[355] = 0xcf0;
    BSBatchPass::pixelEnable[355] = 0x28;
    BSBatchPass::vertexDisable[355] = 0x60;
    pass = DAT_011fe588;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 3, 0, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf08;
    pass->pixelShader = DAT_011fdbd0;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[356] = 0xcf0;
    BSBatchPass::pixelEnable[356] = 0x28;
    BSBatchPass::vertexDisable[355] = 0x60;
    pass = DAT_011fe590;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf0c;
    pass->pixelShader = DAT_011fdbd4;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[358] = 0x480;
    BSBatchPass::pixelEnable[358] = 0x28;
    pass = DAT_011fe594;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf0c;
    pass->pixelShader = DAT_011fdbd8;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[359] = 0x480;
    BSBatchPass::pixelEnable[359] = 0x28;
    pass = DAT_011fe59c;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf10;
    pass->pixelShader = DAT_011fdbd4;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[361] = 0xc80;
    BSBatchPass::pixelEnable[361] = 0x28;
    pass = DAT_011fe5a0;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf10;
    pass->pixelShader = DAT_011fdbd8;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[362] = 0xc80;
    BSBatchPass::pixelEnable[362] = 0x28;
    pass = DAT_011fe5a8;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf14;
    pass->pixelShader = DAT_011fdbdc;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[364] = 0x480;
    BSBatchPass::pixelEnable[364] = 0x28;
    pass = DAT_011fe5ac;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf14;
    pass->pixelShader = DAT_011fdbe0;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[365] = 0x480;
    BSBatchPass::pixelEnable[365] = 0x28;
    pass = DAT_011fe5b4;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf18;
    pass->pixelShader = DAT_011fdbdc;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[367] = 0xc80;
    BSBatchPass::pixelEnable[367] = 0x28;
    pass = DAT_011fe5b8;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf18;
    pass->pixelShader = DAT_011fdbe0;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[368] = 0xc80;
    BSBatchPass::pixelEnable[368] = 0x28;
    pass = DAT_011fe5c0;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf1c;
    pass->pixelShader = DAT_011fdbe4;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[370] = 0x480;
    BSBatchPass::pixelEnable[370] = 0x28;
    pass = DAT_011fe5c4;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf1c;
    pass->pixelShader = DAT_011fdbe8;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[371] = 0x480;
    BSBatchPass::pixelEnable[371] = 0x28;
    pass = DAT_011fe5cc;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->vertexShader = DAT_011fdf20;
    pass->pixelShader = DAT_011fdbe4;
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[373] = 0xc80;
    BSBatchPass::pixelEnable[373] = 0x28;
    pass = DAT_011fe5d0;
    if (pass->Count() < 6)
    {
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 0, 1, 2, true);
        pass->NiD3DPass_SetStage(pass->unk14, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 1, 1, 2, true);
        pass->NiD3DPass_SetStage(1, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 2, 1, 2, true);
        pass->NiD3DPass_SetStage(2, stage.object);
        AssignStageFromPool(&stage);
        stage.object->texture = ::DAT_011f9534.m_pObject;
        stage.object->unk0c = 1;
        ConfigureBeamStage(stage.object, 3, 3, 0, true);
        pass->NiD3DPass_SetStage(3, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 4, 1, 2, true);
        pass->NiD3DPass_SetStage(4, stage.object);
        AssignStageFromPool(&stage);
        ConfigureBeamStage(stage.object, 5, 1, 2, true);
        pass->NiD3DPass_SetStage(5, stage.object);
    }
    pass->NiD3DPass_SetVertexShader(DAT_011fdf20);
    pass->NiD3DPass_SetPixelShader(DAT_011fdbe8);
    pass->GetState()->SetNodeValue(19, 2, true);
    pass->GetState()->SetNodeValue(20, 2, true);
    BSBatchPass::vertexEnable[374] = 0xc80;
    BSBatchPass::pixelEnable[374] = 0x28;
}
}  // namespace fnv_00bf96b0

namespace fnv_00be39e0 {
struct StageReturn
{
    int unk00;
    long unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
    int unk2c;
    int unk30;
    int unk34;
    int unk38;
    int unk3c;
    int unk40;
    int unk44;
    int unk48;
    int unk4c;
    int unk50;
    int unk54;
    int unk58;
    int unk5c;
    int refs;
    void __thiscall ReturnToPool();
    __forceinline void IncRefCount()
    {
        ++refs;
    }
    __forceinline void DecRefCount()
    {
        --refs;
        if (refs == 0)
            ReturnToPool();
    }
};
void __cdecl AssignStageFromPool(StageReturn*&);
typedef NiPointer<StageReturn> StagePtr;
int __cdecl ConfigureBeamStage(void* apStage, int aiStageNum, int aiAddressValue, int aiMipFilter, int abAniso);
struct RendObj;
struct StageSub
{
    void __thiscall SetNodeValue(int a, int b, int c);
};
void* __cdecl FUN_00e7f5d0();
struct RendVtbl
{
    void* f0;
    void(__thiscall* release)(RendObj*);
};
typedef long(__stdcall* ImpFn)(volatile long*);
struct RendObj
{
    RendVtbl* vtbl;
    long unk04;
    int unk08;
    int unk0c;
    int unk10;
    void* f14;
    int f18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
    int unk2c;
    StageSub* f30;
    int unk34;
    int unk38;
    int unk3c;
    int unk40;
    RendObj* f44;
    int unk48;
    int unk4c;
    int unk50;
    int unk54;
    int unk58;
    RendObj* f5c;
    int unk60;
    int refs;
    __forceinline void SetPixelShader(RendObj* replacement, ImpFn decrement)
    {
        RendObj* old = f5c;
        if (old != replacement)
        {
            if (old && !decrement(&old->unk04))
                old->vtbl->release(old);
            f5c = replacement;
            if (replacement)
                InterlockedIncrement(&replacement->unk04);
        }
    }
    __forceinline void SetVertexShader(RendObj* replacement, ImpFn decrement)
    {
        RendObj* old = f44;
        if (old != replacement)
        {
            if (old && !decrement(&old->unk04))
                old->vtbl->release(old);
            f44 = replacement;
            if (replacement)
                InterlockedIncrement(&replacement->unk04);
        }
    }
    void FUN_00e80190();
    __forceinline void IncRefCount()
    {
        ++refs;
    }
    __forceinline void DecRefCount()
    {
        if (--refs == 0)
            FUN_00e80190();
    }
    __forceinline unsigned int GetStageCount() const
    {
        return f18;
    }
    __forceinline void SetState(int state, int value, int enabled)
    {
        if (!f30)
            f30 = (StageSub*)FUN_00e7f5d0();
        f30->SetNodeValue(state, value, enabled);
    }
};

struct RendObj2
{
    void __thiscall NiD3DPass_SetStage(void* a, void* b);
    void __thiscall FUN_00e80190();
    void __thiscall NiD3DPass_SetPixelShader(RendObj* pkPixelShader);
    void __thiscall NiD3DPass_SetVertexShader(RendObj* pkVertexShader);
};
typedef NiPointer<RendObj> SPtr;
struct PassObj : RendObj
{
    __forceinline void DecRefCount()
    {
        int& r = refs;
        if (--r == 0)
            FUN_00e80190();
    }
};
typedef NiPointer<PassObj> PassPtr;

extern SPtr DAT_011fe188;
extern SPtr DAT_011fe18c;
extern RendObj* DAT_011fddb0;
extern RendObj* DAT_011fda6c;
extern SPtr DAT_011fe1f4;
extern RendObj* DAT_011fddb8;
extern RendObj* DAT_011fda7c;
extern RendObj* DAT_011fddb4;
extern RendObj* DAT_011fda70;
extern SPtr DAT_011fe1f8;
extern RendObj* DAT_011fddbc;
extern RendObj* DAT_011fda80;
extern SPtr DAT_011fe190;
extern RendObj* DAT_011fda9c;
extern SPtr DAT_011fe194;
extern RendObj* DAT_011fdaac;
extern SPtr DAT_011fe1fc;
extern RendObj* DAT_011fdaa0;
extern SPtr DAT_011fe200;
extern SPtr DAT_011fe198;
extern SPtr DAT_011fe19c;
extern SPtr DAT_011fe1a0;
extern SPtr DAT_011fe1a4;
extern RendObj* DAT_011fdaa4;
extern RendObj* DAT_011fda84;
extern SPtr DAT_011fe204;
extern RendObj* DAT_011fda78;
extern SPtr DAT_011fe208;
extern RendObj* DAT_011fda88;
extern RendObj* DAT_011fda74;
extern RendObj* DAT_011fddc0;
extern SPtr DAT_011fe1bc;
extern SPtr DAT_011fe224;
extern SPtr DAT_011fe228;
extern SPtr DAT_011fe1c4;
extern RendObj* DAT_011fde3c;
extern SPtr DAT_011fe1b4;
extern RendObj* DAT_011fde2c;
extern SPtr DAT_011fe1b8;
extern RendObj* DAT_011fde30;
extern SPtr DAT_011fe21c;
extern RendObj* DAT_011fde34;
extern SPtr DAT_011fe220;
extern RendObj* DAT_011fde38;
extern SPtr DAT_011fe1a8;
extern RendObj* DAT_011fdab4;
extern SPtr DAT_011fe20c;
extern RendObj* DAT_011fddc4;
extern RendObj* DAT_011fda90;
extern SPtr DAT_011fe1ac;
extern RendObj* DAT_011fda94;
extern RendObj* DAT_011fda8c;
extern RendObj* DAT_011fdab0;
extern ImpFn DAT_00fdf1c4_ptr;
extern ImpFn DAT_00fdf1c0_ptr;
extern SPtr DAT_11FE234;
extern RendObj* DAT_11FDE40;
extern RendObj* DAT_11FDA90;
extern SPtr DAT_11FE1C8;
extern RendObj* DAT_11FDE2C;
extern RendObj* DAT_11FDA74;
extern SPtr DAT_11FE1CC;
extern RendObj* DAT_11FDE30;
extern RendObj* DAT_11FDA84;
extern SPtr DAT_11FE22C;
extern RendObj* DAT_11FDE34;
extern RendObj* DAT_11FDA78;
extern SPtr DAT_11FE230;
extern RendObj* DAT_11FDE38;
extern RendObj* DAT_11FDA88;
extern SPtr DAT_11FE1D0;
extern RendObj* DAT_11FDAA4;
extern SPtr DAT_11FE1D4;
extern RendObj* DAT_11FDAB4;
extern SPtr DAT_11FE1D8;
extern RendObj* DAT_11FDE3C;
extern RendObj* DAT_11FDA94;
extern SPtr DAT_11FE238;
extern RendObj* DAT_11FDAA8;
extern SPtr DAT_11FE23C;
extern RendObj* DAT_11FDAB8;
struct FUN_00b78980_shell
{
    void __thiscall ConfigureRenderPasses();
};
// Configures each render pass: builds missing stages, assigns shaders and render objects, sets render states, and writes per-pass constants.
// @fnv 0x00be39e0
// pdb: ShadowLightShader::PresetAmbDiffTexPasses_1x | ShadowLightShader_Preset_1x.obj | debug, object-file gap fill, medium
// pdb locals: sppass, spstage
void __thiscall FUN_00b78980_shell::ConfigureRenderPasses()
{
    SPtr pPass;
    StagePtr aLocal;
    pPass = DAT_011fe188;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ImpFn imp4 = InterlockedDecrement;
    pPass->SetPixelShader(DAT_011fddb0, imp4);
    pPass->SetVertexShader(DAT_011fda6c, imp4);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[100] = 0x80;
    BSBatchPass::pixelEnable[100] = 0xc;
    pPass = DAT_011fe18c;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    RendObj* pNewObj = DAT_011fddb8;
    RendObj* pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda7c;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[101] = 0x80;
    BSBatchPass::pixelEnable[101] = 0xc;
    pPass = DAT_011fe1f4;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb4;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda70;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    int g380 = 0x380;
    BSBatchPass::vertexEnable[127] = g380;
    BSBatchPass::pixelEnable[127] = 0xc;
    BSBatchPass::vertexDisable[127] = 0x300;
    pPass = DAT_011fe1f8;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddbc;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda80;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[128] = g380;
    BSBatchPass::pixelEnable[128] = 0xc;
    BSBatchPass::vertexDisable[128] = 0x300;
    pPass = DAT_011fe190;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb0;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda9c;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[102] = 0x80;
    BSBatchPass::pixelEnable[102] = 0x1c;
    BSBatchPass::pixelDisable[102] = 4;
    pPass = DAT_011fe194;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb8;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fdaac;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[103] = 0x80;
    BSBatchPass::pixelEnable[103] = 0x1c;
    BSBatchPass::pixelDisable[103] = 4;
    pPass = DAT_011fe1fc;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb4;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fdaa0;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[129] = g380;
    BSBatchPass::pixelEnable[129] = 0xc;
    BSBatchPass::vertexDisable[129] = 0x300;
    pPass = DAT_011fe200;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddbc;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fdab0;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[130] = g380;
    BSBatchPass::pixelEnable[130] = 0xc;
    BSBatchPass::vertexDisable[130] = 0x300;
    pPass = DAT_011fe198;
    if (pPass->GetStageCount() < 4)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 3, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddc0;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda8c;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[104] = 0x80;
    BSBatchPass::pixelEnable[104] = 0xc;
    pPass = DAT_011fe19c;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb0;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda74;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[105] = 0x80;
    BSBatchPass::pixelEnable[105] = 0xc;
    pPass = DAT_011fe1a0;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb8;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda84;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[106] = 0x80;
    BSBatchPass::pixelEnable[106] = 0xc;
    pPass = DAT_011fe204;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb4;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda78;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[131] = g380;
    BSBatchPass::pixelEnable[131] = 0xc;
    BSBatchPass::vertexDisable[131] = 0x300;
    pPass = DAT_011fe208;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddbc;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fda88;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[132] = g380;
    BSBatchPass::pixelEnable[132] = 0xc;
    BSBatchPass::vertexDisable[132] = 0x300;
    pPass = DAT_011fe1a4;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb0;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pNewObj = DAT_011fdaa4;
    pOldObj = pPass->f44;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f44 = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[107] = 0x80;
    BSBatchPass::pixelEnable[107] = 0x1c;
    BSBatchPass::pixelDisable[107] = 4;
    pPass = DAT_011fe1a8;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    pNewObj = DAT_011fddb8;
    pOldObj = pPass->f5c;
    if (pOldObj != pNewObj)
    {
        if (pOldObj != 0)
        {
            if (!InterlockedDecrement(&pOldObj->unk04))
                pOldObj->vtbl->release(pOldObj);
        }
        pPass->f5c = pNewObj;
        if (pNewObj != 0)
            InterlockedIncrement(&pNewObj->unk04);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fdab4);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[108] = 0x80;
    BSBatchPass::pixelEnable[108] = 0x1c;
    BSBatchPass::pixelDisable[108] = 4;
    pPass = DAT_011fe20c;
    if (pPass->GetStageCount() < 4)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 3, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fddc4);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fda90);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[133] = g380;
    BSBatchPass::pixelEnable[133] = 0xc;
    BSBatchPass::vertexDisable[133] = 0x300;
    pPass = DAT_011fe1ac;
    if (pPass->GetStageCount() < 4)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 3, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fddc0);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fda94);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[109] = 0x80;
    BSBatchPass::pixelEnable[109] = 0xc;
    {
        BSBatchPass::shadowPasses[110] = nullptr;
        BSBatchPass::shadowPasses[136] = nullptr;
    }
    pPass = DAT_011fe1b4;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fde2c);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fda6c);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[111] = 0x880;
    BSBatchPass::pixelEnable[111] = 0xc;
    pPass = DAT_011fe1b8;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fde30);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fda7c);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[112] = 0x880;
    BSBatchPass::pixelEnable[112] = 0xc;
    pPass = DAT_011fe21c;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fde34);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fda70);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[137] = 0xb80;
    BSBatchPass::pixelEnable[137] = 0xc;
    BSBatchPass::vertexDisable[137] = 0x300;
    pPass = DAT_011fe220;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fde38);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fda80);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[138] = 0xb80;
    BSBatchPass::pixelEnable[138] = 0xc;
    BSBatchPass::vertexDisable[138] = 0x300;
    pPass = DAT_011fe1bc;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fde2c);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fda9c);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[113] = 0x880;
    BSBatchPass::pixelEnable[113] = 0x1c;
    BSBatchPass::pixelDisable[113] = 4;
    pPass = DAT_011fe224;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fde34);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fdaa0);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[139] = 0xb80;
    BSBatchPass::pixelEnable[139] = 0x1c;
    BSBatchPass::vertexDisable[139] = 0x300;
    BSBatchPass::pixelDisable[139] = 0x4;
    pPass = DAT_011fe228;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fde38);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fdab0);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[139] = 0xb80;
    BSBatchPass::pixelEnable[139] = 0x1c;
    BSBatchPass::vertexDisable[139] = 0x300;
    BSBatchPass::pixelDisable[139] = 0x4;
    pPass = DAT_011fe1c4;
    if (pPass->GetStageCount() < 4)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 3, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_011fde3c);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_011fda8c);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[115] = 0x880;
    BSBatchPass::pixelEnable[115] = 0xc;
    pPass = DAT_11FE234;
    if (pPass->GetStageCount() < 4)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 3, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE40);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDA90);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0xf, 0x0, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[143] = 0xb80;
    BSBatchPass::pixelEnable[143] = 0xc;
    BSBatchPass::vertexDisable[143] = 0x300;
    pPass = DAT_11FE1C8;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE2C);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDA74);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[116] = 0x880;
    BSBatchPass::pixelEnable[116] = 0xc;
    pPass = DAT_11FE1CC;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE30);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDA84);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[117] = 0x880;
    BSBatchPass::pixelEnable[117] = 0xc;
    pPass = DAT_11FE22C;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE34);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDA78);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[141] = 0xb80;
    BSBatchPass::pixelEnable[141] = 0xc;
    BSBatchPass::vertexDisable[141] = 0x300;
    pPass = DAT_11FE230;
    if (pPass->GetStageCount() < 2)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE38);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDA88);
    pPass->SetState(0x1b, 0x0, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[142] = 0xb80;
    BSBatchPass::pixelEnable[142] = 0xc;
    BSBatchPass::vertexDisable[142] = 0x300;
    pPass = DAT_11FE1D0;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE2C);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDAA4);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[118] = 0x880;
    BSBatchPass::pixelEnable[118] = 0x1c;
    BSBatchPass::pixelDisable[118] = 4;
    pPass = DAT_11FE1D4;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE30);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDAB4);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[119] = 0x880;
    BSBatchPass::pixelEnable[119] = 0x1c;
    BSBatchPass::pixelDisable[119] = 4;
    pPass = DAT_11FE1D8;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 3, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE3C);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDA94);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[120] = 0x880;
    BSBatchPass::pixelEnable[120] = 0xc;
    BSBatchPass::pixelDisable[120] = 4;
    pPass = DAT_11FE238;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE34);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDAA8);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::vertexEnable[144] = 0xb80;
    BSBatchPass::pixelEnable[144] = 0x1c;
    BSBatchPass::vertexDisable[144] = 0x300;
    BSBatchPass::pixelDisable[144] = 4;
    pPass = DAT_11FE23C;
    if (pPass->GetStageCount() < 3)
    {
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 1, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
        AssignStageFromPool(aLocal.m_pObject);
        ConfigureBeamStage(aLocal.m_pObject, 2, 1, 2, 1);
        ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetStage(pPass->f14, aLocal.m_pObject);
    }
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetVertexShader(DAT_11FDE38);
    ((RendObj2*)pPass.m_pObject)->NiD3DPass_SetPixelShader(DAT_11FDAB8);
    pPass->SetState(0x1b, 0x1, 0x1);
    pPass->SetState(0x13, 0x5, 0x1);
    pPass->SetState(0x14, 0x6, 0x1);
    pPass->SetState(0xf, 0x1, 0x1);
    pPass->SetState(0x7, 0x1, 0x1);
    pPass->SetState(0x17, 0x4, 0x1);
    pPass->SetState(0xe, 0x1, 0x1);
    BSBatchPass::pixelDisable[145] = 4;
    BSBatchPass::vertexEnable[145] = 0xb80;
    BSBatchPass::pixelEnable[145] = 0x1c;
    BSBatchPass::vertexDisable[145] = 0x300;
    {
        BSBatchPass::shadowPasses[121] = nullptr;
        BSBatchPass::shadowPasses[146] = nullptr;
    }
}
}  // namespace fnv_00be39e0

namespace fnv_00c01020 {
struct StageReturn
{
    int m_00;
    int m_04;
    int m_08;
    int m_0c;
    int m_10;
    int m_14;
    int m_18;
    int m_1c;
    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    int m_30;
    int m_34;
    int m_38;
    int m_3c;
    int m_40;
    int m_44;
    int m_48;
    int m_4c;
    int m_50;
    int m_54;
    int m_58;
    int m_5c;
    int m_60;
    void ReturnToPool();
    void Release60()
    {
        if (--m_60 == 0)
            ReturnToPool();
    }
};
void AssignStageFromPool(StageReturn*& sr);
class Sub30
{
  public:
    void SetNodeValue(int a, int b, int c);
};
Sub30* FUN_00e7f5d0();
void ConfigureBeamStage(StageReturn* apStage, int aiStageNum, int aiAddressValue, int aiMipFilter, int abAniso);
class NIPtr
{
  public:
    NiRefObject* m_pObject;
    NIPtr() : m_pObject(0)
    {}
    NIPtr& operator=(NiRefObject* p)
    {
        if (m_pObject != p)
        {
            if (m_pObject != 0)
                m_pObject->DecRefCount();
            m_pObject = p;
            if (m_pObject != 0)
                m_pObject->IncRefCount();
        }
        return *this;
    }
};
class ObjC
{
  public:
    int m_00;
    int m_04;
    int m_08;
    int m_0c;
    int m_10;
    int m_14;
    unsigned int m_18;
    unsigned int GetM18()
    {
        return m_18;
    }
    int m_1c;
    int m_20;
    int m_24;
    int m_28;
    int m_2c;
    Sub30* m_30;
    int m_34;
    int m_38;
    int m_3c;
    int m_40;
    NIPtr m_44;
    int m_48;
    int m_4c;
    int m_50;
    int m_54;
    int m_58;
    NIPtr m_5c;
    int m_60;
    int m_64;
    void FUN_00e80190();
    inline void IncRefCount() { m_64++; }
    inline void DecRefCount() { if (--m_64 == 0) FUN_00e80190(); }
    void NiD3DPass_SetStage(int a, StageReturn* sr);
};
// Exe ObjC ownership uses its reference counter at +0x64.
typedef NiPointer<ObjC> ObjPtr;
class SRPtr
{
  public:
    StageReturn* m_pObject;
    SRPtr() : m_pObject(0)
    {}
    ~SRPtr()
    {
        if (m_pObject)
            m_pObject->Release60();
    }
};

extern ObjC* DAT_011fe780;
extern ObjC* DAT_011fe784;
extern ObjC* DAT_011fe788;
extern ObjC* DAT_011fe78c;
extern ObjC* DAT_011fe790;
extern NiRefObject* DAT_011fdf6c;
extern NiRefObject* DAT_011fdf70;
extern NiRefObject* DAT_011fdf74;
extern NiRefObject* DAT_011fdf78;
extern NiRefObject* DAT_011fdf7c;
extern NiRefObject* DAT_011fdc34;
extern NiRefObject* DAT_011fdc38;
extern NiRefObject* DAT_011fdc3c;

class FUN_00b78980_shell
{
  public:
    void ShadowLightShader_PresetRenderNormalsPasses_2x();
};
// @fnv 0x00c01020
// src: XBOX_RETAIL_PDB 0x00c01020
// pdb: ShadowLightShader::PresetRenderNormalsPasses_2x | ShadowLightShader_Preset_2x.obj | retail, object-file gap fill, high
// pdb locals: sppass, spstage
void FUN_00b78980_shell::ShadowLightShader_PresetRenderNormalsPasses_2x()
{
    ObjPtr pObj;
    SRPtr sr;

    if (pObj.m_pObject != DAT_011fe780)
    {
        if (pObj.m_pObject)
        {
            if (--pObj.m_pObject->m_64 == 0)
                pObj.m_pObject->FUN_00e80190();
        }
        pObj.m_pObject = DAT_011fe780;
        if (pObj.m_pObject)
            pObj.m_pObject->m_64++;
    }
    if (pObj->GetM18() < 1)
    {
        AssignStageFromPool(sr.m_pObject);
        ConfigureBeamStage(sr.m_pObject, 0, 1, 2, 1);
        pObj->NiD3DPass_SetStage(pObj->m_14, sr.m_pObject);
    }
    pObj->m_5c = DAT_011fdf6c;
    pObj->m_44 = DAT_011fdc34;
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(27, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(15, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(7, 1, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(23, 4, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(14, 1, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(168, 15, 1);
    BSBatchPass::vertexEnable[482] = 16384;
    BSBatchPass::pixelEnable[482] = 131072;
    if (pObj.m_pObject != DAT_011fe784)
    {
        if (pObj.m_pObject)
        {
            if (--pObj.m_pObject->m_64 == 0)
                pObj.m_pObject->FUN_00e80190();
        }
        pObj.m_pObject = DAT_011fe784;
        if (pObj.m_pObject)
            pObj.m_pObject->m_64++;
    }
    if (pObj->GetM18() < 1)
    {
        AssignStageFromPool(sr.m_pObject);
        ConfigureBeamStage(sr.m_pObject, 0, 1, 2, 1);
        pObj->NiD3DPass_SetStage(pObj->m_14, sr.m_pObject);
    }
    pObj->m_5c = DAT_011fdf70;
    pObj->m_44 = DAT_011fdc34;
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(27, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(15, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(7, 1, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(23, 4, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(14, 1, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(168, 15, 1);
    BSBatchPass::vertexEnable[483] = 34816;
    BSBatchPass::pixelEnable[483] = 131072;
    if (pObj.m_pObject != DAT_011fe788)
    {
        if (pObj.m_pObject)
        {
            if (--pObj.m_pObject->m_64 == 0)
                pObj.m_pObject->FUN_00e80190();
        }
        pObj.m_pObject = DAT_011fe788;
        if (pObj.m_pObject)
            pObj.m_pObject->m_64++;
    }
    if (pObj->GetM18() < 1)
    {
        AssignStageFromPool(sr.m_pObject);
        ConfigureBeamStage(sr.m_pObject, 0, 1, 2, 1);
        pObj->NiD3DPass_SetStage(pObj->m_14, sr.m_pObject);
    }
    pObj->m_5c = DAT_011fdf74;
    pObj->m_44 = DAT_011fdc38;
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(27, 1, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(19, 5, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(20, 6, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(15, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(7, 1, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(23, 4, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(14, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(168, 15, 1);
    BSBatchPass::vertexEnable[484] = 82944;
    BSBatchPass::pixelEnable[484] = 131072;
    if (pObj.m_pObject != DAT_011fe78c)
    {
        if (pObj.m_pObject)
        {
            if (--pObj.m_pObject->m_64 == 0)
                pObj.m_pObject->FUN_00e80190();
        }
        pObj.m_pObject = DAT_011fe78c;
        if (pObj.m_pObject)
            pObj.m_pObject->m_64++;
    }
    pObj->m_5c = DAT_011fdf78;
    pObj->m_44 = DAT_011fdc3c;
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(27, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(15, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(7, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(14, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(168, 15, 1);
    BSBatchPass::vertexEnable[485] = 0;
    BSBatchPass::pixelEnable[485] = 0;
    if (pObj.m_pObject != DAT_011fe790)
    {
        if (pObj.m_pObject)
        {
            if (--pObj.m_pObject->m_64 == 0)
                pObj.m_pObject->FUN_00e80190();
        }
        pObj.m_pObject = DAT_011fe790;
        if (pObj.m_pObject)
            pObj.m_pObject->m_64++;
    }
    pObj->m_5c = DAT_011fdf7c;
    pObj->m_44 = DAT_011fdc3c;
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(27, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(15, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(7, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(14, 0, 1);
    if (pObj->m_30 == 0)
        pObj->m_30 = FUN_00e7f5d0();
    pObj->m_30->SetNodeValue(168, 15, 1);
    BSBatchPass::vertexEnable[486] = 2048;
    BSBatchPass::pixelEnable[486] = 0;
}
}  // namespace fnv_00c01020

struct P3_bbb890
{
    float x, y, z;
};
struct M_bbb890
{
    float m[4][4];
};
struct Quad119
{
    float x, y, z, w;
    Quad119& operator*=(float f)
    {
        x *= f;
        y *= f;
        z *= f;
        w *= f;
        return *this;
    }
};
struct Light119
{
    unsigned int unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkc;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    unsigned int unk60;
    unsigned int unk64;
    unsigned int unk68;
    unsigned int unk6c;
    unsigned int unk70;
    unsigned int unk74;
    unsigned int unk78;
    unsigned int unk7c;
    unsigned int unk80;
    unsigned int unk84;
    unsigned int unk88;
    unsigned int unk8c;
    unsigned int unk90;
    unsigned int unk94;
    unsigned int unk98;
    unsigned int unk9c;
    unsigned int unka0;
    unsigned int unka4;
    unsigned int unka8;
    unsigned int unkac;
    unsigned int unkb0;
    unsigned int unkb4;
    unsigned int unkb8;
    unsigned int unkbc;
    unsigned int unkc0;
    unsigned int unkc4;
    unsigned int unkc8;
    unsigned int unkcc;
    unsigned int unkd0;
    unsigned int unkd4;
    unsigned int unkd8;
    unsigned int unkdc;
    unsigned int unke0;
    unsigned int unke4;
    unsigned int unke8;
    unsigned int unkec;
    unsigned int unkf0;
    unsigned char kind;
};
struct Property119
{
    unsigned int unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkc;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int flags;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    unsigned int unk60;
    unsigned int unk64;
    unsigned int unk68;
    float time;
    Light119* __thiscall FUN_00b70590(void*&);
};
struct Pass119
{
    unsigned int unk0;
    unsigned short type;
    unsigned short unk6;
    unsigned char unk8;
    unsigned char count;
    unsigned short unka;
    Light119** lights;
};
struct Scale119
{
    unsigned int unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkc;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    float scale;
};
struct Scene119
{
    unsigned int unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkc;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    unsigned int unk60;
    unsigned int unk64;
    unsigned int unk68;
    unsigned int unk6c;
    unsigned int unk70;
    unsigned int unk74;
    unsigned int unk78;
    unsigned int unk7c;
    unsigned int unk80;
    unsigned int unk84;
    unsigned int unk88;
    unsigned int unk8c;
    unsigned int unk90;
    unsigned int unk94;
    unsigned int unk98;
    unsigned int unk9c;
    unsigned int unka0;
    unsigned int unka4;
    unsigned int unka8;
    unsigned int unkac;
    unsigned int unkb0;
    unsigned int unkb4;
    unsigned int unkb8;
    unsigned int unkbc;
    unsigned int unkc0;
    unsigned int unkc4;
    unsigned int unkc8;
    unsigned int unkcc;
    unsigned int unkd0;
    unsigned int unkd4;
    unsigned int unkd8;
    unsigned int unkdc;
    unsigned int unke0;
    unsigned int unke4;
    unsigned int unke8;
    unsigned int unkec;
    unsigned int unkf0;
    unsigned int unkf4;
    unsigned int unkf8;
    unsigned int unkfc;
    unsigned int unk100;
    unsigned int unk104;
    unsigned int unk108;
    unsigned int unk10c;
    unsigned int unk110;
    unsigned int unk114;
    unsigned int unk118;
    unsigned int unk11c;
    unsigned int unk120;
    unsigned int unk124;
    unsigned int unk128;
    unsigned int unk12c;
    unsigned int unk130;
    unsigned int unk134;
    unsigned int unk138;
    unsigned int unk13c;
    unsigned int unk140;
    unsigned int unk144;
    unsigned int unk148;
    unsigned int unk14c;
    unsigned int unk150;
    unsigned int unk154;
    unsigned int unk158;
    unsigned int unk15c;
    unsigned int unk160;
    unsigned int unk164;
    unsigned int unk168;
    unsigned int unk16c;
    unsigned int unk170;
    unsigned int unk174;
    unsigned int unk178;
    unsigned int unk17c;
    unsigned int unk180;
    unsigned int unk184;
    unsigned int unk188;
    unsigned int unk18c;
    unsigned int unk190;
    unsigned int unk194;
    unsigned int unk198;
    unsigned int unk19c;
    unsigned int unk1a0;
    unsigned int unk1a4;
    unsigned int unk1a8;
    unsigned int unk1ac;
    unsigned int unk1b0;
    unsigned int unk1b4;
    unsigned int unk1b8;
    unsigned int unk1bc;
    unsigned int unk1c0;
    unsigned int unk1c4;
    unsigned int unk1c8;
    unsigned int unk1cc;
    unsigned int unk1d0;
    unsigned int unk1d4;
    unsigned int unk1d8;
    unsigned int unk1dc;
    unsigned int unk1e0;
    P3_bbb890 position;
};

extern unsigned int DAT_011f91b8;
extern Scene119* DAT_011f91c8;
extern bool DAT_011f941e;
extern float DAT_011f9184;
extern const float DAT_01016248;
extern Quad119 DAT_011fa170[];
extern float DAT_011fa1f0[];
// 0x00b4f5d0 returns DAT_011f95f0; its +0x154 color is BSShaderAccumulator::kSilhouetteColor.
BSShaderAccumulator* __cdecl BSShaderManager_GetCurrentAccumulator();
void __cdecl UpdateWaterTint(unsigned int, Light119*, float);
P3_bbb890* __stdcall D3DXVec3TransformCoord_00ee6df8(P3_bbb890*, const P3_bbb890*, const M_bbb890*);
P3_bbb890* __stdcall D3DXVec3TransformNormal_00ee6df2(P3_bbb890*, const P3_bbb890*, const M_bbb890*);
P3_bbb890* __stdcall D3DXVec3Normalize_00ee6dec(P3_bbb890*, const P3_bbb890*);
static inline void Scl(P3_bbb890& v, float f)
{
    v.x *= f;
    v.y *= f;
    v.z *= f;
}
static inline Quad119 QMul(const Quad119& v, float f)
{
    Quad119 r = v;
    r *= f;
    return r;
}
// Updates shader light constants for a pass: writes light positions/radii or directions, adjusts diffuse color, and handles the id 0x24b case.
// @fnv 0x00b78a90
// pdb: ShadowLightShader::InitPass | ShadowLightShader.obj | debug, object-file run extension, low
// pdb params: auiCurrentPass
void __stdcall UpdateLightPass(Property119* pProperty, Pass119* pass, M_bbb890 matrix, Scale119* scale, unsigned int id,
                               unsigned int world)
{
    float time = pProperty->time;
    if (DAT_011f91b8 == 15)
    {
        BSShaderAccumulator* renderer = BSShaderManager_GetCurrentAccumulator();
        unsigned int* color = reinterpret_cast<unsigned int*>(const_cast<unsigned char*>(DAT_011FA0C0));
        color[0] = reinterpret_cast<const unsigned int*>(&renderer->kSilhouetteColor)[0];
        color[1] = reinterpret_cast<const unsigned int*>(&renderer->kSilhouetteColor)[1];
        color[2] = reinterpret_cast<const unsigned int*>(&renderer->kSilhouetteColor)[2];
        color[3] = reinterpret_cast<const unsigned int*>(&renderer->kSilhouetteColor)[3];
        return;
    }
    if (ShadowConstantEnabled(BSBatchPass::vertexConstants[6]))
    {
        if (pass->type >= 16 && pass->type <= 19)
            BSBatchPass::vertexConstants[6]->m_uiRegisterCount = 1;
        else
            BSBatchPass::vertexConstants[6]->m_uiRegisterCount = pass->count;
    }
    if (ShadowConstantEnabled(BSBatchPass::pixelConstants[2]))
        BSBatchPass::pixelConstants[2]->m_uiRegisterCount = pass->count;
    if (ShadowConstantEnabled(BSBatchPass::pixelConstants[7]))
        BSBatchPass::pixelConstants[7]->m_uiRegisterCount = pass->count - 1;
    for (unsigned char i = 0; i < pass->count; ++i)
    {
        if (i >= 10)
            break;
        Light119* light = pass->lights[i];
        UpdateWaterTint(i, light, time);
        unsigned int index = i;
        if (pass->type >= 16 && pass->type <= 19)
        {
            reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index] = DAT_011fa170[index];
            reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].w =
                reinterpret_cast<const Quad119*>(DAT_011fa1f0)[index].x;
        }
        else if (light)
        {
            if (light->kind)
            {
                P3_bbb890 position;
                position.x = DAT_011fa170[index].x;
                position.y = DAT_011fa170[index].y;
                position.z = DAT_011fa170[index].z;
                P3_bbb890 sceneOffset = DAT_011f91c8->position;
                position.x = sceneOffset.x + position.x;
                position.y = sceneOffset.y + position.y;
                position.z = sceneOffset.z + position.z;
                P3_bbb890 transformedPos;
                D3DXVec3TransformCoord_00ee6df8(&transformedPos, &position, &matrix);
                float radius = reinterpret_cast<const Quad119*>(DAT_011fa1f0)[index].x;
                if (!world)
                {
                    if (pass->type >= 0x231 && pass->type <= 0x233)
                    {
                        Scl(transformedPos, scale->scale);
                    }
                    else
                        radius /= scale->scale;
                }
                reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].x = transformedPos.x;
                reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].y = transformedPos.y;
                reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].z = transformedPos.z;
                reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].w = radius;
            }
            else
            {
                P3_bbb890 lightDirection;
                lightDirection.x = -reinterpret_cast<const Quad119*>(DAT_011fa1f0)[index].x;
                lightDirection.y = -reinterpret_cast<const Quad119*>(DAT_011fa1f0)[index].y;
                lightDirection.z = -reinterpret_cast<const Quad119*>(DAT_011fa1f0)[index].z;
                P3_bbb890 transformedPos;
                D3DXVec3TransformNormal_00ee6df2(&transformedPos, &lightDirection, &matrix);
                D3DXVec3Normalize_00ee6dec(&lightDirection, &transformedPos);
                reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].x = lightDirection.x;
                reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].y = lightDirection.y;
                reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].z = lightDirection.z;
                reinterpret_cast<Quad119*>(const_cast<float*>(DAT_011fd9a8))[index].w =
                    reinterpret_cast<const Quad119*>(DAT_011fa1f0)[index].w;
            }
        }
    }
    Quad119& diffuseColor = *reinterpret_cast<Quad119*>(const_cast<unsigned char*>(DAT_011FA0D0));
    if (DAT_011f941e && (pProperty->flags & 0x400) > 0 && pass->count > 0 && !pass->lights[0]->kind)
    {
        diffuseColor = QMul(diffuseColor, DAT_011f9184);
    }
    if (id == 0x24b)
    {
        scale = 0;
        if (DAT_011f91b8 != 10)
        {
            Light119* light = pProperty->FUN_00b70590(reinterpret_cast<void*&>(scale));
            if (!light || !light->kind)
                diffuseColor = *reinterpret_cast<const Quad119*>(DAT_011FA0C0);
        }
        else
        {
            Light119* light = pProperty->FUN_00b70590(reinterpret_cast<void*&>(scale));
            if (!light || !light->kind)
            {
                Quad119 color;
                color.x = DAT_01016248;
                color.y = DAT_01016248;
                color.z = DAT_01016248;
                color.w = 1.0f;
                diffuseColor = color;
            }
        }
    }
}

// 0x00b79d70  mov al,[ecx+0x10]; ret
struct C00b79d70
{
    char pad00[0x10];
    unsigned char m10;
    unsigned char NiShader_IsInitialized();
};

// @fnv 0x00b79d70
// src: COMMUNITY 0x00b79d70
unsigned char C00b79d70::NiShader_IsInitialized()
{
    return m10;
}

// 0x00b79d90  mov al,[ecx+0x20]; ret
struct C00b79d90
{
    char pad00[0x20];
    unsigned char m20;
    unsigned char NiD3DShaderInterface_GetIsBestImplementation();
};

// @fnv 0x00b79d90
// src: COMMUNITY 0x00b79d90
unsigned char C00b79d90::NiD3DShaderInterface_GetIsBestImplementation()
{
    return m20;
}

namespace fnv_00bfbf60 {
struct StageReturn
{
    char m_acPad00[0x8];
    NiTexture* texture;
    unsigned int m_uiUnk0c;
    char m_acPad10[0x50];
    unsigned int m_uiRefCount;
    void ReturnToPool();
    void DecRefCount()
    {
        --m_uiRefCount;
        if (m_uiRefCount == 0)
            ReturnToPool();
    }
};
void AssignStageFromPool(StageReturn*& rpkStage);
void ConfigureBeamStage(StageReturn* apStage, unsigned int aiStageNum, unsigned int aiAddressValue, unsigned int aiMipFilter,
                        unsigned int abAniso);

struct StagePtr_bfbf60
{
    StageReturn* m_pObject;
    StagePtr_bfbf60() : m_pObject(0)
    {}
    ~StagePtr_bfbf60()
    {
        if (m_pObject != 0)
            m_pObject->DecRefCount();
    }
};

extern NiD3DVertexShader* DAT_011fdf24;
extern NiD3DVertexShader* DAT_011fdf28;
extern NiD3DVertexShader* DAT_011fdf2c;
extern NiD3DPixelShader* DAT_011fdbec;
extern NiD3DPixelShader* DAT_011fdbf0;
extern NiD3DPixelShader* DAT_011fdbf4;

// For each of four global passes, fills missing stages, assigns shader programs, sets render states and writes per-pass constants.
// @fnv 0x00bfbf60
// src: COMMUNITY 0x00bfbf60
// pdb: ShadowLightShader::PresetEnvMapPasses_2x | ShadowLightShader_Preset_2x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetEnvMapPasses_2x()
{
    NiPointer<NiD3DPass> spRenderPass;
    StagePtr_bfbf60 spStage;

    spRenderPass = BSBatchPass::shadowPasses[584];
    unsigned int uiStageCount = spRenderPass->m_uiStageCount;
    if (uiStageCount < 4)
    {
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 0, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 1, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 2, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 3, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
    }
    spRenderPass->m_spVertexShader = DAT_011fdf24;
    spRenderPass->m_spPixelShader = DAT_011fdbec;
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x1b, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x13, 2, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x14, 2, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xf, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(7, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x17, 3, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xe, 0, true);
    BSBatchPass::vertexEnable[584] = 0x704;
    BSBatchPass::pixelEnable[584] = 0x24;

    spRenderPass = BSBatchPass::shadowPasses[585];
    if (spRenderPass->m_uiStageCount < 4)
    {
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 0, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 1, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 2, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 3, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
    }
    spRenderPass->m_spVertexShader = DAT_011fdf28;
    spRenderPass->m_spPixelShader = DAT_011fdbec;
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x1b, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x13, 2, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x14, 2, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xf, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(7, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x17, 3, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xe, 0, true);
    BSBatchPass::vertexEnable[585] = 0x2f00;
    BSBatchPass::pixelEnable[585] = 0x24;

    spRenderPass = BSBatchPass::shadowPasses[586];
    if (spRenderPass->m_uiStageCount < 4)
    {
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 0, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 1, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 2, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 3, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
    }
    spRenderPass->m_spVertexShader = DAT_011fdf24;
    spRenderPass->m_spPixelShader = DAT_011fdbf0;
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x1b, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x13, 2, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x14, 2, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xf, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(7, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x17, 3, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xe, 0, true);
    BSBatchPass::vertexEnable[586] = 0x704;
    BSBatchPass::pixelEnable[586] = 0x24;

    spRenderPass = BSBatchPass::shadowPasses[587];
    if (spRenderPass->m_uiStageCount < 2)
    {
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 0, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
        AssignStageFromPool(spStage.m_pObject);
        ConfigureBeamStage(spStage.m_pObject, 1, 1, 2, 1);
        spStage.m_pObject->texture = ::DAT_011f9544.m_pObject;
        spStage.m_pObject->m_uiUnk0c = 1;
        spRenderPass->NiD3DPass_SetStage(spRenderPass->m_uiCurrentStage, reinterpret_cast<::BeamStage*>(spStage.m_pObject));
    }
    spRenderPass->m_spVertexShader = DAT_011fdf2c;
    spRenderPass->m_spPixelShader = DAT_011fdbf4;
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x1b, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x13, 2, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x14, 2, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xf, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(7, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x17, 3, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xe, 0, true);
    BSBatchPass::vertexEnable[587] = 0x40704;
    BSBatchPass::pixelEnable[587] = 0x2c;
}
}  // namespace fnv_00bfbf60

namespace fnv_00c01c20 {
class FNVConfigMap
{
  public:
    void SetNodeValue(unsigned int id, unsigned int value, unsigned int enabled);
};
FNVConfigMap* __cdecl FUN_00e7f5d0();
struct FNVConfigObject
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    FNVConfigMap* m_pConfig;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    NiPointer<NiD3DShaderConstantMap> m_spAlpha;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    NiPointer<NiD3DShaderConstantMap> m_spBeta;
    unsigned int unk60;
    unsigned int m_uiReferences;
    void FUN_00e80190();
    void IncRefCount()
    {
        ++m_uiReferences;
    }
    void DecRefCount()
    {
        if (--m_uiReferences == 0)
            FUN_00e80190();
    }
};
extern NiPointer<FNVConfigObject> DAT_011fe7a0;
extern NiPointer<FNVConfigObject> DAT_011fe7a4;
extern NiD3DShaderConstantMap* DAT_011fdf8c;
extern NiD3DShaderConstantMap* DAT_011fdf90;
extern NiD3DShaderConstantMap* DAT_011fdc44;
extern const float DAT_01200458;

// Assigns shader constant maps and config values to two FNVConfigObject instances and sets four global constants.
// @fnv 0x00c01c20
// src: XBOX_RETAIL_PDB 0x00c01c20
// pdb: ShadowLightShader::PresetVelocityPasses_2x | ShadowLightShader_Preset_2x.obj | retail, object-file gap fill, high
// pdb locals: sppass, spstage
void __cdecl ShadowLightShader_PresetVelocityPasses_2x()
{
    NiPointer<FNVConfigObject> p;
    NiPointer<FNVConfigObject> unused;
    p = DAT_011fe7a0;
    p->m_spBeta = DAT_011fdf8c;
    p->m_spAlpha = DAT_011fdc44;
    if (!p->m_pConfig)
        p->m_pConfig = FUN_00e7f5d0();
    p->m_pConfig->SetNodeValue(27, 0, 1);
    if (!p->m_pConfig)
        p->m_pConfig = FUN_00e7f5d0();
    p->m_pConfig->SetNodeValue(15, 0, 1);
    if (!p->m_pConfig)
        p->m_pConfig = FUN_00e7f5d0();
    p->m_pConfig->SetNodeValue(7, 1, 1);
    if (!p->m_pConfig)
        p->m_pConfig = FUN_00e7f5d0();
    p->m_pConfig->SetNodeValue(23, 4, 1);
    if (!p->m_pConfig)
        p->m_pConfig = FUN_00e7f5d0();
    p->m_pConfig->SetNodeValue(14, 1, 1);
    union FNVBits
    {
        float f;
        unsigned int u;
    } floatBits;
    floatBits.f = DAT_01200458;
    if (!p->m_pConfig)
        p->m_pConfig = FUN_00e7f5d0();
    p->m_pConfig->SetNodeValue(195, floatBits.u, 1);
    if (!p->m_pConfig)
        p->m_pConfig = FUN_00e7f5d0();
    p->m_pConfig->SetNodeValue(22, 1, 1);
    BSBatchPass::vertexEnable[490] = 0x384000;
    BSBatchPass::pixelEnable[490] = 0;
    p = DAT_011fe7a4;
    {
        p->m_spBeta = DAT_011fdf90;
        p->m_spAlpha = DAT_011fdc44;
        if (!p->m_pConfig)
            p->m_pConfig = FUN_00e7f5d0();
        p->m_pConfig->SetNodeValue(27, 0, 1);
        if (!p->m_pConfig)
            p->m_pConfig = FUN_00e7f5d0();
        p->m_pConfig->SetNodeValue(15, 0, 1);
        if (!p->m_pConfig)
            p->m_pConfig = FUN_00e7f5d0();
        p->m_pConfig->SetNodeValue(7, 1, 1);
        if (!p->m_pConfig)
            p->m_pConfig = FUN_00e7f5d0();
        p->m_pConfig->SetNodeValue(23, 4, 1);
        if (!p->m_pConfig)
            p->m_pConfig = FUN_00e7f5d0();
        p->m_pConfig->SetNodeValue(14, 1, 1);
        union FNVBits
        {
            float f;
            unsigned int u;
        } floatBits;
        floatBits.f = DAT_01200458;
        if (!p->m_pConfig)
            p->m_pConfig = FUN_00e7f5d0();
        p->m_pConfig->SetNodeValue(195, floatBits.u, 1);
        if (!p->m_pConfig)
            p->m_pConfig = FUN_00e7f5d0();
        p->m_pConfig->SetNodeValue(22, 1, 1);
    }
    BSBatchPass::vertexEnable[491] = 0x389800;
    BSBatchPass::pixelEnable[491] = 0;
}
}  // namespace fnv_00c01c20

namespace fnv_00c01f60 {





class StageReturn
{
  public:
    int unk00;
    void ReturnToPool();
};

class DummyStage
{
  public:
    StageReturn* m_pObject;
    DummyStage() : m_pObject(0)
    {}
    __forceinline ~DummyStage()
    {
        if (m_pObject)
        {
            m_pObject->ReturnToPool();
        }
    }
};


extern NiD3DVertexShader* DAT_011fdfac;
extern NiD3DVertexShader* DAT_011fdfb0;
extern NiD3DVertexShader* DAT_011fdfb4;

extern NiD3DPixelShader* DAT_011fdc64;
extern NiD3DPixelShader* DAT_011fdc68;



// @fnv 0x00c01f60
// src: COMMUNITY 0x00c01f60
// pdb: ShadowLightShader::PresetLocalMapPasses_2x | ShadowLightShader_Preset_2x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void ShadowLightShader_PresetLocalMapPasses_2x()
{
    NiPointer<NiD3DPass> spRenderPass;
    DummyStage spStage;

    spRenderPass = BSBatchPass::shadowPasses[492];
    spRenderPass->m_spVertexShader = DAT_011fdfac;
    spRenderPass->m_spPixelShader = DAT_011fdc64;
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x1b, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xf, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(7, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x17, 4, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[492] = 0x4000;
    BSBatchPass::pixelEnable[492] = 0;

    spRenderPass = BSBatchPass::shadowPasses[493];
    spRenderPass->m_spVertexShader = DAT_011fdfb0;
    spRenderPass->m_spPixelShader = DAT_011fdc64;
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x1b, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xf, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(7, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x17, 4, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[493] = 0x8800;
    BSBatchPass::pixelEnable[493] = 0;

    spRenderPass = BSBatchPass::shadowPasses[494];
    spRenderPass->m_spVertexShader = DAT_011fdfb4;
    spRenderPass->m_spPixelShader = DAT_011fdc68;
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x1b, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xf, 0, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(7, 1, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0x17, 8, true);
    spRenderPass->GetRenderStateGroup()->SetRenderState(0xe, 1, true);
    BSBatchPass::vertexEnable[494] = 0;
    BSBatchPass::pixelEnable[494] = 0;
}
}  // namespace fnv_00c01f60

struct LightManager
{
    void NiDX9Renderer_CalculateBoneMatrices(void* geometry, int transform, int flag0, int pass, int enabled);
};
extern LightManager* DAT_011f9508;
extern "C" const char DAT_010A1CAC[];

struct ShaderVirtualObject
{
    void** vtable;
};
typedef void*(__thiscall* FindConstantFn)(void*, const char*, void*, unsigned short, int, void*);
typedef void(__thiscall* ApplyConstantFn)(void*, void*);
typedef void(__thiscall* ApplyConstantDataFn)(void*, void*, void*, unsigned short, int, void*);

struct ShaderAdapter : ShadowLightShader
{
    int ApplyShaderConstants(int a1, void* geometry, void* constantData, int a4, int a5, int a6, int transform, int a8);
};

// Applies shader constants to a geometry pass using fog or second shader constant maps when specific layout and object conditions are met.
// @fnv 0x00b7a2c0
// pdb: ShadowLightShader::SetupBoneMatrices | ShadowLightShader.obj | retail, object-file run extension, low
// pdb note: debug build links it to ShadowLightShader::RecomputeProjectedShadowMatrix
// pdb params: apGeometry, apSkin, apPartition, apBuffData, apState, apEffects, aWorld, aWorldBound
// pdb locals: pfBoneMatrices
int ShaderAdapter::ApplyShaderConstants(int a1, void* geometry, void* constantData, int a4, int a5, int a6,
                                        int transform, int a8)
{
    const auto& boneMatrices = BSBatchPass::vertexConstants[10];
    if ((constantData && *reinterpret_cast<int*>(layoutPadding38) == 0 && boneMatrices.m_pObject &&
         ShadowConstantEnabled(boneMatrices)) ||
        m_spSecondShaderConstantMap.m_pObject == spTexEffectVConstantMap.m_pObject)
    {
        DAT_011f9508->NiDX9Renderer_CalculateBoneMatrices(geometry, transform, 0, 3, 1);
        void* geometryData = *reinterpret_cast<void**>(reinterpret_cast<char*>(geometry) + 0x28);
        if (m_spSecondShaderConstantMap.m_pObject == spTexEffectVConstantMap.m_pObject)
        {
            auto* pass = reinterpret_cast<ShaderVirtualObject*>(::DAT_0126f74c->m_spVertexShader.m_pObject);
            ShaderVirtualObject* map = reinterpret_cast<ShaderVirtualObject*>(spTexEffectVConstantMap.m_pObject);
            void** applySlot = pass->vtable + 30;
            void* result = reinterpret_cast<FindConstantFn>(reinterpret_cast<void* volatile*>(map->vtable)[28])(
                map, DAT_010A1CAC, geometryData,
                *reinterpret_cast<unsigned short*>(reinterpret_cast<char*>(constantData) + 0x20), 3,
                *reinterpret_cast<void**>(reinterpret_cast<char*>(constantData) + 4));
            reinterpret_cast<ApplyConstantFn>(*applySlot)(pass, result);
        }
        else
        {
            auto* pass = reinterpret_cast<ShaderVirtualObject*>(::DAT_0126f74c->m_spVertexShader.m_pObject);
            reinterpret_cast<ApplyConstantDataFn>(pass->vtable[30])(
                pass, boneMatrices.m_pObject, geometryData,
                *reinterpret_cast<unsigned short*>(reinterpret_cast<char*>(constantData) + 0x20), 3,
                *reinterpret_cast<void**>(reinterpret_cast<char*>(constantData) + 4));
        }
    }
    return 0;
}

namespace fnv_00beac70 {
struct StageReturn : public NiMemObject
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    int unk4C;
    int unk50;
    int unk54;
    int unk58;
    int unk5C;
    int m_uiRefCount;
    void ReturnToPool();
    void DecRefCount()
    {
        if (--m_uiRefCount == 0)
        {
            ReturnToPool();
        }
    }
};

class StageReturnHolder
{
  public:
    StageReturn* m_pObject;
    StageReturnHolder() : m_pObject(0)
    {}
    ~StageReturnHolder()
    {
        if (m_pObject)
        {
            m_pObject->DecRefCount();
        }
    }
};

class PassSubObject
{
  public:
    void SetNodeValue(unsigned int a, unsigned int b, unsigned int c);
};

class Pass : public NiMemObject
{
  public:
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    void* unk14;
    unsigned int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    PassSubObject* unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    NiPointer<NiD3DShaderConstantMap> unk44;
    int unk48;
    int unk4C;
    int unk50;
    int unk54;
    int unk58;
    NiPointer<NiD3DShaderConstantMap> unk5c;
    int unk60;
    unsigned int m_uiRefCount;

    void NiD3DPass_SetStage(void* a, StageReturn* b);
    void Release();
};

class PassPointer
{
  public:
    Pass* m_pObject;
    PassPointer() : m_pObject(0)
    {}
    ~PassPointer()
    {
        if (m_pObject)
        {
            if (--m_pObject->m_uiRefCount == 0)
            {
                m_pObject->Release();
            }
        }
    }
    PassPointer& operator=(const PassPointer& other)
    {
        if (m_pObject != other.m_pObject)
        {
            if (m_pObject)
            {
                if (--m_pObject->m_uiRefCount == 0)
                {
                    m_pObject->Release();
                }
            }
            m_pObject = other.m_pObject;
            if (m_pObject)
            {
                ++m_pObject->m_uiRefCount;
            }
        }
        return *this;
    }
    operator Pass*() const
    {
        return m_pObject;
    }
    Pass* operator->() const
    {
        return m_pObject;
    }
};

extern PassPointer DAT_011fe930;
extern PassPointer DAT_011fe934;
extern NiD3DShaderConstantMap* DAT_011fde00;
extern NiD3DShaderConstantMap* DAT_011fde58;
extern NiD3DShaderConstantMap* DAT_011fdb00;

extern void AssignStageFromPool(StageReturn*&);
extern int ConfigureBeamStage(void*, int, int, int, int);
extern PassSubObject* FUN_00e7f5d0();

// Configures two beam render passes by assigning stages, setting shader constant maps, and updating sub-object node values.
// @fnv 0x00beac70
// pdb: ShadowLightShader::PresetTextureEffectPasses_1x | ShadowLightShader_Preset_1x.obj | debug, object-file gap fill, medium
// pdb locals: sppass, spstage
void ConfigureBeamPasses()
{
    PassPointer spRenderPass;
    StageReturnHolder stageReturn;

    spRenderPass = DAT_011fe930;

    unsigned int type = spRenderPass->unk18;
    if (type < 2)
    {
        AssignStageFromPool(stageReturn.m_pObject);
        ConfigureBeamStage(stageReturn.m_pObject, 0, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->unk14, stageReturn.m_pObject);
        AssignStageFromPool(stageReturn.m_pObject);
        ConfigureBeamStage(stageReturn.m_pObject, 1, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->unk14, stageReturn.m_pObject);
    }

    spRenderPass->unk5c = DAT_011fde00;
    spRenderPass->unk44 = DAT_011fdb00;

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0x1b, 1, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0x13, 5, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0x14, 6, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0xf, 0, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(7, 1, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0x17, 3, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0xe, 0, 1);

    BSBatchPass::vertexEnable[590] = 0;
    BSBatchPass::pixelEnable[590] = 0;

    spRenderPass = DAT_011fe934;

    if (spRenderPass->unk18 < 2)
    {
        AssignStageFromPool(stageReturn.m_pObject);
        ConfigureBeamStage(stageReturn.m_pObject, 0, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->unk14, stageReturn.m_pObject);
        AssignStageFromPool(stageReturn.m_pObject);
        ConfigureBeamStage(stageReturn.m_pObject, 1, 1, 2, 1);
        spRenderPass->NiD3DPass_SetStage(spRenderPass->unk14, stageReturn.m_pObject);
    }

    spRenderPass->unk5c = DAT_011fde58;
    spRenderPass->unk44 = DAT_011fdb00;

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0x1b, 1, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0x13, 5, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0x14, 6, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0xf, 0, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(7, 1, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0x17, 3, 1);

    if (!spRenderPass->unk30)
    {
        spRenderPass->unk30 = FUN_00e7f5d0();
    }
    spRenderPass->unk30->SetNodeValue(0xe, 0, 1);

    BSBatchPass::vertexEnable[591] = 0;
    BSBatchPass::pixelEnable[591] = 0;
}
}  // namespace fnv_00beac70

namespace fnv_00bfc860 {
extern unsigned char DAT_011ad80c;
extern NiD3DPixelShader* DAT_011fdbf8;
extern NiD3DPixelShader* DAT_011fdbfc;
extern NiD3DPixelShader* DAT_011fdc00;
extern NiD3DPixelShader* DAT_011fdc0c;
extern NiD3DPixelShader* DAT_011fdc48;
extern NiD3DPixelShader* DAT_011fdc4c;
extern NiD3DPixelShader* DAT_011fdc50;
extern NiD3DPixelShader* DAT_011fdc54;
extern NiD3DPixelShader* DAT_011fdc58;
extern NiD3DPixelShader* DAT_011fdc5c;
extern NiD3DPixelShader* DAT_011fdc60;
extern NiD3DPixelShader* DAT_011fdc78;
extern NiD3DPixelShader* DAT_011fdc7c;
extern NiD3DPixelShader* DAT_011fdc80;
extern NiD3DPixelShader* DAT_011fdc84;
extern NiD3DPixelShader* DAT_011fdc88;
extern NiD3DPixelShader* DAT_011fdc8c;
extern NiD3DPixelShader* DAT_011fdc90;
extern NiD3DPixelShader* DAT_011fdc94;
extern NiD3DPixelShader* DAT_011fdc98;
extern NiD3DPixelShader* DAT_011fdc9c;
extern NiD3DPixelShader* DAT_011fdca0;
extern NiD3DPixelShader* DAT_011fdca4;
extern NiD3DPixelShader* DAT_011fdca8;
extern NiD3DPixelShader* DAT_011fdcac;
extern NiD3DPixelShader* DAT_011fdcb0;
extern NiD3DPixelShader* DAT_011fdcb4;
extern NiD3DPixelShader* DAT_011fdcb8;
extern NiD3DPixelShader* DAT_011fdcbc;
extern NiD3DPixelShader* DAT_011fdcc0;
extern NiD3DPixelShader* DAT_011fdcc4;
extern NiD3DPixelShader* DAT_011fdcc8;
extern NiD3DPixelShader* DAT_011fdccc;
extern NiD3DPixelShader* DAT_011fdcd0;
extern NiD3DPixelShader* DAT_011fdcd4;
extern NiD3DPixelShader* DAT_011fdcd8;
extern NiD3DPixelShader* DAT_011fdcdc;
extern NiD3DPixelShader* DAT_011fdce0;
extern NiD3DPixelShader* DAT_011fdce4;
extern NiD3DPixelShader* DAT_011fdce8;
extern NiD3DPixelShader* DAT_011fdcec;
extern NiD3DPixelShader* DAT_011fdcf0;
extern NiD3DPixelShader* DAT_011fdcf4;
extern NiD3DPixelShader* DAT_011fdcf8;
extern NiD3DPixelShader* DAT_011fdcfc;
extern NiD3DPixelShader* DAT_011fdd00;
extern NiD3DPixelShader* DAT_011fdd04;
extern NiD3DPixelShader* DAT_011fdd08;
extern NiD3DPixelShader* DAT_011fdd0c;
extern NiD3DPixelShader* DAT_011fdd10;
extern NiD3DPixelShader* DAT_011fdd14;
extern NiD3DPixelShader* DAT_011fdd18;
extern NiD3DPixelShader* DAT_011fdd1c;
extern NiD3DPixelShader* DAT_011fdd20;
extern NiD3DPixelShader* DAT_011fdd24;
extern NiD3DPixelShader* DAT_011fdd28;
extern NiD3DPixelShader* DAT_011fdd2c;
extern NiD3DPixelShader* DAT_011fdd30;
extern NiD3DPixelShader* DAT_011fdd34;
extern NiD3DPixelShader* DAT_011fdd38;
extern NiD3DPixelShader* DAT_011fdd3c;
extern NiD3DPixelShader* DAT_011fdd40;
extern NiD3DPixelShader* DAT_011fdd44;
extern NiD3DPixelShader* DAT_011fdd48;
extern NiD3DPixelShader* DAT_011fdd4c;
extern NiD3DPixelShader* DAT_011fdd50;
extern NiD3DPixelShader* DAT_011fdd54;
extern NiD3DPixelShader* DAT_011fdd58;
extern NiD3DVertexShader* DAT_011fdf30;
extern NiD3DVertexShader* DAT_011fdf34;
extern NiD3DVertexShader* DAT_011fdf38;
extern NiD3DVertexShader* DAT_011fdf44;
extern NiD3DVertexShader* DAT_011fdf94;
extern NiD3DVertexShader* DAT_011fdf98;
extern NiD3DVertexShader* DAT_011fdf9c;
extern NiD3DVertexShader* DAT_011fdfa0;
extern NiD3DVertexShader* DAT_011fdfa4;
extern NiD3DVertexShader* DAT_011fdfa8;
extern NiD3DVertexShader* DAT_011fdfec;
extern NiD3DVertexShader* DAT_011fdff0;
// Ensures stage counts, configures beam stages and render states on many pass objects, and assigns global values.
// @fnv 0x00bfc860
// src: XBOX_RETAIL_PDB 0x00bfc860
// pdb: ShadowLightShader::PresetLandscape_2x | ShadowLightShader_Preset_2x.obj | retail, object-file gap fill, high
// pdb locals: sppass, spstage, i
void ShadowLightShader_PresetLandscape_2x()
{
    NiPointer<NiD3DPass> system;
    NiPointer<StageReturn> temporary;
    system = BSBatchPass::shadowPasses[147];
    if (system->GetStageCount() < 2)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
    }
    system->SetVertexShader(DAT_011fdf94);
    system->SetPixelShader(DAT_011fdc48);
    system->SetRenderState(27, 0, true);
    system->SetRenderState(15, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 1, true);
    BSBatchPass::vertexEnable[147] = 128;
    BSBatchPass::pixelEnable[147] = 12;
    BSBatchPass::vertexDisable[147] = 128;
    BSBatchPass::pixelDisable[147] = 4;
    system = BSBatchPass::shadowPasses[498];
    if (system->GetStageCount() < 2)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
    }
    system->SetVertexShader(DAT_011fdf98);
    system->SetPixelShader(DAT_011fdc4c);
    system->SetRenderState(27, 1, true);
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 6, true);
    system->SetRenderState(15, 1, true);
    system->SetRenderState(25, 5, true);
    system->SetRenderState(24, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::vertexEnable[498] = 128;
    BSBatchPass::pixelEnable[498] = 12;
    BSBatchPass::vertexDisable[498] = 128;
    BSBatchPass::pixelDisable[498] = 4;
    system = BSBatchPass::shadowPasses[560];
    if (system->GetStageCount() < 2)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        temporary->ApplyPairToState(0);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        temporary->ApplyPairToState(0);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 2, 1, 2, 1);
        NiTexture* source = DAT_011ad80c ? DAT_011f953c.m_pObject : DAT_011f9540.m_pObject;
        temporary->m_pkTexture = source;
        temporary->m_uiTextureFormat = 1;
        temporary->ApplyPairToState(3);
        system->AppendStage(temporary.m_pObject);
    }
    system->SetVertexShader(DAT_011fdf9c);
    system->SetPixelShader(DAT_011fdc50);
    system->SetRenderState(27, 1, true);
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 6, true);
    system->SetRenderState(15, 1, true);
    system->SetRenderState(25, 5, true);
    system->SetRenderState(24, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::vertexEnable[560] = 4195200;
    BSBatchPass::pixelEnable[560] = 12;
    BSBatchPass::vertexDisable[560] = 128;
    BSBatchPass::pixelDisable[560] = 772;
    system = BSBatchPass::shadowPasses[497];
    if (system->GetStageCount() < 2)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
    }
    system->SetVertexShader(DAT_011fdfa0);
    system->SetPixelShader(DAT_011fdc54);
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 2, true);
    system->SetRenderState(15, 1, true);
    system->SetRenderState(25, 5, true);
    system->SetRenderState(24, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::vertexEnable[497] = 0;
    BSBatchPass::pixelEnable[497] = 8;
    system = BSBatchPass::shadowPasses[500];
    if (system->GetStageCount() < 2)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
    }
    system->SetVertexShader(DAT_011fdfa0);
    system->SetPixelShader(DAT_011fdc58);
    system->SetRenderState(27, 1, true);
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 2, true);
    system->SetRenderState(15, 1, true);
    system->SetRenderState(25, 5, true);
    system->SetRenderState(24, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::vertexEnable[500] = 0;
    BSBatchPass::pixelEnable[500] = 8;
    system = BSBatchPass::shadowPasses[495];
    if (system->GetStageCount() < 2)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
    }
    system->SetVertexShader(DAT_011fdfa4);
    system->SetPixelShader(DAT_011fdc5c);
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 2, true);
    system->SetRenderState(15, 1, true);
    system->SetRenderState(25, 5, true);
    system->SetRenderState(24, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::vertexEnable[495] = 128;
    BSBatchPass::pixelEnable[495] = 8;
    BSBatchPass::pixelDisable[495] = 0;
    system = BSBatchPass::shadowPasses[501];
    if (system->GetStageCount() < 2)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
    }
    system->SetVertexShader(DAT_011fdfa8);
    system->SetPixelShader(DAT_011fdc60);
    system->SetRenderState(27, 1, true);
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 2, true);
    system->SetRenderState(15, 1, true);
    system->SetRenderState(25, 5, true);
    system->SetRenderState(24, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::vertexEnable[501] = 128;
    BSBatchPass::pixelEnable[501] = 28;
    BSBatchPass::pixelDisable[501] = 0;
    system = BSBatchPass::shadowPasses[148];
    if (system->GetStageCount() < 4)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 2, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 3, 3, 0, 1);
        system->AppendStage(temporary.m_pObject);
    }
    system->SetVertexShader(DAT_011fdf30);
    system->SetPixelShader(DAT_011fdbf8);
    system->SetRenderState(27, 0, true);
    system->SetRenderState(15, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 1, true);
    BSBatchPass::vertexEnable[148] = 240;
    BSBatchPass::pixelEnable[148] = 12;
    BSBatchPass::vertexDisable[148] = 224;
    BSBatchPass::pixelDisable[148] = 4;
    system = BSBatchPass::shadowPasses[503];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdc78);
    BSBatchPass::vertexEnable[503] = 768;
    BSBatchPass::pixelEnable[503] = 172;
    BSBatchPass::vertexDisable[503] = 768;
    BSBatchPass::pixelDisable[503] = 132;
    system = BSBatchPass::shadowPasses[505];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdc80);
    BSBatchPass::vertexEnable[505] = 768;
    BSBatchPass::pixelEnable[505] = 172;
    BSBatchPass::vertexDisable[505] = 768;
    BSBatchPass::pixelDisable[505] = 132;
    system = BSBatchPass::shadowPasses[504];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdc7c);
    BSBatchPass::vertexEnable[504] = 880;
    BSBatchPass::pixelEnable[504] = 172;
    BSBatchPass::vertexDisable[504] = 864;
    BSBatchPass::pixelDisable[504] = 132;
    system = BSBatchPass::shadowPasses[506];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdc84);
    BSBatchPass::vertexEnable[506] = 880;
    BSBatchPass::pixelEnable[506] = 172;
    BSBatchPass::vertexDisable[506] = 864;
    BSBatchPass::pixelDisable[506] = 132;
    system = BSBatchPass::shadowPasses[507];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdc88);
    BSBatchPass::vertexEnable[507] = 768;
    BSBatchPass::pixelEnable[507] = 4012;
    BSBatchPass::vertexDisable[507] = 768;
    BSBatchPass::pixelDisable[507] = 132;
    system = BSBatchPass::shadowPasses[509];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdc90);
    BSBatchPass::vertexEnable[509] = 768;
    BSBatchPass::pixelEnable[509] = 4012;
    BSBatchPass::vertexDisable[509] = 768;
    BSBatchPass::pixelDisable[509] = 132;
    system = BSBatchPass::shadowPasses[508];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdc8c);
    BSBatchPass::vertexEnable[508] = 880;
    BSBatchPass::pixelEnable[508] = 1964;
    BSBatchPass::vertexDisable[508] = 864;
    BSBatchPass::pixelDisable[508] = 132;
    system = BSBatchPass::shadowPasses[510];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdc94);
    BSBatchPass::vertexEnable[510] = 880;
    BSBatchPass::pixelEnable[510] = 1964;
    BSBatchPass::vertexDisable[510] = 864;
    BSBatchPass::pixelDisable[510] = 132;
    system = BSBatchPass::shadowPasses[511];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdc98);
    BSBatchPass::vertexEnable[511] = 768;
    BSBatchPass::pixelEnable[511] = 172;
    BSBatchPass::vertexDisable[511] = 768;
    BSBatchPass::pixelDisable[511] = 132;
    system = BSBatchPass::shadowPasses[513];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdca0);
    BSBatchPass::vertexEnable[513] = 768;
    BSBatchPass::pixelEnable[513] = 172;
    BSBatchPass::vertexDisable[513] = 768;
    BSBatchPass::pixelDisable[513] = 132;
    system = BSBatchPass::shadowPasses[512];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdc9c);
    BSBatchPass::vertexEnable[512] = 880;
    BSBatchPass::pixelEnable[512] = 172;
    BSBatchPass::vertexDisable[512] = 864;
    BSBatchPass::pixelDisable[512] = 132;
    system = BSBatchPass::shadowPasses[514];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdca4);
    BSBatchPass::vertexEnable[514] = 880;
    BSBatchPass::pixelEnable[514] = 172;
    BSBatchPass::vertexDisable[514] = 864;
    BSBatchPass::pixelDisable[514] = 132;
    system = BSBatchPass::shadowPasses[515];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdca8);
    BSBatchPass::vertexEnable[515] = 768;
    BSBatchPass::pixelEnable[515] = 4012;
    BSBatchPass::vertexDisable[515] = 768;
    BSBatchPass::pixelDisable[515] = 132;
    system = BSBatchPass::shadowPasses[517];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdcb0);
    BSBatchPass::vertexEnable[517] = 768;
    BSBatchPass::pixelEnable[517] = 4012;
    BSBatchPass::vertexDisable[517] = 768;
    BSBatchPass::pixelDisable[517] = 132;
    system = BSBatchPass::shadowPasses[516];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdcac);
    BSBatchPass::vertexEnable[516] = 880;
    BSBatchPass::pixelEnable[516] = 1964;
    BSBatchPass::vertexDisable[516] = 864;
    BSBatchPass::pixelDisable[516] = 132;
    system = BSBatchPass::shadowPasses[518];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdcb4);
    BSBatchPass::vertexEnable[518] = 880;
    BSBatchPass::pixelEnable[518] = 1964;
    BSBatchPass::vertexDisable[518] = 864;
    BSBatchPass::pixelDisable[518] = 132;
    system = BSBatchPass::shadowPasses[519];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdcb8);
    BSBatchPass::vertexEnable[519] = 768;
    BSBatchPass::pixelEnable[519] = 172;
    BSBatchPass::vertexDisable[519] = 768;
    BSBatchPass::pixelDisable[519] = 132;
    system = BSBatchPass::shadowPasses[521];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdcc0);
    BSBatchPass::vertexEnable[521] = 768;
    BSBatchPass::pixelEnable[521] = 172;
    BSBatchPass::vertexDisable[521] = 768;
    BSBatchPass::pixelDisable[521] = 132;
    system = BSBatchPass::shadowPasses[520];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdcbc);
    BSBatchPass::vertexEnable[520] = 880;
    BSBatchPass::pixelEnable[520] = 172;
    BSBatchPass::vertexDisable[520] = 864;
    BSBatchPass::pixelDisable[520] = 132;
    system = BSBatchPass::shadowPasses[522];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdcc4);
    BSBatchPass::vertexEnable[522] = 880;
    BSBatchPass::pixelEnable[522] = 172;
    BSBatchPass::vertexDisable[522] = 864;
    BSBatchPass::pixelDisable[522] = 132;
    system = BSBatchPass::shadowPasses[523];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdcc8);
    BSBatchPass::vertexEnable[523] = 768;
    BSBatchPass::pixelEnable[523] = 4012;
    BSBatchPass::vertexDisable[523] = 768;
    BSBatchPass::pixelDisable[523] = 132;
    system = BSBatchPass::shadowPasses[525];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdcd0);
    BSBatchPass::vertexEnable[525] = 768;
    BSBatchPass::pixelEnable[525] = 4012;
    BSBatchPass::vertexDisable[525] = 768;
    BSBatchPass::pixelDisable[525] = 132;
    system = BSBatchPass::shadowPasses[524];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdccc);
    BSBatchPass::vertexEnable[524] = 880;
    BSBatchPass::pixelEnable[524] = 1964;
    BSBatchPass::vertexDisable[524] = 864;
    BSBatchPass::pixelDisable[524] = 132;
    system = BSBatchPass::shadowPasses[526];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    system->SetPixelShader(DAT_011fdcd4);
    BSBatchPass::vertexEnable[526] = 880;
    BSBatchPass::pixelEnable[526] = 1964;
    BSBatchPass::vertexDisable[526] = 864;
    BSBatchPass::pixelDisable[526] = 132;
    system = BSBatchPass::shadowPasses[527];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdcd8);
    BSBatchPass::vertexEnable[527] = 768;
    BSBatchPass::pixelEnable[527] = 172;
    BSBatchPass::vertexDisable[527] = 768;
    BSBatchPass::pixelDisable[527] = 132;
    system = BSBatchPass::shadowPasses[529];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdfec);
    system->SetPixelShader(DAT_011fdce0);
    BSBatchPass::vertexEnable[529] = 768;
    BSBatchPass::pixelEnable[529] = 172;
    BSBatchPass::vertexDisable[529] = 768;
    BSBatchPass::pixelDisable[529] = 132;
    system = BSBatchPass::shadowPasses[528];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->SetVertexShader(DAT_011fdff0);
    // These shader setters remain calls, as in the original pass initialization.
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdcdc));
    BSBatchPass::vertexEnable[528] = 880;
    BSBatchPass::pixelEnable[528] = 172;
    BSBatchPass::vertexDisable[528] = 864;
    BSBatchPass::pixelDisable[528] = 132;
    system = BSBatchPass::shadowPasses[530];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdce4));
    BSBatchPass::vertexEnable[530] = 880;
    BSBatchPass::pixelEnable[530] = 172;
    BSBatchPass::vertexDisable[530] = 864;
    BSBatchPass::pixelDisable[530] = 132;
    system = BSBatchPass::shadowPasses[531];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdce8));
    BSBatchPass::vertexEnable[531] = 768;
    BSBatchPass::pixelEnable[531] = 4012;
    BSBatchPass::vertexDisable[531] = 768;
    BSBatchPass::pixelDisable[531] = 132;
    system = BSBatchPass::shadowPasses[533];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdcf0));
    BSBatchPass::vertexEnable[533] = 768;
    BSBatchPass::pixelEnable[533] = 4012;
    BSBatchPass::vertexDisable[533] = 768;
    BSBatchPass::pixelDisable[533] = 132;
    system = BSBatchPass::shadowPasses[532];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdcec));
    BSBatchPass::vertexEnable[532] = 880;
    BSBatchPass::pixelEnable[532] = 1964;
    BSBatchPass::vertexDisable[532] = 864;
    BSBatchPass::pixelDisable[532] = 132;
    system = BSBatchPass::shadowPasses[534];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdcf4));
    BSBatchPass::vertexEnable[534] = 880;
    BSBatchPass::pixelEnable[534] = 1964;
    BSBatchPass::vertexDisable[534] = 864;
    BSBatchPass::pixelDisable[534] = 132;
    system = BSBatchPass::shadowPasses[535];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdcf8));
    BSBatchPass::vertexEnable[535] = 768;
    BSBatchPass::pixelEnable[535] = 172;
    BSBatchPass::vertexDisable[535] = 768;
    BSBatchPass::pixelDisable[535] = 132;
    system = BSBatchPass::shadowPasses[537];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd00));
    BSBatchPass::vertexEnable[537] = 768;
    BSBatchPass::pixelEnable[537] = 172;
    BSBatchPass::vertexDisable[537] = 768;
    BSBatchPass::pixelDisable[537] = 132;
    system = BSBatchPass::shadowPasses[536];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdcfc));
    BSBatchPass::vertexEnable[536] = 880;
    BSBatchPass::pixelEnable[536] = 172;
    BSBatchPass::vertexDisable[536] = 864;
    BSBatchPass::pixelDisable[536] = 132;
    system = BSBatchPass::shadowPasses[538];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd04));
    BSBatchPass::vertexEnable[538] = 880;
    BSBatchPass::pixelEnable[538] = 172;
    BSBatchPass::vertexDisable[538] = 864;
    BSBatchPass::pixelDisable[538] = 132;
    system = BSBatchPass::shadowPasses[539];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd08));
    BSBatchPass::vertexEnable[539] = 768;
    BSBatchPass::pixelEnable[539] = 4012;
    BSBatchPass::vertexDisable[539] = 768;
    BSBatchPass::pixelDisable[539] = 132;
    system = BSBatchPass::shadowPasses[541];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd10));
    BSBatchPass::vertexEnable[541] = 768;
    BSBatchPass::pixelEnable[541] = 4012;
    BSBatchPass::vertexDisable[541] = 768;
    BSBatchPass::pixelDisable[541] = 132;
    system = BSBatchPass::shadowPasses[540];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd0c));
    BSBatchPass::vertexEnable[540] = 880;
    BSBatchPass::pixelEnable[540] = 1964;
    BSBatchPass::vertexDisable[540] = 864;
    BSBatchPass::pixelDisable[540] = 132;
    system = BSBatchPass::shadowPasses[542];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd14));
    BSBatchPass::vertexEnable[542] = 880;
    BSBatchPass::pixelEnable[542] = 1964;
    BSBatchPass::vertexDisable[542] = 864;
    BSBatchPass::pixelDisable[542] = 132;
    system = BSBatchPass::shadowPasses[543];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd18));
    BSBatchPass::vertexEnable[543] = 768;
    BSBatchPass::pixelEnable[543] = 172;
    BSBatchPass::vertexDisable[543] = 768;
    BSBatchPass::pixelDisable[543] = 132;
    system = BSBatchPass::shadowPasses[545];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd20));
    BSBatchPass::vertexEnable[545] = 768;
    BSBatchPass::pixelEnable[545] = 172;
    BSBatchPass::vertexDisable[545] = 768;
    BSBatchPass::pixelDisable[545] = 132;
    system = BSBatchPass::shadowPasses[544];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd1c));
    BSBatchPass::vertexEnable[544] = 880;
    BSBatchPass::pixelEnable[544] = 172;
    BSBatchPass::vertexDisable[544] = 864;
    BSBatchPass::pixelDisable[544] = 132;
    system = BSBatchPass::shadowPasses[546];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd24));
    BSBatchPass::vertexEnable[546] = 880;
    BSBatchPass::pixelEnable[546] = 172;
    BSBatchPass::vertexDisable[546] = 864;
    BSBatchPass::pixelDisable[546] = 132;
    system = BSBatchPass::shadowPasses[547];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd28));
    BSBatchPass::vertexEnable[547] = 768;
    BSBatchPass::pixelEnable[547] = 4012;
    BSBatchPass::vertexDisable[547] = 768;
    BSBatchPass::pixelDisable[547] = 132;
    system = BSBatchPass::shadowPasses[549];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd30));
    BSBatchPass::vertexEnable[549] = 768;
    BSBatchPass::pixelEnable[549] = 4012;
    BSBatchPass::vertexDisable[549] = 768;
    BSBatchPass::pixelDisable[549] = 132;
    system = BSBatchPass::shadowPasses[548];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd2c));
    BSBatchPass::vertexEnable[548] = 880;
    BSBatchPass::pixelEnable[548] = 1964;
    BSBatchPass::vertexDisable[548] = 864;
    BSBatchPass::pixelDisable[548] = 132;
    system = BSBatchPass::shadowPasses[548];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd34));
    BSBatchPass::vertexEnable[550] = 880;
    BSBatchPass::pixelEnable[550] = 1964;
    BSBatchPass::vertexDisable[550] = 864;
    BSBatchPass::pixelDisable[550] = 132;
    system = BSBatchPass::shadowPasses[551];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd38));
    BSBatchPass::vertexEnable[551] = 768;
    BSBatchPass::pixelEnable[551] = 172;
    BSBatchPass::vertexDisable[551] = 768;
    BSBatchPass::pixelDisable[551] = 132;
    system = BSBatchPass::shadowPasses[553];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd40));
    BSBatchPass::vertexEnable[553] = 768;
    BSBatchPass::pixelEnable[553] = 172;
    BSBatchPass::vertexDisable[553] = 768;
    BSBatchPass::pixelDisable[553] = 132;
    system = BSBatchPass::shadowPasses[552];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd3c));
    BSBatchPass::vertexEnable[552] = 880;
    BSBatchPass::pixelEnable[552] = 172;
    BSBatchPass::vertexDisable[552] = 864;
    BSBatchPass::pixelDisable[552] = 132;
    system = BSBatchPass::shadowPasses[554];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd44));
    BSBatchPass::vertexEnable[554] = 880;
    BSBatchPass::pixelEnable[554] = 172;
    BSBatchPass::vertexDisable[554] = 864;
    BSBatchPass::pixelDisable[554] = 132;
    system = BSBatchPass::shadowPasses[555];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd48));
    BSBatchPass::vertexEnable[555] = 768;
    BSBatchPass::pixelEnable[555] = 4012;
    BSBatchPass::vertexDisable[555] = 768;
    BSBatchPass::pixelDisable[555] = 132;
    system = BSBatchPass::shadowPasses[557];
    if (system->GetStageCount() < 14)
    {
        for (int stage = 0; stage < 14; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd50));
    BSBatchPass::vertexEnable[557] = 768;
    BSBatchPass::pixelEnable[557] = 4012;
    BSBatchPass::vertexDisable[557] = 768;
    BSBatchPass::pixelDisable[557] = 132;
    system = BSBatchPass::shadowPasses[556];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd4c));
    BSBatchPass::vertexEnable[556] = 880;
    BSBatchPass::pixelEnable[556] = 1964;
    BSBatchPass::vertexDisable[556] = 864;
    BSBatchPass::pixelDisable[556] = 132;
    system = BSBatchPass::shadowPasses[558];
    if (system->GetStageCount() < 16)
    {
        for (int stage = 0; stage < 16; ++stage)
        {
            AssignStageFromPool(temporary.m_pObject);
            ConfigureBeamStage(temporary, stage, 1, 2, 1);
            system->AppendStage(temporary.m_pObject);
        }
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdff0));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd54));
    BSBatchPass::vertexEnable[558] = 880;
    BSBatchPass::pixelEnable[558] = 1964;
    BSBatchPass::vertexDisable[558] = 864;
    BSBatchPass::pixelDisable[558] = 132;
    system = BSBatchPass::shadowPasses[559];
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdfec));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdd58));
    system->SetRenderState(27, 0, true);
    system->SetRenderState(15, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 1, true);
    BSBatchPass::vertexEnable[559] = 768;
    BSBatchPass::pixelEnable[559] = 4;
    BSBatchPass::vertexDisable[559] = 768;
    BSBatchPass::pixelDisable[559] = 4;
    system = BSBatchPass::shadowPasses[499];
    if (system->GetStageCount() < 4)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 2, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 3, 3, 0, 1);
        system->AppendStage(temporary.m_pObject);
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdf34));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdbfc));
    system->SetRenderState(27, 1, true);
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 6, true);
    system->SetRenderState(15, 1, true);
    system->SetRenderState(25, 5, true);
    system->SetRenderState(24, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::vertexEnable[499] = 240;
    BSBatchPass::pixelEnable[499] = 12;
    BSBatchPass::vertexDisable[499] = 224;
    BSBatchPass::pixelDisable[499] = 4;
    system = BSBatchPass::shadowPasses[496];
    if (system->GetStageCount() < 3)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 2, 3, 0, 1);
        temporary->m_pkTexture = DAT_011f9534.m_pObject;
        temporary->m_uiTextureFormat = 1;
        system->AppendStage(temporary.m_pObject);
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdf38));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdc00));
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 2, true);
    system->SetRenderState(15, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::pixelEnable[496] = 12;
    BSBatchPass::vertexEnable[496] = 128;
    BSBatchPass::pixelDisable[496] = 4;
    system = BSBatchPass::shadowPasses[502];
    if (system->GetStageCount() < 3)
    {
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 0, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 1, 1, 2, 1);
        system->AppendStage(temporary.m_pObject);
        AssignStageFromPool(temporary.m_pObject);
        ConfigureBeamStage(temporary, 2, 3, 0, 1);
        temporary->m_pkTexture = DAT_011f9534.m_pObject;
        temporary->m_uiTextureFormat = 1;
        system->AppendStage(temporary.m_pObject);
    }
    system->NiD3DPass_SetVertexShader(reinterpret_cast<NiD3DPixelShader*>(DAT_011fdf44));
    system->NiD3DPass_SetPixelShader(reinterpret_cast<NiD3DVertexShader*>(DAT_011fdc0c));
    system->SetRenderState(27, 1, true);
    system->SetRenderState(19, 5, true);
    system->SetRenderState(20, 2, true);
    system->SetRenderState(15, 1, true);
    system->SetRenderState(25, 5, true);
    system->SetRenderState(24, 0, true);
    system->SetRenderState(7, 1, true);
    system->SetRenderState(23, 4, true);
    system->SetRenderState(14, 0, true);
    BSBatchPass::vertexEnable[502] = 128;
    BSBatchPass::pixelEnable[502] = 28;
    BSBatchPass::pixelDisable[502] = 0;
}
}  // namespace fnv_00bfc860

class ObjectArray : public NiTObjectArray<NiPointer<NiRefObject> >
{
  public:
    void NiTObjectArray_NiPointer_NiShaderConstantMapEntry_RemoveAll();
};

// Clears each active pointer entry, then sets the array's size and ESize fields to zero.
// @fnv 0x00b799c0
// src: COMMUNITY 0x00b799c0
void ObjectArray::NiTObjectArray_NiPointer_NiShaderConstantMapEntry_RemoveAll()
{
    for (unsigned short i = 0; i < m_usSize; i++)
    {
        m_pBase[i] = NiPointer<NiRefObject>();
    }
    m_usSize = 0;
    m_usESize = 0;
}

namespace fnv_00b79de0 {
struct FUN_00be0f10
{
    int unk04, unk08, unk0c, unk10, unk14, unk18, unk1c, unk20, unk24;
    NiPointer<NiRefObject> resource28;
    int unk2c, unk30, unk34, unk38, unk3c, unk40, unk44, unk48;
    int unk4c, unk50, unk54, unk58, unk5c, unk60, unk64;
    virtual ~FUN_00be0f10();
};
extern void* DAT_010af2f8;
struct FUN_00b79de0 : FUN_00be0f10
{
    int mode;
    NiPointer<NiRefObject> resource6c, resource70, resource74, resource78;
    NiPointer<NiRefObject> resource7c, resource80, resource84, resource88;
    ~FUN_00b79de0();
};
// Destructor that zeroes global NiPointer arrays and member resource pointers.
// @fnv 0x00b79de0
// pdb: ShadowLightShader::~ShadowLightShader | ShadowLightShader.obj | retail, object-file run extension, low
// pdb locals: i
FUN_00b79de0::~FUN_00b79de0()
{
    BSBatchPass::ClearShadowPrograms();
    BSBatchPass::ClearShadowPasses();
    BSBatchPass::ClearShadowConstants();
    resource28 = 0;
    resource6c = 0;
    resource70 = 0;
    resource74 = 0;
    resource78 = 0;
    resource80 = 0;
    resource7c = 0;
    resource88 = 0;
    resource84 = 0;
}
}  // namespace fnv_00b79de0

namespace ShaderBias {
struct RefObject
{
    virtual void slot0();
    virtual void DeleteThis();
    long m_iObjectReferenceCount;
};
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
struct ShaderRefPointer
{
    RefObject* object;
    __forceinline void operator=(RefObject* value)
    {
        RefObject* old = object;
        if (old != value)
        {
            if (old && InterlockedDecrement(&old->m_iObjectReferenceCount) == 0)
                old->DeleteThis();
            object = value;
            if (value)
                InterlockedIncrement(&value->m_iObjectReferenceCount);
        }
    }
};
struct RenderStateBlock
{
    void SetNodeValue(unsigned int, unsigned int, bool);
};
RenderStateBlock* FUN_00e7f5d0();
struct ShaderStage
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int texture;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5c;
    int references;
    void NiD3DTextureStage_ReturnStageToPool();
    __forceinline void Release()
    {
        --references;
        if (references == 0)
            NiD3DTextureStage_ReturnStageToPool();
    }
};
struct ShaderStagePointer
{
    ShaderStage* object;
    ShaderStagePointer() : object(0)
    {}
    ~ShaderStagePointer()
    {
        if (object)
            object->Release();
    }
};
void AssignStageFromPool(ShaderStagePointer*);
void ConfigureBeamStage(ShaderStage*, unsigned int, unsigned int, unsigned int, bool);
struct ShaderPass
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int stageCount;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    RenderStateBlock* state;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    ShaderRefPointer pixelShader;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    ShaderRefPointer vertexShader;
    unsigned int unk60;
    int references;
    __forceinline unsigned int Count()
    {
        return stageCount;
    }
    void FUN_00e80190();
    void NiD3DPass_SetStage(unsigned int, ShaderStage*);
    __forceinline RenderStateBlock* const& GetState()
    {
        if (!state)
            state = FUN_00e7f5d0();
        return state;
    }
};
struct ShaderPassPointer
{
    ShaderPass* object;
    ShaderPassPointer() : object(0)
    {}
    ~ShaderPassPointer()
    {
        if (object && --object->references == 0)
            object->FUN_00e80190();
    }
    __forceinline void operator=(ShaderPass* const& value)
    {
        if (object != value)
        {
            if (object && --object->references == 0)
                object->FUN_00e80190();
            object = value;
            if (object)
                ++object->references;
        }
    }
    __forceinline ShaderPass* operator->()
    {
        return object;
    }
};
extern float DAT_01200458;
extern RefObject* DAT_011fdc40;
extern ShaderPass* DAT_011fe794;
extern RefObject* DAT_011fdf80;
extern ShaderPass* DAT_011fe798;
extern RefObject* DAT_011fdf84;
extern ShaderPass* DAT_011fe79c;
extern RefObject* DAT_011fdf88;
// Returns the 32-bit value read from the address of the float parameter as an unsigned integer.
// @fnv 0x00c017c0
// pdb: ShadowLightShader::PresetDepthPasses_2x | ShadowLightShader_Preset_2x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
inline unsigned int FloatBits(float value)
{
    return *(unsigned int*)&value;
}
// src: COMMUNITY 0x00c017c0
void ShadowLightShader_PresetDepthPasses_2x()
{
    ShaderPassPointer pass;
    ShaderStagePointer stage;
    pass = DAT_011fe794;
    pass->vertexShader = DAT_011fdf80;
    pass->pixelShader = DAT_011fdc40;
    pass->GetState()->SetNodeValue(27, 0, 1);
    pass->GetState()->SetNodeValue(15, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(23, 4, 1);
    pass->GetState()->SetNodeValue(14, 1, 1);
    pass->GetState()->SetNodeValue(195, FloatBits(DAT_01200458), 1);
    BSBatchPass::vertexEnable[487] = 540672;
    BSBatchPass::pixelEnable[487] = 0;
    pass = DAT_011fe798;
    pass->vertexShader = DAT_011fdf84;
    pass->pixelShader = DAT_011fdc40;
    pass->GetState()->SetNodeValue(27, 0, 1);
    pass->GetState()->SetNodeValue(15, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(23, 4, 1);
    pass->GetState()->SetNodeValue(14, 1, 1);
    pass->GetState()->SetNodeValue(195, FloatBits(DAT_01200458), 1);
    BSBatchPass::vertexEnable[488] = 559104;
    BSBatchPass::pixelEnable[488] = 0;
    pass = DAT_011fe79c;
    pass->vertexShader = DAT_011fdf88;
    pass->pixelShader = DAT_011fdc40;
    pass->GetState()->SetNodeValue(27, 0, 1);
    pass->GetState()->SetNodeValue(15, 0, 1);
    pass->GetState()->SetNodeValue(7, 1, 1);
    pass->GetState()->SetNodeValue(23, 4, 1);
    pass->GetState()->SetNodeValue(14, 1, 1);
    pass->GetState()->SetNodeValue(195, FloatBits(DAT_01200458), 1);
    BSBatchPass::vertexEnable[489] = 540672;
    BSBatchPass::pixelEnable[489] = 0;
}
}

extern float shaderToneA, shaderToneB;

struct ShaderCompiler : BSShader
{
    void ShadowLightShader_LoadPixelShaders();
};

// Literal paths and macro text used only by the pixel program descriptors.
// Each matches the corresponding PC string referenced from 0x00b74210.
static constexpr char shader_lighting_2x_p_ADTS_p_hlsl[] = "lighting\\2x\\p\\ADTS.p.hlsl";
static constexpr char shader_OPT[] = "OPT";
static constexpr char shader_empty[] = "";
static constexpr char shader_LOD[] = "LOD";
static constexpr char shader_lighting_2x_p_landlod_p_hlsl[] = "lighting\\2x\\p\\landlod.p.hlsl";
static constexpr char shader_MODELSPACENORM[] = "MODELSPACENORM";
static constexpr char shader_LODLANDCLIP[] = "LODLANDCLIP";
static constexpr char shader_LODLANDNOISE[] = "LODLANDNOISE";
static constexpr char shader_SI[] = "SI";
static constexpr char shader_PROJ_SHADOW[] = "PROJ_SHADOW";
static constexpr char shader_STBB[] = "STBB";
static constexpr char shader_HAIR[] = "HAIR";
static constexpr char shader_LIGHTS[] = "LIGHTS";
static constexpr char shader_2[] = "2";
static constexpr char shader_SPECULAR[] = "SPECULAR";
static constexpr char shader_lighting_2x_p_ADTS10_p_hlsl[] = "lighting\\2x\\p\\ADTS10.p.hlsl";
static constexpr char shader_9[] = "9";
static constexpr char shader_4[] = "4";
static constexpr char shader_lighting_2x_p_AD_p_hlsl[] = "lighting\\2x\\p\\AD.p.hlsl";
static constexpr char shader_3[] = "3";
static constexpr char shader_lighting_2x_p_DiffusePt_p_hlsl[] = "lighting\\2x\\p\\DiffusePt.p.hlsl";
static constexpr char shader_lighting_2x_p_Specular_p_hlsl[] = "lighting\\2x\\p\\Specular.p.hlsl";
static constexpr char shader_POINT[] = "POINT";
static constexpr char shader_NUM_PT_LIGHTS[] = "NUM_PT_LIGHTS";
static constexpr char shader_lighting_2x_p_EnvMap_p_hlsl[] = "lighting\\2x\\p\\EnvMap.p.hlsl";
static constexpr char shader_WINDOW[] = "WINDOW";
static constexpr char shader_EYE[] = "EYE";
static constexpr char shader_lighting_2x_p_land_p_hlsl[] = "lighting\\2x\\p\\land.p.hlsl";
static constexpr char shader_LANDALPHA[] = "LANDALPHA";
static constexpr char shader_lighting_2x_p_landlighting_p_hlsl[] = "lighting\\2x\\p\\landlighting.p.hlsl";
static constexpr char shader_DIFF[] = "DIFF";
static constexpr char shader_PTLIGHT[] = "PTLIGHT";
static constexpr char shader_lighting_2x_p_depthmap_p_hlsl[] = "lighting\\2x\\p\\depthmap.p.hlsl";
static constexpr char shader_DEPTHMAP[] = "DEPTHMAP";
static constexpr char shader_SHADOWMODE[] = "SHADOWMODE";
static constexpr char shader_ALPHATEST[] = "ALPHATEST";
static constexpr char shader_SKIN[] = "SKIN";
static constexpr char shader_WATERDEPTH[] = "WATERDEPTH";
static constexpr char shader_lighting_2x_p_renderNormals_p_hlsl[] = "lighting\\2x\\p\\renderNormals.p.hlsl";
static constexpr char shader_FIRE[] = "FIRE";
static constexpr char shader_CLEAR[] = "CLEAR";
static constexpr char shader_lighting_2x_p_renderDepth_p_hlsl[] = "lighting\\2x\\p\\renderDepth.p.hlsl";
static constexpr char shader_lighting_2x_p_renderVelocity_p_hlsl[] = "lighting\\2x\\p\\renderVelocity.p.hlsl";
static constexpr char shader_LANDLO[] = "LANDLO";
static constexpr char shader_FOG[] = "FOG";
static constexpr char shader_lighting_2x_p_localMap_p_hlsl[] = "lighting\\2x\\p\\localMap.p.hlsl";
static constexpr char shader_lighting_1x_p_texEffect_p_hlsl[] = "lighting\\1x\\p\\texEffect.p.hlsl";
static constexpr char shader_HQ[] = "HQ";
static constexpr char shader_lighting_2x_p_WaterFog_p_hlsl[] = "lighting\\2x\\p\\WaterFog.p.hlsl";
static constexpr char shader_ALPHATESTING[] = "ALPHATESTING";
static constexpr char shader_lighting_2x_p_LandO_p_hlsl[] = "lighting\\2x\\p\\LandO.p.hlsl";
static constexpr char shader_TEXCOUNT[] = "TEXCOUNT";
static constexpr char shader_1[] = "1";
static constexpr char shader_HIGHQUAL[] = "HIGHQUAL";
static constexpr char shader_IGNORE_NORMALS[] = "IGNORE_NORMALS";
static constexpr char shader_PTLIGHTS[] = "PTLIGHTS";
static constexpr char shader_5[] = "5";
static constexpr char shader_6[] = "6";
static constexpr char shader_7[] = "7";
static constexpr char shader_lighting_2x_p_Lando_p_hlsl[] = "lighting\\2x\\p\\Lando.p.hlsl";
static constexpr char shader_SILHOUETTE[] = "SILHOUETTE";
static constexpr char shader_lighting_1x_p_base_p_hlsl[] = "lighting\\1x\\p\\base.p.hlsl";
static constexpr char shader_FOGANDAMBIENT[] = "FOGANDAMBIENT";
static constexpr char shader_lighting_2x_p_adts_p_hlsl[] = "lighting\\2x\\p\\adts.p.hlsl";
static constexpr char shader_0[] = "0";
static constexpr char shader_lighting_2x_p_SimpleShadow_p_hlsl[] = "lighting\\2x\\p\\SimpleShadow.p.hlsl";
static constexpr char shader_SHADOWMAP[] = "SHADOWMAP";
static constexpr char shader_DEPTHBIAS[] = "DEPTHBIAS";
static constexpr char shader_0_1[] = "-0.1";
static constexpr char shader_SAMPLE[] = "SAMPLE";
static constexpr char shader_PASSES[] = "PASSES";
static constexpr char shader_SRT_EYE[] = "SRT_EYE";
static constexpr char shader_SRT_HEIGHT[] = "SRT_HEIGHT";
static constexpr char shader_lighting_1x_p_diffusePt_p_hlsl[] = "lighting\\1x\\p\\diffusePt.p.hlsl";
static constexpr char shader_lighting_1x_p_diffuseDir_p_hlsl[] = "lighting\\1x\\p\\diffuseDir.p.hlsl";
static constexpr char shader_TEX[] = "TEX";
static constexpr char shader_VC[] = "VC";
static constexpr char shader_FACEGENBLEND[] = "FACEGENBLEND";
static constexpr char shader_lighting_1x_p_specularPt_p_hlsl[] = "lighting\\1x\\p\\specularPt.p.hlsl";
static constexpr char shader_SPECMULT[] = "SPECMULT";
static constexpr char shader_lighting_1x_p_specularDir_p_hlsl[] = "lighting\\1x\\p\\specularDir.p.hlsl";
static constexpr char shader_lighting_1x_p_ambDiffDirTexture_p_hlsl[] = "lighting\\1x\\p\\ambDiffDirTexture.p.hlsl";
static constexpr char shader_ALPHA[] = "ALPHA";
static constexpr char shader_lighting_1x_p_ambDiffDirAndPt_p_hlsl[] = "lighting\\1x\\p\\ambDiffDirAndPt.p.hlsl";
static constexpr char shader_lighting_1x_p_envmap_p_hlsl[] = "lighting\\1x\\p\\envmap.p.hlsl";
static constexpr char shader_lighting_1x_p_vertDir_p_hlsl[] = "lighting\\1x\\p\\vertDir.p.hlsl";
static constexpr char shader_lighting_1x_p_vertDirAndPt_p_hlsl[] = "lighting\\1x\\p\\vertDirAndPt.p.hlsl";
static constexpr char shader_lighting_1x_p_SI_p_hlsl[] = "lighting\\1x\\p\\SI.p.hlsl";
static constexpr char shader_AMBIENT[] = "AMBIENT";
static constexpr char shader_EMMITMULT[] = "EMMITMULT";
static constexpr char shader_SIBLOCK[] = "SIBLOCK";
static constexpr char shader_lighting_1x_p_land_p_hlsl[] = "lighting\\1x\\p\\land.p.hlsl";
static constexpr char shader_CONSTALPHA[] = "CONSTALPHA";

// Builds shader definition tables, resolves source paths, and calls Compile with index-based .pso filenames for selected entries.
// @fnv 0x00b74210
// src: COMMUNITY 0x00b74210
// pdb: ShadowLightShader::LoadPixelShaders | ShadowLightShader.obj | retail, upstream name already matches, high
// pdb locals: emitMult, ptempFName, specMult, elevel, pps2Filename, pcacheFName, i, pps1Shader, pc5, cpShadowMode, pc2, shadowbiasX
void ShaderCompiler::ShadowLightShader_LoadPixelShaders()

{

    char toneA[349];
    char toneB[349];

    _gcvt(shaderToneA, 12, toneA);

    _gcvt(shaderToneB, 12, toneB);

    const char* shaderModel1Defs[48][19] = {

        {shader_lighting_1x_p_base_p_hlsl, 0},

        {shader_lighting_1x_p_diffusePt_p_hlsl, 0},

        {shader_lighting_1x_p_diffuseDir_p_hlsl, 0},

        {shader_lighting_1x_p_base_p_hlsl, shader_TEX, shader_empty, 0},

        {shader_lighting_1x_p_base_p_hlsl, shader_TEX, shader_empty, shader_VC, shader_empty, 0},

        {shader_lighting_1x_p_base_p_hlsl, shader_TEX, shader_empty, shader_FACEGENBLEND, shader_empty, 0},

        {shader_lighting_1x_p_base_p_hlsl, shader_TEX, shader_empty, shader_HAIR, shader_empty, 0},

        {shader_lighting_1x_p_specularPt_p_hlsl, shader_SPECMULT, toneA, 0},

        {shader_lighting_1x_p_specularDir_p_hlsl, shader_SPECMULT, toneA, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_FOG, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_ALPHA, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_ALPHA, shader_empty, shader_FOG, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_VC, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_VC, shader_empty, shader_FOG, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_VC, shader_empty, shader_ALPHA, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_VC, shader_empty, shader_ALPHA, shader_empty, shader_FOG,
         shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_FACEGENBLEND, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_FACEGENBLEND, shader_empty, shader_FOG, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_FACEGENBLEND, shader_empty, shader_ALPHA, shader_empty,
         0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_FACEGENBLEND, shader_empty, shader_FOG, shader_empty,
         shader_ALPHA, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_SI, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_SI, shader_empty, shader_FOG, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_SI, shader_empty, shader_ALPHA, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_SI, shader_empty, shader_ALPHA, shader_empty, shader_FOG,
         shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_SI, shader_empty, shader_VC, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_SI, shader_empty, shader_VC, shader_empty, shader_FOG,
         shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_SI, shader_empty, shader_VC, shader_empty, shader_ALPHA,
         shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirTexture_p_hlsl, shader_SI, shader_empty, shader_VC, shader_empty, shader_ALPHA,
         shader_empty, shader_FOG, shader_empty, 0},

        {shader_lighting_1x_p_ambDiffDirAndPt_p_hlsl, 0},

        {shader_lighting_1x_p_base_p_hlsl, shader_FOG, shader_empty, 0},

        {shader_lighting_1x_p_base_p_hlsl, shader_FOG, shader_empty, shader_TEX, shader_empty, 0},

        {shader_lighting_1x_p_envmap_p_hlsl, 0},

        {shader_lighting_1x_p_envmap_p_hlsl, shader_VC, shader_empty, 0},

        {shader_lighting_1x_p_vertDir_p_hlsl, 0},

        {shader_lighting_1x_p_vertDirAndPt_p_hlsl, 0},

        {shader_lighting_1x_p_SI_p_hlsl, shader_AMBIENT, shader_empty, shader_EMMITMULT, toneB, 0},

        {shader_lighting_1x_p_SI_p_hlsl, shader_EMMITMULT, toneB, 0},

        {shader_lighting_1x_p_SI_p_hlsl, shader_SIBLOCK, 0, 0},

        {shader_lighting_1x_p_base_p_hlsl, 0},

        {shader_lighting_1x_p_land_p_hlsl, 0},

        {shader_lighting_1x_p_land_p_hlsl, shader_LANDALPHA, shader_empty, 0},

        {shader_lighting_1x_p_land_p_hlsl, shader_SI, shader_empty, 0},

        {shader_lighting_1x_p_land_p_hlsl, shader_LANDALPHA, shader_empty, shader_SI, shader_empty, 0},

        {shader_lighting_1x_p_land_p_hlsl, shader_PTLIGHT, shader_empty, 0},

        {shader_lighting_1x_p_land_p_hlsl, shader_LANDALPHA, shader_empty, shader_PTLIGHT, shader_empty, 0},

        {0},

        {shader_lighting_1x_p_base_p_hlsl, shader_CONSTALPHA, shader_empty, 0},

    };

    const char* shaderModel2Defs[160][19] = {

        {shader_lighting_2x_p_ADTS_p_hlsl, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_OPT, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_OPT, shader_empty, shader_LOD, shader_empty, 0},

        {shader_lighting_2x_p_landlod_p_hlsl, shader_MODELSPACENORM, shader_empty, shader_LODLANDCLIP, shader_empty,
         shader_LODLANDNOISE, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SI, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_landlod_p_hlsl, shader_MODELSPACENORM, shader_empty, shader_PROJ_SHADOW, shader_empty,
         shader_LODLANDCLIP, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SI, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_STBB, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_HAIR, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_HAIR, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_LIGHTS, shader_2, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_LIGHTS, shader_2, shader_SI, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_LIGHTS, shader_2, shader_HAIR, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_LIGHTS, shader_2, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_LIGHTS, shader_2, shader_SI, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_LIGHTS, shader_2, shader_HAIR, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_SI, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_HAIR, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_SI, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_HAIR, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_LIGHTS, shader_2, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_LIGHTS, shader_2, shader_SI,
         shader_empty, 0},

        {0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_LIGHTS, shader_2, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_ADTS_p_hlsl, shader_SPECULAR, shader_empty, shader_LIGHTS, shader_2, shader_SI,
         shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {0},

        {shader_lighting_2x_p_ADTS10_p_hlsl, shader_LIGHTS, shader_9, 0},

        {shader_lighting_2x_p_ADTS10_p_hlsl, shader_LIGHTS, shader_9, shader_SI, 0, 0},

        {shader_lighting_2x_p_ADTS10_p_hlsl, shader_LIGHTS, shader_4, 0},

        {shader_lighting_2x_p_ADTS10_p_hlsl, shader_OPT, shader_empty, shader_LIGHTS, shader_4, 0},

        {shader_lighting_2x_p_ADTS10_p_hlsl, shader_LIGHTS, shader_4, shader_SI, 0, 0},

        {shader_lighting_2x_p_ADTS10_p_hlsl, shader_SPECULAR, shader_empty, shader_LIGHTS, shader_4, 0},

        {shader_lighting_2x_p_ADTS10_p_hlsl, shader_OPT, shader_empty, shader_SPECULAR, shader_empty, shader_LIGHTS,
         shader_4, 0},

        {shader_lighting_2x_p_ADTS10_p_hlsl, shader_SPECULAR, shader_empty, shader_LIGHTS, shader_4, shader_SI, 0, 0},

        {shader_lighting_2x_p_AD_p_hlsl, shader_LIGHTS, shader_2, 0},

        {shader_lighting_2x_p_AD_p_hlsl, shader_LIGHTS, shader_2, shader_SI, shader_empty, 0},

        {shader_lighting_2x_p_AD_p_hlsl, shader_LIGHTS, shader_2, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_AD_p_hlsl, shader_LIGHTS, shader_2, shader_SI, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_AD_p_hlsl, shader_LIGHTS, shader_3, 0},

        {shader_lighting_2x_p_AD_p_hlsl, shader_LIGHTS, shader_3, shader_SI, shader_empty, 0},

        {shader_lighting_2x_p_AD_p_hlsl, shader_LIGHTS, shader_3, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_AD_p_hlsl, shader_LIGHTS, shader_3, shader_SI, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_DiffusePt_p_hlsl, shader_LIGHTS, shader_2, 0},

        {shader_lighting_2x_p_DiffusePt_p_hlsl, shader_LIGHTS, shader_3, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_HAIR, shader_empty, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_PROJ_SHADOW, shader_empty, shader_HAIR, shader_empty, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_POINT, shader_empty, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_POINT, shader_empty, shader_HAIR, shader_empty, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_NUM_PT_LIGHTS, shader_2, shader_POINT, shader_empty, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_NUM_PT_LIGHTS, shader_2, shader_POINT, shader_empty, shader_HAIR,
         shader_empty, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_NUM_PT_LIGHTS, shader_3, shader_POINT, shader_empty, 0},

        {shader_lighting_2x_p_Specular_p_hlsl, shader_NUM_PT_LIGHTS, shader_3, shader_POINT, shader_empty, shader_HAIR,
         shader_empty, 0},

        {shader_lighting_2x_p_EnvMap_p_hlsl, 0},

        {shader_lighting_2x_p_EnvMap_p_hlsl, shader_WINDOW, shader_empty, 0},

        {shader_lighting_2x_p_EnvMap_p_hlsl, shader_EYE, shader_empty, 0},

        {shader_lighting_2x_p_land_p_hlsl, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_land_p_hlsl, shader_PROJ_SHADOW, shader_empty, shader_LANDALPHA, shader_empty, 0},

        {shader_lighting_2x_p_landlighting_p_hlsl, shader_DIFF, shader_empty, shader_PTLIGHT, shader_empty, 0},

        {shader_lighting_2x_p_landlighting_p_hlsl, shader_SPECULAR, shader_empty, 0},

        {0},

        {shader_lighting_2x_p_landlighting_p_hlsl, shader_LANDALPHA, shader_empty, shader_DIFF, shader_empty,
         shader_PTLIGHT, shader_empty, 0},

        {shader_lighting_2x_p_landlighting_p_hlsl, shader_LANDALPHA, shader_empty, shader_SPECULAR, shader_empty, 0},

        {0},

        {shader_lighting_2x_p_landlighting_p_hlsl, shader_SPECULAR, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_landlighting_p_hlsl, shader_LANDALPHA, shader_empty, shader_SPECULAR, shader_empty,
         shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_depthmap_p_hlsl, shader_DEPTHMAP, shader_empty, shader_SHADOWMODE, shader_3, 0},

        {shader_lighting_2x_p_depthmap_p_hlsl, shader_DEPTHMAP, shader_empty, shader_SHADOWMODE, shader_3,
         shader_ALPHATEST, shader_empty, 0},

        {shader_lighting_2x_p_depthmap_p_hlsl, shader_DEPTHMAP, shader_empty, shader_SHADOWMODE, shader_3, shader_SKIN,
         shader_empty, 0},

        {shader_lighting_2x_p_depthmap_p_hlsl, shader_DEPTHMAP, shader_empty, shader_SHADOWMODE, shader_3, shader_SKIN,
         shader_empty, shader_ALPHATEST, shader_empty, 0},

        {shader_lighting_2x_p_depthmap_p_hlsl, shader_DEPTHMAP, shader_empty, shader_WATERDEPTH, shader_empty, 0},

        {shader_lighting_2x_p_renderNormals_p_hlsl, 0},

        {shader_lighting_2x_p_renderNormals_p_hlsl, shader_FIRE, shader_empty, 0},

        {shader_lighting_2x_p_renderNormals_p_hlsl, shader_CLEAR, shader_empty, 0},

        {shader_lighting_2x_p_renderDepth_p_hlsl, 0},

        {shader_lighting_2x_p_renderVelocity_p_hlsl, 0},

        {shader_lighting_2x_p_land_p_hlsl, 0},

        {shader_lighting_2x_p_land_p_hlsl, shader_LANDALPHA, shader_empty, 0},

        {shader_lighting_2x_p_land_p_hlsl, shader_LANDLO, shader_empty, shader_FOG, shader_empty, 0},

        {shader_lighting_2x_p_land_p_hlsl, shader_SI, shader_empty, 0},

        {shader_lighting_2x_p_land_p_hlsl, shader_LANDALPHA, shader_empty, shader_SI, shader_empty, 0},

        {shader_lighting_2x_p_land_p_hlsl, shader_PTLIGHT, shader_empty, 0},

        {shader_lighting_2x_p_land_p_hlsl, shader_LANDALPHA, shader_empty, shader_PTLIGHT, shader_empty, 0},

        {shader_lighting_2x_p_localMap_p_hlsl, 0},

        {shader_lighting_2x_p_localMap_p_hlsl, shader_CLEAR, shader_empty, 0},

        {shader_lighting_1x_p_texEffect_p_hlsl, shader_HQ, shader_empty, 0},

        {shader_lighting_2x_p_WaterFog_p_hlsl, 0},

        {shader_lighting_2x_p_WaterFog_p_hlsl, shader_ALPHATESTING, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_1, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_1, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_1, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_1, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_1, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_1, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_1, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_1, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_2, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_2, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_2, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_2, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_2, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_2, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_2, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_2, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_3, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_3, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_3, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_3, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_3, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_3, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_3, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_3, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_4, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_4, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_4, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_4, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_4, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_4, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_4, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_4, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_5, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_5, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_5, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_5, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_5, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_5, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_5, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_5, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_6, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_6, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_6, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_6, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_6, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_6, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_6, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_6, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_7, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_7, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_7, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_7, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_7, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_7, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_PROJ_SHADOW, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_7, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, 0},

        {shader_lighting_2x_p_LandO_p_hlsl, shader_TEXCOUNT, shader_7, shader_FOG, shader_empty, shader_HIGHQUAL,
         shader_empty, shader_PTLIGHTS, shader_empty, shader_IGNORE_NORMALS, shader_empty, shader_PROJ_SHADOW,
         shader_empty, 0},

        {shader_lighting_2x_p_Lando_p_hlsl, shader_FOG, shader_empty, shader_SILHOUETTE, shader_empty},

        {shader_lighting_2x_p_landlod_p_hlsl, shader_MODELSPACENORM, shader_empty, shader_LODLANDCLIP, shader_empty,
         shader_LODLANDNOISE, shader_empty, shader_SILHOUETTE, shader_empty, 0},

        {shader_lighting_1x_p_base_p_hlsl, shader_FOG, shader_empty, shader_FOGANDAMBIENT, shader_empty, 0},

        {shader_lighting_2x_p_adts_p_hlsl, shader_LIGHTS, shader_0, shader_SILHOUETTE, shader_empty, 0},

        {shader_lighting_2x_p_SimpleShadow_p_hlsl, shader_SHADOWMAP, shader_empty, shader_DEPTHBIAS, shader_0_1,
         shader_SAMPLE, shader_1, shader_PASSES, shader_1, shader_SHADOWMODE, shader_3, 0},

        {shader_lighting_2x_p_SimpleShadow_p_hlsl, shader_SHADOWMAP, shader_empty, shader_DEPTHBIAS, shader_0_1,
         shader_SAMPLE, shader_1, shader_PASSES, shader_1, shader_ALPHATEST, shader_empty, shader_SHADOWMODE, shader_3,
         0},

        {shader_lighting_2x_p_SimpleShadow_p_hlsl, shader_SHADOWMAP, shader_empty, shader_DEPTHBIAS, shader_0_1,
         shader_SAMPLE, shader_4, shader_PASSES, shader_1, shader_SHADOWMODE, shader_3, 0},

        {shader_lighting_2x_p_SimpleShadow_p_hlsl, shader_SHADOWMAP, shader_empty, shader_DEPTHBIAS, shader_0_1,
         shader_SAMPLE, shader_4, shader_PASSES, shader_1, shader_ALPHATEST, shader_empty, shader_SHADOWMODE, shader_3,
         0},

        {shader_lighting_2x_p_SimpleShadow_p_hlsl, shader_SHADOWMAP, shader_empty, shader_DEPTHBIAS, shader_0_1,
         shader_SAMPLE, shader_4, shader_PASSES, shader_2, shader_SHADOWMODE, shader_3, 0},

        {shader_lighting_2x_p_SimpleShadow_p_hlsl, shader_SHADOWMAP, shader_empty, shader_DEPTHBIAS, shader_0_1,
         shader_SAMPLE, shader_4, shader_PASSES, shader_2, shader_ALPHATEST, shader_empty, shader_SHADOWMODE, shader_3,
         0},

        {shader_lighting_2x_p_WaterFog_p_hlsl, shader_SRT_EYE, shader_empty, 0},

        {shader_lighting_2x_p_WaterFog_p_hlsl, shader_SRT_HEIGHT, shader_empty, 0},

    };

    char fileName[260];
    char sourcePath[260];

    for (int i = 0; i < 48; ++i)
    {

        if (shaderModel1Defs[i][0])
        {

            BSShader::GetShaderPath(shaderModel1Defs[i][0], sourcePath);

            sprintf_s(fileName, 260, "SLS1%03i.pso", i);

            ShadowShaderMacros macros(shaderModel1Defs[i]);
            BSBatchPass::shadowPixelShaders[i] = CompilePixelShader(sourcePath, macros.entries, "ps_2_0", fileName);
        }
    }

    const int iShaderModel = fnv_particle_shader_renderer_level;

    if (iShaderModel >= 2)
    {

        char depthBias[] = "-0.6";

        if (DAT_011f91bc == 6 || DAT_011f91bc == 4)
        {

            shaderModel2Defs[152][4] = depthBias;
            shaderModel2Defs[153][4] = depthBias;
            shaderModel2Defs[154][4] = depthBias;

            shaderModel2Defs[155][4] = depthBias;
            shaderModel2Defs[156][4] = depthBias;
            shaderModel2Defs[157][4] = depthBias;
        }

        const int shaderPassCount = static_cast<int>(DAT_011f91b0);
        char passes[12];
        sprintf_s(passes, sizeof(passes), "%i", shaderPassCount);

        shaderModel2Defs[152][10] = passes;
        shaderModel2Defs[153][12] = passes;

        shaderModel2Defs[70][4] = passes;
        shaderModel2Defs[71][4] = passes;
        shaderModel2Defs[72][4] = passes;
        shaderModel2Defs[73][4] = passes;

        for (int i = 0; i < 160; ++i)
        {

            if (!shaderModel2Defs[i][0])
                BSBatchPass::shadowPixelShaders[BSBatchPass::model2PixelStart + i] = nullptr;

            else if (i <= 153 || iShaderModel >= 5)
            {

                BSShader::GetShaderPath(shaderModel2Defs[i][0], sourcePath);

                sprintf_s(fileName, 260, "SLS2%03i.pso", i);

                if ((i >= 152 && i <= 152) || (i >= 70 && i <= 73))
                    sprintf_s(fileName, 260, "SLS2%03is%01i.pso", i, shaderPassCount);

                ShadowShaderMacros macros(shaderModel2Defs[i]);
                BSBatchPass::shadowPixelShaders[BSBatchPass::model2PixelStart + i] =
                    CompilePixelShader(sourcePath, macros.entries, "ps_2_0", fileName);
            }
        }
    }
}

namespace fnv_00b7dab0 {
struct MatX
{
    float _11, _12, _13, _14, _21, _22, _23, _24, _31, _32, _33, _34, _41, _42, _43, _44;
};
struct Flg
{
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    unsigned char f;
};
struct PropX
{
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    unsigned int m20;
};
struct ArgX
{
    Flg* m0;
    int m4;
    int m8;
    PropX* mC;
    Flg* m10;
};
struct Sub
{
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
    int unk2c;
    int unk30;
    int m34;
};

struct GeoX
{
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    NiBound* worldBound;
    int unk24;
    int unk28;
    int unk2c;
    int unk30;
    int unk34;
    int unk38;
    int unk3c;
    int unk40;
    int unk44;
    int unk48;
    int unk4c;
    int unk50;
    int unk54;
    int unk58;
    int unk5c;
    int unk60;
    int unk64;
    NiTransform m68;
    int unk9c;
    int unka0;
    int unka4;
    int unka8;
    int unkac;
    int unkb0;
    int unkb4;
    Sub* mB8;
    void* mBC;
};
struct StX
{
    GeoX* m0;
};
extern StX* DAT_011f91e0;
extern int DAT_011f91e4;
class LstX
{
  public:
    virtual void a0(), a1(), a2(), a3(), a4(), a5(), a6(), a7(), a8(), a9(), a10(), a11(), a12(), a13(), a14(), a15(),
        a16(), a17(), a18(), a19(), a20(), a21(), a22(), a23(), a24(), a25(), a26(), a27(), a28(), a29();
    virtual void Fn(void* p, GeoX* g, void* q, int z0, int c, ArgX* a, int z1, void* t, void* n, int z2, int one);
};
class OutX
{
  public:
    virtual void b0(), b1(), b2(), b3(), b4(), b5(), b6(), b7(), b8();
    virtual void Fn(Flg* f);
};
void __cdecl BSUtilities_GetInverseWorldMatrix(void* aWorld, void* apSkin, MatX* aOut);
void __cdecl BSRenderState_SetZWriteEnable(int abEnabled, int aeLock);
void __cdecl FUN_00b98380(int auiMask, int aeLock);
void __cdecl UpdatePlaneFromPoint();
class RX
{
  public:
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    OutX* m1c;
    int unk20;
    int unk24;
    int unk28;
    int unk2c;
    LstX* m30;
    LstX* m34;
    void ShadowLightShader_SetupGeometryOpt_WorldViewProj(GeoX* apGeometry, void* aWorld);
    void ShadowLightShader_UpdatePipelineZOnlyTexEffect(GeoX* apGeometry, PropX* apBSSProp, StX* apPass);
    void UpdateLightPass(PropX* p, StX* s, MatX m, void* t, int type, void* q);
    void ShadowLightShader_SetupGeometryConstants_AmbientEmittance(PropX* pprop, StX* apRenderPass, GeoX* pgeometry, int pmat);
    void ShadowLightShader_SetupGeometryConstants_ObjToCube(StX* apRenderPass, int epass, void* apSkin, void* aWorld);
    void UpdateWorldMatrix(ArgX* a, void* q, void* t);
    void UpdateEyePosition(int type, void* t, MatX m);
    void ResetTransform(void* q);
    void UpdateScaledValue(PropX* p);
    void ShadowLightShader_SetupGeometryConstants_WorldBoundCenter(GeoX* g);
    void ShadowLightShader_SetupGeometryConstants_HighDetailRange(GeoX* apGeometry);
    void ShadowLightShader_SetupGeometryConstants_LODLandParams(int epass, PropX* pprop, GeoX* pgeometry);
    void ShadowLightShader_SetupGeometryConstants_LandTextureMask(int epass, StX* apRenderPass);
    void ApplyFogAndAlpha(int type, GeoX* g, PropX* p, int c, StX* s, Flg* f);
    void ShadowLightShader_SetupGeometryConstants_RefractionPower(PropX* pprop);
    void ShadowLightShader_SetupGeometryConstants_SimpleShadowClipPlanes(int epass);
    void ShadowLightShader_SetupGeometryConstants_LODTexParams(PropX* pprop);
    void UpdateRenderPass(ArgX* a);
};
#if defined(_M_IX86)
// 0x00b7dab0 still uses local views for the non-effect paths. Verify the
// shared members before handing the original objects to the typed path.
static_assert(offsetof(RX, m1c) == offsetof(BSShader, m_pkD3DRenderState), "Shader render state");
static_assert(offsetof(RX, m30) == offsetof(BSShader, m_spPixelConstantMap), "Pixel constants");
static_assert(offsetof(RX, m34) == offsetof(BSShader, m_spVertexConstantMap), "Vertex constants");
static_assert(offsetof(GeoX, m68) == offsetof(NiAVObject, m_kWorld), "Geometry transform");
static_assert(offsetof(PropX, m20) == offsetof(BSShaderPPLightingProperty, ulFlags), "Property flags");
static_assert(offsetof(StX, m0) == offsetof(BSShaderProperty::ShaderPassEntry, m_pShaderGeometry), "Pass geometry");
static_assert(offsetof(ArgX, mC) == 0x0c, "Effect property");
#endif
// @fnv 0x00b7dab0
// pdb: ShadowLightShader::SetupGeometryConstants | ShadowLightShader.obj | debug, object-file run extension, low
// pdb params: apState
// pdb locals: pgeometry, apSkin, epass, d3dInvWorld, pmaterialProperty, palphaProp, apRenderPass, aWorld, worldBound, pprop, pbufferData
void RX::UpdateRenderPass(ArgX* apArg)
{
    StX* s = DAT_011f91e0;
    GeoX* g = s->m0;
    int type = DAT_011f91e4;
    NiTransform* t = &g->m68;
    NiBound* bound = g->worldBound ? g->worldBound : &::DAT_011f4288;
    int c18 = g->mB8->m34;
    void* q = g->mBC;
    PropX* p = apArg->mC;
    int c = apArg->m8;
    Flg* f = apArg->m0;
    if ((type == 6 || type == 8) && (p->m20 & 0x40000) > 0 && (f->f & 1))
    {
        BSRenderState_SetZWriteEnable(0, 1);
        FUN_00b98380(0, 1);
    }
    MatX m;
    BSUtilities_GetInverseWorldMatrix(t, q, &m);
    if (!q)
        ShadowLightShader_SetupGeometryOpt_WorldViewProj(g, t);
    if (type == 0x250 || type == 0x251)
    {
        // 0x00b7dca4: the pass, property and geometry are borrowed unchanged.
        BSBatchPass::SetupTextureEffect(*reinterpret_cast<BSShader*>(this),
            reinterpret_cast<NiGeometry*>(g), reinterpret_cast<BSShaderPPLightingProperty*>(p),
            reinterpret_cast<BSShaderProperty::ShaderPassEntry*>(s));
    }
    else if (type == 4 || type == 5)
    {
        ShadowLightShader_UpdatePipelineZOnlyTexEffect(g, p, s);
    }
    else
    {
        UpdateLightPass(p, s, m, t, type, q);
        ShadowLightShader_SetupGeometryConstants_AmbientEmittance(p, s, g, c);
        ShadowLightShader_SetupGeometryConstants_ObjToCube(s, type, q, t);
        UpdateWorldMatrix(apArg, q, t);
        UpdateEyePosition(type, t, m);
        ResetTransform(q);
        UpdateScaledValue(p);
        ShadowLightShader_SetupGeometryConstants_WorldBoundCenter(g);
        ShadowLightShader_SetupGeometryConstants_HighDetailRange(g);
        ShadowLightShader_SetupGeometryConstants_LODLandParams(type, p, g);
        ShadowLightShader_SetupGeometryConstants_LandTextureMask(type, s);
        ApplyFogAndAlpha(type, g, p, c, s, f);
        ShadowLightShader_SetupGeometryConstants_RefractionPower(p);
        UpdatePlaneFromPoint();
        ShadowLightShader_SetupGeometryConstants_SimpleShadowClipPlanes(type);
        ShadowLightShader_SetupGeometryConstants_LODTexParams(p);
    }
    LstX* l30 = m30;
    if (l30)
    {
        auto* d = ::DAT_0126f74c->m_spPixelShader.m_pObject;
        if (d)
            l30->Fn(d, g, q, 0, c18, apArg, 0, t, bound, 0, 1);
    }
    LstX* l34 = m34;
    if (l34)
    {
        auto* d = ::DAT_0126f74c->m_spVertexShader.m_pObject;
        if (d)
            l34->Fn(d, g, q, 0, c18, apArg, 0, t, bound, 0, 1);
    }
    if (apArg->m10 && (apArg->m10->f & 1))
        m1c->Fn(apArg->m10);
}
}  // namespace fnv_00b7dab0

namespace fnv_00be9920 {
struct StageReturn
{
    int unk00;
    long unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
    int unk2c;
    int unk30;
    int unk34;
    int unk38;
    int unk3c;
    int unk40;
    int unk44;
    int unk48;
    int unk4c;
    int unk50;
    int unk54;
    int unk58;
    int unk5c;
    int refs;
    void __thiscall ReturnToPool();
    __forceinline void IncRefCount()
    {
        ++refs;
    }
    __forceinline void DecRefCount()
    {
        --refs;
        if (refs == 0)
            ReturnToPool();
    }
};
void __cdecl AssignStageFromPool(StageReturn*&);
typedef NiPointer<StageReturn> StagePtr;
int __cdecl ConfigureBeamStage(void* apStage, int aiStageNum, int aiAddressValue, int aiMipFilter, int abAniso);
struct RendObj;
struct StageSub
{
    void __thiscall SetNodeValue(int a, int b, int c);
};
void* __cdecl FUN_00e7f5d0();
struct RendVtbl
{
    void* f0;
    void(__thiscall* release)(RendObj*);
};
typedef long(__stdcall* ImpFn)(volatile long*);
struct RendObj
{
    RendVtbl* vtbl;
    long unk04;
    int unk08;
    int unk0c;
    int unk10;
    void* f14;
    int f18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
    int unk2c;
    StageSub* f30;
    int unk34;
    int unk38;
    int unk3c;
    int unk40;
    RendObj* f44;
    int unk48;
    int unk4c;
    int unk50;
    int unk54;
    int unk58;
    RendObj* f5c;
    int unk60;
    int refs;
    __forceinline void SetPixelShader(RendObj* replacement, ImpFn decrement)
    {
        RendObj* old = f5c;
        if (old != replacement)
        {
            if (old && !decrement(&old->unk04))
                old->vtbl->release(old);
            f5c = replacement;
            if (replacement)
                InterlockedIncrement(&replacement->unk04);
        }
    }
    __forceinline void SetVertexShader(RendObj* replacement, ImpFn decrement)
    {
        RendObj* old = f44;
        if (old != replacement)
        {
            if (old && !decrement(&old->unk04))
                old->vtbl->release(old);
            f44 = replacement;
            if (replacement)
                InterlockedIncrement(&replacement->unk04);
        }
    }
    void FUN_00e80190();
    __forceinline void IncRefCount()
    {
        ++refs;
    }
    __forceinline void DecRefCount()
    {
        if (--refs == 0)
            FUN_00e80190();
    }
    __forceinline unsigned int GetStageCount() const
    {
        return f18;
    }
    __forceinline void SetState(int state, int value, int enabled)
    {
        if (!f30)
            f30 = (StageSub*)FUN_00e7f5d0();
        f30->SetNodeValue(state, value, enabled);
    }
};

struct RendObj2
{
    void __thiscall NiD3DPass_SetStage(void* a, void* b);
    void __thiscall FUN_00e80190();
    void __thiscall NiD3DPass_SetPixelShader(RendObj* a);
    void __thiscall NiD3DPass_SetVertexShader(RendObj* a);
};
typedef NiPointer<RendObj> SPtr;
struct PassObj : RendObj
{
    __forceinline void DecRefCount()
    {
        int& r = refs;
        if (--r == 0)
            FUN_00e80190();
    }
};
typedef NiPointer<PassObj> PassPtr;

extern SPtr DAT_011fe940;
extern SPtr DAT_011fe944;
extern SPtr DAT_011fe948;
extern SPtr DAT_011fe94c;
extern RendObj* DAT_011fddcc;
extern RendObj* DAT_011fddd0;
extern RendObj* DAT_011fde08;
extern RendObj* DAT_011fde0c;
extern RendObj* DAT_011fdac0;
extern RendObj* DAT_011fdac4;

// Configures four global render objects by adding a stage if needed, setting pixel/vertex shaders, render states, and associated global values.
// @fnv 0x00be9920
// src: COMMUNITY 0x00be9920
// pdb: ShadowLightShader::PresetFogPasses_1x | ShadowLightShader_Preset_1x.obj | retail, upstream name already matches, high
// pdb locals: sppass, spstage
void __cdecl ShadowLightShader_PresetFogPasses_1x()
{
    SPtr pRendObj;
    StagePtr stage;
    pRendObj = DAT_011fe940;
    if (pRendObj->GetStageCount() < 1)
    {
        AssignStageFromPool(stage.m_pObject);
        ConfigureBeamStage(stage.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pRendObj.m_pObject)->NiD3DPass_SetStage(pRendObj->f14, stage.m_pObject);
    }
    pRendObj->SetPixelShader(DAT_011fddcc, InterlockedDecrement);
    pRendObj->SetVertexShader(DAT_011fdac0, InterlockedDecrement);
    pRendObj->SetState(27, 1, 1);
    pRendObj->SetState(19, 5, 1);
    pRendObj->SetState(20, 6, 1);
    pRendObj->SetState(15, 0, 1);
    pRendObj->SetState(7, 1, 1);
    pRendObj->SetState(23, 3, 1);
    pRendObj->SetState(14, 0, 1);
    BSBatchPass::vertexEnable[594] = 768;
    BSBatchPass::pixelEnable[594] = 0;
    BSBatchPass::vertexDisable[594] = 0x300;

    pRendObj = DAT_011fe944;
    if (pRendObj->GetStageCount() < 1)
    {
        AssignStageFromPool(stage.m_pObject);
        ConfigureBeamStage(stage.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pRendObj.m_pObject)->NiD3DPass_SetStage(pRendObj->f14, stage.m_pObject);
    }
    pRendObj->SetPixelShader(DAT_011fddd0, InterlockedDecrement);
    pRendObj->SetVertexShader(DAT_011fdac4, InterlockedDecrement);
    pRendObj->SetState(27, 1, 1);
    pRendObj->SetState(19, 5, 1);
    pRendObj->SetState(20, 6, 1);
    pRendObj->SetState(15, 0, 1);
    pRendObj->SetState(7, 1, 1);
    pRendObj->SetState(23, 3, 1);
    pRendObj->SetState(14, 0, 1);
    BSBatchPass::vertexEnable[595] = 768;
    BSBatchPass::pixelEnable[595] = 0;
    BSBatchPass::vertexDisable[595] = 0x300;

    pRendObj = DAT_011fe948;
    if (pRendObj->GetStageCount() < 1)
    {
        AssignStageFromPool(stage.m_pObject);
        ConfigureBeamStage(stage.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pRendObj.m_pObject)->NiD3DPass_SetStage(pRendObj->f14, stage.m_pObject);
    }
    pRendObj->SetPixelShader(DAT_011fde08, InterlockedDecrement);
    pRendObj->SetVertexShader(DAT_011fdac0, InterlockedDecrement);
    pRendObj->SetState(27, 1, 1);
    pRendObj->SetState(19, 5, 1);
    pRendObj->SetState(20, 6, 1);
    pRendObj->SetState(15, 0, 1);
    pRendObj->SetState(7, 1, 1);
    pRendObj->SetState(23, 3, 1);
    pRendObj->SetState(14, 0, 1);
    BSBatchPass::vertexEnable[596] = 2816;
    BSBatchPass::pixelEnable[596] = 0;
    BSBatchPass::vertexDisable[596] = 0x300;

    pRendObj = DAT_011fe94c;
    if (pRendObj->GetStageCount() < 1)
    {
        AssignStageFromPool(stage.m_pObject);
        ConfigureBeamStage(stage.m_pObject, 0, 1, 2, 1);
        ((RendObj2*)pRendObj.m_pObject)->NiD3DPass_SetStage(pRendObj->f14, stage.m_pObject);
    }
    pRendObj->SetPixelShader(DAT_011fde0c, InterlockedDecrement);
    pRendObj->SetVertexShader(DAT_011fdac4, InterlockedDecrement);
    pRendObj->SetState(27, 1, 1);
    pRendObj->SetState(19, 5, 1);
    pRendObj->SetState(20, 6, 1);
    pRendObj->SetState(15, 0, 1);
    pRendObj->SetState(7, 1, 1);
    pRendObj->SetState(23, 3, 1);
    pRendObj->SetState(14, 0, 1);
    BSBatchPass::vertexEnable[597] = 2816;
    BSBatchPass::pixelEnable[597] = 0;
    BSBatchPass::vertexDisable[597] = 0x300;
}
}  // namespace fnv_00be9920
