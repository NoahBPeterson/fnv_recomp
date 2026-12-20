#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiSceneTypes.h"
#include <float.h>
#include <string.h>
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiControllerTypes.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/BSFadeNode.h"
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
#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiTStringPointerMap.h"

inline void* operator new(size_t, void* pointer) throw()
{
    return pointer;
}

// These value temporaries are uninitialized in the original functions.
inline NiQuaternion::NiQuaternion() {}
inline NiQuatTransform::NiQuatTransform() {}
inline NiQuaternion& NiQuaternion::operator=(const NiQuaternion& value)
{
    memcpy(this, &value, sizeof(value));
    return *this;
}

inline bool ControllerActive(const NiTimeController* self)
{
    return (self->m_uiObjectFlags >> 3) & 1;
}
inline bool NiTimeController::GetManagerControlled() const
{
    return (m_uiObjectFlags >> 5) & 1;
}

inline bool TargetSelectiveUpdate(const NiAVObject* target)
{
    return (target->m_uFlags >> 1) & 1;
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
    *reinterpret_cast<NiQuaternion*>(&transform.m_kRotate) = rotate;
    transform.m_fScale = source->m_kLocal.m_fScale;
    return (NiInterpolator*)::new (NiMemObject::operator new(sizeof(NiTransformInterpolator))) NiTransformInterpolator(transform);
}

// @fnv 0x00a2fd40
const char* NiMultiTargetTransformController::GetTargetName(unsigned short index) const
{
    return m_ppTargetObjects[index]->m_kName.m_kHandle;
}

void __fastcall DestroyInterpolatorArray(void* pThis);
void __cdecl FUN_00aa1460(void* ptr, unsigned int size);
void __cdecl NiMemObject_ReleaseStorage_00aa1490(void* ptr, unsigned int size);

// @fnv 0x00a2ff70
// pdb: NiBlendTransformInterpolator::`vector deleting destructor' | NiMultiTargetTransformController.obj | retail, object-file gap fill, high
void* __fastcall FUN_00a2ff70(char* pThis, int, unsigned int flags)
{
    if (flags & 2)
    {
        int count = *(int*)(pThis - 4);
        char* base = pThis - 4;
        char* cur = pThis + count * 0x30;
        while (--count >= 0)
        {
            cur -= 0x30;
            DestroyInterpolatorArray(cur);
        }
        if (flags & 1)
        {
            NiMemObject_ReleaseStorage_00aa1490(base, 0x30);
        }
        return base;
    }
    DestroyInterpolatorArray(pThis);
    if (flags & 1)
    {
        FUN_00aa1460(pThis, 0x30);
    }
    return pThis;
}

struct CloningProcess
{
    void __dflt_ctor_closure();
    void* __vecDelDtor(unsigned int);
    void* m_pCloneMap;
    void* m_pProcessMap;
    int m_eCloneCopyMode;
    char m_bExactType;
    char _pad_d[3];
};
typedef char _sizecheck_NiCloningProcess[sizeof(CloningProcess) == 16 ? 1 : -1];

void __fastcall CopyBlendMemberData(NiBlendTransformInterpolator*, int, NiBlendTransformInterpolator*, CloningProcess*);

// @fnv 0x00a30070
// src: XBOX_RETAIL_PDB 0x00a30070
// pdb: NiMultiTargetTransformController::CopyMembers | NiMultiTargetTransformController.obj | retail, object-file gap fill, high
// pdb params: pkDest, kCloning
// pdb locals: us
void __fastcall NiMultiTargetTransformController_CopyMembers(NiMultiTargetTransformController* self, int, NiMultiTargetTransformController* pkDest, CloningProcess* kCloning)
{
    self->NiInterpController::CopyMemberData(pkDest, *kCloning);
    pkDest->AllocateStorage(self->m_usNumInterps);
    for (unsigned short us = 0; us < self->m_usNumInterps; ++us)
    {
        reinterpret_cast<void (__thiscall*)(NiBlendTransformInterpolator*, NiBlendTransformInterpolator*, CloningProcess*)>(&CopyBlendMemberData)(
            &self->m_pkBlendInterpolators[us], &pkDest->m_pkBlendInterpolators[us], kCloning);
    }
}

class ShaderBufferRecord;


// Calls the base ProcessClone, then clones each target transform interpolator and remaps its target object through the cloning process's pointer map.
// @fnv 0x00a300d0
// src: XBOX_PDB 0x00a300d0
// pdb: NiMultiTargetTransformController::ProcessClone | NiMultiTargetTransformController.obj | retail, upstream name already matches, high
// pdb params: kCloning
// pdb locals: bCloned, pkClone, pkDest, us
void __fastcall NiMultiTargetTransformController_ProcessClone(NiMultiTargetTransformController* self, int, CloningProcess* kCloning)
{
    self->NiTimeController::ProcessClone(*kCloning);

    ShaderBufferRecord* pkClone = 0;
    ((NiTStringPointerMap<ShaderBufferRecord*>*)kCloning->m_pCloneMap)->GetAt((const char*)self, pkClone);
    NiMultiTargetTransformController* pkDest = (NiMultiTargetTransformController*)pkClone;

    unsigned short m_usPassCountLocal = self->m_usNumInterps;
    for (unsigned short us = 0; us < m_usPassCountLocal; us++)
    {
        self->m_pkBlendInterpolators[us].ProcessClone(*kCloning);
        if (self->m_ppTargetObjects[us] != 0)
        {
            bool bFound = ((NiTStringPointerMap<ShaderBufferRecord*>*)kCloning->m_pCloneMap)
                              ->GetAt((const char*)self->m_ppTargetObjects[us], pkClone);
            pkDest->m_ppTargetObjects[us] = bFound ? (NiAVObject*)pkClone : 0;
        }
        m_usPassCountLocal = self->m_usNumInterps;
    }
}

