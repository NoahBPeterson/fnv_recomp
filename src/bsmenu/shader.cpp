// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../include/NiFixedString.h"

void NiFixedString::AssignInternedString(const NiFixedString& text)
{
    GlobalStringHandle incoming = text.m_kHandle;
    if (m_kHandle == incoming)
        return;

    NiGlobalStringTable::IncRefCount(incoming);
    NiGlobalStringTable::DecRefCount(m_kHandle);
    m_kHandle = incoming;
}

// The two staging callers still use the pointer-returning PC entry point.
struct FUN_0043ba10_shell
{
    NiFixedString value;
    FUN_0043ba10_shell* AssignInternedString(FUN_0043ba10_shell* other);
};
// @fnv 0x0043ba10
// src: GUESS 0x0043ba10 (confidence: high)
// pdb: NiFixedString::operator= | ModelLoader.obj | debug, object-file gap fill, medium
// pdb params: kString
// pdb locals: kHandle
FUN_0043ba10_shell* FUN_0043ba10_shell::AssignInternedString(FUN_0043ba10_shell* other)
{
    value.AssignInternedString(other->value);
    return this;
}
