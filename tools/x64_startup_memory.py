"""Bind both Windows targets to the same engine allocator and thread context."""

import re

from x64_startup_objects import drop_functions


MEMBER = (r'(?m)^[ \t]*(?:(?:inline|__forceinline|static|__cdecl|__thiscall)\s+)*'
          r'(?:(?:unsigned int|unsigned|void\s*\*|void|MemoryManager\s*&|IMemoryHeap\s*\*|'
          r'ScrapHeapBuffer\s*\*)\s*)?(?:(?:__thiscall|__cdecl)\s+)?')
MANAGER = (
    MEMBER + r'MemoryManager::(?:~MemoryManager|ThreadScrapHeapMap::~ThreadScrapHeapMap|Instance|'
    r'GetSingleton|Initialize|InitializeStandard|SpecifyMemoryLayout|Allocate|Game_DoHeapAlloc|'
    r'TryAndAllocate|Reallocate|Size|DoSystemAllocation|DoSystemDeallocation|GetHeapForPointer|'
    r'GetHeapForPhysicalPointer|GetGeneralAllocator|Deallocate|DeallocateAlias|_DeallocateAlias|Free)'
    r'\([^;{}]*\)\s*\{'
)
NI_OBJECT = MEMBER + r'NiMemObject::operator\s+(?:new|delete)(?:\[\])?\([^;{},]*(?:,\s*size_t[^;{}]*)?\)\s*\{'
FIXED_STRING = MEMBER + r'NiFixedString::operator\s+(?:new|delete)\([^;{}]*\)\s*\{'
NI_FREE = r'(?m)^inline void NiFree\(void\* p\)\s*\{'
AUTO_CONTEXT = (MEMBER + r'AutoMemContext::(?:~?AutoMemContext|Enter|Leave)\([^;{}]*\)'
                r'(?:\s*:\s*[^;{}]+)?\s*\{')

SPECIAL = {
    'src/bssystemutilities/bsmsgdialogsystemutility.cpp',
    'src/fallout/misc/main.cpp',
    'src/staging/blk_00aa0000_o2.cpp',
    'src/gamebryo2.2/corelibs/nisystem/nimemobject.cpp',
    'src/gamebryo2.2/corelibs/nianimation/nicontrollersequence.cpp',
    'src/gamebryo2.2/corelibs/nisystem/nimemorydefines.cpp',
}
PROVIDER_HEADERS = {
    'memorymanager_memory.h',
    'tallgrassshaderproperty_decls.h',
}
MANAGER_DECL = re.compile(r'(?m)^([ \t]*)extern (?:class )?MemoryManager (?:DAT_011f6238|_g_memoryManager|g_kMemoryManager);')


def uses_native_allocator(root, path):
    if path in SPECIAL or path in CONTEXT_GUARDS:
        return True
    if not path.endswith('.cpp'):
        return False
    source = (root / path).read_text(encoding='latin1')
    return (any(re.search(pattern, source) for pattern in (MANAGER, NI_OBJECT, FIXED_STRING, NI_FREE, AUTO_CONTEXT, MANAGER_DECL))
            or 'AutoMemHelper.h' in source or any(header in source for header in PROVIDER_HEADERS))


def replace_body(source, signature, replacement):
    # Keep this unit's native symbol and the unrelated code around it.
    pattern = rf'(?m)^{signature}\s*\{{'
    match = re.search(pattern, source)
    if not match:
        raise ValueError('expected original allocator provider: ' + signature)
    start = match.start()
    rewritten = drop_functions(source, pattern)
    return rewritten[:start] + replacement + '\n\n' + rewritten[start:]


# Each of these local spellings comes from a call to the same constructor
# at 00404eb0 and destructor at 00404ee0, not a separate allocator.
CONTEXT_GUARDS = {
    'src/fallout/audio/impactmixer.cpp': 'ImpactMemContext',                # 0083758a
    'src/fallout_shared/bgsdecalmanager.cpp': 'DecalMemContext',           # 004a1112
    'src/fallout_shared/tesland_od_variant.cpp': 'LandMemContext',         # 00533460
    'src/fallout_shared/teswater_ob0_noob1_variant.cpp': 'C4E7770AutoMemHelper',
    'src/staging/blk_005e0000_od.cpp': 'C5E0200AutoMemHelper',
    'src/staging/blk_006e0000_od.cpp': 'DTB_MemContext',
}


