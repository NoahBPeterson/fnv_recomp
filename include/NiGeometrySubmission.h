#pragma once

class NiGeometryGroup;
class NiGeometryData;
class NiSkinInstance;

// PC 0xe88dc0 uses six stack arguments (ret 0x18), not the manager in ECX.
bool __stdcall ProcessCollector(NiGeometryGroup* group, NiGeometryData* data,
                                NiSkinInstance* skin, bool hardwareSkinning,
                                unsigned int, unsigned int);
