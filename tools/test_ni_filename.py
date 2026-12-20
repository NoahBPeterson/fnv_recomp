#!/usr/bin/env python3
"""Win32 Gamebryo path checks with the actual NiFilename provider and allocator."""
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_niobject import BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section


def run():
    cl, env = find_msvc('x86')
    image = 'src/gamebryo2.2/corelibs/nimain/niimageconverter.cpp'
    bs = 'src/bssystem/bssearchpath.cpp'
    factory = 'src/bssystem/bssearchpath_ob1_variant.cpp'
    main = 'src/fallout/misc/main.cpp'
    bodies = '\n'.join((
        section(bs, 'bool BSSearchPath::Access_00b013e0('),
        section(bs, 'BSSearchPath::~BSSearchPath(', end='{}'),
        section(bs, 'bool BSSearchPath::ResolveSearchPath('),
        section(factory, 'void* BSSearchPath::operator new('),
        section(factory, 'NiSearchPath* __cdecl BSSearchPath_GetBSSearchPath('),
        section(main, 'NiSearchPathFactory g_searchPathCreateCallback =', end=';'),
        section(main, 'void __cdecl NiSearchPath_SetSearchPathCreateCallback('),
        section(main, 'void __cdecl BSSearchPath_InitCallback('),
        section(image, 'char* NiImagePath::platformDirectory =', end=';'),
        section(image, 'char* NiImagePath::CreatePlatformPath('),
    ))
    with TemporaryDirectory(prefix='fnv-filenames-') as tmp:
        env.update(TEMP=tmp, TMP=tmp)
        out = Path(tmp)
        (out / 'path_methods.inl').write_text(bodies, encoding='latin1')
        for opt in ('Od', 'O2'):
            exe = out / ('paths_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG',
                '/I' + tmp, '/I' + str(ROOT / 'include'),
                str(ROOT / 'tools/x64/ni_filename_smoke.cpp'),
                str(BUILD / 'NiSearchPath.lib'), str(BUILD / 'NiPath.lib'),
                str(BUILD / 'NiFilename.lib'), str(BUILD / 'NiMemObject.lib'),
                '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 path test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
