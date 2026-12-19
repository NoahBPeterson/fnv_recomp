#pragma once

// Lighting30Shader::PresetStages (PC 00c072c0) writes one pair of
// constant enable masks per render pass. The two ranges are adjacent.
namespace Lighting30 {
constexpr unsigned int PassCount = 112;
}

extern unsigned int DAT_01200868[Lighting30::PassCount]; // pixel
extern unsigned int DAT_01200a28[Lighting30::PassCount]; // vertex
