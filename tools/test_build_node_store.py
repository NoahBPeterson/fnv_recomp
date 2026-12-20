#!/usr/bin/env python3
"""Standalone MSVC fixture for the production BuildNodePath retained store."""
import argparse
import re
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
SEARCH = 'src/fallout_shared/pathfinding/navmeshsearch.cpp'
ARRAY = 'src/fallout_shared/extradatalist.cpp'
HANDLE = 'include/fnv_native_obstacles.inl'
SMART = 'src/gamebryo2.2/corelibs/nimain/nismartpointer.h'
OLD, NEW = 'meshes[i] = mesh;', 'meshes.GetAt(i) = mesh;'
ASSIGN = 'NavMeshPtr& NavMeshPtr::operator=(const NavMeshPtr&'
LOOP = '        for (unsigned int i = 0; i < m_pNavMeshInfos->GetSize(); i++)\n'
DECORATION = {
    'x86': '??A?$BSSimpleArray@UNavMeshPtr@@$0EAA@@@QAEAAUNavMeshPtr@@I@Z',
    'x64': '??A?$BSSimpleArray@UNavMeshPtr@@$0EAA@@@QEAAAEAUNavMeshPtr@@I@Z',
}

CPP = r'''
#ifdef NDEBUG
#error This fixture requires active assertions.
#endif
#include <cassert>
#include <cstdio>
#include <intrin.h>
#include <new>
#include "NavMeshPtr.h"
#include "BSSimpleArray.h"
#include "NiPointer.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nirefobject.inl"

struct FirstBase
{
    virtual ~FirstBase() = default;
    unsigned tag = 0x4d455348;
};

// Test only: give the real retained-handle implementation a non-primary
// NiRefObject base, without pulling an unlinked live world into the fixture.
class NavMesh final : public FirstBase, public NiRefObject
{
public:
    static unsigned destroyed;
    ~NavMesh() override { ++destroyed; }
};
unsigned NavMesh::destroyed = 0;

#include "production_owners.inl"

struct MeshInfoFixture
{
    const NavMeshPtr* source;
    bool found;
    bool ResolveNavMesh(NavMeshPtr& transient)
    {
        if (source)
            transient = *source;
        return found;
    }
};
struct CatalogFixture
{
    MeshInfoFixture entries[4];
    unsigned GetSize() const { return 4; }
    MeshInfoFixture* GetAt(int index) { return &entries[index]; }
};

static void CheckStore()
{
    auto* a = new NavMesh;
    auto* b = new NavMesh;
    assert(static_cast<void*>(static_cast<NiRefObject*>(a)) != static_cast<void*>(a));
    NavMeshPtr sourceA, sourceB;
    // Adopt one external reference each; only the stand-in input is synthetic.
    a->IncRefCount();
    b->IncRefCount();
    sourceA.m_pObject = a;
    sourceB.m_pObject = b;
    CatalogFixture catalog{{{&sourceA, true}, {&sourceB, false}, {&sourceB, true}, {nullptr, false}}};
    auto* m_pNavMeshInfos = &catalog;
    {
        BSSimpleArray<NavMeshPtr> meshes(m_pNavMeshInfos->GetSize());
#include "production_store_loop.inl"
        static_assert(sizeof(NavMeshPtr) == sizeof(void*));
        assert(meshes.GetSize() == m_pNavMeshInfos->GetSize());
        auto* base = reinterpret_cast<const unsigned char*>(meshes.pBuffer);
        for (unsigned i = 0; i < meshes.GetSize(); ++i)
            assert(reinterpret_cast<const unsigned char*>(&meshes.GetAt(i)) ==
                   base + i * sizeof(void*));
        assert(meshes.GetAt(0u).GetPtr() == a && meshes.GetAt(2u).GetPtr() == b);
        assert(!meshes.GetAt(1u).GetPtr() && !meshes.GetAt(3u).GetPtr());
        assert(a->GetRefCount() == 2 && b->GetRefCount() == 2);
        // Read the same slot through a second reference. No lifetime change.
        NavMeshPtr& alias = meshes.GetAt(0u);
        meshes.GetAt(0u) = alias;
        assert(a->GetRefCount() == 2);
    }
    assert(a->GetRefCount() == 1 && b->GetRefCount() == 1);
    assert(NavMesh::destroyed == 0);
}

int main()
{
    assert(FnvMemory::Initialize());
    CheckStore();
    assert(NavMesh::destroyed == 2 && NiRefObject::ms_lObjectCount == 0);
    std::printf("PASS BuildNodePath store: pointer bytes=%zu; successful/failed resolution, indexed lvalue, retained and released handles.\n", sizeof(void*));
}
'''

