#pragma once

#include "NiRTTI.h"

// Scene-owned identities: compare addresses, not names. The renderer and
// animation code must use the same descriptors as the controller getters.
namespace NiControllerTypes
{
extern NiRTTI Interp;
extern NiRTTI GeomMorpher;
extern NiRTTI MultiTargetTransform;
extern NiRTTI MultiTargetTread;
extern NiRTTI SingleInterp;
extern NiRTTI Transform;
extern NiRTTI Force;
}
