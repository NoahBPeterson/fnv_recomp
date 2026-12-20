#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "NiBoneLODController.h"
#include "NiLayoutCheck.h"
#include "NiNode.h"
#include "NiRefObject_inline.h"
#include "NiResizePointerArray.h"
#include "NiRTTI.h"
#include "NiSkinInstance.h"
#include "NiTriBasedGeom.h"
#include "NiViewerStrings.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_tes_array.inl"

// NiBoneLODController is not NiBSBoneLODController: the latter has no skin
// sets and its clone handles a missing bone mapping differently.
FNV_NI_LAYOUT_CHECK(BoneLODControllerSize, sizeof(NiBoneLODController), 0x68, 0x90);
FNV_NI_LAYOUT_CHECK(BoneLODControllerBones, offsetof(NiBoneLODController, m_kBoneArray), 0x3c, 0x50);
FNV_NI_LAYOUT_CHECK(BoneLODControllerSkins, offsetof(NiBoneLODController, m_kSkinArray), 0x4c, 0x68);
FNV_NI_LAYOUT_CHECK(BoneLODControllerDefaults, offsetof(NiBoneLODController, m_kSkinSet), 0x5c, 0x80);
FNV_NI_LAYOUT_CHECK(BoneLODPairSize, sizeof(GeometrySkinInstancePair), 8, 16);

using BoneSlots = NiTArray<NiBoneLODController::BoneSet*, NiTMallocInterface<NiBoneLODController::BoneSet*>>;
using SkinSlots = NiTArray<NiBoneLODController::SkinInfoSet*, NiTMallocInterface<NiBoneLODController::SkinInfoSet*>>;

// PC 00a54190 and 00a543f0: the arrays own the slot storage, not the sets.
// The compiler supplies their deleting slots (00a54160 and 00a54410).
template<> BoneSlots::~NiTArray() { _NiFree_00aa10f0(m_pBase); }
template<> SkinSlots::~NiTArray() { _NiFree_00aa10f0(m_pBase); }
template<> void BoneSlots::SetSize(unsigned capacity) { NiResizePointerArray(*this, capacity); }
template<> void SkinSlots::SetSize(unsigned capacity) { NiResizePointerArray(*this, capacity); }

// The executable uses ordinary game new/delete for the set and pair
// headers, and NiMalloc/NiFree for the buffers of pointers.
template<class T, class Alloc>
inline NiTSet<T, Alloc>::NiTSet(unsigned n)
    : m_pBase(n ? static_cast<T*>(_NiMalloc_00aa1070(n * sizeof(T))) : nullptr),
      m_uiAlloced(n), m_uiUsed(0)
{}
template<class T>
inline NiTPrimitiveSet<T>::NiTPrimitiveSet(unsigned n)
    : NiTSet<T, NiTMallocInterface<T>>(n)
{}

template<class T, class Alloc>
inline NiTSet<T, Alloc>::~NiTSet() { _NiFree_00aa10f0(m_pBase); }

// @fnv 0x00a543b0
template<class T, class Alloc>
void NiTSet<T, Alloc>::Add(const T& item)
{
    if (m_uiUsed == m_uiAlloced)
    {
        const unsigned n = m_uiAlloced ? 2 * m_uiAlloced : 1;
        auto* next = static_cast<T*>(_NiMalloc_00aa1070(n * sizeof(T)));
        for (unsigned i = 0; i < m_uiUsed; ++i)
            next[i] = m_pBase[i];
        _NiFree_00aa10f0(m_pBase);
        m_pBase = next;
        m_uiAlloced = n;
    }
    m_pBase[m_uiUsed++] = item;
}

int NiBoneLODController::ms_iGlobalLOD = -1;

// @fnv 0x00a550b0
NiBoneLODController::NiBoneLODController() : m_iLOD(-1), m_uiNumLODs(0) {}

// @fnv 0x00a553f0
NiBoneLODController::~NiBoneLODController() { ClearEntries(); }

// @fnv 0x00a55300
NiObject* __cdecl NiBoneLODController::CreateObject()
{
    return new NiBoneLODController;
}

// @fnv 0x00a55120
const NiRTTI* NiBoneLODController::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a55130
bool NiBoneLODController::TargetIsRequiredType() const
{
    return m_pkTarget && m_pkTarget->IsKindOfType(&NiNode::ms_kRTTI);
}

