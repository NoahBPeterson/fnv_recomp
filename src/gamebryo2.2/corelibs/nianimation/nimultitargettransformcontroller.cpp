#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiSceneTypes.h"
#include <float.h>
#include <string.h>
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiControllerTypes.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiBlendInterpolator.h"
#include "../../../../include/NiBlendTransformInterpolator.h"
#include "../../../../include/NiFixedString.h"
#include "../../../../include/NiInterpController.h"
#include "../../../../include/NiMultiTargetTransformController.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiTimeController.h"
#include "../../../../include/NiTransformController.h"
#include "../../../../include/NiTransformInterpolator.h"
#include "../../../../include/NiMatrix3.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiCloningProcess.h"

void _NiFree_00aa10f0(void*);

inline NiQuaternion::NiQuaternion() {}
inline NiQuaternion& NiQuaternion::operator=(const NiQuaternion& value)
{
    memcpy(this, &value, sizeof(value));
    return *this;
}

inline bool NiTimeController::GetManagerControlled() const
{
    return (m_uiObjectFlags >> 5) & 1;
}


// @fnv 0x00a2ffe0
// pdb: NiMultiTargetTransformController::CreatePoseInterpolator | NiMultiTargetTransformController.obj | retail, object-file gap fill, high
// pdb params: usIndex
// pdb locals: kTransform, pkTarget, kRotate
NiInterpolator* NiMultiTargetTransformController::GetInterpolatorAtIndex(unsigned short usIndex)
{
    NiAVObject* source = m_ppTargetObjects[usIndex];
    NiQuaternion rotate;
    NiQuatTransform transform;
    rotate.FromRotationMatrix(source->m_kLocal.m_Rotate);
    memcpy(&transform.m_kTranslate, &source->m_kLocal.m_Translate, sizeof(NiPoint3));
    memcpy(&transform.m_kRotate, &rotate, sizeof(rotate));
    transform.m_fScale = source->m_kLocal.m_fScale;
    void* storage = NiMemObject::operator new(sizeof(NiTransformInterpolator));
    return storage ? new (storage) NiTransformInterpolator(transform) : nullptr;
}

// @fnv 0x00a2fd40
const char* NiMultiTargetTransformController::GetTargetName(unsigned short index) const
{
    return m_ppTargetObjects[index]->m_kName.m_kHandle;
}


// @fnv 0x00a30070
// src: XBOX_RETAIL_PDB 0x00a30070
// pdb: NiMultiTargetTransformController::CopyMembers | NiMultiTargetTransformController.obj | retail, object-file gap fill, high
// pdb params: pkDest, kCloning
// pdb locals: us
void NiMultiTargetTransformController::CopyMemberData(NiMultiTargetTransformController* dest, CloningProcess& process)
{
    NiInterpController::CopyMemberData(dest, process);
    dest->AllocateStorage(m_usNumInterps);
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
        m_pkBlendInterpolators[i].CreateCloneInPlace(&dest->m_pkBlendInterpolators[i], process);
}

// @fnv 0x00a300d0
// src: XBOX_PDB 0x00a300d0
// pdb: NiMultiTargetTransformController::ProcessClone | NiMultiTargetTransformController.obj | retail, upstream name already matches, high
// pdb params: kCloning
// pdb locals: bCloned, pkClone, pkDest, us
void NiMultiTargetTransformController::ProcessClone(CloningProcess& process)
{
    NiTimeController::ProcessClone(process);
    NiObject* mapped = nullptr;
    FindClone(process, mapped);
    auto* dest = static_cast<NiMultiTargetTransformController*>(mapped);
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
    {
        m_pkBlendInterpolators[i].ProcessClone(process);
        if (auto* target = m_ppTargetObjects[i])
            dest->m_ppTargetObjects[i] = target->FindClone(process, mapped) ? static_cast<NiAVObject*>(mapped) : nullptr;
    }
}

// PC vtable 01096444 slots 50 and 54 both return immediately (00d070a0).
// The blends live in the controller array and cannot be replaced by the caller.
void NiMultiTargetTransformController::SetInterpolator(NiInterpolator*, unsigned short) {}
void NiMultiTargetTransformController::SetInterpolatorForTarget(NiInterpolator*, unsigned short) {}

