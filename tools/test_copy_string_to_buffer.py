#!/usr/bin/env python3
"""Exercise the existing TaskQueueInterface buffer-copy body with the Windows CRT on x86/x64."""
from pathlib import Path
import argparse
import re
import subprocess
import sys

FILE = 'src/fallout/misc/taskqueueinterface.cpp'
BODY = re.compile(r'(?m)^void TaskQueueInterface::CopyStringToBuffer\(char\* apBuffer, unsigned int auiSize, const char\* apSource\)\s*\{\s*strcpy_s\(apBuffer, auiSize, apSource\);\s*\}')
CPP = r'''
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <type_traits>

struct TaskQueueInterface {
    static void __cdecl CopyStringToBuffer(char*, unsigned int, const char*);
};
#include "production_copy.inl"

static_assert(std::is_same_v<decltype(&TaskQueueInterface::CopyStringToBuffer),
              void (__cdecl *)(char*, unsigned int, const char*)>);
static unsigned invalid;
static void __cdecl on_invalid(const wchar_t*, const wchar_t*, const wchar_t*, unsigned, uintptr_t)
{
    ++invalid;
}

struct Buffer {
    unsigned char before = 0x3C;
    char text[8] = {};
    unsigned char after = 0x93;
    bool intact() const { return before == 0x3C && after == 0x93; }
};

int main() {
    auto old = _set_thread_local_invalid_parameter_handler(on_invalid);
    auto copy = &TaskQueueInterface::CopyStringToBuffer;
    Buffer a, b, c, d;
    copy(a.text, 8, "v");
    copy(b.text, 8, "");
    copy(c.text, 8, "1234567");
    copy(d.text, 8, "12345678");
    _set_thread_local_invalid_parameter_handler(old);
    if (!(a.intact() && b.intact() && c.intact() && d.intact())) return 2;
    if (std::memcmp(a.text, "v", sizeof "v") || b.text[0] || std::memcmp(c.text, "1234567", sizeof "1234567")
        || d.text[0] || invalid != 1) return 3;
    std::printf("PASS CopyStringToBuffer: native pointer bytes=%zu; ordinary, empty, exact fit, and too small.\n",
                sizeof(void*));
    return 0;
}
'''

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--project',type=Path,default=Path(__file__).resolve().parents[1])
    ap.add_argument('--objects',type=Path,required=True,help='Root containing objects-x86 and objects-x64')
    ap.add_argument('--out',type=Path,required=True)
    a=ap.parse_args()
    project,objects,out=map(Path.resolve,(a.project,a.objects,a.out))
    if out.is_relative_to(objects):
        raise ValueError('Output must not be placed inside input tree')
    sys.path.insert(0,str(project/'tools'))
    from build_x64 import find_msvc
    from link_x64 import is_native_image
    out.mkdir(parents=True,exist_ok=False)
    for arch in ('x86','x64'):
        src=objects/f'objects-{arch}'/'sources'/FILE
        bodies=BODY.findall(src.read_text(encoding='latin1'))
        if len(bodies)!=1:
            raise ValueError(f'{arch}: canonical copy body did not match uniquely')
        wd=out/arch
        wd.mkdir()
        (wd/'production_copy.inl').write_text(bodies[0]+'\n',encoding='ascii')
        (wd/'copy_probe.cpp').write_text(CPP,encoding='ascii')
        cl,env=find_msvc(arch)
        exe=wd/'copy_probe.exe'
        with (wd/'build.log').open('w') as log:
            subprocess.run([cl,'/nologo','/std:c++17','/EHsc','/MT','/Od','copy_probe.cpp',
                            '/Fe:'+str(exe),'/link','/INCREMENTAL:NO','/MACHINE:'+arch.upper()],
                           env=env,cwd=wd,stdout=log,stderr=subprocess.STDOUT,check=True,timeout=120)
        if not is_native_image(exe,arch):
            raise RuntimeError(f'{arch}: wrong fixture machine')
        p=subprocess.run([str(exe)],env=env,cwd=wd,check=True,text=True,capture_output=True,timeout=12)
        (wd/'run.log').write_text(p.stdout,encoding='utf-8')
        print(p.stdout.strip(),flush=True)

if __name__=='__main__':
    main()