// @fnv 0x00a55160
void NiBoneLODController::Update(NiUpdateData&)
{
    int level = ms_iGlobalLOD;
    if (level == -1 || level == m_iLOD)
        return;
    // PC compares strictly greater: a request equal to the count reaches
    // SetLOD and is rejected there, rather than selecting the last level.
    if (level > static_cast<int>(m_uiNumLODs))
        level = static_cast<int>(m_uiNumLODs - 1);
    if (level != m_iLOD)
        SetLOD(level);
}

// @fnv 0x00a541f0
bool NiBoneLODController::SetLOD(int level)
{
    if (!m_uiNumLODs || level == m_iLOD || level < -1 ||
        (level != -1 && static_cast<unsigned>(level) >= m_uiNumLODs))
        return false;

    bool enable = false;
    for (unsigned i = 0; i < m_kBoneArray.GetSize(); ++i)
    {
        auto* group = m_kBoneArray.GetAt(i);
        if (!group)
            continue;
        if (i == static_cast<unsigned>(level))
            enable = true;
        for (unsigned j = 0; j < group->m_uiUsed; ++j)
        {
            auto& flags = group->m_pBase[j]->m_uFlags;
            flags = enable ? flags | 2u : flags & ~2u;
        }
    }

    for (unsigned i = 0; i < m_kSkinSet.m_uiUsed; ++i)
    {
        auto& flags = m_kSkinSet.m_pBase[i]->m_uFlags;
        flags = (flags & ~2u) | 1u;
    }
    if (level != -1)
    {
        if (auto* group = m_kSkinArray.GetAt(level))
        {
            for (unsigned i = 0; i < group->m_uiUsed; ++i)
            {
                auto* pair = group->m_pBase[i];
                auto* geom = pair->m_pkGeom;
                geom->m_uFlags = (geom->m_uFlags & ~1u) | 2u;
                geom->m_spSkinInstance = pair->m_spInstance;
            }
        }
    }
    m_iLOD = level;
    return true;
}

// @fnv 0x00a54340
void NiBoneLODController::PostLinkObject(NiStream& stream)
{
    NiObject::PostLinkObject(stream);
    const int level = m_iLOD;
    m_iLOD = -1;
    SetLOD(level);
}

// @fnv 0x00a55190
void NiBoneLODController::ClearEntries()
{
    for (unsigned i = 0; i < m_kBoneArray.GetSize(); ++i)
        delete m_kBoneArray.GetAt(i);
    m_kBoneArray.RemoveAll();
    for (unsigned i = 0; i < m_kSkinArray.GetSize(); ++i)
    {
        auto* group = m_kSkinArray.GetAt(i);
        if (!group)
            continue;
        for (unsigned j = 0; j < group->m_uiUsed; ++j)
            delete group->m_pBase[j];
        delete group;
    }
    m_kSkinArray.RemoveAll();
    m_kSkinSet.m_uiUsed = 0;
}

// @fnv 0x00a552c0
NiObject* NiBoneLODController::MakeClone(CloningProcess& process)
{
    auto* dest = new NiBoneLODController;
    NiTimeController::CopyMemberData(dest, process);
    dest->m_iLOD = m_iLOD;
    dest->m_uiNumLODs = m_uiNumLODs;
    return dest;
}

// PC 00a54440 distinguishes a mapping to null from a missing key. Bones and
// geometry use borrowed links, not the BS controller's null-on-miss policy.
template<class T>
static T* MappedOrOriginal(T* key, CloningProcess& process)
{
    NiObject* mapped = nullptr;
    return NiObject::LookupClone(key, process, mapped) ? static_cast<T*>(mapped) : key;
}

