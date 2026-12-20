#pragma once

#include "NiRTTI.h"

// The PC compares these descriptors by address. A name pointer is not
// interchangeable with a descriptor, even when both identify the same class.
namespace NiParticleTypes
{
extern const NiRTTI System;
extern const NiRTTI EmitterController;
extern const NiRTTI MeshSystem;
extern const NiRTTI StripSystem;
extern const NiRTTI UpdateController;
extern const NiRTTI ResetOnLoopController;
extern const NiRTTI ModifierController;
}
