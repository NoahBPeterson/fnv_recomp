#include "../../../../include/NiAmbientLight.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiSceneTypes.h"
#include "../../../../include/NiViewerStrings.h"

// PC 00a9b3a0 is the compiler-emitted scalar deleting destructor.
NiAmbientLight::NiAmbientLight()
{
    effectType = 0;
}

// @fnv 0x00a9b330
NiObject* NiAmbientLight::CreateObject()
{
    return new NiAmbientLight;
}

// @fnv 0x00a9b390
const NiRTTI* NiAmbientLight::GetRTTI() const
{
    return &NiSceneTypes::AmbientLight;
}

// @fnv 0x00a9b3d0
NiObject* NiAmbientLight::MakeClone(CloningProcess& process)
{
    auto* dest = new NiAmbientLight;
    NiLight::CopyMemberData(dest, process);
    return dest;
}

// @fnv 0x00a75c00
void NiAmbientLight::LoadBinary(NiStream& stream)
{
    NiLight::LoadBinary(stream);
}

// @fnv 0x00a9b360
void NiAmbientLight::LinkObject(NiStream& stream)
{
    NiLight::LinkObject(stream);
}

// @fnv 0x00a75c10
bool NiAmbientLight::RegisterStreamables(NiStream& stream)
{
    return NiLight::RegisterStreamables(stream);
}

// @fnv 0x00a9b370
void NiAmbientLight::SaveBinary(NiStream& stream)
{
    NiLight::SaveBinary(stream);
}

// @fnv 0x00a9b380
bool NiAmbientLight::IsEqual(NiObject* object) const
{
    return NiLight::IsEqual(object);
}

// @fnv 0x00a9b430
void NiAmbientLight::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiLight::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiSceneTypes::AmbientLight.m_pcName));
}
