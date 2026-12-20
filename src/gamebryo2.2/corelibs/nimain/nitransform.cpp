// gamebryo2.2/corelibs/nimain/nitransform.cpp: NiTransform (4 functions)
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiColor.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiTransform.h"

// unit matrix, written row by row in the order the inlined copies store it
#define XF_M3_ROW(r, a, b, c) m_pEntry[r][0] = a; m_pEntry[r][1] = b; m_pEntry[r][2] = c;
inline void NiMatrix3::MakeIdentity()
{
    XF_M3_ROW(0, 1.0f, 0.0f, 0.0f)
    XF_M3_ROW(1, 0.0f, 1.0f, 0.0f)
    XF_M3_ROW(2, 0.0f, 0.0f, 1.0f)
}

// @fnv 0x004b4880 - PC skinning assumes an orthonormal rotation.
void NiTransform::CalculateInverse(NiTransform& out)
{
    out.m_Rotate = m_Rotate.Transpose();
    out.m_fScale = 1.0f / m_fScale;
    NiPoint3 negative;
    negative.x = -m_Translate.x;
    negative.y = -m_Translate.y;
    negative.z = -m_Translate.z;
    out.m_Translate = out.m_Rotate * negative;
    out.m_Translate *= out.m_fScale;
}

// @fnv 0x008b42e0 - full inverse, not the rotation transpose at 004b4880.
void NiTransform::InvertTransform(NiTransform& dest) const
{
    m_Rotate.Inverse(dest.m_Rotate);
    dest.m_fScale = 1.0f / m_fScale;
    NiPoint3 negative;
    negative.x = -m_Translate.x;
    negative.y = -m_Translate.y;
    negative.z = -m_Translate.z;
    dest.m_Translate = dest.m_Rotate * negative;
    dest.m_Translate *= dest.m_fScale;
}

// @fnv 0x0062c250
NiTransform NiTransform::operator*(const NiTransform& other) const
{
    NiTransform result;
    result.m_fScale = m_fScale * other.m_fScale;
    result.m_Rotate = m_Rotate * other.m_Rotate;
    result.m_Translate = m_Rotate * other.m_Translate;
    result.m_Translate *= m_fScale;
    result.m_Translate += m_Translate;
    return result;
}
#undef XF_M3_ROW

inline void NiBinaryStream::Read(float* value)
{
    unsigned int size = sizeof(float);
    m_uiAbsoluteCurrentPos += m_pfnRead(this, value, sizeof(float), &size, 1);
}

inline void NiBinaryStream::Write(const void* value)
{
    unsigned int componentSize = sizeof(float);
    m_uiAbsoluteCurrentPos += m_pfnWrite(this, value, sizeof(float), &componentSize, 1);
}

// @fnv 0x00a86bf0
// pdb: NiTransform::MakeIdentity | NiTransform.obj | debug, call graph, medium
void NiTransform::ResetToIdentity()
{
    m_Rotate.MakeIdentity();
    m_Translate = NiPoint3::ZERO;
    m_fScale = 1.0f;
}

// @fnv 0x00a86c80
// pdb: NiTransform::LoadBinary | NiTransform.obj | retail, upstream name already matches, high
// pdb params: stream
void NiTransform::LoadBinary(NiStream& stream)
{
    m_Rotate.LoadBinary(stream);
    m_Translate.LoadBinary(stream);
    stream.m_pkIstr->Read(&m_fScale);
}

// 00a86c30 is shared by the standalone scene and the game. See
// NiTransform::operator!= in tools/x64/fnv_native_scene_stream.cpp.

// Writes the orientation, translation, and scale of the transform to the given NiStream.
// @fnv 0x00a86cd0
// pdb: NiTransform::SaveBinary | NiTransform.obj | retail, upstream name already matches, high
// pdb params: stream
void NiTransform::SaveBinary(NiStream* stream)
{
    m_Rotate.SaveBinary(*stream);
    m_Translate.SaveBinary(stream);
    stream->m_pkOstr->Write(static_cast<const void*>(&m_fScale));
}
