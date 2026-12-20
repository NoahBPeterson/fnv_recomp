#include "NiStringExtraData.h"
#include "NiStream.h"
#include "NiRTTI.h"
#include "NiExtraDataViewer.h"
#include "NiViewerStrings.h"
#include "fnv_native_extra_types.h"
#include "fnv_native_extradata.h"
#include "fnv_native_nistream.h"

// @fnv 0x00fb5b70
const NiRTTI NiStringExtraData::ms_RTTI("NiStringExtraData", &FnvNif::kExtra);

// @fnv 0x00a74220
const NiRTTI* NiStringExtraData::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a74230
NiObject* NiStringExtraData_CreateObject() { return new NiStringExtraData; }

// @fnv 0x00a742c0
NiStringExtraData::~NiStringExtraData() = default;

const NiFixedString& NiStringExtraData::GetString() { return m_kString; }

// @fnv 0x00a74260
void NiStringExtraData::LoadBinary(NiStream& stream)
{
    NiExtraData::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x14010001)
        stream.ReadFixedString(m_kString);
    else
        stream.ReadStringTableEntry(m_kString);
}

// @fnv 0x00a741d0
bool NiStringExtraData::RegisterStreamables(NiStream& stream)
{
    if (!NiExtraData::RegisterStreamables(stream))
        return false;
    stream.RegisterFixedString(m_kString);
    return true;
}

// @fnv 0x00a74200
void NiStringExtraData::SaveBinary(NiStream& stream)
{
    NiExtraData::SaveBinary(stream);
    stream.WriteFixedString(m_kString);
}

// @fnv 0x00a742a0
bool NiStringExtraData::IsEqual(NiObject* other) const
{
    // Like the PC method, compare the interned payload, not the extra's key.
    return other && m_kString.m_kHandle == static_cast<NiStringExtraData*>(other)->m_kString.m_kHandle;
}

// @fnv 0x00a74300
NiObject* NiStringExtraData::MakeClone(CloningProcess& cloning)
{
    auto* clone = new NiStringExtraData;
    NiObject::CopyMemberData(clone, cloning);
    clone->SetName(m_kName);
    FnvNif::AssignFixedString(clone->m_kString, m_kString);
    return clone;
}

// @fnv 0x00a74380
void NiStringExtraData::GetViewerStrings(NiViewerStringsArray* strings)
{
    GetExtraDataViewerStrings(*this, strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("NiStringExtraData"));
    AppendViewerString(*strings, NiGetViewerString_00a7d5e0("m_kString", m_kString.m_kHandle));
}
