#pragma once

#include "NiPointer.h"
#include "NiTexturingProperty.h"

namespace TESLandInit {
// PC 011CA000. The last LAND releases this reference; nodes hold their own.
extern NiPointer<NiTexturingProperty> spDefTexProp;
}
