// Common Gamebryo object base, implemented in the niLODData matching unit.
#include "NiBinaryStream.h"
#include "NiFixedString.h"
#include "NiPointer.h"
#include "NiAlphaAccumulator.h"
#include "NiRTTI.h"
#include "NiStream.h"
#include "NiTPrimitiveArray.h"
#include "NiCloningProcess.h"
#include "NiTPointerMap.h"
#include "NiViewerStrings.h"
#include "NiShadeProperty.h"
#include "NiAlphaProperty.h"
#include "NiVertexColorProperty.h"
#include "NiZBufferProperty.h"
#include "NiSpecularProperty.h"
#include "fnv_startup_scene.h"
#include "fnv_native_allocator.h"
#include <cstring>

void AppendViewerString(NiViewerStringsArray& strings, const char* text)
{
    const unsigned size = strings.m_usSize;
    if (size == strings.m_usMaxSize)
    {
        const unsigned requested = size + (strings.m_usGrowBy ? strings.m_usGrowBy : 1);
        const auto capacity = requested > 0xffffu ? 0xffffu : requested;
        if (capacity == size)
        {
            _NiFree_00aa10f0(const_cast<char*>(text));
            return;
        }
        auto* next = static_cast<const char**>(_NiMalloc_00aa1070(static_cast<unsigned>(capacity * sizeof(const char*))));
        if (!next)
        {
            _NiFree_00aa10f0(const_cast<char*>(text));
            return;
        }
        if (size)
            std::memcpy(next, strings.m_pBase, size * sizeof(*next));
        _NiFree_00aa10f0(strings.m_pBase);
        strings.m_pBase = next;
        strings.m_usMaxSize = static_cast<unsigned short>(capacity);
    }
    strings.m_pBase[strings.m_usSize++] = text;
    if (text)
        ++strings.m_usESize;
}

const NiRTTI NiObject::ms_RTTI("NiObject", nullptr);
// PC initialization: 00fb6680, 00fb6660, 00fb65b0. Keep the descriptors
// together with NiObject so every consumer sees one chain of type identities.
const NiRTTI NiAccumulator::ms_kRTTI("NiAccumulator", &NiObject::ms_RTTI);
const NiRTTI NiBackToFrontAccumulator::ms_kRTTI("NiBackToFrontAccumulator", &NiAccumulator::ms_kRTTI);
const NiRTTI NiAlphaAccumulator::ms_kRTTI("NiAlphaAccumulator", &NiBackToFrontAccumulator::ms_kRTTI);
// PC descriptors 0x011f4304, 0x011f4420 and 0x011f5ae0.
const NiRTTI FnvStartup::NiObjectNETRTTI("NiObjectNET", &NiObject::ms_RTTI);
const NiRTTI NiProperty::ms_RTTI("NiProperty", &FnvStartup::NiObjectNETRTTI);
const NiRTTI NiAlphaProperty::ms_RTTI("NiAlphaProperty", &NiProperty::ms_RTTI);
// PC 011f4430, 011f443c and 011f5ecc all have the same parent (011f4420).
// @fnv 0x00fb5730
const NiRTTI NiVertexColorProperty::ms_RTTI("NiVertexColorProperty", &NiProperty::ms_RTTI);
// @fnv 0x00fb5760
const NiRTTI NiZBufferProperty::ms_RTTI("NiZBufferProperty", &NiProperty::ms_RTTI);
// @fnv 0x00fb6320
const NiRTTI NiSpecularProperty::ms_RTTI("NiSpecularProperty", &NiProperty::ms_RTTI);
const NiRTTI NiShadeProperty::ms_RTTI("NiShadeProperty", &NiProperty::ms_RTTI);