def port_memory(source, path):
    if path == 'include/AutoMemHelper.h':
        return '#pragma once\n#include "AutoMemContext.h"\nusing AutoMemHelper = AutoMemContext;\n'
    if path in CONTEXT_GUARDS:
        guard = CONTEXT_GUARDS[path]
        source, count = re.subn(r'(?m)^struct ' + guard + r'\s*\{[^{}]*\};',
                                f'using {guard} = ::AutoMemContext;', source)
        if count != 1:
            raise ValueError(f'expected one local memory guard in {path}')
        source = '#include "AutoMemContext.h"\n' + source
    if 'MemoryManager::' in source:
        source = drop_functions(source, MANAGER)
    if 'NiMemObject::' in source:
        source = drop_functions(source, NI_OBJECT)
    if 'NiFixedString::' in source:
        source = drop_functions(source, FIXED_STRING)
    if 'AutoMemContext::' in source:
        source = drop_functions(source, AUTO_CONTEXT)
    if path == 'src/staging/blk_00ec0000_od_ob1_variant.cpp':
        # The TU's NiFree is used for Gamebryo string-map storage, not for
        # Bink-owned memory. Use the same provider as the other Gamebryo TUs.
        source = drop_functions(source, NI_FREE)

    if path == 'src/bssystemutilities/bsmsgdialogsystemutility.cpp':
        return source.replace('MemoryManager g_memoryManager;\n', '')
    if path == 'src/fallout_shared/magic/effectitem.cpp':
        return source.replace('__declspec(thread) int DAT_tls_field = 0x3b;',
                              'extern __declspec(thread) int DAT_tls_field;')
    if path == 'src/fallout/misc/main.cpp':
        return '#include "fnv_native_allocator.h"\n' + source.replace(
            '    return WinMain_0086a850(instance, previous, command_line, show);',
            '    if (!FnvMemory::Initialize()) {\n'
            '        MessageBoxA(nullptr, "Could not initialize the game heaps.", "Memory Error", MB_OK | MB_ICONERROR);\n'
            '        return 1;\n'
            '    }\n'
            '    return WinMain_0086a850(instance, previous, command_line, show);')
    if path == 'src/staging/blk_00aa0000_o2.cpp':
        source = replace_body(source, r'void __cdecl Object_DispatchCommandFour\(int value\)',
                              'void* Object_DispatchCommandFour(unsigned bytes) { return FnvMemory::Allocate(bytes); }')
        # The PC init reads and restores the same TLS context the heap router uses.
        source = source.replace('int oldState = s_tlsData.unk2b4;\n    s_tlsData.unk2b4 = 15;',
                                'const int oldState = FnvMemory::SetContext(15);')
        source = source.replace('s_tlsData.unk2b4 = oldState;', 'FnvMemory::SetContext(oldState);')
        return '#include "fnv_native_allocator.h"\n' + source
    if path == 'src/gamebryo2.2/corelibs/nisystem/nimemobject.cpp':
        return replace_body(source, r'\s*void __cdecl NiMemObject_ReleaseStorage_00aa1490\(void\* apMemory, unsigned int stElementSize\)',
                            'void NiMemObject_ReleaseStorage_00aa1490(void* memory, unsigned) { FnvMemory::Free(memory); }').replace(
                                '#include "nimemobject_decls.h"',
                                '#include "nimemobject_decls.h"\n#include "fnv_native_allocator.h"')
    # The matching units split this pair between NiSystem and NiAnimation.
    # Both native entry points live in fnv_native_allocator.cpp.
    if path == 'src/gamebryo2.2/corelibs/nianimation/nicontrollersequence.cpp':
        return replace_body(source, r'void __cdecl _NiFree_00aa10f0\(void\* pv\)',
                            'void _NiFree_00aa10f0(void*);')
    if path == 'src/gamebryo2.2/corelibs/nisystem/nimemorydefines.cpp':
        entries = (
            (r'void FreeAlignedBlock\(void\* apBlock\)',
             'void FreeAlignedBlock(void* memory) { FnvMemory::Free(memory); }'),
            (r'void FreeAllocatorBlock\(void\* apBlock\)',
             'void FreeAllocatorBlock(void* memory) { FnvMemory::Free(memory); }'),
            (r'void\* _NiMalloc_00aa1070\(unsigned int uiSize\)',
             'void* _NiMalloc_00aa1070(unsigned);'),
            (r'void\* __cdecl NiExternalAlignedMalloc\(unsigned int uiSize, unsigned int uiAlignment\)',
             'void* NiExternalAlignedMalloc(unsigned bytes, unsigned align) { return FnvMemory::Allocate(bytes, align); }'),
            (r'void\* NiExternalAlignedRealloc\(void\* apMemory, unsigned int size, unsigned int alignment\)',
             'void* NiExternalAlignedRealloc(void* p, unsigned bytes, unsigned align) { return FnvMemory::Reallocate(p, bytes, align); }'),
            (r'void\* NiAlignedAlloc_00aa10b0\(unsigned int stSizeInBytes, unsigned int stAlignment\)',
             'void* NiAlignedAlloc_00aa10b0(unsigned bytes, unsigned align) { return FnvMemory::Allocate(bytes, align); }'),
            (r'void\* __cdecl InlRealloc\(void\* pvMem, unsigned int stSizeInBytes\)',
             'void* InlRealloc(void* p, unsigned bytes) { return FnvMemory::Reallocate(p, bytes); }'),
        )
        for signature, replacement in entries:
            source = replace_body(source, signature, replacement)
        return '#include "fnv_native_allocator.h"\n' + source
    return source
