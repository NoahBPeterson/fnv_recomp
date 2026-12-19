#pragma once

#include <cstdint>

namespace FnvStartup {

// On-disk record for the PC BSA versions supported by BSArchiveHeader.
// The runtime directory pointer has no place in this record.
struct BsaRecord {
    std::uint32_t hashLow;
    std::uint32_t hashHigh;
    std::uint32_t countOrSize;
    std::uint32_t offset;
};
static_assert(sizeof(BsaRecord) == 16, "BSA records must not widen on x64");

}
