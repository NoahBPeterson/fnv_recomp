#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiFloatKey.h"
#include "../../../../include/NiGeometry.h"
#include "../../../../include/NiGeometryData.h"
#include <cfloat>
#include "../../../../include/NiUVController.h"
#include "../../../../include/NiGeometryRTTI.h"

// PC 00a3afe0, shared with the geometry morpher.
bool NiUVController::TargetIsRequiredType() const
{
    return m_pkTarget && m_pkTarget->IsKindOfType(&NiGeometryTypes::NiGeometry);
}
#include "../../../../include/NiObject.h"
#include "../../../../include/NiUVData.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"

// src/gamebryo2.2/corelibs/nianimation/niuvcontroller.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/niuvcontroller.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

static_assert(sizeof(void*) != 4 || (sizeof(NiUVData) == 0x4c && sizeof(NiUVController) == 0x50), "UV layout");
static_assert(sizeof(void*) != 4 || (offsetof(NiUVData, m_uiNumUOffsetKeys) == 8 &&
    offsetof(NiUVData, m_pkUOffsetKeys) == 12 && offsetof(NiUVData, m_eUOffsetType) == 16 &&
    offsetof(NiUVData, m_fLastUOffset) == 56 && offsetof(NiUVData, m_ucUOffsetSize) == 72 &&
    offsetof(NiUVController, m_uiLastUOffsetIdx) == 52), "UOffset layout");
static_assert(sizeof(void*) != 4 || (offsetof(NiUVData, m_uiNumVOffsetKeys) == 20 &&
    offsetof(NiUVData, m_pkVOffsetKeys) == 24 && offsetof(NiUVData, m_eVOffsetType) == 28 &&
    offsetof(NiUVData, m_fLastVOffset) == 60 && offsetof(NiUVData, m_ucVOffsetSize) == 73 &&
    offsetof(NiUVController, m_uiLastVOffsetIdx) == 60), "VOffset layout");
static_assert(sizeof(void*) != 4 || (offsetof(NiUVData, m_uiNumUTilingKeys) == 32 &&
    offsetof(NiUVData, m_pkUTilingKeys) == 36 && offsetof(NiUVData, m_eUTilingType) == 40 &&
    offsetof(NiUVData, m_fLastUTiling) == 64 && offsetof(NiUVData, m_ucUTilingSize) == 74 &&
    offsetof(NiUVController, m_uiLastUTilingIdx) == 56), "UTiling layout");
static_assert(sizeof(void*) != 4 || (offsetof(NiUVData, m_uiNumVTilingKeys) == 44 &&
    offsetof(NiUVData, m_pkVTilingKeys) == 48 && offsetof(NiUVData, m_eVTilingType) == 52 &&
    offsetof(NiUVData, m_fLastVTiling) == 68 && offsetof(NiUVData, m_ucVTilingSize) == 75 &&
    offsetof(NiUVController, m_uiLastVTilingIdx) == 64), "VTiling layout");

// @fnv 0x00a45a90
const unsigned char* NiUVController::GetUTilingKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const
{
    const NiUVData* data = m_spUVData.m_pObject;
    count = data ? data->m_uiNumUTilingKeys : 0;
    type = data ? static_cast<NiAnimationKey::KeyType>(data->m_eUTilingType) : NiAnimationKey::NOINTERP;
    stride = data ? data->m_ucUTilingSize : 0;
    return data ? data->m_pkUTilingKeys : nullptr;
}

// @fnv 0x00a45b30
const NiRTTI* NiUVController::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a459f0
const unsigned char* NiUVController::GetUOffsetKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const
{
    const NiUVData* data = m_spUVData.m_pObject;
    count = data ? data->m_uiNumUOffsetKeys : 0;
    type = data ? static_cast<NiAnimationKey::KeyType>(data->m_eUOffsetType) : NiAnimationKey::NOINTERP;
    stride = data ? data->m_ucUOffsetSize : 0;
    return data ? data->m_pkUOffsetKeys : nullptr;
}

