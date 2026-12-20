// Both legacy NiKeyframeController and NiTransformController use this factory.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiRefObject_inline.h"
#include "../../../../include/NiTransformController.h"
#include "../../../../include/NiTransformData.h"
#include "../../../../include/NiTransformInterpolator.h"
#include "../../../../include/NiStream.h"

// NiInterpolator re-declares the reference-count helpers; they are NiRefObject's inline bodies.
__forceinline void NiInterpolator::IncRefCount()
{
    NiRefObject::IncRefCount();
}
__forceinline void NiInterpolator::DecRefCount()
{
    NiRefObject::DecRefCount();
}

// @fnv 0x00a36810
NiObject* __cdecl NiTransformController::CreateObject()
{
    return new NiTransformController;
}

// @fnv 0x00a360b0
bool NiTransformController::IsEqual(NiObject* other) const
{
    return NiSingleInterpController::IsEqual(other);
}

// @fnv 0x00a361c0
void NiTransformController::LinkObject(NiStream& stream)
{
    NiSingleInterpController::LinkObject(stream);
    if (stream.m_uiNifFileVersion < 0x0a010068)
    {
        // Legacy files queue a data link, not an interpolator. Even an empty
        // data reference is wrapped before Collapse is dispatched.
        auto* data = static_cast<NiTransformData*>(stream.GetLoadedObject());
        m_spInterpolator = new NiTransformInterpolator(data);
        m_spInterpolator.m_pObject->Collapse();
    }
}

// @fnv 0x00a367c0
NiObject* NiTransformController::MakeClone(CloningProcess& process)
{
    auto* clone = new NiTransformController;
    NiSingleInterpController::CopyMemberData(clone, process);
    return clone;
}
