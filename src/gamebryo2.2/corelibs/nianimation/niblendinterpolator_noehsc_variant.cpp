
// src/gamebryo2.2/corelibs/nianimation/niblendinterpolator_noehsc_variant.cpp - flag-variant unit created 2026-10-27 by flag_proofs.py: contributor code for these functions matched byte for
// byte only under /MT /O2 /GS /Gy (unit src/gamebryo2.2/corelibs/nianimation/niblendinterpolator.cpp lists /MT /O2 /GS /EHsc /Gy). Declarations copied from that unit's skeleton; move the functions
// to their real unit once identified.

#include "../../../../include/NiStream.h"
#include "../../../../include/MemoryManager.h"
#include "niblendinterpolator_types_NiBlendInterpolator.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "../../../../include/NiCloningProcess.h"
#include "fnv_native_stream_bytes.h"
#include <climits>
#include <memory>

extern MemoryManager g_memoryManager;

// @fnv 0x00a37510
void NiBlendInterpolator::CopyMembers(NiBlendInterpolator* dest, CloningProcess& process)
{
    // 00AA1000 jumps to NiObject::CopyMemberData. Register before cloning any child.
    NiObject::CopyMemberData(dest, process);
    dest->m_uFlags = m_uFlags;
    dest->m_ucArraySize = m_ucArraySize;
    dest->m_pkInterpArray = new NiBlendInterpolator__InterpArrayItem[m_ucArraySize];
    dest->m_fWeightThreshold = m_fWeightThreshold;
    if (m_uFlags & 1)
        return;

    for (unsigned i = 0; i < m_ucArraySize; ++i)
    {
        const auto& item = m_pkInterpArray[i];
        auto& copy = dest->m_pkInterpArray[i];
        if (auto* child = item.m_spControllerInterpolator.m_pObject)
            copy.m_spControllerInterpolator = static_cast<NiInterpolator*>(child->MakeClone(process));
        copy.m_fWeight = item.m_fWeight;
        copy.m_fNormalizedWeight = item.m_fNormalizedWeight;
        copy.m_cPriority = item.m_cPriority;
        copy.m_fEaseSpinner = item.m_fEaseSpinner;
        copy.m_fLastEvaluationTime = item.m_fLastEvaluationTime;
    }
    dest->m_ucInterpCount = m_ucInterpCount;
    dest->m_ucSingleIdx = m_ucSingleIdx;
    dest->m_fSingleTime = m_fSingleTime;
    dest->m_cHighPriority = m_cHighPriority;
    dest->m_cNextHighPriority = m_cNextHighPriority;
}

extern unsigned char DAT_011a83ff;

extern MemoryManager _g_memoryManager;

class FUN_00a370a0 : public NiBlendInterpolator__InterpArrayItem
{
  public:
    __declspec(nothrow) FUN_00a370a0();
    static void* operator new[](unsigned int uiSize)
    {
        return _g_memoryManager.Allocate(uiSize);
    }
    static void operator delete[](void* pvMem)
    {
        _g_memoryManager.Deallocate(pvMem);
    }
};

class NiBlendInterpolatorW : public NiBlendInterpolator
{
  public:
    bool NiBlendInterpolator_ReallocateArrays();
};

// @fnv 0x00a37690
// src: XBOX_PDB 0x00a37690
// pdb: NiBlendInterpolator::ReallocateArrays | NiBlendInterpolator.obj | retail, upstream name already matches, high
// pdb locals: ucNewArraySize, uc, pkNewInterpArray
bool NiBlendInterpolatorW::NiBlendInterpolator_ReallocateArrays()
{
    if (DAT_011a83ff == 0)
        return false;

    unsigned char ucNewArraySize = m_ucArraySize + DAT_011a83ff;
    if (ucNewArraySize < 4)
        ucNewArraySize = 4;

    FUN_00a370a0* pkNewInterpArray = new FUN_00a370a0[ucNewArraySize];
    for (unsigned char uc = 0; uc < m_ucArraySize; uc++)
    {
        *(NiBlendInterpolator__InterpArrayItem*)&pkNewInterpArray[uc] = m_pkInterpArray[uc];
    }
    delete[] (FUN_00a370a0*)m_pkInterpArray;

    m_pkInterpArray = pkNewInterpArray;
    m_ucArraySize = ucNewArraySize;

    return true;
}

