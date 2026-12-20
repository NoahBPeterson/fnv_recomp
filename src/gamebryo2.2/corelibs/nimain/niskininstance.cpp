// Gamebryo 2.2 NiSkinInstance: the renderer cache belongs to the base, not
// BSDismemberSkinInstance. A skin owns the pointer array, not its contents.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiStream.h"
#include "NiSkinInstance.h"
#include "NiSkinData.h"
#include "NiSkinPartition.h"
#include "NiGeometry.h"
#include "NiCloningProcess.h"
#include "NiRenderer.h"
#include "NiViewerStrings.h"
#include "NiRTTI.h"
#include "NiLayoutCheck.h"
#include "fnv_native_allocator.h"
#include "fnv_native_stream_bytes.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

FNV_NI_LAYOUT_CHECK(SkinInstance_data, offsetof(NiSkinInstance, m_pSkinData), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(SkinInstance_root, offsetof(NiSkinInstance, m_pRootParent), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(SkinInstance_bones, offsetof(NiSkinInstance, m_ppBones), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(SkinInstance_frame, offsetof(NiSkinInstance, m_iFrameID), 0x18, 0x30);
FNV_NI_LAYOUT_CHECK(SkinInstance_bytes, offsetof(NiSkinInstance, m_uiBoneMatrixBytes), 0x24, 0x3c);
FNV_NI_LAYOUT_CHECK(SkinInstance_matrices, offsetof(NiSkinInstance, m_pBoneMatrices), 0x28, 0x40);
FNV_NI_LAYOUT_CHECK(SkinInstance_size, sizeof(NiSkinInstance), 0x34, 0x50);

NiSkinInstance::NiSkinInstance() throw()
    : m_pSkinData(nullptr), m_pkSkinMeshPartition(nullptr), m_pRootParent(nullptr), m_ppBones(nullptr),
      m_iFrameID(-1), m_uiCachedBones(0), m_uiRegisterRows(0), m_uiBoneMatrixBytes(0),
      m_pBoneMatrices(nullptr), unk30(0)
{
}

// These short accessors were folded with unrelated fields in the PC build.
// The geometry owns its skin; the skin owns its data and partition, but
// neither the skeleton root nor a bone in the link array is retained.

// @fnv 0x0043fad0
NiSkinInstance* NiGeometry::GetSkinInstance() { return m_spSkinInstance.m_pObject; }

// @fnv 0x004adde0
void NiGeometry::SetSkinInstance(NiSkinInstance* skin) { m_spSkinInstance = skin; }

// @fnv 0x005495f0
NiGeometryData* NiGeometry::NiGeometry_GetModelData() { return m_spModelData.m_pObject; }

// 005585E0
NiSkinData* NiSkinInstance::GetSkinData() { return static_cast<NiSkinData*>(m_pSkinData.m_pObject); }

// 0043B230
NiSkinPartition* NiSkinInstance::GetSkinPartition()
{
    return static_cast<NiSkinPartition*>(m_pkSkinMeshPartition.m_pObject);
}

// @fnv 0x004addc0
void NiSkinInstance::SetSkinPartition(NiSkinPartition* partition) { m_pkSkinMeshPartition = partition; }

// 00825C00
NiObject* const* NiSkinInstance::GetBones() const { return m_ppBones; }

// @fnv 0x004adda0
void NiSkinInstance::SetBone(unsigned index, NiAVObject* bone) { m_ppBones[index] = bone; }

// 00437730
void NiSkinInstance::SetRootParent(NiAVObject* root) { m_pRootParent = root; }

// @fnv 0x00a866f0
NiObject* NiSkinInstance_CreateObject()
{
    return new NiSkinInstance;
}

// @fnv 0x00a85580
NiSkinInstance::~NiSkinInstance()
{
    _NiFree_00aa10f0(m_ppBones);
    if (NiRenderer::ms_pRenderer)
        NiRenderer::ms_pRenderer->PurgeSkinInstance(this);
    // NiPointer releases the partition before the skin data.
}

namespace {
NiObject** AllocateBoneLinks(unsigned count)
{
    if (count > 0xffffffffu / sizeof(NiObject*))
        throw std::bad_array_new_length();
    auto** links = static_cast<NiObject**>(_NiMalloc_00aa1070(count * sizeof(NiObject*)));
    if (count && !links)
        throw std::bad_alloc();
    return links;
}
}

// @fnv 0x00a86340
void NiSkinInstance::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    stream.ReadLinkID();
    if (stream.m_uiNifFileVersion >= 0x0a010065)
        stream.ReadLinkID();
    stream.ReadLinkID();
    stream.ReadLinkArray();
}

// @fnv 0x00a86380
void NiSkinInstance::LinkObject(NiStream& stream)
{
    NiObject::LinkObject(stream);
    m_pSkinData = stream.GetLoadedObject();
    if (stream.m_uiNifFileVersion >= 0x0a010065)
        m_pkSkinMeshPartition = stream.GetLoadedObject();
    m_pRootParent = stream.GetLoadedObject();
    const unsigned count = stream.GetLinkID();
    m_ppBones = AllocateBoneLinks(count);
    for (unsigned i = 0; i < count; ++i)
        m_ppBones[i] = stream.GetLoadedObject();
}

// @fnv 0x00a864d0
bool NiSkinInstance::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiSkinInstance*>(object);
    if (!m_pSkinData->IsEqual(other->m_pSkinData.m_pObject))
        return false;
    if (m_pkSkinMeshPartition.m_pObject)
        return m_pkSkinMeshPartition->IsEqual(other->m_pkSkinMeshPartition.m_pObject);
    return !other->m_pkSkinMeshPartition.m_pObject;
}

// @fnv 0x00a86460
bool NiSkinInstance::RegisterStreamables(NiStream& stream)
{
    if (!NiObject::RegisterStreamables(stream))
        return false;
    m_pSkinData->RegisterStreamables(stream);
    if (m_pkSkinMeshPartition.m_pObject)
        m_pkSkinMeshPartition->RegisterStreamables(stream);
    m_pRootParent->RegisterStreamables(stream);
    const unsigned count = static_cast<NiSkinData*>(m_pSkinData.m_pObject)->m_uiBoneCount;
    for (unsigned i = 0; i < count; ++i)
        m_ppBones[i]->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a86740
void NiSkinInstance::PostLinkObject(NiStream& stream)
{
    if (stream.m_uiNifFileVersion >= 0x0a010065 || !m_pSkinData.m_pObject)
        return;
    auto* data = static_cast<NiSkinData*>(m_pSkinData.m_pObject);
    m_pkSkinMeshPartition = data->m_sp;
    data->m_sp = nullptr;
}

// @fnv 0x00a867a0
void NiSkinInstance::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    stream.SaveLinkID(m_pSkinData.m_pObject);
    stream.SaveLinkID(m_pkSkinMeshPartition.m_pObject);
    stream.SaveLinkID(m_pRootParent);
    const unsigned count = static_cast<NiSkinData*>(m_pSkinData.m_pObject)->m_uiBoneCount;
    FnvStartup::WriteStreamValue(stream, count);
    for (unsigned i = 0; i < count; ++i)
        stream.SaveLinkID(m_ppBones[i]);
}

// @fnv 0x00a862d0
bool NiSkinInstance::NeedClone(CloningProcess& cloning) const
{
    NiObject* mapped = nullptr;
    if (NiObject::LookupClone(m_pRootParent, cloning, mapped))
        return true;
    const unsigned count = static_cast<NiSkinData*>(m_pSkinData.m_pObject)->m_uiBoneCount;
    for (unsigned i = 0; i < count; ++i)
        if (NiObject::LookupClone(m_ppBones[i], cloning, mapped))
            return true;
    return false;
}

// @fnv 0x00a86660
void NiSkinInstance::CopyMemberData(NiSkinInstance* dest, CloningProcess& cloning)
{
    NiObject::CopyMemberData(dest, cloning);
    dest->m_pSkinData = m_pSkinData;
    dest->m_pkSkinMeshPartition = m_pkSkinMeshPartition;
}

// Used by A86830 and A6C7C0 after their separate copy operations.
void NiSkinInstance::RemapBones(NiSkinInstance* dest, CloningProcess& cloning) const
{
    auto remap = [&](NiObject* source) {
        NiObject* mapped = nullptr;
        return NiObject::LookupClone(source, cloning, mapped) ? mapped : source;
    };
    dest->m_pRootParent = remap(m_pRootParent);
    const unsigned count = static_cast<NiSkinData*>(m_pSkinData.m_pObject)->m_uiBoneCount;
    dest->m_ppBones = AllocateBoneLinks(count);
    for (unsigned i = 0; i < count; ++i)
        dest->m_ppBones[i] = remap(m_ppBones[i]);
}

// @fnv 0x00a86830
NiObject* NiSkinInstance::MakeClone(CloningProcess& cloning)
{
    if (!NeedClone(cloning))
        return this;
    auto* copy = new NiSkinInstance;
    CopyMemberData(copy, cloning);
    RemapBones(copy, cloning);
    return copy;
}

// @fnv 0x00a86280
int __cdecl CompareBoneNames(const void* left, const void* right)
{
    if (!left)
        return 1;
    if (!right)
        return -1;
    return std::strcmp(*static_cast<char* const*>(left), *static_cast<char* const*>(right));
}

// @fnv 0x00a86920
void NiSkinInstance::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    if (m_pRootParent)
        AppendViewerString(*strings, NiGetViewerString_00a7d5e0("Root Parent",
            static_cast<NiObjectNET*>(m_pRootParent)->m_kName.m_kHandle));
    if (!m_pSkinData.m_pObject)
        return;
    auto* partition = static_cast<NiSkinPartition*>(m_pkSkinMeshPartition.m_pObject);
    AppendViewerString(*strings, NiGetViewerString_00a7d510("Hardware partitions",
        partition ? partition->m_uiPartitions : 0));
    const unsigned count = static_cast<NiSkinData*>(m_pSkinData.m_pObject)->m_uiBoneCount;
    AppendViewerString(*strings, NiGetViewerString_00a7d510("Bone Count", count));
    auto** names = static_cast<char**>(_NiMalloc_00aa1070(count * sizeof(char*)));
    for (unsigned i = 0; i < count; ++i)
    {
        const char* name = static_cast<NiObjectNET*>(m_ppBones[i])->m_kName.m_kHandle;
        const unsigned address = static_cast<unsigned>(reinterpret_cast<size_t>(m_ppBones[i]));
        const int length = std::snprintf(nullptr, 0, "%s (%08X)", name, address);
        names[i] = static_cast<char*>(_NiMalloc_00aa1070(length + 1));
        std::snprintf(names[i], length + 1, "%s (%08X)", name, address);
    }
    std::qsort(names, count, sizeof(char*), CompareBoneNames);
    for (unsigned i = 0; i < count; ++i)
    {
        char index[10];
        std::snprintf(index, sizeof(index), "  %3d", static_cast<int>(i));
        AppendViewerString(*strings, NiGetViewerString_00a7d5e0(index, names[i] ? names[i] : "<noname>"));
    }
    for (unsigned i = 0; i < count; ++i)
        _NiFree_00aa10f0(names[i]);
    _NiFree_00aa10f0(names);
    // PC A86BC3 dispatches slot 24 when skin data exists; unlike the
    // count above, this call does not check the partition first.
    m_pkSkinMeshPartition->GetViewerStrings(strings);
}