// @fnv 0x00a54440
void NiBoneLODController::ProcessClone(CloningProcess& process)
{
    NiTimeController::ProcessClone(process);
    NiObject* mapped = nullptr;
    FindClone(process, mapped);
    auto* dest = static_cast<NiBoneLODController*>(mapped);
    for (unsigned i = 0; i < m_kBoneArray.GetSize(); ++i)
    {
        auto* group = m_kBoneArray.GetAt(i);
        auto* copy = group ? new BoneSet : nullptr;
        dest->m_kBoneArray.SetAtGrow(i, copy);
        if (group)
            for (unsigned j = 0; j < group->m_uiUsed; ++j)
                copy->Add(MappedOrOriginal(group->m_pBase[j], process));
    }
    for (unsigned i = 0; i < m_kSkinArray.GetSize(); ++i)
    {
        auto* group = m_kSkinArray.GetAt(i);
        auto* copy = group ? new SkinInfoSet : nullptr;
        dest->m_kSkinArray.SetAtGrow(i, copy);
        if (!group)
            continue;
        for (unsigned j = 0; j < group->m_uiUsed; ++j)
        {
            auto* pair = group->m_pBase[j];
            copy->Add(new GeometrySkinInstancePair);
            auto* entry = copy->m_pBase[j];
            entry->m_pkGeom = MappedOrOriginal(pair->m_pkGeom, process);
            auto* skin = pair->m_spInstance.m_pObject;
            entry->m_spInstance = static_cast<NiSkinInstance*>(skin->MakeClone(process));
            skin->ProcessClone(process);
        }
    }
    for (unsigned i = 0; i < m_kSkinSet.m_uiUsed; ++i)
        dest->m_kSkinSet.Add(MappedOrOriginal(m_kSkinSet.m_pBase[i], process));
    const int level = dest->m_iLOD;
    dest->m_iLOD = -1;
    dest->SetLOD(level);
}

// @fnv 0x00a55320
void NiBoneLODController::GetViewerStrings(NiViewerStringsArray* strings)
{
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d4d0("m_iLOD", m_iLOD));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumLODs", m_uiNumLODs));
}

// @fnv 0x00a54c40
void NiBoneLODController::LoadBinary(NiStream& stream)
{
    NiTimeController::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_iLOD);
    FnvStartup::ReadStreamValue(stream, m_uiNumLODs);
    unsigned slots, count;
    FnvStartup::ReadStreamValue(stream, slots);
    for (unsigned i = 0; i < slots; ++i)
    {
        // A zero count still produces an empty set. The PC puts its own
        // address in each borrowed slot pending the deferred link pass.
        auto* group = new BoneSet;
        m_kBoneArray.SetAtGrow(i, group);
        FnvStartup::ReadStreamValue(stream, count);
        for (unsigned j = 0; j < count; ++j)
        {
            group->Add(reinterpret_cast<NiNode*>(this));
            stream.ReadLinkID();
        }
    }
    FnvStartup::ReadStreamValue(stream, slots);
    for (unsigned i = 0; i < slots; ++i)
    {
        auto* group = new SkinInfoSet;
        m_kSkinArray.SetAtGrow(i, group);
        FnvStartup::ReadStreamValue(stream, count);
        for (unsigned j = 0; j < count; ++j)
        {
            group->Add(new GeometrySkinInstancePair);
            stream.ReadLinkID();
            stream.ReadLinkID();
        }
    }
    FnvStartup::ReadStreamValue(stream, count);
    for (unsigned i = 0; i < count; ++i)
    {
        m_kSkinSet.Add(reinterpret_cast<NiTriBasedGeom*>(this));
        stream.ReadLinkID();
    }
}

// @fnv 0x00a53d70
void NiBoneLODController::LinkObject(NiStream& stream)
{
    NiTimeController::LinkObject(stream);
    for (unsigned i = 0; i < m_kBoneArray.GetSize(); ++i)
        if (auto* group = m_kBoneArray.GetAt(i))
            for (unsigned j = 0; j < group->m_uiUsed; ++j)
                group->m_pBase[j] = static_cast<NiNode*>(stream.GetLoadedObject());

    for (unsigned i = 0; i < m_kSkinArray.GetSize(); ++i)
    {
        auto* group = m_kSkinArray.GetAt(i);
        if (!group)
            continue;
        for (unsigned j = 0; j < group->m_uiUsed; ++j)
        {
            auto* pair = group->m_pBase[j];
            pair->m_pkGeom = static_cast<NiTriBasedGeom*>(stream.GetLoadedObject());
            pair->m_spInstance = static_cast<NiSkinInstance*>(stream.GetLoadedObject());
        }
    }
    for (unsigned i = 0; i < m_kSkinSet.m_uiUsed; ++i)
        m_kSkinSet.m_pBase[i] = static_cast<NiTriBasedGeom*>(stream.GetLoadedObject());
}

