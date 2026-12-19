// gamebryo2.2/corelibs/nimain/niplane.cpp: NiSphere, NiPlane (4 functions)
#include "NiStream.h"
#include "NiPlane.h"
#include "NiSphere.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_viewer_strings.inl"

// Constructs a NiPlane with normal set to NiPoint3::ZERO and constant set to 0.0f.
// @fnv 0x00a69940
// pdb: NiPlane::NiPlane | NiPlane.obj | debug, call graph, low
NiPlane::NiPlane()
{
    m_kNormal = NiPoint3::ZERO.x;
    y = NiPoint3::ZERO.y;
    z = NiPoint3::ZERO.z;
    m_fConstant = 0.0f;
}

// Loads the sphere's center and radius from the given stream.
// @fnv 0x00a69ac0
// pdb: NiSphere::LoadBinary | NiSphere.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiSphere::LoadBinary(NiStream& kStream)
{
    // The original shares its first three float reads with NiColor.
    FnvStartup::ReadStreamValue(kStream, m_kCenter);
    FnvStartup::ReadStreamValue(kStream, y);
    FnvStartup::ReadStreamValue(kStream, z);
    FnvStartup::ReadStreamValue(kStream, m_fRadius);
}

// Saves the sphere's center and radius to the stream's output.
// @fnv 0x00eb5410
// pdb: NiSphere::SaveBinary | NiSphere.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiSphere::SaveBinary(NiStream& kStream)
{
    FnvStartup::WriteStreamValue(kStream, m_kCenter);
    FnvStartup::WriteStreamValue(kStream, y);
    FnvStartup::WriteStreamValue(kStream, z);
    FnvStartup::WriteStreamValue(kStream, m_fRadius);
}

// Allocates a string sized from the prefix length and formats the four floats as "(%g,%g,%g), %g", returning the buffer.
// @fnv 0x00a69a60
// src: XBOX_RETAIL_PDB 0x00a69a60
// pdb: NiPlane::GetViewerString | NiPlane.obj | retail, string-set bridge, high
// pdb params: pPrefix
// pdb locals: pString, uiLen
char* __fastcall NiPlane_GetViewerString(const NiPlane* plane, void*, const char* pPrefix)
{
    // 0x00a69a60 sizes the allocation with the prefix, but the actual
    // format string at 0x0109c380 prints only the four numeric values.
    return FormatViewerLine(pPrefix, 0x38, "(%g,%g,%g), %g",
                            plane->m_kNormal, plane->y, plane->z, plane->m_fConstant);
}
