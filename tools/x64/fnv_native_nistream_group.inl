#include "NiStream.h"
#include <stdexcept>

// PC 0x00a634e0 indexes the stream's group table. ID zero is reserved
// for independent allocations; reject a corrupt index before dereferencing.
NiObjectGroup* NiStream::GetObjectGroup(unsigned id)
{
    if (id == 0)
        return nullptr;
    if (id >= m_kGroups.m_usSize)
        throw std::runtime_error("NIF object group index is out of range");
    return m_kGroups.m_pBase[id];
}
