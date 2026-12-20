#pragma once

#include "../../include/ImageSpaceEffect.h"
#include "../../include/ImageSpaceManager.h"
#include "imagespaceshaderparam_types_ImageSpaceShaderParam.h"

// PC effect table: manager +4 holds the array, with its element pointer at +8.
inline ImageSpaceEffect* ImageSpaceManager::GetEffect(int index)
{
    return reinterpret_cast<NiTPrimitiveArray<ImageSpaceEffect*>*>(pEffectList)->m_pBase[index];
}