void LoadBlendInterpolatorItem(NiBlendInterpolator__InterpArrayItem& item, NiStream& stream);

// @fnv 0x00a37980
// src: XBOX_PDB 0x00a37980
// pdb: NiBlendInterpolator::LoadBinary | NiBlendInterpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBlendInterpolator::LoadBinary(NiStream& kStream)
{
    // PC 0x00a88a40 jumps directly to 0x00a5d610. Do not redispatch virtually.
    NiObject::LoadBinary(kStream);
    using FnvStartup::ReadStreamValue;
    const unsigned version = kStream.m_uiNifFileVersion;
    const bool wideIndices = version < 0x0a01006e;
    const bool packedFlags = version >= 0x0a010070;
    unsigned char flags = m_uFlags;
    if (packedFlags)
    {
        ReadStreamValue(kStream, flags);
        flags &= ~4;
    }

    auto readIndex = [&]() -> unsigned char {
        if (wideIndices)
        {
            unsigned short value;
            ReadStreamValue(kStream, value);
            return static_cast<unsigned char>(value);
        }
        unsigned char value;
        ReadStreamValue(kStream, value);
        return value;
    };
    const unsigned char size = readIndex();
    if (wideIndices)
    {
        unsigned short growBy;
        ReadStreamValue(kStream, growBy);
    }

    // PC 0x00a37a50 allocates an array with the count cookie and initializes
    // each interpolator pointer. Own the slots until every read has succeeded.
    using Item = NiBlendInterpolator__InterpArrayItem;
    std::unique_ptr<Item[]> items(new Item[size]);
    auto readItems = [&]() {
        for (unsigned i = 0; i < size; ++i)
            LoadBlendInterpolatorItem(items[i], kStream);
    };
    auto readPriority = [&]() -> char {
        if (wideIndices)
        {
            int value;
            ReadStreamValue(kStream, value);
            return value == INT_MIN ? static_cast<char>(0x80) : static_cast<char>(value);
        }
        char value;
        ReadStreamValue(kStream, value);
        return value;
    };

    float threshold;
    unsigned char count = m_ucInterpCount, single = m_ucSingleIdx;
    char high = m_cHighPriority, next = m_cNextHighPriority;
    float singleTime = m_fSingleTime;
    float highSum = m_fHighSumOfWeights, nextSum = m_fNextHighSumOfWeights;
    float highEase = m_fHighEaseSpinner;
    NiInterpolator* singleInterpolator = nullptr;
    if (!packedFlags)
    {
        // The legacy layout always serializes the slots before its two booleans.
        readItems();
        unsigned char managed, highestOnly;
        ReadStreamValue(kStream, managed);
        ReadStreamValue(kStream, threshold);
        ReadStreamValue(kStream, highestOnly);
        flags = static_cast<unsigned char>((flags & ~3) | (managed ? 1 : 0) | (highestOnly ? 2 : 0));
        count = readIndex();
        single = readIndex();
        if (version >= 0x0a01006c)
        {
            singleInterpolator = static_cast<NiInterpolator*>(kStream.DeserializeObject());
            ReadStreamValue(kStream, singleTime);
        }
        high = readPriority();
        next = readPriority();
    }
    else
    {
        ReadStreamValue(kStream, threshold);
        if (!(flags & 1))
        {
            count = readIndex();
            single = readIndex();
            high = readPriority();
            next = readPriority();
            ReadStreamValue(kStream, singleTime);
            ReadStreamValue(kStream, highSum);
            ReadStreamValue(kStream, nextSum);
            ReadStreamValue(kStream, highEase);
            readItems();
            singleInterpolator = static_cast<NiInterpolator*>(kStream.DeserializeObject());
        }
    }

    delete[] m_pkInterpArray;
    m_pkInterpArray = items.release();
    m_uFlags = flags;
    m_ucArraySize = size;
    m_fWeightThreshold = threshold;
    m_ucInterpCount = count;
    m_ucSingleIdx = single;
    m_cHighPriority = high;
    m_cNextHighPriority = next;
    m_fSingleTime = singleTime;
    m_fHighSumOfWeights = highSum;
    m_fNextHighSumOfWeights = nextSum;
    m_fHighEaseSpinner = highEase;
    m_pkSingleInterpolator = singleInterpolator; // Borrowed; slots hold the counted references.
}