// @fnv 0x00a45ae0
const unsigned char* NiUVController::GetVTilingKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const
{
    const NiUVData* data = m_spUVData.m_pObject;
    count = data ? data->m_uiNumVTilingKeys : 0;
    type = data ? static_cast<NiAnimationKey::KeyType>(data->m_eVTilingType) : NiAnimationKey::NOINTERP;
    stride = data ? data->m_ucVTilingSize : 0;
    return data ? data->m_pkVTilingKeys : nullptr;
}

// @fnv 0x00a45a40
const unsigned char* NiUVController::GetVOffsetKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const
{
    const NiUVData* data = m_spUVData.m_pObject;
    count = data ? data->m_uiNumVOffsetKeys : 0;
    type = data ? static_cast<NiAnimationKey::KeyType>(data->m_eVOffsetType) : NiAnimationKey::NOINTERP;
    stride = data ? data->m_ucVOffsetSize : 0;
    return data ? data->m_pkVOffsetKeys : nullptr;
}

// @fnv 0x00a46070
void NiUVController::SaveBinary(NiStream& stream)
{
    NiTimeController::SaveBinary(stream);
    unsigned width = sizeof(m_usTextureSet);
    stream.m_pkOstr->BinaryWrite(&m_usTextureSet, width, &width, 1);
    stream.SaveLinkID(m_spUVData.m_pObject);
}

// @fnv 0x00a46150
void NiUVController::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiTimeController::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// @fnv 0x00a45970
// src: XBOX_PDB 0x00a45970
bool NiUVController::RegisterStreamables(NiStream& kStream)
{
    if (!NiTimeController::RegisterStreamables(kStream))
        return false;
    NiUVData* pkUVData = m_spUVData.m_pObject;
    if (pkUVData)
        pkUVData->RegisterStreamables(kStream);
    return true;
}

// @fnv 0x00a45cf0
// src: XBOX_PDB 0x00a45cf0
void NiUVController::Update(NiUpdateData& update)
{
    if (!DontDoUpdate(update.fTime))
        m_bChanged = true;
}

// @fnv 0x00a45fa0
void __thiscall NiUVController::AssignRefObj(NiUVData* apRefObj)
{
    // Reset the cache even if NiPointer already holds these same tracks.
    m_spUVData = apRefObj;
    m_uiLastUOffsetIdx = 0;
    m_uiLastVOffsetIdx = 0;
    m_uiLastUTilingIdx = 0;
    m_uiLastVTilingIdx = 0;
    ResetKeyTimeExtrema();
}

// @fnv 0x00a45910
void NiUVController::LinkObject(NiStream& stream)
{
    NiTimeController::LinkObject(stream);
    // Unlike AssignRefObj, linking must not reset the key indices or time range.
    m_spUVData = static_cast<NiUVData*>(stream.GetLoadedObject());
}

// @fnv 0x00a45b40
void NiUVController::SetTarget(NiObjectNET* target)
{
    NiUVData* data = m_spUVData.m_pObject;
    data->m_fLastUOffset = data->m_fLastVOffset = 0.0f;
    data->m_fLastUTiling = data->m_fLastVTiling = 1.0f;
    NiTimeController::SetTarget(target);
}

NiUVController::NiUVController()
    : m_uiLastUOffsetIdx(0), m_uiLastUTilingIdx(0), m_uiLastVOffsetIdx(0),
      m_uiLastVTilingIdx(0), m_usTextureSet(0), m_bChanged(false)
{}

// @fnv 0x00a45b60
// The deleting destructor at 00a46000 also invokes the inherited sized deallocator.
NiUVController::~NiUVController()
{
    m_spUVData = nullptr;
}

// @fnv 0x00a45f50
NiObject* __cdecl NiUVController::CreateObject()
{
    return new NiUVController;
}

// @fnv 0x00a46020
void NiUVController::LoadBinary(NiStream& stream)
{
    NiTimeController::LoadBinary(stream);
    unsigned width = sizeof(m_usTextureSet);
    stream.m_pkIstr->BinaryRead(&m_usTextureSet, width, &width, 1);
    stream.ReadLinkID();
}