// @fnv 0x00439280
const NiRTTI* NiProperty::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x004392e0
const NiRTTI* NiAlphaProperty::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a81450
const NiRTTI* NiShadeProperty::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a5f200
const NiRTTI* NiVertexColorProperty::GetRTTI() const { return &ms_RTTI; }
// @fnv 0x00a5f4f0
const NiRTTI* NiZBufferProperty::GetRTTI() const { return &ms_RTTI; }
// @fnv 0x00a950d0
const NiRTTI* NiSpecularProperty::GetRTTI() const { return &ms_RTTI; }

NiObject::NiObject() = default; // 0x00a5d3a0: use the compiler's native vtable.
NiObject::~NiObject() = default; // 0x00a5d3d0: only the refcounted base needs teardown.
void NiObject::FUN_00a5d3d0() { NiObject::~NiObject(); }
const NiRTTI* NiObject::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x006532c0
bool NiObject::IsKindOfType(const NiRTTI* wanted) const
{
    for (auto* type = GetRTTI(); type; type = type->m_pkBaseRTTI)
        if (type == wanted)
            return true;
    return false;
}

// @fnv 0x00653290
NiObject* NiObject::DynamicCast(const NiRTTI* wanted)
{
    return IsKindOfType(wanted) ? this : nullptr;
}

// The exact same null-query body (0x00acbb70) is shared by these PC slots.
NiNode* NiObject::IsSceneNode() const { return nullptr; }
BSFadeNode* NiObject::IsFadeNode() const { return nullptr; }
BSMultiBoundNode* NiObject::IsMultiBoundNode() const { return nullptr; }
NiGeometry* NiObject::IsGeometry() const { return nullptr; }
NiTriBasedGeom* NiObject::IsTriBasedGeometry() const { return nullptr; }
NiTriStrips* NiObject::IsTriStrips() const { return nullptr; }
NiTriShape* NiObject::IsTriShape() const { return nullptr; }
BSSegmentedTriShape* NiObject::IsSegmentedTriShape() const { return nullptr; }
BSResizableTriShape* NiObject::IsResizableTriShape() const { return nullptr; }
NiParticles* NiObject::IsParticlesGeom() const { return nullptr; }
NiLines* NiObject::IsLineGeometry() const { return nullptr; }
bhkNiCollisionObject* NiObject::IsBhkNiCollisionObject() const { return nullptr; }
bhkBlendCollisionObject* NiObject::IsBhkBlendCollisionObject() const { return nullptr; }
bhkRigidBody* NiObject::IsBhkRigidBody() const { return nullptr; }
bhkLimitedHingeConstraint* NiObject::IsBhkLimitedHingeConstraint() const { return nullptr; }
NiControllerManager* NiObject::IsControllerManager() const { return nullptr; }

NiObject* NiObject::MakeClone(CloningProcess&) { return this; } // 0x00a44840
bool NiObject::RegisterStreamables(NiStream& stream) { return stream.RegisterSaveObject(this); } // 0x00a5d2f0
void NiObject::LoadBinary(NiStream& stream)
{
    // PC 0x00a5d610. Only these older NIF versions store a base group ID.
    if (stream.m_uiNifFileVersion >= 0x05000006 && stream.m_uiNifFileVersion < 0x0a010072)
    {
        auto* input = stream.m_pkIstr;
        unsigned groupId = 0;
        unsigned width = sizeof(groupId);
        const auto read = input->m_pfnRead(input, &groupId, width, &width, 1);
        input->m_uiAbsoluteCurrentPos += read;
        if (read == sizeof(groupId) && groupId < stream.m_kGroups.m_usSize)
            SetGroup(stream.GetObjectGroup(groupId));
    }
}