def read(path):
    return path.read_text(encoding='latin1')


def between(s, start, stop):
    assert s.count(start) == 1, start
    i = s.index(start)
    return s[i:s.index(stop, i)]


def extract_loop(s):
    section = between(s, 'bool NavMeshSearch::BuildNodePath(', '// @fnv 0x006a79c0')
    start = section.index(LOOP)
    end = section.index('\n        }', start) + len('\n        }')
    return section[start:end] + '\n'


def run_logged(cmd, out, env, file):
    with (out/file).open('w', encoding='utf-8') as log:
        r = subprocess.run(cmd, cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=120)
    return r.returncode, (out/file).read_text(encoding='utf-8', errors='replace')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, default=ROOT)
    parser.add_argument('--candidate', type=Path, help='Candidate source; defaults to the project source')
    parser.add_argument('--accepted', type=Path, required=True, help='Accepted baseline directory containing both generated source trees')
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--emit-only', action='store_true', help='Check extraction and emit sources; no compiler.')
    options = parser.parse_args()
    project, accepted, out = (i.resolve() for i in (options.project, options.accepted, options.out))
    candidate = (options.candidate or project/SEARCH).resolve()
    if out.is_relative_to(accepted):
        raise ValueError('Fixture output must be outside the accepted baseline')
    sys.path.insert(0, str(project/'tools'))
    from build_x64 import find_msvc
    from link_x64 import is_native_image
    from test_audio_core import selected_bodies
    from x64_sources import port_source

    out.mkdir(parents=True, exist_ok=False)
    native = project/'tools/x64'
    for arch in ('x86', 'x64'):
        original = accepted/f'objects-{arch}'/'sources'
        old_loop = extract_loop(read(original/SEARCH))
        new_loop = extract_loop(port_source(read(candidate), SEARCH, arch))
        if old_loop.count(OLD) != 1 or new_loop != old_loop.replace(OLD, NEW, 1):
            raise RuntimeError(f'{arch}: candidate loop is not a pure GetAt correction')
        extra = read(original/ARRAY)
        ownership = '\n'.join((
            between(read(original/HANDLE), 'namespace {\nvoid SetMesh(', '// 0102f13c:'),
            selected_bodies(original, {SMART: (ASSIGN,)}),
            between(extra, 'template <> NavMeshPtr* BSSimpleArray<NavMeshPtr>::_Allocate(', 'struct S0042fa20'),
            between(extra, 'template <> void BSSimpleArray<NavMeshPtr>::Clear(bool freeStorage)', 'struct FUN_00484af0_t'),
        ))
        if not options.emit_only:
            cl, env = find_msvc(arch)
        for version, loop in (('before',old_loop),('after',new_loop)):
            dest = out/f'{arch}-{version}'
            dest.mkdir()
            (dest/'production_owners.inl').write_text(ownership, encoding='latin1')
            (dest/'production_store_loop.inl').write_text(loop, encoding='latin1')
            (dest/'store.cpp').write_text(CPP, encoding='utf-8')
            if options.emit_only:
                print(f'Extraction OK: {arch}-{version}')
                continue
            image = dest/'build-node-store.exe'
            cmd = [cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/Zc:sizedDealloc-', '/Od',
                   '/I'+str(original/'include'), '/I'+str(native), str(dest/'store.cpp'),
                   str(native/'fnv_native_allocator.cpp'), str(native/'fnv_native_global_new.cpp'),
                   '/Fe:'+str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:'+arch.upper()]
            rc, log = run_logged(cmd, dest, env, 'build.log')
            if version == 'before':
                missing = [line for line in log.splitlines() if re.search(r'LNK20(?:01|19):', line)]
                if not rc or len(missing)!=1 or DECORATION[arch] not in missing[0] or image.exists():
                    raise RuntimeError(f'{arch}: unexpected negative control; see {dest/"build.log"}')
                print(f'EXPECTED FAIL {arch}: old operator[] unresolved')
            elif rc or not is_native_image(image, arch):
                raise RuntimeError(f'{arch}: native fixture failed to link; see {dest/"build.log"}')
            else:
                rc, log = run_logged([str(image)], dest, env, 'run.log')
                print(log.strip())
                if rc or 'PASS BuildNodePath store' not in log:
                    raise RuntimeError(f'{arch}: native fixture failed; see {dest/"run.log"}')

if __name__ == '__main__':
    main()
