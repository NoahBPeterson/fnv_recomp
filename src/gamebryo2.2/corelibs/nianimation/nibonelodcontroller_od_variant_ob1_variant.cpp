#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiBSBoneLODController.h"
#include "../../../../include/NiStream.h"
#include "fnv_native_allocator.h"
#include "fnv_native_stream_bytes.h"

// NiBSBoneLODController allocates the groups on the game heap. The two
// pointer buffers use the Ni allocator and hold non-owning links.
void* LinkSet::operator new(size_t bytes)
{
    return MemoryManager::GetSingleton().Allocate(static_cast<unsigned>(bytes));
}

void LinkSet::operator delete(void* memory) noexcept
{
    MemoryManager::GetSingleton().Deallocate(memory);
}

LinkSet::~LinkSet()
{
    _NiFree_00aa10f0(data);
}

void LinkSet::Append(NiObject* bone)
{
    if (count == capacity)
    {
        const unsigned next = count ? count * 2 : 1;
        auto** buffer = static_cast<NiObject**>(_NiMalloc_00aa1070(next * sizeof(*data)));
        for (unsigned i = 0; i < count; ++i)
            buffer[i] = data[i];
        _NiFree_00aa10f0(data);
        data = buffer;
        capacity = next;
    }
    data[count++] = bone;
}

NiBSBoneLODController::SubObj::~SubObj()
{
    _NiFree_00aa10f0(data);
}

void NiBSBoneLODController::SubObj::Resize(unsigned n)
{
    if (n == capacity)
        return;
    if (n < high)
    {
        for (unsigned i = n; i < high; ++i)
            if (data[i])
                --used;
        high = static_cast<unsigned short>(n);
    }
    capacity = static_cast<unsigned short>(n);
    auto** next = n ? static_cast<LinkSet**>(_NiMalloc_00aa1070(capacity * sizeof(*data))) : nullptr;
    for (unsigned i = 0; i < high; ++i)
        next[i] = data[i];
    for (unsigned i = high; i < capacity; ++i)
        next[i] = nullptr;
    _NiFree_00aa10f0(data);
    data = next;
}

void NiBSBoneLODController::SubObj::SetAt(unsigned index, LinkSet* group)
{
    if (index >= high)
        high = static_cast<unsigned short>(index + 1);
    if (data[index] && !group)
        --used;
    else if (!data[index] && group)
        ++used;
    data[index] = group;
}

void NiBSBoneLODController::SubObj::SetAtGrow(unsigned index, LinkSet* group)
{
    if (index >= capacity)
        Resize(index + grow);
    SetAt(index, group);
}

// @fnv 0x00c53d70
NiBSBoneLODController::NiBSBoneLODController() : m_iLOD(-1), m_uiNumLODs(0)
{}

// @fnv 0x00c53e40
NiBSBoneLODController::~NiBSBoneLODController()
{
    CleanUp();
}

// @fnv 0x00c53430
void NiBSBoneLODController::ProcessClone(CloningProcess& process)
{
    NiTimeController::ProcessClone(process);
    NiObject* mapped = nullptr;
    FindClone(process, mapped);
    auto* dest = static_cast<NiBSBoneLODController*>(mapped);
    for (unsigned i = 0; i < m_kBoneArray.high; ++i)
    {
        const auto* group = m_kBoneArray.data[i];
        auto* copy = group ? new LinkSet : nullptr;
        dest->m_kBoneArray.SetAtGrow(i, copy);
        if (!group)
            continue;
        for (unsigned j = 0; j < group->count; ++j)
        {
            // Only borrow an already cloned bone; don't recursively clone
            // the node or retain the original when the mapping is absent.
            auto* bone = group->data[j];
            NiObject* replacement = nullptr;
            copy->Append(bone && LookupClone(bone, process, replacement) ? replacement : nullptr);
        }
    }
    const int saved = dest->m_iLOD;
    dest->m_iLOD = -1;
    dest->SetBoneLOD(saved);
}

// @fnv 0x00c53af0
bool NiBSBoneLODController::IsEqual(NiObject* object) const
{
    if (!NiTimeController::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiBSBoneLODController*>(object);
    if (m_iLOD != other->m_iLOD || m_uiNumLODs != other->m_uiNumLODs ||
        m_kBoneArray.high != other->m_kBoneArray.high)
        return false;
    for (unsigned i = 0; i < m_kBoneArray.high; ++i)
    {
        const auto* a = m_kBoneArray.data[i];
        const auto* b = other->m_kBoneArray.data[i];
        if (!a || !b)
        {
            if (a != b)
                return false;
            continue;
        }
        if (a->count != b->count)
            return false;
        for (unsigned j = 0; j < a->count; ++j)
            if (!a->data[j]->IsEqual(b->data[j]))
                return false;
    }
    return true;
}

// @fnv 0x00c53870
void NiBSBoneLODController::LoadBinary(NiStream& stream)
{
    NiTimeController::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_iLOD);
    FnvStartup::ReadStreamValue(stream, m_uiNumLODs);
    unsigned groups = 0;
    FnvStartup::ReadStreamValue(stream, groups);
    for (unsigned i = 0; i < groups; ++i)
    {
        // Even a zero-length group has an entry. LinkObject replaces the
        // temporary controller pointers after all the bones have loaded.
        auto* group = new LinkSet;
        m_kBoneArray.SetAtGrow(i, group);
        unsigned bones = 0;
        FnvStartup::ReadStreamValue(stream, bones);
        for (unsigned j = 0; j < bones; ++j)
        {
            group->Append(this);
            stream.ReadLinkID();
        }
    }
}

// @fnv 0x00c53360
NiObject* NiBSBoneLODController::MakeClone(CloningProcess& process)
{
    auto* dest = new NiBSBoneLODController;
    CopyMemberData(dest, process);
    return dest;
}

// @fnv 0x00c537f0
NiObject* __cdecl NiBSBoneLODController_CreateObject()
{
    return new NiBSBoneLODController;
}
