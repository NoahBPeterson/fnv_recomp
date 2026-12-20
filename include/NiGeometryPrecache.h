#pragma once

#include "NiSkinPartition.h"

class NiGeometryData;
class NiSkinInstance;

// 0x00e6fa90 uses three stack arguments and does not read the caller's renderer.
void __stdcall ApplyPacketUpdate(NiGeometryData* data, NiSkinInstance* skin,
                                 NiSkinPartition::Partition* partition);
