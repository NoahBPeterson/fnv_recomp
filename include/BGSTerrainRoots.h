#pragma once

#include "NiPointer.h"

class NiNode;

// PC F8BA00-F8BA40: shared nodes, distinct from each manager's
// spLODRoot and spLODWaterRoot. Cleared together at 0086BEB0.
extern NiPointer<NiNode> g_011d86bc; // tree
extern NiPointer<NiNode> g_011d86a8; // land
extern NiPointer<NiNode> g_011d8690; // objects
