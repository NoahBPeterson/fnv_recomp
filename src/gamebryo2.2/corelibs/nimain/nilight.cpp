#include "../../../../include/NiSceneTypes.h"
// gamebryo2.2/corelibs/nimain/nilight.cpp: NiLight (11 functions)

#include "../../../../include/NiRenderer.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/BSStreamHeader.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiColor.h"
#include "../../../../include/NiDynamicEffect.h"
#include "../../../../include/NiLight.h"
#include "../../../../include/NiStream.h"

template <class T> inline void ReadBinaryValue(NiStream& stream, T& value)
{
    stream.m_pkIstr->Read(&value, sizeof(T));
}

inline NiColor::NiColor()
{
    static_cast<volatile float&>(r) = 0.0f;
    static_cast<volatile float&>(g) = 0.0f;
    static_cast<volatile float&>(b) = 0.0f;
}

// Loads the dimmer value and ambient, diffuse and specular colors from the stream after the base NiDynamicEffect data.
// @fnv 0x00a72080
// pdb: NiLight::LoadBinary | NiLight.obj | retail, upstream name already matches, high
// pdb params: stream
void NiLight::LoadBinary(NiStream& stream)
{
    NiDynamicEffect::LoadBinary(stream);
    ReadBinaryValue(stream, m_fDimmer);
    m_kAmb.LoadBinary(stream);
    m_kDiff.LoadBinary(stream);
    m_kSpec.LoadBinary(stream);
}

// @fnv 0x00a71ec0
void NiLight::CopyMemberData(NiLight* dest, CloningProcess& process)
{
    NiDynamicEffect::CopyMemberData(dest, process);
    dest->m_fDimmer = m_fDimmer;
    dest->m_kAmb = m_kAmb;
    dest->m_kDiff = m_kDiff;
    dest->m_kSpec = m_kSpec;
}

// @fnv 0x00a72000
const NiRTTI* NiLight::GetRTTI() const
{
    return &NiSceneTypes::Light;
}

// @fnv 0x00a72010
NiLight::~NiLight()
{
    if (auto* renderer = NiRenderer::ms_pRenderer)
        renderer->PurgeEffect(this);
}

// @fnv 0x00a72160
// pdb: NiLight::IsEqual | NiLight.obj | retail, upstream name already matches, high
// pdb params: pObject
// pdb locals: pLight
bool NiLight::IsEqual(NiObject* pObject) const
{
    const auto* light = static_cast<const NiLight*>(pObject);
    auto equal = [](const NiColor& a, const NiColor& b) {
        return a.r == b.r && a.g == b.g && a.b == b.b;
    };
    return NiDynamicEffect::IsEqual(pObject) && m_fDimmer == light->m_fDimmer &&
           equal(m_kAmb, light->m_kAmb) && equal(m_kDiff, light->m_kDiff) && equal(m_kSpec, light->m_kSpec);
}

// @fnv 0x00a721e0
// pdb: NiLight::GetViewerStrings | NiLight.obj | retail, string-set bridge, high
// pdb params: pStrings
void NiLight::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiDynamicEffect::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiSceneTypes::Light.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fDimmer", m_fDimmer));
    AppendViewerString(*strings, m_kAmb.GetViewerString("m_kAmb"));
    AppendViewerString(*strings, m_kDiff.GetViewerString("m_kDiff"));
    AppendViewerString(*strings, m_kSpec.GetViewerString("m_kSpec"));
}

// Initializes the base and colors, clears the material pointer, and sets the dimmer and colors to 1.0f.
// @fnv 0x00a71f60
// pdb: NiLight::NiLight | NiLight.obj | retail, upstream name already matches, high
NiLight::NiLight()
{
    m_pMaterialData = 0;
    static_cast<volatile float&>(m_fDimmer) = 1.0f;
    static_cast<volatile float&>(m_kAmb.r) = 1.0f;
    static_cast<volatile float&>(m_kAmb.g) = 1.0f;
    static_cast<volatile float&>(m_kAmb.b) = 1.0f;
    static_cast<volatile float&>(m_kDiff.r) = 1.0f;
    static_cast<volatile float&>(m_kDiff.g) = 1.0f;
    static_cast<volatile float&>(m_kDiff.b) = 1.0f;
    static_cast<volatile float&>(m_kSpec.r) = 1.0f;
    static_cast<volatile float&>(m_kSpec.g) = 1.0f;
    static_cast<volatile float&>(m_kSpec.b) = 1.0f;
}

// @fnv 0x00a720f0
// pdb: NiLight::SaveBinary | NiLight.obj | retail, upstream name already matches, high
// pdb params: stream
void NiLight::SaveBinary(NiStream& stream)
{
    NiDynamicEffect::SaveBinary(stream);
    stream.m_pkOstr->Write(static_cast<const void*>(&m_fDimmer), 4);
    m_kAmb.SaveBinary(stream);
    m_kDiff.SaveBinary(stream);
    m_kSpec.SaveBinary(stream);
}

// @fnv 0x00a71f50
// pdb: NiLight::LinkObject | NiLight.obj | debug, upstream name already matches, high
// pdb params: stream
void NiLight::LinkObject(NiStream& stream)
{
    NiDynamicEffect::LinkObject(stream);
}

// @fnv 0x00a90010
bool NiLight::RegisterStreamables(NiStream& stream)
{
    return NiDynamicEffect::RegisterStreamables(stream);
}