void __fastcall DestroyMultiTargetController(NiMultiTargetTransformController* self) throw();

// Destroys the controller and optionally frees its storage.
// @fnv 0x00a30280
void* __fastcall FUN_00a30280(void* pThis, int, unsigned int flags)
{
    DestroyMultiTargetController(static_cast<NiMultiTargetTransformController*>(pThis));
    if (flags & 1)
    {
        FUN_00aa1460(pThis, 0x40);
    }
    return pThis;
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
bool __fastcall IsTargetOfType(NiTimeController* self)
{
    return self->m_pkTarget && self->m_pkTarget->IsKindOfType(&FnvStartup::NiAVObjectRTTI);
}

// The shared controller has no default-construction entry point. Keep its
// original construction sequence here without duplicating its class layout.
extern void* const g_multiTargetTransformControllerVtable[];
void* __fastcall ConstructInterpController(void*) throw();
inline NiMultiTargetTransformController* ConstructMultiTargetController(void* memory) throw()
{
    NiMultiTargetTransformController* self = static_cast<NiMultiTargetTransformController*>(memory);
    ConstructInterpController(self);
    *reinterpret_cast<void* const**>(self) = g_multiTargetTransformControllerVtable;
    self->m_pkBlendInterpolators = 0;
    self->m_ppTargetObjects = 0;
    self->m_usNumInterps = 0;
    return self;
}

// @fnv 0x00a302d0
NiObject* __fastcall CloneMultiTargetController(NiMultiTargetTransformController* self, int, CloningProcess* process)
{
    void* memory = BSFadeNode::operator new(sizeof(NiMultiTargetTransformController));
    NiMultiTargetTransformController* clone = memory ? ConstructMultiTargetController(memory) : 0;
    reinterpret_cast<void (__thiscall*)(NiMultiTargetTransformController*, NiMultiTargetTransformController*, CloningProcess*)>(&NiMultiTargetTransformController_CopyMembers)(self, clone, process);
    return clone;
}

// @fnv 0x00a30330
NiMultiTargetTransformController* __cdecl CreateCtl()
{
    void* memory = BSFadeNode::operator new(sizeof(NiMultiTargetTransformController));
    return memory ? ConstructMultiTargetController(memory) : 0;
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

extern "C" double __cdecl fabs(double);

extern NiPoint3 DAT_011a8400;
extern NiQuaternion DAT_011f3704;
extern float DAT_01096b8c;

// If active, iterates targets with selective update, blends each via Update, and applies non-sentinel translate, rotate and scale values.
// @fnv 0x00a2fbe0
// pdb: CombatGroup::UpdateTargets | CombatGroup.obj | retail, upstream name already matches, high
// pdb locals: itargetCount, plastRemoved, flastRemovedLastDetectedTimeStamp, i, pcombatTarget, pclosestMember
void __fastcall UpdateTargets(NiMultiTargetTransformController* self, int, NiUpdateData* UpdateData)
{
    if (ControllerActive(self))
    {
        NiQuatTransform kTransform;
        memcpy(&kTransform.m_kTranslate, &DAT_011a8400, sizeof(NiPoint3));
        memcpy(&kTransform.m_kRotate, &DAT_011f3704, sizeof(NiQuaternion));
        kTransform.m_fScale = DAT_01096b8c;
        for (int us = 0; us < self->m_usNumInterps; us++)
        {
            if (self->m_ppTargetObjects[us] &&
                TargetSelectiveUpdate(self->m_ppTargetObjects[us]))
            {
                if (self->m_pkBlendInterpolators[us].UpdateTransform(
                        UpdateData->fTime, (NiAVObject*)self->m_ppTargetObjects[us], kTransform))
                {
                    if (kTransform.m_kTranslate != -3.4028234663852886e+38)
                        memcpy(&self->m_ppTargetObjects[us]->m_kLocal.m_Translate, &kTransform.m_kTranslate, sizeof(NiPoint3));
                    if (kTransform.qy != -3.4028234663852886e+38)
                        reinterpret_cast<NiQuaternion*>(&kTransform.m_kRotate)->ToRotationMatrix(self->m_ppTargetObjects[us]->m_kLocal.m_Rotate);
                    if (kTransform.m_fScale != -3.4028234663852886e+38)
                        self->m_ppTargetObjects[us]->m_kLocal.m_fScale = (float)fabs(kTransform.m_fScale);
                }
            }
        }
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

extern MemoryManager g_memoryManager;
void NiFree(void*);
void __fastcall DestroyControllerBase(NiTimeController*) throw();
// @fnv 0x00a2fb70
void __fastcall DestroyMultiTargetController(NiMultiTargetTransformController* self) throw()
{
    *reinterpret_cast<void* const**>(self) = g_multiTargetTransformControllerVtable;
    delete[] self->m_pkBlendInterpolators;
    NiFree(self->m_ppTargetObjects);
    DestroyControllerBase(self);
}
