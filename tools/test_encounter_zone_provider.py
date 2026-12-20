#!/usr/bin/env python3
"""Exercise the exact native CELL provider and reference caller bodies off-game.

The surrounding types below are isolated fixture doubles, not production
providers, not original object layouts, and never linked into the game.
Pair with the real before/after COFF and strict-link checks for the ABI claim.
"""
import argparse
from pathlib import Path
import subprocess
import sys

PROVIDER = 'include/fnv_native_tes_cell.inl'
CALLER = 'src/staging/blk_00560000_od.cpp'
PROVIDER_SIG = 'BGSEncounterZone* TESObjectCELL::FindEncounterZone() const'
CALLER_SIG = 'BGSEncounterZone* __thiscall ReferenceEncounterZoneAccess::TESObjectREFR_GetLocationEncounterZone()'
HOLDER_SIG = 'struct ReferenceEncounterZoneAccess : TESObjectREFR'

TYPES = r'''
#pragma once

struct BGSEncounterZone {};
struct BSExtraData { virtual ~BSExtraData() = default; };
struct ExtraEncounterZone : BSExtraData { BGSEncounterZone* pZone = nullptr; };
struct OtherExtra : BSExtraData {};

struct BaseExtraList {
    BSExtraData* selected = nullptr;
    mutable unsigned reads = 0;
    mutable int lastType = 0;
    BSExtraData* GetExtraData(unsigned char which) const {
        ++reads;
        lastType = which;
        return which == 0x74 ? selected : nullptr;
    }
};
struct ExtraDataList : BaseExtraList {
    BSExtraData* GetExtraData(unsigned char) = delete;
};

struct TESWorldSpace {
    BGSEncounterZone* pEncounterZone = nullptr;
    unsigned fieldReads = 0;
    void* GetFieldD0() { ++fieldReads; return pEncounterZone; }
};
struct TESObjectCELL {
    ExtraDataList extraData;
    TESWorldSpace* pParentWorldSpace = nullptr;
    bool interior = false;
    bool IsCellInterior() const { return interior; }
    BGSEncounterZone* FindEncounterZone() const;
};
struct TESObjectREFR {
    TESObjectCELL* pParentCell = nullptr;
    TESWorldSpace* world = nullptr;
    unsigned worldReads = 0;
    TESWorldSpace* GetParentWorldSpace() { ++worldReads; return world; }
};

#include "production_holder.inl"
'''
MAIN = r'''
#include <cstdio>
#include <type_traits>
#include "fixture_types.h"

static_assert(std::is_same_v<decltype(&TESObjectCELL::FindEncounterZone),
              BGSEncounterZone* (__thiscall TESObjectCELL::*)() const>);
static_assert(std::is_same_v<decltype(&ReferenceEncounterZoneAccess::TESObjectREFR_GetLocationEncounterZone),
              BGSEncounterZone* (__thiscall ReferenceEncounterZoneAccess::*)()>);

int main() {
    BGSEncounterZone extraZone, worldZone, referenceWorldZone;
    ExtraEncounterZone extra;
    OtherExtra wrongExtra;
    TESWorldSpace cellWorld, referenceWorld;
    TESObjectCELL cell;
    ReferenceEncounterZoneAccess ref;
    ref.pParentCell = &cell;
    ref.world = &referenceWorld;
    cell.pParentWorldSpace = &cellWorld;
    cellWorld.pEncounterZone = &worldZone;
    referenceWorld.pEncounterZone = &referenceWorldZone;
    extra.pZone = &extraZone;
    cell.extraData.selected = &extra;
    cell.interior = true;
    auto query = [&] { return ref.TESObjectREFR_GetLocationEncounterZone(); };
    // Extra zone wins even for an interior cell.
    if (query() != &extraZone || cell.extraData.lastType != 0x74) return 1;
    // A cell, even one without a zone, short-circuits the reference-world fallback.
    extra.pZone = nullptr;
    if (query() != nullptr || ref.worldReads || referenceWorld.fieldReads) return 2;
    // A legitimate exterior cell uses its own world's zone, not the reference's.
    cell.interior = false;
    if (query() != &worldZone || ref.worldReads || cellWorld.fieldReads) return 3;
    // A different polymorphic extra must not be read as an encounter-zone extra.
    cell.extraData.selected = &wrongExtra;
    if (query() != &worldZone) return 4;
    cell.extraData.selected = nullptr;
    cell.pParentWorldSpace = nullptr;
    if (query() != nullptr || ref.worldReads || cell.extraData.reads != 5) return 5;
    // No parent cell: use the existing reference world path, or null.
    ref.pParentCell = nullptr;
    if (query() != &referenceWorldZone || ref.worldReads != 1 || referenceWorld.fieldReads != 1) return 6;
    ref.world = nullptr;
    if (query() != nullptr || ref.worldReads != 2 || cell.extraData.reads != 5) return 7;
    std::printf("PASS EncounterZone: %zu-bit pointers, typed extra, interior/exterior and reference fallbacks.\n",
                sizeof(void*) * 8);
    return 0;
}
'''


