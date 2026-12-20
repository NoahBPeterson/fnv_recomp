// PC NiObjectNET stream slots 19 and 20: the extra-data link array comes
// before the single controller link.
#include "NiExtraData.h"
#include "NiCloningProcess.h"
#include <climits>
#include "NiAlphaProperty.h"
#include "NiShadeProperty.h"
#include "NiTimeController.h"
#include "NiRTTI.h"
#include "fnv_native_stream_bytes.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <new>

void* _NiMalloc_00aa1070(unsigned);
void _NiFree_00aa10f0(void*);

// PC 0x00439260 / 0x004392c0: NiProperty adds no members. Its base
// initializes and releases the name, controller and extra data.
NiProperty::NiProperty() = default;
NiProperty::~NiProperty() = default;

// 0x004391c0: blending and testing off, source 6, destination 7,
// test mode and reference zero. Do not touch the trailing alignment byte.
NiAlphaProperty::NiAlphaProperty() : m_uFlags((6u << 1) | (7u << 5)), m_ucAlphaTestRef(0) {}
// 0x00439320: only the base needs destruction.
NiAlphaProperty::~NiAlphaProperty() = default;

// PC 011f4404 and 011f4410: the transient billboard-clone flag is not
// part of any instance, nor does it change the shared default.
unsigned char NiAlphaProperty::ms_bForceClone;

// The Win32 tree and effects units call these three members out of line.
// Use NiPointer's reference-counting bodies for all three (633c90/45cec0/559450).
template NiPointer<NiAlphaProperty>::NiPointer(NiAlphaProperty*);
template NiPointer<NiAlphaProperty>::~NiPointer();
template NiPointer<NiAlphaProperty>::operator NiAlphaProperty*() const;

NiPointer<NiAlphaProperty> NiAlphaProperty::ms_pDefaultProperty;

NiAlphaProperty* NiAlphaProperty::GetDefault()
{
    return ms_pDefaultProperty;
}

// @fnv 0x00a5ceb0
NiObject* NiAlphaProperty::CreateObject()
{
    return new NiAlphaProperty;
}

// @fnv 0x00a5cef0
void NiAlphaProperty__SDMInit()
{
    NiAlphaProperty::ms_pDefaultProperty = new NiAlphaProperty;
}

// @fnv 0x00a5cf60
void NiAlphaProperty__SDMShutdown()
{
    NiAlphaProperty::ms_pDefaultProperty = nullptr;
}

// @fnv 0x00a5ce30
NiObject* NiAlphaProperty::MakeClone(CloningProcess& cloning)
{
    if (!m_spControllers && !ms_bForceClone)
    {
        // Even a shared property must be discoverable in the clone map.
        NiObject::CopyMemberData(this, cloning);
        return this;
    }
    auto* copy = new NiAlphaProperty;
    NiObjectNET::CopyMemberData(copy, cloning);
    copy->m_uFlags = m_uFlags;
    copy->m_ucAlphaTestRef = m_ucAlphaTestRef;
    return copy;
}

// @fnv 0x00a5cb10
bool NiAlphaProperty::IsEqual(NiObject* object) const
{
    if (!NiProperty::IsEqual(object))
        return false;
    auto* other = static_cast<NiAlphaProperty*>(object);
    // The two high bits are copied and streamed, but not compared.
    return ((m_uFlags ^ other->m_uFlags) & 0x3fff) == 0 &&
           m_ucAlphaTestRef == other->m_ucAlphaTestRef;
}

// Calls NiObject::ProcessClone, then ProcessClone on each extra data entry and on the time controller.
// @fnv 0x00a5b8f0
// pdb: NiObjectNET::ProcessClone | NiObjectNET.obj | retail, upstream name already matches, high
// pdb params: kCloning
// pdb locals: i, pkExtra
void NiObjectNET::ProcessClone(CloningProcess& kCloning)
{
    NiObject::ProcessClone(kCloning);

    for (unsigned short i = 0; i < m_usExtraDataSize; ++i)
    {
        NiExtraData* pExtraData = m_ppkExtra[i];
        if (pExtraData)
            pExtraData->ProcessClone(kCloning);
    }

    NiTimeController* pController = m_spControllers;
    if (pController)
        pController->ProcessClone(kCloning);
}

