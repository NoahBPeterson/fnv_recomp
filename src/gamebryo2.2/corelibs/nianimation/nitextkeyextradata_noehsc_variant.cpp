#include "NiTextKeyExtraData.h"
#include "nitextkey_decls.h"
#include "fnv_native_nistream.h"
#include "fnv_native_stream_bytes.h"
#include <memory>

// @fnv 0x00a46c20
void NiTextKeyExtraData::CopyMembers(NiTextKeyExtraData* destination, CloningProcess& cloning)
{
    NiExtraData::CopyMembers_00a7b330(destination, &cloning);
    destination->m_uiNumKeys = m_uiNumKeys;
    if (!m_uiNumKeys || GetRTTI() != &ms_RTTI)
    {
        destination->m_pKeys = nullptr;
        return;
    }

    destination->m_pKeys = new TimedTextEntry[m_uiNumKeys];
    for (unsigned i = 0; i < m_uiNumKeys; ++i)
    {
        destination->m_pKeys[i].m_fTime = m_pKeys[i].m_fTime;
        FnvNif::AssignFixedString(destination->m_pKeys[i].m_kText, m_pKeys[i].m_kText);
    }
}

// @fnv 0x00a46e00
void NiTextKeyExtraData::LoadBinary(NiStream& stream)
{
    NiExtraData::LoadBinary(stream);
    unsigned count;
    FnvStartup::ReadStreamValue(stream, count);
    if (!count)
        return; // In the PC loader zero does not replace the existing array.

    std::unique_ptr<TimedTextEntry[]> keys(new TimedTextEntry[count]);
    for (unsigned i = 0; i < count; ++i)
        keys[i].LoadBinary(stream);
    m_uiNumKeys = count;
    m_pKeys = keys.release();
}