def extract(text, signature, closer):
    anchor = '\n' + signature + '\n{'
    if text.count(anchor) != 1:
        raise ValueError('expected one exact body for ' + signature)
    start = text.index(anchor) + 1
    stop = text.index('\n' + closer, start) + len(closer) + 1
    if '\n{' not in text[start:stop]:
        raise ValueError('not a body for ' + signature)
    return text[start:stop] + '\n'


def stage(sources, work):
    c=(sources/CALLER).read_text(encoding='latin1')
    p=(sources/PROVIDER).read_text(encoding='latin1')
    units={'production_holder.inl':extract(c,HOLDER_SIG,'};'),
           'production_caller.inl':extract(c,CALLER_SIG,'}'),
           'production_provider.inl':extract(p,PROVIDER_SIG,'}'),
           'fixture_types.h':TYPES,
           'probe.cpp':MAIN,
           'caller.cpp':'#include "fixture_types.h"\n#include "production_caller.inl"\n',
           'provider.cpp':'#include "fixture_types.h"\n#include "production_provider.inl"\n'}
    work.mkdir()
    for name,s in units.items():
        (work/name).write_text(s,encoding='latin1')


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--project',type=Path,default=Path(__file__).resolve().parents[1])
    ap.add_argument('--objects',type=Path,required=True,help='Root containing objects-x86 and objects-x64')
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--extract-only',action='store_true',help='Stage exact bodies without a compiler')
    a=ap.parse_args()
    root,objects,out=map(Path.resolve,(a.project,a.objects,a.out))
    if out.is_relative_to(objects):
        raise ValueError('Output may not be placed inside input tree')
    if not a.extract_only:
        sys.path.insert(0,str(root/'tools'))
        from build_x64 import find_msvc
        from link_x64 import is_native_image
    out.mkdir(parents=True,exist_ok=False)
    for arch in ('x86','x64'):
        wd=out/arch
        stage(objects/f'objects-{arch}'/'sources',wd)
        if a.extract_only:
            print(f'{arch}: staged actual caller, holder declaration and provider bodies',flush=True)
            continue
        cl,env=find_msvc(arch)
        exe=wd/'encounter-zone-probe.exe'
        with (wd/'build.log').open('w') as log:
            subprocess.run([cl,'/nologo','/std:c++17','/EHsc','/MT','/Od','/GR','probe.cpp','caller.cpp','provider.cpp',
                            '/Fe:'+str(exe),'/link','/INCREMENTAL:NO','/MACHINE:'+arch.upper()],
                           env=env,cwd=wd,stdout=log,stderr=subprocess.STDOUT,check=True,timeout=120)
        if not is_native_image(exe,arch):
            raise RuntimeError(f'{arch}: wrong fixture machine')
        p=subprocess.run([str(exe)],env=env,cwd=wd,check=True,text=True,capture_output=True,timeout=12)
        (wd/'run.log').write_text(p.stdout,encoding='utf-8')
        print(p.stdout.strip(),flush=True)


if __name__=='__main__':
    main()
