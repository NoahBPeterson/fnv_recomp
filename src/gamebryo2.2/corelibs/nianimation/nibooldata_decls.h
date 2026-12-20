#pragma once

#include "NiBoolData.h"
#include "NiBoolDataPointer.inl"
#include "NiTrackStream.h"
#include "NiViewerStrings.h"
#include "NiRTTI.h"
#include "fnv_animation_keys.h"

namespace NiBoolTrack
{
    constexpr unsigned Start = NiAnimationKey::BOOLKEY * FnvKeys::Modes;
    static_assert(Start == 30 && NiAnimationKey::NUMKEYTYPES == FnvKeys::Modes, "Boolean key row");
    template<class Fn>
    inline Fn Op(FnvKeys::Operation op, NiAnimationKey::KeyType type)
    {
        return FnvKeys::View<Fn>{op, Start}[type];
    }
}
