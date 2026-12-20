#include "fnv_native_extra_types.h"
#include "NiExtraData.h"
#include "NiObjectNET.h"
#include "NiStream.h"
#include <mutex>

namespace {
std::mutex& ExtraDataLock()
{
    static std::mutex lock;
    return lock;
}
}

bool NiObjectNET::RemoveExtraDataAt(unsigned short index)
{
    NiExtraData* extra;
    {
        std::lock_guard<std::mutex> lock(ExtraDataLock());
        if (index >= m_usExtraDataSize)
            return false;
        extra = m_ppkExtra[index];
        for (unsigned i = index + 1; i < m_usExtraDataSize; ++i)
            m_ppkExtra[i - 1] = m_ppkExtra[i];
        m_ppkExtra[--m_usExtraDataSize] = nullptr;
    }
    // A Tile::Extra destructor can look up another node.
    if (extra)
        extra->NiRefObject::DecRefCount();
    return true;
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
