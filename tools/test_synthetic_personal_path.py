"""Synthetic in-memory getter regression; never compiles or invokes profile initialization."""
from pathlib import Path
import argparse
import re
import subprocess
import sys

p=argparse.ArgumentParser(description=__doc__)
p.add_argument("repo",type=Path)
p.add_argument("builds",type=Path)
p.add_argument("out",type=Path)
a=p.parse_args()
sys.path.insert(0,str(a.repo.resolve()/"tools"))
from build_x64 import find_msvc
from link_x64 import is_native_image

provider="src/staging/blk_004c0000_od.cpp"
full=re.compile(r"(?m)^char\* BSUtilities_GetPersonalPath\(\)\n\{\n    return DAT_01202fa0;\n\}")
cpp=r'''
#include <cstring>
#include <cstdio>
#include <type_traits>
typedef char* (__cdecl *Getter)();
char DAT_01202fa0[260];
#include "getter_body.inl"
static_assert(std::is_same<decltype(&BSUtilities_GetPersonalPath), Getter>::value);

int main() {
    char* const borrowed=BSUtilities_GetPersonalPath();
    if (borrowed != DAT_01202fa0 || borrowed[0] != '\0') return 1;
    const char sample[] = "synthetic-only";
    memcpy(DAT_01202fa0, sample, sizeof(sample));
    if (BSUtilities_GetPersonalPath() != borrowed || memcmp(borrowed, sample, sizeof(sample))) return 2;
    char expected[260];
    memset(expected, 'X', 259);
    expected[259] = '\0';
    memcpy(DAT_01202fa0, expected, sizeof(expected));
    char local[260];
    if (strcpy_s(local, sizeof(local), BSUtilities_GetPersonalPath()) != 0) return 3;
    DAT_01202fa0[0] = 'Y';
    if (memcmp(local, expected, sizeof(expected)) || borrowed[0] != 'Y') return 4;
    puts("PASS synthetic static getter: empty, identity, mutation, 259-byte bound, independent copy");
    return 0;
}
'''
output=a.out.resolve()
input_root=a.builds.resolve()
if output.is_relative_to(input_root):
    raise ValueError("independent output directory required")
output.mkdir(parents=True,exist_ok=False)
for arch in ("x86","x64"):
    wd=output/arch
    wd.mkdir()
    [body]=full.findall((input_root/f"objects-{arch}/sources"/provider).read_text(encoding="latin1"))
    (wd/"getter_body.inl").write_text(body+"\n",encoding="utf-8")
    (wd/"probe.cpp").write_text(cpp,encoding="utf-8")
    cl,env=find_msvc(arch)
    exe=wd/"probe.exe"
    with (wd/"build.log").open("w") as log:
        subprocess.run([cl,"/nologo","/std:c++17","/EHsc","/MT","/Od","probe.cpp","/Fe:"+str(exe),"/link","/INCREMENTAL:NO"],
                       cwd=wd,env=env,check=True,timeout=120,stdout=log,stderr=subprocess.STDOUT)
    assert is_native_image(exe,arch)
    run=subprocess.run([str(exe)],cwd=wd,env=env,check=True,timeout=10,capture_output=True,text=True)
    (wd/"run.log").write_text(run.stdout,encoding="utf-8")
    print(arch,run.stdout.strip())