// @fnv 0x00a5c290
// pdb: NiObjectNET::CopyMembers | NiObjectNET.obj
void NiObjectNET::CopyMemberData(NiObjectNET* pkDest, CloningProcess& kCloning)
{
    // Register first so recursive clones can find this destination.
    NiObject::CopyMemberData(pkDest, kCloning);

    if (kCloning.m_eCloneCopyMode == COPY_EXACT)
        pkDest->SetName(m_kName);
    else if (kCloning.m_eCloneCopyMode == COPY_UNIQUE && m_kName.m_kHandle)
    {
        const size_t length = strlen(m_kName.m_kHandle);
        if (length <= UINT_MAX - 2)
        {
            auto* name = static_cast<char*>(_NiMalloc_00aa1070(static_cast<unsigned>(length + 2)));
            if (name)
            {
                memcpy(name, m_kName.m_kHandle, length);
                name[length] = kCloning.m_cAppendChar;
                name[length + 1] = '\0';
                pkDest->SetName(NiFixedString(static_cast<const char*>(name)));
                _NiFree_00aa10f0(name);
            }
        }
    }

    for (unsigned short i = 0; i < m_usExtraDataSize; ++i)
    {
        NiExtraData* extra = m_ppkExtra[i];
        if (extra && extra->IsCloneable())
            pkDest->AddExtraData(static_cast<NiExtraData*>(extra->MakeClone(kCloning)));
    }

    if (m_spControllers)
    {
        auto* replacement = static_cast<NiTimeController*>(m_spControllers->MakeClone(kCloning));
        if (pkDest->m_spControllers != replacement)
        {
            if (pkDest->m_spControllers)
                pkDest->m_spControllers->NiRefObject::DecRefCount();
            pkDest->m_spControllers = replacement;
            if (replacement)
                replacement->NiRefObject::IncRefCount();
        }
    }
}

#include "fnv_native_objectnet_postlink.inl"

namespace {
// A5BDD0 and A5BE90 both use signed 16-bit bounds and compare the
// difference of the interned handles, never their text.
int FindExtraDataIndex(const NiObjectNET& object, const NiFixedString& key)
{
    if (key.m_kHandle == NiGlobalStringTable::ms_pcEmptyString)
        return -1;
    short first = 0;
    short last = static_cast<short>(object.m_usExtraDataSize - 1);
    while (first <= last) {
        const int middle = (first + last) >> 1;
        auto* extra = object.m_ppkExtra[middle];
        const auto diff = static_cast<std::intptr_t>(reinterpret_cast<std::uintptr_t>(key.m_kHandle) -
            reinterpret_cast<std::uintptr_t>(extra->m_kName.m_kHandle));
        if (!diff)
            return middle;
        if (diff > 0)
            first = static_cast<short>(middle + 1);
        else
            last = static_cast<short>(middle - 1);
    }
    return -1;
}

NiExtraData* LookupExtraData(const NiObjectNET& object, const NiFixedString& key)
{
    const int index = FindExtraDataIndex(object, key);
    return index < 0 ? nullptr : object.m_ppkExtra[index];
}
}

NiExtraData* NiObjectNET::GetExtraData(const NiFixedString& key)
{
    std::lock_guard<std::recursive_mutex> lock(ExtraDataLock());
    return LookupExtraData(*this, key);
}

NiPointer<NiExtraData> NiObjectNET::FindExtraData(const NiFixedString& key)
{
    std::lock_guard<std::recursive_mutex> lock(ExtraDataLock());
    // Pin the reference before unlocking so removal cannot free it while
    // the Tile helper reads the payload.
    return NiPointer<NiExtraData>(LookupExtraData(*this, key));
}

