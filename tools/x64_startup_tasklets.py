"""Use the same PC tasklet pool in Main, pathfinding and obstacle processing."""

from x64_startup_tasks import replace_region


def port_tasklets(source, path):
    if path == 'src/fallout_shared/pathfinding/pathmanager_ctxr_variant.cpp':
        return '#include "fnv_native_paths.inl"\n'
    if path == 'src/bssystem/console/bsconsoletaskletmanager.cpp':
        return '''#include "fnv_native_tasklets.inl"

// PC 00b00a00 (the matching copy lives in astarsearch.h).
BSWin32TaskletManager& GetTaskletManager() {
    static BSWin32TaskletManager instance(6);
    return instance;
}
'''
    if path == 'src/fallout_shared/pathfinding/astarsearch.h':
        return replace_region(source, '// @fnv 0x00b00a00', '// @fnv 0x006a7e00')
    if path == 'src/bssystem/console/bsconsolefilecache.cpp':
        # The first two functions really are unrelated to the tasklet manager.
        return source[:source.index('extern "C" __declspec(dllimport) void __stdcall EnterCriticalSection')]
    if path == 'src/bssystem/console/bsconsolefilecache_ob1_variant.cpp':
        # Both implementations (00b02010, 00b02460) moved to the pool.
        return '#include "fnv_native_tasklets.h"\n'
    if path == 'src/bssystem/console/bsconsoletaskletgroupdata.cpp':
        # The pool now owns allocation and destruction (00b029c0).
        return '#include "fnv_native_tasklets.h"\n'
    if path == 'src/generated/global_object_initializers_o2_od_variant.cpp':
        source = replace_region(source, 'extern int DAT_010a47b8;', '// @fnv 0x00b00e40',
                                '#include "fnv_native_tasklets.h"\n')
        # The compiler installs the derived callback vtable.
        return source.replace('    *(int**)this = &DAT_010a47b8;', '')
    if path == 'src/bssystem/bstaskletmanager.cpp':
        return '''#include "BSTaskletManagerCallback.h"
// PC 00b00e90. Virtual destruction replaces the raw vtable store.
void* BSTaskletManagerCallback::Destroy(unsigned flags) {
    void* address = this;
    if (flags & 1) delete this;
    else this->~BSTaskletManagerCallback();
    return address;
}
'''
    if path == 'include/BSTaskletManagerCallback.h':
        return source.replace('    BSTaskletManagerCallback* Initialize',
                              '    virtual ~BSTaskletManagerCallback() = default;\n    BSTaskletManagerCallback* Initialize')
    if path == 'src/staging/blk_00b00000_od.cpp':
        # Only the matched views of the pool, jobs, callbacks and groups.
        for first, after in (
            ('extern int DAT_011f8af4;', 'struct FUN_00b130a0'),
            ('struct FUN_00b00cf0_vt', 'struct FUN_00b12b50_class'),
            ('extern int DAT_011f8af0;', 'struct FUN_00b01020'),
            ('// If the low byte of _04', 'extern "C" __declspec(dllimport) int __stdcall FindFirstFileA('),
            ('extern "C" void(__stdcall* fnv_EnterCriticalSection)', 'void FUN_00ec7c56();'),
            ('struct CriticalSectionInit', 'struct B0Elem'),
        ):
            source = replace_region(source, first, after)
        return source[:source.index('struct FUN_00b02920_class')]
    if path == 'src/staging/blk_00b00000_od_ob1_variant.cpp':
        source = replace_region(source, 'extern int DAT_011f8af4;', 'struct FUN_00b130a0')
        source = replace_region(source, 'extern int DAT_011f8af0;', 'struct FUN_00b01020')
        source = replace_region(source, 'struct ThreadBaseE8', 'struct B0E1A0Base')
        return replace_region(source, 'class FUN_00b00bc0_cls', 'namespace fnv_00b0e730 {')
    return source
