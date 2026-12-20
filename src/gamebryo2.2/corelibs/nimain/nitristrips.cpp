#include "../../../../include/NiStream.h"
#include "../../../../include/NiParticleMeshes.h"
#include "../../../../include/NiRenderer.h"
#include "../../../../include/BSFadeNode.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiGeometry.h"
#include "../../../../include/NiTriStrips.h"
#include "../../../../include/NiTriStripsData.h"
#include "NiGeometryRTTI.h"
#include "NiViewerStrings.h"

// @fnv 0x00a89740
NiTriBasedGeom::NiTriBasedGeom() throw() = default;

NiTriStrips::NiTriStrips() throw() = default;
NiTriStrips::~NiTriStrips() throw() = default;

// @fnv 0x00a71c40
NiTriStrips::NiTriStrips(unsigned short vertices, NiPoint3* positions, NiPoint3* normals, NiColorA* colors,
                         NiPoint2* textures, unsigned short textureSets, NiGeometryData__DataFlags flags,
                         unsigned short triangles, unsigned short strips, unsigned short* lengths, unsigned short* indices)
    : NiTriBasedGeom(new NiTriStripsData(vertices, positions, normals, colors, textures, textureSets,
                                         flags, triangles, strips, lengths, indices))
{}

// @fnv 0x00a71cc0
NiTriStrips::NiTriStrips(NiTriStripsData* modelData) : NiTriBasedGeom(modelData)
{}

// @fnv 0x00a71ce0
NiObject* NiTriStrips::CreateObject()
{
    return new NiTriStrips;
}

// @fnv 0x00a71e00
void NiTriStrips::GetTrianglePoints(unsigned short triangle, NiPoint3** pkP0, NiPoint3** pkP1, NiPoint3** pkP2)
{
    NiTriBasedGeomData* pkModelData = static_cast<NiTriBasedGeomData*>(m_spModelData.m_pObject);
    NiPoint3* pkVertex = pkModelData->m_pkVertex;
    unsigned short usIndex0, usIndex1, usIndex2;
    pkModelData->GetTriangleIndices(triangle, &usIndex0, &usIndex1, &usIndex2);
    *pkP0 = &pkVertex[usIndex0];
    *pkP1 = &pkVertex[usIndex1];
    *pkP2 = &pkVertex[usIndex2];
}

// @fnv 0x00a71d20
const NiRTTI* NiTriStrips::GetRTTI() const
{
    return &NiGeometryTypes::NiTriStrips;
}

// Allocates 0xc4 bytes, constructs a NiGeometry in place, sets its vtable to NiParticleMeshes::vftable, and returns the pointer or 0 on failure.
// @fnv 0x00a9b150
// src: EXE 0x00a9b150
// pdb: NiParticles::CreateObject | NiParticles.obj | retail, upstream name already matches, high
// pdb locals: pkObject
void* __cdecl NiParticles_CreateObject()
{
    void* pObject = BSFadeNode::operator new(0xc4);
    if (pObject)
    {
        NiGeometry* obj = static_cast<NiGeometry*>(pObject);
        obj->NiGeometry::NiGeometry();
        *reinterpret_cast<void**>(pObject) = &NiParticleMeshes::vftable;
        return pObject;
    }
    return 0;
}

namespace {
// The PC renderer's strip submission slots lie beyond the declared
// NiRenderer interface. Both take a single strip object in addition to this.
void SubmitStrips(NiRenderer* renderer, NiTriStrips* strips, unsigned slot)
{
    const int state = renderer->m_eFrameState;
    if ((state != 1 && state != 2) || !renderer->m_bRenderTargetGroupActive)
        return;
    using DrawStrips = void (__thiscall*)(NiRenderer*, NiTriStrips*);
    const auto* table = *reinterpret_cast<DrawStrips* const*>(renderer);
    table[slot](renderer, strips);
}
}

// @fnv 0x00a71d30
void NiTriStrips::RenderImmediate(NiRenderer* renderer)
{
    NiGeometry::RenderImmediate(renderer);
    SubmitStrips(renderer, this, 108);
}

// @fnv 0x00a71d70
void NiTriStrips::RenderWithRenderer(NiRenderer* renderer)
{
    NiGeometry::RenderImmediate(renderer);
    SubmitStrips(renderer, this, 110);
}

// @fnv 0x00a71e70
void NiTriStrips::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiTriBasedGeom::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiGeometryTypes::NiTriStrips.m_pcName));
}

// @fnv 0x00a71db0
NiObject* NiTriStrips::MakeClone(CloningProcess& process)
{
    auto* clone = new NiTriStrips;
    NiTriBasedGeom::CopyMemberData(clone, &process);
    return clone;
}

// @fnv 0x00a9b140
void NiTriBasedGeom::CopyMemberData(NiTriBasedGeom* dest, CloningProcess* process)
{
    NiGeometry::CopyMemberData(dest, process);
}

void __cdecl NiLines_LoadBinary();
// @fnv 0x00a98ea0
// src: XBOX_PDB 0x00a98ea0
// pdb: NiParticleMeshes::LoadBinary | NiParticleMeshes.obj | debug, upstream name already matches, high
// pdb params: kStream
void __cdecl NiParticleMeshes_LoadBinary()
{
    NiLines_LoadBinary();
}
