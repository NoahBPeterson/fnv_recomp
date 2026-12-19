"""Replace the PC system-SDM and serialized-I/O views with native owners."""

import re

from x64_startup_objects import drop_functions


SYSTEM = 'src/staging/blk_00aa0000_o2.cpp'
SERIAL_IO = 'src/staging/blk_00aa0000_od_ob1_variant.cpp'
SERIAL_CALLERS = 'src/staging/blk_00aa0000_od.cpp'
ANIMATION = 'src/gamebryo2.2/corelibs/nianimation/'
NIMAIN = 'src/gamebryo2.2/corelibs/nimain/'
NISYSTEM = 'src/gamebryo2.2/corelibs/nisystem/'
REGISTRATION_HEADER = '#include "fnv_native_sdm.h"\n'
SDM_REGISTRATION = r'(?m)^void __cdecl NiStaticDataManager_(?:AddLibrary|SetRootLibrary)\(void\*, void\*\);\n'
SDM_GLOBALS = r'(?m)^GlobalObject_00(?:a2e180|c1ad50|e99300|e91e30|a8a5f0)\s+\w+\s*;\n'
UNITS = {
    SYSTEM, SERIAL_IO, SERIAL_CALLERS,
    'src/bscore/oei_io_thread.cpp',
    'src/bscore/console/bssemaphore_console_h_unit.cpp',
    'src/fallout/misc/main.cpp',
    'src/generated/global_object_initializers.cpp',
    'src/staging/blk_00860000_od.cpp',
    'src/staging/blk_008c0000_od.cpp',
    'src/staging/blk_00c60000_od_ob1_variant.cpp',
    'src/staging/blk_00c40000_od_ob1_variant_rtm_variant.cpp',
    ANIMATION + 'nibonelodcontroller_od_variant_ob1_variant.cpp',
    NISYSTEM + 'nifile.cpp', NISYSTEM + 'nimemorydefines.cpp',
    NISYSTEM + 'nimemobject_o2_variant_iso_variant.cpp',
    NIMAIN + 'nigpuprogramcache.cpp', NIMAIN + 'nigpuprogramcache_rtm_variant.cpp',
}


def uses_native_sdm(root, path):
    if path in UNITS:
        return True
    if not path.endswith('.cpp'):
        return False
    source = (root / path).read_text(encoding='latin1')
    return bool(re.search(SDM_REGISTRATION, source) or 'bsmultitargettreadtransfcontroller_decls.h' in source
                or 'NiStandardAllocator.h' in source or 'NiAllocator.h' in source)


