#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "fnv_native_stream_bytes.h"
#include "NiUnionBV.h"
#include "NiBoundingVolumeStream.h"
#include "MemoryManagerGlobals.h"

#include <cstring>

// @fnv 0x00e9ecc0
int NiUnionBV::F3() const
{
    return NiVolumeStream::Union;
}

unsigned int NiUnionBV::GetWhichObjectIntersect() const
{
    return m_uiWhichObjectIntersect;
}

// @fnv 0x00a64330
// src: XBOX_PDB 0x00a64330
template <>
unsigned int NiTArray<NiBoundingVolume*, NiTMallocInterface<NiBoundingVolume*>>::AddFirstEmpty(
    NiBoundingVolume* const& value)
{
    NiBoundingVolume* element = value;

    if (element == 0)
        return 0xffffffffu;

    unsigned short i;
    for (i = 0; i < m_usSize; ++i)
    {
        if (m_pBase[i] == 0)
        {
            m_pBase[i] = element;
            ++m_usESize;
            return i;
        }
    }

    unsigned int uiSize = m_usSize;
    if (uiSize >= m_usMaxSize)
        SetSize(uiSize + m_usGrowBy);

    SetAt(uiSize, value);
    return uiSize;
}

// @fnv 0x00e9efe0
// src: XBOX_PDB 0x00e9efe0
// pdb: NiUnionBV::CreateFromStream | NiUnionBV.obj | retail, upstream name already matches, high
// pdb params: stream
// pdb locals: pkABV
NiBoundingVolume* __cdecl NiUnionBV_CreateFromStream(NiStream& stream)
{
    NiUnionBV* p = new (g_memoryManager.Allocate(sizeof(NiUnionBV))) NiUnionBV;
    p->LoadBinary(stream);
    return p;
}

// @fnv 0x00e9f020
// pdb: NiUnionBV::LoadBinary | NiUnionBV.obj | retail, upstream name already matches, high
// pdb params: stream
// pdb locals: uiSize, i, pkABV
// src: GAMEBRYO_SRC 0x00e9f020
void NiUnionBV::LoadBinary(NiStream& stream)
{
    NiBoundingVolume::LoadBinary(stream);
    unsigned int count;
    FnvStartup::ReadStreamValue(stream, count);
    for (unsigned int i = 0; i < count; ++i)
    {
        auto* item = NiBoundingVolume::CreateFromStream(stream);
        if (!item)
            continue;
        unsigned int j = 0;
        while (j < m_kBoundingVolume.m_usSize && item != m_kBoundingVolume.m_pBase[j])
            ++j;
        if (j == m_kBoundingVolume.m_usSize)
            m_kBoundingVolume.AddFirstEmpty(item);
    }
}

// @fnv 0x00e9e8c0
// src: GUESS 0x00e9e8c0 (confidence: low)
// pdb: NiUnionBV::operator== | NiUnionBV.obj | retail, object-file gap fill, high
// pdb params: kABV
// pdb locals: kUnionABV, i
bool NiUnionBV::IsEqual(const NiBoundingVolume& other) const
{
    if (other.F3() != NiVolumeStream::Union)
        return false;
    const auto& entries = static_cast<const NiUnionBV&>(other).m_kBoundingVolume;
    if (m_kBoundingVolume.m_usSize != entries.m_usSize)
        return false;
    for (unsigned int i = 0; i < entries.m_usSize; ++i)
        if (m_kBoundingVolume.m_pBase[i]->IsDifferent(entries.m_pBase[i]))
            return false;
    return true;
}

bool NiUnionBV::IsDifferent(NiBoundingVolume* other)
{
    return NiBoundingVolume::IsDifferent(other);
}

// @fnv 0x00e9e930
// pdb: NiUnionBV::UpdateWorldData | NiUnionBV.obj | retail, object-file gap fill, high
// pdb params: kModelABV, kWorld
// pdb locals: kUnionABV, i
void NiUnionBV::v5(NiBoundingVolume* kModelABV, void* kWorld)
{
    NiUnionBV* other = (NiUnionBV*)kModelABV;
    for (unsigned int i = 0; i < m_kBoundingVolume.m_usSize; i++)
    {
        NiBoundingVolume* obj = m_kBoundingVolume.m_pBase[i];
        NiBoundingVolume* arg = other->m_kBoundingVolume.m_pBase[i];
        obj->v5(arg, kWorld);
    }
}

// @fnv 0x00e9ed50
// pdb: NiUnionBV::SaveBinary | NiUnionBV.obj | retail, upstream name already matches, high
// pdb params: stream
// pdb locals: i, pkABV
void NiUnionBV::SaveBinary(NiStream& stream)
{
    NiBoundingVolume::SaveBinary(stream);

    unsigned int ItemUpdateArray = m_kBoundingVolume.m_usSize;
    FnvStartup::WriteStreamValue(stream, ItemUpdateArray);

    for (unsigned int i = 0; i < m_kBoundingVolume.m_usSize; i++)
    {
        NiBoundingVolume* pkObj = m_kBoundingVolume.m_pBase[i];
        if (pkObj)
            pkObj->SaveBinary(stream);
    }
}

typedef unsigned int u32;
typedef unsigned short u16;

void* __cdecl _NiMalloc_00aa1070(unsigned int size);
int __cdecl NiSprintf(char* buf, unsigned int count, const char* fmt, ...);

// The shared array declares its storage and transfers; this unit supplies
// the inline add operation used by its viewer strings.
template <class T> inline u32 AddPrimitive(NiTPrimitiveArray<T>& array, T& element)
{
    u32 uiIndex = array.m_usSize;
    if (uiIndex >= array.m_usMaxSize)
        array.SetSize(uiIndex + array.m_usGrowBy);
    array.SetAt(uiIndex, element);
    return uiIndex;
}

inline NiBoundingVolume* GetBoundingVolume(const NiTPrimitiveArray<NiBoundingVolume*>& array, u32 index)
{
    return index < array.m_usSize ? array.m_pBase[index] : 0;
}

// @fnv 0x00e9f0b0
// src: GAMEBRYO_SRC 0x00e9f0b0
// pdb: NiUnionBV::AddViewerStrings | NiUnionBV.obj | retail, string-set bridge, high
// pdb params: pcPrefix, pkStrings
// pdb locals: pString, uiLen, i, pkABV, pChildPrefix
void NiUnionBV::AddViewerStrings(char* pcPrefix, NiTPrimitiveArray<char*>* pkStrings)
{
    u32 uiLen = static_cast<u32>(std::strlen(pcPrefix)) + 12;
    char* pcString = (char*)_NiMalloc_00aa1070(uiLen);
    NiSprintf(pcString, uiLen, "%s = UNION_BV", pcPrefix);
    AddPrimitive(*pkStrings, pcString);

    for (u32 i = 0; i < m_kBoundingVolume.m_usSize; i++)
    {
        char* pcChild = (char*)_NiMalloc_00aa1070(13);
        NiSprintf(pcChild, 13, "   child %i", i);
        GetBoundingVolume(m_kBoundingVolume, i)->AddViewerStrings(pcChild, pkStrings);
    }
}

// @fnv 0x00e9edd0
// pdb: NiUnionBV::NiUnionBV | NiUnionBV.obj | retail, upstream name already matches, high
NiUnionBV::NiUnionBV() throw() : m_kBoundingVolume(2, 1), m_uiWhichObjectIntersect(0)
{}
