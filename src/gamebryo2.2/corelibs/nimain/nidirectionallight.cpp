// gamebryo2.2/corelibs/nimain/nidirectionallight.cpp: NiDirectionalLight (8 functions)

#include "../../../../include/NiDirectionalLight.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiLight.h"
#include "../../../../include/NiSceneTypes.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiTPrimitiveArray.h"
#include "../../../../include/NiPoint3.h"

inline NiPoint3::NiPoint3(float a, float b, float c) : x(a), y(b), z(c)
{}

// @fnv 0x00a75c20
NiDirectionalLight::NiDirectionalLight() : m_kWorldDir(1.0f, 0.0f, 0.0f)
{
    effectType = 3;
}

// @fnv 0x00a75c70
// src: COMMUNITY 0x00a75c70
const NiRTTI* NiDirectionalLight::GetRTTI() const
{
    return &NiSceneTypes::DirectionalLight;
}

// PC 00a75c80 is the deleting destructor shared with NiPointLight.
// @fnv 0x00a75cb0
void NiDirectionalLight::UpdateWorldData(NiUpdateData& update)
{
    NiAVObject::UpdateWorldData(update);
    const auto& rotation = m_kWorld.m_Rotate.m_pEntry;
    m_kWorldDir.x = rotation[0][0];
    m_kWorldDir.y = rotation[1][0];
    m_kWorldDir.z = rotation[2][0];
    ++revID;
}

// @fnv 0x00a75d70
// src: XBOX_PDB 0x00a75d70
// pdb: NiDirectionalLight::GetViewerStrings | NiDirectionalLight.obj | retail, upstream name already matches, high
// pdb params: pStrings
void NiDirectionalLight::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiLight::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiSceneTypes::DirectionalLight.m_pcName));
}

// @fnv 0x00a75d50
NiObject* NiDirectionalLight::CreateObject()
{
    return new NiDirectionalLight;
}

// @fnv 0x00a75cf0
NiObject* NiDirectionalLight::MakeClone(CloningProcess& process)
{
    auto* dest = new NiDirectionalLight;
    NiLight::CopyMemberData(dest, process);
    dest->m_kWorldDir = m_kWorldDir;
    return dest;
}
