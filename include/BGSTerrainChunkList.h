#pragma once

#include "BSSimpleList.h"

class BGSTerrainChunk;
class BGSDistantObjectBlock;

extern BSSimpleList<BGSDistantObjectBlock*> g_011d8524;
extern int DAT_011d8510;
extern int DAT_011d8514;
class BGSTerrainManager;

// PC F8B850/FD7950: the list owns its links but not the terrain chunks.
extern BSSimpleList<BGSTerrainChunk*> g_011d8624;
extern int DAT_011d85ec;
extern bool DAT_0119f154;
extern BGSTerrainManager* DAT_011d8670;
