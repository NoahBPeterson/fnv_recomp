"""Native NiObject identity and lifetime; retain the x86 recipe unchanged."""

import re


REF_BODY = re.compile(
    r'(?m)^[ \t]*(?:__declspec\(\w+\)\s+)?(?:inline\s+|__forceinline\s+)?'
    r'(?:void\s+)?NiRefObject::(?:~?NiRefObject|DeleteThis|IncRefCount|DecRefCount)\(\)'
    r'(?:[ \t]+(?:throw\(\)|noexcept))?(?:[ \t]*:[^{};]+)?\s*\{')


def drop_definition(source, start):
    depth = 0
    for position in range(start, len(source)):
        if source[position] == '{':
            depth += 1
        elif source[position] == '}':
            depth -= 1
            if not depth:
                return position + 1
    raise ValueError('unclosed native object definition')


def drop_functions(source, pattern):
    for match in reversed(list(re.finditer(pattern, source))):
        start = match.end() - 1
        if source[start] != '{':
            raise ValueError('definition pattern needs to end at its opening brace')
        source = source[:match.start()] + source[drop_definition(source, start):].lstrip('\n')
    return source


def port_objects(source, path):
    # Only replace the precise class-qualified implementations, not arbitrary
    # x86 layout stand-ins or similarly named methods on derived types.
    if 'NiRefObject::' in source:
        source = drop_functions(source, REF_BODY)
    if path == 'src/gamebryo2.2/corelibs/nimain/nirtti.cpp':
        return drop_functions(source, r'(?m)^NiRTTI::NiRTTI\([^;\n]+\)\s*\{') + '\n#include "fnv_native_nirtti.inl"\n'
    if path == 'src/gamebryo2.2/corelibs/niparticle/nimeshparticlesystem.cpp':
        return drop_functions(source, r'(?m)^inline const NiRTTI\* NiObject::QueryRTTI\(\)\s*\{')
    if path == 'src/staging/blk_00a40000_o2.cpp':
        return drop_functions(source, r'(?m)^(?:void|bool|const NiRTTI\*) NiObject::'
                              r'(?:ProcessClone|LoadBinary|RegisterStreamables|QueryRTTI)\([^;\n]*\)\s*\{')
    return source
