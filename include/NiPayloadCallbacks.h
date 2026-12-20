#pragma once

#include "NiNoInterpKeys.h"

// Four floats at key + 4 are either WXYZ or RGBA. The PC folds the
// two STEP functions, but their registry consumers have different types.
decltype(NiNoInterp::Rotation) NiLinRotKey_Interpolate;
decltype(NiNoInterp::Rotation) NiBezRotKey_Interpolate;
decltype(NiNoInterp::Rotation) NiTCBRotKey_Interpolate;
decltype(NiNoInterp::Rotation) NiStepRotKey_Interpolate;
decltype(NiNoInterp::Color) NiLinColorKey_Interpolate;
decltype(NiNoInterp::Color) NiStepColorKey_Interpolate;