// @fnv 0x00a459a0
bool NiUVController::IsEqual(NiObject* object) const
{
    if (!NiTimeController::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiUVController*>(object);
    if (m_usTextureSet != other->m_usTextureSet)
        return false;
    auto* data = m_spUVData.m_pObject;
    auto* rhs = other->m_spUVData.m_pObject;
    if (!data || !rhs)
        return data == rhs;
    return data->IsEqual(rhs);
}

// @fnv 0x00a460c0
NiObject* NiUVController::MakeClone(CloningProcess& process)
{
    auto* dest = new NiUVController;
    NiTimeController::CopyMemberData(dest, process);
    dest->m_uiLastUOffsetIdx = m_uiLastUOffsetIdx;
    dest->m_uiLastUTilingIdx = m_uiLastUTilingIdx;
    dest->m_uiLastVOffsetIdx = m_uiLastVOffsetIdx;
    dest->m_uiLastVTilingIdx = m_uiLastVTilingIdx;
    dest->m_usTextureSet = m_usTextureSet;
    // Only a controller with data resets the copied indices and time range.
    // The pending display bit stays at the constructor default in both cases.
    if (m_spUVData.m_pObject)
        dest->AssignRefObj(m_spUVData.m_pObject);
    return dest;
}

// Computes the time bounds from the first and last keys of each UV channel.
// @fnv 0x00a45bc0
// src: XBOX_PDB 0x00a45bc0
// pdb: NiUVController::ResetKeyTimeExtrema | NiUVController.obj | debug, upstream name already matches, high
// pdb locals: uiNumKeys, uiNumKeysM1, pkKeys, ucSize, eType
void __thiscall NiUVController::ResetKeyTimeExtrema()
{
    m_fLoKeyTime = FLT_MAX;
    m_fHiKeyTime = -FLT_MAX;
    NiUVData* pChan = m_spUVData.m_pObject;
    if (pChan)
    {
        float* pData = (float*)pChan->m_pkUOffsetKeys;
        int iCount = (int)pChan->m_uiNumUOffsetKeys;
        unsigned char s = pChan->m_ucUOffsetSize;
        if (pData)
        {
            if (pData[0] < 3.4028234663852886e+38)
                m_fLoKeyTime = pData[0];
            iCount -= 1;
            if (*(float*)((char*)pData + s * iCount) > -3.4028234663852886e+38)
                m_fHiKeyTime = *(float*)((char*)pData + s * iCount);
        }
    }
    pChan = m_spUVData.m_pObject;
    if (pChan)
    {
        float* pData = (float*)pChan->m_pkVOffsetKeys;
        int iCount = (int)pChan->m_uiNumVOffsetKeys;
        unsigned char s = pChan->m_ucVOffsetSize;
        if (pData)
        {
            if (pData[0] < m_fLoKeyTime)
                m_fLoKeyTime = pData[0];
            iCount -= 1;
            if (*(float*)((char*)pData + s * iCount) > m_fHiKeyTime)
                m_fHiKeyTime = *(float*)((char*)pData + s * iCount);
        }
    }
    pChan = m_spUVData.m_pObject;
    if (pChan)
    {
        float* pData = (float*)pChan->m_pkUTilingKeys;
        int iCount = (int)pChan->m_uiNumUTilingKeys;
        unsigned char s = pChan->m_ucUTilingSize;
        if (pData)
        {
            if (pData[0] < m_fLoKeyTime)
                m_fLoKeyTime = pData[0];
            iCount -= 1;
            if (*(float*)((char*)pData + s * iCount) > m_fHiKeyTime)
                m_fHiKeyTime = *(float*)((char*)pData + s * iCount);
        }
    }
    pChan = m_spUVData.m_pObject;
    if (pChan)
    {
        int iCount = (int)pChan->m_uiNumVTilingKeys;
        unsigned char s = pChan->m_ucVTilingSize;
        float* pData = (float*)pChan->m_pkVTilingKeys;
        if (pData)
        {
            if (pData[0] < m_fLoKeyTime)
                m_fLoKeyTime = pData[0];
            iCount -= 1;
            if (*(float*)((char*)pData + s * iCount) > m_fHiKeyTime)
                m_fHiKeyTime = *(float*)((char*)pData + s * iCount);
        }
    }
}

// Applies animated UV offset and tiling to the target geometry's texture coordinates when m_bChanged is set.
// @fnv 0x00a45d10
// pdb: NiUVController::OnPreDisplay | NiUVController.obj | retail, object-file run extension, low
// pdb locals: uiNumKeys, fUOffset, pkKeys, fVOffsetDiff, fVTilingDiff, fVOffset, fUTilingDiff, fVTiling, fUOffsetDiff, ucSize, kDiff, pkTargetData, fUTiling, pkTextureSet, eType, usNumPoints, i
void NiUVController::OnPreDisplay()
{
    if (!m_bChanged)
        return;

    NiGeometryData* pkData = static_cast<NiGeometry*>(m_pkTarget)->m_spModelData.m_pObject;
    if (m_usTextureSet >= (pkData->m_usDataFlags & NiGeometryData::TEXTURE_SET_MASK))
        return;

    float fAnimOffsetU, fAnimOffsetV, fAnimTilingU, fAnimTilingV;
    {
        unsigned int uiNumKeys;
        NiAnimationKey::KeyType eType;
        unsigned char ucSize;
        const unsigned char* pkKeys;

        fAnimOffsetU = 0.0f;
        pkKeys = GetUOffsetKeys(uiNumKeys, eType, ucSize);
        if (pkKeys)
            fAnimOffsetU = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys,
                eType, uiNumKeys, m_uiLastUOffsetIdx, ucSize);

        fAnimOffsetV = 0.0f;
        pkKeys = GetVOffsetKeys(uiNumKeys, eType, ucSize);
        if (pkKeys)
            fAnimOffsetV = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys,
                eType, uiNumKeys, m_uiLastVOffsetIdx, ucSize);

        fAnimTilingU = 1.0f;
        pkKeys = GetUTilingKeys(uiNumKeys, eType, ucSize);
        if (pkKeys)
            fAnimTilingU = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys,
                eType, uiNumKeys, m_uiLastUTilingIdx, ucSize);

        fAnimTilingV = 1.0f;
        pkKeys = GetVTilingKeys(uiNumKeys, eType, ucSize);
        if (pkKeys)
            fAnimTilingV = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys,
                eType, uiNumKeys, m_uiLastVTilingIdx, ucSize);
    }

    NiUVData* pkUV = m_spUVData.m_pObject;
    float fScaleU = fAnimTilingU / pkUV->m_fLastUTiling;
    float fPrevOffsetU = pkUV->m_fLastUOffset;
    float fScaleV = fAnimTilingV / pkUV->m_fLastVTiling;
    float fPrevOffsetV = pkUV->m_fLastVOffset;

    NiPoint2* pkTex = pkData->NiGeometryData_GetTextureSet(m_usTextureSet);

    float fDeltaU = fAnimOffsetU - fPrevOffsetU * fScaleU;
    float fDeltaV = fAnimOffsetV - fPrevOffsetV * fScaleV;
    NiPoint2 kTrans;
    kTrans.x = 0.5 * (1.0f - fScaleU) - fDeltaU;
    kTrans.y = 0.5 * (1.0f - fScaleV) + fDeltaV;

    unsigned short usVertexCount = pkData->m_usVertices;
    for (unsigned short i = 0; i < usVertexCount; i++)
    {
        pkTex[i].x = pkTex[i].x * fScaleU + kTrans.x;
        pkTex[i].y = pkTex[i].y * fScaleV + kTrans.y;
    }

    pkUV->m_fLastUOffset = fAnimOffsetU;
    pkUV->m_fLastVOffset = fAnimOffsetV;
    pkUV->m_fLastUTiling = fAnimTilingU;
    pkUV->m_fLastVTiling = fAnimTilingV;

    pkData->SetDirtyFlags(8);
    m_bChanged = false;
}