// PC 00a2fac0: interpolator slot 46, independent of the target index.
bool NiMultiTargetTransformController::ControlsTransform(NiInterpolator* interpolator, unsigned short) const
{
    return interpolator->IsTransformValueSupported();
}

// @fnv 0x00a2fa30
NiInterpolator* NiMultiTargetTransformController::GetInterpolator(unsigned short index) const
{
    return &m_pkBlendInterpolators[index];
}

// @fnv 0x00a2fa50
NiBlendInterpolator* NiMultiTargetTransformController::GetBlendInterpolator(
    unsigned short index, bool, bool, float, unsigned char)
{
    return &m_pkBlendInterpolators[index];
}

// @fnv 0x00a2fa70
void NiMultiTargetTransformController::SetActiveTimeRange(float start, float end)
{
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
        m_pkBlendInterpolators[i].SetActiveTimeRange(start, end);
}

// @fnv 0x00a2fbd0
// src: COMMUNITY 0x00a2fbd0
const NiRTTI* NiMultiTargetTransformController::GetRTTI() const
{
    return &NiControllerTypes::MultiTargetTransform;
}

// @fnv 0x00a30240
unsigned short NiMultiTargetTransformController::GetTargetIndex(const NiFixedString& id) const
{
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
        if (m_ppTargetObjects[i] && m_ppTargetObjects[i]->m_kName.m_kHandle == id.m_kHandle)
            return i;
    return NiInterpController::INVALID_INDEX;
}

// @fnv 0x00a302a0
bool NiMultiTargetTransformController::TargetIsRequiredType() const
{
    return HasAVObjectTarget();
}

// The PC factory and clone both inline the same initialization after the base.
NiMultiTargetTransformController::NiMultiTargetTransformController()
    : m_pkBlendInterpolators(nullptr), m_ppTargetObjects(nullptr), m_usNumInterps(0)
{}

// PC 00a31ae3: the sequence also allocates one blend per target slot.
NiMultiTargetTransformController::NiMultiTargetTransformController(unsigned short count)
    : NiMultiTargetTransformController()
{
    AllocateStorage(count);
}

// @fnv 0x00a302d0
NiObject* NiMultiTargetTransformController::MakeClone(CloningProcess& process)
{
    auto* clone = static_cast<NiMultiTargetTransformController*>(CreateObject());
    CopyMemberData(clone, process);
    return clone;
}

// @fnv 0x00a30330
NiObject* __cdecl NiMultiTargetTransformController::CreateObject()
{
    void* storage = NiMemObject::operator new(sizeof(NiMultiTargetTransformController));
    return storage ? new (storage) NiMultiTargetTransformController : nullptr;
}

// @fnv 0x00a30370
// src: XBOX_PDB 0x00a30370
// pdb: NiStreamLoadBinary<unsigned short> | BSFurnitureMarker.obj | debug, call graph, medium
// pdb params: kStream, value
void __cdecl NiStreamLoadBinary_unsigned_short(NiStream* stream, const void* data)
{
    NiBinaryStream* binary = *reinterpret_cast<NiBinaryStream**>(reinterpret_cast<char*>(stream) + 0x24c);
    NiBinaryStream::ReadFunction transfer = reinterpret_cast<NiBinaryStream::ReadFunction*>(binary)[2];
    *reinterpret_cast<unsigned int*>(&stream) = 2;
    reinterpret_cast<unsigned int*>(binary)[1] += transfer(binary, const_cast<void*>(data), 2, reinterpret_cast<unsigned int*>(&stream), 1);
}

// @fnv 0x00a303a0
// src: XBOX_PDB 0x00a303a0
// pdb: NiStreamSaveBinary<unsigned short> | BSFurnitureMarker.obj | debug, call graph, medium
// pdb params: kStream, value
void __cdecl NiStreamSaveBinary_unsigned_short(NiStream* stream, const void* data)
{
    NiBinaryStream* binary = *reinterpret_cast<NiBinaryStream**>(reinterpret_cast<char*>(stream) + 0x250);
    NiBinaryStream::WriteFunction transfer = reinterpret_cast<NiBinaryStream::WriteFunction*>(binary)[3];
    *reinterpret_cast<unsigned int*>(&stream) = 2;
    reinterpret_cast<unsigned int*>(binary)[1] += transfer(binary, data, 2, reinterpret_cast<unsigned int*>(&stream), 1);
}

