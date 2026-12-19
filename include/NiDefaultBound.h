#pragma once
#include "NiBound.h"

// World-bound fallback on PC. The address is the bound itself, not a
// pointer slot. NiMain resets its center and radius during startup.
extern NiBound DAT_011f4288;