NiExtraData* NiAVObject::GetExtraData(const NiFixedString& key)
{
    return NiObjectNET::GetExtraData(key);
}

NiExtraData* NiAVObject::FUN_00a5bdd0(const NiFixedString& key)
{
    return NiObjectNET::GetExtraData(key);
}

// @fnv 0x00a5be90
bool NiObjectNET::RemoveExtraData(const NiFixedString& key)
{
    std::lock_guard<std::recursive_mutex> lock(ExtraDataLock());
    const int index = FindExtraDataIndex(*this, key);
    if (index < 0)
        return false;
    DeleteExtraData(static_cast<unsigned short>(index));
    return true;
}

// @fnv 0x00a5c080
void NiObjectNET::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0500000b)
        throw std::runtime_error("Legacy linked-list NIF metadata is not ported");
    if (stream.m_uiNifFileVersion < 0x14010001)
        stream.ReadFixedString(m_kName);
    else
        stream.ReadStringTableEntry(m_kName);
    stream.ReadLinkArray();
    stream.ReadLinkID();
}

// PC 0x00a5d7f0. Before 10.0.1.2 the property owns the flags word.
// It is distinct from the time controller word at the previous offset.
void NiProperty::LoadBinary(NiStream& stream)
{
    NiObjectNET::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a000102)
        FnvStartup::ReadStreamValue(stream, stream.m_usNiPropertyFlags);
}

// PC 0x00a5cf90. Mask only the legacy, inherited flags; newer NIFs
// store the entire word and the test reference together on the alpha block.
void NiAlphaProperty::LoadBinary(NiStream& stream)
{
    NiProperty::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a000102)
        m_uFlags = stream.m_usNiPropertyFlags & 0x3fff;
    else
        FnvStartup::ReadStreamValue(stream, m_uFlags);
    FnvStartup::ReadStreamValue(stream, m_ucAlphaTestRef);
}

// 0x00a5d020: the writer always emits the full flags and the test reference.
void NiAlphaProperty::SaveBinary(NiStream& stream)
{
    NiObjectNET::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_uFlags);
    FnvStartup::WriteStreamValue(stream, m_ucAlphaTestRef);
}

// NiShadeProperty vtable 0x0109e274, slots 19-22 on the PC.
// 0x00a95190 is shared with NiDitherProperty, but reads this object's flags.
void NiShadeProperty::LoadBinary(NiStream& stream)
{
    NiProperty::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a000102)
        m_uFlags = stream.m_usNiPropertyFlags & 1;
    else
        FnvStartup::ReadStreamValue(stream, m_uFlags);
}

void NiShadeProperty::LinkObject(NiStream& stream)
{
    // 0x00a950c0 -> 0x00a47360 -> 0x00a5c0e0
    NiObjectNET::LinkObject(stream);
}

bool NiShadeProperty::RegisterStreamables(NiStream& stream)
{
    // 0x00a99e40 -> 0x00a62130 -> 0x00a5c180
    return NiObjectNET::RegisterStreamables(stream);
}

void NiShadeProperty::SaveBinary(NiStream& stream)
{
    // 0x00a815c0: the output format always has a separate word.
    NiObjectNET::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_uFlags);
}

// @fnv 0x00a5c0e0
void NiObjectNET::LinkObject(NiStream& stream)
{
    NiObject::LinkObject(stream);
    const auto count = stream.GetLinkID();
    if (count > 0xffffu)
        throw std::length_error("NIF extra-data array exceeds the object layout");
    // Reserve for the serialized IDs, including nulls and duplicates. The PC
    // loads into a new object; don't shrink below live entries on a relink.
    if (count >= m_usExtraDataSize)
        SetExtraDataSize(static_cast<unsigned short>(count));
    for (unsigned i = 0; i < count; ++i)
        if (auto* reference = stream.GetLoadedObject()) {
            auto* extra = dynamic_cast<NiExtraData*>(reference);
            if (!extra)
                throw std::runtime_error("NIF extra-data reference has the wrong type");
            AddExtraData(extra);
        }
    auto* reference = stream.GetLoadedObject();
    auto* controller = dynamic_cast<NiTimeController*>(reference);
    if (reference && !controller)
        throw std::runtime_error("NIF controller reference has the wrong type");
    // The stream owns the incoming controller during this handoff.
    SetControllers(controller);
}

