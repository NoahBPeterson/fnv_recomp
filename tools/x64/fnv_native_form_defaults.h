#pragma once

#include "ImageSpaceModifierParameterData.h"
#include <algorithm>

namespace FnvStartup {
// 0052b780. The last element in the first group, final four color terms
// and shader data are not written by this method.
inline void InitImageSpace(ImageSpaceModifierParameterData& data)
{
    static_assert(sizeof(data) == 0x98, "Image-space values are fixed-width");
    constexpr float first[] = {.5f, 7.f, 1.f, 1.f, 1.f, 1.f, 2.25f, .225f, 1.f, 0.f, 0.f, 1.5f, 1.5f, 1.f};
    constexpr float second[] = {.03f, .7f, .2f};
    constexpr float third[] = {.5f, .5f, .02f};
    constexpr float fourth[] = {.21f, .5f, .78f, 2.5f};
    constexpr float color[] = {1.f, .5f, 1.f, 1.f, 1.f, 1.f, 1.f, 0.f};
    std::copy_n(first, 14, data.m_afFirstParameterSet);
    std::copy_n(second, 3, data.m_afSecondParameterSet);
    std::copy_n(third, 3, data.m_afThirdParameterSet);
    std::copy_n(fourth, 4, data.m_afFourthParameterSet);
    std::copy_n(color, 8, data.m_afColorAndAlphaParameters);
}
}
