#include "NiExtraData.h"
#include "NiTimeController.h"
#include "NiRTTI.h"
#include "fnv_native_stream_bytes.h"

void _NiFree_00aa10f0(void*);
namespace FnvStartup { extern const NiRTTI NiObjectNETRTTI; }

NiObjectNET::NiObjectNET()
    : m_spControllers(nullptr), m_ppkExtra(nullptr), m_usExtraDataSize(0), m_usMaxSize(0)
{
}

NiObjectNET::~NiObjectNET()
{
    RemoveAllExtraData();
    if (m_spControllers)
        m_spControllers->NiRefObject::DecRefCount();
}

const NiRTTI* NiObjectNET::GetRTTI() const { return &FnvStartup::NiObjectNETRTTI; }

// @fnv 0x00a5c180
bool NiObjectNET::RegisterStreamables(NiStream& stream)
{
    if (!NiObject::RegisterStreamables(stream) || !stream.RegisterFixedString(m_kName))
        return false;
    for (unsigned i = 0; i < m_usExtraDataSize; ++i)
        if (auto* extra = m_ppkExtra[i])
            if (extra->IsGeometryController())
                extra->RegisterStreamables(stream);
    if (m_spControllers)
        m_spControllers->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a5c5b0
void NiObjectNET::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    stream.WriteFixedString(m_kName);
    unsigned count = 0;
    for (unsigned i = 0; i < m_usExtraDataSize; ++i)
        if (m_ppkExtra[i] && m_ppkExtra[i]->IsGeometryController())
            ++count;
    FnvStartup::WriteStreamValue(stream, count);
    for (unsigned i = 0; i < m_usExtraDataSize; ++i)
        if (m_ppkExtra[i] && m_ppkExtra[i]->IsGeometryController())
            stream.SaveLinkID(m_ppkExtra[i]);
    stream.SaveLinkID(NiTimeController::FirstStreamable(m_spControllers));
}