// @fnv 0x00a5bba0
bool NiObjectNET::SetExtraDataSize(unsigned short capacity)
{
    if (!capacity)
        return false;
    std::lock_guard<std::recursive_mutex> lock(ExtraDataLock());
    auto** slots = static_cast<NiExtraData**>(_NiMalloc_00aa1070(
        static_cast<unsigned>(sizeof(*m_ppkExtra) * capacity)));
    if (!slots)
        throw std::bad_alloc();
    for (unsigned i = 0; i < m_usExtraDataSize; ++i)
        slots[i] = m_ppkExtra[i];
    _NiFree_00aa10f0(m_ppkExtra);
    m_ppkExtra = slots;
    m_usMaxSize = capacity;
    return true;
}

// @fnv 0x00a5bc40
bool NiObjectNET::AddExtraData(const NiFixedString& key, NiExtraData* extra)
{
    if (key.m_kHandle == NiGlobalStringTable::ms_pcEmptyString || !extra)
        return false;
    if (extra->m_kName.m_kHandle == NiGlobalStringTable::ms_pcEmptyString)
        extra->SetName(key);
    else if (extra->m_kName.m_kHandle != key.m_kHandle)
        return false;
    return InsertExtraData(extra);
}

// @fnv 0x00a5bca0
bool NiObjectNET::AddExtraData(NiExtraData* extra)
{
    if (!extra)
        return false;
    if (!extra->m_kName.m_kHandle) {
        const char* className = extra->GetRTTI()->m_pcName;
        if (className && *className) {
            char suffix[6];
            sprintf_s(suffix, sizeof(suffix), "ED%03d", static_cast<int>(m_usExtraDataSize));
            const char* end = std::strstr(className, "ExtraData");
            const auto length = end ? static_cast<unsigned>(end - className) : 0u;
            const auto size = length + static_cast<unsigned>(std::strlen(suffix)) + 1;
            auto* name = static_cast<char*>(_NiMalloc_00aa1070(size));
            std::memcpy(name, className, length);
            std::memcpy(name + length, suffix, size - length);
            extra->SetName(NiFixedString(static_cast<const char*>(name)));
            _NiFree_00aa10f0(name);
        }
    }
    return InsertExtraData(extra);
}

// @fnv 0x00a5ba40
bool NiObjectNET::InsertExtraData(NiExtraData* extra)
{
    if (!extra)
        return false;
    // PC A5BA40 inserts first. On a duplicate the new entry must go
    // through DeleteExtraData, even when nobody else owns a reference.
    std::lock_guard<std::recursive_mutex> lock(ExtraDataLock());
    if (m_usExtraDataSize == 0xffffu)
        return false;
    if (m_usExtraDataSize == m_usMaxSize) {
        const unsigned next = (std::min)(0xffffu, 2u * m_usMaxSize + 1u);
        SetExtraDataSize(static_cast<unsigned short>(next));
    }
    extra->NiRefObject::IncRefCount();
    unsigned short index = m_usExtraDataSize++;
    m_ppkExtra[index] = extra;
    for (unsigned i = m_usExtraDataSize; i < m_usMaxSize; ++i)
        m_ppkExtra[i] = nullptr;
    const auto key = reinterpret_cast<std::uintptr_t>(extra->m_kName.m_kHandle);
    while (index) {
        const auto prev = reinterpret_cast<std::uintptr_t>(m_ppkExtra[index - 1]->m_kName.m_kHandle);
        const auto diff = static_cast<std::intptr_t>(prev - key);
        if (!diff) {
            DeleteExtraData(index);
            return false;
        }
        if (diff < 0)
            break;
        std::swap(m_ppkExtra[index], m_ppkExtra[index - 1]);
        --index;
    }
    return true;
}