void NiObject::LinkObject(NiStream&) {}     // 0x00a89af0
void NiObject::SaveBinary(NiStream&) {}     // 0x00a89af0
void NiObject::PostLinkObject(NiStream&) {} // 0x00a89af0
void NiObject::SetGroup(NiObjectGroup*) {}  // 0x00a89af0
void NiObject::SetObjectBound(NiBound*) {}  // 0x004534f0
void NiObject::AddViewerStrings(NiViewerStringsArray*) {} // 0x004534f0
bool NiObject::StreamCanSkip() { return false; } // 0x00ee8990
const NiRTTI* NiObject::GetStreamableRTTI() { return GetRTTI(); } // 0x00a5d310
const NiRTTI* NiObject::QueryRTTI() { return GetRTTI(); }
NiObjectGroup* NiObject::GetGroup() { return nullptr; } // 0x00e7cd40
unsigned NiObject::GetBlockAllocationSize() { return 0; } // 0x00e7cd40

bool NiObject::IsEqual(NiObject* other) const
{
    return other && std::strcmp(GetRTTI()->m_pcName, other->GetRTTI()->m_pcName) == 0;
}

void NiObject::GetViewerStrings(NiViewerStringsArray* strings)
{
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d5a0("this", this));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiRefCount", m_uiRefCount));
}

void AppendNativeViewerTitle(NiViewerStringsArray* strings, const NiRTTI& type)
{
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(type.m_pcName));
}

void AppendNativeViewerText(NiViewerStringsArray* strings, const char* field, const char* value)
{
    if (auto* text = NiGetViewerString_00a7d5e0(field, value))
        AppendViewerString(*strings, text);
}

namespace {
// PC 00A53C30 and 00B63170 return key presence independently of the value.
template <class Value>
bool GetCloneEntry(NiTPointerMap<const NiObject*, Value>* map, const NiObject* key, Value& result)
{
    const auto bucket = map->KeyToHashIndex(key);
    for (auto* item = map->m_ppkHashTable[bucket]; item; item = item->m_pkNext)
        if (map->IsKeysEqual(key, item->m_key)) {
            result = item->m_val;
            return true;
        }
    return false;
}

// 0x00b57ea0 (clone pointer) and 0x00a5d320 (processed flag): dispatch
// through the map's own hashing, initialization and allocation policy.
template <class Value>
void SetCloneEntry(NiTPointerMap<const NiObject*, Value>* map, const NiObject* key, Value value)
{
    const auto bucket = map->KeyToHashIndex(key);
    for (auto* item = map->m_ppkHashTable[bucket]; item; item = item->m_pkNext)
        if (map->IsKeysEqual(key, item->m_key))
        {
            item->m_val = value;
            return;
        }
    auto* item = map->NewItem();
    map->SetValue(item, key, value);
    item->m_pkNext = map->m_ppkHashTable[bucket];
    map->m_ppkHashTable[bucket] = item;
    ++map->m_kItemCount.m_uiCount;
}
}

// PC 00a53c30. A stored null pointer is a hit, not an invitation to clone.
bool NiObject::FindClone(CloningProcess& cloning, NiObject*& result) const
{
    return LookupClone(this, cloning, result);
}

// A bone link is a map key, not a receiver: a root or bone can be null.
bool NiObject::LookupClone(const NiObject* key, CloningProcess& cloning, NiObject*& result)
{
    return GetCloneEntry(cloning.m_pCloneMap, key, result);
}

bool NiObject::HasProcessedClone(const NiObject* key, CloningProcess& cloning)
{
    bool flag;
    return GetCloneEntry(cloning.m_pProcessMap, key, flag);
}

// @fnv 0x00a5d3f0
// Unlike CloneObject (00a5d2c0), a miss only calls MakeClone. The
// destination registers itself during CopyMemberData before recursion.
NiObject* NiObject::CreateSharedClone(CloningProcess& cloning)
{
    NiObject* existing;
    return FindClone(cloning, existing) ? existing : MakeClone(cloning);
}

// 0x00a5d450: record this object and its clone, not a processed flag.
void NiObject::CopyMemberData(NiObject* copy, CloningProcess& cloning)
{
    SetCloneEntry(cloning.m_pCloneMap, this, copy);
}

void NiObject::ProcessClone(CloningProcess& cloning)
{
    SetCloneEntry(cloning.m_pProcessMap, this, true);
}