def port_sdm(source, path):
    if path == 'include/NiAllocator.h':
        return '#pragma once\n#include "fnv_native_ni_allocator.h"\n'
    if path == 'include/NiStandardAllocator.h':
        return re.sub(r'static void\* __cdecl operator new\((?:unsigned int|size_t)\);',
                      'static void* operator new(size_t);\n    static void operator delete(void*) noexcept;', source)
    if path == 'src/fallout/misc/main.cpp':
        return (REGISTRATION_HEADER + source.replace('                NiStaticDataManager_Init(0);',
            '                FnvSdm::RegisterGameLibraries();\n                NiStaticDataManager_Init(nullptr);'))
    if path.startswith('src/generated/global_object_initializers'):
        source = re.sub(SDM_GLOBALS, '', source)
    if path in (NIMAIN + 'nigpuprogramcache.cpp', NIMAIN + 'nigpuprogramcache_rtm_variant.cpp'):
        return drop_functions(source, r'(?m)^void\* __cdecl NiStandardAllocator::operator new\([^;{}]*\)\s*\{')
    if path == NISYSTEM + 'nimemorydefines.cpp':
        # Typed wrappers now route directly; these old unused inline casts
        # still referenced the x86 Realloc integer-parameter invented ABI.
        start = source.index('struct MemoryAllocationManager\n')
        end = source.index('void* InlRealloc(', start)
        return source[:start] + source[end:]
    if path == SYSTEM:
        signatures = (
            r'void NiSystemDesc_ShutdownSystemDesc\(\)',
            r'extern "C" void __cdecl NiStaticDataManager_SetRootLibrary\(int aiFirst, int aiSecond\)',
            r'void __cdecl NiSystemSDM_Init\(\)',
            r'extern "C" void __cdecl NiMemManager__SDMInit\(\)',
            r'void __cdecl NiStaticDataManager_AddLibrary\(FUN_00aa2080_callback pfnInit, int pfnShutdown\)',
            r'void __cdecl NiStaticDataManager_Shutdown\(\)',
            r'void __cdecl NiSystemSDM_Shutdown\(\)',
            r'void __cdecl NiStaticDataManager_Init\(void\* pkOptions\)',
            r'void __cdecl NiSystemDesc_InitSystemDesc\(\)',
        )
        for signature in signatures:
            source = drop_functions(source, r'(?m)^' + signature + r'\s*\{')
        return source + '\n#include "fnv_native_sdm_libraries.inl"\n'
    if path == SERIAL_IO:
        source = drop_functions(source, r'(?m)^void (?:__cdecl )?OEI_IO_(?:initialize|terminate)\(\)\s*\{')
        return source
    if path == SERIAL_CALLERS:
        return drop_functions(source, r'(?m)^void __cdecl (?:CompleteJob\(JobA\* job\)|SetBlockValue\(int aiValue\))\s*\{')
    if path == 'src/bscore/oei_io_thread.cpp':
        source = drop_functions(source, r'(?m)^unsigned int OEI::IO::IO_Thread::ThreadProc\(\)\s*\{')
        return drop_functions(source, r'(?m)^__forceinline void CountingSemaphore::(?:Signal|Wait)\(\)\s*\{')
    if path == 'src/bscore/console/bssemaphore_console_h_unit.cpp':
        return source.replace('#include "bssemaphore_console.inl"', '')
    if path == 'src/staging/blk_008c0000_od.cpp':
        return drop_functions(source, r'(?m)^CountingSemaphore::CountingSemaphore\(\)\s*\{')
    if path == NISYSTEM + 'nifile.cpp':
        # 0x00aa85c0 is fseek(FILE*, long, int), not an access or filename call.
        # Remaining address-named callers resolve to the typed serialized seek.
        return drop_functions(source, r'(?m)^unsigned int NiFile::RequestFileAccess\([^;{}]*\)\s*\{')
    if path == 'src/staging/blk_00860000_od.cpp':
        # Original RegisterMemoryManager ran before WinMain. The native heap
        # is already installed there; no VC9 _Immortalize object is needed.
        signature = 'void FUN_00866690_Class::InitializeGlobal()'
        pos = source.index(signature)
        source = drop_functions(source, r'(?m)^void FUN_00866690_Class::InitializeGlobal\(\)\s*\{')
        return '#include "MemoryManagerGlobals.h"\n' + source[:pos] + signature + '''
{
    g_memoryManager.Initialize();
}

''' + source[pos:]
    if path == ANIMATION + 'bsmultitargettreadtransfcontroller_decls.h':
        source = re.sub(SDM_REGISTRATION, '', source)
        source = source.replace('extern char DAT_00a2d8a0;\nextern char DAT_00a2de70;',
                                'void NiAnimationSDM_Init();\nvoid ShutdownAnimationClasses();')
        return REGISTRATION_HEADER + source
    if path == ANIMATION + 'bsmultitargettreadtransfcontroller.cpp':
        return drop_functions(source, r'(?m)^GlobalObject_00a2e180::GlobalObject_00a2e180\(\)\s*\{')

    # Registration is now replayed explicitly at PC WinMain rather than
    # depending on the linker order of translated CRT initializer groups.
    registration = {
        'src/generated/global_object_initializers_o2_variant.cpp':
            r'void\* FUN_00c1ad50_class::NiParticleSDM_NiParticleSDM\(\)',
        'src/gamebryo2.2/corelibs/nicollision/nipick.cpp':
            r'void\* __thiscall FUN_00e99300_shell::NiCollisionSDM_NiCollisionSDM\(\)',
        'src/staging/blk_00a80000_o2.cpp': r'void\* FUN_00a8a5f0_class::UpdateState_00a8a5f0\(\)',
        'src/staging/blk_00e80000_o2.cpp': r'void\* FUN_00e91e30_This::UpdateState_00e91e30\(\)',
    }.get(path)
    if registration:
        source = drop_functions(source, r'(?m)^' + registration + r'\s*\{')

    uses_bridge = bool(re.search(SDM_REGISTRATION, source))
    if uses_bridge:
        source = re.sub(SDM_REGISTRATION, '', source)
        source = re.sub(r'(NiStaticDataManager_(?:SetRootLibrary|AddLibrary)\()\(void\*\)&?(\w+), \(void\*\)&?(\w+)\);',
                        r'\1\2, \3);', source)
    if path == ANIMATION + 'nibonelodcontroller_od_variant_ob1_variant.cpp':
        uses_bridge = True
        source = '#include "NiAllocator.h"\n' + source.replace('DAT_011f6080->allocator->Allocate(requested, alignment,',
                                                                 'FnvSdm::Allocator().vfn_04(requested, alignment,')
    if path == 'src/staging/blk_00c60000_od_ob1_variant.cpp':
        uses_bridge = True
        source = source.replace('fnv_00c63c30::DAT_011f6080->allocator->vfn_04(', 'FnvSdm::Allocator().vfn_04(')
    if path == 'src/staging/blk_00c40000_od_ob1_variant_rtm_variant.cpp':
        uses_bridge = True
        source = source.replace('(*static_cast<NiAllocator**>(DAT_011f6080))->vfn_04(', 'FnvSdm::Allocator().vfn_04(')
    return REGISTRATION_HEADER + source if uses_bridge else source
