#include "../../../../include/NiSceneTypes.h"
#include "../../../../include/NiViewerStrings.h"

// src/gamebryo2.2/corelibs/nimain/nipointlight.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nipointlight.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiObject.h"
#include "../../../../include/NiPointLight.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiBinaryStream.h"
#include <initializer_list>

// @fnv 0x00a7d730
// src: XBOX_PDB 0x00a7d730
// pdb: NiPointLight::IsEqual | NiPointLight.obj | retail, object-file run extension, low
// pdb params: pObject
// pdb locals: pLight
bool NiPointLight::IsEqual(NiObject* object) const
{
    if (!NiLight::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiPointLight*>(object);
    return m_fAtten0 == other->m_fAtten0 && m_fAtten1 == other->m_fAtten1 && m_fAtten2 == other->m_fAtten2;
}

// @fnv 0x00a7d790
// src: COMMUNITY 0x00a7d790
const NiRTTI* NiPointLight::GetRTTI() const
{
    return &NiSceneTypes::PointLight;
}

// @fnv 0x00a7d7a0
// src: XBOX_PDB 0x00a7d7a0
void NiPointLight::UpdateWorldData(NiUpdateData& update)
{
    NiAVObject::UpdateWorldData(update);
    ++revID;
}

// @fnv 0x00a7d670
NiPointLight::NiPointLight() : m_fAtten0(0.0f), m_fAtten1(1.0f), m_fAtten2(0.0f)
{
    effectType = 2;
}

// @fnv 0x00a7d6e0
NiObject* NiPointLight::CreateObject()
{
    return new NiPointLight;
}

// @fnv 0x00a7d6a0
void NiPointLight::CopyMemberData(NiPointLight* dest, CloningProcess& process)
{
    NiLight::CopyMemberData(dest, process);
    dest->m_fAtten0 = m_fAtten0;
    dest->m_fAtten1 = m_fAtten1;
    dest->m_fAtten2 = m_fAtten2;
}

// @fnv 0x00a7d7c0
NiObject* NiPointLight::MakeClone(CloningProcess& process)
{
    auto* clone = new NiPointLight;
    CopyMemberData(clone, process);
    return clone;
}

// @fnv 0x00a7d840
void NiPointLight::LoadBinary(NiStream& stream)
{
    NiLight::LoadBinary(stream);
    for (auto* value : {&m_fAtten0, &m_fAtten1, &m_fAtten2})
    {
        auto* input = stream.m_pkIstr;
        unsigned int size = sizeof(float);
        input->m_uiAbsoluteCurrentPos += input->m_pfnRead(input, value, sizeof(float), &size, 1);
    }
}

// @fnv 0x00a7d8d0
void NiPointLight::SaveBinary(NiStream& stream)
{
    NiLight::SaveBinary(stream);
    for (auto* value : {&m_fAtten0, &m_fAtten1, &m_fAtten2})
    {
        auto* output = stream.m_pkOstr;
        unsigned int size = sizeof(float);
        output->m_uiAbsoluteCurrentPos += output->m_pfnWrite(output, value, sizeof(float), &size, 1);
    }
}

// @fnv 0x00a7d960
// pdb: NiPointLight::GetViewerStrings | NiPointLight.obj | retail, string-set bridge, high
// pdb params: pStrings
void NiPointLight::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiLight::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiSceneTypes::PointLight.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fAtten0", m_fAtten0));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fAtten1", m_fAtten1));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fAtten2", m_fAtten2));
}
