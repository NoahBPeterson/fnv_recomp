#include "fnv_native_extra_types.h"
#include "NiExtraData.h"
#include "NiObjectNET.h"
#include "NiStream.h"
#include <mutex>

void _NiFree_00aa10f0(void*);

namespace {
// PC 011F4380 is a recursive critical section shared by queries and edits.
// Last-reference callbacks can look up another node while the lock is held.
std::recursive_mutex& ExtraDataLock()
{
    static std::recursive_mutex lock;
    return lock;
}
}

// @fnv 0x00a5b990
void NiObjectNET::DeleteExtraData(unsigned short index)
{
    std::lock_guard<std::recursive_mutex> lock(ExtraDataLock());
    if (index >= m_usExtraDataSize)
        return;
    // The destructor observes the old count and the entry still in its slot.
    if (auto* extra = m_ppkExtra[index])
        extra->NiRefObject::DecRefCount();
    for (unsigned i = index + 1; i < m_usExtraDataSize; ++i)
        m_ppkExtra[i - 1] = m_ppkExtra[i];
    m_ppkExtra[--m_usExtraDataSize] = nullptr;
}

// @fnv 0x00a5bf50
bool NiObjectNET::RemoveExtraDataAt(unsigned short index)
{
    std::lock_guard<std::recursive_mutex> lock(ExtraDataLock());
    if (index >= m_usExtraDataSize)
        return false;
    DeleteExtraData(index);
    return true;
}

// @fnv 0x00a5bfa0
void NiObjectNET::RemoveAllExtraData()
{
    std::lock_guard<std::recursive_mutex> lock(ExtraDataLock());
    // The PC decrements the 16-bit count before testing its sign.
    for (int i = static_cast<short>(m_usExtraDataSize - 1); i >= 0; --i)
        DeleteExtraData(static_cast<unsigned short>(i));
    _NiFree_00aa10f0(m_ppkExtra);
    m_ppkExtra = nullptr;
    m_usMaxSize = 0;
    m_usExtraDataSize = 0;
}

// @fnv 0x00a5c6a0
void NiObjectNET::PostLinkObject(NiStream& stream)
{
    NiObject::PostLinkObject(stream);
    // LoadBinary already rejects pre-5.0.0.11 streams. Their extra-data
    // linked list is not compatible with m_ppkExtra's array representation.
    for (unsigned short i = 0; i < m_usExtraDataSize; )
    {
        NiExtraData* extra = m_ppkExtra[i];
        if (extra && extra->GetRTTI() == &FnvNif::kVertWeights)
        {
            RemoveExtraDataAt(i);
            i = 0; // Restart after compaction, as in the PC method.
        }
        else
            ++i;
    }
}
