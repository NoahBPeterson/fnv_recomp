// gamebryo2.2/corelibs/nimain/nilines.cpp: NiLines (8 functions)

#include "../../../../include/BSResizableTriShape.h"
#include "../../../../include/NiRenderer.h"
#include "../../../../include/NiLines.h"
#include "../../../../include/NiTriBasedGeom.h"
#include "../../../../include/NiTriShape.h"
#include "NiGeometryRTTI.h"
#include "NiViewerStrings.h"

typedef void(__thiscall* RendererFn)(NiRenderer*, NiLines*);
// Calls self's render method, then if the renderer's mode is 1 or 2 and its flag is set, invokes the renderer's virtual function at offset 0x1c4.
// @fnv 0x00a747a0
// src: XBOX_PDB 0x00a747a0
// pdb: NiLines::RenderImmediate | NiLines.obj | retail, upstream name already matches, high
// pdb params: apkRenderer
// pdb locals: pkRenderer
void __fastcall NiLines_RenderImmediate(NiLines* self, int, NiRenderer* apkRenderer)
{
    self->NiGeometry::RenderImmediate(apkRenderer);
    if ((apkRenderer->m_eFrameState == 1 || apkRenderer->m_eFrameState == 2) &&
        apkRenderer->m_bRenderTargetGroupActive == true)
    {
        RendererFn* vt = *(RendererFn**)apkRenderer;
        vt[0x1c4 / 4](apkRenderer, self);
    }
}

// @fnv 0x00a74830
// src: XBOX_PDB 0x00a74830
// pdb: NiLines::GetViewerStrings | NiLines.obj | retail, upstream name already matches, high
// pdb params: pkStrings
void NiLines::GetViewerStrings(NiViewerStringsArray* pkStrings)
{
    NiGeometry::GetViewerStrings(pkStrings);
    AppendViewerString(*pkStrings, NiViewerStrings_NiGetViewerString_Title(NiGeometryTypes::NiLines.m_pcName));
}

// @fnv 0x00e68810
// src: COMMUNITY 0x00e68810
NiLines* __fastcall ReturnThis2(NiLines* self, int)
{
    return self;
}

void __cdecl FUN_00a80470();
// @fnv 0x00a89770
// src: XBOX_PDB 0x00a89770
// pdb: NiLines::IsEqual | NiLines.obj | debug, upstream name already matches, high
// pdb params: pkObject
void __cdecl NiLines_IsEqual()
{
    FUN_00a80470();
}

// @fnv 0x00a9b190
// src: XBOX_PDB 0x00a9b190
extern "C" bool __fastcall NiLines_RegisterStreamables(NiLines* self, int, NiStream& s)
{
    return self->FUN_00a80430(s);
}

void FUN_00a80db0();
// @fnv 0x00a9b1a0
// src: XBOX_PDB 0x00a9b1a0
// pdb: NiLines::SaveBinary | NiLines.obj | debug, upstream name already matches, high
// pdb params: kStream
void __cdecl NiLines_SaveBinary()
{
    FUN_00a80db0();
}

void* __cdecl NiAllocBlock(unsigned int size);
extern const void* DAT_0109d55c[];

// Allocates a NiLines, initializes its geometry base and vtable, then copies the source.
// @fnv 0x00a747e0
// src: XBOX_PDB 0x00a747e0
// pdb: NiLines::CreateClone | NiLines.obj | retail, upstream name already matches, high
// pdb params: kCloning
// pdb locals: pkObject
NiLines* __fastcall NiLines_CreateClone(NiLines* self, int, CloningProcess& process)
{
    NiLines* result = static_cast<NiLines*>(NiAllocBlock(sizeof(NiLines)));
    if (result)
    {
        result->NiGeometry::NiGeometry();
        *reinterpret_cast<const void***>(result) = DAT_0109d55c;
    }
    else
    {
        result = 0;
    }
    self->NiGeometry::CopyMemberData(result, &process);
    return result;
}