typedef char _sizecheck_NiUpdateData[sizeof(NiUpdateData) == 12 ? 1 : -1];

// @fnv 0x00a2fbe0
void NiMultiTargetTransformController::Update(NiUpdateData& update)
{
    if (!(m_uiObjectFlags & 8))
        return;
    NiQuatTransform value;
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
    {
        auto* target = m_ppTargetObjects[i];
        if (!target || !(target->m_uFlags & 2))
            continue;
        if (!m_pkBlendInterpolators[i].UpdateTransform(update.fTime, target, value))
            continue;

        // The target can change during dispatch. The PC reloads it from the array.
        value.ApplyTo(m_ppTargetObjects[i]->m_kLocal);
    }
}

// @fnv 0x00a2fae0
bool NiMultiTargetTransformController::IsEqual(NiObject* object) const
{
    if (!NiInterpController::IsEqual(object))
        return false;
    auto* other = static_cast<NiMultiTargetTransformController*>(object);
    if (other->m_usNumInterps != m_usNumInterps)
        return false;
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
    {
        auto* left = m_ppTargetObjects[i];
        const NiObject* right = other->m_ppTargetObjects[i];
        if ((left == nullptr) != (right == nullptr))
            return false;
        // The PC dispatches slot 23 on the other target, passing this target.
        if (right && !right->IsEqual(left))
            return false;
    }
    return true;
}

// @fnv 0x00a2fde0
void NiMultiTargetTransformController::AdvanceControllerTime()
{
    if (m_uiObjectFlags & MANAGERCONTROLLED_MASK)
        return;
    m_fLoKeyTime = FLT_MAX;
    m_fHiKeyTime = -FLT_MAX;
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
    {
        float start = FLT_MAX, end = -FLT_MAX;
        m_pkBlendInterpolators[i].GetInterpolatorTimeRange(start, end);
        if (start < m_fLoKeyTime)
            m_fLoKeyTime = start;
        if (end > m_fHiKeyTime)
            m_fHiKeyTime = end;
    }
    if (m_fLoKeyTime == FLT_MAX && m_fHiKeyTime == -FLT_MAX)
        NiInterpController::AdvanceControllerTime();
}

// @fnv 0x00a30440
void NiMultiTargetTransformController::SaveBinary(NiStream& stream)
{
    NiInterpController::SaveBinary(stream);
    NiTrackStream::Write(stream, m_usNumInterps);
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
        stream.SaveLinkID(m_ppTargetObjects[i]);
}

// @fnv 0x00a304b0
void NiMultiTargetTransformController::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiInterpController::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiControllerTypes::MultiTargetTransform.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d490("m_usNumInterps", m_usNumInterps));
}

// @fnv 0x00a2fd60
unsigned short NiMultiTargetTransformController::GetTargetIndex(const char* name) const
{
    if (name)
        for (unsigned short i = 0; i < m_usNumInterps; ++i)
            if (m_ppTargetObjects[i] && strcmp(m_ppTargetObjects[i]->m_kName.m_kHandle, name) == 0)
                return i;
    return NiInterpController::INVALID_INDEX;
}

// @fnv 0x00a2fa20
unsigned short NiMultiTargetTransformController::GetTargetCount() const
{
    return m_usNumInterps;
}

// @fnv 0x00a303d0
void NiMultiTargetTransformController::LoadBinary(NiStream& stream)
{
    NiInterpController::LoadBinary(stream);
    NiTrackStream::Read(stream, m_usNumInterps);
    AllocateStorage(m_usNumInterps);
    for (unsigned short i = 0; i < m_usNumInterps; ++i)
        m_ppTargetObjects[i] = static_cast<NiAVObject*>(stream.DeserializeObject());
}

// @fnv 0x00a2fb70
NiMultiTargetTransformController::~NiMultiTargetTransformController()
{
    delete[] m_pkBlendInterpolators;
    _NiFree_00aa10f0(m_ppTargetObjects); // The table is owned; the nodes are borrowed.
}
