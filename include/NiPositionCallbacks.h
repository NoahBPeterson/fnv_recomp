#pragma once

#include "NiNoInterpKeys.h"

// Registered by mode on NiAnimationKey's POSKEY row. The final argument
// points to 3 floats; all slots use the same 4-argument calling convention.
decltype(NiNoInterp::Position) NiLinPosKey_Interpolate;
decltype(NiNoInterp::Position) NiLinPosKey_InterpolateD1;
decltype(NiNoInterp::Position) NiStepPosKey_Interpolate;
decltype(NiNoInterp::Position) NiStepPosKey_InterpolateD1;
decltype(NiNoInterp::Position) NiBezPosKey_Interpolate;
decltype(NiNoInterp::Position) NiBezPosKey_InterpolateD1;
decltype(NiNoInterp::Position) NiBezPosKey_InterpolateD2;
decltype(NiNoInterp::Position) NiTCBPosKey_Interpolate;
decltype(NiNoInterp::Position) NiTCBPosKey_InterpolateD1;
decltype(NiNoInterp::Position) NiTCBPosKey_InterpolateD2;
decltype(NiNoInterp::Curvature) NiBezPosKey_ComputeMaxCurvature;
decltype(NiNoInterp::Curvature) NiTCBPosKey_ComputeMaxCurvature;
