// Native ownership for the 54 shared fixed strings (004b7920 / 004b8cf0).
#include "NiFixedString.h"

#define FNV_FIXED_STRING(id, text) NiFixedString* id = nullptr;
#include "fnv_fixed_strings.inl"
#undef FNV_FIXED_STRING

namespace FnvFixedStrings {
struct Binding { NiFixedString** slot; const char* text; };
static constexpr Binding names[] = {
#define FNV_FIXED_STRING(id, text) {&id, text},
#include "fnv_fixed_strings.inl"
#undef FNV_FIXED_STRING
};
static_assert(sizeof(names) / sizeof(*names) == 54, "incomplete fixed string table");
}

void __cdecl FreeNiNodeBlocks()
{
    // Retail skips the two spine allocations. No other owner releases
    // them; include both in the same shutdown and partial-init cleanup.
    for (const auto& name : FnvFixedStrings::names) {
        auto* old = *name.slot;
        *name.slot = nullptr;
        delete old;
    }
}

void BipedNodeNames::FixedStrings_InitSDM()
{
    try {
        for (const auto& name : FnvFixedStrings::names)
            if (!*name.slot)
                *name.slot = new NiFixedString(name.text);
    } catch (...) {
        FreeNiNodeBlocks();
        throw;
    }
}
