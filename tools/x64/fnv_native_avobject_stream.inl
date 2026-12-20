// PC NiAVObject streaming. Never dispatch by a copied x86 vtable slot.
#include "NiCollisionObject.h"
#include "NiProperty.h"
#include "NiAVObjectPropertyLink.h"
#include "NiPropertyState.h"
#include "RecursiveSpinLock.h"
#include "NiTListItem.h"
#include "fnv_native_stream_bytes.h"

void _NiFree_00aa10f0(void*);

namespace {
using PropertyLink = NiTListItem<NiPointer<NiProperty>>;

void FreeProperties(NiAVObject& object)
{
    auto& list = object.m_kPropertyList;
    while (list.m_pkHead) {
        auto* next = list.m_pkHead->m_pkNext;
        list.m_pkHead->~PropertyLink();
        _NiFree_00aa10f0(list.m_pkHead);
        list.m_pkHead = next;
    }
    list.m_pkTail = nullptr;
    list.m_kItemCount.m_uiCount = 0;
}
}

NiAVObject::~NiAVObject()
{
    FreeProperties(*this);
    _NiFree_00aa10f0(m_kWorldBound);
}

// @fnv 0x0062bc90
void NiAVObject::AssignCollisionObject(NiCollisionObject* collision)
{
    m_spCollisionObject = collision;
    auto* attached = m_spCollisionObject.m_pObject;
    if (attached && attached->m_pkSceneObject != this)
        attached->SetSceneObject(this);
}

// @fnv 0x00a5abe0
void __stdcall NiAVObject::CloneProperties(NiAVObject* dest,
    const NiTPointerList<NiPointer<NiProperty>>& list, CloningProcess& process)
{
    NiPropertyState::ms_kPropertyLock.Lock(nullptr);
    struct UnlockOnExit {
        ~UnlockOnExit() { NiPropertyState::ms_kPropertyLock.Unlock(); }
    } unlock;

    // The PC walks backwards and prepends. Repeated types must keep
    // their original order; a shared clone can have a different type.
    for (auto* link = list.m_pkTail; link; ) {
        auto* source = link->m_element.m_pObject;
        link = link->m_pkPrev;
        if (!source || static_cast<int>(source->GetType()) >= NiProperty::COUNT)
            continue;
        auto* copy = static_cast<NiProperty*>(source->CreateSharedClone(process));
        if (static_cast<int>(copy->GetType()) >= NiProperty::COUNT)
            continue;
        NiPointer<NiProperty> retained(copy);
        AddPropertyLink(*dest, *copy);
    }
}

// @fnv 0x00a5ac90
void NiAVObject::CopyMembers_00a5ac90(NiAVObject* dest, CloningProcess& process)
{
    NiObjectNET::CopyMemberData(dest, process);
    dest->m_uFlags = m_uFlags | 0x80000u;
    dest->m_kLocal = m_kLocal;
    if (m_kPropertyList.m_kItemCount.m_uiCount)
        CloneProperties(dest, m_kPropertyList, process);
    if (auto* collision = m_spCollisionObject.m_pObject)
        dest->AssignCollisionObject(static_cast<NiCollisionObject*>(collision->MakeClone(process)));
}

void NiAVObject::LoadBinary(NiStream& stream)
{
    NiObjectNET::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x05000013)
        throw std::runtime_error("Legacy embedded NIF collision data is not ported");
    if (stream.m_BSStreamHeader.uiVersion < 28) {
        unsigned short flags = 0;
        FnvStartup::ReadStreamValue(stream, flags);
        m_uFlags = flags;
    } else {
        FnvStartup::ReadStreamValue(stream, m_uFlags);
    }
    FnvStartup::ReadStreamValue(stream, m_kLocal.m_Translate.x);
    FnvStartup::ReadStreamValue(stream, m_kLocal.m_Translate.y);
    FnvStartup::ReadStreamValue(stream, m_kLocal.m_Translate.z);
    for (auto& row : m_kLocal.m_Rotate.m_pEntry)
        for (auto& value : row)
            FnvStartup::ReadStreamValue(stream, value);
    FnvStartup::ReadStreamValue(stream, m_kLocal.m_fScale);
    stream.ReadLinkArray();
    stream.ReadLinkID();
    if (stream.m_uiNifFileVersion < 0x0a000102) {
        stream.m_usNiAVObjectFlags = static_cast<unsigned short>(m_uFlags);
        m_uFlags &= 0x3f;
    }
    if (stream.m_uiNifFileVersion < 0x14000004)
        m_uFlags &= ~0x40u;
    m_uFlags = (m_uFlags & ~0x10u) | 0x8000e;
}

void NiAVObject::LinkObject(NiStream& stream)
{
    NiObjectNET::LinkObject(stream);
    FreeProperties(*this);
    const auto count = stream.GetLinkID();
    for (unsigned i = 0; i < count; ++i) {
        auto* reference = stream.GetLoadedObject();
        if (!reference)
            continue;
        auto* property = dynamic_cast<NiProperty*>(reference);
        if (!property)
            throw std::runtime_error("NIF property reference has the wrong type");
        AddPropertyLink(*this, *property);
    }
    auto* reference = stream.GetLoadedObject();
    auto* collision = dynamic_cast<NiCollisionObject*>(reference);
    if (reference && !collision)
        throw std::runtime_error("NIF collision reference has the wrong type");
    m_spCollisionObject = collision;
}

// @fnv 0x00a59f00
bool NiAVObject::RegisterStreamables(NiStream& stream)
{
    if (!NiObjectNET::RegisterStreamables(stream))
        return false;
    for (auto* link = m_kPropertyList.m_pkHead; link; link = link->m_pkNext)
        if (auto* property = link->m_element.m_pObject)
            property->RegisterStreamables(stream);
    if (auto* collision = m_spCollisionObject.m_pObject)
        collision->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a5a900
void NiAVObject::SaveBinary(NiStream& stream)
{
    NiObjectNET::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_uFlags);
    FnvStartup::WriteStreamValue(stream, m_kLocal.m_Translate.x);
    FnvStartup::WriteStreamValue(stream, m_kLocal.m_Translate.y);
    FnvStartup::WriteStreamValue(stream, m_kLocal.m_Translate.z);
    for (const auto& row : m_kLocal.m_Rotate.m_pEntry)
        for (float value : row)
            FnvStartup::WriteStreamValue(stream, value);
    FnvStartup::WriteStreamValue(stream, m_kLocal.m_fScale);
    FnvStartup::WriteStreamValue(stream, m_kPropertyList.m_kItemCount.m_uiCount);
    for (auto* link = m_kPropertyList.m_pkTail; link; link = link->m_pkPrev)
        stream.SaveLinkID(link->m_element.m_pObject);
    stream.SaveLinkID(m_spCollisionObject.m_pObject);
}

NiAVObject* NiAVObject::GetObjectByName(const NiFixedString& name) const
{
    return name.m_kHandle && m_kName.m_kHandle == name.m_kHandle ? const_cast<NiAVObject*>(this) : nullptr;
}
