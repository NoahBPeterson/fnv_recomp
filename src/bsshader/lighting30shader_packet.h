#pragma once

#include <stddef.h>
#include "../../include/NiPointer.h"
#include "../../include/NiShaderConstantMapEntry.h"

struct Lighting30Packet4
{
    float x, y, z, w;
};
static_assert(sizeof(Lighting30Packet4) == 16, "One float4 shader register");
static_assert(sizeof(void*) != 4 || offsetof(NiShaderConstantMapEntry, m_bEnabled) == 8,
              "PC constant entry enable byte");
static_assert(sizeof(void*) != 4 || offsetof(NiShaderConstantMapEntry, m_uiRegisterCount) == 0x20,
              "PC lightdata register count");
void __cdecl ApplyLighting30Packet(const Lighting30Packet4*, bool);

namespace Lighting30 {
// The cached entries outlive the maps used to register them. The per-pass
// maps select entries using a mask with bit zero reserved.
extern NiPointer<NiShaderConstantMapEntry> vertexEntries[17], pixelEntries[10];
extern bool vertexEnabled[17], pixelEnabled[10];
extern Lighting30Packet4 vertexData[164], pixelData[63];

// The constructor initializes only the first byte of the recovered DWORD.
// Access its byte representation so we never read the uninitialized tail.
inline bool Enabled(const NiShaderConstantMapEntry* entry)
{
    return *reinterpret_cast<const unsigned char*>(&entry->m_bEnabled) != 0;
}

inline void SetEnabled(NiShaderConstantMapEntry* entry, bool enabled)
{
    *reinterpret_cast<unsigned char*>(&entry->m_bEnabled) = static_cast<unsigned char>(enabled);
}

// 'lightdata' starts with one control register, then twenty color/data pairs.
inline Lighting30Packet4& LightColor(unsigned index) { return pixelData[21 + 2 * index]; }
inline Lighting30Packet4& LightPosition(unsigned index) { return pixelData[22 + 2 * index]; }
}  // namespace Lighting30
