#pragma once
#include "NiObject.h"
#include "NiRTTI.h"

// Both the factory and post-link cleanup compare RTTI by identity.
namespace FnvNif {
inline const NiRTTI kExtra("NiExtraData", &NiObject::ms_RTTI);
inline const NiRTTI kVertWeights("NiVertWeightsExtraData", &kExtra); // PC 011f5b78
}
