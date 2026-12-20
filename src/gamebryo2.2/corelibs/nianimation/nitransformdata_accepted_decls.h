#pragma once

#include "../../../../include/NiTransformData.h"
#include "../../../../include/NiTransformKeys.h"
#include <cstddef>

static_assert(NiAnimationKey::NUMKEYTYPES == FnvKeys::Modes, "transform key registry width");
#ifdef _M_IX86
static_assert(sizeof(NiTransformData) == 0x2c);
static_assert(offsetof(NiTransformData, m_eRotationKeyType) == 0x10);
static_assert(offsetof(NiTransformData, m_pkRotationKeys) == 0x20);
static_assert(offsetof(NiTransformData, m_pkPositionKeys) == 0x24);
static_assert(offsetof(NiTransformData, m_pkScaleKeyArray) == 0x28);
#endif
