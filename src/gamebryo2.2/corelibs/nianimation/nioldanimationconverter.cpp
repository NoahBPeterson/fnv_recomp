
// Legacy .nif conversion. Each transform channel is transferred, never copied
// or freed by the old owner during conversion.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiOldAnimationConverter.h"
#include "NiControllerTypes.h"
#include "NiLookAtController.h"
#include "NiLookAtInterpolator.h"
#include "NiTransformData.h"
#include "NiTransformInterpolator.h"
#include "NiTransformController.h"
#include "../../../../include/NiFloatInterpolator.h"
#include "NiPoint3Interpolator.h"
#include "NiPosData.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "NiRefObject_inline.h"


// @fnv 0x00a42460
void NiPoint3Interpolator::SetKeys(PositionKeyInterpolator* keys, unsigned count, NiAnimationKey::KeyType type)
{
    if (count)
    {
        if (!m_spPosData.m_pObject)
            m_spPosData = new NiPosData;
        m_spPosData->SetKeys(keys, count, type);
        m_uiLastKeyIndex = 0;
    }
    else if (m_spPosData.m_pObject)
        m_spPosData->SetKeys(nullptr, 0, NiAnimationKey::NOINTERP);
}

// @fnv 0x00a424e0
void __cdecl CopyControllerSettings(const NiTimeController* source, NiTimeController* dest)
{
    using T = NiTimeController;
    auto& flags = dest->m_uiObjectFlags;
    // Setting the animation type first also sets Active. Read source Active again
    // at the end, as the PC routine does even when source and destination alias.
    const unsigned animation = source->m_uiObjectFlags & T::ANIMTYPE_MASK;
    flags = (flags & ~(T::ANIMTYPE_MASK | T::ACTIVE_MASK)) |
            animation | (animation ? 0 : T::ACTIVE_MASK);
    const unsigned playback = T::CYCLETYPE_MASK | T::DIRECTION_MASK;
    flags = (flags & ~playback) | (source->m_uiObjectFlags & playback);
    dest->m_fFrequency = source->m_fFrequency;
    dest->m_fLoKeyTime = source->m_fLoKeyTime;
    dest->m_fHiKeyTime = source->m_fHiKeyTime;
    flags = (flags & ~T::ACTIVE_MASK) | (source->m_uiObjectFlags & T::ACTIVE_MASK);
}

// @fnv 0x00a42570
void __cdecl NiOldAnimationConverter_ConvertLookAtController(NiLookAtController* old)
{
    auto* target = static_cast<NiAVObject*>(old->m_pkTarget);
    auto* controller = static_cast<NiTransformController*>(target->GetController(&NiControllerTypes::Transform));
    auto* original = controller ? controller->GetInterpolator(0) : nullptr;
    const bool created = !original || !original->IsKindOfType(&NiTransformInterpolator::ms_RTTI);
    if (created)
    {
        controller = new NiTransformController;
        CopyControllerSettings(old, controller);
    }

    auto* look = new NiLookAtInterpolator(0, 0, false);
    look->m_pkLookAt = old->m_pkLookAt;
    look->SetLookAtName(DAT_011f49e0);
    look->m_uFlags = (look->m_uFlags & ~7u) | (old->m_uFlags & 7u);

    auto* previous = controller->GetInterpolator(0);
    if (previous)
    {
        previous->NiRefObject::IncRefCount();
        if (previous->IsKindOfType(&NiTransformInterpolator::ms_RTTI))
        {
            auto* transform = static_cast<NiTransformInterpolator*>(previous);
            auto* data = transform->m_spData.m_pObject;
            unsigned count;
            NiAnimationKey::KeyType type;
            unsigned char stride;
            if (data && data->m_usNumPosKeys)
            {
                auto* translation = new NiPoint3Interpolator;
                auto* keys = transform->GetPosData(count, type, stride);
                translation->SetKeys(keys, count, type);
                data->SetPositionKeyStorage(nullptr, 0, NiAnimationKey::NOINTERP);
                look->SetTranslateInterpolator(translation);
            }
            if (data && data->m_usNumScaleKeys)
            {
                auto* scale = new NiFloatInterpolator(nullptr);
                auto* keys = transform->GetScaleData(count, type, stride);
                scale->SetKeys(keys, count, type);
                data->SetScaleKeyStorage(nullptr, 0, NiAnimationKey::NOINTERP);
                look->SetScaleInterpolator(scale);
            }
        }
    }

    controller->SetInterpolator(look, 0);
    look->Collapse();
    if (created)
        controller->SetTarget(target);
    if (target)
        target->RemoveController(old);
    if (previous)
        previous->NiRefObject::DecRefCount();
}
