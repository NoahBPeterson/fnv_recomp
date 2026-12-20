#include "NiStream.h"
#include "NiCollisionObject.h"
#include "NiAVObject.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"

// @fnv 0x00a80fa0
NiCollisionObject::NiCollisionObject() : m_pkSceneObject(nullptr) {}

// @fnv 0x00a80fc0
NiCollisionObject::~NiCollisionObject() = default;

// The PC base slots 38 and 39 return without consuming the input (ret 4 / ret 8).
void NiCollisionObject::Initialize(void*) {}
void NiCollisionObject::UpdateCollideState(unsigned, unsigned) {}

// @fnv 0x00a80fd0
// pdb: NiCollisionObject::LoadBinary | NiCollisionObject.obj | debug, upstream name already matches, high
// pdb params: kStream
void NiCollisionObject::LoadBinary(NiStream& kStream)
{
    NiObject::LoadBinary(kStream);
    kStream.ReadLinkID();
}
// @fnv 0x00a80ff0
// pdb: NiCollisionObject::LinkObject | NiCollisionObject.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiCollisionObject::LinkObject(NiStream& kStream)
{
    NiObject::LinkObject(kStream);
    m_pkSceneObject = static_cast<NiAVObject*>(kStream.GetLoadedObject());
}
// @fnv 0x00a810b0
// pdb: NiCollisionObject::SetSceneGraphObject | NiCollisionObject.obj | debug, call graph (shared callers), medium
// pdb params: pkSceneObject
void NiCollisionObject::SetSceneObject(NiAVObject* object)
{
    m_pkSceneObject = object;
    if (object && object->m_spCollisionObject.m_pObject != this)
        object->AssignCollisionObject(this);
}
// @fnv 0x00a810d0
NiCollisionObject::NiCollisionObject(NiAVObject* apSceneObject) : m_pkSceneObject(apSceneObject)
{
    if (apSceneObject && apSceneObject->m_spCollisionObject.m_pObject != this)
        apSceneObject->AssignCollisionObject(this);
}

// @fnv 0x00a81010
// pdb: NiCollisionObject::RegisterStreamables | NiCollisionObject.obj | retail, upstream name already matches, high
// pdb params: kStream
bool NiCollisionObject::RegisterStreamables(NiStream& kStream)
{
    if (!NiObject::RegisterStreamables(kStream))
        return false;
    if (m_pkSceneObject != 0)
        m_pkSceneObject->RegisterStreamables(kStream);
    return true;
}

// @fnv 0x00a81040
// pdb: NiCollisionObject::SaveBinary | NiCollisionObject.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiCollisionObject::SaveBinary(NiStream& kStream)
{
    NiObject::SaveBinary(kStream);
    kStream.SaveLinkID(m_pkSceneObject);
}

// @fnv 0x00a81060
// pdb: NiCollisionObject::IsEqual | NiCollisionObject.obj | retail, upstream name already matches, high
// pdb params: pkObject
bool NiCollisionObject::IsEqual(NiObject* pkObject) const
{
    if (!NiObject::IsEqual(pkObject))
        return false;
    // PC 00a81060 compares presence against the argument, not its backlink.
    if (m_pkSceneObject && !pkObject)
        return false;
    if (!m_pkSceneObject && pkObject)
        return false;
    return true;
}

// @fnv 0x00a81100
// pdb: NiCollisionObject::GetViewerStrings | NiCollisionObject.obj | retail, upstream name already matches, high
// pdb params: pkStrings
void NiCollisionObject::GetViewerStrings(NiViewerStringsArray* pkStrings)
{
    NiObject::GetViewerStrings(pkStrings);
    AppendViewerString(*pkStrings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AddViewerStrings(pkStrings);
}

// @fnv 0x00a81160
// pdb: NiCollisionObject::AddViewerStrings | NiCollisionObject.obj | retail, string-set bridge, high
// pdb params: pkStrings
void NiCollisionObject::AddViewerStrings(NiViewerStringsArray* pkStrings)
{
    AppendViewerString(*pkStrings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*pkStrings, NiGetViewerString_00a7d5a0("m_pkSceneObject", m_pkSceneObject));
}