// @fnv 0x00a53d00
bool NiBoneLODController::RegisterStreamables(NiStream& stream)
{
    if (!NiTimeController::RegisterStreamables(stream))
        return false;

    for (unsigned i = 0; i < m_kSkinArray.GetSize(); ++i)
        if (auto* group = m_kSkinArray.GetAt(i))
            for (unsigned j = 0; j < group->m_uiUsed; ++j)
                if (auto* skin = group->m_pBase[j]->m_spInstance.m_pObject)
                    skin->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a549d0
void NiBoneLODController::SaveBinary(NiStream& stream)
{
    NiTimeController::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_iLOD);
    FnvStartup::WriteStreamValue(stream, m_uiNumLODs);
    FnvStartup::WriteStreamValue(stream, m_kBoneArray.GetSize());
    for (unsigned i = 0; i < m_kBoneArray.GetSize(); ++i)
    {
        auto* group = m_kBoneArray.GetAt(i);
        const unsigned count = group ? group->m_uiUsed : 0;
        FnvStartup::WriteStreamValue(stream, count);
        for (unsigned j = 0; j < count; ++j)
            stream.SaveLinkID(group->m_pBase[j]);
    }
    FnvStartup::WriteStreamValue(stream, m_kSkinArray.GetSize());
    for (unsigned i = 0; i < m_kSkinArray.GetSize(); ++i)
    {
        auto* group = m_kSkinArray.GetAt(i);
        const unsigned count = group ? group->m_uiUsed : 0;
        FnvStartup::WriteStreamValue(stream, count);
        for (unsigned j = 0; j < count; ++j)
        {
            auto* pair = group->m_pBase[j];
            stream.SaveLinkID(pair->m_pkGeom);
            stream.SaveLinkID(pair->m_spInstance.m_pObject);
        }
    }
    FnvStartup::WriteStreamValue(stream, m_kSkinSet.m_uiUsed);
    for (unsigned i = 0; i < m_kSkinSet.m_uiUsed; ++i)
        stream.SaveLinkID(m_kSkinSet.m_pBase[i]);
}

// @fnv 0x00a53ea0
bool NiBoneLODController::IsEqual(NiObject* object) const
{
    if (!NiTimeController::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiBoneLODController*>(object);
    if (m_iLOD != other->m_iLOD || m_uiNumLODs != other->m_uiNumLODs ||
        m_kBoneArray.GetSize() != other->m_kBoneArray.GetSize() ||
        m_kSkinArray.GetSize() != other->m_kSkinArray.GetSize() ||
        m_kSkinSet.m_uiUsed != other->m_kSkinSet.m_uiUsed)
        return false;

    for (unsigned i = 0; i < m_kBoneArray.GetSize(); ++i)
    {
        auto* a = m_kBoneArray.GetAt(i);
        auto* b = other->m_kBoneArray.GetAt(i);
        if (!a || !b)
        {
            if (a != b)
                return false;
            continue;
        }
        if (a->m_uiUsed != b->m_uiUsed)
            return false;
        for (unsigned j = 0; j < a->m_uiUsed; ++j)
            if (!a->m_pBase[j]->IsEqual(b->m_pBase[j]))
                return false;
    }
    for (unsigned i = 0; i < m_kSkinArray.GetSize(); ++i)
    {
        auto* a = m_kSkinArray.GetAt(i);
        auto* b = other->m_kSkinArray.GetAt(i);
        if (!a || !b)
        {
            if (a != b)
                return false;
            continue;
        }
        if (a->m_uiUsed != b->m_uiUsed)
            return false;
        for (unsigned j = 0; j < a->m_uiUsed; ++j)
        {
            auto* left = a->m_pBase[j];
            auto* right = b->m_pBase[j];
            if (!left->m_pkGeom->IsEqual(right->m_pkGeom) ||
                !left->m_spInstance->IsEqual(right->m_spInstance.m_pObject))
                return false;
        }
    }
    for (unsigned i = 0; i < m_kSkinSet.m_uiUsed; ++i)
        if (!m_kSkinSet.m_pBase[i]->IsEqual(other->m_kSkinSet.m_pBase[i]))
            return false;
    return true;
}

