// src/bsmenu/shader_o2_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/bsmenu/shader.cpp functions whose prologue its flags cannot
// produce (frameless code in an /Od unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../include/NiShaderFactory.h"
#include "../../include/NiShaderError.h"
#include <stdio.h>
#include <stdarg.h>

// @fnv 0x00aa0020
// pdb: NiShaderFactory::ReportError
int __cdecl NiShaderFactory_ReportError(int error, int recoverable, const char* format, ...)
{
    if (!NiShaderFactory::GetInstance())
        return 0;
    char message[0x800];
    va_list args;
    va_start(args, format);
    vsprintf_s(message, sizeof(message), format, args);
    va_end(args);
    const auto callback = NiShaderFactory::GetInstance()->m_pfnErrorCallback;
    return callback ? static_cast<int>(callback(message, error, recoverable != 0)) : 0;
}
